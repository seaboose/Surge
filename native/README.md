# Native evidence

Surge recognizes `surge-native-integrity-v1` JSONL automatically. Use **Open evidence**, select a capture, then **Analyze**. No additional screen, plugin, or mapping is required. Select a finding to see its observed and expected code hashes. The record inspector's **Record details** disclosure shows the range and baseline fingerprint; **Source values** retains the complete observation.

The reusable `surge_collector` C++ library measures memory. The separate `fixture_runner.cpp` executable loads our owned DLL and creates test scenarios. The collector has no mutation or scenario API. The separate validation kit includes collection and parser checks. This is separation of responsibilities within an owned process, not a new security boundary. It loads only the two fixed fixture DLLs beside itself, reads its own process, and accepts no arbitrary PID, address, or DLL path. It does not attach to games or Vanguard. The controlled memory-change scenario changes one byte in the fixture's code range, never executes that altered code, and restores it before exit.

## Build and check the public source

Use Visual Studio 2022 with Desktop development with C++, the Windows SDK and CMake 3.25 or newer. Run these from the repository root with a fresh build directory.

```powershell
cmake -S native -B native/build -A x64
cmake --build native/build --config Release
ctest --test-dir native/build -C Release --output-on-failure --no-tests=error
```

[The C++ check](collector_check.cpp) reads both lab DLLs from disk. It checks which exported ranges the collector reports and whether the expected bytes differ only where the fixtures change. It also checks for loaded lab modules at the end. It does not start a runtime capture.

### Does importing a file launch it?

Run this check only against the trusted build you just compiled. It requires Python 3.12.

```powershell
python -I -B checks/check_file_inspection.py native/build
```

The [worker check](../checks/check_file_inspection.py) imports valid JSONL, then tries a harmless [test program](inspection_marker.cpp) under its own extension and a JSONL extension. It checks for a launch through Python's audit events and a marker beside the temporary copy. After import it deliberately runs the test program once to verify both signals. This covers the Python import path on Windows. It cannot establish how every file handler behaves.

### Build without tests

```powershell
cmake -S native -B native/build-package -A x64 -DBUILD_TESTING=OFF
cmake --build native/build-package --config Release
```

That directory omits both test executables. The capture commands below use the default `native/build` directory. The optional private parser checks and ASan probe require the separate validation kit and `SURGE_PRIVATE_VALIDATION=ON`. Neither is required for this public build.

## Approve and collect

Approval is an explicit decision after reviewing your own fixture build. Collection never creates or updates a baseline. **Native lab uses v2**; v1 remains available for internal checks and command-line scenarios.

After building and reviewing the included v2 fixture, approve that exact build from the repository root:

```powershell
.\.venv\Scripts\python.exe scripts/native_capture.py approve --build v2 --reason "Reviewed the included v2 fixture build for the local demo"
```

This writes the local `native/baselines.json` registry. Approval binds this DLL's fingerprint, selected code bytes and complete coverage declaration; it does not approve every v2 build or the whole process. A different DLL fingerprint or coverage declaration requires a separate review and approval.

**Before starting another session**, use **Export captured records** to save any records you want to keep as JSONL. A new session replaces the capture window. **Save case** saves the investigation you inspected.

- In the 0.4.6 candidate, open **Native lab**.
- In the 0.4.5 release, open **Try Demo → Code integrity**.

Select **Start collection**. To review a snapshot while collection continues, choose **Inspect snapshot**. The records you’re reading stay in place. **Stop collection** ends the session and opens the final retained snapshot.

Existing imported evidence stays visible until you inspect a snapshot or stop collection. Complete observations of the unchanged approved ranges should show **No finding**.

The app samples every 500 ms, holds up to 500 full samples, and stops after ten minutes. An 8 MiB encoded-byte budget, including space reserved for snapshot metadata, keeps larger manifests within Surge's import limit. This is a bounded recent window, not an archive of the entire session. Removed older samples and transport drops produce an Unknown collection-health record. Failed collection and current staleness produce health evidence; readable ranges retain their own measured verdicts. After collection recovers, a pause remains visible in retained elapsed timestamps but is not guaranteed a health record in the final export. No baseline file means the build requires review. If approval changes while collection is running, stop and start another capture: each session freezes its baseline registry at startup.

## Optional command-line scenarios

After the v2 approval above, these commands capture the owned fixture's normal and controlled-change scenarios:

```powershell
.\.venv\Scripts\python.exe scripts/native_capture.py capture --build v2 --scenario clean --output native/captures/clean.jsonl
.\.venv\Scripts\python.exe scripts/native_capture.py capture --build v2 --scenario memory-change --output native/captures/changed.jsonl
```

Open either JSONL in Surge. Each capture has two range observations at each of the initial, sample, and restored snapshots (six records), with UTC timestamps and a session combining PID and process creation time. Outputs never overwrite an existing capture.

To test approval behavior separately, use a new `--baselines` path for every command in that experiment. Capture v2 before approving it in that isolated registry: it requires review. Then approve v2 with a reason and collect again into a new file: unchanged approved ranges should have no finding. This leaves the demo registry untouched. Internal update checks may also use v1; changing the build selector on the command line does not change the interface's v2 default. The command-line tool defaults to v1, so retain the explicit `--build v2` in the demo commands above.

