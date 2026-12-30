# Attach Survive evidence to a report and verify it on return

A verified card matched its source when Surge checked it. The author still has to justify the claim it supports. For example, a recorded interval can establish how far the player moved without establishing why.

## Attach an exact event or movement interval

Open `Surge.exe` in the standalone product or `Start-Surge.cmd` in development. In the 0.4.6 candidate, choose **Review example** or **Play & record**. Live recording can continue while you review saved evidence.

1. Open a finalized recording and select an event or movement-rule interval.
2. Choose **Add selection to investigation**. A clean open report receives the card immediately. Otherwise Surge pins the moment while you create or choose a report, or finish unsaved edits. Moving the replay leaves that request intact. Duplicate selections add no revisions.
3. For a new investigation, supply a title and local author label. Write the question and observations. Explain alternative interpretations, your conclusion and any limits or next steps.
4. Insert references such as `[E1]` from the cards. In the saved narrative, following a verified reference restores the source recording and exact record at the selected game time, including the movement rule where applicable.
5. Save a revision with a reason. Use **Resume report** on Home to open the latest available report.

## What the review box certifies

The editor requires a question and conclusion, verified sources and valid citations covering every card. An empty report has no verified references. Select the box only after checking each claim against its source. Editing the narrative or revision reason resets the editor to Draft. Attaching evidence also starts a draft.

The author label is a local assertion. It cannot authenticate the reviewer or establish recording completeness. You can review a partial recording if the report acknowledges the gap. [Try the manual check on GitHub](https://github.com/seaboose/Surge/blob/main/docs/review-guide.md).

## Source changes and revision history

Each evidence card stores the selected record and any applicable interval endpoints and rule. It includes session and profile identifiers, recording completeness and fingerprints of the source, profile, policy and analysis inputs. The recording service supplies those facts. Editing the prose leaves measurements, study labels, policies and findings unchanged.

Opening a report checks its revision chain and source bindings. If a recording is missing, changed or incompatible, the original snapshot remains readable with a warning. Surge blocks replay navigation when it cannot verify the source. It returns the replay and selected evidence together so a different copy cannot load between calls.

Every save creates a revision. Earlier revisions are read-only and show the author label, time and reason for the change. A stale save from another window fails without discarding typed text. Before switching reports or leaving the workspace, you can discard unsaved edits or keep editing. Local hashes reveal inconsistencies but cannot prevent the machine owner from altering evidence.

## Export a selected revision as offline HTML

The export preserves selected snapshots. To repeat the full analysis, keep the original recording and the matching analysis version. The static file reflects verification at export time and cannot detect later source changes.

| Report state | Effect on export |
| --- | --- |
| Saved draft, incomplete review or missing citation | Export proceeds with warnings. |
| Unsaved changes or an unknown citation ID | Resolve the problem before exporting. |
| Destination file already exists | Choose a new file. Surge cannot overwrite the existing report. |

**Report readiness** checks the saved text and sources, including the question and conclusion, citation coverage and author review. **Recheck evidence** updates verification without discarding typed notes. Export verifies sources again before opening the save dialog.

The self-contained HTML includes the author’s text and linked evidence, measured facts, an interval diagram where available, warnings, revision history through the selected revision and an expandable JSON appendix. It escapes markup and uses no scripts or external resources. Check the selected snapshots before sharing the file.

## Local storage limits and interrupted saves

| Item | Location or limit |
| --- | --- |
| Standalone | `%APPDATA%/surge-desktop/Survive/Investigations/<id>/<revision>.json` |
| Development | `unreal/SurgeMovementLab/Saved/Investigations/<id>/<revision>.json` |
| Evidence | 32 cards from up to eight recordings |
| Revision history | 256 revisions, 384 KiB each, 16 MiB total |
| Investigations | 256 |

Surge flushes a complete staged revision before publishing it with an exclusive operation. It rejects filesystems that cannot prevent overwrites. Interrupted attempts remain visible when listing or opening reports. If you reach a limit, earlier data stays intact. Start a separate investigation when needed.

The report editor stores its work locally, separate from the recorder and legacy cases. Authors write their own conclusions and exchange exported files because the editor does not support simultaneous online collaboration. Editing requires no game rebuild, remote service, AI credentials or extra installation.
