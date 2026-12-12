# Surge

I built Surge to teach myself how to investigate recorded game behavior. It's a Windows app for checking a claim against the exact event in a replay.

[Reproduce the checks](docs/development.md) · [Design decisions and AI use](docs/development-log.md) · [Find the code](docs/code-map.md) · [Windows releases](https://github.com/seaboose/Surge/releases)

## Did this attack fire on the same tick it hit?

Start with [lines 25 and 26](demos/survive/standard-example.jsonl#L25-L26) in the eight-second simulated recording. Both events happened at 2.050 seconds on tick 123. If I saved only a timestamp, how would a reviewer know which event I meant?

![Surge replay with Hit 25 selected. Fire 24 and Hit 25 both show 2.050 seconds and tick 123.](docs/review.png)

With the **0.4.6 Windows x64** package, extract the full ZIP and open **Surge.exe**. Choose **Review example**. Click **Fire #24** and **Hit #25** in **Threat history** and expand **Raw source record**. The sequence numbers distinguish them. The [warning](demos/survive/standard-example.jsonl#L16) came 750 ms before fire. [Why can't I call that reaction time?](docs/development-log.md)

## Leave a finding someone else can check

Select **Fire #24** and choose **Add selection to investigation**. Create a report. Cite the first card as `[E1]` in Observations and save a draft with a revision reason. **Resume report** on Home brings it back after a restart. Open E1 in replay to check the original, or export a static HTML report containing the selected snapshots.

A verified citation says the source still matches. Someone still has to read the claim. [Try the review exercise](docs/review-guide.md), including a harmless check on how exported notes display.

## What does this cover?

Survive is the included game for controlled recordings. The [earlier 0.4.5 walkthrough](https://seaboose.github.io/Surge/) follows a walking rule in a different round. I also used a small Windows sample to [compare Surge with Ghidra](docs/native-comparison.md). Ghidra found a third range that Surge never sampled. I kept that gap in the result.

Surge makes no enforcement decisions. The desktop review runs locally without an AI service. I used Codex to implement changes and test the interface and security boundaries. I recorded [what I checked myself](docs/review-guide.md#what-have-i-checked-myself) separately.

[Architecture](docs/architecture.md) · [Walkthrough](docs/survive-workflow.md) · [Security boundaries](SECURITY.md) · [License](LICENSE) · [Notices](NOTICE.md)
