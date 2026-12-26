# Survive v3 telemetry fields and movement checks

The current game emits `survive-v3`. Select the expected local profile explicitly in [`prepare_v3.py`](../telemetry/prepare_v3.py) or [`analyze_v3.py`](../telemetry/analyze_v3.py). The converter rejects a profile mismatch, so incoming IDs cannot select looser limits. Earlier formats have their own adapters and limits.

## Profile selection and cooldowns

| Local profile | Dash | Blink |
| --- | ---: | ---: |
| `survive-lucian-practice-v1` | 4 s | 12 s |
| `survive-lucian-reference-v1` | 16 s | 300 s |

The profiles share movement and geometry. The separate validation kit records calibration status, conflicts between raw and displayed ranges, source hashes and timing uncertainty. Those records stay outside the detector.

## Flat record fields

Each row retains 19 fields from v2 and adds 12 fields for tick timing, geometry and threat context.

| v2 fields retained | Names |
| --- | --- |
| Source and sequence | `schema`, `session_id`, `seq` |
| Event | `elapsed_s`, `event`, `related_id`, `detail` |
| Position and movement | `x_cm`, `y_cm`, `z_cm`, `movement_mode` |
| Event values | `a`, `b`, `c`, `d` |
| Origin and velocity | `source_x_cm`, `source_y_cm`, `velocity_x_cm_s`, `velocity_y_cm_s` |

| New v3 field | Meaning |
|---|---|
| server_tick | Unit tick counter. Events can share a tick but trajectory samples cannot. |
| delta_s | Actual most recent server simulation tick delta |
| monotonic_s | Server platform time since capture began, separate from simulation time |
| profile_id | Recorded profile, which must match the local selection |
| path_radius_cm | Pathfinding clearance radius, 41 in the selected profile |
| hit_radius_cm | Projectile gameplay radius, provisional 65 |
| visual_radius_cm | Original visible-body radius, 50 |
| threat_x_cm, threat_y_cm | Actual threat position when its event is recorded |
| nearest_clearance_cm | Minimum observed edge-to-edge separation, when valid |
| clearance_valid | Whether the threat metric has actually been evaluated |
| baseline_threat | yes/no/unknown estimate for a stationary player at warning time |

`baseline_threat` estimates whether a stationary player would be exposed. Neither this estimate nor server-provided limits can trigger a movement finding. The current projectile passes through terrain, so other profiles need their own terrain rules.

## Capture limits and incomplete rounds

A run covers up to 60 simulation seconds at up to 30 samples per second. The 10,000-row and 4 MiB limits include a reserved terminal row and 2 KiB of terminal space. `threat_cancelled` identifies a threat cut short at shutdown. Pressing R ends the run with reason `restart`. A write failure can prevent even the terminal record. Conversion rejects the incomplete stream, so keep the server log for diagnosis.

## What the detector checks

| Measurement | Limit or allowance |
| --- | --- |
| Walking displacement | Profile speed × elapsed time + 5 cm |
| Linked dash or blink displacement | Profile maximum range + 5 cm |
| Time between starts of the same ability | Profile cooldown with a 1 ms comparison allowance |
| Successive samples within one dash | 1,350 cm/s × elapsed time + 5 cm |
| Matched dash duration | 425 / 1,350 seconds + one supported terminal tick + 1 ms |

A walking interval must span 15–150 ms, with both endpoints walking and no active ability or mobility transition. Missing endpoints, hitches and mobility crossings leave the interval Unknown. Dash timing also requires supported samples and ticks and a matched end away from the run boundary. A wall can stop a dash early. The rules test maxima without imposing a minimum travel distance or exact speed.

The separate validation kit documents the dash limits. The optional speed probe changes actual walking speed to 1,200 cm/s around seconds 20–35 and then restores 335 cm/s. Expected outcomes and controller actions remain outside raw detector inputs.

## Why a missed attack need not mean a successful dodge

[`audit_v3.py`](../telemetry/audit_v3.py) checks the attack lifecycle against the selected profile. It verifies that the committed target, source and velocity stay fixed, then reports results by shape and targeting. A separate geometric estimate tests initial exposure without terrain. The report retains the server estimate separately and identifies shots cut short or cancelled.

Trajectory checks use retained samples and actual ability events. They skip blink discontinuities and intervals longer than 150 ms. A threat’s timing allowance uses supported intervals during its flight, so a hitch elsewhere in the round cannot enlarge it. For blocked attacks the trajectory ends at the recorded contact geometry. Partial coverage cannot yield a clean consistency result. A replay cannot establish every collision between samples.

A player at the center of a circle needs 315 cm to clear it (250 cm radius + 65 cm hit radius). At 335 cm/s, the 0.75-second warning permits only 251.25 cm of walking. A hit can occur even with an immediate response. A different starting position or a mobility ability may be necessary.

For centered aimed line attacks, the nominal budget assumes the best straight angled heading after range and centering checks. It ignores terrain, other threats, latency and acceleration. Report the nominal delay separately from the observed warning-to-fire delay. Summary v2 retires the old perpendicular field name. The opportunity model in the separate validation kit defines the formulas and when they apply.

## Server clocks cannot establish a player’s reaction time

Neither server clock establishes human reaction time. That would require synchronized client timestamps for displayed cues and physical input. Subtracting times from unrelated clocks cannot establish latency.

The validation kit reports sample coverage, monotonic cadence and the ratio of simulation time to monotonic time. For each threat, it measures time to the next accepted move command up to resolution or capture end. It also records competing threats and displacement before the warning. Held steering can issue repeated moves and a single command can address several threats, so the cause of a move remains uncertain.

The separate action view includes accepted S stops and Q/E grants. It also preserves the move-only result. A grant alone cannot prove execution or a successful dodge.

## Save a replay with the source bytes and analysis settings

```powershell
<python> -B telemetry/analyze_v3.py Saved/Telemetry/<session>.jsonl telemetry/local/<new-run> --profile survive-lucian-practice-v1 --source-kind owned-unreal-capture --phase development --replay
```

Create the parent folder first and supply a new output directory. The bundle includes raw evidence, derived Surge JSONL, exact profile bytes, the policy and a summary. A final manifest contains source, profile, adapter and output hashes. Its absence identifies an interrupted bundle. Earlier runs stay intact.

With `--replay`, the bundle includes an offline `replay.html` with playback, scrubbing and event stepping. The viewer displays the source kind, raw and profile hashes and interpolation status. It holds the last position across blinks or unsupported gaps. Projectile paths use recorded fire times and committed trajectory parameters with an interpolation label. The optional arena outline illustrates current source geometry. It does not verify the captured map.

Use [`render_replay.py`](../telemetry/render_replay.py) to export a separate replay. The manifest identifies the replay bytes and the hashes of the exporter and template.

The viewer blocks network access and escapes embedded event text. It cannot simulate player decisions or establish exact physics between samples.

| Manifest field | Bytes identified |
| --- | --- |
| `profile_sha256` | Reviewed profile |
| `policy_sha256` | Legacy alias for the same profile bytes |
| `analysis_settings_sha256` | Rule settings in `policy.json` |

The operator supplies source kind and phase. These labels cannot authenticate the run. Engine, build, map and camera values remain unmeasured unless a separate runtime or build record supplies them.

Keep independent labels and action logs separate. Surge applies the existing `survive-policy.json` settings to the derived JSONL and checks `constraint_ratio > 1`. This analysis requires no core changes or live collector.
