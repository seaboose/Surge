# Survival 9.3.4 · From visible cues to AI behavior

I froze the gameplay rules to collect higher-quality data for AI behavioral analysis. For example, a shield can fire in response to the right warning and still expire before impact. Recording the source image, command time and contact separately lets me tell those cases apart.

I compared five image-only controllers on the same six matched seeds. Each used fixed rules and 640 × 360 game images sampled at about 15 Hz. The baseline aimed at the current target position. I tested predictive aim, tracking incoming warnings over successive images and direct movement independently, then together. I kept the previous behavior detector fixed.

**Across six fresh Easy seeds, the unchanged detector flagged all 18 AI rounds without direct movement and missed all 12 that used it. This small study shows how strongly the result depended on play style.**

| Controller | Damage change | Survival change | Bolt hits / casts | Blocks / casts | Detected |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | — | — | 70/91 | — | 6/6 |
| Aim only | +11 | 0 s | 81/86 | — | 6/6 |
| Shield only | +105 | +9.95 s | 104/120 | 13/18 | 6/6 |
| Movement only | −50.5 | −3.14 s | 55/79 | — | 0/6 |
| Combined | +47 | +13 s | 97/121 | 14/19 | 0/6 |

Changes are median differences from baseline on the same seed. Hit and block counts are pooled. Direct movement means issuing a separate walk order. All five controllers could move as part of an attack. The movement-only controller dealt less damage on every seed, so a missed detection did not imply stronger play.

## How did I check the data?

- All 17 completed gameplay comparisons matched the previous build. I rejected one incomplete Hard recording and repeated that reference case. All 41 scoring events in the rendered reference checks had a matching image.
- I reproduced all 15,673 image decisions offline. The game ran at 60 simulation steps per second. The recording separates a visible cue, an attempted action and the game’s decision. Eight recorded requests had no timestamp. In the AI trials, the image check found a distinct score pulse for 1,233 of 1,270 scoring events. Several events can share a frame.
- The detector used a six-second window from ticks 61 through 420. It compared time moving, turns, request activity and ability use with the two saved class averages. It correctly labeled all three archived human controls. Each seed was reused across conditions. The human recordings came from earlier builds. This small test cannot establish how often a new player would be mislabeled.

## Check the numbers

Run `python docs/survive-research/recheck.py` from the repository root. It uses the Python standard library and recomputes the comparisons and classifications from [AI round summaries](rounds.csv) and [fixed class means](means.json). Human recordings and individual human measurements stay private.

In each 360-tick window, movement is the fraction of moving ticks. Turns count one-second intervals containing a heading change of at least 20° during continuous movement. Requests count half-second intervals with at least one request. Abilities are the fraction of request ticks containing an ability. The closest mean by Euclidean distance sets the label. Ties count as abstentions.

[Build and run the frozen game](../../survival/9.3.4/) · [Portfolio](https://seaboose.me/surge.html#survival-934)
