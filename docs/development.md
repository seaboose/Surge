# Reproduce the investigation

Use Windows, Python 3.12 and Node 24. Run from the repository root on a volume that supports hard links. These checks use temporary data.

```powershell
node --test checks/startup.test.cjs checks/desktop-scope.test.mjs checks/threat-trace.test.mjs checks/report-review.test.mjs checks/session-model.test.mjs
python -B -m unittest discover -s checks -v
python -B scripts/check_release.py
```

For the [public Windows C++ checks](../native/README.md#build-and-check-the-public-source), build the default x64 targets and run CTest. The separate worker check uses a harmless executable as a launch control. CI also compiles the package targets with testing disabled.

## Local results for 0.4.6

| Check | Result |
| --- | --- |
| Source | 25 Node and 40 Python tests passed. The release check inspected 248 source files. |
| Native | Windows x64 Release with MSVC 19.44 and CMake 3.31.6 passed CTest. The worker rejected both executable inputs without a launch signal. The deliberate control produced both signals. |
| Desktop | Mouse zoom and keyboard seeking preserved the selected record. After restart E1 opened #24, E2 opened #25 and E3 opened #15. |
| Revisions | Editing cleared the review check. Rechecking evidence retained unsaved text and blocked export until the edit was resolved. |
| Offline report | Edge displayed the literal markup and opened all three links without network requests. |

The Windows preview used a temporary application profile and a simulated save path. A final ZIP still needs a clean Windows launch and a real save dialog check. [Manual exercise](review-guide.md) · [Design decisions](development-log.md) · [Ghidra comparison](native-comparison.md)

## Check a packaged app

This optional desktop test uses its own locked Playwright installation. Supply a trusted, extracted Windows build from the same revision. Run in an interactive session with pnpm 11.25.0.

```powershell
pnpm --dir checks install --frozen-lockfile --ignore-scripts
node checks/desktop-review.cjs 'C:\path\to\Surge.exe'
```

The test supplies a temporary destination for the native save dialog. It checks renderer isolation settings and keyboard navigation. It edits the report after checking the review box to test that the change clears the check. It saves a draft and follows each citation after restart. It prints the temporary directory containing the screenshots and exported draft. Inspect the HTML and the recorded sequences before accepting the result.

## Work on the desktop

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

The builder checks pinned runtimes and runs an ordinary native capture. It runs 25 worker and evaluation tests against the packaged modules using the embedded interpreter. Run the focused checks above separately. Omitting `--survive-build` produces a developer package without the game assets required for this walkthrough.

The worker and evaluation tests come from the public validation archive. They use fresh temporary directories so a clean checkout can run them.

Stage new source paths together with the corresponding entries in [the source manifest](../scripts/source-files.txt). See [runtime scope](runtime-release-scope.md). The [0.4.5 validation archive](https://github.com/seaboose/Surge/tree/832aa4e7a4a421550d06ff02d14b3c19e46fdb32/validation) contains historical tests and overwrites some product files when extracted. Never apply it directly over this checkout.
