# Survival 9.3.4 · What the recordings can tell me

[Recording gaps](#recording-gaps) · [Studies 1–2](#studies-1-and-2) · [3–11](#studies-3-to-11) · [12–18](#studies-12-to-18) · [19–20](#studies-19-and-20) · [21–22](#studies-21-and-22) · [The missed hook](#the-missed-hook)

I built Survival to test how much I could learn about a player from their movement. I kept the game rules fixed and had bots play from screenshots. In the first write-up I said I could match each action to the image the bot saw. That claim went beyond what I’d recorded.

I went back through the archived games with a separate program. It read 1,801,243 events and reproduced the recorded game outcomes, including 332 finishes. A finish means lasting the full minute. The original scores stay on record. The notes below correct what I inferred from them.

**Where the totals come from.** My earlier count of 669 AI rounds on 166 starts covered the scored work through Study 20. Studies 21 and 22 added 48 games. The full archive also includes four extra checks from Study 3 and six timing repeats from Study 15. That brings it to **727 games across 190 distinct seeds**. A seed sets the starting conditions. Replaying it gives another observation of that start.

## Recording gaps

The recorder overflowed after 621 events in a Hard reference game. I kept the partial run out of the comparison and repeated it. The [standalone launcher](../../survival/9.3.4/play.py) checks for an incomplete recording even if the game exits normally. A complete file can still omit something I needed.

In Study 5 the writer reported no lost rows. The game logged an attack order only after accepting it. The bot’s own records showed 23 attempts that never became orders. I can’t recover a reason for each one. Two fell inside the intervals I used for classification. Counting the extra attempt changed one of those two answers in a follow-up check. The human recordings lack an equivalent record of attempts. I kept the original comparison.

Later I followed commands through 72 games from Studies 19, 21 and 22. Of 9,787 commands sent, seven went unread. The game handled 9,780. Of those, 9,702 became accepted actions and 78 attack moves produced no order. The time an image showed a command had been read could differ from the time the game acted on it.

The three human comparison rounds came from one player who also supplied training games. Those rounds used an earlier build. A flag here means a rule labeled a recording as AI. The results can’t tell me how often I’d flag a new player. Timing a script says nothing about a person’s reaction time.

## Studies 1 and 2

**1 · Vision.** The revised bot dealt more damage on four of six starts. The median gain was 30 damage, with no median gain in survival time. The first detector flagged all six AI openings I’d set aside. They covered only three starts.

**2 · Fresh.** I ran five versions of a bot on the same six new Easy starts. Each received 640 × 360 images at about 15 frames per second. With direct movement, a bot could issue a walk order independently of an attack. Every version could move while attacking.

| Controller | Damage change | Survival change | Bolt hits / casts | Blocks / casts | Detected |
| --- | ---: | ---: | ---: | ---: | ---: |
| Baseline | — | — | 70/91 | — | 6/6 |
| Aim only | +11 | 0 s | 81/86 | — | 6/6 |
| Shield only | +105 | +9.95 s | 104/120 | 13/18 | 6/6 |
| Movement only | −50.5 | −3.14 s | 55/79 | — | 0/6 |
| Combined | +47 | +13 s | 97/121 | 14/19 | 0/6 |

Changes are median differences from the baseline on the same start. I pooled hits and blocks across games. Shield outlasted the baseline on every start. The unchanged detector flagged all 18 games without separate walk orders and missed all 12 with them. The movement-only bot dealt less damage on every start. Getting past this rule didn’t require playing better.

I reproduced all 15,673 image decisions in this test. Eight of the 1,926 commands read had no request timestamp. I could distinguish a flash on screen for 1,233 of 1,270 scoring events. Multiple scores can share a frame. I used the game events to count points.

### Check the numbers

Run `python docs/survive-research/recheck.py` from the repository root. It uses the standard library to recompute **Study 2** from [round summaries](rounds.csv) and [fixed class averages](means.json). It does not reproduce the private archive review. I used Codex to help write the checks and run the comparisons. The bots made their own decisions from images.

The rule uses ticks 61 through 420, six seconds at 60 ticks per second. It measures the fraction of ticks moving and the share of six one-second intervals with a turn of at least 20° during continuous movement. It also uses the share of twelve half-second intervals with a request and the fraction of request ticks with an ability. The nearer class average by Euclidean distance sets the label. A tie means the rule abstains.

## Studies 3 to 11

These tests changed the detector or the bot. Flag counts include all eligible rounds in the denominator. An abstention means the detector gave no answer. Study 8 followed five warnings and five successful outgoing hits. Studies 9 through 11 used four warnings for the longer comparison.

**3 · Detector.** The new rule flagged 20 of 20 AI openings and one of the three human games. Checking only how quickly the player used Bolt again gave all 23 of the same answers. That one habit could explain the result. I counted four extra runs separately.

**4 · Context.** The rule flagged 10 of 17 eligible games, including four of five with the Independent bot and none of six with Combined. One run lacked approval during play and stayed out. Of 68 attack starts I’d counted, 67 had no fresh order during the opening. A standing order can keep firing.

**5 · Intent.** The original rule flagged 3 of 16 AI openings. The [missing attempts](#recording-gaps) make a quiet interval hard to interpret. I can’t assume a bot chose to wait.

**6 · Field.** A wider search picked up both overlapping warnings in 8 of 14 images. The earlier search never found both. The new tracker only watched, so the result tells me nothing about whether it would have saved a life.

**7 · Cue.** The game accepted all six adjusted clicks. Five led to attacks and two first attacks hit. I didn’t test the original clicks from the same positions, so I can’t credit the adjustment for those hits.

**8 · Split.** The game accepted two of five adjusted clicks with the compact setting and six of six with the standard one. The detector flagged 4 of 12 openings and none of the longer windows. A separate model, Qwen, declined to classify four AI rounds. Reporting only the answers would hide that gap.

**9 · Tempo.** The detector flagged 2 of 12 openings and 6 of 12 longer windows. Taking the delays out of the calculation left all 12 longer AI labels unchanged. Human flags fell from two to one. I had little evidence that reaction delay explained the AI results.

**10 · Pulse.** The rule flagged 5 of 12 AI openings and abstained on three. It flagged every human opening. In the longer windows it flagged three AI games and two human games. Checking whether all four warnings went without a defense request reproduced all 15 answers in the longer windows.

**11 · Choice.** No AI opening drew a flag. One went unclassified. In the longer windows the rule flagged two AI games and two human games. A simpler check gave all 15 of the same answers. After at least two of the four warnings, was the first explicit order an attack move? I’d test that simpler explanation before adding more inputs.

## Studies 12 to 18

**12 · Pair.** The detector flagged 18 of 24 AI openings. I credited 118 attacks across 132 opportunities. Only five of those 118 came with a new order. To measure a fresh choice, I need the order that started it.

**13 · Apex.** Apex finished 6 of 12 games against Independent’s 4 of 12. Just two of 143 credited attacks switched attack mode on. I kept Apex II’s four finishes on six unrelated starts separate. Two interrupted attempts stayed out of the scores.

**14 · Summit.** Granite finished three times on eight starts and Apex twice. One start accounted for 190 of Granite’s 203 extra damage. Models suggested settings offline. Fixed rules played the games. A separate test found failures reading the old command files, but it couldn’t establish why the earlier games stopped.

**15 · Ridge.** A summary gave Ridge the wrong name. I checked the original assignments and replayed the records to recover the scores. Ridge and Granite each finished 10 of 12 games. In six separate timing checks, the outcome changed three times. I kept those checks outside the comparison.

**16 · Branch.** Recall finished 11 of 16 games on eight starts. Across the bots, five of 32 pairs ended differently the second time. Counting 16 different starts for Recall would double the sample.

**17 · Arc.** Recall finished 12 of 20 games. Phi and Granite II each finished nine. Across all five bots, 17 of 50 pairs changed outcome. Two rejected moves had no recorded reason. I can count the finishes without knowing why those clicks failed.

**18 · Orbit.** Orbit finished 15 of 24 games and Recall finished 14. Orbit repeated its result on 11 of 12 starts, but four of those matches were pairs of losses. I tested that apparent lead again on fresh starts.

## Studies 19 and 20

### Did Orbit repeat its result more often than Recall?

**19 · Trace.** I ran each bot twice on 12 new Easy starts. A match meant two finishes or two losses on the same start.

| Bot | Study 18 matches | Study 19 matches | Study 19 finishes |
| --- | ---: | ---: | ---: |
| Recall | 6/12 | 10/12 | 18/24 |
| Orbit | 11/12 | 7/12 | 13/24 |
| Granite | 10/12 | 5/12 | 13/24 |
| Apex | 7/12 | 8/12 | 12/24 |

The lead reversed. Only Recall repeated on five starts and only Orbit on two. With just seven starts separating them, the evidence is weak. The two-sided sign test gives 2 × (1 + 7 + 21) / 128 ≈ 0.453.

In 24 separate games I assigned Recall its first defense. It lost a life within eight seconds in 4 of 12 games after moving and 8 of 12 after shielding. The pairs started on the same seed, but the images already differed when Recall had to act.

**20 · Recorded loss.** I reused those 24 moments to simulate both defenses from each position. My simulation sometimes put the click on the floor behind a wall. Checking the first click against walls changed the simulated losses after moving from 10 to 11. Shielding gave 12 losses. The choices tied in 19 scenes. Later clicks still used a flat floor. I can’t verify the result of an action the bot never took.

For the actions it did take, I counted 19 of 24 forecasts as correct because they agreed on whether the player lost any life. In the only fatal eight-second window, the simulation got the first hit and missed the second one. My scoring rule gave it full credit.

I also rechecked 196 older games for a separate risk estimate. Of those, 195 contributed 1,061 eligible windows, including 444 with a hit. Counting losses that ended early lowered the average squared probability error from 0.240859 to 0.236365. The 95% interval for the change across 22 starts ran from −0.012703 to +0.003393. It includes zero. Study 20 added no games.

## Studies 21 and 22

I started scoring the number of hits separately from the exact sequence. For an exact match the forecast had to identify the right attacks in order at the recorded times. The last column considers only windows where the player actually got hit.

| Study and forecast | Correct hit counts | Exact sequences in windows with hits |
| --- | ---: | ---: |
| 21 · Original | 22/24 | 3/6 |
| 21 · Revised timing and direction | 18/24 | 4/6 |
| 22 · Original | 18/24 | 1/10 |
| 22 · Revision specified before testing | 15/24 | 1/10 |
| 22 · Timing and ring changes tried afterward | 16/24 | 1/10 |

**21 · Accuracy.** Within each study I compared forecasts on the same 12 pairs of games. The revised forecast got one more sequence right while matching fewer counts. The desktop check expected a monitor receipt from a game running offscreen. I replaced that start for both assignments. A separate recording overflow required a repeat. I kept the failed attempts out of the comparison. Eleven later decisions were a separate check.

**22 · Observations.** I timed decisions from the source image and restored what Recall remembered. I also included fading explosions. The count error got worse on three starts and tied on nine. When I later tried recent frame intervals and the visible edge of each ring, I reused the same games. I kept the original forecast as the baseline. On seed 997830 it predicted a death but got the hooks wrong. The revision missed that death.

The next example comes from a separate check of seven later decisions with one life left. The timing and ring revision predicted survival every time. Six correct answers hid its failure on the only fatal case.

## The missed hook

In the forecast the bot dodged a bomb and escaped the hook. Replaying the recorded orders reproduced the fatal hit.

On seed 406095 I replayed the recorded commands and got the fatal hit at tick 3455. I also fed the bot all 864 saved images. It repeated 712 waits and 152 commands. Restoring its memory after tick 3114 reproduced the next 84 decisions. That gave me a way to check where the forecast went wrong.

The bot counted images between actions. My forecast assumed a regular gap between them. Starting from the same state at tick 3117, the paths first split at tick 3157. The forecast delivered an attack order three ticks late, a delay of 50 milliseconds. The positions were already 11.08 cm apart. Fixing that delay alone still left the simulated player alive.

![Distance between the two paths grew to 121.15 cm at the hook warning. The simulated player dodged a bomb and cleared the hook.](hook-paths.svg)

The hook warning appeared at tick 3395 in both cases. The gap was 121.15 cm. On the forecast path a bomb looked close enough to trigger a dodge. The game drew a warning at tick 3401, but I have no saved bot image for that tick. In the next saved image the bomb was outside the bot’s dodge threshold.

I removed the extra move at tick 3404 and kept all the later clicks and their times fixed. The hook took the last life at 3455. When I let the bot decide again after dropping that move, it raised a shield and survived. That explains one forecast error. It leaves open how well the next forecast will work.

## What I need from the next recording

I want each attempted command to carry an ID through to the game’s reply. That would let me match a rejection to the right click even when two commands arrive together. I’ll keep explicit waits separate from missing records. In this game the bot received images two to six ticks apart. I need to keep those times linked to the commands and test whether the forecast can predict the gaps.

The local panel still needs a test that cuts off a write and checks what survives a restart. I’ll keep incomplete rounds visible and out of the scores.

Before trying new seeds I need to lock the forecast rules and specify how I’ll score missed deaths and false alarms. The simulator has to work from what it predicts the bot will see on its own route. Future recorded images would give away the answer.

Testing a detector on people is a separate study. I need consent and matched conditions, with whole participants and unfamiliar bots held out of development. I’ll report false alarms by person and how often the rule couldn’t decide. Repeating my own games won’t answer that question.

[Build the frozen game](../../survival/9.3.4/) · [Portfolio](https://seaboose.me/surge.html#survival-934)
