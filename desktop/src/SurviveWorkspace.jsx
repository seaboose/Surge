import React, {
  useEffect,
  useLayoutEffect,
  useMemo,
  useRef,
  useState,
} from "react";
import WorkspaceHeader from "./case-workspace/WorkspaceHeader.jsx";
import SurviveInvestigations from "./SurviveInvestigations.jsx";
import { WorkflowBar } from "./SurviveFlow.jsx";
import { useRecordingSession } from "./survive/useRecordingSession.jsx";
import { useReplaySelection } from "./survive/useReplaySelection.jsx";
import ReplayView from "./survive/ReplayView.jsx";
import { sessionApi as api } from "./survive/session-model.mjs";
import "./survive-review.css";
import SessionPanels from "./survive/SessionPanels.jsx";
import StudyComparison from "./survive/StudyComparison.jsx";
import {
  attachedEvidenceId,
  findVisitedEvidence,
} from "./survive/investigation-model.mjs";
import { recordingName } from "./survive/replay-model.mjs";

export default function SurviveWorkspace({
  onClose,
  onHome = onClose,
  startWithExample = false,
  initialReportId = null,
  settings,
}) {
  const [investigationOpenRequest, setInvestigationOpenRequest] = useState(0);
  const [attachRequest, setAttachRequest] = useState(null);
  const [investigationState, setInvestigationState] = useState(null);
  const [cardVisit, setCardVisit] = useState(null);
  const [stage, setStage] = useState(initialReportId ? "explain" : "play");
  const workspaceRef = useRef(null);
  const attachedButton = useRef(null);
  const nextStageFocus = useRef(null);
  const reviewRef = useRef(null);
  const requestNumber = useRef(0);
  const investigationLeaveGuard = useRef(() => true);
  const session = useRecordingSession({
    startWithExample,
    onOpen(nextStage, seq) {
      if (nextStage) setStage(nextStage);
      selection.reset(
        seq,
        undefined,
        nextStage ? "round" : selection.fixedDomain,
      );
    },
  });
  const selection = useReplaySelection(session);
  const {
    active,
    activeTrial,
    snapshot,
    setSnapshot,
    clock,
    running,
    gameRunning,
    viewMode,
    stopFollowing,
    busy,
    setNotice,
    act,
    namedSessions,
    trials,
    trialError,
    report,
  } = session;
  const {
    rows,
    selectedRecord,
    selectedConstraint,
    selectedTime,
    fixedDomain,
  } = selection;
  const { setPlaying, setTime } = clock;
  const capture = snapshot?.capture;

  const isExample = capture?.provenance === "simulated_standard_example";
  const selectedName = useMemo(() => {
    if (!capture) return "";
    if (isExample) return "Standard example · simulated";
    const saved = namedSessions.find(
      (item) => item.recording_id === capture.recording_id,
    );
    return (
      saved?.display_name ||
      recordingName(
        capture,
        activeTrial?.recording_id === capture.recording_id
          ? activeTrial.phase
          : undefined,
      )
    );
  }, [namedSessions, capture, isExample, activeTrial]);
  const investigationSelection = {
    display_name: selectedName,
    recording_id: capture?.recording_id,
    seq: selectedRecord?.seq,
    time_s: selectedRecord?.elapsed_s,
    constraint_id: selectedConstraint?.event_id || null,
    finalized: Boolean(
      capture &&
      ["complete", "stopped", "failed"].includes(capture.state) &&
      !capture.finalizing,
    ),
  };
  const attachedId = attachedEvidenceId(
    investigationState?.evidence,
    investigationSelection,
  );
  const hasRecording = Boolean(
    capture?.recording_id && (rows.length || viewMode === "saved"),
  );

  useEffect(() => {
    if (stage !== "review") setPlaying(false);
    if (stage !== "explain") setCardVisit(null);
  }, [stage]);

  useLayoutEffect(() => {
    const destination = nextStageFocus.current;
    nextStageFocus.current = null;
    if (stage === "explain" && destination?.target === "card") return;
    workspaceRef.current?.scrollTo({
      top: destination?.scrollTop ?? 0,
      behavior: "instant",
    });
    if (stage === "review" && destination?.target === "replay") {
      attachedButton.current?.focus({ preventScroll: true });
      attachedButton.current?.scrollIntoView({
        block: "nearest",
        behavior: "instant",
      });
    }
  }, [stage]);

  function updateInvestigation(state) {
    setInvestigationState(state);
    setCardVisit((visit) =>
      findVisitedEvidence(
        visit,
        state?.investigationId,
        state?.revision,
        state?.evidence,
      )
        ? visit
        : null,
    );
  }

  function openAttachedCard() {
    if (!attachedId || !investigationState?.revision || busy) return;
    stopFollowing(running || gameRunning || active?.finalizing);
    setCardVisit({
      investigationId: investigationState.investigationId,
      revision: investigationState.revision,
      evidenceId: attachedId,
      selection: investigationSelection,
      snapshot,
      replayTime: selectedTime,
      domain: fixedDomain,
      scrollTop: workspaceRef.current?.scrollTop ?? 0,
    });
    setNotice("");
    nextStageFocus.current = { target: "card" };
    setStage("explain");
  }

  function returnToReplay() {
    if (!cardVisit) return;
    setSnapshot(cardVisit.snapshot);
    setTime(cardVisit.replayTime);
    selection.reset(
      cardVisit.selection.seq,
      cardVisit.selection.constraint_id,
      cardVisit.domain,
    );
    nextStageFocus.current = {
      target: "replay",
      scrollTop: cardVisit.scrollTop,
    };
    setCardVisit(null);
    setStage("review");
  }

  function navigateInvestigationEvidence(target) {
    session.restoreEvidence(target);
    selection.reset(target.seq, target.constraint_id || null);
    setStage("review");
    reviewRef.current?.scrollIntoView({ block: "start", behavior: "smooth" });
  }

  function navigateStage(value) {
    if (value === "review" && !hasRecording) return;
    if (
      value === "explain" &&
      !hasRecording &&
      !investigationState?.investigationId
    )
      return;
    if (value === "export" && !investigationState?.investigationId) return;
    setNotice("");
    if (stage === "review" && value !== "review") {
      stopFollowing();
    }
    setStage(value);
    if (value === "explain") setInvestigationOpenRequest((v) => v + 1);
  }
  function addSelection() {
    if (attachedId) return;
    setNotice("");
    stopFollowing();
    setStage("explain");
    setAttachRequest({
      request_id: ++requestNumber.current,
      selection: investigationSelection,
    });
    setInvestigationOpenRequest((v) => v + 1);
  }
  return (
    <div
      ref={workspaceRef}
      className="survive-workspace"
      data-working={busy}
      data-stage={stage}
    >
      <WorkspaceHeader
        className="survive-header"
        title="Survive sessions"
        subtitle="Trace a recorded event to the report that cites it."
        settings={settings}
        onHome={() => {
          if (investigationLeaveGuard.current()) onHome();
          else navigateStage("explain");
        }}
        homeTitle="Return home; recording continues independently"
      >
        <button
          onClick={() => {
            if (investigationLeaveGuard.current()) onClose();
            else navigateStage("explain");
          }}
          title="Recording continues independently when you return to Surge"
        >
          Back to Surge
        </button>
      </WorkspaceHeader>
      <WorkflowBar
        stage={stage}
        onNavigate={navigateStage}
        hasRecording={hasRecording}
        hasReport={Boolean(investigationState?.investigationId)}
      />
      <SessionPanels
        stage={stage}
        session={session}
        reviewRef={reviewRef}
        onInspect={() => setStage("review")}
      />
      <ReplayView
        stage={stage}
        session={session}
        selection={selection}
        selectedName={selectedName}
        attachedId={attachedId}
        attachedButton={attachedButton}
        openAttachedCard={openAttachedCard}
        addSelection={addSelection}
        finalized={investigationSelection.finalized}
      />
      <div
        className="survive-scroll-target"
        hidden={!["explain", "export"].includes(stage)}
      >
        <SurviveInvestigations
          initialReportId={initialReportId}
          selection={investigationSelection}
          onNavigateEvidence={navigateInvestigationEvidence}
          leaveGuardRef={investigationLeaveGuard}
          openRequest={investigationOpenRequest}
          attachRequest={attachRequest}
          onWorkflowState={updateInvestigation}
          cardVisit={cardVisit}
          onReturnToReplay={returnToReplay}
          viewMode={["explain", "export"].includes(stage) ? stage : "hidden"}
          onRequestStage={navigateStage}
        />
      </div>
      {trialError ? (
        <div role="status" hidden={stage !== "review" && stage !== "play"}>
          Study comparison is unavailable because the trial list could not be
          read. Individual recordings can still be reviewed.{" "}
          <details>
            <summary>Study details</summary>
            {trialError}
          </details>
        </div>
      ) : (
        <StudyComparison
          sessions={namedSessions}
          snapshot={snapshot}
          load={api}
          report={report}
          trials={trials}
          busy={busy}
          running={running}
          hidden={stage !== "review"}
          onAction={act}
        />
      )}
    </div>
  );
}
