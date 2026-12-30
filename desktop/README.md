# Build and run the Electron desktop

Run `Setup-Surge.ps1` from the repository root, then `Start-Surge.cmd`. From the `desktop` folder, use `pnpm build` to compile the renderer and `pnpm start` to open it. For source maps and the interface inspector, use `pnpm dev`.

Start at `src/main.jsx` for React and `src/case-workspace/App.jsx` for the case workspace. To trace a replay, open `src/SurviveWorkspace.jsx`. Report editing starts in `src/SurviveInvestigations.jsx`.

The main process controls native dialogs and the Python worker, so the sandboxed renderer cannot choose arbitrary paths or commands. [Source guide](../docs/code-map.md)

Building from source requires Electron and esbuild. The packaged application includes its runtime and compiled renderer. Build tools and tests stay outside the package. See [the focused checks](../checks) for this checkout and [the validation kit notes](../docs/development.md) for older tests.
