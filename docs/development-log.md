# Surge development log

## December 25, 2026 · How I checked the local recorder after splitting the code

I used to ask Codex for the next feature and review the result in the app. A delayed reply that moved my replay cursor made me rethink that process. Separating recording from replay left 266 lines in the local workspace. I now check each of the six views and their dependencies against the same limits, including 500 formatted lines per file and 35 statements per function. A smaller file still needs a test for what it can change.

The test driver trusted Surge’s focus flag even when Windows had another application in front. Codex changed the driver to verify the actual window owner before starting a recording. The installed recorder then transferred focus to Survival on both attempts.

| Scripted round on 0.4.36-local.1 | Independent window check |
| --- | --- |
| First | Two different images shared a timestamp near shutdown. I kept the failed result. |
| Second | All 2,695 timestamps increased. The longest wait at the 21 scheduled observations was 3.662 ms against a 25 ms limit. |

For the second run I changed the minimum interval requested from Windows from 1 ms to 8 ms. The observer kept every update it received. The timing deadlines covered two seconds of a 39.75-second round. The test measured Windows capture timing. Physical display latency remains unknown.

Codex also interrupted a test writer in a disposable copy. Earlier verified rounds remained available. My [portfolio notes](https://seaboose.me/surge.html#ai-code-review) explain how this changed the way I review AI-assisted work. The Windows download and the desktop source on GitHub haven’t changed.

## December 24, 2026 · Which recording changes can I try from GitHub?

The recording panel I tested with simulated sessions is still in my local build. I compared the [version table](../README.md) with the available builds and checked the links to the public guides. The Windows download is 0.4.5. The desktop source here is the 0.4.6 candidate, and [Survival 9.3.4](../survival/9.3.4/) has a separate launcher. I still need to test an interrupted write in an installed update.

## December 23, 2026 · How often did the bot actually give an order?

Counting orders missed 23 attempted attack clicks in Study 5. Counting attacks in Study 12 overstated how often the bot made a new choice because an earlier order could start several attacks.

Codex helped me separate the local recording code from replay and check the archived results with a second reader. I kept the original scores in the [study corrections](survive-research/README.md) and identified the conclusions that depend on missing records.

## December 20, 2026 · What could the controller see?

I reproduced the bot’s decisions from saved images on six fresh seeds. Eight requests lacked timestamps, so I couldn’t measure their delay. I kept the Survival 9.3.4 mechanics fixed and reused the previous detector without retraining. [Study results](survive-research/README.md)

The recorder overflowed after 621 events in one Hard reference game. I kept the partial log and repeated that case. The [standalone launcher](../survival/9.3.4/play.py) checks for a complete recording even when the game exits normally. I tested the [source snapshot](../survival/9.3.4/) with an independent build and a scripted round.

## December 16, 2026 · Public x64 build

### Why did the package compile when a clean checkout failed?

I’d disabled tests for packaging. The default CMake build still requested files from a separate validation kit. After reproducing the failure on `9ea35bc`, I added a [public collector check](../native/collector_check.cpp) that reads my two lab DLLs. The private tests are optional and excluded from these results.

### Would I notice if importing a file started it?

The worker rejected a harmless executable and a copy with a JSONL extension while keeping a valid recording open. Neither triggered a launch event or left a marker. Starting the program deliberately produced both signals. Codex ran the [worker check](../checks/check_file_inspection.py) with Python 3.12.16 on Windows x64. I haven’t repeated it through the packaged file picker.

### Which results can someone repeat from GitHub?

I replayed ten matching readings across two ranges. A third range had no samples. I removed instructions that assumed the reader already had a local 0.4.6 comparison file. I haven’t run the [fair-play check](insight-score-study.md#planned-check-for-fair-play).

## December 15, 2026 · 0.4.6 candidate

### Does zooming change my citation?

E1 still opened Fire #24 after a restart, even though Hit #25 shares tick 123. I separated timeline gestures from event selection. The [desktop test](../checks/desktop-review.cjs) zooms with the mouse and seeks with the keyboard. Home moves the cursor to zero, before the attack. Returning to 2.050 seconds restores both events in the history.

I also removed an unused library callback and redundant drawing parameters. I kept the worker exports that external tools use. Codex rebuilt the preview and checked that replay could still open the original records after restart.

### Why did the first window take so long?

A worker took 7.3 seconds to answer a request with a five-second deadline. I raised the worker timeout to 30 seconds and kept a separate deadline for the window test. In a later run, the renderer took 19.6 seconds on first launch and 0.7 seconds on restart. I need a cold launch on another Windows installation before I can narrow down the cause.

### Which parts of report review did I automate?

Offline Edge displayed my sample markup literally and followed all three links to the correct events. Codex helped me change the interface and repeat the export checks. The driver supplied the save path and left the report in Draft. [My review notes](review-guide.md#what-have-i-checked-myself) distinguish this test from my earlier manual check.

## December 12, 2026 · Review errors in saved reports and recordings

### Can I trust a sentence because Surge verified the citation?

I tried the claim “The player reacted in 750 ms.” The warning at 1.300 seconds preceded the attack at 2.050 seconds by exactly that much. Neither record tells me when the player saw the warning or what prompted a movement.

The [report tests](../checks/test_report.py) reject a missing citation. To catch an unsupported inference, the reviewer can compare the claim with the original records beside it.

### What happens when I edit a reviewed report?

A review decision used to carry over to the next revision. Surge now [clears the check](../checks/report-review.test.mjs) when the wording changes. Rechecking evidence preserves unsaved text and keeps export disabled until I save the draft. A stale writer cannot overwrite a newer revision.

### Can a slow request overwrite a newer selection?

A background capture can finish without replacing the recording on screen. The [session tests](../checks/session-model.test.mjs) resolve requests out of order to check that only the current request can update the library or report an error.

### Why did I separate the saved profiles?

Two builds shared one profile. The older reader could open individual recordings but couldn’t interpret ten newer trials. Excluding them silently would have changed the study. I kept the original profile and used copies to check the two compatible recordings of 2,761 and 2,794 records. The Windows package performs no automatic migration.

### What could I verify with Ghidra?

Ten measurements agreed for my sample. The collector missed a third range, so I could only report its contents on disk. The [comparison](native-comparison.md) records that gap.

### How did I check tests written with Codex?

Codex could read the implementation while writing tests, so the same mistaken assumption could appear in both places. I compared the [source manifest](../scripts/source-files.txt) with the Git index and used a separate [scope test](../checks/desktop-scope.test.mjs) for desktop operations. When Windows denied a symbolic link, I checked the [earlier hosted run](https://github.com/seaboose/Surge/actions/runs/49052776773) to confirm the test reached the intended code.

On December 16, 2026 (UTC), the [Evidence review run](https://github.com/seaboose/Surge/actions/runs/49742129573) passed the Node and Python tests and the source release check on `7f79bff`. I still needed to try the native save dialog and review a recording of my own.
