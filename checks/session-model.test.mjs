import assert from "node:assert/strict";
import test from "node:test";
import {
  latestRequest,
  loadLibrary,
  mergeCapture,
  verifiedReplay,
} from "../desktop/src/survive/session-model.mjs";

test("a late refresh cannot replace a newer recording list or surface an obsolete error", async () => {
  const requests = latestRequest();
  const applied = [];
  const delayed = Promise.withResolvers();
  const oldFailure = Promise.withResolvers();
  const show = (value) => applied.push(value);
  const failed = requests.run(() => oldFailure.promise, show);
  const first = requests.run(() => delayed.promise, show);
  await requests.run(async () => ["latest"], show);
  delayed.resolve(["old"]);
  oldFailure.reject(new Error("superseded"));
  await Promise.all([failed, first]);
  assert.deepEqual(applied, [["latest"]]);
  await assert.rejects(
    requests.run(async () => {
      throw new Error("current");
    }, show),
    /current/,
  );
});

test("leaving a workspace invalidates pending record lookups", () => {
  const requests = latestRequest();
  const first = requests.start();
  const second = requests.start();
  assert.equal(first(), false);
  assert.equal(second(), true);
  requests.cancel();
  assert.equal(second(), false);
});

test("an incompatible study leaves recordings readable but its comparison unavailable", async () => {
  const library = await loadLibrary(async (method) => {
    if (method === "survive_trials") throw new Error("Incompatible trial");
    return method === "survive_sessions"
      ? { sessions: [{ recording_id: "saved" }] }
      : { sources: [] };
  });
  assert.deepEqual(library.sessions, [{ recording_id: "saved" }]);
  assert.deepEqual(library.trials, []);
  assert.equal(library.error, "Incompatible trial");
  await assert.rejects(
    loadLibrary(async () => {
      throw new Error("failed to read");
    }),
    /failed to read/,
  );
});

test("overlapping capture fragments retain the first record and don't mix recordings", () => {
  const fragment = (id, ...seqs) => ({
    capture: { recording_id: id },
    records: seqs.map((seq) => ({ seq })),
  });
  const first = fragment("a", 1, 2);
  const next = fragment("a", 2, 3);
  const joined = mergeCapture(first, next);
  assert.deepEqual(
    joined.records.map((r) => r.seq),
    [1, 2, 3],
  );
  assert.equal(joined.records[1], first.records[1]);
  assert.deepEqual(mergeCapture(first, next, true), next);
  assert.deepEqual(mergeCapture(first, fragment("b", 0)), fragment("b", 0));
  const large = fragment("big");
  large.records = Array.from({ length: 10001 }, (_, seq) => ({ seq }));
  assert.equal(mergeCapture(null, large).records.length, 10000);
});

const target = {
  recording_id: "round",
  seq: 24,
  time_s: 2.05,
  constraint_id: null,
  raw_record: {
    session_id: "game",
    seq: 24,
    elapsed_s: 2.05,
    event: "threat_fire",
  },
  replay: {
    capture: { recording_id: "round", session_id: "game" },
    records: [{ seq: 25, elapsed_s: 2.05, event: "threat_hit" }],
  },
};

test("restoring a citation preserves the other event on that tick and the original response", () => {
  const replay = verifiedReplay(target);
  assert.deepEqual(
    replay.records.map((row) => row.event),
    ["threat_hit", "threat_fire"],
  );
  assert.equal(target.replay.records.length, 1);
  assert.deepEqual(verifiedReplay({ ...target, replay }), replay);
  const constraint = { event_id: "a" };
  const withRule = verifiedReplay({
    ...target,
    constraint_id: "a",
    constraint,
  });
  assert.deepEqual(withRule.view.constraints, [constraint]);
});

test("a mismatched recording, sequence, time or movement rule cannot restore a citation", () => {
  for (const change of [
    { recording_id: "other" },
    { seq: 25 },
    { time_s: 0 },
    { constraint_id: "missing" },
    { constraint: { event_id: "unexpected" } },
    { raw_record: { ...target.raw_record, session_id: "other" } },
  ])
    assert.throws(
      () => verifiedReplay({ ...target, ...change }),
      /does not match/,
    );
});
