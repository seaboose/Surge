# Source guide

## How do I follow a single click?

Start with [Fire #24 and Hit #25](../demos/survive/standard-example.jsonl#L25-L26). The [history](../desktop/src/survive/ThreatTrace.jsx) renders one button per sequence. In [replay selection](../desktop/src/survive/useReplaySelection.jsx#L35-L45) an explicit sequence wins over the playback clock. Try changing that priority in a disposable checkout and [run the desktop test](development.md#check-a-packaged-app) against a rebuilt package. The same-tick pair makes a mistaken selection visible.

The [notebook](../desktop/src/survive/useInvestigation.jsx#L199-L209) sends the selected sequence when attaching a card. On return, the [resolver](../survive_investigations.py#L503-L533) checks the pinned source. The [report tests](../checks/test_report.py) cover both the round trip and a changed recording. Start there if the right row appeared in Review but the wrong evidence came back.

## What's in this checkout?

The repository contains the software implementation and its build support.
The [focused checks](../checks) run from this tree. The larger historical suite is separate. The Windows package contains the required runtimes, game and application
assets. Development tools and private recordings stay outside that package.

## Where would I look for a regression?

If dragging moves the cursor to the wrong time, start in [the overview hook](../desktop/src/survive/useTimelineOverview.jsx). It captures the chart geometry at pointer-down. [MarkerTimeline](../desktop/src/survive/MarkerTimeline.jsx) draws the visible interval and filters. Neither decides which record a citation stores.

```mermaid
flowchart LR
  A[Overview drag] -->|Time| B[Replay selection]
  C[Threat history click] -->|Exact sequence| B
  B --> D[Notebook card]
  D -->|Recording ID and sequence| E[Resolve on reopen]
```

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
The desktop uses Electron. Older development interfaces remain in the separate validation kit.

[The Windows builder](../scripts/build_windows_package.py) declares the runtime modules. [The source packager](../scripts/release_files.py) selects the files for publication. Read
[runtime release scope](runtime-release-scope.md) before changing either list.
The package manifest records the source commit and per-file fingerprints.
