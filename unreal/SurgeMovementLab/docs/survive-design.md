# Survive controls and movement limits in Unreal Engine 5.8.4

The automated pilot reproduced the attack patterns across nine rounds on three seeds. Differences in player movement still changed aimed coordinates and execution times. The results cover the development build only. No human response times were measured.

Use `Play-Survive.cmd` for practice or `Play-Reference.cmd` for reference cooldowns. Each 60-second round has one player and two obstacles. The Unreal build, Unreal Header Tool and two native checks passed. The separate validation kit retains both current and historical results.

## Controls

| Input | Behavior |
| --- | --- |
| RMB press | Immediately replace the walking destination |
| RMB hold | Target 10 Hz steering. Release to continue toward the last destination. |
| S | Stop walking and clear held input |
| Q | Dash in the selected direction and clear path and held input |
| E | Blink to a valid landing and clear path and held input |
| R | End as restart and create a new round/capture |

Left/middle clicks do not move. Losing application focus clears held input. Returning to the game leaves it cleared. S/Q/E require a fresh RMB press to resume
steering. Destination movement can continue toward a previously accepted goal
when no new steering arrives. The server controls movement and ability grants.

The rendered test used automated clicks. In a separate engine test, held commands arrived 100.0–116.7 ms apart at frame boundaries. I checked S during movement and confirmed Q cleared the held input. Viewport focus stayed true when the application lost focus, so the final check also used the application’s Slate activation signal. I haven’t tested holding a physical mouse button or covered every input transition.

## Movement and attack parameters

| Mechanic | Current profile |
| --- | --- |
| Walk | 335 units/s, constant response |
| Radii | 41 path / 65 hit / 50 visual |
| Dash | Request 200–425 units at 1,350 units/s. Obstacles stop travel. |
| Blink | Instant travel up to 400 units. Invalid landings are rejected. |
| Lux Q-inspired line | 1,200 units/s, 70 radius, 1,300 range, provisional 0.25 s warning |
| Xerath W-inspired circle | 250 radius, provisional 0.75 s warning |
| Cooldowns | Practice Q 4 s / E 12 s. Reference Q 16 s / E 300 s. |

These units describe the local simulation. Hit radius, blink range and some terrain and casting rules remain provisional. The separate validation kit documents conflicts between data sources and observations from official video. The game omits haste and cooldown refunds and does not reproduce a complete champion kit.

The observed speeds and timing matched the local profile. I didn’t check exact readiness at 16 seconds. A 60-second reference round cannot exercise a second blink after a 300-second cooldown.

## How seeded attacks affect the comparison

Attack shape and targeting use separate seeded streams. Shape selection favors lines over circles (70% to 30%). Aimed and random targets are equally likely. Aimed shots use the player’s position when the warning appears. Random targets stay fixed. Defaults use seed 1337, eight origins, 0.8 s spawn spacing and a maximum of 32 threats.

The pilot reproduced projectile emitters and random target coordinates. Some random shots miss even a stationary player. Conversely, a centered circle requires 315 units of movement to clear, more than the ideal walking budget of 251.25 units.

## What the recording preserves

The [v3 contract](telemetry-v3.md) defines a target sample rate of 30 Hz and separate simulation and monotonic clocks. JSONL events preserve command, ability and threat histories along with the geometry and available clearance. Each run has a 60-second simulation limit, 10,000 rows and 4 MiB with space reserved for the terminal record. The logs identify partial runs and restarts as well as cancellations.

Analysis uses a reviewed profile. Incoming records cannot choose the limits. Unsupported intervals remain Unknown. The report checks walking and mobility limits, including cooldowns and dash maxima. Descriptive statistics cover exposure, overlap, cadence, clearance and accepted-action timing. Summary v2 in the validation kit distinguishes nominal walking budgets from observed delays and detector limits. Replay uses recorded paths and gaps. Hashes identify local bytes without authenticating them.

## Checks still needed before a human timing study

1. Label physical input separately from automated window clicks and engine-injected keys. Test fresh-press recovery and invalid landings.
2. Freeze the analysis version, build, profile, policy, camera and viewport before using held-out seeds. Keep the pilot in development data.
3. Synchronize visible cues with input receipt and measure capture overhead before comparing reaction times.
4. Report exposure and Unknown or rejected coverage by shape, targeting and movement mode. Keep failed attempts and all supported denominators.

The collection protocol is in the separate validation kit. Earlier design revisions remain in Git history.
