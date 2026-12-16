import React from "react";
import { Info } from "../Info.jsx";
import { ReportField } from "./ReportEditor.jsx";

export function RevisionStatus({ report }) {
  const { document, latest, dirty, historical, verification, evidence } =
    report;
  return (
    <>
      <div className="investigation-document-heading">
        <div className="report-heading">
          <h3>{document.title}</h3>
          <Info label="Investigation revision">
            This is the open revision. Saved revisions and their evidence remain
            available in revision history.
          </Info>
        </div>
        <span>
          {historical
            ? "Historical revision — read only"
            : dirty
              ? "Unsaved changes"
              : "Saved"}{" "}
          · revision {document.revision} of {latest} · {document.status}
        </span>
      </div>
      <div
        className={
          verification?.state === "verified"
            ? "investigation-verification"
            : "investigation-warning"
        }
        role="status"
      >
        <strong>
          {evidence.length === 0
            ? "No evidence attached"
            : verification?.state === "verified"
              ? "Evidence references verified"
              : "Evidence needs attention"}
        </strong>
        <span>
          {" "}
          {evidence.length > 0 &&
            `· ${evidence.length} ${evidence.length === 1 ? "item" : "items"}`}
        </span>
        <Info label="Source verification">
          Opening an investigation checks its linked records against their saved
          fingerprints. This checks source consistency. You still need to
          evaluate the interpretation.
        </Info>
        {document.status === "reviewed" &&
          verification?.review_valid === false && (
            <p>
              This previously reviewed revision no longer has fully verified
              evidence.
            </p>
          )}
        {verification?.items?.some((item) => item.state !== "verified") && (
          <>
            <p>
              {["missing", "changed", "unavailable"]
                .map((state) => {
                  const count = verification.items.filter(
                    (item) => item.state === state,
                  ).length;
                  return count ? `${count} ${state}` : null;
                })
                .filter(Boolean)
                .join(" · ")}
              . Replay is blocked for unverified references.
            </p>
            <details>
              <summary>Source check details</summary>
              {verification.items
                .filter((item) => item.state !== "verified")
                .map((item) => (
                  <p key={item.evidence_id}>
                    {item.evidence_id}: {item.state} — {item.message}
                  </p>
                ))}
            </details>
          </>
        )}
      </div>
    </>
  );
}
export function RevisionHistory({ report }) {
  const { document, form, busy, historical, change, open, verification } =
    report;
  return (
    <details className="investigation-report-details">
      <summary>Report details and revision history</summary>
      <div className="survive-controls">
        <ReportField
          label="Report title"
          help="Rename the report in your next saved revision."
        >
          <input
            aria-label="Report title"
            value={form.title}
            maxLength={120}
            disabled={busy || historical}
            onChange={(e) => change("title", e.target.value)}
          />
        </ReportField>
        <ReportField
          label="Author for this revision"
          help="Identify who made these edits in the revision history."
        >
          <input
            aria-label="Revision author"
            value={form.author}
            maxLength={80}
            disabled={busy || historical}
            onChange={(e) => change("author", e.target.value)}
          />
        </ReportField>
        <ReportField
          label="Revision history"
          help="Select a revision to read its saved narrative and evidence. Open the latest revision to continue editing."
        >
          <select
            aria-label="Investigation revision"
            value={document.revision}
            disabled={busy}
            onChange={(e) =>
              open(document.investigation_id, Number(e.target.value))
            }
          >
            {(document.history || []).map((item) => (
              <option key={item.revision} value={item.revision}>
                Revision {item.revision} · {item.author} · {item.status}
              </option>
            ))}
          </select>
        </ReportField>
        <button disabled={busy} onClick={() => open(document.investigation_id)}>
          Reload latest and verify
        </button>
      </div>
      <small>
        Author names are local, self-reported attribution. Source check:{" "}
        {verification?.checked_utc || "Unavailable"}.
      </small>
      <ol className="investigation-history">
        {[...(document.history || [])].reverse().map((item) => (
          <li key={item.revision}>
            <button
              disabled={busy}
              onClick={() => open(document.investigation_id, item.revision)}
            >
              Revision {item.revision}
            </button>{" "}
            · {item.author} · {item.updated_utc || item.created_utc} ·{" "}
            {item.status}
            <p>{item.change_reason}</p>
          </li>
        ))}
      </ol>
    </details>
  );
}
