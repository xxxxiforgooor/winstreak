"use client";

interface ToggleProps {
  label: string;
  checked: boolean;
  onChange: (val: boolean) => void;
}

export function Toggle({ label, checked, onChange }: ToggleProps) {
  return (
    <label className="group flex min-w-0 cursor-pointer flex-col gap-2.5 border-b border-white/[0.04] py-3 last:border-b-0 sm:flex-row sm:items-center sm:justify-between sm:gap-4 sm:py-4">
      <span className="min-w-0 break-words text-[11px] font-semibold uppercase tracking-[0.12em] text-white/40 transition-colors duration-300 group-hover:text-white/70 sm:flex-1 sm:tracking-[0.15em]">
        {label}
      </span>
      <button
        type="button"
        role="switch"
        aria-checked={checked}
        onClick={(e) => {
          onChange(!checked);
          e.currentTarget.blur();
        }}
        style={{ WebkitTapHighlightColor: "transparent" }}
        className={`
          relative h-[22px] w-11 shrink-0 self-end rounded-full sm:self-auto
          !outline-none !ring-0 !ring-transparent !border-transparent
          focus:!ring-0 focus:!outline-none focus-visible:!ring-0 focus-visible:!outline-none
          active:!outline-none active:!ring-0
          transition-all duration-500 ease-out
          ${checked
            ? "bg-gradient-to-r from-[#6366f1] to-[#e040ff] shadow-[0_0_12px_rgba(145,81,253,0.4),0_0_24px_rgba(145,81,253,0.15)]"
            : "bg-white/[0.03]"
          }
        `}
      >
        <span
          className={`
            pointer-events-none absolute top-[3px] h-4 w-4 rounded-full transition-all duration-500 ease-out
            ${checked
              ? "left-[21px] bg-neutral-100 shadow-[0_0_6px_rgba(145,81,253,0.35)]"
              : "left-[3px] bg-neutral-500/50"
            }
          `}
        />
      </button>
    </label>
  );
}
