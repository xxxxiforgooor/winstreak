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
    <header className="sticky top-0 z-40 border-b border-[var(--border-default)] bg-[var(--bg-primary)]">
      <nav className="flex h-14 items-center justify-end px-6">
        <div className="flex items-center gap-3">
          <button
            type="button"
            onClick={() => setTheme(isDark ? "light" : "dark")}
            aria-label={
              isDark ? "Switch to light mode" : "Switch to dark mode"
            }
            className="
              flex h-10 w-10 items-center justify-center rounded-md
              border border-[var(--border-default)]
              bg-[var(--bg-secondary)]
              text-[var(--text-primary)]
              transition-colors
              hover:bg-[var(--bg-elevated)]
            "
          >
            {mounted ? (
              isDark ? (
                <Sun className="h-4 w-4" strokeWidth={1.75} />
              ) : (
                <Moon className="h-4 w-4" strokeWidth={1.75} />
              )
            ) : (
              <span className="h-4 w-4" />
            )}
          </button>

          <div
            className="
              flex items-center gap-2.5 rounded-lg
              border border-[var(--border-default)]
              bg-[var(--bg-secondary)]
              px-3 py-1.5
            "
          >
            <div
              className="
                flex h-8 w-8 shrink-0 items-center justify-center
                rounded-full border border-[var(--border-default)]
                bg-[var(--bg-primary)]
                text-[var(--text-primary)]
              "
            >
              <User className="h-3.5 w-3.5" strokeWidth={1.75} />
            </div>
            <div className="flex flex-col leading-tight">
              <span className="text-[13px] font-semibold text-[var(--text-primary)]">
                User
              </span>
              <span className="text-[11px] font-medium text-[var(--accent)]">
                Rank: Customer
              </span>
              <span className="text-[10px] text-[var(--text-muted)]">
                Expiry: 29 days, 23 hours
              </span>
            </div>
          </div>
        </div>
      </nav>
    </header>
  );
}
