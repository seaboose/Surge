export const format = (n, digits = 1) =>
  Number.isFinite(n) ? n.toFixed(digits) : "Unavailable";

export function markerDescription(marker) {
  const when = Number.isFinite(marker.start)
    ? `${format(marker.start, 3)}–${format(marker.time, 3)} s`
    : `${format(marker.time, 3)} s`;
  const meaning =
    marker.category === "findings"
      ? "Movement needs review."
      : marker.category === "gaps"
        ? "Coverage is limited."
        : "Recorded gameplay event.";
  return `${marker.label} · ${when}. ${meaning} Select to inspect record ${marker.seq} in Selected evidence.`;
}
