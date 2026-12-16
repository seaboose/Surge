import { useState, useEffect, useMemo } from "react";
import { clampTimelineRange } from "../survive-flow.mjs";
import { POINTS, lastAt, viewRows } from "./replay-model.mjs";
import { latestRequest, sessionApi as api } from "./session-model.mjs";

// Time drives playback. A chosen sequence takes precedence until the next seek.
export function useReplaySelection(session) {
  const {
    clock,
    duration,
    snapshot,
    setSnapshot,
    setError,
    stopFollowing,
    epoch,
  } = session;
  const { time, setTime, playing, setPlaying } = clock;
  const [fixedDomain, setFixedDomain] = useState("round");
  const [markRequests] = useState(latestRequest);
  const [selectedSeq, setSelectedSeq] = useState(null),
    [constraintId, setConstraintId] = useState();
  const [rawSelection, setRawSelection] = useState(null);
  const rows = useMemo(() => viewRows(snapshot), [snapshot]);
  const events =
    snapshot?.view?.events || rows.filter((r) => r.event !== "sample");
  const points = useMemo(() => rows.filter((r) => POINTS.has(r.event)), [rows]);
  const constraints = snapshot?.view?.constraints || [];
  const capture = snapshot?.capture;
  const selectedTime = Math.min(Math.max(0, time), duration);
  const domain = useMemo(() => {
    if (fixedDomain === "round") return [0, duration];
    if (fixedDomain) return clampTimelineRange(fixedDomain, duration);
    if (duration <= 8) return [0, Math.max(1, duration)];
    const begin = Math.max(0, Math.min(duration - 8, selectedTime - 4));
    return [begin, begin + 8];
  }, [duration, selectedTime, fixedDomain]);
  const selectedRecord =
    rows.find((r) => r.seq === selectedSeq) || lastAt(rows, selectedTime);
  // A restored raw record has an explicit null constraint, even if a rule ends on that record.
  const selectedConstraint =
    constraintId === undefined
      ? constraints.find((r) => r.end_seq === selectedRecord?.seq)
      : constraintId && constraints.find((r) => r.event_id === constraintId);
  const cached = snapshot?.records?.find(
    (row) => row.seq === selectedRecord?.seq,
  );
  const inspectedRaw =
    rawSelection &&
    rawSelection.recording_id === capture?.recording_id &&
    rawSelection.seq === selectedRecord?.seq
      ? rawSelection
      : null;
  useEffect(() => {
    const recording_id = capture?.recording_id,
      seq = selectedRecord?.seq;
    if (!recording_id || !Number.isInteger(seq)) {
      setRawSelection(null);
      return;
    }
    let alive = true;
    if (playing) {
      setRawSelection({
        recording_id,
        seq,
        error: "Pause replay to inspect the exact source record.",
      });
      return;
    }
    if (cached) {
      setRawSelection({ recording_id, seq, record: cached });
      return;
    }
    setRawSelection(null);
    api("survive_record", { recording_id, seq })
      .then((value) => {
        if (alive && value.recording_id === recording_id && value.seq === seq)
          setRawSelection({ recording_id, seq, record: value.record });
      })
      .catch((e) => {
        if (alive) setRawSelection({ recording_id, seq, error: e.message });
      });
    return () => {
      alive = false;
    };
  }, [capture?.recording_id, selectedRecord?.seq, playing, cached]);

  function reset(seq = null, constraint = undefined, domain = "round") {
    markRequests.cancel();
    setSelectedSeq(seq);
    setConstraintId(constraint);
    setFixedDomain(domain);
  }

  function selectTime(value) {
    markRequests.cancel();
    stopFollowing();
    setTime(value);
    setSelectedSeq(null);
    setConstraintId(undefined);
  }
  function chooseConstraint(value) {
    selectTime(value.elapsed_s);
    setConstraintId(value.event_id);
    setSelectedSeq(value.end_seq);
  }
  function chooseRecord(value) {
    if (!value) return;
    selectTime(value.elapsed_s);
    setSelectedSeq(value.seq);
    const linked = constraints.find((item) => item.end_seq === value.seq);
    setConstraintId(linked?.event_id);
  }
  function changeDomain(value) {
    setFixedDomain(
      value === null
        ? null
        : value[0] === 0 && value[1] >= duration
          ? "round"
          : clampTimelineRange(value, duration),
    );
  }
  async function reopenMark(mark) {
    setPlaying(false);
    const recordingId = capture?.recording_id;
    const current = markRequests.start();
    const pinnedEpoch = epoch.current;
    let row = rows.find((item) => item.seq === mark.seq);
    if (!row) {
      try {
        const result = await api("survive_record", {
          recording_id: recordingId,
          seq: mark.seq,
        });
        if (!current() || epoch.current !== pinnedEpoch) return;
        if (
          result.recording_id !== recordingId ||
          result.record?.seq !== mark.seq
        ) {
          throw new Error(
            "The source record for this mark could not be verified.",
          );
        }
        row = result.record;
        setSnapshot((current) =>
          current?.capture?.recording_id === recordingId
            ? {
                ...current,
                records: [
                  ...(current.records || []).filter(
                    (item) => item.seq !== row.seq,
                  ),
                  row,
                ],
              }
            : current,
        );
        setRawSelection(result);
      } catch (error) {
        if (current() && epoch.current === pinnedEpoch) setError(error.message);
        return;
      }
    }
    chooseRecord(row);
    setTime(mark.time);
  }
  function togglePlayback() {
    markRequests.cancel();
    if (playing) {
      setPlaying(false);
      return;
    }
    stopFollowing();
    setSelectedSeq(null);
    setConstraintId(undefined);
    if (time >= duration) setTime(0);
    setPlaying(true);
  }

  return {
    rows,
    events,
    points,
    constraints,
    selectedSeq,
    selectedRecord,
    selectedConstraint,
    selectedTime,
    domain,
    fixedDomain,
    inspectedRaw,
    chooseRecord,
    chooseConstraint,
    changeDomain,
    selectTime,
    reopenMark,
    togglePlayback,
    reset,
  };
}
