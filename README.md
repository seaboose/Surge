# Surge

I wanted to understand what a game can actually tell me about a player's movement. I built Surge so I could change one thing in a game I control, record a round and go back to the exact step that caught my attention.

[Read the example report](https://seaboose.github.io/Surge/Example/report.html) · [Take the screenshot tour](https://seaboose.github.io/Surge/) · [Download 0.4.5 for Windows x64](https://github.com/seaboose/Surge/releases/download/v0.4.5/Surge-0.4.5-Windows-x64.zip)

## Why did Surge flag this step?

At **20.006 seconds** in a controlled test, the player moved **20.000 cm**. The walking rule allowed **16.167 cm**. Follow [E1 in the draft report](https://seaboose.github.io/Surge/Example/report.html#E1) to see the evidence for records 689–692.

![Surge reviewing the controlled movement interval at 20.006 seconds](https://seaboose.github.io/Surge/assets/review.png)

I deliberately changed the speed for this run. Before comparing distances, I need to know whether the player was walking at both ends of the interval. A dash between samples would change the answer. The [eligibility check](unreal/SurgeMovementLab/telemetry/prepare_v2.py#L135-L143) shows which intervals count. This example can't tell me how often the rule would flag ordinary play.

## How can I try the same check?

You can [watch the recorded demo](https://seaboose.me/investigation/#recorded-tour) or extract the full ZIP from the [0.4.5 release](https://github.com/seaboose/Surge/releases/tag/v0.4.5) and open **Surge.exe**. The build is unsigned. In **Try Demo → Survive**, open the example or record a round. Pick a moment on the timeline and attach it to an investigation. **Attached as E1** opens the first evidence card. Use **Back to replay** to check the moment before exporting the report.

## If I send someone a report, can they check my work?

Start with the [code walkthrough](https://seaboose.github.io/Surge/ENGINEERING.html). The [citation resolver](survive_investigations.py#L500-L530) is where I check whether the original evidence still matches a saved card. I can check that the record matches and still be wrong about what the player did.

[User guide](docs/survive-workflow.md) · [Build from source](docs/development.md) · [Security boundaries](SECURITY.md) · [License](LICENSE) · [Notices](NOTICE.md)

I use Codex to help with implementation and automated tests. One question I want a reader to challenge is whether the report gives them enough information to disagree with my conclusion.

The [0.4.5 validation kit](https://github.com/seaboose/Surge/tree/validation/validation) belongs in a separate checkout because it replaces some files. I kept an earlier [timing experiment with Insight](docs/insight-score-study.md) as a research note.
