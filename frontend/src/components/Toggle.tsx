"use client";

interface ToggleProps {
  label: string;
  checked: boolean;
  onChange: (val: boolean) => void;
}

export function Toggle({ label, checked, onChange }: ToggleProps) {
  return (
    <label className="group flex cursor-pointer items-center justify-between border-b border-white/5 py-4 last:border-b-0">
      <span className="text-xs font-semibold uppercase tracking-wider text-[var(--label-muted)] transition-colors group-hover:text-[var(--text-secondary)]">
        {label}
      </span>
      <button
        type="button"
        role="switch"
        aria-checked={checked}
        onClick={() => onChange(!checked)}
        className={`
          relative h-[22px] w-11 rounded-full transition-all duration-300 ease-out
          ${checked
            ? "bg-[var(--accent)] shadow-[var(--accent-neon)]"
            : "border border-white/10 bg-white/5"
          }
        `}
        style={
          checked
            ? {
                boxShadow:
                  "var(--accent-neon), 0 0 20px rgb(var(--dynamic-accent-rgb) / 0.35)",
              }
            : undefined
        }
      >
        <span
          className={`
            absolute top-[3px] h-4 w-4 rounded-full transition-all duration-300 ease-out
            ${checked
              ? "left-[21px] bg-[var(--bg-primary)] shadow-[0_0_6px_rgb(0_0_0/0.4)]"
              : "left-[3px] bg-[var(--text-muted)]"
            }
          `}
        />
      </button>
    </label>
  );
}
