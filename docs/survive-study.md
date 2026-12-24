# Compare movement-rule results across repeated Survive rounds

The comparison measures mechanical violations. A scripted round can obey every movement rule, and a Human label alone cannot prove who supplied the input. Keep expected violations separate from the mode a trial used.

Each trial records one 60-second game under a new trial ID and recording ID. The game exits after its round. Start with two unscored practice rounds before collecting development data.

## Record comparable sessions

1. Open `Surge.exe` in the standalone product (`Start-Surge.cmd` in development),
   then choose **Play & record** in 0.4.6 or **Try Demo → Survive** in 0.4.5.
   Choose a short alias and keep one profile for a comparison block. Practice and reference cooldowns are
   different experimental conditions.
2. Use **Human / Practice** for two warm-up rounds. Right-click to move or hold
   to refresh the destination. **S** stops, **Q** dashes and **E** blinks.
3. Begin **Human / Development** collection. For a pilot, rotate seeds 1337, 2027 and 4242 over 18–30 rounds in three sittings. Repeated games from one person cannot establish a reliable population false-positive rate.
4. Collect Scripted and Mixed rounds using the same seeds/profile. Rotate the
   order across blocks to reduce practice/fatigue effects. In Mixed, play normally
   whenever the HUD says your controls are active. Right-click again after
   each scripted handoff.
5. Review each saved session. The shared time selection links the arena,
   movement-rule graph, events and exact source record. **Pause view** freezes
   inspection while recording continues. **Stop recording** preserves a partial
   observation and does not stop the game. Partial coverage remains Unknown.
6. Use **Refresh comparison** to verify saved sessions in bounded batches.
   Pending/rejected recordings remain visible. Only give an independent expected
   mechanical-violation assessment when you can justify it. Leave uncertain
   sessions Unknown. Freeze the study only after development review is finished.

Repeated rounds from the same person can be correlated. Report the session counts and collection conditions alongside Unknown coverage. Even if no false alarms occur, the true rate could exceed zero. Automated checks add no human observations.

The stream records game state and accepted commands from this game. It contains no League network packets. Without separate, validated timing for input and display, it cannot tell you when a physical keypress occurred or when a warning became visible. Avoid using it to infer precise human reaction times.

## Input conditions and scripted control windows

| Mode | Behavior |
| --- | --- |
| Human | No study automation. Normal right-click/S/Q/E controls are available. |
| Scripted | A fixed legal command sequence uses real game handlers. Normal movement/ability input is disabled while it owns control. |
| Mixed | Scripted control at 15–20 s and 35–40 s. Normal controls outside those windows. A fresh right-click is needed after handoff. |
| Speed change control | Existing smoke driver with actual walk speed 1200 near 20–35s, restored to 335. Used as a mechanical positive control. |

Scripted actions obey cooldowns, movement rules and collision. When control changes hands, the current destination clears. A dash in progress continues under the usual rules. The HUD identifies the current input owner. A journal failure stops automation and appears in the HUD.

For developer checks, the constructor option `StudyManager(headless=True)` allows only non-human practice trials and marks manual input unavailable. A headless Mixed trial alternates scripted action with idle windows. These trials stay separate from rendered desktop groups and contribute to neither error rate.

The schedule is fixed before review. The study does not search for thresholds or optimize evasion. It runs without third-party process attachment or OS input injection.

## Recording and provenance

The recorder starts before the game launches. The standalone data root is `%APPDATA%/surge-desktop/Survive`. Development uses `unreal/SurgeMovementLab/Saved`. The interface sends IDs and bounded choices. Trial metadata and action journals stay outside the 31-field game stream.

| Path under the data root | Evidence |
| --- | --- |
| `StudyActions/<trial-id>.jsonl` | Runtime session ID, mode, elapsed game time, control-window changes and attempted scripted actions. |
| `StudyTrials/<trial-id>` | Immutable trial intent, recording association, process receipts and independent assessment revisions. |

An attempted action alone cannot establish acceptance or execution. Check the raw grant, start and end records. The study report checks runtime identity and profile bytes before assigning a recording to a trial. Captures and recorder evidence keep their own storage and validation rules.

Each manager runs one game process at a time. The watchdog limits trials to 180 seconds of wall time and 16 MiB of engine logs. It can terminate only the process for which it holds a handle. Interrupted, unmatched and incomplete trials remain visible. Neither power-loss durability nor source authenticity is guaranteed.

## Which sessions count toward false-positive and false-negative rates?

Only complete, runtime-matched desktop sessions with eligible observations and explicit labels qualify. Practice sessions stay out. Duplicate sessions cannot count twice, and adjacent interval records are correlated.

For an independent assessment, supply `yes`, `no` or `unknown` for the expected mechanical violation. Give a reason for each decision and leave uncertain sessions unknown. Revisions stay on record and never enter detector inputs.

Reports group sessions by participant, condition, phase, profile fingerprint, module fingerprint and execution context. They show complete and unverified sessions alongside mechanical Review counts, Unknown coverage and interval counts.

The displayed rates combine eligible development and held-out groups. Read the numerator and denominator with the exclusions and group context. This pooled result cannot establish held-out performance or support a claim about a wider player population.

| Phase | Seeds | Restrictions |
| --- | --- | --- |
| Development | 1337, 2027, 4242 | Reuse the same seeds and profile for paired comparisons. |
| Held out | 9001, 9007, 9011 | Reserved. Study setup rejects these for practice and development. |

Freeze the build, profiles and analysis before held-out collection. Each held-out trial must match the immutable freeze. Review later code or profile changes in a separate study and retain the earlier definition.

## Developer command-line workflow

Run these commands from the repository root with the configured Python environment.

```text
python scripts/survive_study.py start --mode human --participant player --seed 1337 --phase practice
python scripts/survive_study.py start --mode scripted --participant control --seed 1337
python scripts/survive_study.py start --mode mixed --participant player --seed 1337
python scripts/survive_study.py freeze
python scripts/survive_study.py list
python scripts/survive_study.py label <trial-id> --expected-mechanical-violation unknown --note "Awaiting independent review"
```

The local live recorder and compiled study-enabled Unreal module are required.
The command-line start keeps its manager alive until the finite game process
ends, finalizes its recorder and prints the retained identifiers. UI recording
Stop remains independent of game playback.
