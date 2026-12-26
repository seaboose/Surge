# Replay five Windows DLL cases without live collection

These five cases replay controlled observations from Surge's own Windows app. No compiler, running collector, network access or local approval file is needed to replay them.

After desktop setup, open **Case library** and choose how to read a file from this folder.

- **Open case file** lets you inspect the file without adding it to your library.
- **Import case** keeps a copy in your library.

Each case has four records from two samples of two ranges. Clear **Findings only** to see all four. Select record 3 to inspect the controlled observation and see which bytes it covers.

| File | Result across four records | Reason |
| --- | --- | --- |
| `approved-update.case.json` | 4 No finding | The reviewed v2 build matches its approval. |
| `unapproved-update.case.json` | 4 Review | The same legitimate v2 build lacks approval. |
| `changed-code.case.json` | 1 Review, 3 No finding | In the second sample, the first range differs from the approved bytes. |
| `unreadable.case.json` | 1 Unknown, 3 No finding | Only one range was readable in the second sample. |
| `outside-coverage.case.json` | 4 No finding | A controlled change outside both ranges went undetected. |

`expected.json` supplies separately declared per-record outcomes, coverage and file fingerprints. Expected outcomes and controller actions are never fields used by the detector. The scenarios check expected behavior on the included fixture. They cannot estimate detection accuracy in ordinary play.

## Changes to captures before publication

I kept the code bytes, module fingerprints, permissions and approval comparisons from each capture. Paths became fixed DLL filenames. I normalized process IDs, process creation identity, load addresses, session names, dates and sample positions. Each pair of samples forms a four-record window. Timing was set to zero, so these files cannot support performance claims.

Case and source fingerprints were recomputed after normalization. Each manifest entry also retains a fingerprint of the original selected capture. A fingerprint alone cannot authenticate its source. Local baselines remain private and unchanged.

## Live collection in the 0.4.6 candidate

[Build the native targets](https://github.com/seaboose/Surge/blob/main/native/README.md#build-and-check-the-public-source) and [review and approve the exact v2 sample](https://github.com/seaboose/Surge/blob/main/native/README.md#approve-and-collect), then choose **Native lab → Start collection → Inspect snapshot**. **Stop collection** opens the final snapshot without another inspection step. Replay and live collection use the same Python decision logic, but opening a case does not start a collector or require a local approval. The collector covers two ranges totaling 15 bytes and can miss changes that occur entirely between samples.
