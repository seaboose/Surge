# Windows package contents and source inventory

The Windows ZIP contains Surge, the chosen Survive game build, required runtimes,
assets, and dependency notices. Tests, source maps, build tools, personal
recordings, and development dependencies stay outside the application.

Build the game with `python unreal/SurgeMovementLab/scripts/package-standalone.py`.
Pass its attempt directory to `scripts/build_windows_package.py --survive-build`.
The default builder uses the worker and evaluation tests in `checks/`. The
development switch `--without-backend-tests` records an incomplete check.
The Unreal and Windows toolchains must already be installed.

The [source manifest](../scripts/source-files.txt) lists every path in the source ZIP. In a checkout, [the release check](../scripts/check_release.py) rejects differences between that list and the Git index. An extracted ZIP has no index, so the check scans only listed paths. Use the release checksums to verify downloaded archive contents.

The [Windows builder](../scripts/build_windows_package.py) declares runtime modules separately. The [desktop scope test](../checks/desktop-scope.test.mjs) identifies the requests that can reach the main process. When changing an operation, test its argument checks as well.
Use short local build paths to avoid Windows toolchain path limits.

Before release, test the exact package on a clean machine and record the source and file hashes. Check gameplay and detection accuracy separately. Document any reused binaries.

Close Surge and the game before replacing the package. Keep saved reports and private recordings in the user profile. Distributed binaries must include the required dependency notices.
