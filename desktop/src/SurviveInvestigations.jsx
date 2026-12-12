import React, { useEffect, useRef, useState } from "react";
import "./investigation-flow.css";
import {
  attachedEvidenceId,
  findVisitedEvidence,
  reportReadiness,
} from "./survive/investigation-model.mjs";
import { NarrativePreview } from "./survive/InvestigationEvidence.jsx";
import { Info } from "./Info.jsx";
import { NarrativeEditor, RevisionControls } from "./survive/ReportEditor.jsx";
import { useInvestigation } from "./survive/useInvestigation.jsx";
import InvestigationPicker from "./survive/InvestigationPicker.jsx";
import { RevisionHistory, RevisionStatus } from "./survive/RevisionHistory.jsx";
import ReportEvidence from "./survive/ReportEvidence.jsx";
import ReportExport from "./survive/ReportExport.jsx";

export default function SurviveInvestigations({
  initialReportId = null,
  selection,
  onNavigateEvidence,
  leaveGuardRef,
  openRequest = 0,
  attachRequest = null,
  cardVisit = null,
  onReturnToReplay,
  onWorkflowState,
  viewMode = "explain",
  onRequestStage,
}) {
  const [expanded, setExpanded] = useState(viewMode !== "hidden");
  const [section, setSection] = useState("question");

  const [newAttachment, setNewAttachment] = useState(null);
  const report = useInvestigation({
    expanded,
    initialReportId,
    onNavigateEvidence,
    leaveGuardRef,
  });
  const {
    document,
    evidence,
    form,
    choices,
    verification,
    dirty,
    historical,
    exported,
    creating,
    setCreating,
    busy,
    isBusy,
    error,
    setError,
    notice,
    setNotice,
    pendingSelection,
    setPendingSelection,
    reading,
    setReading,
    attach,
    navigate,
    change,
    saveRevision,
    discardEdits,
  } = report;
  const handledAttachment = useRef(null);
  const workflowValue = useRef("");
  const workflowCallback = useRef(onWorkflowState);
  workflowCallback.current = onWorkflowState;
  const visitedCard =
    viewMode === "explain" &&
    !creating &&
    findVisitedEvidence(
      cardVisit,
      document?.investigation_id,
      document?.revision,
      evidence,
    );
  const attachmentSelection = pendingSelection || selection;
  const canAttach = Boolean(
    attachmentSelection?.recording_id &&
    Number.isInteger(attachmentSelection.seq) &&
    attachmentSelection.finalized,
  );
  const { readiness, ready, canReview, unresolvedCitations } = reportReadiness({
    document,
    form,
    evidence,
    verification,
    dirty,
  });
  useEffect(() => {
    const value =
      expanded || document
        ? {
            stage: exported ? "export" : "explain",
            ready,
            dirty,
            investigationId: document?.investigation_id || null,
            revision: creating ? null : (document?.revision ?? null),
            evidence: creating
              ? []
              : (document?.evidence || []).map(
                  ({ evidence_id, recording_id, seq, constraint_id }) => ({
                    evidence_id,
                    recording_id,
                    seq,
                    constraint_id,
                  }),
                ),
          }
        : null;
    const serialized = JSON.stringify(value);
    if (serialized !== workflowValue.current) {
      workflowValue.current = serialized;
      workflowCallback.current?.(value);
    }
  }, [expanded, exported, ready, dirty, creating, document]);

  useEffect(() => () => workflowCallback.current?.(null), []);
  useEffect(() => {
    if (viewMode !== "hidden") setExpanded(true);
  }, [viewMode]);

  useEffect(() => {
    if (!openRequest) return;
    setExpanded(true);
  }, [openRequest]);

  useEffect(() => {
    if (
      !attachRequest ||
      handledAttachment.current === attachRequest.request_id
    )
      return;
    handledAttachment.current = attachRequest.request_id;
    const pinned = { ...attachRequest.selection };
    setExpanded(true);
    setPendingSelection(pinned);
    if (
      !pinned.recording_id ||
      !Number.isInteger(pinned.seq) ||
      !pinned.finalized
    ) {
      setError(
        "Choose a finalized recording and an exact record before attaching evidence.",
      );
      return;
    }
    setNewAttachment(pinned);
    if (!document && !creating && choices.length === 0 && !isBusy()) {
      setCreating(true);
      setNotice(
        "Selection pinned. Name the report to save this record as evidence.",
      );
      return;
    }
    if (!creating && attachedEvidenceId(evidence, pinned)) {
      setError("");
      setNotice("");
      return;
    }
    const additionalSource =
      evidence.length > 0 &&
      !evidence.some((item) => item.recording_id === pinned.recording_id);
    if (
      document &&
      !creating &&
      form &&
      !dirty &&
      !historical &&
      !additionalSource &&
      !isBusy() &&
      evidence.length < 32 &&
      form.author.trim()
    ) {
      attach(pinned);
    } else {
      setNotice(
        isBusy()
          ? "Selection pinned. Wait for the current report operation, then attach it."
          : historical
            ? "Selection pinned. Reload the latest revision before attaching it."
            : creating || !document
              ? "Selection pinned. Choose an investigation or create one."
              : dirty
                ? "Selection pinned. Save or discard edits before attaching it."
                : additionalSource
                  ? `This record is from another recording. Attach it to “${document.title}” below, or choose another investigation.`
                  : "Selection pinned. Check the report author and evidence limit before attaching.",
      );
    }
  }, [attachRequest?.request_id]);

  function cite(evidence_id) {
    const observations = `${form.sections.observations}${form.sections.observations ? "\n" : ""}[${evidence_id}] `;
    if (observations.length > 4000) {
      setError(
        "Observations reached the 4,000-character limit. Shorten them before adding a reference.",
      );
      return;
    }
    change("sections", { ...form.sections, observations });
    setSection("observations");
    setReading(false);
  }

  const exportView = viewMode === "export";
  const showNew = creating && !exportView;
  function requestStage(stage) {
    onRequestStage?.(stage);
  }
  return (
    <section
      className="survive-panel survive-investigations investigation-focused"
      hidden={viewMode === "hidden"}
      aria-label="Investigation notebook"
      data-report-view={viewMode}
    >
      {expanded && (
        <div className="investigation-content">
          <div className="investigation-view-heading">
            <h2>{exportView ? "Export report" : "Explain the evidence"}</h2>
            <Info label={exportView ? "Export report" : "Explain the evidence"}>
              {exportView
                ? "Review the saved revision and its sources before exporting an HTML copy."
                : "Open or create an investigation, attach recorded moments, then write what they show and where the evidence falls short."}
            </Info>
            {exportView && document && (
              <button disabled={busy} onClick={() => requestStage("explain")}>
                Edit report
              </button>
            )}
          </div>
          {error && (
            <p role="alert" className="survive-error">
              {error}
              {dirty ? " Unsaved edits are retained." : ""}
            </p>
          )}
          {notice && (
            <p role="status" className="investigation-notice">
              {notice}
            </p>
          )}
          <InvestigationPicker
            report={report}
            showNew={showNew}
            exportView={exportView}
            onExplain={() => requestStage("explain")}
            pendingSelection={pendingSelection}
            attachmentSelection={attachmentSelection}
            canAttach={canAttach}
            newAttachment={newAttachment}
            setNewAttachment={setNewAttachment}
          />
          {document && form && !showNew && (
            <>
              <RevisionStatus report={report} />
              {!exportView && (
                <>
                  <div className="investigation-grid">
                    <ReportEvidence
                      report={report}
                      attachmentSelection={attachmentSelection}
                      canAttach={canAttach}
                      visitedCard={visitedCard}
                      cardVisit={cardVisit}
                      onReturnToReplay={onReturnToReplay}
                      cite={cite}
                    />
                    <section
                      aria-label="Investigation narrative"
                      className="investigation-narrative"
                    >
                      <div className="investigation-writing-toolbar">
                        <div className="report-heading">
                          <h3>Your interpretation</h3>
                          <Info label="Your interpretation">
                            Write in each section and cite attached records with
                            references such as [E1]. Read narrative shows the
                            sections together. Save a revision to keep your
                            edits.
                          </Info>
                        </div>
                        {!historical && (
                          <button onClick={() => setReading(!reading)}>
                            {reading ? "Edit narrative" : "Read narrative"}
                          </button>
                        )}
                      </div>
                      {reading || historical ? (
                        <NarrativePreview
                          sections={form.sections}
                          evidence={evidence}
                          verification={verification}
                          navigate={navigate}
                          disabled={busy}
                        />
                      ) : (
                        <NarrativeEditor
                          sections={form.sections}
                          section={section}
                          disabled={busy}
                          onSectionChange={setSection}
                          onChange={(sections) => change("sections", sections)}
                        />
                      )}
                      {!historical && (
                        <RevisionControls
                          canReview={canReview}
                          form={form}
                          busy={busy}
                          dirty={dirty}
                          onChange={change}
                          onSave={saveRevision}
                          onDiscard={discardEdits}
                        />
                      )}
                    </section>
                  </div>
                  <RevisionHistory report={report} />
                  <button
                    className="investigation-continue"
                    disabled={busy}
                    onClick={() => requestStage("export")}
                  >
                    Continue to export
                  </button>
                </>
              )}
              {exportView && (
                <ReportExport
                  report={report}
                  readiness={readiness}
                  ready={ready}
                  unresolvedCitations={unresolvedCitations}
                />
              )}
            </>
          )}
        </div>
      )}
    </section>
  );
}
