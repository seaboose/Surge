import React, { useEffect, useId, useMemo, useState } from "react";
import { Info } from "../Info.jsx";
import ConstraintChart from "./ConstraintChart.jsx";
import { ViewPicker, EventRecords, usePlotHint } from "./ReviewViews.jsx";
import {
  MARKER_FILTERS,
  timelineMarkers,
  TIMELINE_LANES,
  clampTimelineRange,
  zoomTimelineRange,
  markerOverlapsRange,
  clusterTimelineMarkers,
} from "../survive-flow.mjs";
import { useChartWidth } from "./useChartWidth.js";
import { useTimelineOverview } from "./useTimelineOverview.jsx";
import { format, markerDescription } from "./timelineLabels.mjs";
import "../timeline-detail.css";

const filterHelp = {
  findings:
    "Amber diamonds mark rule observations that need investigation. Select one to see the measured interval.",
  gaps: "Hollow squares mark unsupported observations or gaps of more than 150 ms between recorded positions. Shading spans the missing time.",
  hits: "Show recorded threat impacts on the Events lane. A hit provides gameplay context.",
  dashes: "Show recorded starts and ends of dash abilities.",
  blinks: "Show recorded starts and ends of blink abilities.",
  commands:
    "Show game-side command events. They describe command handling rather than physical input.",
  threats:
    "Show threat events such as spawns and expiry. Impacts have their own Hits filter.",
};
const laneHelp = [
  "Needs review. A rule flagged a movement interval for investigation.",
  "Cannot assess. The rule lacks usable evidence, or part of the position trail is missing.",
  "Recorded events. These describe what happened in the game.",
];
export function MarkerTimeline({
  events,
  constraints,
  points,
  domain,
  duration,
  time,
  selectTime,
  chooseRecord,
  chooseConstraint,
  truncated,
  onDomainChange,
  recordingId,
  controls,
  rows,
  selectedRecord,
  selectedConstraint,
  final,
  analysisState,
}) {
  const [ref, width] = useChartWidth();
  const hint = usePlotHint();
  const [views, setViews] = useState(["timeline"]);
  const [together, setTogether] = useState(false);
  const showTimeline = views.includes("timeline");
  const showMovement = views.includes("movement");
  const [filters, setFilters] = useState(
    Object.fromEntries(Object.keys(MARKER_FILTERS).map((k) => [k, true])),
  );
  const [expanded, setExpanded] = useState(null);
  const [listPage, setListPage] = useState(0);
  const [zoomMode, setZoomMode] = useState(false);
  const [seekDraft, setSeekDraft] = useState("");
  const seekHelpId = useId();
  const source =
    recordingId || events[0]?.session_id || constraints[0]?.session_id;
  useEffect(() => {
    setExpanded(null);
    setListPage(0);
    setRangeDraft(null);
    setSeekDraft("");
    setZoomMode(false);
    setViews(["timeline"]);
    setTogether(false);
    hint.dismiss();
    cancelGesture();
    return cancelGesture;
  }, [source]);
  const markers = useMemo(
    () => timelineMarkers(events, constraints, points, truncated),
    [events, constraints, points, truncated],
  );
  const total = Math.max(
    0.001,
    Number.isFinite(duration) ? duration : domain[1],
    markers.at(-1)?.time || 0,
  );
  const range = clampTimelineRange(domain, total);
  const enabled = useMemo(
    () =>
      markers.filter((r) => r.category === "capture" || filters[r.category]),
    [markers, filters],
  );
  const visible = useMemo(
    () =>
      enabled.filter(
        (r) =>
          markerOverlapsRange(r, range) &&
          (showTimeline ||
            (r.category !== "findings" && r.category !== "gaps")),
      ),
    [enabled, range[0], range[1], showTimeline],
  );
  const unknownCount = useMemo(
    () => markers.filter((r) => r.category === "gaps").length,
    [markers],
  );
  const left = width < 400 ? 76 : 86,
    right = width - 12,
    plotWidth = Math.max(1, right - left);
  const laneStep = 27,
    laneTop = 18,
    plotBottom =
      laneTop + (showTimeline ? TIMELINE_LANES.length - 1 : 0) * laneStep + 12,
    detailHeight = plotBottom + 30;
  const laneY = (i) => laneTop + (showTimeline ? i : 0) * laneStep;
  const x = (t) => left + ((t - range[0]) / (range[1] - range[0])) * plotWidth;
  const groups = useMemo(
    () => clusterTimelineMarkers(visible, range, plotWidth),
    [visible, range[0], range[1], plotWidth],
  );
  const selectedGroups = useMemo(() => {
    const recordGroups = new Map();
    const ruleGroups = new Map();
    for (const group of groups)
      for (const item of group.items) {
        if (item.constraint) ruleGroups.set(item.constraint.event_id, group);
        else if (item.row) recordGroups.set(`${group.lane}:${item.seq}`, group);
      }
    return { recordGroups, ruleGroups };
  }, [groups]);
  const rangeGaps = useMemo(
    () => visible.filter((r) => Number.isFinite(r.start)),
    [visible],
  );
  const changeRange = (value) =>
    onDomainChange?.(value === null ? null : clampTimelineRange(value, total));
  const activate = (marker) =>
    marker.constraint
      ? chooseConstraint(marker.constraint)
      : chooseRecord(marker.row);
  const showGroup = (group) => {
    if (group.items.length === 1) activate(group.items[0]);
    else {
      setExpanded(group.items);
      setListPage(0);
    }
  };
  const { overview, seek, cancelGesture } = useTimelineOverview({
    markers,
    width,
    total,
    time,
    range,
    hint,
    zoomMode,
    selectTime,
    seekHelpId,
    changeRange: onDomainChange ? changeRange : undefined,
  });
  function applySeek(event) {
    event.preventDefault();
    if (seekDraft.trim() !== "" && Number.isFinite(Number(seekDraft)))
      seek(Number(seekDraft));
    setSeekDraft("");
  }
  const visibleList = expanded || visible;
  const maxPage = Math.max(0, Math.ceil(visibleList.length / 30) - 1),
    boundedPage = Math.min(listPage, maxPage);
  const [rangeDraft, setRangeDraft] = useState(null);
  function applyRange(event) {
    event.preventDefault();
    const values = rangeDraft || range.map(String);
    if (values.every((v) => v.trim() !== "" && Number.isFinite(Number(v))))
      changeRange(values.map(Number));
    setRangeDraft(null);
  }
  return (
    <section
      className="survive-panel survive-timeline-detail"
      aria-label="Shared event timeline"
    >
      <div className="survive-timeline-heading">
        <div className="survive-field-heading">
          <h3>Timeline</h3>
          <Info label="Timeline">
            The overview shows activity across the full round. Click or drag it
            to seek. The views below show the chosen time window and share one
            evidence selection.
          </Info>
        </div>
        <span>
          {format(range[0], 2)}–{format(range[1], 2)} s of {format(total, 1)} s
        </span>
      </div>
      {controls}
      <div ref={ref} className="survive-timeline-canvas">
        <div ref={hint.container} className="survive-chart-with-hint">
          {overview}
          <div className="survive-timeline-actions">
            <span id={seekHelpId}>
              {zoomMode
                ? "Drag to choose a zoom range"
                : "Click or drag to seek"}
            </span>
            <details
              className="survive-range-settings"
              onToggle={(event) => {
                if (!event.currentTarget.open) {
                  cancelGesture();
                  setZoomMode(false);
                }
              }}
            >
              <summary>Time &amp; zoom</summary>
              <div className="survive-timeline-actions">
                <button
                  disabled={!onDomainChange}
                  aria-pressed={zoomMode}
                  onClick={() => {
                    cancelGesture();
                    setZoomMode((value) => !value);
                  }}
                >
                  Zoom range
                </button>
                <button
                  disabled={
                    !onDomainChange ||
                    range[1] - range[0] <= Math.min(0.25, total) + 0.001
                  }
                  aria-label="Zoom in timeline"
                  onClick={() =>
                    changeRange(zoomTimelineRange(range, 0.5, total, time))
                  }
                >
                  Zoom in
                </button>
                <button
                  disabled={
                    !onDomainChange || range[1] - range[0] >= total - 0.001
                  }
                  aria-label="Zoom out timeline"
                  onClick={() =>
                    changeRange(zoomTimelineRange(range, 2, total, time))
                  }
                >
                  Zoom out
                </button>
                <button
                  disabled={!onDomainChange}
                  onClick={() => changeRange(null)}
                >
                  Follow selected moment
                </button>
                <button
                  disabled={
                    !onDomainChange || (range[0] === 0 && range[1] >= total)
                  }
                  onClick={() => changeRange([0, total])}
                >
                  Whole round
                </button>
              </div>
              <form onSubmit={applySeek}>
                <label>
                  Time
                  <input
                    aria-label="Seek time"
                    type="number"
                    min="0"
                    max={total}
                    step="0.001"
                    value={seekDraft}
                    placeholder={format(time, 3)}
                    onChange={(e) => setSeekDraft(e.target.value)}
                  />
                </label>
                <button type="submit" disabled={seekDraft.trim() === ""}>
                  Go to time
                </button>
              </form>
              <form onSubmit={applyRange}>
                <label>
                  From{" "}
                  <input
                    aria-label="Timeline range start"
                    type="number"
                    min="0"
                    max={total}
                    step="0.001"
                    value={rangeDraft?.[0] ?? format(range[0], 3)}
                    onChange={(e) =>
                      setRangeDraft([
                        e.target.value,
                        rangeDraft?.[1] ?? format(range[1], 3),
                      ])
                    }
                  />
                </label>
                <label>
                  To{" "}
                  <input
                    aria-label="Timeline range end"
                    type="number"
                    min="0"
                    max={total}
                    step="0.001"
                    value={rangeDraft?.[1] ?? format(range[1], 3)}
                    onChange={(e) =>
                      setRangeDraft([
                        rangeDraft?.[0] ?? format(range[0], 3),
                        e.target.value,
                      ])
                    }
                  />
                </label>
                <button type="submit" disabled={!onDomainChange}>
                  Apply range
                </button>
              </form>
            </details>
          </div>
          {rows && (
            <ViewPicker
              visible={views}
              setVisible={(next) => {
                setViews(next);
                setExpanded(null);
                setListPage(0);
                hint.dismiss();
              }}
              together={together}
              setTogether={setTogether}
            />
          )}
          {showMovement && (
            <ConstraintChart
              constraints={constraints}
              domain={range}
              time={time}
              choose={chooseConstraint}
              selectedConstraint={selectedConstraint}
              selectedRecord={selectedRecord}
              final={final}
              analysisState={analysisState}
            />
          )}
          {(showTimeline || showMovement) && (
            <>
              <details className="survive-timeline-filters">
                <summary>Filter events</summary>
                <div
                  className="survive-marker-filters"
                  aria-label="Timeline filters"
                >
                  {Object.entries(MARKER_FILTERS)
                    .filter(
                      ([key]) =>
                        showTimeline || (key !== "findings" && key !== "gaps"),
                    )
                    .map(([key, label]) => (
                      <span key={key} className="survive-filter-item">
                        <label>
                          <input
                            type="checkbox"
                            checked={filters[key]}
                            onChange={(e) => {
                              setFilters({
                                ...filters,
                                [key]: e.target.checked,
                              });
                              setExpanded(null);
                              setListPage(0);
                            }}
                          />
                          <i
                            className={`survive-marker-key category-${key}`}
                            aria-hidden="true"
                          />
                          {label}
                        </label>
                        <Info label={label}>{filterHelp[key]}</Info>
                      </span>
                    ))}
                </div>
              </details>
              <svg
                width="100%"
                height={detailHeight}
                viewBox={`0 0 ${width} ${detailHeight}`}
                aria-label="Linked events, findings and missing observations on the same game-time axis"
                onClick={(e) => {
                  const rect = e.currentTarget.getBoundingClientRect();
                  selectTime(
                    range[0] +
                      Math.max(
                        0,
                        Math.min(1, (e.clientX - rect.left - left) / plotWidth),
                      ) *
                        (range[1] - range[0]),
                  );
                }}
              >
                <g aria-label="Timeline marker meanings">
                  {["Needs review", "Cannot assess", "Recorded event"].map(
                    (label, i) =>
                      (showTimeline || i === 2) && (
                        <g
                          key={label}
                          tabIndex="0"
                          role="img"
                          aria-label={`${label}. ${laneHelp[i]}`}
                          {...hint.bindings(laneHelp[i])}
                        >
                          <text x="0" y={laneY(i) + 4}>
                            {label}
                          </text>
                          <line
                            x1={left}
                            x2={right}
                            y1={laneY(i)}
                            y2={laneY(i)}
                            className="survive-gridline"
                          />
                        </g>
                      ),
                  )}
                </g>
                {showTimeline &&
                  rangeGaps.map((r) => (
                    <rect
                      key={`shade-${r.id}`}
                      x={x(Math.max(range[0], r.start))}
                      y="4"
                      width={Math.max(
                        1,
                        x(Math.min(range[1], r.time)) -
                          x(Math.max(range[0], r.start)),
                      )}
                      height={plotBottom - 4}
                      className="survive-gap"
                      tabIndex="-1"
                      role="button"
                      aria-label={`Position gap · ${format(r.start, 3)}–${format(r.time, 3)} s · record ${r.seq}`}
                      {...hint.bindings(markerDescription(r))}
                      onClick={(e) => {
                        e.stopPropagation();
                        activate(r);
                      }}
                      onKeyDown={(e) => {
                        if (["Enter", " "].includes(e.key)) {
                          e.preventDefault();
                          activate(r);
                        }
                      }}
                    />
                  ))}
                {time >= range[0] && time <= range[1] && (
                  <line
                    x1={x(time)}
                    x2={x(time)}
                    y1="4"
                    y2={plotBottom}
                    className="survive-playhead"
                    pointerEvents="stroke"
                    {...hint.bindings(
                      `Replay cursor · ${format(time, 3)} s. Selected evidence follows this moment.`,
                    )}
                  />
                )}
                {groups.map((group) => {
                  if (!showTimeline && group.lane !== 2) return null;
                  const one = group.items.length === 1,
                    r = group.items[0];
                  const label = one
                    ? `Timeline ${r.label} · record ${r.seq}`
                    : `Timeline cluster · ${group.items.length} events · ${TIMELINE_LANES[group.lane]} · ${format(group.items[0].time, 3)}–${format(group.items.at(-1).time, 3)} s`;
                  const description = one
                    ? markerDescription(r)
                    : `${label}. ${laneHelp[group.lane]} Open the group to choose an exact record.`;
                  const selected =
                    group ===
                      selectedGroups.recordGroups.get(
                        `${group.lane}:${selectedRecord?.seq}`,
                      ) ||
                    group ===
                      selectedGroups.ruleGroups.get(
                        selectedConstraint?.event_id,
                      );
                  return (
                    <g
                      key={group.id}
                      role="button"
                      tabIndex="0"
                      className={`survive-marker category-${group.category}`}
                      aria-label={label}
                      aria-description={description}
                      aria-pressed={selected}
                      {...hint.bindings(description)}
                      onClick={(e) => {
                        e.stopPropagation();
                        showGroup(group);
                      }}
                      onKeyDown={(e) => {
                        if (["Enter", " "].includes(e.key)) {
                          e.preventDefault();
                          e.stopPropagation();
                          showGroup(group);
                        }
                      }}
                    >
                      <title>{description}</title>
                      {one ? (
                        <>
                          <circle
                            cx={x(group.time)}
                            cy={laneY(group.lane)}
                            r="8"
                            fill="transparent"
                            stroke="none"
                          />
                          {r.category === "gaps" ? (
                            <rect
                              x={x(group.time) - 4}
                              y={laneY(group.lane) - 4}
                              width="8"
                              height="8"
                              className="survive-coverage-symbol"
                            />
                          ) : r.category === "findings" ? (
                            <path
                              d={`M ${x(group.time)} ${laneY(group.lane) - 6} l 6 6 -6 6 -6 -6 Z`}
                              className="survive-review-symbol"
                            />
                          ) : (
                            <circle
                              cx={x(group.time)}
                              cy={laneY(group.lane)}
                              r="3.5"
                            />
                          )}
                        </>
                      ) : (
                        <>
                          <rect
                            x={x(group.time) - 13}
                            y={laneY(group.lane) - 8}
                            width="26"
                            height="16"
                            rx="5"
                            className={
                              group.category === "gaps"
                                ? "survive-coverage-symbol"
                                : undefined
                            }
                          />
                          <text
                            className={`survive-cluster-count${group.category === "gaps" ? " is-coverage" : ""}`}
                            x={x(group.time)}
                            y={laneY(group.lane) + 4}
                            textAnchor="middle"
                          >
                            {group.items.length}
                          </text>
                        </>
                      )}
                    </g>
                  );
                })}
                {[0, 1, 2, 3].map((i) => (
                  <text
                    key={i}
                    x={x(range[0] + (i / 3) * (range[1] - range[0]))}
                    y={detailHeight - 8}
                    textAnchor={i === 0 ? "start" : i === 3 ? "end" : "middle"}
                  >
                    {format(range[0] + (i / 3) * (range[1] - range[0]), 2)} s
                  </text>
                ))}
              </svg>
            </>
          )}
          {hint.bubble}
        </div>
      </div>
      {(showTimeline || showMovement) && (
        <div className="survive-timeline-footer">
          <span>
            {visible.length} in range · {markers.length - enabled.length}{" "}
            filtered · {unknownCount} missing/unsupported markers{" "}
            {truncated ? "in display" : "in round"}
          </span>
          <button
            onClick={() => {
              setExpanded(expanded ? null : visible);
              setListPage(0);
            }}
          >
            {expanded ? "Close event list" : "List events in range"}
          </button>
        </div>
      )}
      {truncated && (
        <p className="survive-timeline-limited">
          Limited display: some recorded items are omitted. Counts describe the
          visible projection; omitted positions are not treated as source gaps.
        </p>
      )}
      {expanded && (
        <section
          className="survive-cluster-list"
          aria-label="Timeline event list"
        >
          <div className="survive-timeline-heading">
            <h4>Choose an exact event</h4>
            <span>
              {visibleList.length} events · page {boundedPage + 1} of{" "}
              {maxPage + 1}
            </span>
          </div>
          <div className="survive-cluster-rows">
            {visibleList
              .slice(boundedPage * 30, boundedPage * 30 + 30)
              .map((r) => (
                <button
                  key={r.id}
                  aria-label={`Timeline ${r.label} · record ${r.seq}`}
                  title={markerDescription(r)}
                  aria-description={markerDescription(r)}
                  onClick={() => activate(r)}
                >
                  <span>{format(r.time, 3)} s</span>
                  <span className={`category-${r.category}`}>{r.label}</span>
                  <span>Record {r.seq}</span>
                </button>
              ))}
          </div>
          <div className="survive-timeline-actions">
            <button
              disabled={boundedPage === 0}
              onClick={() => setListPage(boundedPage - 1)}
            >
              Previous timeline events
            </button>
            <button
              disabled={boundedPage >= maxPage}
              onClick={() => setListPage(boundedPage + 1)}
            >
              Next timeline events
            </button>
            <button
              onClick={() => {
                setExpanded(null);
                setListPage(0);
              }}
            >
              Close event list
            </button>
          </div>
        </section>
      )}
      {views.includes("records") && rows && (
        <EventRecords
          key={source}
          rows={rows}
          domain={range}
          record={selectedRecord}
          constraints={constraints}
          choose={chooseRecord}
          final={final}
          analysisState={analysisState}
        />
      )}
    </section>
  );
}
