# Build Survive and record a 60-second movement trial

Survive records movement in an Unreal Engine 5.8.4 arena so I can test Surge’s rules against the positions that produced a finding. The module name is `SurgeMovementLab`.

| Build | Open the game |
| --- | --- |
| [0.4.5 Windows release](https://github.com/seaboose/Surge/releases/tag/v0.4.5) | Open **Surge.exe** and choose **Try Demo → Survive**. |
| Configured 0.4.6 checkout | Run `Start-Surge.cmd` and choose **Play & record**. |

Follow the [recording walkthrough](../../docs/standalone-demo.md) to export a report from a trial.

| Input | Behavior |
| --- | --- |
| Right-click / hold | Choose a destination / steer |
| S | Stop walking |
| Q | Directional dash |
| E | Blink to a valid landing |
| R | Start a fresh round |
| F10 | Stop recording while gameplay continues |

Practice and reference profiles use different ability cooldowns. [Study collection](../../docs/survive-study.md) explains how labels, comparison groups and incomplete coverage apply to four separate conditions (Human, legal Scripted, Mixed and controlled speed). Selecting Human records the chosen mode. A legal script can satisfy every movement rule.

## Build from source

Install Unreal Engine 5.8.4, a compatible Microsoft C++ toolchain, Windows SDK,
and PowerShell 7. Run the build script from this folder.

```powershell
pwsh -NoProfile -File scripts/build-local.ps1
```

Use `-EngineRoot <installation-folder>` when Unreal is outside its standard
installation location. The build/check runners preserve bounded, separate
attempts under `Saved/Verification`. They do not install or repair the engine.
After building, `Play-Survive.cmd` and `Play-Reference.cmd` launch their respective
profiles. [Runtime packaging](../../docs/runtime-release-scope.md) describes
building the cooked game and combined application.

## What a movement finding can establish

Development builds save captures in `Saved/Telemetry`, while standalone builds save recordings in the application’s user-data directory. The v3 adapter applies reviewed profile values to recorded observations and leaves unsupported intervals Unknown. Detection excludes labels, trial conditions and action journals.

The profiles draw on cited static data and reference clips. Some values are provisional. These tests cannot establish exact agreement with League of Legends or estimate how often a player would be misclassified. Local hashes identify file contents without authenticating their origin. Surge’s separate native sample covers 15 bytes in a DLL.

Read the [design and input checks](docs/survive-design.md) and [v3 telemetry contract](docs/telemetry-v3.md). If you need tests, calibration notebooks or historical reports, use the separate validation kit. The game ships without the reference clips. See the [third-party attribution](third_party/README.md) for source credits.
