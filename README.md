# Surge

I deliberately raised a scripted player’s walking speed in my Unreal Engine game to see whether I could explain the alert afterward. The [replay](https://seaboose.me/surge.html#step-3) showed a 20 cm step in 33.334 milliseconds. My rule allowed 16.167 cm, so the player had gone 3.83 cm too far.

I built Surge to record and replay gameplay on Windows. Anyone reviewing the alert can use the two positions to check my calculation. Those positions alone can’t establish why the player moved.

![Surge replay at 20.006 seconds. The selected step exceeded the walking limit, and the evidence panel shows the two positions from records 689 and 692.](https://seaboose.me/assets/work/surge-review.webp)

## Survival 9.3.4

In Study 5 I missed 23 attempted clicks because I counted only the orders the game accepted. Two fell within the periods I scored, and counting them changed one of those two classifications. The human recordings don’t contain equivalent click records, so I kept the original scores.

A separate program reproduced the recorded outcomes of 727 games across 190 starting seeds under the [frozen rules](survival/9.3.4/). Some of my explanations have changed. For example, a rule based only on how quickly a bot reused one ability reproduced all 23 decisions from Study 3, including the same false alarm. One person supplied the human comparison games.

[Revised findings for all 22 studies](docs/survive-research/README.md) · [How an extra dodge changed a forecast](docs/survive-research/README.md#the-missed-hook)

## Recording and replay by version

| Version | Recording and replay |
| --- | --- |
| [0.4.5 Windows download](https://github.com/seaboose/Surge/releases/tag/v0.4.5) | Extract the entire ZIP and run `Surge.exe`. Choose **Try Demo → Survive** for the included example. The app is unsigned. |
| [0.4.6 candidate on GitHub](desktop/src/SurviveWorkspace.jsx) | [Record a round](docs/survive-workflow.md#record-a-new-round) from **Play & record**. **Review example** opens the [guided replay](docs/review-guide.md). The [Survival 9.3.4 launcher](survival/9.3.4/play.py) runs separately and checks for incomplete recordings. |
| 0.4.36-local.1 on my workstation | I choose a dataset, difficulty and round count. The recorder checks which session a reply belongs to. I can reopen a verified round and export it after a restart. |

On my workstation, the [independent window check](docs/development-log.md) met all 21 timing deadlines during two seconds of one scripted round. I could replay the export offline, but I haven’t verified recovery on a second computer.

## C++ in Surge

In [Survive’s Unreal Engine code](unreal/SurgeMovementLab/Source/SurgeMovementLab/LabCharacter.cpp), `TickWalking` moves the player and `RecordEvent` logs the position and elapsed time. I used the dash timer in that same file to see [how two versions of the same rule compile to x64](https://github.com/seaboose/security-portfolio/tree/main/cases/survive-cooldown).

In a separate Windows experiment, I used the [C++ collector](native/code_range_collector.cpp) to compare selected bytes in my test DLL on disk and in memory. It also records which parts of the code it skipped.

## When a correct file match arrived too late

The player kept the point in all 20 trials where I delayed Insight’s file match. With the same result delivered on time, the game withheld the point in all 20 trials. These two conditions were part of a [100-trial experiment](https://seaboose.me/#timing) on an earlier build.

[How I set up the test](docs/insight-score-study.md) · [Check the measurements](https://github.com/seaboose/Insight/blob/main/cases/surge-detection/README.md#recheck-the-numbers)

[Architecture](docs/architecture.md) · [Build and test](docs/development.md) · [Development log](docs/development-log.md) · [Security](SECURITY.md) · [License](LICENSE)
