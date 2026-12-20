# Survival 9.3.4

This standalone Unreal project freezes the Survival game mode used for behavioral research. It keeps the 9.3 combat rules and 60 Hz simulation. The updated display and recording code make it possible to compare a visible warning with the action and contact that followed.

## Run the example

Use Windows x64, DirectX 12, Unreal Engine 5.8.4, the Visual Studio 2022 C++ game development tools and Windows SDK, PowerShell 7 and Python 3.10 or newer. Python uses only the standard library. Keep the checkout in a short local path without spaces or links.

From this folder in PowerShell, set `$engine` to your Unreal installation and run

```powershell
$engine = Join-Path $env:ProgramFiles 'Epic Games\UE_5.8'
.\scripts\build-local.ps1 -EngineRoot $engine -NoPCH -MaxParallelActions 3
python -I -B -S play.py --engine $engine --demo
```

The example sends fixed actions on Easy with seed 1337, then closes after one round. A local Python process checks the four-second dash cooldown on loopback. Timing can vary with machine load.

For manual play, run `python -I -B -S play.py --engine $engine --level easy` and click **Start round**. The levels are `easy`, `medium`, `hard` and `inhumane`. Right-click to move or attack. Press A then left-click for attack-move. S stops. Q, W, E and R trigger Bolt, Shield, Dash and Root.

## Inspect the recording

Each run saves gameplay events, game images, focused cursor samples when available and local logs under `Saved/Rounds/`. If recording fails, the launcher reports the incomplete round and leaves the files for review. Keep that folder private. System paths can appear in logs. The fixed example demonstrates recording and uses no AI controller.

The [four profiles](profiles/) document the settings compiled into the project. Changing JSON alone does not tune the game. This source snapshot is separate from the desktop release. Unreal Engine is supplied separately under its own license.
