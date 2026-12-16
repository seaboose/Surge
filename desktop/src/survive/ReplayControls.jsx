import React from "react";
import { number } from "./replay-model.mjs";

export default function ReplayControls({
  clock,
  selectedTime,
  duration,
  capture,
  isExample,
  busy,
  constraints,
  chooseConstraint,
  togglePlayback,
  children,
}) {
  const { playing, playbackRate, setPlaybackRate } = clock;
  const reviews = constraints.filter((r) => r.status === "Review");
  function selectNext() {
    const next =
      reviews.find((r) => r.elapsed_s > selectedTime + 0.001) || reviews[0];
    if (next) chooseConstraint(next);
  }
  return (
    <section className="survive-transport" aria-label="Shared time controls">
      <div className="survive-controls survive-transport-row">
        <div className="survive-time-readout">
          <strong aria-label="Replay time">{number(selectedTime, 3)} s</strong>
          <span>/ {number(duration, 1)} s</span>
        </div>
        {children}
        <button
          className="survive-play-toggle primary"
          aria-pressed={playing}
          disabled={busy}
          onClick={togglePlayback}
        >
          {playing ? "Pause replay" : "Play replay"}
        </button>
        <label>
          Replay speed
          <select
            aria-label="Replay speed"
            value={playbackRate}
            onChange={(e) => setPlaybackRate(Number(e.target.value))}
          >
            <option value="0.5">0.5×</option>
            <option value="1">1×</option>
            <option value="2">2×</option>
          </select>
        </label>
        <button
          className="survive-next-review"
          disabled={!reviews.length}
          onClick={selectNext}
        >
          Next review
        </button>
      </div>
      <small>
        {capture?.analysis_state === "complete"
          ? "Complete-run analysis"
          : `Analysis ${capture?.analysis_state || "pending"}`}{" "}
        · {capture?.completion || "No game completion recorded"} ·{" "}
        {isExample ? "simulated example" : "local unsigned evidence"}
      </small>
    </section>
  );
}
