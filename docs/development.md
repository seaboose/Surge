# Reproduce the investigation

These are the checks I use for my educational build. Run from the repository root. The focused checks need Python 3.11+ and Node 22.12+ on Windows. Use a local volume that permits hard links for exclusive report revisions. The tests use temporary recordings.

```powershell
node --test checks/desktop-scope.test.mjs checks/threat-trace.test.mjs checks/report-review.test.mjs checks/session-model.test.mjs
python -B -m unittest discover -s checks -v
python -B scripts/check_release.py
```

Expect 15 Node tests and 40 Python tests covering report behavior and the worker boundary. They run without installing packages or starting a game. The source check scans the reviewed files and dependency pins. In a Git checkout it also compares the list with the index. The extracted source needs no Git installation. It cannot certify the absence of secrets. [What these tests measure](development-log.md) · [Manual exercise](review-guide.md) · [Optional Ghidra comparison](native-comparison.md)

## What ran on the 0.4.6 Windows ZIP?

I used this build to learn which parts of a report I can verify mechanically. These are local observations from December 12, 2026. The package records source commit `d91b2b50bec65a1811a1c7da0506cb80f65c960d`. Subsequent commits updated the documentation and release checks. The Windows runtime is unchanged. To check the boundary, run `git diff --name-only d91b2b5 HEAD` on the release branch.

| Check | Observed | Limit |
| --- | --- | --- |
| Extracted source | 15 Node and 40 Python checks passed locally on Node 24.14.0 and Python 3.12.10 | The 25 tests using the Windows package's Python overlap this count. |
| Packaged desktop | Keyboard entry worked. After restart, E1 opened #24, E2 opened #25 and E3 opened #15. Each exported record equaled the original. | The driver supplied a temporary save path. I [checked one link](review-guide.md#what-have-i-checked-myself) on the earlier draft of 0.4.6. |
| Revision integrity | A historical revision was read-only. Rechecking a dirty draft kept its text and blocked export until the edit was resolved. | The driver checked the saved revision number after returning to Explain. |
| Offline export | Edge displayed markup as literal text and opened all three internal links with the page offline. | This exercises the two test documents. It cannot certify arbitrary HTML. |
| Scripted practice | Two 60-second runs opened in Review with 1,926 and 2,033 records. | The game payload came from 0.4.5. The desktop and owned sample were rebuilt. No participant took part. |
| Historical checks | 64 desktop tests passed. Of 96 Survive tests, 95 passed and one skipped. | Windows denied symlink creation. An additional directory junction was rejected. It exercises a different link type. |
| [Native comparison](native-comparison.md) | Both sets of five measurements matched. A third range was absent from the runtime data. | Separate samples of the same 15 bytes on one machine. |

The packaged desktop and scripted game ran with fresh application profiles. The only directories on their search path were Windows and System32. The unsigned package had 1,253 files. The builder verified every extracted digest. These checks don't include a separate clean Windows machine or a hosted CI run.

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
