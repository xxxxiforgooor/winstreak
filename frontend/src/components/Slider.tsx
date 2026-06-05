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
    <div className="min-w-0 border-b border-white/[0.04] py-3 last:border-b-0 sm:py-4">
      <span className="mb-2 block break-words text-[11px] font-semibold uppercase tracking-[0.12em] text-white/40 sm:mb-3 sm:tracking-[0.15em]">
        {label}
      </span>
      <div className="flex min-w-0 items-center gap-2 sm:gap-3">
        <div className="relative flex h-6 min-w-0 flex-1 items-center">
          {/* track bg */}
          <div className="pointer-events-none absolute inset-x-0 top-1/2 h-[3px] -translate-y-1/2 rounded-full bg-white/[0.06]" />
          {/* filled track */}
          <div
            className="pointer-events-none absolute top-1/2 left-0 h-[3px] -translate-y-1/2 rounded-full"
            style={{
              width: `${pct}%`,
              background: "linear-gradient(90deg, rgba(220,38,38,0.3), #dc2626)",
              boxShadow: "0 0 12px rgba(220,38,38,0.25)",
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
        {/* value readout */}
        <span className="min-w-[2.75rem] shrink-0 rounded-lg border border-white/[0.06] bg-white/[0.02] px-2 py-1 text-center font-mono text-[10px] font-medium text-red-400 backdrop-blur-sm shadow-[0_0_14px_rgba(220,38,38,0.1)] sm:min-w-[3.5rem] sm:px-2.5 sm:text-[11px]">
          {display}
        </span>
      </div>
    </div>
  );
}
