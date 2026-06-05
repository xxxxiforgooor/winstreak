"use client";

interface ToggleProps {
  label: string;
  checked: boolean;
  onChange: (val: boolean) => void;
}

export function Toggle({ label, checked, onChange }: ToggleProps) {
  return (
    <label className="group flex cursor-pointer items-center justify-between border-b border-white/[0.04] py-4 last:border-b-0">
      <span className="text-[11px] font-semibold uppercase tracking-[0.15em] text-white/40 transition-colors duration-300 group-hover:text-white/70">
        {label}
      </span>
      <button
        type="button"
        role="switch"
        aria-checked={checked}
        onClick={() => onChange(!checked)}
        className={`
          relative h-[22px] w-11 rounded-full outline-none ring-0
          transition-all duration-500 ease-out
          focus:outline-none focus:ring-0 focus-visible:outline-none
          ${checked
            ? "bg-gradient-to-r from-red-700 to-red-500 shadow-[0_0_12px_rgba(220,38,38,0.4),0_0_24px_rgba(220,38,38,0.15)]"
            : "border border-white/[0.08] bg-white/[0.03]"
          }
        `}
      >
        <span
          className={`
            absolute top-[3px] h-4 w-4 rounded-full transition-all duration-500 ease-out
            ${checked
              ? "left-[21px] bg-white shadow-[0_0_6px_rgba(255,255,255,0.3)]"
              : "left-[3px] bg-white/30"
            }
          `}
        />
      </button>
    </label>
  );
}
