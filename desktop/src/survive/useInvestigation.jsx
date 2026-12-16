import { useEffect, useState, useRef } from "react";
import {
  attachedEvidenceId,
  editableInvestigation,
  editRevision,
  sameEvidenceSelection,
} from "./investigation-model.mjs";
import { latestRequest } from "./session-model.mjs";

const OPERATION_WAIT =
  "Wait for the investigation operation to finish before leaving.";
async function api(method, args = {}) {
  const reply = await window.surge.request(method, args);
  if (!reply?.ok)
    throw new Error(reply?.error || "Investigation request failed.");
  return reply.value;
}

// Keep the saved document and the editable form separate. Source rechecks
// update verification only. All writes use the revision the author read.
export function useInvestigation({
  expanded,
  initialReportId,
  onNavigateEvidence,
  leaveGuardRef,
}) {
  const [pendingSelection, setPendingSelection] = useState(null);
  const [inventory, setInventory] = useState([]);
  const [unavailable, setUnavailable] = useState([]);
  const [loaded, setLoaded] = useState(null);
  const [form, setForm] = useState(null);
  const [base, setBase] = useState("");
  const [creating, setCreating] = useState(false);
  const [error, setError] = useState("");
  const [notice, setNotice] = useState("");
  const [busy, setBusy] = useState(false);
  const [reading, setReading] = useState(false);
  const [exportedRevision, setExportedRevision] = useState(null);
  const lock = useRef(false);
  const alive = useRef(true);
  const document = loaded?.document;
  const evidence = document?.evidence || [];
  const choices =
    document &&
    !inventory.some(
      (item) => item.investigation_id === document.investigation_id,
    )
      ? [document, ...inventory]
      : inventory;
  const latest = loaded?.latest_revision ?? document?.revision;
  const historical = Boolean(document && document.revision !== latest);
  const dirty = Boolean(form && JSON.stringify(form) !== base);
  const verification = loaded?.verification;
  const exported = Boolean(
    document &&
    exportedRevision &&
    !dirty &&
    exportedRevision?.id === document?.investigation_id &&
    exportedRevision?.revision === document?.revision,
  );

  function allowLeave() {
    if (lock.current) {
      setError(OPERATION_WAIT);
      return false;
    }
    return (
      !dirty ||
      window.confirm(
        "Discard unsaved investigation edits? Saved revisions and evidence will remain unchanged.",
      )
    );
  }

  useEffect(() => {
    alive.current = true;
    return () => {
      alive.current = false;
    };
  }, []);
  useEffect(() => {
    if (leaveGuardRef) leaveGuardRef.current = allowLeave;
    const guard = (event) => {
      if (dirty || lock.current) {
        event.preventDefault();
        event.returnValue = "";
      }
    };
    window.addEventListener("beforeunload", guard);
    return () => {
      window.removeEventListener("beforeunload", guard);
      if (leaveGuardRef) leaveGuardRef.current = () => true;
    };
  }, [dirty, busy, leaveGuardRef]);
  const [requests] = useState(latestRequest);
  function refresh() {
    return requests.run(
      () => api("survive_investigations"),
      (value) => {
        setInventory(value.investigations || []);
        setUnavailable(value.unavailable || []);
      },
    );
  }
  useEffect(() => () => requests.cancel(), [requests]);

  useEffect(() => {
    if (expanded) refresh().catch((e) => alive.current && setError(e.message));
  }, [expanded]);

  function accept(value) {
    if (!value?.document)
      throw new Error("Investigation reply did not include a saved document.");
    const next = editableInvestigation(value.document);
    setLoaded(value);
    setCreating(false);
    setForm(next);
    setBase(JSON.stringify(next));
    setReading(false);
  }

  async function operation(work) {
    if (lock.current) return;
    lock.current = true;
    setBusy(true);
    setError("");
    setNotice("");
    try {
      await work();
    } catch (e) {
      if (alive.current) setError(e.message);
    } finally {
      lock.current = false;
      if (alive.current) {
        setBusy(false);
        setError((current) => (current === OPERATION_WAIT ? "" : current));
      }
    }
  }

  function open(id, revision = null) {
    if (!id || !allowLeave()) return;
    operation(async () => {
      const value = await api("survive_investigation_open", {
        investigation_id: id,
        revision,
      });
      if (!alive.current) return;
      accept(value);
      setNotice(
        "Saved revision opened. Evidence references were checked against their pinned source.",
      );
    });
  }

  useEffect(() => {
    if (initialReportId) open(initialReportId);
  }, [initialReportId]);

  async function navigate(evidence_id) {
    return operation(async () => {
      const target = await api("survive_investigation_resolve", {
        investigation_id: document.investigation_id,
        evidence_id,
        revision: document.revision,
      });
      if (!alive.current) return;
      await onNavigateEvidence(target);
      if (alive.current)
        setNotice(
          `${evidence_id} opened at its exact recorded moment. Your report edits are retained.`,
        );
    });
  }

  async function recheckEvidence() {
    const checked = await api("survive_investigation_open", {
      investigation_id: document.investigation_id,
      revision: document.revision,
    });
    if (alive.current) {
      // Verification refreshes only source health. Never replace typed narrative
      // or silently adopt a newer saved revision while the analyst is writing.
      setLoaded((current) =>
        current?.document.investigation_id ===
          checked.document.investigation_id &&
        current?.document.revision === checked.document.revision
          ? { ...current, verification: checked.verification }
          : current,
      );
    }
    return checked.verification;
  }

  function change(key, value) {
    setForm((old) => editRevision(old, key, value));
  }

  async function attachTo(saved, author, pinnedSelection) {
    return api("survive_investigation_attach", {
      investigation_id: saved.investigation_id,
      expected_revision: saved.revision,
      recording_id: pinnedSelection.recording_id,
      seq: pinnedSelection.seq,
      constraint_id: pinnedSelection.constraint_id || null,
      author: author.trim(),
      change_reason: `Attached selected evidence at record ${pinnedSelection.seq}.`,
    });
  }

  function clearAttachedSelection(attached) {
    setPendingSelection((pending) =>
      sameEvidenceSelection(pending, attached) ? null : pending,
    );
  }

  function attach(selected) {
    const pinnedSelection = { ...selected };
    if (attachedEvidenceId(evidence, pinnedSelection)) return;
    operation(async () => {
      const value = await attachTo(document, form.author, pinnedSelection);
      if (!alive.current) return;
      accept(value);
      clearAttachedSelection(pinnedSelection);
      setNotice("Evidence attached in a new draft revision.");
      await refresh();
    });
  }

  function create(newTitle, newAuthor, pinnedSelection) {
    if (!allowLeave()) return;
    if (pinnedSelection) setPendingSelection(pinnedSelection);
    operation(async () => {
      const created = await api("survive_investigation_create", {
        title: newTitle.trim(),
        author: newAuthor.trim(),
      });
      if (!alive.current) return;
      accept(created);
      if (pinnedSelection) {
        setNotice("Investigation created. The selected record is pinned.");
        const attached = await attachTo(
          created.document,
          newAuthor,
          pinnedSelection,
        );
        if (!alive.current) return;
        accept(attached);
        clearAttachedSelection(pinnedSelection);
        setNotice(
          "Investigation created with the selected evidence. Cite it in your observations.",
        );
      } else {
        setNotice(
          "Investigation created. Attach evidence, then record your reasoning.",
        );
      }
      await refresh();
    });
  }

  function saveRevision() {
    operation(async () => {
      const value = await api("survive_investigation_save", {
        investigation_id: document.investigation_id,
        expected_revision: document.revision,
        title: form.title.trim(),
        author: form.author.trim(),
        change_reason: form.change_reason.trim(),
        status: form.status,
        sections: form.sections,
      });
      if (!alive.current) return;
      accept(value);
      setNotice(
        "A new revision was saved. Previous revisions and evidence remain preserved.",
      );
      await refresh();
    });
  }

  function discardEdits() {
    if (!allowLeave()) return;
    const restored = editableInvestigation(document);
    setForm(restored);
    setBase(JSON.stringify(restored));
  }

  function recheck() {
    return operation(async () => {
      const checked = await recheckEvidence();
      if (alive.current)
        setNotice(
          checked?.state === "verified"
            ? "Evidence sources rechecked. Your narrative and saved revision are unchanged."
            : "Evidence sources need attention. Original snapshots and your narrative are retained.",
        );
    });
  }
  function exportReport() {
    return operation(async () => {
      await recheckEvidence();
      if (!alive.current) return;
      const value = await api("survive_investigation_export", {
        investigation_id: document.investigation_id,
        revision: document.revision,
      });
      if (alive.current) {
        if (value.saved)
          setExportedRevision({
            id: document.investigation_id,
            revision: document.revision,
          });
        setNotice(
          value.canceled
            ? "Export canceled. Saved revisions remain unchanged."
            : value.saved
              ? "Portable investigation report exported, with evidence snapshots and verification limitations."
              : "Export did not report a saved file.",
        );
      }
    });
  }

  return {
    document,
    form,
    evidence,
    choices,
    unavailable,
    latest,
    dirty,
    historical,
    verification,
    exported,
    busy,
    creating,
    setCreating,
    error,
    setError,
    notice,
    setNotice,
    reading,
    setReading,
    pendingSelection,
    setPendingSelection,
    change,
    navigate,
    attach,
    create,
    open,
    saveRevision,
    discardEdits,
    recheck,
    exportReport,
    refreshList: () => operation(refresh),
    isBusy: () => lock.current,
  };
}
