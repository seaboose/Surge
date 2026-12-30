# Surge development log

On December 25, the Windows download was 0.4.5 and the desktop source was the 0.4.6 candidate. Only my local build had the newer recording panel. For the December 20 controller comparison, I kept the game mechanics fixed in [Survival 9.3.4](../survival/9.3.4/), which has its own launcher.

## December 25, 2026 — A late reply moved the replay cursor

### Separating recording from replay

A late recording update moved the replay cursor back to second 2 after I’d jumped to second 7. With recording and playback separate, the regression test delivers the old reply last and checks that the cursor stays at second 7.

I apply the same readability limits to all six local views and their dependencies, including 500 formatted lines per file and 35 statements per function. When Codex interrupted a test writer in a disposable copy, earlier verified rounds stayed available.

### Windows focus and recording times in 0.4.36-local.1

The test driver trusted Surge’s focus flag even when another application was in front. Codex changed it to check the actual window owner before starting a recording. Survival then came to the front on both attempts.

Two different images shared a timestamp near shutdown, so the first timing check failed. For the second round I raised the minimum capture interval in Windows from 1 ms to 8 ms and kept every update I received. Over two seconds of that round, the longest wait across 21 scheduled observations was 3.662 ms against a 25 ms limit. Physical display latency remains unknown.

## December 24, 2026 — Separating the local recorder from the public builds

I’d tested the recording panel with simulated sessions, but a reader following the download link would get a different build. I checked the [version table](../README.md) against the available packages and guides. An interrupted write in an installed update remained untested.

## December 23, 2026 — Counting attacks distorted how often the bot chose to act

Counting accepted orders in Study 5 missed 23 attempted clicks. Counting attacks in Study 12 made the opposite mistake because one earlier order could start several attacks. Codex helped me check the archive with a second reader. I kept the original scores alongside the [corrected interpretations](survive-research/README.md) so readers can see which conclusions depend on missing records.

## December 20, 2026 — Eight missing timestamps limited the replay

I reproduced the controller’s decisions from saved images on six fresh seeds with the previous detector unchanged. Eight requests had no timestamps, so I couldn’t measure their delay. The [study results](survive-research/README.md) keep that limitation with the comparison.

One Hard reference game exited normally even though its recorder overflowed after 621 events. I kept the partial log and repeated that case. The [standalone launcher](../survival/9.3.4/play.py) checks that a recording is complete, and I tested the [source snapshot](../survival/9.3.4/) with an independent build and a scripted round.

## December 16, 2026 — A clean x64 checkout exposed a private dependency

### The package had skipped the failing tests

I’d disabled tests for packaging, which hid the default CMake build’s dependency on a private validation kit. After reproducing the failure on `9ea35bc`, I added a [public collector check](../native/collector_check.cpp) for my two lab DLLs. The optional private tests are outside these results.

### Checking whether an import started a program

In the [Windows x64 check](../checks/check_file_inspection.py) that Codex ran, the worker kept a valid recording open while it rejected a harmless executable and a copy with a JSONL extension. Neither file triggered a launch event or left a marker, but a deliberate launch produced both signals. I still need to try the packaged file picker.

### Reproducing the public example

The walkthrough assumed readers already had my local comparison file, so I removed that dependency. The [fair-play check](insight-score-study.md#planned-check-for-fair-play) remains open. [Build and test results for `7f79bff`](https://github.com/seaboose/Surge/actions/runs/49742129573)

## December 15, 2026 — Keeping a citation attached to the right event in 0.4.6

### Fire and Hit shared tick 123

After a restart, citation E1 still opened Fire #24 even though Hit #25 shared its tick. My [desktop test](../checks/desktop-review.cjs) had pressed Home, which moved the cursor to zero, before the attack existed. Returning to 2.050 seconds brought both events back into view. I separated zoom and seek gestures from event selection so either one could change the view without changing the citation.

### A five-second deadline cut off a working launch

The worker took 7.3 seconds to answer, so I raised its timeout to 30 seconds and kept a separate deadline for the window test. On a later run, the renderer took 19.6 seconds to open and 0.7 seconds to restart. A cold launch on another Windows installation would help narrow down the cause.

### What the export test covered

Offline Edge showed the sample markup literally and followed all three links to the correct events. The driver supplied the save path and left the report in Draft, so the native save dialog still needed a manual check. I kept the [earlier walkthrough](review-guide.md#my-manual-review-and-the-automated-checks) separate.

## December 12, 2026 — A valid citation could still support a bad claim

### The missing part of a 750 ms reaction

I tried the claim “The player reacted in 750 ms.” The warning at 1.300 seconds and the attack at 2.050 seconds were exactly that far apart. Neither record showed when the player saw the warning or what prompted a movement.

The [report tests](../checks/test_report.py) reject a missing citation. A reviewer still has to compare the sentence with the evidence. When the wording changes, Surge [clears the earlier decision](../checks/report-review.test.mjs). Rechecking preserves unsaved text and keeps export disabled until I save. The [session tests](../checks/session-model.test.mjs) deliver replies out of order to catch a stale update or error.

### An older reader would have skipped ten trials

When two builds shared a profile, the older reader could open individual recordings but couldn’t interpret ten newer trials. Silently dropping them would have changed the study, so I preserved the original profile and checked the two compatible recordings on copies. The Windows package leaves migration to the user.

### Checking Codex’s assumptions against separate evidence

Codex saw the implementation while writing tests, so both could repeat the same mistake. I compared the [source manifest](../scripts/source-files.txt) with the Git index and used a [separate test](../checks/desktop-scope.test.mjs) for desktop operations. When Windows denied a symbolic link, I checked that the [hosted run](https://github.com/seaboose/Surge/actions/runs/49052776773) had reached the intended code.

The [Ghidra comparison](native-comparison.md) had a different limit. Ten measurements agreed, but the collector missed a third range. For that range I could only describe the bytes on disk.
