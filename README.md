# Surge

I wanted hands-on practice with detection engineering. I’ve always enjoyed competitive gaming, so I started with my own gameplay. Surge records movement on Windows and lets me trace an alert back to the events that triggered it.

When I wrote incident reports, I struggled to explain what I’d seen to someone who wasn’t there. For a speed alert, I wanted to be able to point to the two positions I’d used in the calculation.

I changed the walking speed for a scripted run in Survive, my Unreal Engine test environment. The player moved 20 cm in about 33 milliseconds. My rule allowed 16.17 cm. The difference was 3.83 cm.

[Replay and speed calculation](https://seaboose.me/surge.html)

![Surge replay at 20.006 seconds. The selected step exceeded the walking limit, and the evidence panel points to records 689–692.](https://raw.githubusercontent.com/seaboose/security-portfolio/c9e6c949ea904e00722670135eb56d33e9c443e7/assets/work/surge-review.webp)

## Survival 9.3.4

I froze the mechanics of [Survival, my Unreal Engine game mode](survival/9.3.4/), to collect better data for AI behavioral analysis. Each action links back to the image the controller saw. That lets me check when the AI raised its shield separately from whether it blocked a hit.

Across six fresh Easy seeds, the unchanged detector flagged all 18 AI rounds without direct movement and missed all 12 that used it. This small study shows how strongly the result depended on play style.

[Study results and a script to check them](docs/survive-research/README.md)

## C++ in Surge

In [Survive’s Unreal Engine code](unreal/SurgeMovementLab/Source/SurgeMovementLab/LabCharacter.cpp), `TickWalking` moves the player and `RecordEvent` logs the position and elapsed time. I used the dash timer in that same file to see [how two versions of the same rule compile to x64](https://github.com/seaboose/security-portfolio/tree/main/cases/survive-cooldown).

In a separate Windows experiment, I used the [C++ collector](native/code_range_collector.cpp) to compare selected bytes in my test DLL on disk and in memory. It also records which parts of the code it skipped.

## Late reports and the score

I ran [100 trials across five conditions](https://seaboose.me/#timing) in an earlier build of the game. In all 20 trials where Insight reported a file match in time, the game withheld the point. I deliberately delayed the same result in another 20 trials. The player kept the point every time.

[How I set up the test](docs/insight-score-study.md) · [Check the measurements](https://github.com/seaboose/Insight/blob/main/cases/surge-detection/README.md#recheck-the-numbers)

## Getting started

Download [Surge 0.4.5 for Windows](https://github.com/seaboose/Surge/releases/tag/v0.4.5), extract the full ZIP and run `Surge.exe`. Choose **Try Demo → Survive** to open the included example. The Windows app is unsigned.

The desktop source on `main` is the 0.4.6 candidate. The Survival 9.3.4 research project builds separately. Its [guided replay](docs/review-guide.md) starts with **Review example**.

[Architecture](docs/architecture.md) · [Build and test](docs/development.md) · [Design decisions and AI use](docs/development-log.md) · [Security](SECURITY.md) · [License](LICENSE)
