# Build Surge and check saved investigations

The source checks use temporary data and require a volume that supports hard links. Run them from the repository root on Windows with Python 3.12 and Node 24.

```powershell
node --test checks/startup.test.cjs checks/desktop-scope.test.mjs checks/threat-trace.test.mjs checks/report-review.test.mjs checks/session-model.test.mjs
python -B -m unittest discover -s checks -v
python -B scripts/check_release.py
```

For the [public Windows C++ checks](../native/README.md#build-and-check-the-public-source), build the default x64 targets and run CTest. The separate worker check uses a harmless executable as a launch control. CI also compiles the package targets with testing disabled.

## Local checks of the 0.4.6 candidate

| Check | Result |
| --- | --- |
| Earlier source snapshot | 25 Node and 40 Python tests passed across a release inventory of 248 files. |
| [December 23 source](https://github.com/seaboose/Surge/actions/runs/51517044481) | 25 Node and 45 Python tests passed. The local release check covered 310 files. |
| Native | Windows x64 Release with MSVC 19.44 and CMake 3.31.6 passed CTest. The worker rejected both executable inputs without a launch signal. The deliberate control produced both signals. |
| Desktop | Mouse zoom and keyboard seeking preserved the selected record. After restart the saved links still resolved (E1 → #24, E2 → #25, E3 → #15). |
| Revisions | Editing cleared the review check. Rechecking evidence retained unsaved text and blocked export until the edit was resolved. |
| Offline report | Edge displayed the literal markup and opened all three links without network requests. |

The Windows preview used a temporary application profile and a simulated save path. A final ZIP still needs a clean Windows launch and a real save dialog check. [Manual exercise](review-guide.md) · [Design decisions](development-log.md) · [Ghidra comparison](native-comparison.md)

## Check a packaged app

This optional desktop test uses its own locked Playwright installation. Supply a trusted, extracted Windows build from the same revision. Run in an interactive session with pnpm 11.25.0.

```powershell
pnpm --dir checks install --frozen-lockfile --ignore-scripts
node checks/desktop-review.cjs 'C:\path\to\Surge.exe'
```

The test uses a temporary save path and checks renderer isolation and keyboard navigation. After editing a reviewed report, it checks that the edit cleared the review box. It then saves a draft and follows each citation after restart. Inspect the exported HTML and recorded sequences in the temporary directory printed with the results.

## Run the Electron desktop from source

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\Setup-Surge.ps1
.\Start-Surge.cmd
```

Use `pnpm --dir desktop build` after a renderer edit. `pnpm --dir desktop dev` enables development tools. See the [source guide](code-map.md) for the worker boundary. Build the [owned sample](../native/README.md) and [game](../unreal/SurgeMovementLab/README.md) separately for fresh capture.

## Build the complete Windows ZIP

Start with a clean commit, installed desktop dependencies and the Windows SDK. Install the Microsoft C++ tools and CMake. Use a verified standalone game attempt containing its manifest and game directory.

```powershell
python scripts/build_windows_package.py --survive-build 'C:\path\to\standalone-attempt'
```

The builder checks pinned runtimes and runs an ordinary native capture. It uses the embedded interpreter to run 25 worker and evaluation tests against the packaged modules. Run the focused checks above separately. Omitting `--survive-build` produces a developer package without the game assets required for this walkthrough.

The worker and evaluation tests come from the public validation archive. They use fresh temporary directories so a clean checkout can run them.

Stage new source paths together with the corresponding entries in [the source manifest](../scripts/source-files.txt). See [runtime scope](runtime-release-scope.md). The [0.4.5 validation archive](https://github.com/seaboose/Surge/tree/832aa4e7a4a421550d06ff02d14b3c19e46fdb32/validation) contains historical tests and overwrites some product files when extracted. Never apply it directly over this checkout.
