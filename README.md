# Surge

Surge is a Windows application for recording gameplay telemetry, replaying a session and investigating unusual behavior. It lets a reviewer trace a finding back to the events that support it.

I built Surge to practice secure software development and deepen my understanding of telemetry and detection engineering. Gaming gave me a way to study both in an environment I could control. I built a small game in Unreal Engine so I could change the rules, record what happened and see where my detection logic fell short.

One question I want to explore is how AI assistance changes the way people play. Surge helps me collect and review evidence for that research. A recording alone cannot establish whether someone used AI.

## Getting started

Download a [Windows release](https://github.com/seaboose/Surge/releases), extract the full ZIP and run `Surge.exe`. The 0.4.6 candidate includes a [guided replay](docs/review-guide.md) you can use without recording a session.

[Architecture](docs/architecture.md) · [Build and test](docs/development.md) · [Design decisions and AI use](docs/development-log.md) · [Security](SECURITY.md) · [License](LICENSE)
