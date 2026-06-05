"use client";

import { VK_NAMES } from "@/lib/types";

interface KeybindButtonProps {
  label: string;
  value: number;
  onChange: (vk: number) => void;
}

export function KeybindButton({ label, value, onChange }: KeybindButtonProps) {
  const displayName = VK_NAMES[value] || (value ? `0x${value.toString(16).toUpperCase()}` : "None");

  return (
    <div className="border-b border-white/5 py-4 last:border-b-0">
      <span className="mb-2 block text-xs font-semibold uppercase tracking-wider text-[var(--label-muted)]">
        {label}
      </span>
      <select
        value={value}
        onChange={(e) => onChange(parseInt(e.target.value, 10))}
        className="
          h-9 w-full cursor-pointer rounded-lg border border-white/10
          bg-[var(--bg-primary)]/60 px-3 font-mono text-[12px]
          text-[var(--text-primary)] outline-none transition-all
          hover:border-white/20
          focus:border-[var(--accent)] focus:shadow-[0_0_0_1px_rgb(var(--dynamic-accent-rgb)/0.4),0_0_16px_rgb(var(--dynamic-accent-rgb)/0.15)]
        "
      >
        <option value={0}>None</option>
        {Object.entries(VK_NAMES)
          .filter(([k]) => parseInt(k) !== 0)
          .map(([vk, name]) => (
            <option key={vk} value={vk}>
              {name}
            </option>
          ))}
      </select>
      <p className="mt-1.5 text-right font-mono text-[10px] text-[var(--text-muted)]">
        {displayName}
      </p>
    </div>
  );
}
