# Could Surge act on a file alert before awarding a point?

Surge withheld the point in all 20 trials where Insight reported a match in time. When I deliberately delayed the same result, the player kept the point in all 20 trials. A false match delivered on time could also cost a player a point.

I ran 100 trials on December 7, 2026, using an earlier development build of my Unreal Engine game, Surge Movement Lab. The [Windows desktop download](../README.md) is a separate build. Insight checks files for known patterns without running them.

## Direct file handoff in Unreal Engine 5.8.4

The median delay from file handoff to decision was 50.0 milliseconds (ms) across ten ordinary matches. Surge scheduled the point for the fifteenth game update in a standalone world. All ten points were still pending when the decisions arrived. To test a late match, I held back a correct answer until one update after the award.

I used harmless files. One clean comparison contained a matching byte sequence as ordinary data and had triggered an earlier rule. I kept that file for the revised test. In Ghidra I found two pieces of text used by the same function. Insight used them to draft a YARA rule that also required the byte sequence in a section marked as executable code.

Drafting and checking the rule had taken a median of 24.987 seconds over five earlier runs. Insight already had the revised rule when I started the game trials. [Study and rule details](https://github.com/seaboose/Insight/tree/main/cases/surge-detection/)

## File checks during two scripted Spillway Easy rounds

Surge awarded the point on the first update at or after a 250 ms deadline unless a match arrived first. A background task wrote the file and renamed it. Once per update, Surge looked for the new name and sent the file contents to Insight for a background scan.

Both rounds used seed 1337 and a limit of 60 frames per second. In the busy round I added 24 ms of work on each active test update to the thread responsible for checking files and settling the score. [Individual trial measurements](https://github.com/seaboose/Insight/blob/main/cases/surge-detection/measurements.json)

| What I observed | Standalone test | Normal round | Busy round |
| --- | ---: | ---: | ---: |
| Insight recognized the known file and Surge withheld the point | 10/10 | 5/5 | 5/5 |
| Surge awarded the point for a clean Windows file | 10/10 | 5/5 | 5/5 |
| Surge awarded the point for the harmless look-alike | 10/10 | 5/5 | 5/5 |
| Surge awarded the point before the deliberately delayed match arrived | 10/10 | 5/5 | 5/5 |
| Insight reported an input error and Surge awarded the point, as I had specified | 10/10 | 5/5 | 5/5 |

## File discovery took longer during the busy round

Surge typically took about 4 ms to notice the file in the normal round and about 20 ms in the busy round. Timing Insight’s scan alone would have missed that wait.

The file became visible between the start and end of the rename operation. When Surge saw it before the rename returned, I used that observation as the upper bound. The first two rows give bounds for the median of five ordinary matching trials per round.

| Time I measured | Normal round | Busy round |
| --- | ---: | ---: |
| File visible to Surge first seeing it, median | 3.725–4.353 ms | 19.364–20.045 ms |
| File visible to Surge’s decision, median | 53.388–54.036 ms | 70.980–71.660 ms |
| Time spent in Insight’s scan, median | 35.51 ms | 34.09 ms |
| Point scheduled to Surge’s decision, median | 58.77 ms | 76.94 ms |
| Point scheduled to Surge’s deliberately delayed decision, median | 268.18 ms | 291.19 ms |
| Time between Surge updates, median across active trials | 16.403 ms (403 intervals) | 25.633 ms (252 intervals) |

The slowest ordinary match occurred in the normal round. The upper bound from file visibility to decision was 102.84 ms there and 78.49 ms in the busy round.

Each round contained 432 gameplay records, including threat warnings and a hit. I repeated the same three nonempty files on one Windows PC with graphics off. Estimating how often a fair player could lose a point would require more clean files. I’d also need observations during regular play to measure how much time the game has to prevent a disruption.

## Planned check for fair play

I haven’t measured the cost of false alarms in ordinary play. I plan to leave scoring changes disabled and compare points earned with the decisions the rule would have made. I’ll play five fixed seeds twice each, alternating which load condition goes first. I’ll use my own inputs and leave challenge files out.

For each build and seed I’ll count points wrongly withheld out of all eligible points. I’ll list late decisions and missing observations separately, then review disagreements against their source events. Ten runs by one player can expose a failure but can’t estimate a population error rate.

## Recheck the numbers

I published the measurements for all 100 trials alongside a small program that recalculates the score counts and timing medians. From a copy of the study folder, run `python check.py` with Python 3.8 or newer. The checker uses the standard library. [Study folder](https://github.com/seaboose/Insight/tree/main/cases/surge-detection/) · [Results checker](https://github.com/seaboose/Insight/blob/main/cases/surge-detection/check.py)

I described the experiment in more detail in the [project report](https://github.com/seaboose/Insight/blob/main/cases/surge-detection/papers/Insight%20and%20Surge%20-%20Project%20Report.docx). I kept the original detection drill and the Windows library implementation plan in the same [papers folder](https://github.com/seaboose/Insight/tree/main/cases/surge-detection/papers/).
