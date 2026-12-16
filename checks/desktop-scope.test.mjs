import assert from "node:assert/strict";
import test from "node:test";

import boundary from "../desktop/boundary.cjs";

// Review new capabilities here before adding a route to the renderer.
// Group by responsibility so a diff shows which workflow changed.
const review = [
  "state", "import", "open", "configure", "analyze", "preview", "inspect",
  "record_step", "copy", "findings", "evidence", "chart", "chart_step",
  "details", "save", "alerts", "compare", "comparison",
  "policy_load", "policy_save", "labels_load", "labels_template",
  "evaluation", "evaluation_save",
];
const library = [
  "library_list", "library_save", "library_open", "library_rename",
  "library_delete", "library_import", "library_export",
];
const sessions = [
  "survive_sources", "survive_start", "survive_status", "survive_stop",
  "survive_sessions", "survive_open", "survive_template", "survive_rename",
  "survive_record", "survive_trials", "survive_trial_start", "survive_report",
  "survive_study_freeze", "survive_adjudicate",
];
const reports = [
  "survive_investigations", "survive_investigation_create",
  "survive_investigation_open", "survive_investigation_save",
  "survive_investigation_attach", "survive_investigation_resolve",
  "survive_investigation_export",
];
const ownedSample = [
  "native_start", "native_status", "native_snapshot", "native_stop", "native_export",
];

test("the desktop exposes only reviewed operations", () => {
  const approved = [...review, ...library, ...sessions, ...reports, ...ownedSample];
  assert.deepEqual(Object.keys(boundary.operations).sort(), approved.sort());
});

test("the renderer cannot choose a local path for input or export", () => {
  for (const method of ["open", "import", "survive_open", "survive_investigation_export"]) {
    assert.throws(() => boundary.validate(method, { path: "local.file" }), /Unexpected request field/);
  }
  assert.throws(() => boundary.validate("toString", {}), /Unsupported desktop request/);
});
