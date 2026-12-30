// rows is a single recording in source sequence order (viewRows).
// The recorder can emit more than one event on the same simulation tick.
export function threatTrace(rows, selected, truncated = false) {
  const id = selected?.related_id;
  if (!id || !selected.event.startsWith("threat_")) return null;

  const stages = rows.filter(
    (row) =>
      row.session_id === selected.session_id &&
      row.related_id === id &&
      row.event.startsWith("threat_"),
  );
  const [warning, fire, outcome] = stages;
  const hasPair =
    !truncated &&
    stages.length <= 3 &&
    warning?.event === "threat_warning" &&
    fire?.event === "threat_fire" &&
    (!outcome || outcomes.has(outcome.event)) &&
    stages.every(
      (row, i) =>
        row.detail === selected.detail &&
        Number.isFinite(row.elapsed_s) &&
        (i === 0 ||
          (row.seq > stages[i - 1].seq &&
            row.elapsed_s >= stages[i - 1].elapsed_s)),
    );
  return {
    id,
    stages,
    warningMs: hasPair
      ? Math.round((fire.elapsed_s - warning.elapsed_s) * 1000)
      : null,
  };
}

const outcomes = new Set([
  "threat_hit",
  "threat_blocked",
  "threat_expired",
  "threat_cancelled",
]);