`--scenario secondary-change` changes only the second range. `--scenario unreadable` makes the first range unavailable while the second remains readable; `--scenario unloaded` makes both unavailable. These test collection gaps. An unreadable approved observation is **Unknown**. An unreadable unapproved observation is **Review with gaps**: the missing approval takes precedence while the unavailable byte comparison remains explicit. Startup or collection failure produces an explicit failed observation; failed approval leaves the registry unchanged. Malformed baseline registries stop collection instead of silently resetting approvals.

## What is checked

Windows CNG computes SHA-256 of the DLL and the bounded code range. The approved identity includes the DLL hash, range name, relative virtual address, range size, expected bytes, and fingerprint of the complete range manifest. Both configured ranges must be readable and unchanged before the command approves them together. Old single-range approvals remain readable but do not automatically approve a new manifest. A strict x64 PE parser rejects invalid layouts, forwarded exports, overlapping or missing file-backed ranges, writable code, and ranges touched by import or relocation fixups. The fixture's two small assembly routines deliberately have no relocation-dependent operands, so changing the module load address does not require changing its expected bytes.

The DLL exports a read-only, pointer-free `LabIntegrityManifest` declaration. Version 1 names 2–16 bounded export pairs; the collector resolves them from the owned file, not a user-supplied address. Its `surge-integrity-manifest-v1` evidence binds the architecture, module fingerprint and size, image size, ranges, executable file-backed spans and exclusions. Checked and excluded spans must partition those executable bytes exactly. Excluded bytes have no measured verdict; the denominator includes executable file padding and is not the whole process.

Approval now also binds this complete versioned manifest. Legacy cases and approvals remain readable, but legacy approvals cannot approve versioned observations. Review and explicitly approve the newly built fixture; collection never migrates approval automatically. A changed coverage declaration requires a separate approval even when its selected bytes are unchanged.

Unsupported versions, malformed declarations, overlapping sections, writable executable sections and fixups touching checked ranges are refused. Owned fixture DLLs disable incremental linking: export jump stubs are not treated as original routine boundaries. The collector does not discover arbitrary optimized C++ functions. See the [compatibility matrix](../docs/native-compatibility.md) for what was tested.

An in-memory mismatch and an unexpected page protection are separate review reasons. A missing approval is a review lead, not evidence that an update is malicious. Failure to read memory leaves comparison values unavailable. The inspector preserves raw bytes, hashes, permissions, Win32 errors, source identity, and approval provenance.

## Check the sample cases

Use the [five saved cases](../demos/native/README.md) to compare the expected results with the records in the inspector. The [development guide](../docs/development.md) lists automated checks you can run from this checkout.

Coverage in the existing inspector reports ranges read, compared with approval, unavailable, unapproved, and changed. Versioned observations also show executable bytes in scope; Details explains exclusions and includes both manifest fingerprints. Declared scope is separate from successfully read bytes. The default manifest covers two routines totaling 15 bytes. A clean sibling range can have No finding while the snapshot has incomplete coverage; the unavailable range is Unknown when approved, or Review with gaps when unapproved.

Imports verify coverage against every exported range and reject missing, duplicate, inconsistent, or overlapping declarations. Failed preparation of an unsupported image produces a failed capture rather than skipping a range. The manifest and records are unsigned; consistent fabrication is still outside this trust boundary.

`baseline_sha256` is the SHA-256 of the registry's canonical JSON content. Whitespace changes alone do not change its identity.

## Trust boundary

The registry and JSONL are local, unsigned evidence. Their fingerprints identify content; they do not authenticate the collector or prevent an attacker with equivalent privileges from fabricating an entire capture or editing approvals. Import validation rejects inconsistent derived verdicts, not an internally consistent forgery. Approval records are exported by fingerprint and reason; retain `baselines.json` alongside captures for review. Only one operator should modify a registry at a time. No automated enforcement, kernel driver, third-party attachment, or general-purpose memory scanner is included.

## Continuous collection contract

`surge_owned_app.exe` links the same collector library as the fixture runner. It loads only its own fixed DLL and emits a ready frame, complete sample frames, and an ending frame as UTF-8 JSON lines over an inherited pipe. Each frame declares `surge-native-stream-v1`. The ready frame fixes the build, manifest, interval and duration. Samples have increasing sequence numbers, monotonic elapsed time, UTC observation timestamps, and a cumulative transport-drop count. Process creation identity distinguishes PID reuse. The ending accounts for samples dropped after the last delivered frame.

The writer has a 32-frame queue. A full queue drops a new sample and increments its counter; the next delivered sequence exposes the gap. A blocked final write is canceled after a two-second drain period. Normal stdin accepts only `stop`; EOF also stops. Collection and DLL lifecycle operations share one thread, avoiding reads of an image during unload. Wall-clock adjustment cannot reverse monotonic elapsed time. Slow collection can delay the next sample without incrementing the transport-drop count; elapsed spacing exposes that delay.

The Python reader validates frame size, manifest, process identity, ordering and coverage before retaining a sample. It freezes the baseline registry for that session. Investigation uses a copied window, keeping background collection separate from mapping, selection and case state. Snapshots retain their sequence bounds and collection state, so missing beginning, internal or final samples cannot silently pass structural validation.

A change outside the configured ranges or a change restored between samples can go undetected. The [saved cases](../demos/native/README.md) demonstrate what the collector can observe in the included fixture.
