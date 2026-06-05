"use client";

import { useState, useCallback } from "react";
import { Dashboard } from "@/components/Dashboard";
import { useSession } from "@/components/SessionProvider";
import {
  CPP_REQUIRED_MESSAGE,
  probeWebSocketConnection,
  WebSocketConnectionError,
} from "@/lib/websocket";

const WS_URL = process.env.NEXT_PUBLIC_WS_URL || "wss://api.winstreak.dev";

export default function PanelPage() {
  const { isAuthenticated, setAuthenticated } = useSession();
  const [apiKey, setApiKey] = useState("");
  const [error, setError] = useState("");
  const [loading, setLoading] = useState(false);

  const handleLogin = useCallback(async () => {
    if (!apiKey.trim()) {
      setError("Enter an API key");
      return;
    }
    setLoading(true);
    setError("");

    try {
      await probeWebSocketConnection(WS_URL, apiKey.trim());
      setAuthenticated(true);
    } catch (err) {
      if (err instanceof WebSocketConnectionError && err.code === "cpp_required") {
        setError(CPP_REQUIRED_MESSAGE);
      } else if (err instanceof Error) {
        setError(err.message);
      } else {
        setError("Connection failed");
      }
    } finally {
      setLoading(false);
    }
  }, [apiKey, setAuthenticated]);

  if (isAuthenticated) {
    return (
      <Dashboard
        apiKey={apiKey.trim()}
        wsUrl={WS_URL}
        onSessionLost={() => {
          setAuthenticated(false);
          setError(CPP_REQUIRED_MESSAGE);
        }}
      />
    );
  }

  return (
    <div className="flex w-full min-w-0 flex-1 items-center justify-center overflow-x-hidden px-3 py-6 sm:px-4">
      <div className="w-full min-w-0 max-w-sm">
        {/* Logo */}
        <div className="mb-8 text-center md:mb-14">
          <h1 className="text-3xl font-black tracking-tight">
            <span className="bg-gradient-to-r from-red-500 to-red-700 bg-clip-text text-transparent">
              WIN
            </span>
            <span className="bg-gradient-to-b from-white to-neutral-500 bg-clip-text text-transparent">
              STREAK
            </span>
          </h1>
          <p className="mt-3 text-[10px] font-bold uppercase tracking-[0.35em] text-white/30">
            Remote Configuration
          </p>
        </div>

        {/* Login Card — glassmorphism */}
        <div className="relative overflow-hidden rounded-2xl border border-white/[0.05] bg-white/[0.02] p-4 shadow-[0_30px_80px_rgba(0,0,0,0.5)] backdrop-blur-xl sm:p-6 md:p-7">
          {/* subtle glow inside card */}
          <div className="pointer-events-none absolute -right-8 -top-8 h-32 w-32 rounded-full bg-red-600/[0.06] blur-[50px]" />

          <div className="relative">
            <label className="mb-3 block text-[11px] font-bold uppercase tracking-[0.2em] text-white/40">
              License Key
            </label>
            <input
              type="password"
              value={apiKey}
              onChange={(e) => {
                setApiKey(e.target.value);
                setError("");
              }}
              onKeyDown={(e) => e.key === "Enter" && handleLogin()}
              placeholder="Enter your key..."
              className="
                w-full h-11 px-4 rounded-lg text-base
                bg-white/[0.03] border border-white/[0.06]
                text-white placeholder:text-white/20
                outline-none backdrop-blur-sm
                transition-all duration-500
                focus:border-red-500/40 focus:shadow-[0_0_20px_rgba(220,38,38,0.1)]
              "
            />

            {error && (
              <p className="mt-3 text-[12px] font-medium text-red-400">{error}</p>
            )}

            <button
              onClick={handleLogin}
              disabled={loading}
              className="
                group relative mt-6 h-11 w-full overflow-hidden rounded-xl
                bg-gradient-to-b from-red-600 to-red-800
                text-[13px] font-black uppercase tracking-[0.15em] text-white
                shadow-[inset_0_1px_1px_rgba(255,255,255,0.15),0_0_30px_rgba(220,38,38,0.25)]
                transition-all duration-500
                hover:shadow-[inset_0_1px_1px_rgba(255,255,255,0.25),0_0_50px_rgba(220,38,38,0.4)]
                disabled:cursor-not-allowed disabled:opacity-40
              "
            >
              <span className="pointer-events-none absolute inset-0 bg-gradient-to-t from-transparent via-white/5 to-white/10 opacity-0 transition-opacity duration-500 group-hover:opacity-100" />
              <span className="relative">
                {loading ? (
                  <span className="inline-flex items-center gap-2">
                    <span className="h-3 w-3 rounded-full border-2 border-white border-t-transparent animate-spin" />
                    Connecting
                  </span>
                ) : (
                  "Authenticate"
                )}
              </span>
            </button>
          </div>
        </div>

        <p className="mt-6 text-center text-[10px] font-medium uppercase tracking-[0.15em] text-white/20 sm:mt-8 sm:tracking-[0.2em]">
          discord.gg/winstreak
        </p>
      </div>
    </div>
  );
}
