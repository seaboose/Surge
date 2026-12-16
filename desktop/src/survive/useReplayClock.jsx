import { useEffect, useRef, useState } from "react";
import { advanceReplay } from "../survive-flow.mjs";

// The replay clock is independent of game capture. Pausing the view must never
// pause the owned source. Rate changes take effect on the next frame.
export function useReplayClock(duration) {
  const [time, setTime] = useState(0);
  const [playing, setPlaying] = useState(false);
  const [playbackRate, setPlaybackRate] = useState(1);
  const playbackClock = useRef({ duration, rate: playbackRate });
  playbackClock.current = { duration, rate: playbackRate };
  useEffect(() => {
    if (!playing) return;
    let frame, previous;
    const tick = (now) => {
      if (previous !== undefined) {
        const delta = Math.max(0, (now - previous) / 1000);
        setTime((value) =>
          advanceReplay(
            value,
            delta,
            playbackClock.current.rate,
            playbackClock.current.duration,
          ),
        );
      }
      previous = now;
      frame = requestAnimationFrame(tick);
    };
    frame = requestAnimationFrame(tick);
    const hidden = () => {
      if (document.hidden) setPlaying(false);
    };
    document.addEventListener("visibilitychange", hidden);
    return () => {
      cancelAnimationFrame(frame);
      document.removeEventListener("visibilitychange", hidden);
    };
  }, [playing]);
  useEffect(() => {
    if (playing && time >= duration) setPlaying(false);
  }, [time, duration, playing]);

  return { time, setTime, playing, setPlaying, playbackRate, setPlaybackRate };
}
