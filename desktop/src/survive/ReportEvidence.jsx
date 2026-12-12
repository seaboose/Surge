import React from "react";
import { Info } from "../Info.jsx";
import { EvidenceCard } from "./InvestigationEvidence.jsx";
import {
  formatEvidenceNumber as number,
  recordingCaption,
  attachedEvidenceId,
} from "./investigation-model.mjs";

export default function ReportEvidence({
  report,
  attachmentSelection,
  canAttach,
  visitedCard,
  cardVisit,
  onReturnToReplay,
  cite,
}) {
  const {
    evidence,
    verification,
    form,
    historical,
    busy,
    dirty,
    navigate,
    pendingSelection,
    setPendingSelection,
    attach,
  } = report;
  const attachedId = attachedEvidenceId(evidence, attachmentSelection);
  return (
    <section
      className="investigation-evidence"
      aria-label="Investigation evidence"
    >
      <div className="report-heading">
        <h3>Measured evidence</h3>
        <Info label="Measured evidence">
          Attach the selected record or movement interval to save a snapshot in
          the report. Open it to see the moment in replay, or cite it in your
          observations.
        </Info>
      </div>
      <div className="investigation-selection">
        <div className="report-heading">
          <strong>
            {pendingSelection
              ? "Pinned replay selection"
              : "Current replay selection"}
          </strong>
          <Info label={attachedId ? "Attached evidence" : "Record to attach"}>
            {attachedId
              ? `This revision already contains this exact selection as ${attachedId}. Use that ID to cite it in your observations.`
              : pendingSelection
                ? "Review pinned this exact record for the report. Use current replay selection to replace it with the moment now selected."
                : "This is the selected moment in Review. Attaching creates a new draft revision with a permanent evidence reference."}
          </Info>
        </div>
        <p title={attachmentSelection?.recording_id}>
          {attachmentSelection?.recording_id
            ? `Record ${attachmentSelection.seq ?? "—"} · ${number(attachmentSelection.time_s)} s · ${recordingCaption(attachmentSelection)}`
            : "Select a moment in Review to attach evidence."}
        </p>
        <div className="investigation-selection-actions">
          {attachedId ? (
            <span className="investigation-state" role="status">
              Attached as {attachedId}
            </span>
          ) : (
            <button
              disabled={
                busy ||
                dirty ||
                historical ||
                !canAttach ||
                evidence.length >= 32 ||
                !form.author.trim()
              }
              onClick={() => attach(attachmentSelection)}
            >
              Attach selected evidence
            </button>
          )}
          {pendingSelection && (
            <button disabled={busy} onClick={() => setPendingSelection(null)}>
              Use current replay selection
            </button>
          )}
        </div>
        {dirty && !attachedId && (
          <small>Save or discard edits before attaching evidence.</small>
        )}
        {!dirty && !canAttach && !attachedId && (
          <small>Attach evidence after recording is finalized.</small>
        )}
      </div>

      <div className="investigation-evidence-list">
        {evidence.map((item) => (
          <EvidenceCard
            key={item.evidence_id}
            item={item}
            verification={verification}
            busy={busy}
            historical={historical}
            navigate={navigate}
            cite={cite}
            visit={item === visitedCard ? cardVisit : null}
            onReturnToReplay={onReturnToReplay}
          />
        ))}
      </div>
    </section>
  );
}
