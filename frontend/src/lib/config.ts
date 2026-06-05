import { DEFAULT_CONFIG, type OrionConfig, type OutlineColor } from "./types";

const OUTLINE_COLORS: OutlineColor[] = ["purple", "red", "yellow"];

function isRecord(v: unknown): v is Record<string, unknown> {
  return typeof v === "object" && v !== null && !Array.isArray(v);
}

function num(v: unknown, fallback: number): number {
  return typeof v === "number" && !Number.isNaN(v) ? v : fallback;
}

function bool(v: unknown, fallback: boolean): boolean {
  return typeof v === "boolean" ? v : fallback;
}

/** Normalize a server/C++ snapshot into the canonical config shape. */
export function normalizeConfigSnapshot(raw: unknown): OrionConfig {
  if (!isRecord(raw)) return { ...DEFAULT_CONFIG };

  const aim = isRecord(raw.aimbot) ? raw.aimbot : {};
  const trig = isRecord(raw.triggerbot) ? raw.triggerbot : {};
  const sett = isRecord(raw.settings) ? raw.settings : {};

  const outline = sett.outlinecolor;
  const outlinecolor = OUTLINE_COLORS.includes(outline as OutlineColor)
    ? (outline as OutlineColor)
    : DEFAULT_CONFIG.settings.outlinecolor;

  return {
    aimbot: {
      state: bool(aim.state, DEFAULT_CONFIG.aimbot.state),
      fov_x: num(aim.fov_x, DEFAULT_CONFIG.aimbot.fov_x),
      fov_y: num(aim.fov_y, DEFAULT_CONFIG.aimbot.fov_y),
      speed: num(aim.speed, DEFAULT_CONFIG.aimbot.speed),
      offset_y: num(aim.offset_y, DEFAULT_CONFIG.aimbot.offset_y),
      key_1: num(aim.key_1, DEFAULT_CONFIG.aimbot.key_1),
      key_2: num(aim.key_2, DEFAULT_CONFIG.aimbot.key_2),
      toggle: bool(aim.toggle, DEFAULT_CONFIG.aimbot.toggle),
    },
    triggerbot: {
      state: bool(trig.state, DEFAULT_CONFIG.triggerbot.state),
      fov_x: num(trig.fov_x, DEFAULT_CONFIG.triggerbot.fov_x),
      fov_y: num(trig.fov_y, DEFAULT_CONFIG.triggerbot.fov_y),
      shootdelay: num(trig.shootdelay, DEFAULT_CONFIG.triggerbot.shootdelay),
      delaybetweenshots: num(
        trig.delaybetweenshots,
        DEFAULT_CONFIG.triggerbot.delaybetweenshots
      ),
      key: num(trig.key, DEFAULT_CONFIG.triggerbot.key),
      toggle: bool(trig.toggle, DEFAULT_CONFIG.triggerbot.toggle),
    },
    settings: {
      outlinecolor,
      recoil_control: bool(
        sett.recoil_control,
        DEFAULT_CONFIG.settings.recoil_control
      ),
    },
  };
}

export function mergeConfig(
  prev: OrionConfig,
  patch: Partial<OrionConfig>
): OrionConfig {
  return {
    aimbot: { ...prev.aimbot, ...(patch.aimbot ?? {}) },
    triggerbot: { ...prev.triggerbot, ...(patch.triggerbot ?? {}) },
    settings: { ...prev.settings, ...(patch.settings ?? {}) },
  };
}
