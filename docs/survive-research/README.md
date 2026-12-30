# What the Survival 9.3.4 recordings establish

A second program confirmed how 727 games ended, including 332 full-minute finishes. Reconstructing the bot’s choices was harder. Counting accepted orders missed 23 clicks in Study 5, while counting attacks in Study 12 overstated how often the bot made a choice because a single order could start several attacks.

[Recording gaps](#recording-gaps) · [Studies 1–2](#studies-1-and-2) · [3–11](#studies-3-to-11) · [12–18](#studies-12-to-18) · [19–20](#studies-19-and-20) · [21–22](#studies-21-and-22) · [The fatal hook](#the-missed-hook)

I kept the original scores when I reviewed the explanations. The games used 190 distinct seeds. Repeating a seed let me compare outcomes from the same starting conditions.

<details>
<summary>Evidence record for the recount</summary>

I checked the explanations against 1,801,243 game events.

| Games in the recount | Number |
| --- | ---: |
| Previously reported through Study 20, across 166 starts | 669 |
| Studies 21 and 22 | 48 |
| Extra runs in Study 3 | 4 |
| Separate timing checks in Study 15 | 6 |
| Total | 727 |

</details>

## Recording gaps

After 621 events in a Hard reference game, the recorder overflowed. I kept the partial file for inspection and repeated the trial. The [standalone launcher](../../survival/9.3.4/play.py) now checks for incomplete recordings even when the game exits normally.

In Study 5, the writer reported no lost rows, but the game recorded an attack order only after it accepted a click. The bot logged 23 attempts without a corresponding order. I can’t recover a reason for each one.

Two of the attempts fell inside scoring windows. Counting the missing click changed one of those two classifications in a follow-up check. I left the original result in place because the human recordings have no equivalent record of attempts.

Across 72 games in Studies 19, 21 and 22, the game handled 9,780 of 9,787 commands sent. Seven went unread. Of the commands it handled, 9,702 became accepted actions and 78 attack moves produced no order. In Study 22 the log marked 1,370 commands as read one tick after the game handled them. One entry lagged by 15 ticks.

One player supplied both the training games and the three human comparison rounds, which came from an earlier build. A flag means the detector labeled a recording as AI. These games can’t establish the false alarm rate for new players or tell me how quickly a person reacts.

## Studies 1 and 2

In Study 2 the unchanged detector flagged 18 of 18 games without a separate walk order and missed all 12 that used one. Every bot could move as part of an attack.

In Study 1, the revised bot dealt more damage on four of six starts. The median paired changes were +30 damage and zero seconds of survival. The detector flagged all six AI openings I’d held out, but they covered just three starts.

For Study 2 I ran five versions of the bot on six new Easy starts. Each played from 640 × 360 images at about 15 frames per second. I kept the detector fixed.

| Controller | Damage change | Survival change | Bolt hits / casts | Blocks / casts | Detected |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | — | — | 70/91 | — | 6/6 |
| Aim only | +11 | 0 s | 81/86 | — | 6/6 |
| Shield only | +105 | +9.95 s | 104/120 | 13/18 | 6/6 |
| Movement only | −50.5 | −3.14 s | 55/79 | — | 0/6 |
| Combined | +47 | +13 s | 97/121 | 14/19 | 0/6 |

Damage and survival changes are medians of paired differences from the baseline. Hit and block totals pool the six games per version. Shield outlasted the baseline on every start, while the movement-only bot dealt less damage on every start. The detector missed that bot even when it played worse.

I reproduced all 15,673 image decisions in Study 2, but 8 of the 1,926 commands the game read lacked a request timestamp. Only 1,233 of 1,270 scoring events had a flash I could distinguish. Since several scores can share a frame, I counted points from game events.

### Check the numbers

`python docs/survive-research/recheck.py` recomputes the Study 2 table from [round summaries](rounds.csv) and [fixed class averages](means.json). Run it from the repository root with standard Python. It covers the public summary data only. I used Codex to help write the checks and rerun the comparisons on the private archive.

The detector compares four fractions from ticks 61 through 420, six seconds at 60 ticks per second. Euclidean distance to the nearer class average determines the label. The rule abstains on ties.

| Measurement | Numerator | Denominator |
| --- | --- | --- |
| Movement | Ticks spent moving | 360 ticks |
| Turns | Intervals with a turn of at least 20° during continuous movement | Six one-second intervals |
| Requests | Intervals with a request | Twelve half-second intervals |
| Ability use | Request ticks with an ability | All request ticks, with a score of zero if there are none |

## Studies 3 to 11

Several detectors gave the same answers as a much simpler rule. The clearest case was Study 3, where Bolt timing alone reproduced even the false alarm.

Flag rates include every eligible recording, even when the detector abstained and gave no answer. The longer test in Study 8 used five warnings and five successful outgoing hits, while Studies 9 through 11 used four warnings.

| Study | Recorded result | What limits the conclusion |
| --- | --- | --- |
| 3 · Detector | The rule flagged 20/20 AI openings and 1/3 human games. | Checking how quickly the player used Bolt again reproduced all 23 answers. I kept four extra checks separate. |
| 4 · Context | The rule flagged 10/17 eligible games, including 4/5 by Independent and 0/6 by Combined. | One run lacked approval during play. In 67 of 68 attack starts, an earlier order could explain the attack. |
| 5 · Intent | The original rule flagged 3/16 AI openings. | [Missing attempts](#recording-gaps) make it unsafe to interpret a gap as a decision to wait. |
| 6 · Field | A wider search found both overlapping warnings in 8/14 images, up from 0/14. | The tracker only watched. It never controlled the shield. |
| 7 · Cue | The game accepted six adjusted clicks. Five led to attacks and two first attacks hit. | I didn’t test the original clicks from the same positions. |
| 8 · Split | The game accepted 2/5 adjusted clicks under Compact and 6/6 under Standard. The detector flagged 4/12 openings and 0/12 longer windows. | A separate model, Qwen, declined to classify four AI games. |
| 9 · Tempo | The rule flagged 2/12 openings and 6/12 longer windows. | Removing the delays left all 12 longer AI labels unchanged, while human flags fell from two to one. |
| 10 · Pulse | The rule flagged 5/12 AI openings and all three human openings. It abstained on three AI games. The longer test flagged 3/12 AI and 2/3 human games. | Checking whether all four warnings went without a defense request reproduced all 15 longer verdicts. |
| 11 · Choice | The rule flagged 0/12 AI openings with one abstention. The longer test flagged 2/12 AI and 2/3 human games. | I got the same 15 longer verdicts by checking whether an attack move was the first order after at least two warnings. |

## Studies 12 to 18

Only five of 118 attacks credited in Study 12 came with a new order. I could count attack starts reliably, but a standing order meant the bot could keep attacking without making a fresh choice.

| Study | Comparison | What the records support |
| --- | --- | --- |
| 12 · Pair | The detector flagged 18/24 AI openings. I counted 118 attacks across 132 opportunities. | To date a decision, I need the order that started it. |
| 13 · Apex | Apex finished 6/12 games against Independent’s 4/12. Only 2 of 143 attacks switched attack mode on. | Apex II’s 4/6 came from unrelated starts. Two interrupted attempts stayed out of the scores. |
| 14 · Summit | Granite finished 3/8 games and Apex 2/8. | One start supplied 190 of Granite’s 203 extra damage. Models suggested settings offline and fixed rules played the games. A separate file-reading test couldn’t establish why earlier games stopped. |
| 15 · Ridge | Ridge and Granite each finished 10/12. Three of six separate timing checks changed the outcome. | After a summary mislabeled Ridge, I recovered its scores from the original assignments and replay. The timing checks stayed separate. |
| 16 · Branch | Recall finished 11/16. Across bots, 5/32 pairs changed outcome. | Recall’s 16 games cover eight distinct starts. |
| 17 · Arc | Recall finished 12/20 against 9/20 each for Phi and Granite II. The result changed in 17/50 pairs. | The logs support the finish counts. They lack reasons for two rejected moves. |
| 18 · Orbit | Orbit finished 15/24 games and Recall finished 14/24. | Four of Orbit’s eleven matching outcomes were double losses. |

## Studies 19 and 20

Orbit’s lead in repeatability disappeared on new starts. In Study 19, I ran each bot twice on 12 new Easy starts. Two finishes or two losses counted as a match.

| Bot | Study 18 matches | Study 19 matches | Study 19 finishes |
| --- | ---: | ---: | ---: |
| Recall | 6/12 | 10/12 | 18/24 |
| Orbit | 11/12 | 7/12 | 13/24 |
| Granite | 10/12 | 5/12 | 13/24 |
| Apex | 7/12 | 8/12 | 12/24 |

On five starts Recall repeated its outcome while Orbit changed. On two starts the reverse happened. With just seven starts separating them, the two-sided sign test gives 2 × (1 + 7 + 21) / 128 ≈ 0.453. I can’t tell which bot would repeat more often on another set of starts.

### Why the first defense was hard to compare

Recall lost a life within eight seconds in 4 of 12 games after moving and 8 of 12 after shielding. I assigned the first defense in these 24 separate games. By the time Recall had to act, the images already differed within each pair.

Study 20 reused the same 24 moments to simulate both choices from identical positions. My simulation sometimes put a click on the floor behind a wall. Checking the first click against walls raised the predicted losses after moving from 10 to 11, compared with 12 after shielding. The choices tied in 19 scenes. Later clicks still used a flat floor, and I can’t verify the outcome of a choice the bot never made.

My scoring rule credited 19 of the 24 forecasts for the actions Recall actually took. In the only fatal eight-second window it gave full credit for predicting the first hit, even though the simulator missed the second hit that ended the game.

### Counting losses in games that ended early

Including early losses reduced average squared probability error from 0.240859 to 0.236365. The 95% interval for the change across 22 starts ran from −0.012703 to +0.003393, which leaves open the possibility of no improvement. Of 196 older games reviewed for this separate estimate, 195 contributed 1,061 eligible windows and 444 of those contained a hit. Study 20 added no games.

## Studies 21 and 22

The original forecast matched 18 of 24 hit counts in Study 22. In the ten windows with a hit, it identified the right attacks in order at the recorded times only once. The revisions did no better on that measure.

| Study and forecast | Correct hit counts | Exact sequences in windows with hits |
| --- | ---: | ---: |
| 21 · Original | 22/24 | 3/6 |
| 21 · Revised timing and direction | 18/24 | 4/6 |
| 22 · Original | 18/24 | 1/10 |
| 22 · Revision specified before testing | 15/24 | 1/10 |
| 22 · Timing and ring changes tried afterward | 16/24 | 1/10 |

Each study compared forecasts on 12 pairs of games. In Study 21 the revision got one more sequence right while matching four fewer counts. I replaced one start in both assignments when a desktop check expected a monitor receipt from a game running offscreen. An overflow required a separate repeat. I excluded the failed attempts and kept eleven later decisions separate.

The Study 22 revision restored Recall’s memory and timed decisions from the source image. It also accounted for fading explosions. The count error got worse on three starts and tied on nine. A later retest used recent frame intervals and the visible edge of each ring on those same games. I kept the original forecast as the baseline.

On seed 997830 the original predicted a death but got the hooks wrong. The planned revision missed that death. In a separate check of seven later decisions with one life left, the timing and ring revision predicted survival every time. Its six correct answers hid the only fatal case.

<a id="the-missed-hook"></a>

## Why the forecast missed the fatal hook on seed 406095

An extra dodge took the simulated player clear of the hook, but replaying the recorded commands reproduced the fatal hit at tick 3455. I could also reproduce the bot’s decisions from all 864 saved images (712 waits and 152 commands). Restoring its memory after tick 3114 reproduced the next 84 decisions.

The bot counted images between actions, while my forecast assumed a regular gap between images. From a shared state at tick 3117 the paths first split at 3157, when the forecast delivered an attack order three ticks late. That 50-millisecond delay put the players 11.08 cm apart. Correcting the delay alone still left the simulated player alive.

![Distance between the two paths grew to 121.15 cm at the hook warning. The simulated player dodged a bomb and cleared the hook.](hook-paths.svg)

By the time the hook warning appeared on both paths at tick 3395, the players were 121.15 cm apart. On the forecast path a bomb looked close enough to trigger a dodge. The game drew a warning at tick 3401, but I have no saved bot image for that tick. In the next saved image the bomb was outside the bot’s dodge threshold.

Removing the extra move at tick 3404 restored the fatal hit at 3455 when I kept every later click and delivery time fixed. Once I let the bot decide again, it raised a shield and survived. This replay isolates the effect of one move in a known game. It can’t tell me whether a fix would work on fresh starts.

## What I need from the next recording

If the game returned a unique command ID with each reply, I could match a rejection to the right click even when two commands arrive together. A recorded decision to wait needs its own entry. In this game the bot received images two to six ticks apart, a gap the forecast needs to predict.

An interrupted write left earlier verified rounds available in a disposable test copy. That [recovery check](../development-log.md) didn’t cover an installed upgrade. I keep incomplete rounds visible and out of the scores.

A fresh comparison requires fixed forecast rules and scoring criteria for missed deaths and false alarms. The simulator has to work from what it predicts the bot will see on its own route. Future recorded images would give away the answer.

To measure false alarms on people, I need consent and matched conditions. I’ll reserve entire player histories and unfamiliar bots for testing so their games never enter development. I’ll report false alarms by person and how often the rule couldn’t decide.

[Build the frozen game](../../survival/9.3.4/) · [Portfolio](https://seaboose.me/surge.html#survival-934)
