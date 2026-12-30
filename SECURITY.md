# Security boundaries for imported records and native collection

Surge runs the Python worker with the current user’s permissions. Treat imported records and every field they contain as untrusted, including case data and labels. The worker’s isolated Python mode does not restrict operating-system access.

## Desktop permissions and file handling

Electron isolates the renderer context and runs it in a sandbox without Node access. It blocks navigation and new windows as well as network requests and browser permissions. Native dialogs supply file paths. The renderer cannot provide arbitrary paths or shell commands.

The desktop starts the worker without a shell. All requests have size limits. Investigation commands require the current workspace revision, while capture commands use a separate fixed allowlist. The parser limits bytes, rows, fields, nesting and rules. Failed imports leave the existing workspace intact.

## Collection limits for the included sample

For native collection, the desktop launches only `native/build/surge_owned_app.exe` with a fixed build choice. The renderer cannot supply a target PID, executable or DLL path, or test-control flag. During normal collection, the control pipe accepts only Stop. Evaluation-only commands require a separate command-line flag and can change only the sample’s never-executed probe bytes.

| Resource | Limit |
| --- | --- |
| Native writer queue | 32 frames |
| Encoded frame | 32 KiB |
| Retained samples | Up to 500 full samples within 8 MiB encoded, including metadata reserves |
| Collection time | Ten minutes, with the child’s control pipe closed on worker shutdown |

A stalled reader cannot cause an unbounded backlog. Sequence gaps and retention omissions remain visible. Collection loads approved baselines once per session and cannot approve new ones.

Case and evaluation fingerprints detect changed content but cannot authenticate the author. Local approvals and observations are unsigned. An attacker with the same privileges as the client can undermine both hashes and local pipe data.

## Report a vulnerability privately

Use the repository’s private reporting option when available. If you need to open a public issue, name the affected component and omit exploit details, credentials and private evidence such as test profiles. This project has no guaranteed response time.

Saved cases include original records. The repository excludes local datasets and environments by default, along with test profiles and generated outputs. Keep those exclusions in place.

The [focused checks](checks) ship with the source, while the [historical validation kit](docs/development.md) is separate. When a dependency changes, update the lockfile and validate the change against the matching kit. Never disable Electron isolation to work around a failing check.
