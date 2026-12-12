# How I tested a claim about one hit

## December 12, 2026 · 0.4.6

### Why build a game for an evidence viewer?

I wanted a question I could answer by reading the original data. If an attack fired and hit on the same tick, could I point another engineer to the exact line for each event? I can check that in a game I control. A verdict about somebody else's input would take evidence I don't have.

The [eight-second fixture](../demos/survive/standard-example.jsonl) is simulated. It contains 81 records. I picked this fixture because I already knew about the collision in its timestamps. That makes it a regression test. It tells me nothing about how often this happens in live play.

### What breaks if I use time as the key?

I asked the coding agent to work from the public release and keep the scope small. It found two events at 2.050 seconds. I kept a deliberately simple alternative in the [replay check](../checks/threat-trace.test.mjs) so a reviewer can see what goes wrong.

| Requested event | Game time | Last record at that time | Exact sequence in this recording |
| --- | ---: | --- | --- |
| Warning | 1.300 s | #16 sample | #15 warning |
| Fire | 2.050 s | #25 hit | #24 fire |
| Hit | 2.050 s | #25 hit | #25 hit |

A lookup that keeps the last record at each time returns **one of the three** requested events. The source sequence retrieves all three. I chose the lossy lookup to expose the ambiguity. Earlier versions already pinned sequences in reports. The change brings the distinction into the replay and makes it easy to see.

I still want time for scrubbing. When I select a specific record, the report keeps its recording ID and sequence. A linked movement rule also carries its own ID. The replay groups events by threat ID within the same session. It leaves the interval unknown if the display was truncated or the events conflict.

### Can I trust a sentence because Surge verified the citation?

Try this claim on paper first.

> The player reacted in 750 ms.

The arithmetic works. I subtracted the warning time from the fire time. Neither endpoint measures player input. Both came from the simulation. Even a movement command near the warning would leave me guessing what prompted it.

The [report check](../checks/test_report.py) writes a deliberately unsupported sentence in a temporary draft. Here is what the agent observed when it ran the real report store.

| Change | Result | What I can conclude |
| --- | --- | --- |
| Cite an absent card | Save refused | A dangling reference is detectable. |
| Change the source after attaching it | Navigation blocked, pinned copy retained | I can still inspect the saved observation. |
| Put the unsupported sentence beside a real citation | Draft saved, source verified | A consistent source can accompany a bad conclusion. |
| Export an empty draft | Verification reads `empty` | There was no evidence to check. |

I kept that third case as a passing test of a limitation. Automatically judging prose would be a different project. Surge now explains what the check covers on the exported page. A reviewer can open the raw records directly under the claim.

### Where did I use AI?

I chose to keep evidence review in Surge. Insight is a separate analysis project. I used OpenAI Codex as a coding agent. It inspected the public repository and the local experiments, wrote the changes and drove the Windows checks. It also drafted this entry. The agent saw the fixture before writing the test and had access to both the implementation and the assertions. That can hide shared mistakes.

One assumption failed immediately. The first desktop script looked for a report title field after pinning an event. The app was waiting for a dropdown choice. A new user with no reports now gets the creation form directly. The first restart test also reused a locator from the closed window. Fixing the test driver resolved that failure.

A copied profile caught a product bug the empty profile missed. An incompatible trial stopped the entire review screen from loading. I kept recording access independent of the trial list and withheld comparison when the list couldn't be read. Silently dropping rounds could change the result of a study.

These checks evaluate the software and an example of faulty reasoning. I haven't independently scored a model or measured a person's reaction. No AI service runs in the desktop review path.

### How would I challenge my own conclusion?

Before opening the example, write down which observation would establish player input. Then check the [data](../demos/survive/standard-example.jsonl) without the UI. Compare your selected sequences with the report. A reviewer should be able to disagree with my interpretation and still find the same records.

For a future AI study I'd reserve unseen recordings, write the answer key before the model gets them and log the exact prompt with the model version. I'd score citation accuracy separately from unsupported inferences. My first comparison would give the same questions to a model with and without source sequences. The result I'd care about most is a confident answer on a question the recording cannot resolve.

[Run the checks](development.md) · [Follow the code](architecture.md)
