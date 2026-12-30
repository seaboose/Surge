import React from "react";
import { Info } from "../Info.jsx";
import InvestigationReadiness from "./InvestigationReadiness.jsx";
import { NarrativePreview, EvidenceCard } from "./InvestigationEvidence.jsx";

export default function ReportExport({
  report,
  readiness,
  ready,
  unresolvedCitations,
}) {
  const {
    document,
    form,
    dirty,
    verification,
    evidence,
    busy,
    historical,
    navigate,
    recheck,
    exportReport,
  } = report;
  return (
    <>
      <InvestigationReadiness
        readiness={readiness}
        ready={ready}
        dirty={dirty}
        busy={busy}
        checkedUtc={verification?.checked_utc}
        onRecheck={recheck}
      />
      <div className="investigation-export survive-controls">
        <button
          className="primary"
          disabled={busy || dirty || unresolvedCitations.length > 0}
          onClick={exportReport}
        >
          Export investigation report
        </button>
        <Info label="Export contents">
          Export rechecks the sources and saves the report, evidence snapshots,
          revision history, and source warnings in an HTML file.
        </Info>
        <span>
          {dirty
            ? "Save changes in Explain before exporting."
            : `Saved revision ${document.revision} · HTML with evidence appendix`}
        </span>
      </div>
      <details className="investigation-export-preview">
        <summary>Preview narrative{dirty ? " — unsaved draft" : ""}</summary>
        {
          <NarrativePreview
            sections={form.sections}
            evidence={evidence}
            verification={verification}
            navigate={navigate}
            disabled={busy}
          />
        }
      </details>
      <details className="investigation-export-evidence">
        <summary>Evidence appendix · {evidence.length} items</summary>
        {evidence.map((item) => (
          <EvidenceCard
            key={item.evidence_id}
            item={item}
            compact
            verification={verification}
            busy={busy}
            historical={historical}
            navigate={navigate}
          />
        ))}
      </details>
    </>
  );
}
