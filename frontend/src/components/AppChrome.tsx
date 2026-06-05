"use client";

import { usePathname } from "next/navigation";
import { Navbar } from "./Navbar";
import { ColorPicker } from "./ColorPicker";
import { useSession } from "./SessionProvider";

export function AppChrome({ children }: { children: React.ReactNode }) {
  const pathname = usePathname();
  const { isAuthenticated } = useSession();

  // Login and dashboard share `/panel`; hide chrome until authenticated
  const showChrome = isAuthenticated && pathname === "/panel";

  return (
    <>
      {showChrome && <Navbar />}
      <main className="flex flex-1 flex-col min-h-0">{children}</main>
      {showChrome && (
        <div className="fixed bottom-6 right-6 z-50 flex flex-col items-end gap-1.5">
          <span className="text-[10px] font-medium uppercase tracking-[0.2em] text-[var(--text-muted)]">
            Accent Color
          </span>
          <ColorPicker />
        </div>
      )}
    </>
  );
}
