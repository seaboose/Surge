# Could Surge act on a file alert before awarding a point?

I built a game for repeatable experiments and named it **Surge Movement Lab**, or **Surge** for short. I also built a Windows tool that checks files for known patterns without running them. I called it **Insight**. On December 7, 2026, I used a temporary score to measure whether Surge could act on Insight’s answer before a point went on the board. A late alert lets the score change. A mistaken one could cost a player a point they earned.

I ran the experiment in a development build of the game. The packaged Surge desktop app and its download instructions are described in the [project README](../README.md).

## First I gave Surge the file

I used harmless files throughout. In an earlier test, I used a tool for examining compiled code, Ghidra, to find two pieces of text used by the same function. Insight used them to draft a rule for a pattern scanner called YARA. A match also required a particular sequence of bytes in a part of the file marked as executable code. One clean comparison contained the matching byte sequence as ordinary data. An earlier rule had flagged that file, so I kept it in the experiment. In an earlier benchmark I timed five runs that each drafted and checked a rule. The median was 24.987 seconds. Insight already had the revised rule when I started the game trials. [Study and rule details](https://github.com/seaboose/Insight/tree/main/cases/surge-detection/)

I used the software that runs Surge, Unreal Engine 5.8.4, to run the first test in a standalone world. Surge handed the file to Insight and scheduled a point for the fifteenth game update. I repeated each of five conditions ten times. Across the ten ordinary matches, the median time from handoff to Surge’s decision was **50.0 milliseconds (ms)**. All ten points were still pending when the decision arrived. When I deliberately held a correct answer back until one update after the award, the player kept the point every time.

## Then I made Surge wait for a file during play

I ran two scripted rounds of Spillway Easy with the same starting number (seed 1337) and a cap of 60 frames per second. At the start of each trial Surge scheduled a point 250 ms ahead. A background task finished writing a file and renamed it. Once per update, Surge looked for the new name and sent the file’s contents to Insight for scanning in the background. Surge withheld the point if it received a match before the deadline. Otherwise it awarded the point on its first update at or after the deadline.

In the busy round I gave Surge 24 ms of extra work on each active test update, on the same thread that checked for files and settled the score. Each condition ran five times per round. The score told me whether a correct alert made a difference and whether an unrelated file cost the player a point. [Individual trial measurements](https://github.com/seaboose/Insight/blob/main/cases/surge-detection/measurements.json)

| What I observed | Standalone test | Normal round | Busy round |
| --- | ---: | ---: | ---: |
| Insight recognized the known file and Surge withheld the point | 10/10 | 5/5 | 5/5 |
| Surge awarded the point for a clean Windows file | 10/10 | 5/5 | 5/5 |
| Surge awarded the point for the harmless look-alike | 10/10 | 5/5 | 5/5 |
| Surge awarded the point before the deliberately delayed match arrived | 10/10 | 5/5 | 5/5 |
| Insight reported an input error and Surge awarded the point, as I had specified | 10/10 | 5/5 | 5/5 |

## Where the wait happened

I could see when the rename started and ended. The file became visible somewhere in between. If Surge saw it before the rename returned, that observation narrowed the bounds. In the first two rows below, the range gives the lower and upper bounds for the median of the five ordinary matching trials in each round.

| Time I measured | Normal round | Busy round |
| --- | ---: | ---: |
| File visible to Surge first seeing it, median | 3.725–4.353 ms | 19.364–20.045 ms |
| File visible to Surge’s decision, median | 53.388–54.036 ms | 70.980–71.660 ms |
| Time spent in Insight’s scan, median | 35.51 ms | 34.09 ms |
| Point scheduled to Surge’s decision, median | 58.77 ms | 76.94 ms |
| Point scheduled to Surge’s deliberately delayed decision, median | 268.18 ms | 291.19 ms |
| Time between Surge updates, median across active trials | 16.403 ms (403 intervals) | 25.633 ms (252 intervals) |

Surge typically took about 4 ms to notice the file in the normal round and about 20 ms in the busy round. Timing Insight alone would have missed that wait. The slowest ordinary match actually occurred in the normal round. The upper bound from file visibility to decision was 102.84 ms there and 78.49 ms in the busy round.

I found 432 gameplay records in each round, including threat warnings and a hit. The experiments ran on one Windows computer with graphics off, repeating the same three nonempty files. I would need more clean files to estimate how often a legitimate player might lose a point unfairly. Measuring how much time a game has to prevent a real disruption would also require observations during regular play.

## Planned check for fair play

I haven't measured how often this rule would cost a fair player a point in ordinary play. My first check will use a local copy of the game with scoring changes disabled. I'll play five fixed seeds twice each, once under normal load and once under added load, alternating which run goes first. I'll use my own inputs and keep challenge files out of these sessions.

Before each run I'll record the build and seed. I'll compare the points actually earned with the decisions the rule would have made. I'll report the number of points wrongly withheld out of all eligible points, with late decisions and missing observations listed separately. I'll review every disagreement against its source events. Ten runs by one player can expose a failure but can't estimate a population error rate.

## Recheck the numbers

I published the measurements for all 100 trials alongside a small program that recalculates the score counts and timing medians. From a copy of the study folder, run `python check.py` with Python 3.8 or newer. The checker uses the standard library. [Study folder](https://github.com/seaboose/Insight/tree/main/cases/surge-detection/) · [Results checker](https://github.com/seaboose/Insight/blob/main/cases/surge-detection/check.py)

I described the experiment in more detail in the [project report](https://github.com/seaboose/Insight/blob/main/cases/surge-detection/papers/Insight%20and%20Surge%20-%20Project%20Report.docx). I kept the original detection drill and the Windows library implementation plan in the same [papers folder](https://github.com/seaboose/Insight/tree/main/cases/surge-detection/papers/).
