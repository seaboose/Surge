# How Surge works

I built this as a self-study project. The design question is how to keep a replay selection reproducible when multiple events have the same time.

## Trace one recording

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

Start at [ThreatTrace](../desktop/src/survive/ThreatTrace.jsx). It displays the result of a [pure grouping function](../desktop/src/survive/threat-trace.mjs) and routes each click through the existing replay selection. The trace is a view. The worker retrieves the original source record when the analyst attaches it.

[ReplayControls](../desktop/src/survive/ReplayControls.jsx) handles user input. The [replay clock](../desktop/src/survive/useReplayClock.jsx) advances time. Neither can substitute a timestamp for a selected sequence. The [report model](../desktop/src/survive/investigation-model.mjs) controls when a user can record a review in the editor and clears it on edits. That flag describes an author's judgment. Verification compares a stored card with the original source.

In [InvestigationManager](../survive_investigations.py), follow `attach` into `_material`. A card pins the original record with its source fingerprints. `resolve` returns the verified replay and exact row together. A changed recording blocks navigation. The stored card remains readable. `export` uses the selected revision's history and renders escaped text into a static document.

Trial metadata is optional for individual replay. If it fails to load, study comparison stays unavailable. A missing trial could change a denominator. Missing events in a truncated view also leave the warning interval unavailable.

## Other evidence paths

The renderer displays a paged view of the investigation. The Electron main process owns native file dialogs, clipboard access, and the Python worker. The worker holds the datasets and returns bounded results over process pipes.

The renderer cannot choose arbitrary filesystem paths or run commands. Every request is checked against an allowed operation. Investigation requests also require the current workspace revision; capture status and lifecycle use their own bounded commands. Replacing data or changing settings invalidates stale findings and comparison results.

`engine.py` parses bounded inputs, validates configuration, fits reference profiles, applies rules, and saves reproducible cases. Numeric profiles use a median and scaled median absolute deviation. Grouped profiles require enough reference observations; unsupported groups use the global profile with an explicit gap.

`evaluation.py` loads a separate source-bound label file. Labels do not enter the detector. Unknown targets count as missed, and unresolved legitimate records remain visible. Per-group counts help expose regressions hidden by an overall score.

`desktop_worker.py` connects the engine to investigation views. `workflow.py` handles policies and alerts. `comparison.py`, `mapping_checks.py`, and `record_search.py` keep comparison, import guidance, and search independent of presentation.

Saved cases embed data, settings, and fingerprints. Opening a case recomputes its result before accepting it. Fingerprints detect content changes; they are not signatures or proof that the source is trustworthy.

Survive adds an owned-game evidence path. `survive_study.py` launches finite
trials; `survive_capture.py` retains exact game telemetry while inspection uses
stable snapshots. The v3 adapter derives movement constraints from reviewed
profiles. Replay, timeline and raw records share one selection. Investigation
revisions bind narrative citations to source bytes before exporting a standalone
HTML report. Trial conditions and independent assessments remain outside detector
inputs. See the [source guide](code-map.md) and [Survive workflow](survive-workflow.md).

Optional owned-app collection follows this path: `surge_owned_app` links the C++ measurement library, writes complete range samples to an inherited pipe, and receives only Stop from the desktop. `native_stream.py` validates frames on a reader thread and retains at most 500 full samples. `native_integrity.py` applies the frozen local baseline registry and calculates per-sample coverage. Collection never modifies approvals.

The owned DLL declares bounded export pairs in a versioned read-only descriptor. C++ validates its PE layout and reports a complete partition of executable file-backed bytes into selected ranges and explicit exclusions. `integrity_manifest.py` independently verifies this partition at the import boundary. Approvals bind the entire versioned declaration; legacy approvals cannot authorize it. Snapshot retention also uses an encoded-byte budget so larger manifests remain replayable within the existing import limit. Whole-sample eviction stays visible as incomplete collection.

The native writer queue is bounded to 32 frames; sequence gaps carry transport-drop counts. Each sample carries process identity, UTC observation times and monotonic elapsed time. A clean ending accounts for trailing drops. The worker reports failed, stale, dropped or evicted evidence separately from measured range results. Missing observations cannot become clean comparisons.

Inspect copies the retained window into a normal dataset and analyzes it. The list and inspector therefore stay stable while collection continues. Stop ends capture and opens its last window. Export saves the current capture window; Save case saves the inspected investigation. The independent validation controller records actions separately and never supplies scenario labels to detection. See [native evidence](../native/README.md) for the protocol, scope and sampling limitations.

The Python process runs with the user's OS permissions. Isolation from the renderer reduces exposure, but it is not an operating-system sandbox for untrusted files. See the security notes for the trust boundary.
