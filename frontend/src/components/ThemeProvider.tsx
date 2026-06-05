"use client";

import { ThemeProvider as NextThemesProvider } from "next-themes";
import {
  createContext,
  useCallback,
  useContext,
  useEffect,
  useState,
  type ComponentProps,
  type ReactNode,
} from "react";

const DEFAULT_ACCENT = "#ffffff";
const STORAGE_KEY = "winstreak-accent";

type AccentContextValue = {
  accent: string;
  setAccent: (hex: string) => void;
};

const AccentContext = createContext<AccentContextValue | null>(null);

function normalizeHex(input: string): string | null {
  const m = input.trim().replace(/^#/, "");
  if (/^[0-9a-fA-F]{3}$/.test(m)) {
    const expanded = m
      .split("")
      .map((c) => c + c)
      .join("");
    return `#${expanded.toLowerCase()}`;
  }
  if (/^[0-9a-fA-F]{6}$/.test(m)) {
    return `#${m.toLowerCase()}`;
  }
  return null;
}

function hexToRgbTriplet(hex: string): string {
  const m = hex.replace("#", "");
  const r = parseInt(m.slice(0, 2), 16);
  const g = parseInt(m.slice(2, 4), 16);
  const b = parseInt(m.slice(4, 6), 16);
  return `${r} ${g} ${b}`;
}

function applyAccentToRoot(hex: string) {
  if (typeof document === "undefined") return;
  const root = document.documentElement;
  root.style.setProperty("--dynamic-accent", hex);
  root.style.setProperty("--dynamic-accent-rgb", hexToRgbTriplet(hex));
}

function AccentProvider({ children }: { children: ReactNode }) {
  const [accent, setAccentState] = useState<string>(DEFAULT_ACCENT);
  const [hydrated, setHydrated] = useState(false);

  useEffect(() => {
    const stored = window.localStorage.getItem(STORAGE_KEY);
    const initial = (stored && normalizeHex(stored)) || DEFAULT_ACCENT;
    setAccentState(initial);
    setHydrated(true);
  }, []);

  useEffect(() => {
    if (!hydrated) return;
    applyAccentToRoot(accent);
  }, [accent, hydrated]);

  const setAccent = useCallback((hex: string) => {
    const normalized = normalizeHex(hex);
    if (!normalized) return;
    setAccentState(normalized);
    window.localStorage.setItem(STORAGE_KEY, normalized);
  }, []);

  return (
    <AccentContext.Provider value={{ accent, setAccent }}>
      {children}
    </AccentContext.Provider>
  );
}

export function useAccent(): AccentContextValue {
  const ctx = useContext(AccentContext);
  if (!ctx) {
    throw new Error("useAccent must be used within <ThemeProvider>");
  }
  return ctx;
}

export function ThemeProvider({
  children,
  ...props
}: ComponentProps<typeof NextThemesProvider>) {
  return (
    <NextThemesProvider
      attribute="class"
      defaultTheme="dark"
      enableSystem={false}
      disableTransitionOnChange
      {...props}
    >
      <AccentProvider>{children}</AccentProvider>
    </NextThemesProvider>
  );
}
