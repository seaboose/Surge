# Surge

I built Surge to record gameplay on Windows and trace an alert back to the events that triggered it.

I deliberately sped up a scripted character in my game. In the [replay](https://seaboose.me/surge.html#step-3), the character moved 20 cm in 33.334 milliseconds. My walking rule allowed 16.167 cm. You can check the 3.83 cm difference from the two recorded positions, but those positions alone can’t establish intent.

![Surge shows the two positions from records 689 and 692 at 20.006 seconds.](https://seaboose.me/assets/work/surge-review.webp)

## Recording and replay by version

| Build | Where to start |
| --- | --- |
| [0.4.5 Windows download](https://github.com/seaboose/Surge/releases/tag/v0.4.5) | Extract the entire ZIP, run `Surge.exe` and choose **Try Demo → Survive**. The app is unsigned. |
| [0.4.6 source candidate](desktop/src/SurviveWorkspace.jsx) | Choose **Review example** for the [guided replay](docs/review-guide.md) or **Play & record** to [record a round](docs/survive-workflow.md#record-a-new-round). |

## Survival 9.3.4

In Study 22, my simulator predicted an extra dodge that took the bot clear of a hook. [The recording showed a fatal hit](docs/survive-research/README.md#the-missed-hook).

[Review all 22 studies](docs/survive-research/README.md) · [Game files](survival/9.3.4/) · [Standalone launcher](survival/9.3.4/play.py)

## C++ in Surge

[Survive’s movement code](unreal/SurgeMovementLab/Source/SurgeMovementLab/LabCharacter.cpp) records the character’s position and elapsed time. I also used its dash timer to [compare two x64 builds](https://github.com/seaboose/security-portfolio/tree/main/cases/survive-cooldown).

<a name="when-a-correct-file-match-arrived-too-late"></a>

[Windows collector](native/code_range_collector.cpp) · [Scoring experiment with Insight](docs/insight-score-study.md) · [Architecture](docs/architecture.md) · [Build and test](docs/development.md) · [Development log](docs/development-log.md) · [Security](SECURITY.md) · [License](LICENSE)
