# How I tested a claim about one hit

I'm doing this for self-directed learning. I wanted to practice defending a small security claim in front of someone who can inspect the same data. I used OpenAI Codex for implementation and for the first draft of these notes. I identify the manual check separately.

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

### Why did I take two menus out?

The first screen offered a demo and a capture menu. Both asked me to choose a source before I'd seen what I could investigate. I wanted the first decision to be whether to inspect an example or record a round. Codex changed Home and put the tick next to the event. On returning, I can resume the report directly. I kept capture of the owned Windows sample off that main path.

I split playback timing out of the workspace so I can follow a click without reading the animation loop. The [desktop test](../checks/desktop-review.cjs) now follows the same path a reviewer would take. It opens the example with the keyboard, pins the two simultaneous events and a warning, then restarts the app. A screenshot alone wouldn't tell me if the links survived.

### Could my old decision end up on a different conclusion?

Yes. Editing reviewed text could carry its status into the next revision. I decided that even a small wording change needs another look. The editor now clears the check on edits. Codex wrote a [regression test](../checks/report-review.test.mjs) and exercised the reset in the desktop walkthrough. No automated run gets credit for human review.

### What did I ask AI to test at the security boundary?

I wanted to know what happened when an analyst pasted text that looked like formatting. The [export test](../checks/test_report.py) passes a harmless bold tag through the real report store. It checks the parsed HTML for active elements and links, then compares the embedded data with the original note. Another test saves two changes against one revision. The stale writer has to fail without replacing the first edit.

The agent also checked the running renderer's isolation settings. Those checks describe this window and these inputs. They can't establish that a desktop app is safe with an arbitrary file. I followed E1 in the sample export myself and found the fire event at tick 123 in the appendix. [My review sheet](review-guide.md) keeps the remaining manual checks open.

### Why keep Ghidra outside the application?

I wanted an independent reading of a file I own. Wiring a second application into the desktop would add another dependency to every review. A [separate comparison](native-comparison.md) lets me inspect the measurements and their limits. I learned more from the range Surge missed than from the ten matches. It means I have to say exactly which bytes I sampled.

[Run the checks](development.md) · [Follow the code](architecture.md)
