"use client";

import { usePathname } from "next/navigation";
import { Navbar } from "./Navbar";
import { useSession } from "./SessionProvider";

const GRID_BG =
  "bg-[linear-gradient(to_right,#80808012_1px,transparent_1px),linear-gradient(to_bottom,#80808012_1px,transparent_1px)] bg-[size:24px_24px]";

export function AppChrome({ children }: { children: React.ReactNode }) {
  const pathname = usePathname();
  const { isAuthenticated } = useSession();

  const isPanel = pathname === "/panel";
  const showChrome = isAuthenticated && isPanel;

  return (
    <>
      {showChrome && <Navbar />}

      {isPanel ? (
        <main className="relative flex min-h-0 w-full min-w-0 flex-1 flex-col overflow-x-hidden bg-[#050505]">
          {/* atmospheric layers — same as landing page */}
          <div className="pointer-events-none fixed inset-0 z-0 overflow-hidden">
            <div className={`absolute inset-0 ${GRID_BG}`} />
            <div className="absolute -right-40 -top-40 h-[700px] w-[700px] rounded-full bg-[#6366f1]/[0.07] blur-[140px]" />
            <div className="absolute -bottom-60 -left-40 h-[600px] w-[600px] rounded-full bg-[#4338ca]/[0.06] blur-[120px]" />
            <div className="absolute left-1/2 top-1/3 h-[400px] w-[400px] -translate-x-1/2 rounded-full bg-[#9151fd]/[0.04] blur-[100px]" />
            {/* grain */}
            <div
              className="absolute inset-0 opacity-[0.035]"
              style={{
                backgroundImage:
                  "url(\"data:image/svg+xml,%3Csvg viewBox='0 0 256 256' xmlns='http://www.w3.org/2000/svg'%3E%3Cfilter id='n'%3E%3CfeTurbulence type='fractalNoise' baseFrequency='0.9' numOctaves='4' stitchTiles='stitch'/%3E%3C/filter%3E%3Crect width='100%25' height='100%25' filter='url(%23n)'/%3E%3C/svg%3E\")",
                backgroundRepeat: "repeat",
                backgroundSize: "128px 128px",
              }}
            />
          </div>

          <div className="relative z-10 flex min-h-0 w-full min-w-0 flex-1 flex-col overflow-x-hidden">
            {children}
          </div>
        </main>
      ) : (
        <main className="flex flex-1 flex-col min-h-0">{children}</main>
      )}
    </>
  );
}
