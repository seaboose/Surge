# Surge

Surge is a Windows desktop app for investigating recorded game behavior. Select an event in a replay and attach its source record to a report. Another reviewer can follow the citation back to that exact moment.

[Windows releases](https://github.com/seaboose/Surge/releases) · [Run the checks](docs/development.md) · [Architecture](docs/architecture.md) · [Development log and AI use](docs/development-log.md)

## Did the attack fire on the same tick it hit?

Extract the full **0.4.6 Windows x64** ZIP and open **Surge.exe**. Choose **Review example**. The app opens an eight-second simulation on the hit. No game installation or live capture is needed.

![Recorded hit with separate fire and hit events at the same time](docs/review.png)

In **Threat history**, switch between **Fire #24** and **Hit #25**. Both show 2.050 seconds. Expand **Raw source record** to check the event name and simulation tick. The warning at 1.300 seconds gives a 750 ms interval. What can that tell you about a player's reaction?

[Read the experiment and its limits](docs/development-log.md) or [inspect the raw recording](demos/survive/standard-example.jsonl).

## Make the finding reviewable

Choose **Add selection to investigation** and create a report. Cite the attached card as `[E1]` in Observations. Save the revision, then export the HTML. It contains the selected snapshots. Reopening their original replay requires the recording.

**Survive** is the included game for collecting controlled observations. An optional C++ sample exercises a second source owned by the project. Surge has no enforcement role. A verified link describes consistency with a saved source. The analyst is responsible for the conclusion.

[Walkthrough](docs/survive-workflow.md) · [Source guide](docs/code-map.md) · [Security boundaries](SECURITY.md) · [License](LICENSE) · [Notices](NOTICE.md)
