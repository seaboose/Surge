# How I tested a claim about one hit

I built this to teach myself how to explain a finding to someone who can check the same recording. I picked one hit because I thought it would be easy to describe. Then I tried to tell two events apart using the clock.

## December 12, 2026 · 0.4.6

- **[The recording](#why-build-a-game-for-an-evidence-viewer)** — Why did I make a game for this? What happens if I look up a hit by time alone?
- **[The claim](#can-i-trust-a-sentence-because-surge-verified-the-citation)** — How could a report pass every citation check and still be wrong about reaction time?
- **[Automated tests](#which-checks-did-i-give-codex)** — What could I ask Codex to repeat? Where could we both make the same mistake?
- **[The notebook](#why-did-i-take-two-menus-out)** — Can I find my place after a restart? What should happen to my approval if I edit a sentence?
- **[The export](#what-did-i-ask-ai-to-test-at-the-security-boundary)** — What if my note looks like HTML?
- **[The Ghidra comparison](#why-keep-ghidra-outside-the-application)** — Which part of the sample did my collector miss?
- **[The release](#did-testing-a-new-profile-count-as-testing-a-clean-machine)** — Which saved data did I try? What do I still need to test on a different PC?
- **[Linked folders](#did-the-folder-test-actually-run)** — If the test skipped on my PC, where could I run it?

### Why build a game for an evidence viewer?

I wanted a question I could answer by reading the original data. If an attack fired and hit on the same tick, could I point another engineer to the exact line for each event? I can check that in a game I control. A verdict about somebody else's input would take evidence I don't have.

The [eight-second fixture](../demos/survive/standard-example.jsonl) is simulated. It contains 81 records. I picked this fixture because I already knew about the collision in its timestamps. That makes it a regression test. It tells me nothing about how often this happens in live play.

### What breaks if I use time as the key?

Two events share the time 2.050 seconds. I kept a deliberately simple alternative in the [replay check](../checks/threat-trace.test.mjs) so a reviewer can see what goes wrong.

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

### Which checks did I give Codex?

I gave Codex the repetitive work of reopening the same recording on Windows and checking where each citation landed after a restart. It also wrote code and drafted these notes. One limitation bothers me. Codex could see the fixture and the code when it wrote the tests. A mistaken assumption could show up on both sides and every test could still pass.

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

Codex also checked the running renderer's isolation settings. Those checks describe this window and these inputs. They can't establish that a desktop app is safe with an arbitrary file.

I followed E1 in an earlier draft myself and found the fire event at tick 123 in the appendix. I still need to try the current build with my own recording. [My review sheet](review-guide.md) keeps the remaining manual checks open.

### Why keep Ghidra outside the application?

I wanted an independent reading of a file I own. Wiring a second application into the desktop would add another dependency to every review. A [separate comparison](native-comparison.md) lets me inspect the measurements and their limits. I learned more from the range Surge missed than from the ten matches. It means I have to say exactly which bytes I sampled.

### Why did I split the session and notebook code before publishing?

I wanted to be able to answer a specific question from the code. If a recording finishes while I am reading an older one, which reply is allowed to change the screen? I had to follow the recorder through a thousand-line component to work that out. The new recording hook keeps the incoming buffer separate from what I'm looking at. Selecting a saved record goes through the replay hook.

One issue turned up in review. A slow refresh could replace a newer library result. I wanted a test that could reproduce that order without relying on a fast machine. The [request test](../checks/session-model.test.mjs) holds two promises open until the newest lookup finishes. An old result and an old error both have to stay out of the current view. A failure on the current request still has to show up.

The notebook presented a different risk. I could lose a sentence if rechecking the sources replaced the editable form. The desktop test writes a temporary sentence, moves to Export and checks the sources. When it comes back, the sentence must still be there. It also checks that export stays disabled during the edit. The [source guide](code-map.md) shows where each decision lives.

### Did testing a new profile count as testing a clean machine?

No. The first attempt didn't even open a window. The agent had set an optional launch variable to an empty string. The app expected valid JSON whenever the variable was present. The agent reproduced that failure in the parser and removed the variable from the test environment. The validation stayed in place.

The second run used empty profile folders with only Windows directories on the app's search path. That helps rule out an accidental dependency on my development tools. This computer still has my drivers and system libraries installed. I want someone unfamiliar with the project to try it on another Windows setup before I make a broader compatibility claim.

### Could a clean build still open the wrong library?

Yes. I had two builds pointing at one profile. The smaller build could open individual supported recordings, but it couldn't compare trials because the list included newer formats. Hiding the unsupported rows would have made a partial study look complete.

I tried separate copies first. The two compatible recordings opened with 2,761 and 2,794 records, and the comparison worked again. I kept the original profile intact and gave the experimental build its own full copy. This was a local change to my shortcuts and saved data. The Windows ZIP doesn't migrate anyone else's profile.

### What stops an experiment from slipping into the release?

I used to keep two nearly identical file lists. Only one decided what went in the source ZIP. A reviewer could have cloned a tracked file I never checked for export. I removed the extra list and made the [release check](../scripts/check_release.py) compare the remaining list with the Git index. Before staging the changes I ran it and saw both new tests missing from the index and the old list still tracked. After staging, all 240 paths agreed.

I asked Codex to compare both installations and rebuild the renderer in a separate directory. All seven output files matched the installed build. The experimental build had 29 additional desktop operations. I kept a [test of the 57 operations in this version](../checks/desktop-scope.test.mjs) so the next addition will need an explicit review. A matching list won't catch a change to what an existing operation does. That's why I also checked what happens when the renderer supplies a file path to a dialog operation.

The separate Ghidra exercise still belongs in the source. It lets me repeat a measurement and see where my collector missed data. The app doesn't start Ghidra or watch its projects.

### Did the folder test actually run?

On my PC, Windows wouldn't let the test create a symbolic link. That meant the check never reached the code I cared about. I asked Codex to run the original test against the same source on [hosted Windows and Linux](https://github.com/seaboose/Surge/actions/runs/49052776773). I made a skip count as a failure for that job. Both runs reached the check and passed.

[Run the checks](development.md) · [Follow the code](architecture.md)
