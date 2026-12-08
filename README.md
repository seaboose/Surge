# Surge

Capture telemetry and investigate behavior on Windows. Open evidence, start a capture, or try a demo with the included Survive game or code integrity examples.

**[Download Surge for Windows](https://github.com/seaboose/Surge/releases/download/v0.4.5/Surge-0.4.5-Windows-x64.zip)** · **[Watch the demo](https://seaboose.me/investigation/#recorded-tour)** · **[Screenshot tour](https://seaboose.github.io/Surge/)**

Extract the full ZIP and open **Surge.exe**.

In **Try Demo → Survive**, open the example or record a round. Select a moment on the timeline, attach it to an investigation, and export your report. Click **Attached as E1** to open the matching evidence card. **Back to replay** restores your place.

Surge checks its own game and sample process. Findings need review. [Security and scope](SECURITY.md)

[User guide](docs/survive-workflow.md) · [Build from source](docs/development.md) · [Tests and validation](https://github.com/seaboose/Surge/tree/validation/validation) · [License](LICENSE) · [Notices](NOTICE.md)

## How long does a busy game take to notice a file?

I built a game for repeatable experiments and named it **Surge Movement Lab**, or **Surge** for short. I also built a Windows file checker called **Insight**. Once per update, Surge looked for a file to send to Insight. In a normal round Surge typically noticed it in about 4 milliseconds. When I gave Surge extra work, the wait rose to about 20. Timing Insight alone would have missed that difference. I ran both rounds on one computer with graphics off. [Measured results](docs/insight-score-study.md)
