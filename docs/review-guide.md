# Can someone else check my work?

I built this exercise for personal study. I used Codex to implement the interface and write regression tests. Since it could read the implementation, I wanted a second check that started with the evidence.

## Try it before reading the results

Use a fresh report in 0.4.6. Write down what you see before opening the answers. If the interface gives you a different result, keep that observation.

1. Choose **Review example**. Use only **Threat history** to find two events that share a tick. Expand each raw record. Compare the event names and sequences with the corresponding lines of the [recording](../demos/survive/standard-example.jsonl).
2. Attach the fire event first. In a new draft's Observations, enter `Lab <b>sample</b> & "control" [E1]`. Save and export. Open the HTML offline. Copy what you see around the word sample. Follow E1 and write down its destination.
3. Return to the draft. Add a question and conclusion and cite every card. If you have checked the text, select the review box. Change the conclusion. What happens to the box? Leave this example as a draft.
4. Optional [native exercise](native-comparison.md). Choose one range and compare its first recorded digest with the static readout by hand. Which part of the result has no runtime evidence?

| Build or hash, date | Task | Expected before opening | Observed and evidence location | Discrepancy or follow-up |
| --- | --- | --- | --- | --- |
| | | | | |

<details>
<summary>Compare your notes with the automated expectations</summary>

- The simulator emitted fire #24 and hit #25 on tick 123. Distinct sequences survive a round trip even though both times are 2.050 s. A warning interval says nothing about when someone noticed it.
- The angle brackets around `<b>sample</b>` should be visible. The text stays literal. E1 should jump within the document to the snapshot for `threat_fire`, sequence 24, tick 123. The original replay still needs its recording.
- An edit clears the check. Only the author can say whether the revised reasoning is sound. A local checkbox supplies no identity guarantee.
- The tertiary range has a static digest and no runtime sample. Its presence in the file is insufficient to infer its state during execution.

</details>

## What have I checked myself?

On December 12, 2026, I followed E1 in the 0.4.6 test export. It took me to the evidence appendix and I saw `threat_fire` on tick 123. This was a spot check of the draft link. I haven't recorded a separate manual result for the literal formatting, the replay pair, the edit reset or the native digests. The automated walkthrough leaves its report in Draft.

## What would make me stop?

A link opening the wrong event would invalidate the workflow even if a screenshot looked right. I'd also hold a release if report text became active markup or if a changed source silently reopened. Preserve the exported draft and the exact recording in a private copy. Record the failing step before making changes. [Report an issue safely](../SECURITY.md).

[Automated checks](development.md) · [How the design changed](development-log.md)
