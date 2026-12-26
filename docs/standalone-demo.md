# Record a Survive round and export the evidence on Windows

The controls below belong to the 0.4.6 candidate. To open the example in the [0.4.5 Windows release](https://github.com/seaboose/Surge/releases/tag/v0.4.5), choose **Try Demo → Survive**. The [browser preview](https://seaboose.github.io/Surge/) shows screenshots from an earlier version.

You can [run the candidate from source](https://github.com/seaboose/Surge/blob/main/docs/development.md#run-the-electron-desktop-from-source). If you have a complete 0.4.6 Windows package, extract it into a new folder. Keep `resources` beside **Surge.exe** and open the executable. The package includes a cooked Windows Shipping build of the game with controlled practice modes. It runs without Unreal Editor or a separate Python or Node installation.

## Follow a timeline marker into a report

1. Choose **Review example** to open the simulated recording at the hit. In **Threat history**, compare Fire #24 with Hit #25.
2. To collect your own round, enter an alias in **Play & record**, choose a practice profile, and select **Play and record trial**.
3. In **Review**, select a timeline marker. The replay and evidence panel show that moment.
4. Select **Add selection to investigation**. Create or choose an investigation, cite the evidence, and save your notes.
5. Click **Attached as E1** in Review to open its card in Explain. **Back to replay** restores your time and zoom.
6. Open **Export**, recheck the evidence, and save the HTML report.

To compare movement, record one scripted legal round and one controlled speed round. An interrupted recording can leave intervals unassessed.

## Saved work and updates

Survive saves its telemetry and trial records under `%APPDATA%\surge-desktop\Survive` along with recordings and investigations. Other cases stay in the same application profile. The save dialog controls the location of exported reports.

Finish the game and close Surge before replacing the application. Extract the replacement into a separate folder and keep your user data in place. Development recordings remain in the original workspace. Keep private recordings out of the application package.

If game files or analysis assets are missing or inconsistent, extract a fresh
complete copy. Packaged launches must not fall back to an installed Unreal editor
or a developer Python installation. Keep both the original package ZIP and its
matching manifest when preserving a demonstrated version.

## Limits of a recorded comparison

A saved report lets a reviewer check the selected records against a movement rule. It cannot identify who supplied the inputs or establish how often the rule flags people incorrectly. The candidate is unsigned. Matching hashes show that the bytes agree but cannot authenticate the client.

See [workflow controls](survive-workflow.md) for event clusters and replay settings. The runtime package excludes development tools and private data.
