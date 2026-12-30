# Surge development log

## December 25, 2026 — A late reply moved the replay cursor

A late recording update sent me back to second 2 after I’d jumped to second 7. With recording and playback separate, the regression test delivers that reply last. The cursor stays at 7.

Verified rounds survived an interrupted write in a disposable copy. I haven’t tested that failure during an installed update.

All six local views and their dependencies share the same readability limits, including 500 formatted lines per file and 35 statements per function.

### Windows focus and timing in 0.4.36-local.1

Surge reported that it had focus while another window was in front. Codex changed the test driver to check the window owner. Survival came to the front on both attempts.

Two images shared a timestamp near shutdown. For round two, I raised the minimum capture interval from 1 ms to 8 ms and kept every update. Across 21 scheduled observations in two seconds, the longest wait was 3.662 ms against a 25 ms limit. Physical display latency remains unknown.

## December 24, 2026 — Only the local build had the newer recording panel

I’d tested the new panel with simulated sessions. Readers still had the [0.4.5 Windows download or 0.4.6 source candidate](../README.md).

## December 23, 2026 — One order could start several attacks

I missed 23 attempted clicks in Study 5 by counting only accepted orders. In Study 12, I made the opposite mistake. Each attack counted as a fresh decision, even when the bot was still following an earlier order. The [corrected interpretations](survive-research/README.md) sit beside the original scores.

## December 20, 2026 — Eight requests lacked timestamps

With the detector and [Survival 9.3.4](../survival/9.3.4/) mechanics unchanged, I reproduced the controller’s decisions from saved images on six fresh seeds. I couldn’t measure the delay for eight requests in the [comparison](survive-research/README.md).

One Hard game exited normally despite a recorder overflow after 621 events. I kept the partial log and repeated the case. The [standalone launcher](../survival/9.3.4/play.py) checks for incomplete recordings. I tested the [source snapshot](../survival/9.3.4/) with an independent build and a scripted round.

## December 16, 2026 — Packaging hid a private dependency

My package built because I’d disabled tests. A clean x64 checkout still needed my private validation kit for the default CMake build. I reproduced the failure on `9ea35bc` and added a [public check](../native/collector_check.cpp) for both lab DLLs. The [x64 results for `7f79bff`](https://github.com/seaboose/Surge/actions/runs/49742129573) exclude the optional private tests.

The [worker](../checks/check_file_inspection.py) kept a recording open while it rejected a harmless executable and a copy with a JSONL extension. Neither import triggered a launch event or left a marker. A deliberate launch produced both signals. I still need to repeat the check with the packaged file picker.

I removed the walkthrough’s dependency on my local comparison file. The [fair-play check](insight-score-study.md#planned-check-for-fair-play) remains open.

## December 15, 2026 — Two events shared tick 123 in 0.4.6

After a restart, citation E1 still opened Fire #24 even though Hit #25 shared the tick. My [desktop test](../checks/desktop-review.cjs) had pressed Home, returning to zero before either event. Seeking to 2.050 seconds revealed both. I separated zoom and seek from event selection so changing the view preserves the citation.

### A five-second timeout cut off a working launch

The worker took 7.3 seconds to reply, so I raised its timeout to 30 seconds and kept a separate window deadline. The renderer later took 19.6 seconds to open and 0.7 seconds to restart. A cold launch on another Windows installation remains untested.

Offline Edge displayed the sample markup literally and opened all three event links. The driver supplied the save path and left the report in Draft, so the native dialog still needs testing. I kept the [earlier walkthrough](review-guide.md#my-manual-review-and-the-automated-checks) separate.

## December 12, 2026 — A citation couldn’t establish reaction time

I could cite the warning at 1.300 seconds and the attack at 2.050 seconds. That put the events 750 ms apart. I still couldn’t tell when anyone saw the warning or what prompted the movement.

[Report tests](../checks/test_report.py) catch missing citations. A reviewer has to judge the claim. Editing it [clears the decision](../checks/report-review.test.mjs). Rechecking preserves unsaved text and blocks export until I save. [Session tests](../checks/session-model.test.mjs) cover late replies and errors.

### An older reader would have skipped ten trials

Two builds shared a profile. The older reader opened individual recordings but couldn’t interpret ten newer trials. I preserved the original and checked the two compatible recordings on copies. The Windows package leaves migration to the user.

### Where the checks fell short

Codex saw the implementation while writing tests, so both could share a mistake. I compared the [source manifest](../scripts/source-files.txt) with the Git index and [checked desktop operations separately](../checks/desktop-scope.test.mjs). When Windows blocked a symbolic link, I checked that the [hosted test](https://github.com/seaboose/Surge/actions/runs/49052776773) reached the intended code.

Ten measurements agreed in the [Ghidra comparison](native-comparison.md). For a third range the collector missed, I could describe only the bytes on disk.

---

Codex also ran the import and interrupted-write checks and helped me cross-check the study archive with a second reader.
