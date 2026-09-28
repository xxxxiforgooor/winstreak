"use client";

import {
  useCallback,
  useEffect,
  useMemo,
  useRef,
  useState,
  type PointerEvent as ReactPointerEvent,
} from "react";
import { useAccent } from "./ThemeProvider";

type HSV = { h: number; s: number; v: number };
type RGB = { r: number; g: number; b: number };

function clamp(n: number, min: number, max: number) {
  return Math.min(Math.max(n, min), max);
}

function hexToRgb(hex: string): RGB {
  const m = hex.replace(/^#/, "");
  const full =
    m.length === 3
      ? m
          .split("")
          .map((c) => c + c)
          .join("")
      : m.padEnd(6, "0").slice(0, 6);
  return {
    r: parseInt(full.slice(0, 2), 16),
    g: parseInt(full.slice(2, 4), 16),
    b: parseInt(full.slice(4, 6), 16),
  };
}

function rgbToHex({ r, g, b }: RGB): string {
  const c = (n: number) =>
    clamp(Math.round(n), 0, 255).toString(16).padStart(2, "0");
  return `#${c(r)}${c(g)}${c(b)}`;
}

function rgbToHsv({ r, g, b }: RGB): HSV {
  const rn = r / 255;
  const gn = g / 255;
  const bn = b / 255;
  const max = Math.max(rn, gn, bn);
  const min = Math.min(rn, gn, bn);
  const d = max - min;
  let h = 0;
  if (d !== 0) {
    if (max === rn) h = ((gn - bn) / d) % 6;
    else if (max === gn) h = (bn - rn) / d + 2;
    else h = (rn - gn) / d + 4;
    h *= 60;
    if (h < 0) h += 360;
  }
  const s = max === 0 ? 0 : d / max;
  return { h, s, v: max };
}

function hsvToRgb({ h, s, v }: HSV): RGB {
  const c = v * s;
  const hh = ((h % 360) + 360) % 360;
  const x = c * (1 - Math.abs(((hh / 60) % 2) - 1));
  const m = v - c;
  let rp = 0;
  let gp = 0;
  let bp = 0;
  if (hh < 60) {
    rp = c;
    gp = x;
  } else if (hh < 120) {
    rp = x;
    gp = c;
  } else if (hh < 180) {
    gp = c;
    bp = x;
  } else if (hh < 240) {
    gp = x;
    bp = c;
  } else if (hh < 300) {
    rp = x;
    bp = c;
  } else {
    rp = c;
    bp = x;
  }
  return { r: (rp + m) * 255, g: (gp + m) * 255, b: (bp + m) * 255 };
}

function hexToHsv(hex: string): HSV {
  return rgbToHsv(hexToRgb(hex));
}

const HUE_GRADIENT =
  "linear-gradient(to right, #ff0000 0%, #ffff00 16.66%, #00ff00 33.33%, #00ffff 50%, #0000ff 66.66%, #ff00ff 83.33%, #ff0000 100%)";

export function ColorPicker() {
  const { accent, setAccent } = useAccent();
  const [hsv, setHsv] = useState<HSV>(() => hexToHsv(accent));
  const [hexInput, setHexInput] = useState<string>(accent);
  const hsvRef = useRef(hsv);

  const svRef = useRef<HTMLDivElement>(null);
  const hueRef = useRef<HTMLDivElement>(null);
  const draggingRef = useRef<"sv" | "hue" | null>(null);
  const localUpdateRef = useRef(false);

  useEffect(() => {
    hsvRef.current = hsv;
  }, [hsv]);

  useEffect(() => {
    if (localUpdateRef.current) {
      localUpdateRef.current = false;
      return;
    }
    setHsv(hexToHsv(accent));
    setHexInput(accent);
  }, [accent]);

  const applyHsv = useCallback(
    (next: HSV) => {
      hsvRef.current = next;
      setHsv(next);
      const hex = rgbToHex(hsvToRgb(next));
      setHexInput(hex);
      localUpdateRef.current = true;
      setAccent(hex);
    },
    [setAccent]
  );

  const updateFromSvEvent = useCallback(
    (clientX: number, clientY: number) => {
      const el = svRef.current;
      if (!el) return;
      const rect = el.getBoundingClientRect();
      if (rect.width === 0 || rect.height === 0) return;
      const s = clamp((clientX - rect.left) / rect.width, 0, 1);
      const v = clamp(1 - (clientY - rect.top) / rect.height, 0, 1);
      applyHsv({ ...hsvRef.current, s, v });
    },
    [applyHsv]
  );

  const updateFromHueEvent = useCallback(
    (clientX: number) => {
      const el = hueRef.current;
      if (!el) return;
      const rect = el.getBoundingClientRect();
      if (rect.width === 0) return;
      const h = clamp((clientX - rect.left) / rect.width, 0, 1) * 360;
      applyHsv({ ...hsvRef.current, h });
    },
    [applyHsv]
  );

  useEffect(() => {
    const onMove = (e: PointerEvent) => {
      if (draggingRef.current === "sv") updateFromSvEvent(e.clientX, e.clientY);
      else if (draggingRef.current === "hue") updateFromHueEvent(e.clientX);
    };
    const onUp = () => {
      draggingRef.current = null;
    };
    window.addEventListener("pointermove", onMove);
    window.addEventListener("pointerup", onUp);
    window.addEventListener("pointercancel", onUp);
    return () => {
      window.removeEventListener("pointermove", onMove);
      window.removeEventListener("pointerup", onUp);
      window.removeEventListener("pointercancel", onUp);
    };
  }, [updateFromSvEvent, updateFromHueEvent]);

  const handleSvDown = (e: ReactPointerEvent<HTMLDivElement>) => {
    e.preventDefault();
    draggingRef.current = "sv";
    updateFromSvEvent(e.clientX, e.clientY);
  };

  const handleHueDown = (e: ReactPointerEvent<HTMLDivElement>) => {
    e.preventDefault();
    draggingRef.current = "hue";
    updateFromHueEvent(e.clientX);
  };

  const handleHexChange = (raw: string) => {
    const value = raw.startsWith("#") ? raw : `#${raw}`;
    setHexInput(value);
    if (/^#[0-9a-fA-F]{6}$/.test(value)) {
      applyHsv(hexToHsv(value));
    }
  };

  const hueColor = useMemo(() => `hsl(${hsv.h}, 100%, 50%)`, [hsv.h]);
  const svBackground = useMemo(
    () =>
      `linear-gradient(to top, #000 0%, transparent 100%), linear-gradient(to right, #fff 0%, ${hueColor} 100%)`,
    [hueColor]
  );

  return (
    <div className="flex w-[200px] select-none flex-col gap-2 rounded-xl border border-white/[0.06] bg-white/[0.02] p-2.5 shadow-[0_20px_60px_rgba(0,0,0,0.5)] backdrop-blur-xl">
      <div
        ref={svRef}
        onPointerDown={handleSvDown}
        role="slider"
        aria-label="Saturation and brightness"
        aria-valuemin={0}
        aria-valuemax={100}
        aria-valuenow={Math.round(hsv.v * 100)}
        tabIndex={0}
        className="relative h-32 w-full cursor-crosshair touch-none rounded-lg"
        style={{ background: svBackground }}
      >
        <div
          className="pointer-events-none absolute h-3 w-3 -translate-x-1/2 -translate-y-1/2 rounded-full border-2 border-white shadow-[0_0_0_1px_rgba(0,0,0,0.6),0_0_8px_rgba(255,255,255,0.2)]"
          style={{ left: `${hsv.s * 100}%`, top: `${(1 - hsv.v) * 100}%` }}
        />
      </div>

      <div
        ref={hueRef}
        onPointerDown={handleHueDown}
        role="slider"
        aria-label="Hue"
        aria-valuemin={0}
        aria-valuemax={360}
        aria-valuenow={Math.round(hsv.h)}
        tabIndex={0}
        className="relative h-3 w-full cursor-pointer touch-none rounded-full"
        style={{ background: HUE_GRADIENT }}
      >
        <div
          className="pointer-events-none absolute top-1/2 h-4 w-1.5 -translate-x-1/2 -translate-y-1/2 rounded-sm border border-white shadow-[0_0_0_1px_rgba(0,0,0,0.6)]"
          style={{ left: `${(hsv.h / 360) * 100}%` }}
        />
      </div>

      <div className="flex items-center gap-2">
        <div
          className="h-7 w-7 shrink-0 rounded-md border border-white/[0.08]"
          style={{
            background: accent,
            boxShadow: `0 0 12px ${accent}40`,
          }}
          aria-hidden
        />
        <input
          type="text"
          spellCheck={false}
          value={hexInput}
          onChange={(e) => handleHexChange(e.target.value)}
          onBlur={() => {
            if (!/^#[0-9a-fA-F]{6}$/.test(hexInput)) setHexInput(accent);
          }}
          aria-label="Accent hex value"
          className="
            h-7 w-full rounded-md border border-white/[0.06]
            bg-white/[0.03] px-2
            text-[11px] font-mono uppercase tracking-wider text-white/80
            outline-none backdrop-blur-sm transition-all duration-300
            focus:border-[#e040ff]/40
          "
        />
      </div>
    </div>
  );
}
