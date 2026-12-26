# Surge

A scripted player walked 3.83 cm farther than my speed rule allowed. Surge traced the alert to two positions in the [replay](https://seaboose.me/surge.html#step-3). The player covered 20 cm in 33.334 milliseconds, when the limit for that interval was 16.167 cm.

I built Surge on Windows to practice investigating alerts from my Unreal Engine game. In this run I knew the cause because I’d changed the walking speed myself. The same two positions from someone else’s game would establish the distance, but they couldn’t tell me why the player moved that far.

![Surge replay at 20.006 seconds. The selected step exceeded the walking limit, and the evidence panel points to records 689–692.](https://raw.githubusercontent.com/seaboose/security-portfolio/c9e6c949ea904e00722670135eb56d33e9c443e7/assets/work/surge-review.webp)

## Survival 9.3.4

Counting accepted orders missed 23 attempted clicks in Study 5. Only two fell inside the time periods I scored. When I counted the omitted attempt in each of those periods, one of the two classifications changed. The human recordings don’t contain equivalent click records, so I kept the original scores.

A separate program reproduced the recorded outcomes of 727 games across 190 starting seeds under the [frozen rules](survival/9.3.4/). Some of my explanations have changed. For example, a rule based only on how quickly a bot reused one ability reproduced all 23 decisions from Study 3, including the same false alarm. One person supplied the human comparison games.

[Revised findings for all 22 studies](docs/survive-research/README.md) · [How an extra dodge changed a forecast](docs/survive-research/README.md#the-missed-hook)

## How I review AI-generated code

When I started Surge, I gave AI models a feature to build and left most of the design decisions open. I wanted to see how the code would hold up as I added features. By the time a late recording update pulled the replay cursor from second 7 back to second 2, both features shared a 1,015-line file.

I worked with Codex to separate recording from playback. Now I decide which component can update each value and ask for a test that fails on the old behavior. The replay test delivers the old reply last and checks that the cursor stays at second 7. The same [readability limits](docs/development-log.md) apply to all six local views and the code they share.

That approach also changed how I test security tools. My first check for a file reader verified the bytes it returned and missed that it launched the file. I now [test for unintended execution](native/README.md) as well.

## Which version has the recording changes?

| Version | Recording and replay |
| --- | --- |
| [0.4.5 Windows download](https://github.com/seaboose/Surge/releases/tag/v0.4.5) | Extract the entire ZIP and run `Surge.exe`. Choose **Try Demo → Survive** for the included example. The app is unsigned. |
| [0.4.6 candidate on GitHub](desktop/src/SurviveWorkspace.jsx) | **Play & record** starts a session. **Review example** opens the [guided replay](docs/review-guide.md). The [Survival 9.3.4 launcher](survival/9.3.4/play.py) runs separately and checks for incomplete recordings. |
| 0.4.36-local.1 on my workstation | The recorder checks which session a reply belongs to. I can reopen a verified round and export it after a restart. |

The local build is stable enough for my next simulator test. In one scripted round, the [independent window check](docs/development-log.md) met all 21 timing deadlines. The exported replay matched all 2,386 positions and 597 images offline. I haven’t verified recovery on a second computer.

## C++ in Surge

In [Survive’s Unreal Engine code](unreal/SurgeMovementLab/Source/SurgeMovementLab/LabCharacter.cpp), `TickWalking` moves the player and `RecordEvent` logs the position and elapsed time. I used the dash timer in that same file to see [how two versions of the same rule compile to x64](https://github.com/seaboose/security-portfolio/tree/main/cases/survive-cooldown).

In a separate Windows experiment, I used the [C++ collector](native/code_range_collector.cpp) to compare selected bytes in my test DLL on disk and in memory. It also records which parts of the code it skipped.

## When a correct file match arrived too late

The player kept the point in all 20 trials where I delayed Insight’s file match. With the same result delivered on time, the game withheld the point in all 20 trials. These two conditions were part of a [100-trial experiment](https://seaboose.me/#timing) on an earlier build.

[How I set up the test](docs/insight-score-study.md) · [Check the measurements](https://github.com/seaboose/Insight/blob/main/cases/surge-detection/README.md#recheck-the-numbers)

[Architecture](docs/architecture.md) · [Build and test](docs/development.md) · [Design decisions and AI use](docs/development-log.md) · [Security](SECURITY.md) · [License](LICENSE)
