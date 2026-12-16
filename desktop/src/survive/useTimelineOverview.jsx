import React, { useMemo, useRef, useState } from "react";
import { timelineOverview, clampTimelineRange } from "../survive-flow.mjs";
import { format, markerDescription } from "./timelineLabels.mjs";

// The overview uses the full recording. Pointer movement uses the geometry
// from pointer-down, even if the parent redraws while the user is dragging.
export function useTimelineOverview({
  markers,
  width,
  total,
  time,
  range,
  hint,
  zoomMode,
  selectTime,
  changeRange,
  seekHelpId,
}) {
  const [drag, setDrag] = useState(null);
  const gesture = useRef(null);
  const overviewX = (t) => 10 + (t / total) * (width - 20);
  const roundGaps = useMemo(
    () => markers.filter((r) => Number.isFinite(r.start)),
    [markers],
  );
  const buckets = useMemo(
    () => timelineOverview(markers, total),
    [markers, total],
  );
  const highest = Math.max(1, ...buckets.map((b) => b.count));
  function bucketDescription(value) {
    const index = Math.max(
      0,
      Math.min(
        buckets.length - 1,
        Math.floor((value / total) * buckets.length),
      ),
    );
    const b = buckets[index];
    return `${format(b.start, 2)}–${format(b.end, 2)} s · ${b.count} markers, ${b.reviews} needing review, ${b.unknown} coverage limits. Select here to move the replay cursor.`;
  }
  function overviewHover(e) {
    if (gesture.current) return;
    const value = coordinate(
      e.clientX,
      e.currentTarget.getBoundingClientRect(),
      total,
      width,
    );
    const text = e.target.dataset.hint || bucketDescription(value);
    hint.show(e, text);
  }
  const coordinate = (clientX, bounds, limit, chartWidth) => {
    const chartX =
      ((clientX - bounds.left) / Math.max(1, bounds.width)) * chartWidth;
    return Math.max(
      0,
      Math.min(limit, ((chartX - 10) / Math.max(1, chartWidth - 20)) * limit),
    );
  };
  function seek(value) {
    if (value <= 0) return selectTime(0);
    if (value >= total) return selectTime(total);
    selectTime(Math.min(total, Math.round(value * 1000) / 1000));
  }
  function cancelGesture() {
    const current = gesture.current;
    gesture.current = null;
    setDrag(null);
    if (current?.node.hasPointerCapture(current.pointer))
      current.node.releasePointerCapture(current.pointer);
  }
  function cancelPointer(event) {
    if (gesture.current?.pointer === event.pointerId) cancelGesture();
  }
  function beginGesture(event) {
    if (gesture.current || event.button !== 0 || (zoomMode && !changeRange))
      return;
    hint.dismiss();
    const bounds = event.currentTarget.getBoundingClientRect();
    const start = coordinate(event.clientX, bounds, total, width);
    gesture.current = {
      start,
      pointer: event.pointerId,
      node: event.currentTarget,
      bounds,
      total,
      width,
      range,
      zoom: zoomMode,
    };
    if (zoomMode) setDrag([start, start]);
    else seek(start);
    event.currentTarget.focus();
    event.currentTarget.setPointerCapture(event.pointerId);
    event.preventDefault();
  }
  function moveGesture(event) {
    const current = gesture.current;
    if (current?.pointer !== event.pointerId) return;
    const end = coordinate(
      event.clientX,
      current.bounds,
      current.total,
      current.width,
    );
    if (current.zoom) setDrag([current.start, end]);
    else seek(end);
  }
  function finishGesture(event) {
    const current = gesture.current;
    if (current?.pointer !== event.pointerId) return;
    const end = coordinate(
      event.clientX,
      current.bounds,
      current.total,
      current.width,
    );
    cancelGesture();
    if (!current.zoom) {
      seek(end);
      return;
    }
    // Range mode changes only the viewing window; it never changes evidence selection.
    const threshold = (current.total * 4) / Math.max(1, current.width - 20);
    const span = current.range[1] - current.range[0];
    const first = Math.max(0, Math.min(current.total - span, end - span / 2));
    changeRange(
      Math.abs(end - current.start) <= threshold
        ? [first, first + span]
        : [current.start, end],
    );
  }
  function seekByKeyboard(event) {
    const step = event.shiftKey ? 1 : 0.1;
    const values = {
      ArrowLeft: time - step,
      ArrowDown: time - step,
      ArrowRight: time + step,
      ArrowUp: time + step,
      PageDown: time - 10,
      PageUp: time + 10,
      Home: 0,
      End: total,
    };
    if (event.key === "Escape") hint.dismiss();
    if (!(event.key in values)) return;
    event.preventDefault();
    cancelGesture();
    seek(values[event.key]);
    hint.show(event, bucketDescription(values[event.key]));
  }
  const shownRange = drag ? clampTimelineRange(drag, total) : range;
  const overview = (
    <svg
      width="100%"
      height="62"
      viewBox={`0 0 ${width} 62`}
      role="slider"
      tabIndex="0"
      aria-label="Game time"
      aria-valuemin={0}
      aria-valuemax={total}
      aria-valuenow={Math.min(total, Math.max(0, time))}
      aria-valuetext={`${format(time, 3)} of ${format(total, 1)} seconds`}
      aria-describedby={seekHelpId}
      aria-orientation="horizontal"
      data-zoom-mode={zoomMode}
      className="survive-timeline-overview"
      onPointerDown={beginGesture}
      onPointerMove={(e) => {
        if (gesture.current) moveGesture(e);
        else overviewHover(e);
      }}
      onPointerLeave={hint.dismiss}
      onFocus={(e) => hint.show(e, bucketDescription(time))}
      onBlur={hint.dismiss}
      onPointerUp={finishGesture}
      onPointerCancel={cancelPointer}
      onLostPointerCapture={cancelPointer}
      onKeyDown={seekByKeyboard}
    >
      <title>
        {zoomMode
          ? "Drag to choose a zoom range. Arrow keys still seek playback."
          : "Click or drag to seek. Arrow keys move 0.1 seconds; Shift moves 1 second. Home and End jump to the boundaries."}
      </title>
      {buckets.map((b, i) => (
        <g key={i}>
          <rect
            x={overviewX(b.start)}
            y={35 - (27 * b.count) / highest}
            width={Math.max(1, (width - 20) / buckets.length - 1)}
            height={Math.max(1, (27 * b.count) / highest)}
            className="survive-overview-bin"
          />
          {b.reviews > 0 && (
            <rect
              x={overviewX(b.start)}
              y="37"
              width={Math.max(1, (width - 20) / buckets.length - 1)}
              height="4"
              className="survive-overview-review"
              data-hint={`${format(b.start, 2)}–${format(b.end, 2)} s · ${b.reviews} observations need review. Select an amber diamond below to inspect one.`}
            />
          )}
          {b.unknown > 0 && (
            <rect
              x={overviewX(b.start)}
              y="43"
              width={Math.max(1, (width - 20) / buckets.length - 1)}
              height="4"
              className="survive-overview-unknown"
              data-hint={`${format(b.start, 2)}–${format(b.end, 2)} s · ${b.unknown} coverage limits. Select a hollow square below to inspect its evidence.`}
            />
          )}
          <title>
            {format(b.start, 2)}–{format(b.end, 2)} s: {b.count} markers;{" "}
            {b.reviews} Review; {b.unknown} missing/unsupported
          </title>
        </g>
      ))}
      {roundGaps.map((r) => (
        <rect
          key={`overview-${r.id}`}
          x={overviewX(r.start)}
          y="43"
          width={Math.max(1, overviewX(r.time) - overviewX(r.start))}
          height="4"
          className="survive-overview-unknown"
          data-hint={markerDescription(r)}
        />
      ))}
      <rect
        x={overviewX(shownRange[0])}
        y="3"
        width={Math.max(2, overviewX(shownRange[1]) - overviewX(shownRange[0]))}
        height="46"
        className="survive-overview-window"
        pointerEvents="stroke"
        data-hint={`Visible window · ${format(shownRange[0], 2)}–${format(shownRange[1], 2)} s. Time & zoom changes this range.`}
      />
      <line
        x1={overviewX(time)}
        x2={overviewX(time)}
        y1="3"
        y2="49"
        className="survive-playhead"
        pointerEvents="stroke"
        data-hint={`Replay cursor · ${format(time, 3)} s. Replay and Selected evidence follow this time.`}
      />
      <path
        d={`M ${overviewX(time) - 5} 2 H ${overviewX(time) + 5} L ${overviewX(time)} 9 Z`}
        className="survive-seek-head"
        data-hint={`Replay cursor · ${format(time, 3)} s. Drag to seek.`}
      />
      <text x="10" y="60">
        0 s
      </text>
      <text x={width - 10} y="60" textAnchor="end">
        {format(total)} s
      </text>
    </svg>
  );
  return { overview, seek, cancelGesture };
}
