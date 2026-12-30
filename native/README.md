# Measure code ranges in the included Windows DLL

The default collector samples 15 bytes across two routines. A change outside those bytes or one reversed between samples can escape observation. **No finding** applies only to the approved ranges the collector could read.

To inspect a saved `surge-native-integrity-v1` JSONL capture, choose **Open evidence**, select the file and run **Analyze**. Select a finding to compare observed and expected code hashes. **Record details** shows the range and baseline fingerprint. **Source values** preserves the complete observation.

The C++ library `surge_collector` measures memory in its own process. A separate executable, `fixture_runner.cpp`, loads one of two fixed DLLs beside it and sets up each scenario. Neither accepts an arbitrary PID, address or DLL path. The runner has no attachment to games or Vanguard.

In the controlled memory-change test the runner changes one byte in the sample’s code range and restores it before exit. The altered code never executes. The collector library exposes no mutation or scenario API. Both components still share the same process.

## Build and check the public source

Use Visual Studio 2022 with Desktop development with C++, the Windows SDK and CMake 3.25 or newer. Run these from the repository root with a fresh build directory.

```powershell
cmake -S native -B native/build -A x64
cmake --build native/build --config Release
ctest --test-dir native/build -C Release --output-on-failure --no-tests=error
```

[The C++ check](collector_check.cpp) compares both lab DLLs on disk. It verifies the exported ranges and checks that expected bytes differ only where the fixtures change. At the end it checks for loaded lab modules. No runtime capture starts during this test.

<a id="does-importing-a-file-launch-it"></a>

### Checking for unintended execution during import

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

Native lab uses v2. After reviewing the included v2 fixture, run the following command from the repository root to approve that exact build.

```powershell
.\.venv\Scripts\python.exe scripts/native_capture.py approve --build v2 --reason "Reviewed the included v2 fixture build for the local demo"
```

The command writes the local `native/baselines.json` registry. Approval binds the DLL fingerprint and selected bytes to the complete coverage declaration. A different DLL or a change to that declaration requires a new review even when the selected bytes stay the same.

A new session replaces the capture window. Use **Export captured records** to keep the current window as JSONL before starting again. **Save case** saves the investigation under inspection, which can contain an earlier snapshot.

| Version | Open collection |
| --- | --- |
| 0.4.6 candidate | **Native lab** |
| 0.4.5 release | **Try Demo → Code integrity** |

Choose **Start collection**. Imported evidence stays visible until you choose **Inspect snapshot** to inspect a fixed copy or **Stop collection** to end the session and open its final retained window.

The app samples every 500 ms and stops after ten minutes. It retains up to 500 full samples within 8 MiB of encoded data, including space for metadata. Older samples can leave the window before the session ends.

Evictions and transport drops produce an Unknown collection-health record. Failed or stale collection also appears separately from verdicts for readable ranges. After recovery, elapsed timestamps can still show a pause even when the final export lacks a corresponding health record.

Collection loads the registry once at startup and never changes it. A missing registry leaves the build awaiting review. If approval changes during collection, stop and start a new session to use the new registry.

## Optional command-line scenarios

The command-line tool defaults to v1 for internal checks. Keep `--build v2` in these commands to use the approved fixture from Native lab.

```powershell
.\.venv\Scripts\python.exe scripts/native_capture.py capture --build v2 --scenario clean --output native/captures/clean.jsonl
.\.venv\Scripts\python.exe scripts/native_capture.py capture --build v2 --scenario memory-change --output native/captures/changed.jsonl
```

Each file contains six records, two ranges per snapshot at the initial, sampled and restored states. The capture includes UTC timestamps and identifies the session by PID and process creation time. The tool refuses to overwrite an existing capture.

To check approval behavior separately, use the same fresh `--baselines` path for every command in that experiment. Capture v2 before approval and expect a review. After approving the build with a reason, repeat the capture into a new file. Unchanged approved ranges should show **No finding**. The demo registry stays unchanged.

| Scenario | Expected observation |
| --- | --- |
| `secondary-change` | Only the second range changes. |
| `unreadable` | The first range becomes unavailable while the second stays readable. |
| `unloaded` | Neither range is available. |

