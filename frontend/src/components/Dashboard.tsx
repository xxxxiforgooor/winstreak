"use client";

import { useState } from "react";
import { useConfigSync } from "@/hooks/useConfigSync";
import { Toggle } from "./Toggle";
import { Slider } from "./Slider";
import { KeybindButton } from "./KeybindButton";
import { ColorCycler } from "./ColorCycler";

interface DashboardProps {
  apiKey: string;
  wsUrl: string;
  onSessionLost?: () => void;
}

type Tab = "aim" | "trigger" | "settings";

const PANEL_CLASS =
  "relative overflow-hidden rounded-xl border border-white/5 bg-[var(--bg-card)]/90 p-6 shadow-[0_8px_40px_rgb(0_0_0/0.45),0_0_80px_rgb(var(--dynamic-accent-rgb)/0.04)] backdrop-blur-sm";

export function Dashboard({ apiKey, wsUrl, onSessionLost }: DashboardProps) {
  const {
    config,
    connected,
    cppOnline,
    updateAimbot,
    updateTrigger,
    updateSettings,
    sliderOpts,
  } = useConfigSync(apiKey, wsUrl, onSessionLost);

  const [tab, setTab] = useState<Tab>("aim");

  const tabs: { id: Tab; label: string }[] = [
    { id: "aim", label: "Aim" },
    { id: "trigger", label: "Trigger" },
    { id: "settings", label: "Settings" },
  ];

  return (
    <div className="mx-auto flex w-full max-w-lg flex-1 flex-col px-4 py-6">
      <div className="mb-6 flex items-center justify-between">
        <h1 className="bg-gradient-to-r from-[var(--accent)] to-[var(--text-primary)] bg-clip-text text-lg font-bold tracking-[0.2em] text-transparent">
          WINSTREAK
        </h1>
        <div className="flex items-center gap-4">
          <StatusDot active={cppOnline} label="Client" />
          <StatusDot active={connected} label="Relay" />
        </div>
      </div>

      <div className="mb-5 flex gap-0 border-b border-white/5">
        {tabs.map((t) => {
          const active = tab === t.id;
          return (
            <button
              key={t.id}
              type="button"
              onClick={() => setTab(t.id)}
              className={`
                relative flex-1 pb-3 text-xs font-semibold uppercase tracking-widest transition-all duration-300
                ${active
                  ? "text-[var(--text-primary)]"
                  : "text-[var(--text-muted)] hover:text-[var(--text-secondary)]"
                }
              `}
              style={
                active
                  ? {
                      borderBottom: "2px solid var(--dynamic-accent)",
                      boxShadow: `0 6px 16px -4px rgb(var(--dynamic-accent-rgb) / 0.45)`,
                    }
                  : { borderBottom: "2px solid transparent" }
              }
            >
              {t.label}
            </button>
          );
        })}
      </div>

      <div className={PANEL_CLASS}>
        <div
          className="pointer-events-none absolute inset-0 rounded-xl opacity-40"
          style={{
            background:
              "radial-gradient(ellipse 80% 50% at 50% -20%, rgb(var(--dynamic-accent-rgb) / 0.12), transparent 70%)",
          }}
          aria-hidden
        />

        <div className="relative">
          {tab === "aim" && (
            <div>
              <Toggle
                label="Aimbot"
                checked={config.aimbot.state}
                onChange={(v) => updateAimbot("state", v)}
              />
              <Slider
                label="Horizontal FOV"
                value={config.aimbot.fov_x}
                min={10}
                max={150}
                onChange={(v) => updateAimbot("fov_x", v, sliderOpts)}
              />
              <Slider
                label="Vertical FOV"
                value={config.aimbot.fov_y}
                min={10}
                max={150}
                onChange={(v) => updateAimbot("fov_y", v, sliderOpts)}
              />
              <Slider
                label="Aim Speed"
                value={config.aimbot.speed}
                min={0.1}
                max={1.0}
                step={0.01}
                decimals={2}
                onChange={(v) => updateAimbot("speed", v, sliderOpts)}
              />
              <Slider
                label="Bone Offset"
                value={config.aimbot.offset_y}
                min={-7}
                max={0}
                onChange={(v) => updateAimbot("offset_y", v, sliderOpts)}
              />
              <div className="grid grid-cols-2 gap-x-3">
                <KeybindButton
                  label="Key 1"
                  value={config.aimbot.key_1}
                  onChange={(v) => updateAimbot("key_1", v)}
                />
                <KeybindButton
                  label="Key 2"
                  value={config.aimbot.key_2}
                  onChange={(v) => updateAimbot("key_2", v)}
                />
              </div>
              <Toggle
                label={config.aimbot.toggle ? "Mode: Toggle" : "Mode: Hold"}
                checked={config.aimbot.toggle}
                onChange={(v) => updateAimbot("toggle", v)}
              />
            </div>
          )}

          {tab === "trigger" && (
            <div>
              <Toggle
                label="Triggerbot"
                checked={config.triggerbot.state}
                onChange={(v) => updateTrigger("state", v)}
              />
              <Slider
                label="Horizontal FOV"
                value={config.triggerbot.fov_x}
                min={10}
                max={150}
                onChange={(v) => updateTrigger("fov_x", v, sliderOpts)}
              />
              <Slider
                label="Vertical FOV"
                value={config.triggerbot.fov_y}
                min={10}
                max={150}
                onChange={(v) => updateTrigger("fov_y", v, sliderOpts)}
              />
              <Slider
                label="Shoot Delay"
                value={config.triggerbot.shootdelay}
                min={0}
                max={5}
                unit=" ms"
                onChange={(v) => updateTrigger("shootdelay", v, sliderOpts)}
              />
              <Slider
                label="Delay Between Shots"
                value={config.triggerbot.delaybetweenshots}
                min={0}
                max={750}
                unit=" ms"
                onChange={(v) =>
                  updateTrigger("delaybetweenshots", v, sliderOpts)
                }
              />
              <KeybindButton
                label="Key"
                value={config.triggerbot.key}
                onChange={(v) => updateTrigger("key", v)}
              />
              <Toggle
                label={config.triggerbot.toggle ? "Mode: Toggle" : "Mode: Hold"}
                checked={config.triggerbot.toggle}
                onChange={(v) => updateTrigger("toggle", v)}
              />
            </div>
          )}

          {tab === "settings" && (
            <div>
              <ColorCycler
                value={config.settings.outlinecolor}
                onChange={(v) => updateSettings("outlinecolor", v)}
              />
              <Toggle
                label="Recoil Control"
                checked={config.settings.recoil_control}
                onChange={(v) => updateSettings("recoil_control", v)}
              />
            </div>
          )}
        </div>
      </div>

      <div className="mt-5 text-center">
        <span className="text-[10px] font-medium uppercase tracking-[0.25em] text-[var(--text-muted)]">
          {connected ? "Connected" : "Reconnecting…"} · WINSTREAK Relay
          {cppOnline ? " · Client live" : ""}
        </span>
      </div>
    </div>
  );
}

function StatusDot({ active, label }: { active: boolean; label: string }) {
  return (
    <div className="flex items-center gap-1.5">
      <span
        className={`h-1.5 w-1.5 rounded-full transition-all duration-500 ${
          active ? "bg-[var(--success)]" : "bg-[var(--text-muted)]"
        }`}
        style={
          active
            ? { boxShadow: "0 0 8px rgb(var(--dynamic-accent-rgb) / 0.7)" }
            : undefined
        }
      />
      <span className="text-[10px] font-medium uppercase tracking-wider text-[var(--label-muted)]">
        {label}
      </span>
    </div>
  );
}
