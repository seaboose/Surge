# Historical walking-only telemetry v1

The current game emits [`survive-v3`](telemetry-v3.md). Use [`prepare.py`](../telemetry/prepare.py) only for earlier `surge-movement-v1` captures and [`prepare_v2.py`](../telemetry/prepare_v2.py) for `survive-v2`. These formats have different limits. The [current design](survive-design.md) documents the later game’s input behavior.

Each server sample is a flat UTF-8 JSON object on one line. The stream excludes account, machine and user identifiers as well as process paths and network addresses. Each spawned unit receives a fresh session GUID. The files are local and unsigned. Neither a GUID nor a matching file hash authenticates the source.

| Field | Meaning |
|---|---|
| schema | Constant `surge-movement-v1` |
| session_id | 32 hexadecimal GUID characters |
| seq | Zero-based contiguous integer |
| elapsed_s | Server world elapsed simulation seconds from capture start |
| x_cm, y_cm, z_cm | Server actor world position in centimeters |
| movement_mode | `walking` or `other`, from CharacterMovement |

## Historical capture and conversion limits

Only the server authority sampled the game, at most once per 0.1 simulation seconds, without catching up missed samples. GameMode admitted up to four simultaneous units.

| Item | Limit or behavior |
| --- | --- |
| Capture per spawned unit | 600 simulation seconds, 6,001 rows or 4 MiB of UTF-8 data, whichever came first |
| Input to the adapter | Reads at most 4 MiB plus one byte and accepts at most 4 MiB |
| Sample count and line length | 2–6,001 rows and at most 2,048 characters per line |

Capture stopped on a write failure or when it reached a limit. It never evicted earlier rows or reused a session filename. Disconnect destroyed the character. Operators managed retention because new sessions could create more files without deleting old ones. The original writer used synchronous I/O. Measure its effect on tick time before considering a bounded asynchronous writer.

The adapter requires exact fields with finite, bounded numbers. It rejects mixed sessions, duplicate keys, labels, malformed input and missing or reordered sequence numbers. Elapsed time must increase strictly.

A truncated capture may contain a valid prefix. Check the planned duration and row count against the server logs before claiming coverage. EndPlay records row and byte counts plus failure status, without a signed completion manifest. Coverage ends at the last retained sample.

## Walking allowance between adjacent samples

`distance_cm = hypot(dx, dy)`

`excess_cm = distance_cm - 600 * dt_s - 10`

The reviewed walking policy fixes speed at 600 cm/s. An incoming record cannot change that limit. Ten cm is an initial positional tolerance, to freeze before
held-out collection and validate empirically. Review when `excess_cm > 0`.
Intervals are eligible only when both endpoints are walking and 0.05 ≤ dt ≤ 0.5
seconds. Otherwise `excess_cm` is null, making Surge's rule input unavailable
and producing Unknown. Metadata includes interval, distance, fixed limit,
tolerance and coverage explanation. Labels and action logs remain external.

This measures a lower bound on horizontal travel (straight-line displacement).
Corners can hide excess path speed. No conclusion covers between-sample loops,
unsupported modes, missing tail records, tampered server evidence or modified
policy. Endpoint modes cannot prove an interval contained no intermediate mode
change. The first sample supplies position only. The first verdict requires two samples.
Legitimate slopes, knockback, dashes and teleports need explicit model revisions
before inclusion. Network arrival timing is never used as movement time.
