# Record a Survive round and trace a finding back to the game

**Fire #24** and **Hit #25** both occur at tick 123 in the eight-second simulated example. To see why the event number matters, choose **Review example** on Home in 0.4.6. Select each event in **Threat history** and check its **Raw source record**. The dashed circle marks a recorded impact. You can attach each event separately, even though they share a timestamp. Neither time tells you when a player saw a warning.

A disabled recording uses a game profile this build cannot read. Keep the original build to review it. If the study list fails to load, comparison stays unavailable while compatible recordings still open individually.

## Record a new round

For the 0.4.6 candidate, open `Surge.exe` in the standalone package or `Start-Surge.cmd` in development. Changing steps preserves the selected evidence and report draft. Leaving Review stops replay playback.

1. Choose **Play & record**. In **Round setup**, select your alias, input condition, seed, phase and profile. Practice sessions stay out of comparison rates.
2. Select **Play and record trial**. Surge starts the recorder before launching a 60-second game and waits for that game to exit before allowing another trial. Reopen the collapsed setup panel to check your choices.
3. Right-click to move. S stops movement, Q dashes and E blinks.
4. Use **Inspect live recording** to open Review. **Pause view** freezes inspection while recording continues. F10 or the HUD’s **Stop recording** ends only the recording. The game keeps running and the partial recording remains Unknown.
5. Choose **Review this session** when capture ends. Completion leaves a paused view or a different saved session in place.

The recording strip shows both clocks and the number of records received. Check the last receipt time to see whether Surge is still receiving the records the game writes. If a heartbeat is missing or stale, the status is unavailable. Expand diagnostics to investigate a gap.

Use **Recordings** to open or rename a saved round or to record an existing or upcoming game source. The default name combines the session type with the local date and time. Choose **Open example** for the simulated recording.

Loading any recording enables Review and Explain, but Export also requires a report.

## Attach a moment in Review and cite it in Explain

The summary shows duration and counts of Review and Unknown observations. Expand it for hits, avoided initial threats, sampled coverage and definitions. Missing values stay unavailable.

Select a marker, graph interval or event row. The replay and inspector now refer to the same moment and source evidence. **Add selection to investigation** attaches the selection to a clean open report. If you need to save a draft or choose **New investigation** first, Surge keeps that moment pinned without discarding notes or moving the replay.

For an existing attachment, follow its ID, such as **Attached as E2**, from Review to the card in Explain. **Back to replay** restores the selected evidence and zoom range at the same time. Use the investigation picker to switch reports. Expand authorship and revision history as needed.

## Export a report with its verification status

Choose **Continue to export** to preview the report. The readiness panel checks saved text, citations, source verification, the question and conclusion, and analyst review. **Recheck evidence** preserves unsaved notes. **Edit report** returns to the preserved draft.

Drafts and incomplete investigations can be exported with warnings. Save edits and resolve unknown citation IDs before export. Surge rechecks the sources and writes a new HTML file without overwriting an existing report.

## Change the layout without losing your selection

Drag the divider between replay and evidence, or focus it and use the left and right arrow keys. Home and End select the limits, while **Reset review layout** restores the default split. In a narrow window the panes stack, but your selected moment stays the same when you resize.

The inspector shows the assessment and observed values alongside the allowance, coverage, event and time. Expand field help, identifiers, source details or raw JSON individually.

Use **Replay tools** to adjust the camera, map size or colors. Mark a location or the current player position to reopen that moment on this device. For a portable citation choose **Add selection to investigation**.

**Timeline** opens first. Switch to **Movement** or **Event records**, or use **Show together** to inspect a selection in multiple views. **Compare recordings** opens a second saved recording alongside the current summary. Study comparison and labels are available there.

## Read the clocks and coverage indicators

| Display | Meaning |
| --- | --- |
| Game elapsed / replay time | Recorded simulation time in seconds. |
| Recorder elapsed | Time the recorder has been running, including game startup. |
| Last receipt age | Time since receipt of source bytes. This cannot establish network latency or reaction time. |
| Sampled coverage | Fraction of game time supported by sampled position intervals. Near-100% values remain visibly below 100%. |
| Avoided initial threats | Initially threatening geometry that expired without a hit. This excludes terrain and does not establish that a particular input caused a dodge. |
| Amber Review | A measurement needs investigation. It cannot establish cheating. |
| Grey Unknown / missing data | Evidence is unavailable or unsupported. Leave it out of clean counts. |
| Cyan verified | Surge checked source consistency. Input origin remains unauthenticated. |

## Seek and zoom without changing a citation

| Control | Effect |
| --- | --- |
| Click or drag the full-round timeline | Pause replay and move the arena and inspector to the same time. |
| Arrow / Shift+arrow | Move 0.1 s / 1 s. |
| Home / End | Move to the beginning or end. |
| **Time & zoom** | Enter an exact time or viewing range. |
| **Zoom range** | Drag to select a range. Close the tools to seek again. |
| **Follow selected moment** | Restore the moving window. |

Changing the viewed range preserves the selected evidence and time. The Review lane uses amber diamonds, Coverage uses hollow squares and Events uses muted dots. **Filter events** narrows the display by kind. Open a counted cluster to pick an individual event. Enter or Space activates a single marker or listed event.

Grey spans mark gaps greater than 150 ms between recorded positions, including gaps that cross the viewed range. Overview gap indicators remain visible with event filters off. A display limit produces a separate warning.

**Play replay** advances at 0.5×, 1× or 2× recorded game time. Selecting a marker or hiding the window pauses replay while live recording continues. Raw inspection resumes on pause to avoid queuing one request per animation frame. Replay leaves positions unknown across gaps and blinks. Reconstructed projectile flight carries a label.

## What the recorder can confirm at shutdown

The local, unsigned HUD channel links the trial to its recording and can request only recorder stop. It stays separate from the 31-field telemetry stream, detector inputs and study labels. The recorder briefly drains pending data when the game closes. A normal exit alone cannot establish completeness.

See [study guidance](survive-study.md) for repeated collection and independent labels, and [investigation guidance](survive-investigations.md) for source and revision checks. Human comparisons require actual play and independent review. Automated sessions cannot supply a human baseline.
