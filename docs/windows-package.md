# Run Surge on Windows

These controls are for the 0.4.6 candidate. In the [0.4.5 Windows release](https://github.com/seaboose/Surge/releases/tag/v0.4.5), choose **Try Demo → Survive** to open the example.

This is my self-study build for examining game recordings. Extract the complete Windows ZIP into a new local folder and open **Surge.exe**.
Keep all extracted files together. No Python, Node, compiler, or Unreal Editor
installation is needed to run the complete package.

- **Review example** opens a simulated hit without starting the game. Select the warning and fire records to inspect their time difference.
- **Open evidence** imports supported records.
- **Play & record** opens Survive for new and saved rounds.
- **Resume report** returns to the most recent saved report when one exists.
- **Native lab** opens collection for the included Windows sample.
- **Tools → Case library** opens saved or portable cases.
- **Home** returns without clearing evidence or stopping collection.

During collection, **Inspect snapshot** opens a fixed copy while capture
continues. **Stop collection** opens the final retained snapshot. Use **Save
case** for the inspected investigation or **Export captured records** for the
current capture window. These can represent different moments.

The `demos/native` folder contains saved examples with their original provenance.
Use **Case library → Open case file** to inspect one or **Import case** to add it
to the library. A result of **No finding** applies only to measured observations and ranges.

Cases, recordings, and reports are stored in the local user profile outside the
application folder. Export important cases before replacing a package. Close
Surge and its game, extract the replacement to a new folder, and reopen saved
work before discarding the old package. Do not combine files from two versions.

If startup fails, preserve the message and its diagnostic location. Extract a
complete copy again. Installing a developer runtime cannot replace missing
bundled files. Packages are unsigned unless the release explicitly states
otherwise; hashes establish byte identity, not publisher trust.

See the [Survive walkthrough](standalone-demo.md) and [security scope](../SECURITY.md).
