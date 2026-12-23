# Survival 9.3.4 · From visible cues to AI behavior

[Studies 19 and 20. Repeatability and a missed hit](#studies-19-and-20)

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

## Recording checks

- All 17 completed gameplay comparisons matched the previous build. I rejected one incomplete Hard recording and repeated that reference case. All 41 scoring events in the rendered reference checks had a matching image.
- I reproduced all 15,673 image decisions offline. The game ran at 60 simulation steps per second. The recording separates a visible cue, an attempted action and the game’s decision. Eight recorded requests had no timestamp. In the AI trials, the image check found a distinct score pulse for 1,233 of 1,270 scoring events. Several events can share a frame.
- The detector used a six-second window from ticks 61 through 420. It compared time moving, turns, request activity and ability use with the two saved class averages. It correctly labeled all three archived human controls. Each seed was reused across conditions. The human recordings came from earlier builds. This small test cannot establish how often a new player would be mislabeled.

## Check the numbers

Run `python docs/survive-research/recheck.py` from the repository root. It uses the Python standard library and recomputes the comparisons and classifications from [AI round summaries](rounds.csv) and [fixed class means](means.json). Human recordings and individual human measurements stay private.

In each 360-tick window, movement is the fraction of moving ticks. Turns count one-second intervals containing a heading change of at least 20° during continuous movement. Requests count half-second intervals with at least one request. Abilities are the fraction of request ticks containing an ability. The closest mean by Euclidean distance sets the label. Ties count as abstentions.

## Studies 19 and 20

Playing competitive games made me curious about how much of a player’s behavior comes from habit. Sometimes a wall leaves me only one way to dodge. I used Survival to repeat a starting position and Surge to check how similar the games still were when the bot had to act.

### Did Orbit repeat its result more often than Recall on new starts?

In Study 18, Orbit repeated its result on 11 of 12 starting seeds. Four of those matches were pairs of losses.

For Study 19 I kept Survival 9.3.4 on Easy. I ran each of four screen-based bots twice on each of 12 new seeds, for 96 games. I decided up front to count a match if a bot survived the full minute twice or lost twice. I counted finishes separately.

| Bot | Study 18 matches | Study 19 matches | Study 19 finishes |
| --- | ---: | ---: | ---: |
| Recall | 6/12 | 10/12 | 18/24 |
| Orbit | 11/12 | 7/12 | 13/24 |
| Granite | 10/12 | 5/12 | 13/24 |
| Apex | 7/12 | 8/12 | 12/24 |

Orbit’s lead over Recall disappeared. On five starts only Recall repeated its result. On two only Orbit did. The other five were ties. That leaves just seven starts to tell the bots apart, too few here to draw a firm conclusion. For the two-sided sign test I counted how often seven fair coin flips would split at least that unevenly, 2 × (1 + 7 + 21) / 128 ≈ 0.453.

### From the same position, did moving prevent more life losses than shielding?

In 24 separate games I assigned Recall its first defense. It lost a life within eight seconds in 4 of 12 games when it moved and 8 of 12 when it shielded. Moving looked safer until I checked the screenshots. Even with the same seed, each pair of games had reached slightly different situations by the time Recall had to decide.

For Study 20 I simulated both choices from each of those 24 recorded moments, using the same rules for what the bot did next. I’d written the simulation to trace clicks straight to the floor, sometimes through a wall. Checking for walls on the first click changed the number of scenes where Recall lost a life after moving from 10 to 11. Shielding came to 12. The choices tied in 19 scenes. I’m leaving the bot’s defense alone. Later moves still use the floor approximation, and I can only estimate the result of the unplayed choice.

I checked the simulation against the choice Recall actually made. In the only eight-second window where Recall died, my code predicted one hit and missed the second one that killed it. I’d given the simulation credit for a correct prediction because I’d only asked whether Recall lost a life.

My score treated a bot that took a hit and survived exactly the same as one that died. I need to check deaths separately. Across 20 studies I’ve scored 669 AI rounds on 166 different starts. I still need to measure how much the same person varies across days and how often the detector flags people it’s never seen.

[Build and run the frozen game](../../survival/9.3.4/) · [Portfolio](https://seaboose.me/surge.html#survival-934)
