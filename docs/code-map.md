# Source guide

The repository contains the software implementation and its build support.
The [focused checks](../checks) run from this tree. The larger historical suite is separate. The Windows package contains the required runtimes, game and application
assets. Development tools and private recordings stay outside that package.

## Where would I look for a regression?

- A late recording list or mixed capture belongs in [useRecordingSession](../desktop/src/survive/useRecordingSession.jsx). Its [session model](../desktop/src/survive/session-model.mjs) has [tests that force stale responses](../checks/session-model.test.mjs).
- The clock may land on a different event at the same time. [useReplaySelection](../desktop/src/survive/useReplaySelection.jsx) owns the exact sequence. [ReplayView](../desktop/src/survive/ReplayView.jsx) draws that selection and [SessionPanels](../desktop/src/survive/SessionPanels.jsx) displays the recorder.
- [useInvestigation](../desktop/src/survive/useInvestigation.jsx) owns the editable copy and the saved revision. The [picker](../desktop/src/survive/InvestigationPicker.jsx) starts or opens the report. [Evidence](../desktop/src/survive/ReportEvidence.jsx), [history](../desktop/src/survive/RevisionHistory.jsx) and [export](../desktop/src/survive/ReportExport.jsx) each display the same report state.
- Follow [the desktop walkthrough](../checks/desktop-review.cjs) if the failure crosses a screen boundary. It opens an earlier revision and checks that refreshing verification leaves a new unsaved sentence intact.

## Follow one investigation

| Stage | Source | Responsibility |
| --- | --- | --- |
| Start the interface | `desktop/src/main.jsx`, `case-workspace/App.jsx` | Start React and own shared case state. |
| Cross the desktop boundary | `desktop/preload.cjs`, `boundary.cjs`, `main.cjs` | Validate allowed operations; supply paths through native dialogs. |
| Dispatch a request | `desktop_worker.py`, `desktop_*.py` | Check source/revision identity before calling domain handlers. |
| Analyze evidence | `engine.py`, `native_integrity.py` | Parse bounded inputs, apply rules and distinguish missing evidence. |
| Record an owned game | `survive_workspace.py`, `survive_runtime.py`, `survive_capture.py` | Coordinate launch, data locations and exact recording bytes. |
| Derive movement constraints | `unreal/SurgeMovementLab/telemetry/prepare_v3.py` | Turn game observations into rule inputs using reviewed profiles. |
| Review a moment | `desktop/src/SurviveWorkspace.jsx`, `survive/` | Keep replay, timeline and exact source selection aligned. |
| Explain and export | `desktop/src/SurviveInvestigations.jsx`, `survive_investigations.py` | Preserve report revisions and verify evidence citations. |
| Compare trials | `survive_study.py`, `evaluation.py` | Keep independent labels outside detection and expose coverage limits. |

`case-workspace/` and `survive/` in the table are beneath `desktop/src/`.
Controllers own coordinated state; focused views receive that state and callbacks.
Backend handlers share one Workspace and do not import their dispatcher.

The game source is under `unreal/SurgeMovementLab/Source/SurgeMovementLab`.
Start with `LabPlayerController.cpp` for commands, `LabCharacter.cpp` for movement
and capture, `SurviveSim.h` for shared rules, and `SurviveAttackDirector.cpp` for
threat scheduling. The separate native demo starts at `native/owned_app.cpp` and
`native/code_range_collector.cpp`; `native_stream.py` validates its bounded stream.

## Compatibility and packaging

The v3 movement adapter imports helpers from `prepare.py` and `prepare_v2.py`.
Those files are active dependencies, not duplicate obsolete implementations.
Both native DLL versions support owned demonstrations and baseline approval.
The product interface uses Electron; development-only compatibility interfaces
are retained in the separate validation kit.

`scripts/build_windows_package.py` declares runtime modules;
`scripts/release_files.py` selects publishable source. Read
[runtime release scope](runtime-release-scope.md) before changing either list.
The package manifest records the source commit and per-file fingerprints.
