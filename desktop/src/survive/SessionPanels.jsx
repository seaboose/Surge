import React from "react";
import { Info } from "../Info.jsx";
import { RecordingStrip, SessionSummary } from "../SurviveFlow.jsx";
import TrialControls, { RecordingLibrary } from "./TrialControls.jsx";
import RecordingPanel from "./RecordingPanel.jsx";
import { number, pretty, viewRows } from "./replay-model.mjs";

// The recorder stays mounted across stages. Its status describes the live
// capture even when the review pane is showing a different recording.
export default function SessionPanels({
  stage,
  session,
  reviewRef,
  onInspect,
}) {
  const {
    active,
    snapshot,
    running,
    gameRunning,
    viewMode,
    paused,
    buffer,
    lastStatusAt,
    statusFailed,
    completedRecording,
    setupOpen,
    setSetupOpen,
    busy,
    error,
    setError,
    notice,
    act,
    resumeLive,
    namedSessions,
    sources,
    refreshLists,
  } = session;
  const health = active?.health || {};
  const capture = snapshot?.capture;
  const final = capture?.analysis_state === "complete";
  const recordingPanel = (
    <RecordingPanel
      active={active}
      running={running}
      hasRecording={Boolean(
        buffer?.capture?.records || viewRows(buffer).length,
      )}
      hidden={stage !== "play"}
      onInspect={() => {
        if (viewMode === "saved") resumeLive();
        onInspect();
      }}
    />
  );

  return (
    <>
      {" "}
      {(running || active?.finalizing) && (
        <div className="survive-scroll-target survive-live-session">
          <RecordingStrip
            capture={active}
            updatedAt={lastStatusAt}
            requestFailed={statusFailed}
            busy={busy}
            trialRunning={gameRunning}
            onStop={() => act("survive_stop")}
          />
          {recordingPanel}
        </div>
      )}
      {health.error && (
        <p role="alert" className="survive-error">
          {health.error}
        </p>
      )}
      {error && (
        <p role="alert" className="survive-error">
          {error}
        </p>
      )}
      {completedRecording &&
        (stage === "play" ||
          capture?.recording_id !== completedRecording.recording_id) && (
          <section className="survive-handoff" aria-label="Post-game handoff">
            <div>
              <div className="survive-field-heading">
                <h2>
                  {completedRecording.analysis_state === "complete"
                    ? "Recording saved"
                    : "Recording ended · review its coverage"}
                </h2>
                <Info label="saved recording">
                  The recording is available in your library. Review opens its
                  saved evidence from the beginning. You can rename it in Play
                  &amp; record.
                </Info>
              </div>
              <p>
                {number(completedRecording.source_elapsed_s, 1)} s of game time
                · {completedRecording.records ?? 0} records ·{" "}
                {pretty(
                  completedRecording.completion || completedRecording.state,
                )}
                .
                {paused || viewMode === "saved"
                  ? " Your current inspection stays in place until you choose Review."
                  : ""}
              </p>
              {gameRunning && !running && (
                <small>
                  The game is still running. The next round unlocks when it
                  exits.
                </small>
              )}
            </div>
            <button
              className="primary"
              disabled={busy}
              onClick={async () => {
                await act(
                  "survive_open",
                  { recording_id: completedRecording.recording_id },
                  "open",
                );
                reviewRef.current?.scrollIntoView({
                  block: "start",
                  behavior: "smooth",
                });
              }}
            >
              Review this session
            </button>
          </section>
        )}
      {!running && !active?.finalizing && active && recordingPanel}
      <details
        className="survive-panel survive-setup-disclosure"
        aria-label="Round setup"
        hidden={stage !== "play"}
        open={setupOpen}
        onToggle={(event) => setSetupOpen(event.currentTarget.open)}
      >
        <summary>
          <span>Round setup</span>
          <Info label="round setup">
            Choose the conditions for a new round. Starting the trial opens the
            game and records it with those settings.
          </Info>
        </summary>
        <TrialControls
          busy={busy || Boolean(active?.finalizing)}
          running={running}
          gameRunning={gameRunning}
          onAction={act}
        />
      </details>
      <p
        role="status"
        className="survive-notice"
        hidden={
          !["play", "review"].includes(stage) ||
          !(
            notice ||
            (paused && stage === "review") ||
            (viewMode === "saved" && running)
          )
        }
      >
        {notice}
        {paused && stage === "review"
          ? running
            ? " View paused; recording continues."
            : " View paused; use Follow latest recording to inspect the final state."
          : ""}
        {viewMode === "saved" && running
          ? " A separate live recording continues in the background."
          : ""}
      </p>
      <div
        className="survive-session-context"
        hidden={!["play", "review"].includes(stage)}
      >
        <div
          ref={reviewRef}
          className="survive-scroll-target"
          hidden={stage !== "review"}
        >
          {capture && (
            <details className="survive-summary-disclosure">
              <summary>
                Session summary{" "}
                <span>
                  {number(capture.source_elapsed_s, 1)} s ·{" "}
                  {final
                    ? snapshot?.view?.analysis?.counts
                      ? `${snapshot.view.analysis.counts.Review ?? "Unavailable"} to review · ${snapshot.view.analysis.counts.Unknown ?? "Unavailable"} cannot assess`
                      : "Assessment counts unavailable"
                    : "Assessment pending or incomplete"}
                </span>
              </summary>
              <SessionSummary snapshot={snapshot} />
            </details>
          )}
        </div>
        <div hidden={stage !== "play"}>
          <RecordingLibrary
            sources={sources}
            sessions={namedSessions}
            busy={busy || Boolean(active?.finalizing)}
            running={running}
            selectedId={capture?.recording_id}
            onAction={act}
            onRefresh={() => refreshLists().catch((e) => setError(e.message))}
          />
        </div>
      </div>
    </>
  );
}
