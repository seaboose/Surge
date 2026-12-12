// Each refresh owns one request. Starting another invalidates older replies,
// including failures. The underlying worker operation may still finish.
export function latestRequest() {
  let current = 0;
  return {
    start() {
      const ticket = ++current;
      return () => current === ticket;
    },
    async run(read, apply) {
      const stillCurrent = this.start();
      try {
        const value = await read();
        if (stillCurrent()) apply(value);
      } catch (error) {
        if (stillCurrent()) throw error;
      }
    },
    cancel() {
      current++;
    },
  };
}

export async function sessionApi(method, args = {}) {
  const reply = await window.surge.request(method, args);
  if (!reply?.ok) throw new Error(reply?.error || "Survive request failed.");
  return reply.value;
}

// Trial metadata enriches the library. An incompatible study must never
// suppress a recording or silently produce a comparison of a smaller cohort.
export async function loadLibrary(api = sessionApi) {
  const [sources, sessions, study] = await Promise.all([
    api("survive_sources"),
    api("survive_sessions"),
    api("survive_trials").catch((error) => ({ error: error.message })),
  ]);
  return {
    sources: sources.sources || [],
    sessions: sessions.sessions || [],
    trials: study.trials || [],
    error: study.error || "",
  };
}

// Only a continuation of the same capture may reuse cached rows.
export function mergeCapture(old, value, force = false) {
  const same = old?.capture?.recording_id === value.capture.recording_id;
  const records = new Map();
  for (const row of same && !force ? old.records : [])
    records.set(row.seq, row);
  for (const row of value.records ?? []) {
    if (records.size >= 10000) break;
    if (!records.has(row.seq)) records.set(row.seq, row);
  }
  return { ...value, records: [...records.values()] };
}

// Resolve already verified a snapshot. Don't read a newer recording between
// verification and display or modify the original worker response.
export function verifiedReplay(target) {
  const { replay, raw_record: record, constraint } = target;
  if (
    !target.recording_id ||
    !record?.session_id ||
    !Number.isInteger(target.seq) ||
    !Number.isFinite(target.time_s) ||
    !replay ||
    replay.capture?.recording_id !== target.recording_id ||
    record?.seq !== target.seq ||
    record?.elapsed_s !== target.time_s ||
    record?.session_id !== replay.capture?.session_id ||
    (constraint?.event_id ?? null) !== (target.constraint_id ?? null)
  )
    throw new Error(
      "The verified evidence response does not match its replay selection.",
    );
  const restored = {
    ...replay,
    records: [
      ...(replay.records ?? []).filter((row) => row.seq !== target.seq),
      record,
    ],
  };
  if (constraint)
    restored.view = {
      ...replay.view,
      constraints: [
        ...(replay.view?.constraints ?? []).filter(
          (item) => item.event_id !== target.constraint_id,
        ),
        constraint,
      ],
    };
  return restored;
}
