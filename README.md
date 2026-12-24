# Surge

Surge records movement in a Windows game I built in Unreal Engine. I started with a problem I’d had writing incident reports. If someone questioned a speed alert, could I show them exactly where the extra distance came from?

I raised the walking speed for a scripted run in Survive. The player moved 20 cm in about 33 milliseconds. My rule allowed 16.17 cm. You can [check the extra 3.83 cm in the replay](https://seaboose.me/surge.html#step-3).

![Surge replay at 20.006 seconds. The selected step exceeded the walking limit, and the evidence panel points to records 689–692.](https://raw.githubusercontent.com/seaboose/security-portfolio/c9e6c949ea904e00722670135eb56d33e9c443e7/assets/work/surge-review.webp)

## Survival 9.3.4

I kept the [game rules](survival/9.3.4/) fixed while I tested bots that play from screenshots. I used to say I could trace every action to what the bot saw. There are gaps. In one forecast I had no saved image to check what the simulated bot saw when it decided to dodge. In Study 5 the game logged an attack order only when it accepted the click. Counting orders alone missed 23 attempts.

I checked the game records again with a separate program. It reproduced the recorded outcomes of 727 games across 190 starting seeds. In Study 3, checking how quickly the bot reused one ability gave the same answers as my whole detector, including the same false alarm. The human comparison games all came from one person.

[Corrections and results for all 22 studies](docs/survive-research/README.md) · [Why the simulation missed a fatal hit](docs/survive-research/README.md#the-missed-hook)

## Which version has the recording changes?

The Windows download is **0.4.5**. The desktop code on GitHub is the **0.4.6 candidate**. It includes [Play & record](docs/review-guide.md). The Survival 9.3.4 launcher in this repository runs separately and checks for incomplete recordings.

I’ve been working on a new Survival recording panel in my local development copy. It still carries the label 0.4.35-local.1, the same as the older installed copy. A refresh could leave a rename attached to the wrong session. During replay, a slow reply for second 2 could pull me back after I’d jumped to second 7. Both cases now have tests. Those changes haven’t shipped.

### Keeping the code readable

As I added the local recording controls, the workspace grew to 1,015 lines. I had to follow recording updates just to work out who moved the replay cursor. I moved recording updates and replay controls into separate files. The local workspace is now 266 lines. The [317-line workspace on GitHub](desktop/src/SurviveWorkspace.jsx) predates that work.

The same checks now cover all six local views. A file over 500 formatted lines or a function over 35 statements fails review. The replay test checks that the cursor stays at second 7 when the old reply arrives.

This is a work in progress. I tested the panel in a packaged app with simulated recordings. I still need to interrupt a real write and check what survives a restart. Future recordings need a way to match each click to the game’s reply, even when two clicks arrive together.

## C++ in Surge

In [Survive’s Unreal Engine code](unreal/SurgeMovementLab/Source/SurgeMovementLab/LabCharacter.cpp), `TickWalking` moves the player and `RecordEvent` logs the position and elapsed time. I used the dash timer in that same file to see [how two versions of the same rule compile to x64](https://github.com/seaboose/security-portfolio/tree/main/cases/survive-cooldown).

In a separate Windows experiment, I used the [C++ collector](native/code_range_collector.cpp) to compare selected bytes in my test DLL on disk and in memory. It also records which parts of the code it skipped.

## Late reports and the score

I ran [100 trials across five conditions](https://seaboose.me/#timing) in an earlier build of the game. In all 20 trials where Insight reported a file match in time, the game withheld the point. I deliberately delayed the same result in another 20 trials. The player kept the point every time.

[How I set up the test](docs/insight-score-study.md) · [Check the measurements](https://github.com/seaboose/Insight/blob/main/cases/surge-detection/README.md#recheck-the-numbers)

## Getting started

Download [Surge 0.4.5 for Windows](https://github.com/seaboose/Surge/releases/tag/v0.4.5), extract the full ZIP and run `Surge.exe`. Choose **Try Demo → Survive** to open the included example. The Windows app is unsigned.

For the 0.4.6 candidate, start the [guided replay](docs/review-guide.md) with **Review example**.

[Architecture](docs/architecture.md) · [Build and test](docs/development.md) · [Design decisions and AI use](docs/development-log.md) · [Security](SECURITY.md) · [License](LICENSE)
