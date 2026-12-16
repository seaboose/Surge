import React from "react";
import { Info } from "../Info.jsx";
import { MarkerTimeline } from "./MarkerTimeline.jsx";
import ResizableReview from "../ResizableReview.jsx";
import ReplayControls from "./ReplayControls.jsx";
import Arena from "./ArenaReplay.jsx";
import ThreatTrace from "./ThreatTrace.jsx";
import Inspector from "./SelectedEvidence.jsx";

// Keep the timeline, arena and inspector mounted across stage changes so
// their local zoom and panel state survive a visit to the report.
export default function ReplayView({
  stage,
  session,
  selection,
  selectedName,
  attachedId,
  attachedButton,
  openAttachedCard,
  addSelection,
  finalized,
}) {
  const {
    snapshot,
    clock,
    duration,
    buffer,
    running,
    paused,
    follow,
    viewMode,
    busy,
    togglePause,
    resumeLive,
    pauseView,
  } = session;
  const {
    rows,
    events,
    points,
    selectedSeq,
    selectedRecord,
    selectedConstraint,
    inspectedRaw,
    constraints,
    domain,
    selectedTime,
    chooseConstraint,
    chooseRecord,
    changeDomain,
    togglePlayback,
    selectTime,
    reopenMark,
  } = selection;
  const capture = snapshot?.capture;
  const final = capture?.analysis_state === "complete";
  const isExample = capture?.provenance === "simulated_standard_example";
  return (
    <div
      className="survive-review-view"
      aria-label="Review workspace"
      hidden={stage !== "review"}
    >
      {rows.length === 0 && (
        <section className="survive-panel">
          <h2>No replay records</h2>
          <p>
            This recording has no replayable events. Choose another in Play
            &amp; record.
          </p>
        </section>
      )}
      {rows.length > 0 && (
        <>
          {snapshot?.view?.metadata?.display_truncated === true && (
            <p className="survive-error" role="status">
              This display is bounded and does not include every recorded item.
              Retained source evidence remains separate; do not interpret
              missing display items as missing source events.
            </p>
          )}
          <ResizableReview
            header={
              <div className="survive-studio-title">
                <div className="survive-field-heading">
                  <h2>
                    {viewMode === "saved"
                      ? "Recorded evidence"
                      : paused
                        ? "Pinned recording view"
                        : "Recording evidence"}
                  </h2>
                  <Info label="recorded evidence">
                    Replay, charts and the inspector share one selection. Select
                    a source record to see what happened at that moment.
                  </Info>
                </div>
                {selectedName && <small>{selectedName}</small>}
              </div>
            }
            timeline={
              <>
                <MarkerTimeline
                  controls={
                    <ReplayControls
                      clock={clock}
                      selectedTime={selectedTime}
                      duration={duration}
                      capture={capture}
                      isExample={isExample}
                      busy={busy}
                      constraints={constraints}
                      chooseConstraint={chooseConstraint}
                      togglePlayback={togglePlayback}
                    >
                      {(running || paused) && (
                        <div className="survive-controls survive-record-actions">
                          <button
                            disabled={viewMode !== "live"}
                            aria-pressed={paused}
                            onClick={togglePause}
                          >
                            {paused ? "Resume view" : "Pause view"}
                          </button>
                          <button
                            disabled={
                              !buffer ||
                              (follow && !paused && viewMode === "live")
                            }
                            onClick={resumeLive}
                          >
                            Follow latest recording
                          </button>
                        </div>
                      )}
                    </ReplayControls>
                  }
                  rows={rows}
                  selectedRecord={selectedRecord}
                  selectedConstraint={selectedConstraint}
                  final={final}
                  analysisState={capture?.analysis_state}
                  recordingId={capture?.recording_id}
                  events={events}
                  duration={duration}
                  onDomainChange={changeDomain}
                  points={points}
                  domain={domain}
                  time={selectedTime}
                  selectTime={selectTime}
                  constraints={constraints}
                  chooseRecord={chooseRecord}
                  chooseConstraint={chooseConstraint}
                  truncated={
                    snapshot?.view?.metadata?.display_truncated === true
                  }
                />
              </>
            }
            replay={
              <Arena
                key={capture?.recording_id}
                recordingId={capture?.recording_id}
                onPause={pauseView}
                onJump={reopenMark}
                rows={
                  Number.isInteger(selectedSeq)
                    ? rows.filter((r) => r.seq <= selectedSeq)
                    : rows
                }
                points={
                  Number.isInteger(selectedSeq)
                    ? points.filter((r) => r.seq <= selectedSeq)
                    : points
                }
                exactRecord={
                  Number.isInteger(selectedSeq) ? selectedRecord : null
                }
                time={selectedTime}
              />
            }
            evidence={
              <>
                <ThreatTrace
                  rows={rows}
                  selected={selectedRecord}
                  onSelect={chooseRecord}
                  truncated={snapshot?.view?.metadata?.display_truncated}
                />
                <div className="survive-evidence-action">
                  {attachedId ? (
                    <button
                      ref={attachedButton}
                      type="button"
                      onClick={openAttachedCard}
                      disabled={busy}
                      title={`Open evidence ${attachedId} in Explain`}
                    >
                      Attached as {attachedId}
                    </button>
                  ) : (
                    <button
                      onClick={addSelection}
                      disabled={busy || !selectedRecord || !finalized}
                    >
                      Add selection to investigation
                    </button>
                  )}
                </div>
                <Inspector
                  record={selectedRecord}
                  rawRecord={inspectedRaw?.record}
                  rawError={inspectedRaw?.error}
                  constraint={selectedConstraint}
                  capture={capture}
                  metadata={snapshot?.view?.metadata}
                  final={final}
                />
              </>
            }
          />
        </>
      )}
    </div>
  );
}
