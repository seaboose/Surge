# Verify a saved citation against a Survive recording

Two events share a timestamp in this exercise. A report can reopen at the right time and still point to the wrong event. Codex helped me build the interface and write regression tests, so I wanted an independent check against the recording.

## Check event selection and report export in 0.4.6

Start with a fresh report in the [0.4.6 source build](development.md#run-the-electron-desktop-from-source). Write down what you see before opening the answers. If the interface gives you a different result, keep that observation.

1. Launch the Windows app. Before looking at the answer key, note where you expect to find an example. Choose **Review example**. Use only **Threat history** to find two events that share a tick. Expand each raw record. Compare the event names and sequences with the corresponding lines of the [recording](../demos/survive/standard-example.jsonl).
2. Attach the fire event first. In a new draft's Observations, enter `Lab <b>sample</b> & "control" [E1]`. Save and export. Open the HTML offline. Copy what you see around the word sample. Follow E1 and write down its destination.
3. Return to the draft. Add a question and conclusion and cite every card. If you have checked the text, select the review box. Change the conclusion. What happens to the box? Leave this example as a draft.
4. Save a draft with a reason, quit and reopen the app. Find your report on Home and use its first card to return to the original event. Open an earlier revision from the history and try to edit it. Return to the latest revision. Note any point where you wonder which copy you're looking at.
5. If you have a [packaged 0.4.6 candidate](development.md#build-the-complete-windows-zip), extract the entire ZIP into a new folder on another Windows PC. Open Surge.exe without installing development tools. Repeat the example and export. Try one practice round from **Play & record**, then open **Review this session**. Keep any error text and record the Windows version alongside the ZIP hash. A new profile on the original PC only covers part of this check.
6. Optional [native exercise](native-comparison.md). Choose one range and compare its first recorded digest with the static readout by hand. Identify any range without runtime evidence.

| Build or hash, date | Task | Expected before opening | Observed and evidence location | Discrepancy or follow-up |
| --- | --- | --- | --- | --- |
| | | | | |

<details>
<summary>Compare your notes with the automated expectations</summary>

- The simulator emitted fire #24 and hit #25 on tick 123. Distinct sequences survive a round trip even though both times are 2.050 s. A warning interval says nothing about when someone noticed it.
- The literal text `<b>sample</b>` should appear with its angle brackets. E1 should jump within the document to the snapshot for `threat_fire`, sequence 24, tick 123. The original replay still needs its recording.
- An edit clears the check. Only the author can say whether the revised reasoning is sound. A local checkbox supplies no identity guarantee.
- The tertiary range has a static digest and no runtime sample. Its presence in the file is insufficient to infer its state during execution.

</details>

<a id="what-have-i-checked-myself"></a>

## My manual review and the automated checks

On December 12, 2026, I followed E1 in an earlier draft and found `threat_fire` on tick 123 in the evidence appendix.

Codex exercised the current candidate in a temporary profile. It verified the same-tick pair and the review reset. With the app closed, offline Edge displayed the sample markup literally and opened all three citations. The test supplied a save path and left the report in Draft.

I still need to try the native save dialog and review a recording of my own. The automated checks do not establish that the instructions are clear to a new reviewer.

## Failures that would block a release

I’d hold a release if a citation opened the wrong event. A report that executes imported markup or silently reopens a changed recording would also fail review. Preserve the exported draft and the exact recording in a private copy. Record the failing step before making changes. [Report an issue safely](../SECURITY.md).

[Automated checks](development.md) · [How the design changed](development-log.md)
