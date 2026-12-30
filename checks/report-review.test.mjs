import assert from "node:assert/strict";
import test from "node:test";
import {
  editRevision,
  reportReadiness,
} from "../desktop/src/survive/investigation-model.mjs";

const sections = {
  question: "Which event?",
  observations: "Fire [E1].",
  conclusion: "Tick 123.",
};
const reviewed = { author: "Test", status: "reviewed", sections };
const state = {
  document: { ...reviewed, revision: 3 },
  form: reviewed,
  evidence: [{ evidence_id: "E1" }],
  verification: {
    review_valid: true,
    items: [{ evidence_id: "E1", state: "verified" }],
  },
  dirty: false,
};

test("a sign-off stays with the reviewed revision", () => {
  assert.equal(reportReadiness(state).ready, true);
  for (const [field, value] of [
    ["sections", { ...sections, conclusion: "A different conclusion." }],
    ["author", "Other reviewer"],
    ["change_reason", "Another edit"],
    ["title", "Changed title"],
  ]) {
    const form = editRevision(reviewed, field, value);
    assert.equal(form.status, "draft");
    assert.equal(reportReadiness({ ...state, form, dirty: true }).ready, false);
  }
  assert.equal(reviewed.status, "reviewed");
});

test("a stored review cannot override a later source mismatch", () => {
  const verification = {
    review_valid: false,
    items: [{ evidence_id: "E1", state: "changed" }],
  };
  const status = reportReadiness({ ...state, verification });
  assert.equal(status.ready, false);
  assert.equal(status.canReview, false);
});

test("drafts need an explicit question, conclusion and resolvable citations for sign-off", () => {
  for (const delta of [
    { question: "" },
    { conclusion: " " },
    { observations: "No reference" },
    { observations: "[E1] [E0]" },
    { observations: "[E1] [E01]" },
  ]) {
    const form = {
      ...reviewed,
      status: "draft",
      sections: { ...sections, ...delta },
    };
    assert.equal(reportReadiness({ ...state, form }).canReview, false);
  }
});
