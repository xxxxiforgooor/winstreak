"use client";

import { useState, useCallback } from "react";
import { Dashboard } from "@/components/Dashboard";
import { useSession } from "@/components/SessionProvider";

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
      const ws = new WebSocket(`${WS_URL}?apiKey=${encodeURIComponent(apiKey.trim())}&role=web`);

      await new Promise<void>((resolve, reject) => {
        const timeout = setTimeout(() => {
          ws.close();
          reject(new Error("Connection timed out"));
        }, 5000);

        ws.onopen = () => {
          clearTimeout(timeout);
          ws.close();
          resolve();
        };
        ws.onerror = () => {
          clearTimeout(timeout);
          reject(new Error("Invalid API key or server unreachable"));
        };
      });

      setAuthenticated(true);
    } catch (err) {
      setError(err instanceof Error ? err.message : "Connection failed");
    } finally {
      setLoading(false);
    }
  }, [apiKey, setAuthenticated]);

  if (isAuthenticated) {
    return <Dashboard apiKey={apiKey.trim()} wsUrl={WS_URL} />;
  }

  return (
    <div className="flex-1 flex items-center justify-center px-4">
      <div className="w-full max-w-sm">
        {/* Logo */}
        <div className="text-center mb-12">
          <h1 className="bg-gradient-to-r from-[var(--accent)] to-[var(--text-primary)] bg-clip-text text-2xl font-bold tracking-[0.25em] text-transparent">
            WINSTREAK
          </h1>
          <p className="mt-2 text-[11px] font-medium uppercase tracking-[0.3em] text-[var(--label-muted)]">
            Remote Configuration
          </p>
        </div>

        {/* Login Card */}
        <div className="rounded-xl border border-white/5 bg-[var(--bg-card)]/90 p-6 shadow-[0_8px_40px_rgb(0_0_0/0.35),0_0_60px_rgb(var(--dynamic-accent-rgb)/0.04)] backdrop-blur-sm">
          <label className="mb-3 block text-xs font-semibold uppercase tracking-wider text-[var(--label-muted)]">
            API Key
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
              w-full h-11 px-4 rounded-lg text-sm
              bg-[var(--bg-primary)] border border-[var(--border-subtle)]
              text-[var(--text-primary)] placeholder:text-[var(--text-muted)]
              outline-none
              focus:border-[var(--accent)] focus:shadow-[0_0_0_1px_var(--accent-dim)]
              transition-all
            "
          />

          {error && (
            <p className="text-[12px] text-[var(--danger)] mt-3">{error}</p>
          )}

          <button
            onClick={handleLogin}
            disabled={loading}
            className="
              mt-5 h-10 w-full rounded-lg text-[13px] font-semibold uppercase tracking-wider
              bg-[var(--accent)] text-[var(--bg-primary)]
              transition-all duration-300
              hover:shadow-[0_0_28px_rgb(var(--dynamic-accent-rgb)/0.45)]
              disabled:cursor-not-allowed disabled:opacity-40
            "
            style={{ boxShadow: "0 0 20px rgb(var(--dynamic-accent-rgb) / 0.2)" }}
          >
            {loading ? (
              <span className="inline-flex items-center gap-2">
                <span className="w-3 h-3 border-2 border-[var(--bg-primary)] border-t-transparent rounded-full animate-spin" />
                Connecting
              </span>
            ) : (
              "Authenticate"
            )}
          </button>
        </div>

        <p className="text-[10px] text-[var(--text-muted)] text-center mt-6 tracking-wide">
          Secure WebSocket relay
        </p>
      </div>
    </div>
  );
}
