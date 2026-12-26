# Build and record a standalone Survival 9.3.4 round

Survival 9.3.4 keeps the 9.3 combat rules and 60 Hz simulation fixed for [behavioral studies](../../docs/survive-research/README.md). Compare saved images with game events to check the interval between a warning and a hit. A missing order alone cannot tell you whether a player attempted an action.

## Run the fixed Easy example on Windows

Use Windows x64, DirectX 12, Unreal Engine 5.8.4, the Visual Studio 2022 C++ game development tools and Windows SDK, PowerShell 7 and Python 3.10 or newer. Python uses only the standard library. Keep the checkout in a short local path without spaces or links.

From this folder in PowerShell, set `$engine` to your Unreal installation and run

```powershell
$engine = Join-Path $env:ProgramFiles 'Epic Games\UE_5.8'
.\scripts\build-local.ps1 -EngineRoot $engine -NoPCH -MaxParallelActions 3
python -I -B -S play.py --engine $engine --demo
```

The example sends fixed actions on Easy with seed 1337, then closes after one round. A local Python process checks the four-second dash cooldown on loopback. Timing can vary with machine load.

For manual play, run `python -I -B -S play.py --engine $engine --level easy` and click **Start round**. The level options are `easy`, `medium`, `hard` and `inhumane`.

Right-click to move or attack, or press A and then left-click for attack-move. Press S to stop. Q, W, E and R trigger Bolt, Shield, Dash and Root respectively.

## Check for missing recording data

The launcher reports an incomplete capture and leaves the partial files under `Saved/Rounds/`. That folder holds events and images alongside local logs and any cursor samples taken while the game had focus. Keep it private because logs may contain system paths. The example uses a fixed script without an AI controller.

The [four profiles](profiles/) document compiled settings, so editing JSON alone leaves gameplay unchanged. This source snapshot is separate from the desktop release. Obtain Unreal Engine separately under its own license.
