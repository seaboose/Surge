# How Surge resolves a replay selection to a source record

A timestamp alone can put the viewer on the wrong event. Surge stores the recording ID and sequence number so the worker can resolve the exact record when a reviewer follows a citation.

## From a recorded event to an offline report

```mermaid
flowchart LR
  A[Owned game or simulated fixture] -->|JSONL| B[Capture manager]
  B -->|Source bytes and manifest| C[(Recording)]
  C -->|Bounded view| D[Python worker]
  D <-->|Allowed messages| E[Electron main]
  E <-->|Isolated preload| F[React replay]
  F -->|Recording ID and sequence| E
  D -->|Resolve against source| G[Investigation store]
  G -->|Pinned snapshots| H[Offline HTML]
  C -->|Verify fingerprints| G
```

[ThreatTrace](../desktop/src/survive/ThreatTrace.jsx) groups events for display using a [pure function](../desktop/src/survive/threat-trace.mjs). A click selects a sequence. When the analyst attaches that event, the worker retrieves the original source record.

[ReplayControls](../desktop/src/survive/ReplayControls.jsx) handles input while the [clock](../desktop/src/survive/useReplayClock.jsx) advances playback. An explicit selection takes precedence over clock time. The [report model](../desktop/src/survive/investigation-model.mjs) records the author’s review and clears it on edits. Verifying a saved card against the recording is a separate operation.

In [InvestigationManager](../survive_investigations.py), `attach` calls `_material` to pin the original record with its source fingerprints. On return, `resolve` retrieves the verified replay and exact row together. A changed recording blocks navigation while the stored card stays readable. The `export` operation uses the selected revision’s history and escapes text for a static document.

A missing trial can change the denominator, so Surge disables study comparison if trial metadata fails to load. Individual replay remains available. If a truncated view omits an event required to compute the warning interval, that interval remains unknown.

## File access belongs to the main process and worker

The renderer receives a paged view of the investigation. Electron’s main process controls native file dialogs and clipboard access. It starts the Python worker, which holds the datasets and returns bounded results over pipes.

The renderer can request only approved operations and cannot supply arbitrary paths or run commands. Investigation requests also require the current workspace revision. Capture and status use separate commands. Replacing data or changing settings invalidates earlier findings and comparison results.

The Python process runs with the user’s OS permissions. Renderer isolation leaves those permissions in place. See [security notes](../SECURITY.md) before importing files.

## Rules, evaluation and saved cases

| Module | Responsibility |
| --- | --- |
| `engine.py` | Validate inputs and settings, fit reference profiles, apply rules and save cases. Numeric profiles use the median and scaled median absolute deviation. A group with too few observations falls back to the global profile and records the gap. |
| `evaluation.py` | Load source-bound labels after detection. Count unknown targets as missed and keep unresolved legitimate records visible. Group counts can expose a regression hidden by the overall score. |
| `desktop_worker.py` | Connect the engine to investigation views. |
| `workflow.py` | Apply policy and handle alerts. |
| `comparison.py`, `mapping_checks.py`, `record_search.py` | Compare datasets, guide imports and search records independently of the interface. |

Saved cases include their inputs and settings. Opening a case recomputes the result. Fingerprints reveal changes to the stored bytes but cannot establish who supplied them.

## Survive trial records and independent labels

`survive_study.py` launches finite trials. During capture, `survive_capture.py` preserves the game’s exact telemetry and supplies a stable snapshot for inspection. The v3 adapter derives movement constraints from reviewed profiles. Trial conditions and independent assessments stay out of the detector inputs.

Replay and the timeline use the same selected source record. Investigation revisions bind citations to source bytes before exporting a standalone HTML report. See the [source guide](code-map.md) and [Survive workflow](survive-workflow.md).

## Native samples, exclusions and dropped observations

The optional `surge_owned_app` links the C++ measurement library and sends complete range samples through an inherited pipe. The only command it receives from the desktop is Stop. On the reader thread, `native_stream.py` validates frames and retains at most 500 full samples. A byte limit also applies. Evicting a whole sample marks collection incomplete. `native_integrity.py` computes per-sample coverage from the frozen local baseline registry, which collection leaves unchanged.

The owned DLL declares bounded export pairs in a versioned read-only descriptor. C++ validates its PE layout and divides executable file-backed bytes into selected ranges and explicit exclusions. At import, `integrity_manifest.py` independently verifies that partition. Approval covers the whole versioned declaration. A legacy approval cannot authorize a new declaration.

The writer queue holds 32 frames. Each sample identifies the process and carries UTC observation times plus monotonic elapsed time. Sequence gaps report transport drops, including trailing drops on a clean shutdown. The worker reports failed or stale evidence separately from measured results. Missing observations cannot count as clean comparisons.

| Action | Effect on saved evidence |
| --- | --- |
| Inspect | Copy the retained window to a stable dataset for analysis while collection continues. |
| Stop | End capture and open the last window. |
| Export | Save the current capture window. |
| Save case | Save the investigation under inspection. |

The independent validation controller records actions separately so the detector never sees scenario labels. See the [native sampling limits](../native/README.md).
