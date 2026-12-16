# Packaging

The Windows ZIP contains Surge, the chosen Survive game build, required runtimes,
assets, and dependency notices. Tests, source maps, build tools, personal
recordings, and development dependencies stay outside the application.

Build the game with `python unreal/SurgeMovementLab/scripts/package-standalone.py`.
Pass its attempt directory to `scripts/build_windows_package.py --survive-build`.
The default builder uses the worker and evaluation tests in `checks/`. The
development switch `--without-backend-tests` records an incomplete check.
The Unreal and Windows toolchains must already be installed.

The [source manifest](../scripts/source-files.txt) lists every path in the source ZIP. In a Git checkout, [the check](../scripts/check_release.py) fails if the index contains extra paths or omits a reviewed path. An extracted ZIP has no Git index. Its manifest selects the paths to scan. Unlisted local files stay outside that export. This check compares names. Use the release checksums to verify the downloaded archives.

The [Windows builder](../scripts/build_windows_package.py) declares runtime modules separately. The [desktop scope test](../checks/desktop-scope.test.mjs) identifies the requests that can reach the main process. When changing an operation, test its argument checks as well.
Use short local build paths to avoid Windows toolchain path limits.

Build success does not establish gameplay acceptance, detection accuracy, or
clean-machine qualification. Validate the exact package before a release and
record its source and file hashes. Reusing a binary is not a rebuild.

User data stays outside the application folder. Close Surge and the game before
replacing a package. Preserve saved cases and reports; never bundle personal
recordings. Keep all required dependency notices with distributed binaries.
