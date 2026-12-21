"use client";

import type { SlideLink } from "@loom/blocks";
import { useEffect, useState } from "react";

/** Dots for a one-page slider. Marks the slide in view with `data-active`, which starts its animations. */
export function SlideNav({ slides }: { slides: readonly SlideLink[] }) {
  const [current, setCurrent] = useState(slides[0]?.id ?? "");
  useEffect(() => {
    const slider = document.querySelector<HTMLElement>(".loom-slider");
    if (!slider) return;
    const sections = [...slider.querySelectorAll<HTMLElement>(".loom-slide")];
    const observer = new IntersectionObserver(
      (entries) => {
        for (const entry of entries) {
          const section = entry.target as HTMLElement;
          if (entry.isIntersecting) {
            section.dataset.active = "";
            setCurrent(section.id);
          } else {
            delete section.dataset.active;
          }
        }
      },
      { rootMargin: "-40% 0px -40% 0px" },
    );
    for (const section of sections) observer.observe(section);
    slider.dataset.ready = "";
    return () => {
      observer.disconnect();
      delete slider.dataset.ready;
    };
  }, []);
  return (
    <nav className="loom-dots" aria-label="Slides">
      {slides.map((slide) => (
        <a key={slide.id} href={`#${slide.id}`} aria-label={slide.label} aria-current={slide.id === current ? "true" : undefined} />
      ))}
    </nav>
  );
}
