import { useState, useEffect, useRef, useMemo } from "react";
import { useReplayClock } from "./useReplayClock.jsx";
import {
  ACTIVE,
  lastViewTime,
  nameRecordings,
  viewRows,
} from "./replay-model.mjs";
import {
  sessionApi as api,
  loadLibrary,
  mergeCapture,
  latestRequest,
  verifiedReplay,
} from "./session-model.mjs";

// The recorder keeps receiving rows while the analyst pauses or reviews an
// older snapshot. Only an explicit view change moves that inspection.
export function useRecordingSession({ startWithExample, onOpen }) {
  const [sources, setSources] = useState([]),
    [sessions, setSessions] = useState([]),
    [trials, setTrials] = useState([]);
  const [trialError, setTrialError] = useState("");
  const [active, setActive] = useState(null),
    [snapshot, setSnapshot] = useState(null),
    [viewMode, setViewMode] = useState("live");
  const [paused, setPaused] = useState(false),
    [follow, setFollow] = useState(true);
  const [setupOpen, setSetupOpen] = useState(true);
  const [activeTrial, setActiveTrial] = useState(null);
  const [completedRecording, setCompletedRecording] = useState(null);
  const [lastStatusAt, setLastStatusAt] = useState(null);
  const [statusFailed, setStatusFailed] = useState(false);
  const [error, setError] = useState(""),
    [notice, setNotice] = useState(""),
    [busy, setBusy] = useState(false);
  const [report, setReport] = useState(null);
  const buffer = useRef(null),
    cursor = useRef(0),
    actionLock = useRef(false),
    viewRef = useRef({ paused, follow, viewMode }),
    epoch = useRef(0);
  const [libraryRequests] = useState(latestRequest);
  viewRef.current = { paused, follow, viewMode };
  const running = ACTIVE.has(active?.state);
  const gameRunning = activeTrial?.process_state === "running";

  const duration = Math.max(0.001, lastViewTime(snapshot));
  const clock = useReplayClock(duration);
  const { setTime, setPlaying } = clock;
  const namedSessions = useMemo(
    () => nameRecordings(sessions, trials),
    [sessions, trials],
  );

  function accept(value, force = false) {
    if (!value?.capture) return;
    setLastStatusAt(performance.now());
    setStatusFailed(false);
    setError((value) =>
      value.startsWith("Recording status unavailable:") ? "" : value,
    );
    if ("trial" in value) setActiveTrial(value.trial);
    setActive(value.capture);
    const old = buffer.current;
    const isSame = old?.capture?.recording_id === value.capture.recording_id;
    if (!isSame) setSetupOpen(false);
    const next = mergeCapture(old, value, force);
    buffer.current = next;
    cursor.current = value.next_cursor ?? next.records.length;
    if (!ACTIVE.has(value.capture.state) && !value.capture.finalizing) {
      setCompletedRecording(value.capture);
    }
    if (
      force ||
      (!viewRef.current.paused && viewRef.current.viewMode === "live")
    ) {
      setSnapshot(next);
      if (force || viewRef.current.follow) setTime(lastViewTime(next));
    }
  }

  function applyLibrary({ sources, sessions, trials, error }) {
    setSources(sources);
    setSessions(sessions);
    setTrials(trials);
    setTrialError(error);
    if (error) setReport(null);
  }

  function refreshLists() {
    return libraryRequests.run(loadLibrary, applyLibrary);
  }

  useEffect(() => {
    let alive = true;
    const initialEpoch = epoch.current;
    Promise.all([refreshLists(), api("survive_status", { after: 0 })])
      .then(([, status]) => {
        if (!alive || initialEpoch !== epoch.current) return;
        if (status.capture) accept(status, true);
        if (startWithExample) act("survive_template", {}, "open");
      })
      .catch((e) => {
        if (alive && initialEpoch === epoch.current) setError(e.message);
      });
    return () => {
      alive = false;
      libraryRequests.cancel();
      epoch.current++;
    };
  }, []);

  useEffect(() => {
    if (!running && !gameRunning && !active?.finalizing) return;
    let alive = true,
      timer;
    const poll = async () => {
      const started = epoch.current;
      if (!actionLock.current) {
        try {
          const value = await api("survive_status", { after: cursor.current });
          if (alive && started === epoch.current) {
            const previousCapture = buffer.current?.capture;
            accept(value);
            if (
              !ACTIVE.has(value.capture?.state) &&
              (ACTIVE.has(previousCapture?.state) ||
                previousCapture?.finalizing ||
                (gameRunning && value.trial?.process_state !== "running"))
            ) {
              setNotice(
                value.capture?.state === "complete"
                  ? ""
                  : "Recording ended. Inspect its completion and coverage before comparison.",
              );
              refreshLists().catch((e) => setError(e.message));
            }
          }
        } catch (e) {
          if (alive && started === epoch.current) {
            setStatusFailed(true);
            setError(`Recording status unavailable: ${e.message}`);
          }
        }
      }
      if (alive) timer = setTimeout(poll, 500);
    };
    timer = setTimeout(poll, 250);
    return () => {
      alive = false;
      clearTimeout(timer);
    };
  }, [running, gameRunning, active?.finalizing]);

  function resetViewMode(mode) {
    const follow = mode === "live";
    viewRef.current = { paused: false, follow, viewMode: mode };
    setViewMode(mode);
    setPaused(false);
    setFollow(follow);
  }

  async function act(method, args = {}, kind = "normal") {
    if (actionLock.current) return false;
    actionLock.current = true;
    setBusy(true);
    setError("");
    libraryRequests.cancel();
    const started = ++epoch.current;
    setPlaying(false);
    try {
      const value = await api(method, args);
      if (started !== epoch.current) return false;
      if (kind === "open") {
        resetViewMode("saved");
        setSnapshot(value);
        const records = viewRows(value);
        const hit =
          method === "survive_template"
            ? records.find((row) => row.event === "threat_hit")
            : null;
        setTime(hit?.elapsed_s ?? records[0]?.elapsed_s ?? 0);
        onOpen("review", hit?.seq ?? null);
        setNotice("");
      } else if (value.capture && method === "survive_stop") {
        accept(value);
        setNotice(
          "Recording stopped. Gameplay continues independently; the selected time and view are retained. A mid-round segment stays partial.",
        );
      } else if (value.capture) {
        resetViewMode("live");
        setCompletedRecording(null);
        onOpen("play", null);
        cursor.current = 0;
        buffer.current = null;
        accept(value, true);
        setNotice(
          value.trial
            ? "Trial launched and recorder armed. Return here to inspect the recorded game."
            : "Recorder started. Waiting for source records if the selected round has not begun.",
        );
      } else if (kind === "report") setReport(value);
      else if (kind !== "rename")
        setNotice(
          value.message ||
            "Study setting saved separately from detector evidence.",
        );
      await refreshLists();
      return true;
    } catch (e) {
      setError(e.message);
      return false;
    } finally {
      actionLock.current = false;
      setBusy(false);
    }
  }

  function pauseView() {
    setPlaying(false);
    if (viewMode === "live" && running) {
      viewRef.current.paused = true;
      setPaused(true);
    }
  }
  function stopFollowing(pause = false) {
    setPlaying(false);
    viewRef.current.follow = false;
    setFollow(false);
    if (pause && viewMode === "live") {
      viewRef.current.paused = true;
      setPaused(true);
    }
  }

  function restoreEvidence(target) {
    if (actionLock.current)
      throw new Error("Wait for the current replay operation to finish.");
    const value = verifiedReplay(target);
    epoch.current++;
    setPlaying(false);
    setSnapshot(value);
    resetViewMode("saved");
    setTime(target.time_s);
    setNotice(
      `${target.evidence_id} restored from investigation revision ${target.revision}. Active recording is unchanged.`,
    );
  }

  function resumeLive() {
    setPlaying(false);
    resetViewMode("live");
    onOpen(null, null);
    if (buffer.current) {
      setSnapshot(buffer.current);
      setTime(lastViewTime(buffer.current));
    }
  }
  function togglePause() {
    setPlaying(false);
    viewRef.current.paused = !paused;
    if (paused) {
      setPaused(false);
      if (buffer.current && viewMode === "live") {
        setSnapshot(buffer.current);
        if (follow) setTime(lastViewTime(buffer.current));
      }
    } else setPaused(true);
  }

  return {
    active,
    activeTrial,
    completedRecording,
    running,
    gameRunning,
    lastStatusAt,
    statusFailed,
    sources,
    namedSessions,
    trials,
    trialError,
    report,
    refreshLists,
    act,
    busy,
    error,
    setError,
    notice,
    setNotice,
    setupOpen,
    setSetupOpen,
    buffer: buffer.current,
    viewMode,
    paused,
    follow,
    clock,
    duration,
    snapshot,
    setSnapshot,
    pauseView,
    stopFollowing,
    resumeLive,
    togglePause,
    restoreEvidence,
    epoch,
  };
}
