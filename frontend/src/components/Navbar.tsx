"use client";

import { useEffect, useState } from "react";
import { usePathname } from "next/navigation";
import { useTheme } from "next-themes";
import { Moon, Sun, User } from "lucide-react";
import { useSession } from "./SessionProvider";

export function Navbar() {
  const pathname = usePathname();
  const { isAuthenticated } = useSession();
  const { theme, setTheme, resolvedTheme } = useTheme();
  const [mounted, setMounted] = useState(false);

  useEffect(() => setMounted(true), []);

  if (pathname === "/panel" && !isAuthenticated) {
    return null;
  }

  const isDark = mounted ? (resolvedTheme ?? theme) === "dark" : true;

  return (
    <header className="sticky top-0 z-40 border-b border-white/[0.04] bg-[#050505]/60 backdrop-blur-2xl">
      <nav className="flex h-14 items-center justify-end px-6">
        <div className="flex items-center gap-3">
          <button
            type="button"
            onClick={() => setTheme(isDark ? "light" : "dark")}
            aria-label={
              isDark ? "Switch to light mode" : "Switch to dark mode"
            }
            className="
              flex h-9 w-9 items-center justify-center rounded-lg
              border border-white/[0.06] bg-white/[0.02]
              text-white/60 backdrop-blur-sm
              transition-all duration-500
              hover:border-white/10 hover:text-white hover:shadow-[0_0_16px_rgba(220,38,38,0.08)]
            "
          >
            {mounted ? (
              isDark ? (
                <Sun className="h-3.5 w-3.5" strokeWidth={1.75} />
              ) : (
                <Moon className="h-3.5 w-3.5" strokeWidth={1.75} />
              )
            ) : (
              <span className="h-3.5 w-3.5" />
            )}
          </button>

          <div className="flex items-center gap-2.5 rounded-xl border border-white/[0.06] bg-white/[0.02] px-3 py-1.5 backdrop-blur-sm">
            <div className="flex h-8 w-8 shrink-0 items-center justify-center rounded-full border border-white/[0.06] bg-white/[0.03] text-white/60">
              <User className="h-3.5 w-3.5" strokeWidth={1.75} />
            </div>
            <div className="flex flex-col leading-tight">
              <span className="text-[13px] font-bold bg-gradient-to-b from-white to-neutral-400 bg-clip-text text-transparent">
                User
              </span>
              <span className="text-[11px] font-semibold text-red-500">
                Rank: Customer
              </span>
              <span className="text-[10px] text-white/30">
                Expiry: 29 days, 23 hours
              </span>
            </div>
          </div>
        </div>
      </nav>
    </header>
  );
}
