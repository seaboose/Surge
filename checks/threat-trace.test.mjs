import assert from "node:assert/strict";
import { readFileSync } from "node:fs";
import test from "node:test";
import { threatTrace } from "../desktop/src/survive/threat-trace.mjs";

const fixture = new URL(
  "../demos/survive/standard-example.jsonl",
  import.meta.url,
);
const rows = readFileSync(fixture, "utf8")
  .trim()
  .split(/\r?\n/)
  .map(JSON.parse);
const [warning, fire, hit] = rows.filter((r) => r.related_id === "circle-1");

test("a time cursor loses the fire record, a source sequence preserves it", () => {
  const byTime = new Map(rows.map((row) => [row.elapsed_s, row]));
  assert.equal(byTime.get(warning.elapsed_s).seq, 16);
  assert.equal(byTime.get(fire.elapsed_s).seq, 25);
  assert.equal(byTime.get(hit.elapsed_s).seq, 25);
  const trace = threatTrace(rows, fire);
  assert.deepEqual(
    trace.stages.map((row) => row.seq),
    [15, 24, 25],
  );
  assert.equal(trace.warningMs, 750);
  assert.equal(trace.stages[1].event, "threat_fire");
  assert.equal(trace.stages[2].event, "threat_hit");
});

test("skip unrelated observations even when the clock or object ID matches", () => {
  const unrelated = [
    { ...hit, related_id: "circle-2" },
    { ...hit, session_id: "different" },
    { ...hit, event: "ability_start" },
  ];
  assert.deepEqual(
    threatTrace([...rows, ...unrelated], hit),
    threatTrace(rows, hit),
  );
  assert.equal(threatTrace(rows, rows[0]), null);
});

test("withhold timing on incomplete, ambiguous or inconsistent evidence", () => {
  for (const group of [
    [warning, hit],
    [fire, hit],
    [warning, warning, fire, hit],
    [warning, fire, { ...hit, elapsed_s: 1 }],
    [warning, { ...fire, detail: "changed" }, hit],
    [fire, warning, hit],
  ]) {
    assert.equal(threatTrace(group, hit).warningMs, null);
  }
  assert.equal(threatTrace(rows, hit, true).warningMs, null);
});

test("zero delay and an unknown outcome are distinct from missing timing", () => {
  const instant = { ...fire, elapsed_s: warning.elapsed_s };
  const trace = threatTrace([warning, instant], warning);
  assert.equal(trace.warningMs, 0);
  assert.equal(trace.stages.length, 2);
});
