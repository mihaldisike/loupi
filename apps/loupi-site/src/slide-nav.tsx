"use client";

import type { SlideLink } from "@loom/blocks";
import { useCallback, useEffect, useRef, useState } from "react";

const WHEEL_PAUSE_MS = 800;

function slideElements(): HTMLElement[] {
  return [...document.querySelectorAll<HTMLElement>(".loom-slider-track > .loom-slide")];
}

/** True when the slide itself can still scroll in that direction, so the wheel should scroll it instead. */
function canScrollWithin(slide: HTMLElement, direction: number): boolean {
  if (slide.scrollHeight <= slide.clientHeight + 1) return false;
  return direction > 0 ? slide.scrollTop + slide.clientHeight < slide.scrollHeight - 1 : slide.scrollTop > 0;
}

/**
 * Controls for a one-page slider: swipe (native snap), wheel, arrow keys, arrows and dots.
 * The slide in view gets `data-active`, which starts its animations.
 */
export function SlideNav({ slides }: { slides: readonly SlideLink[] }) {
  const [current, setCurrent] = useState(0);
  const currentRef = useRef(0);

  const go = useCallback((index: number) => {
    const all = slideElements();
    const target = all[Math.max(0, Math.min(all.length - 1, index))];
    if (!target) return;
    target.parentElement?.scrollTo({ left: target.offsetLeft });
    history.replaceState(null, "", `#${target.id}`);
  }, []);

  useEffect(() => {
    const slider = document.querySelector<HTMLElement>(".loom-slider");
    const track = slider?.querySelector<HTMLElement>(".loom-slider-track");
    if (!slider || !track) return;
    const all = slideElements();

    const observer = new IntersectionObserver(
      (entries) => {
        for (const entry of entries) {
          const slide = entry.target as HTMLElement;
          if (entry.isIntersecting) {
            slide.dataset.active = "";
            const index = all.indexOf(slide);
            currentRef.current = index;
            setCurrent(index);
          } else {
            delete slide.dataset.active;
          }
        }
      },
      { root: track, threshold: 0.6 },
    );
    for (const slide of all) observer.observe(slide);

    const start = all.findIndex((slide) => `#${slide.id}` === location.hash);
    if (start > 0) track.scrollTo({ left: all[start]?.offsetLeft ?? 0, behavior: "instant" });

    let pausedUntil = 0;
    const onWheel = (event: WheelEvent) => {
      if (Math.abs(event.deltaX) > Math.abs(event.deltaY)) return;
      const direction = Math.sign(event.deltaY);
      const slide = all[currentRef.current];
      if (direction === 0 || (slide && canScrollWithin(slide, direction))) return;
      event.preventDefault();
      if (event.timeStamp < pausedUntil) return;
      pausedUntil = event.timeStamp + WHEEL_PAUSE_MS;
      go(currentRef.current + direction);
    };
    const onKey = (event: KeyboardEvent) => {
      if (event.target instanceof Element && event.target.closest("input, textarea, select, [contenteditable]")) return;
      const forward = ["ArrowRight", "PageDown"].includes(event.key);
      const back = ["ArrowLeft", "PageUp"].includes(event.key);
      if (!forward && !back) return;
      event.preventDefault();
      go(currentRef.current + (forward ? 1 : -1));
    };
    const onLink = (event: MouseEvent) => {
      const link = event.target instanceof Element ? event.target.closest<HTMLAnchorElement>('a[href^="#"]') : null;
      const index = link ? all.findIndex((slide) => `#${slide.id}` === link.getAttribute("href")) : -1;
      if (index < 0) return;
      event.preventDefault();
      go(index);
    };
    track.addEventListener("wheel", onWheel, { passive: false });
    window.addEventListener("keydown", onKey);
    document.addEventListener("click", onLink);
    slider.dataset.ready = "";
    return () => {
      observer.disconnect();
      track.removeEventListener("wheel", onWheel);
      window.removeEventListener("keydown", onKey);
      document.removeEventListener("click", onLink);
      delete slider.dataset.ready;
    };
  }, [go]);

  return (
    <>
      <button type="button" className="loom-slide-arrow" data-dir="prev" aria-label="Previous slide" disabled={current === 0} onClick={() => go(current - 1)}>
        ‹
      </button>
      <button type="button" className="loom-slide-arrow" data-dir="next" aria-label="Next slide" disabled={current === slides.length - 1} onClick={() => go(current + 1)}>
        ›
      </button>
      <nav className="loom-dots" aria-label="Slides">
        {slides.map((slide, index) => (
          <a
            key={slide.id}
            href={`#${slide.id}`}
            aria-label={slide.label}
            aria-current={index === current ? "true" : undefined}
          />
        ))}
      </nav>
    </>
  );
}
