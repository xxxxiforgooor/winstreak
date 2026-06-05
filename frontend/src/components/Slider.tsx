"use client";

interface SliderProps {
  label: string;
  value: number;
  min: number;
  max: number;
  step?: number;
  decimals?: number;
  unit?: string;
  onChange: (val: number) => void;
}

export function Slider({
  label,
  value,
  min,
  max,
  step = 1,
  decimals = 0,
  unit = "",
  onChange,
}: SliderProps) {
  const pct = ((value - min) / (max - min)) * 100;
  const display = `${value.toFixed(decimals)}${unit}`;

  return (
    <div className="border-b border-white/5 py-4 last:border-b-0">
      <span className="mb-3 block text-xs font-semibold uppercase tracking-wider text-[var(--label-muted)]">
        {label}
      </span>
      <div className="flex items-center gap-3">
        <div className="relative flex h-6 flex-1 items-center">
          <div className="pointer-events-none absolute inset-x-0 top-1/2 h-px -translate-y-1/2 rounded-full bg-white/10" />
          <div
            className="pointer-events-none absolute top-1/2 left-0 h-px -translate-y-1/2 rounded-full"
            style={{
              width: `${pct}%`,
              background: `linear-gradient(90deg, rgb(var(--dynamic-accent-rgb) / 0.35), var(--dynamic-accent))`,
              boxShadow: `0 0 10px rgb(var(--dynamic-accent-rgb) / 0.25)`,
            }}
          />
          <input
            type="range"
            className="ws-range relative z-10"
            min={min}
            max={max}
            step={step}
            value={value}
            onChange={(e) => onChange(parseFloat(e.target.value))}
          />
        </div>
        <span
          className="
            min-w-[3.5rem] shrink-0 rounded-md border border-white/10
            bg-[var(--bg-primary)]/60 px-2.5 py-1 text-center
            font-mono text-[11px] font-medium text-[var(--accent)]
          "
          style={{
            boxShadow: `inset 0 1px 0 rgb(255 255 255 / 0.04), 0 0 14px rgb(var(--dynamic-accent-rgb) / 0.15)`,
          }}
        >
          {display}
        </span>
      </div>
    </div>
  );
}