An unreadable approved range has verdict **Unknown**. Without approval it has verdict **Review with gaps**, which preserves both the missing approval and the missing measurement. Startup or collection failure produces a failed observation. A failed approval leaves the registry unchanged. A malformed registry stops collection.

## DLL identity and byte coverage

Windows CNG computes SHA-256 for the DLL and the bounded code range. The approved identity includes the DLL hash, the complete range manifest fingerprint and each range’s name, relative virtual address, size and expected bytes. Surge can approve both configured ranges together only if both are readable and unchanged.

The DLL exports a read-only, pointer-free `LabIntegrityManifest`. Version 1 names 2–16 bounded export pairs. The collector resolves them from the included file. Its `surge-integrity-manifest-v1` evidence records the architecture, module fingerprint and size, image size, ranges, executable file-backed spans and exclusions. Selected ranges and exclusions must account for every executable file-backed byte exactly once. This denominator includes executable file padding. Excluded bytes have no measured verdict.

Surge can read legacy cases and approvals. Only an explicit approval of the current manifest authorizes versioned observations. The registry’s `baseline_sha256` identifies its canonical JSON content, so whitespace changes alone leave it unchanged.

The x64 PE parser rejects unsupported versions, invalid layouts, forwarded exports, overlapping sections, missing or overlapping file-backed ranges, writable executable sections and import or relocation fixups touching checked ranges. The two selected assembly routines use no relocation-dependent operands. A change to the load address therefore leaves their expected bytes intact.

The fixture DLLs disable incremental linking to avoid export jump stubs at routine boundaries. The collector cannot infer the boundaries of arbitrary optimized C++ functions. [Compatibility limits](../docs/native-compatibility.md)

## Check the sample cases

Compare the [five saved cases](../demos/native/README.md) with their records in the inspector. The [development guide](../docs/development.md) lists automated checks available here.

The inspector distinguishes a memory mismatch from unexpected page protection. It retains raw bytes and hashes alongside permissions, Win32 errors, source identity and approval history. Missing approval calls for a review. It cannot establish that an update was malicious.

Coverage reports ranges read, compared with approval, unavailable, unapproved or changed. For versioned records, Details shows exclusions and both manifest fingerprints. A readable range can show **No finding** even in a snapshot where another range was unreadable.

Import requires complete, consistent coverage across exported ranges. A missing, duplicate or overlapping declaration fails validation. An unsupported image produces a failed capture.

## Local evidence and operator permissions

The registry and JSONL are unsigned. Someone with equivalent privileges could edit the approvals or fabricate an internally consistent capture. Import checks detect inconsistent derived verdicts but cannot authenticate the collector. Keep `baselines.json` with captures because exports identify approvals by fingerprint and reason. Only one person should edit a registry at a time.

Surge includes no automated enforcement or kernel driver. The sample cannot attach to external programs or scan arbitrary process memory.

## Continuous collection contract

`surge_owned_app.exe` links the same collector library as the fixture runner and loads only its own fixed DLL. The inherited pipe carries UTF-8 JSON lines. Each frame declares `surge-native-stream-v1`.

| Frame | Fields or checks |
| --- | --- |
| Ready | Fix the build, manifest, interval and duration for this session. |
| Sample | Carry increasing sequence numbers, monotonic elapsed time, UTC observation times and a cumulative transport-drop count. Process creation identity distinguishes reused PIDs. |
| End | Account for samples dropped after the last delivered frame. |

When the 32-frame queue fills, the writer drops the new sample and increments its counter. The next delivered sequence exposes the gap. If the final write blocks, the writer cancels it after a two-second drain period. Normal stdin accepts only `stop`. EOF also stops collection.

Collection and DLL lifecycle operations share one thread to prevent reads during unload. Wall-clock changes cannot reverse monotonic elapsed time. Slow collection can delay the next sample without incrementing the transport-drop count. Check elapsed spacing for that delay.

The Python reader validates frame size, manifest, process identity, ordering and coverage before retaining a sample. An investigator works on a copied window while collection continues. Sequence bounds and collection state let the reader check for missing samples at either end of a snapshot and gaps within it.
