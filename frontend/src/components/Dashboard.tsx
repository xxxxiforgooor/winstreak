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

const BONE_OFFSET_STEPS = [-4, -6, -10] as const;

const BONE_OFFSET_LABELS: Record<(typeof BONE_OFFSET_STEPS)[number], string> = {
  [-4]: "HEAD",
  [-6]: "NECK",
  [-10]: "CHEST",
};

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
    <div className="relative mx-auto flex w-full min-w-0 max-w-lg flex-1 flex-col overflow-x-hidden px-3 py-4 sm:px-4 md:py-8">
      {/* header */}
      <div className="mb-6 flex flex-col gap-3 sm:mb-8 sm:flex-row sm:items-center sm:justify-between">
        <h1 className="text-xl font-black tracking-tight">
          <span className="bg-gradient-to-r from-red-500 to-red-700 bg-clip-text text-transparent">
            WIN
          </span>
          <span className="bg-gradient-to-b from-white to-neutral-500 bg-clip-text text-transparent">
            STREAK
          </span>
        </h1>
        <div className="flex shrink-0 items-center gap-4 sm:gap-5">
          <StatusDot active={cppOnline} label="Client" />
          <StatusDot active={connected} label="Relay" />
        </div>
      </div>

      {/* tab bar */}
      <div className="mb-4 flex min-w-0 overflow-x-auto rounded-xl border border-white/[0.05] bg-white/[0.02] p-1 backdrop-blur-xl [-ms-overflow-style:none] [scrollbar-width:none] md:mb-6 [&::-webkit-scrollbar]:hidden">
        {tabs.map((t) => {
          const active = tab === t.id;
          return (
            <button
              key={t.id}
              type="button"
              onClick={() => setTab(t.id)}
              className={`
                relative min-w-0 flex-1 whitespace-nowrap rounded-lg px-1 py-2 text-[10px] font-bold uppercase tracking-[0.1em] transition-all duration-500 sm:px-0 sm:py-2.5 sm:text-[11px] sm:tracking-[0.2em]
                ${active
                  ? "bg-white/[0.05] text-white shadow-[0_0_20px_rgba(220,38,38,0.1)]"
                  : "text-white/30 hover:text-white/60"
                }
              `}
            >
              {active && (
                <span className="absolute inset-x-0 bottom-0 mx-auto h-px w-8 bg-gradient-to-r from-transparent via-red-500 to-transparent" />
              )}
              {t.label}
            </button>
          );
        })}
      </div>

      {/* main panel — glass container */}
      <div className="relative overflow-hidden rounded-2xl border border-white/[0.05] bg-white/[0.02] p-4 shadow-[0_30px_80px_rgba(0,0,0,0.5)] backdrop-blur-xl sm:p-5 md:p-6">
        {/* top-right corner glow */}
        <div className="pointer-events-none absolute -right-10 -top-10 h-40 w-40 rounded-full bg-red-600/[0.06] blur-[60px]" />
        {/* bottom-left corner glow */}
        <div className="pointer-events-none absolute -bottom-8 -left-8 h-32 w-32 rounded-full bg-red-700/[0.04] blur-[50px]" />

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
                steps={[...BONE_OFFSET_STEPS]}
                formatLabel={(v) =>
                  BONE_OFFSET_LABELS[v as (typeof BONE_OFFSET_STEPS)[number]] ?? "HEAD"
                }
                onChange={(v) => updateAimbot("offset_y", v, sliderOpts)}
              />
              <div className="grid grid-cols-1 gap-x-3 gap-y-0 sm:grid-cols-2">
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

      {/* status footer */}
      <div className="mt-4 px-1 text-center sm:mt-6">
        <span className="text-[9px] font-medium uppercase leading-relaxed tracking-[0.15em] text-white/25 sm:text-[10px] sm:tracking-[0.25em]">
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
        className={`h-1.5 w-1.5 rounded-full transition-all duration-700 ${
          active
            ? "bg-emerald-400 shadow-[0_0_8px_rgba(16,185,129,0.7)]"
            : "bg-white/20"
        }`}
      />
      <span className="text-[10px] font-semibold uppercase tracking-wider text-white/35">
        {label}
      </span>
    </div>
  );
}
