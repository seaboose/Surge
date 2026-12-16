import React, { useEffect, useState } from "react";
import { Info } from "./Info.jsx";
import { recordingPresentation, sessionSummary } from "./survive-flow.mjs";
import { format } from "./survive/timelineLabels.mjs";

export function WorkflowBar({ stage, onNavigate, hasRecording, hasReport }) {
  return (
    <nav className="survive-workflow" aria-label="Session workflow">
      {[
        ["play", "Play & record"],
        ["review", "Review"],
        ["explain", "Explain"],
        ["export", "Export"],
      ].map(([value, name], i) => (
        <button
          key={name}
          aria-current={stage === value ? "step" : undefined}
          disabled={
            (value === "review" && !hasRecording) ||
            (value === "explain" && !hasRecording && !hasReport) ||
            (value === "export" && !hasReport)
          }
          onClick={() => onNavigate(value)}
        >
          <span>{i + 1}</span> {name}
        </button>
      ))}
    </nav>
  );
}

export function RecordingStrip({
  capture,
  updatedAt,
  requestFailed,
  busy,
  onStop,
  trialRunning,
}) {
  const [now, setNow] = useState(performance.now());
  const active = ["waiting", "recording"].includes(capture?.state);
  useEffect(() => {
    if (!active) return;
    const id = setInterval(() => setNow(performance.now()), 1000);
    return () => clearInterval(id);
  }, [active]);
  const age = updatedAt ? Math.max(0, (now - updatedAt) / 1000) : 0;
  const state = recordingPresentation(capture, age, requestFailed);
  return (
    <section
      className={`survive-record-strip tone-${state.tone}`}
      aria-label="Recording status"
    >
      <div>
        <strong>
          <span className="survive-state-dot" />
          {state.label}
        </strong>
        <div className="survive-clock-labels">
          <span>
            Game elapsed <b>{format(capture?.source_elapsed_s)} s</b>
          </span>
          <span>{capture?.records ?? 0} received records</span>
          {active && (
            <span>
              {capture?.records > 0
                ? `Last receipt ${format((capture?.health?.stale_s ?? 0) + age)} s ago`
                : "Awaiting first receipt"}
            </span>
          )}
        </div>
        <details className="survive-inline-help">
          <summary>
            Recording details{" "}
            <Info label="Recording details">
              Compare game time with recorder time and check how recently data
              arrived.
            </Info>
          </summary>
          <dl>
            <dt>Recorder elapsed</dt>
            <dd>{format(capture?.elapsed_s)} s, including startup</dd>
            <dt>Receipt age</dt>
            <dd>
              Time since received game data; not input or network latency.
            </dd>
            <dt>Recording health</dt>
            <dd>
              {capture?.health?.sequence_gaps ?? "Unmeasured"} sequence gaps ·{" "}
              {capture?.health?.parse_errors ?? "Unmeasured"} parse errors
            </dd>
          </dl>
        </details>
        {trialRunning && !active && (
          <small>
            The game is still running. Start the next round after it exits.
          </small>
        )}
      </div>
      <button disabled={busy || !active} onClick={onStop}>
        Stop recording
      </button>
    </section>
  );
}

export function SessionSummary({ snapshot }) {
  const s = sessionSummary(snapshot);
  const pending = snapshot?.capture?.analysis_state !== "complete";
  return (
    <section
      className="survive-panel survive-session-summary"
      aria-label="Session summary"
    >
      <div className="survive-summary-title">
        <div className="survive-field-heading">
          <h2>Session summary</h2>
          <Info label="Session summary">
            Results for the selected recording. Counts become available when the
            round and its analysis are complete.
          </Info>
        </div>
        <span
          className={`survive-status-badge ${pending ? "tone-unknown" : "tone-verified"}`}
        >
          {pending ? "Partial / pending assessment" : "Analysis complete"} ·{" "}
          {s.completion}
        </span>
      </div>
      <dl className="survive-summary-metrics">
        {[
          [
            "Game duration",
            `${format(s.duration)} s`,
            "Elapsed simulation time observed in this recording.",
          ],
          [
            "Hits",
            s.hits ?? "Unavailable",
            "Number of recorded threats with a hit outcome.",
          ],
          [
            "Avoided initial threats",
            s.avoided ?? "Unavailable",
            "Initially threatening geometry that expired without a hit. This measure excludes terrain and does not establish why a threat missed.",
          ],
          [
            "Sampled coverage",
            Number.isFinite(s.coverage)
              ? s.coverage === 100
                ? "100%"
                : s.coverage > 99.99
                  ? ">99.99% (<100%)"
                  : s.coverage > 0 && s.coverage < 0.01
                    ? "<0.01%"
                    : `${format(s.coverage, 2)}%`
              : "Unavailable",
            "Share of sampled position intervals supported by the coverage calculation.",
          ],
          [
            "Review findings",
            s.reviews ?? "Pending",
            "Rule observations that need investigation. Select a Review marker to inspect the source records.",
          ],
          [
            "Unknown observations",
            s.unknown ?? "Pending",
            "Rule observations with insufficient or unsupported evidence. Inspect Coverage to see where assessment was limited.",
          ],
        ].map(([key, value, help]) => (
          <div key={key}>
            <dt>
              {key} <Info label={key}>{help}</Info>
            </dt>
            <dd>{value}</dd>
          </div>
        ))}
      </dl>
    </section>
  );
}
