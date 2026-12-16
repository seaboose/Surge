# Surge

Surge records gameplay telemetry on Windows. You can replay a session and trace a detection alert back to the events that triggered it.

I built a small game in Unreal Engine to test my own detection rules. In a scripted run with increased walking speed, Surge flagged a step that covered 20 cm in about 33 milliseconds. My rule allowed 16.17 cm. Could someone else check that measurement from my report?

**[Follow the flagged step in your browser](https://seaboose.me/surge.html)**

![Surge replay at 20.006 seconds. The selected step exceeded the walking limit, and the evidence panel points to records 689–692.](https://raw.githubusercontent.com/seaboose/security-portfolio/c9e6c949ea904e00722670135eb56d33e9c443e7/assets/work/surge-review.webp)

One question I want to explore is how AI assistance changes the way people play. Surge helps me collect and review evidence for that research. A recording alone cannot establish whether someone used AI.

## Getting started

Download [Surge 0.4.5 for Windows](https://github.com/seaboose/Surge/releases/tag/v0.4.5), extract the full ZIP and run `Surge.exe`. Choose **Try Demo → Survive** to open the included example. The Windows app is unsigned.

The source on `main` is the 0.4.6 candidate. Its [guided replay](docs/review-guide.md) starts with **Review example**.

[Architecture](docs/architecture.md) · [Build and test](docs/development.md) · [Design decisions and AI use](docs/development-log.md) · [Security](SECURITY.md) · [License](LICENSE)
