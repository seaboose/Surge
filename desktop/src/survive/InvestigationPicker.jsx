import React, { useState } from "react";
import { ReportField } from "./ReportEditor.jsx";
import {
  formatEvidenceNumber as number,
  recordingCaption,
} from "./investigation-model.mjs";

const NEW_REPORT = "new";
export default function InvestigationPicker({
  report,
  showNew,
  exportView,
  onExplain,
  pendingSelection,
  attachmentSelection,
  canAttach,
  newAttachment,
  setNewAttachment,
}) {
  const {
    document,
    busy,
    choices,
    unavailable,
    open,
    setCreating,
    refreshList,
    create,
  } = report;
  const newEvidence = newAttachment || attachmentSelection;
  const [newTitle, setNewTitle] = useState("Movement investigation");
  const [newAuthor, setNewAuthor] = useState("");
  function chooseReport(value) {
    if (value === NEW_REPORT) {
      setCreating(true);
      setNewAttachment(
        pendingSelection && canAttach ? { ...pendingSelection } : null,
      );
    } else if (value === document?.investigation_id) {
      setCreating(false);
    } else {
      open(value);
    }
  }
  return (
    <div className="investigation-manager">
      <div className="investigation-picker survive-controls">
        <ReportField
          label="Investigation"
          help={
            exportView
              ? "Choose a saved report to check its latest revision and export it."
              : "Choose a saved report to open its latest revision, or choose New investigation to start a draft."
          }
        >
          <select
            value={showNew ? NEW_REPORT : document?.investigation_id || ""}
            disabled={busy}
            onChange={(event) => chooseReport(event.target.value)}
          >
            <option value="" disabled>
              Choose an investigation
            </option>
            {!exportView && (
              <option value={NEW_REPORT}>New investigation…</option>
            )}
            {choices.map((item) => (
              <option key={item.investigation_id} value={item.investigation_id}>
                {item.title || item.investigation_id} · revision{" "}
                {item.revision ?? item.latest_revision}
              </option>
            ))}
          </select>
        </ReportField>
        <button disabled={busy} onClick={() => refreshList()}>
          Refresh list
        </button>
      </div>
      {unavailable.length > 0 && (
        <details className="investigation-warning">
          <summary>
            {unavailable.length} investigations could not be opened
          </summary>
          {unavailable.map((item) => (
            <p key={item.investigation_id}>
              {item.investigation_id}: {item.error}
            </p>
          ))}
        </details>
      )}
      {showNew && (
        <form
          className="investigation-new"
          onSubmit={(event) => {
            event.preventDefault();
            if (!busy && newTitle.trim() && newAuthor.trim())
              create(newTitle, newAuthor, newAttachment);
          }}
        >
          <div className="survive-controls">
            <ReportField
              label="Title"
              help="Name the question or incident so you can find this report later."
            >
              <input
                aria-label="New investigation title"
                value={newTitle}
                maxLength={120}
                disabled={busy}
                onChange={(e) => setNewTitle(e.target.value)}
              />
            </ReportField>
            <ReportField
              label="Your name or alias"
              help="Your name appears beside the revision and any evidence you attach."
            >
              <input
                aria-label="New investigation author"
                value={newAuthor}
                maxLength={80}
                disabled={busy}
                onChange={(e) => setNewAuthor(e.target.value)}
              />
            </ReportField>
            <button
              type="submit"
              className="primary"
              disabled={busy || !newTitle.trim() || !newAuthor.trim()}
            >
              Create investigation
            </button>
          </div>
          {(newAttachment || canAttach) && (
            <label
              className="investigation-include"
              title={newEvidence.recording_id}
            >
              <input
                type="checkbox"
                checked={Boolean(newAttachment)}
                disabled={busy}
                onChange={(event) =>
                  setNewAttachment(
                    event.target.checked ? { ...attachmentSelection } : null,
                  )
                }
              />
              Attach record {newEvidence.seq} · {number(newEvidence.time_s)} s ·{" "}
              {recordingCaption(newEvidence)}
            </label>
          )}
        </form>
      )}
      {exportView && !document && (
        <button onClick={onExplain}>Create an investigation in Explain</button>
      )}
    </div>
  );
}
