"use client";

import { usePathname } from "next/navigation";
import { User } from "lucide-react";
import { useSession } from "./SessionProvider";

export function Navbar() {
  const pathname = usePathname();
  const { isAuthenticated, expiry } = useSession();

  if (pathname === "/panel" && !isAuthenticated) {
    return null;
  }

  return (
    <header className="sticky top-0 z-40 w-full overflow-x-hidden border-b border-white/[0.04] bg-[#050505]/60 backdrop-blur-2xl">
      <nav className="flex min-h-14 w-full items-center justify-center px-3 py-2 sm:justify-end sm:px-4 md:px-6">
        <div className="flex min-w-0 max-w-full items-center gap-2 rounded-xl border border-white/[0.06] bg-white/[0.02] px-2.5 py-1.5 backdrop-blur-sm sm:gap-2.5 sm:px-3">
          <div className="flex h-8 w-8 shrink-0 items-center justify-center rounded-full border border-white/[0.06] bg-white/[0.03] text-white/60">
            <User className="h-3.5 w-3.5" strokeWidth={1.75} />
          </div>
          <div className="min-w-0 flex flex-col leading-tight">
            <span className="truncate text-[13px] font-bold bg-gradient-to-b from-white to-neutral-400 bg-clip-text text-transparent">
              User
            </span>
            <span className="truncate text-[11px] font-semibold text-[#c084fc]">
              Rank: Customer
            </span>
            <span className="truncate text-[10px] text-white/30">
              Expiry: {expiry ?? "—"}
            </span>
          </div>
        </div>
      </nav>
    </header>
  );
}
