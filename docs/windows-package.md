# Run Surge on Windows

These controls are for the 0.4.6 candidate. In the [0.4.5 Windows release](https://github.com/seaboose/Surge/releases/tag/v0.4.5), choose **Try Demo → Survive** to open the example.

Extract the complete Windows ZIP into a new local folder and open **Surge.exe**. Keep the extracted files together. The package includes the required runtimes, so no development tools are needed.

- **Review example** opens a simulated hit without starting the game. Select the warning and fire records to inspect their time difference.
- **Open evidence** imports supported records.
- **Play & record** opens Survive for new and saved rounds.
- **Resume report** returns to the most recent saved report when one exists.
- **Native lab** opens collection for the included Windows sample.
- **Tools → Case library** opens saved or portable cases.
- **Home** returns without clearing evidence or stopping collection.

**Inspect snapshot** freezes a copy for review while collection continues. **Save case** saves that copy. If you choose **Export captured records** later, you’ll get the newer capture window. **Stop collection** ends capture and opens the final retained snapshot.

The `demos/native` folder contains saved examples with their original provenance.
Use **Case library → Open case file** to inspect one or **Import case** to add it
to the library. A result of **No finding** applies only to measured observations and ranges.

Surge keeps your saved work in the user profile outside the application folder. Before replacing a package, export important cases and close Surge and its game. Extract the replacement to a new folder. Reopen your saved work before retiring the old package. Keep files from different versions separate.

If startup fails, save the message and its diagnostic location. Extract a complete copy again. A developer runtime cannot replace missing bundled files. Treat packages as unsigned unless the release says otherwise. A matching hash verifies file contents but cannot identify the publisher.

See the [Survive walkthrough](standalone-demo.md) and [security scope on GitHub](https://github.com/seaboose/Surge/blob/main/SECURITY.md).
