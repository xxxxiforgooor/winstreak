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
    <div className="min-w-0 border-b border-white/[0.04] py-3 last:border-b-0 sm:py-4">
      <span className="mb-2 block text-[11px] font-semibold uppercase tracking-[0.15em] text-white/40">
        {label}
      </span>
      <select
        value={value}
        onChange={(e) => onChange(parseInt(e.target.value, 10))}
        className="
          h-9 w-full cursor-pointer rounded-lg border border-white/[0.06]
          bg-white/[0.02] px-3 font-mono text-[12px] text-white/80
          outline-none backdrop-blur-sm transition-all duration-300
          hover:border-white/10
          focus:border-[#e040ff]/40 focus:shadow-[0_0_16px_rgba(145,81,253,0.12)]
        "
      >
        <option value={0} className="bg-[#0a0a0a]">None</option>
        {Object.entries(VK_NAMES)
          .filter(([k]) => parseInt(k) !== 0)
          .map(([vk, name]) => (
            <option key={vk} value={vk} className="bg-[#0a0a0a]">
              {name}
            </option>
          ))}
      </select>
      <p className="mt-1.5 text-right font-mono text-[10px] text-white/25">
        {displayName}
      </p>
    </div>
  );
}
