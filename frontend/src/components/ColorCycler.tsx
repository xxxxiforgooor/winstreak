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
    <div className="border-b border-white/5 py-4 last:border-b-0">
      <span className="mb-3 block text-xs font-semibold uppercase tracking-wider text-[var(--label-muted)]">
        Fresnel Color
      </span>
      <div className="flex flex-wrap items-center gap-2">
        {CYCLE.map((color) => (
          <button
            key={color}
            type="button"
            onClick={() => onChange(color)}
            className={`
              flex items-center gap-2 rounded-lg border px-3 py-2 text-[12px] font-mono transition-all
              ${value === color
                ? "border-white/15 bg-[var(--bg-elevated)] shadow-[0_0_16px_rgb(var(--dynamic-accent-rgb)/0.08)]"
                : "border-transparent bg-transparent opacity-40 hover:border-white/10 hover:opacity-70"
              }
            `}
          >
            <span
              className="h-2.5 w-2.5 rounded-full"
              style={{
                backgroundColor: COLOR_MAP[color].hex,
                boxShadow:
                  value === color
                    ? `0 0 10px ${COLOR_MAP[color].hex}80`
                    : "none",
              }}
            />
            <span
              style={{
                color: value === color ? COLOR_MAP[color].hex : "var(--text-muted)",
              }}
            >
              {COLOR_MAP[color].label}
            </span>
          </button>
        ))}
      </div>
    </div>
  );
}
