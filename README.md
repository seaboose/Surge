# Surge

**I built Surge for self-directed study of game security.** It's a Windows desktop app for investigating recorded game behavior. I wanted another person to be able to question a finding and get back to the exact event I used to make it.

[Windows releases](https://github.com/seaboose/Surge/releases) · [Checks and results](docs/development.md) · [Engineering decisions and AI use](docs/development-log.md) · [Source guide](docs/code-map.md)

## Did this attack fire on the same tick it hit?

Extract the **0.4.6 Windows x64** ZIP and open **Surge.exe**. Choose **Review example**. It starts on a hit in an eight-second simulated recording. You can also [read the original records](demos/survive/standard-example.jsonl) without installing anything.

![Surge replay with Hit 25 selected. Fire 24 and Hit 25 both show 2.050 seconds and tick 123.](docs/review.png)

**Fire #24** and **Hit #25** share a time and a tick. Click each row in **Threat history** and expand **Raw source record**. A timestamp alone loses the distinction. The warning came 750 ms before fire. Could I use that to say how quickly a person reacted? [Here is why I ruled that out.](docs/development-log.md)

## Leave a finding someone else can check

Select **Fire #24** and choose **Add selection to investigation**. Create a report. In Observations, cite the first card as `[E1]`. Save a draft with a revision reason. **Resume report** on Home brings it back after a restart. Open E1 in replay to check the original, or export a static HTML report that carries the selected snapshots.

A verified citation says the source still matches. Someone still has to read the claim. [Try the independent review exercise](docs/review-guide.md), including a harmless check on how exported notes display.

## What I kept in scope

Survive is an included game for recording controlled rounds. A small optional Windows sample lets me [compare Surge with Ghidra](docs/native-comparison.md) where both can measure the same bytes. Ghidra found a third range that Surge never sampled. That gap belongs in the result.

Surge makes no enforcement decisions. The desktop review path uses no AI service. I used Codex during development and recorded [what I verified myself](docs/review-guide.md#what-have-i-checked-myself).

[Architecture](docs/architecture.md) · [Walkthrough](docs/survive-workflow.md) · [Security boundaries](SECURITY.md) · [License](LICENSE) · [Notices](NOTICE.md)
