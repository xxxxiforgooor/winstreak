export type OutlineColor = "purple" | "red" | "yellow";

export interface OrionConfig {
  aimbot: {
    state: boolean;
    fov_x: number;
    fov_y: number;
    speed: number;
    offset_y: number;
    key_1: number;
    key_2: number;
    toggle: boolean;
  };
  triggerbot: {
    state: boolean;
    fov_x: number;
    fov_y: number;
    shootdelay: number;
    delaybetweenshots: number;
    key: number;
    toggle: boolean;
  };
  settings: {
    outlinecolor: OutlineColor;
    recoil_control: boolean;
  };
}

export const DEFAULT_CONFIG: OrionConfig = {
  aimbot: {
    state: false,
    fov_x: 80,
    fov_y: 80,
    speed: 0.5,
    offset_y: 0,
    key_1: 0,
    key_2: 0,
    toggle: false,
  },
  triggerbot: {
    state: false,
    fov_x: 20,
    fov_y: 20,
    shootdelay: 0,
    delaybetweenshots: 0,
    key: 0,
    toggle: false,
  },
  settings: {
    outlinecolor: "purple",
    recoil_control: false,
  },
};

export const VK_NAMES: Record<number, string> = {
  0: "None",
  1: "LButton",
  2: "RButton",
  4: "MButton",
  5: "X1",
  6: "X2",
  8: "Back",
  9: "Tab",
  13: "Enter",
  16: "Shift",
  17: "Ctrl",
  18: "Alt",
  20: "Caps",
  27: "Esc",
  32: "Space",
  37: "Left",
  38: "Up",
  39: "Right",
  40: "Down",
  46: "Delete",
  48: "0", 49: "1", 50: "2", 51: "3", 52: "4",
  53: "5", 54: "6", 55: "7", 56: "8", 57: "9",
  65: "A", 66: "B", 67: "C", 68: "D", 69: "E",
  70: "F", 71: "G", 72: "H", 73: "I", 74: "J",
  75: "K", 76: "L", 77: "M", 78: "N", 79: "O",
  80: "P", 81: "Q", 82: "R", 83: "S", 84: "T",
  85: "U", 86: "V", 87: "W", 88: "X", 89: "Y",
  90: "Z",
  112: "F1", 113: "F2", 114: "F3", 115: "F4",
  116: "F5", 117: "F6", 118: "F7", 119: "F8",
  120: "F9", 121: "F10", 122: "F11", 123: "F12",
};
