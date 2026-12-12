import React from "react";
import { number, pretty } from "./replay-model.mjs";
import { threatTrace } from "./threat-trace.mjs";

export default function ThreatTrace({ rows, selected, truncated, onSelect }) {
  const trace = threatTrace(rows, selected, truncated);
  if (!trace) return null;
  return (
    <section className="threat-trace" aria-label="Threat history">
      <h3>
        Threat history <small>{trace.id}</small>
      </h3>
      {trace.stages.map((row) => (
        <button
          key={row.seq}
          type="button"
          aria-pressed={selected.seq === row.seq}
          onClick={() => onSelect(row)}
        >
          <span>{pretty(row.event.slice("threat_".length))}</span>
          <span>{number(row.elapsed_s, 3)} s</span>
          <span>#{row.seq}</span>
        </button>
      ))}
      {trace.warningMs === null ? (
        <p>
          Timing unavailable. These records do not establish a unique warning
          and fire interval.
        </p>
      ) : (
        <p>
          <strong>{trace.warningMs} ms</strong> from warning to fire. Player
          reaction time is unknown.
        </p>
      )}
    </section>
  );
}
