# How I tested a claim about one hit

## December 23, 2026 · How often did the bot actually give an order?

In Study 5 the bot sent 23 attack clicks that never became orders. In Study 12 the opposite happened. An earlier order kept starting attacks. Counting the attacks overstated how often the bot made a new choice.

I used Codex to help split the local recording and replay code and to check the archived results with a separate reader. The [study corrections](survive-research/README.md) keep the original scores and explain where a different interpretation fits the same records. The desktop source on GitHub is still the 0.4.6 candidate. I haven’t tested the new panel in an installed update.

## December 20, 2026 · What could the controller see?

I froze the mechanics in Survival 9.3.4 so I could compare controllers against the same rules. In the six-seed test I could reproduce the decisions from saved images. Eight requests lacked a timestamp, which limits what I can say about their timing. One Hard reference recording overflowed after 621 events. I retained the partial log and repeated the reference case. The [standalone launcher](../survival/9.3.4/play.py) checks for a complete recording.

I tested the [source snapshot](../survival/9.3.4/) with an independent build and scripted round. The new study uses six fresh seeds and the previous detector without retraining. [Results and limitations](survive-research/README.md)

## December 16, 2026 · Public x64 build

- **Build** — Why did the package compile when a clean checkout failed?

  I had turned testing off for packaging. The default CMake build still requested files from a separate validation kit. I reproduced the failure on `9ea35bc` and added a [public collector check](../native/collector_check.cpp) that reads my two lab DLLs. The private checks are opt-in. I left them out of these results.

- **Inspection** — Would I notice if importing a file started it?

  Codex ran my [worker check](../checks/check_file_inspection.py) with Python 3.12.16 on Windows x64. A valid record stayed open when the worker rejected an executable and a copy named as JSONL. Neither produced a launch event or marker. Running the harmless program deliberately afterward produced both. This checks the worker import path. I haven't repeated it through the packaged file picker.

- **Reproduction** — What can someone repeat from GitHub?

  I replayed the public comparison. Ten readings agreed across two ranges. The third had no samples. I removed instructions that assumed readers had a local 0.4.6 comparison file. My [fair-play check](insight-score-study.md#planned-check-for-fair-play) is still a plan.

I built Surge to learn how to check a gameplay claim against a recording. My first mistake was assuming a timestamp identified a single event.

## December 15, 2026 · 0.4.6 candidate

- **Maintenance** — What could I remove safely?

  I removed an unused library callback and redundant drawing parameters. I kept the worker exports used by external tools. Codex rebuilt the preview and checked that replay still opened the original records after restart.

- **Replay selection** — Does zooming change my citation?

  I separated the timeline gestures from the selected event. Fire #24 and Hit #25 share tick 123. The [desktop test](../checks/desktop-review.cjs) now zooms with the mouse and seeks with the keyboard. Home moves the cursor to zero, where the attack has no history. Returning to 2.050 seconds makes both events available again. After restart, E1 still opened #24.

- **Startup** — Why did the first window take so long?

  A worker once took 7.3 seconds to answer a five-second deadline. I allowed 30 seconds for the worker and kept a separate timeout for the window test. In a later run the renderer was ready after 19.6 seconds on first launch and 0.7 seconds on restart. Those are two observations on one PC. I still need a cold launch on another Windows installation to narrow down the cause.

- **Report review** — Which checks could I automate?

  I used Codex to change the interface and repeat the export checks. Offline Edge displayed the sample markup literally and followed all three links to the correct events. The driver supplied the save path. I left the report in Draft. [My review notes](review-guide.md#what-have-i-checked-myself) distinguish this run from my earlier manual check.

## December 12, 2026 · Design decisions

### Can I trust a sentence because Surge verified the citation?

I tried the claim “The player reacted in 750 ms.” The warning came at 1.300 seconds and the attack fired at 2.050 seconds. Neither record says when the player saw the warning or what prompted a movement.

The [report tests](../checks/test_report.py) reject a missing citation. A sentence with a valid citation can still make a false inference. I show the original records beside the claim so a reviewer can challenge it.

### What happens when I edit a reviewed report?

I found that a review decision could follow an edit into a new revision. Surge now [clears the check](../checks/report-review.test.mjs) when the wording changes. Rechecking evidence preserves unsaved text and keeps export disabled until the draft is saved. A stale writer cannot overwrite a newer revision.

### Can a slow request overwrite a newer selection?

I separated recording from replay so a background capture could finish without replacing the recording on screen. The [session tests](../checks/session-model.test.mjs) resolve requests out of order. Only the current request can update the library or report an error.

### Why did I separate the saved profiles?

Two builds shared one profile. The older reader could open individual recordings but could not interpret ten newer trials. Excluding those trials silently would have changed the study. I kept the original profile and used copies to check the two compatible recordings of 2,761 and 2,794 records. The Windows package performs no automatic migration.

### Why keep Ghidra outside the application?

I used it to check a sample I own. Ten measurements agreed, but the collector missed a third range. The [comparison](native-comparison.md) records that gap. File contents alone cannot tell me what happened at runtime.

### What did Codex miss?

Codex could read the implementation while writing tests. A mistaken assumption could appear on both sides. I checked the [source manifest](../scripts/source-files.txt) against the Git index and kept [desktop operations](../checks/desktop-scope.test.mjs) under a separate scope test. After Windows denied a symbolic link, I checked the [earlier hosted run](https://github.com/seaboose/Surge/actions/runs/49052776773) to confirm that the test reached the intended code. At that point I still needed a CI run for the candidate.

**December 16, 2026 (UTC) follow-up.** The [Evidence review run](https://github.com/seaboose/Surge/actions/runs/49742129573) passed the Node and Python tests and the source release check on `7f79bff`. I still need to try the native save dialog and review a recording of my own.
