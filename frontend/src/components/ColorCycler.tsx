"use client";

import { OutlineColor } from "@/lib/types";

const COLOR_MAP: Record<OutlineColor, { label: string; hex: string }> = {
  purple: { label: "Purple", hex: "#8750f0" },
  red: { label: "Red", hex: "#eb0028" },
  yellow: { label: "Yellow", hex: "#dcfa00" },
};

const CYCLE: OutlineColor[] = ["purple", "red", "yellow"];

interface ColorCyclerProps {
  value: OutlineColor;
  onChange: (val: OutlineColor) => void;
}

export function ColorCycler({ value, onChange }: ColorCyclerProps) {
  return (
    <div className="min-w-0 border-b border-white/[0.04] py-3 last:border-b-0 sm:py-4">
      <span className="mb-3 block text-[11px] font-semibold uppercase tracking-[0.15em] text-white/40">
        Fresnel Color
      </span>
      <div className="flex min-w-0 flex-wrap items-center gap-2">
        {CYCLE.map((color) => {
          const active = value === color;
          return (
            <button
              key={color}
              type="button"
              onClick={() => onChange(color)}
              className={`
                flex items-center gap-2 rounded-lg border px-3.5 py-2 font-mono text-[12px] transition-all duration-500
                ${active
                  ? "border-white/[0.08] bg-white/[0.04] shadow-[0_0_20px_rgba(145,81,253,0.06)] backdrop-blur-sm"
                  : "border-transparent bg-transparent opacity-35 hover:border-white/[0.05] hover:opacity-60"
                }
              `}
            >
              <span
                className="h-2.5 w-2.5 rounded-full transition-shadow duration-500"
                style={{
                  backgroundColor: COLOR_MAP[color].hex,
                  boxShadow: active
                    ? `0 0 10px ${COLOR_MAP[color].hex}80, 0 0 20px ${COLOR_MAP[color].hex}30`
                    : "none",
                }}
              />
              <span
                className="transition-colors duration-300"
                style={{
                  color: active ? COLOR_MAP[color].hex : "rgba(255,255,255,0.4)",
                }}
              >
                {COLOR_MAP[color].label}
              </span>
            </button>
          );
        })}
      </div>
    </div>
  );
}
