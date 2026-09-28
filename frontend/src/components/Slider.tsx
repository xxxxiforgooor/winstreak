"use client";

interface SliderProps {
  label: string;
  value: number;
  min?: number;
  max?: number;
  step?: number;
  decimals?: number;
  unit?: string;
  steps?: number[];
  formatLabel?: (val: number) => string;
  onChange: (val: number) => void;
}

function valueToStepIndex(steps: number[], value: number): number {
  const exact = steps.indexOf(value);
  if (exact !== -1) return exact;

  let nearest = 0;
  let minDist = Math.abs(steps[0] - value);
  for (let i = 1; i < steps.length; i++) {
    const dist = Math.abs(steps[i] - value);
    if (dist < minDist) {
      minDist = dist;
      nearest = i;
    }
  }
  return nearest;
}

export function Slider({
  label,
  value,
  min = 0,
  max = 100,
  step = 1,
  decimals = 0,
  unit = "",
  steps,
  formatLabel,
  onChange,
}: SliderProps) {
  const isDiscrete = steps !== undefined && steps.length > 0;
  const stepIndex = isDiscrete ? valueToStepIndex(steps, value) : 0;

  const rangeMin = isDiscrete ? 0 : min;
  const rangeMax = isDiscrete ? steps.length - 1 : max;
  const rangeValue = isDiscrete ? stepIndex : value;
  const rangeStep = isDiscrete ? 1 : step;

  const pct = isDiscrete
    ? (stepIndex / (steps.length - 1)) * 100
    : ((value - min) / (max - min)) * 100;

  const display = formatLabel
    ? formatLabel(isDiscrete ? steps[stepIndex] : value)
    : `${value.toFixed(decimals)}${unit}`;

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
              background: "linear-gradient(90deg, rgba(224,64,255,0.35), #5555ff)",
              boxShadow: "0 0 12px rgba(145,81,253,0.25)",
            }}
          />
          <input
            type="range"
            className="ws-range relative z-10"
            min={rangeMin}
            max={rangeMax}
            step={rangeStep}
            value={rangeValue}
            onChange={(e) => {
              const raw = parseFloat(e.target.value);
              onChange(isDiscrete ? steps[raw] : raw);
            }}
          />
        </div>
        {/* value readout */}
        <span
          className={`shrink-0 rounded-lg border border-white/[0.06] bg-white/[0.02] px-2 py-1 text-center font-mono text-[10px] font-medium text-[#c084fc] backdrop-blur-sm shadow-[0_0_14px_rgba(145,81,253,0.1)] sm:px-2.5 sm:text-[11px] ${
            formatLabel ? "min-w-[3.25rem] sm:min-w-[3.75rem]" : "min-w-[2.75rem] sm:min-w-[3.5rem]"
          }`}
        >
          {display}
        </span>
      </div>
    </div>
  );
}
