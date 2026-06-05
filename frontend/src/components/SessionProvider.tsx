"use client";

import {
  createContext,
  useCallback,
  useContext,
  useState,
  type ReactNode,
} from "react";

type SessionContextValue = {
  isAuthenticated: boolean;
  setAuthenticated: (value: boolean) => void;
  expiry: string | null;
  setExpiry: (value: string | null) => void;
};

const SessionContext = createContext<SessionContextValue | null>(null);

export function SessionProvider({ children }: { children: ReactNode }) {
  const [isAuthenticated, setIsAuthenticated] = useState(false);
  const [expiry, setExpiryState] = useState<string | null>(null);

  const setExpiry = useCallback((value: string | null) => {
    setExpiryState(value);
  }, []);

  const setAuthenticated = useCallback((value: boolean) => {
    setIsAuthenticated(value);
    if (!value) {
      setExpiryState(null);
    }
  }, []);

  return (
    <SessionContext.Provider
      value={{ isAuthenticated, setAuthenticated, expiry, setExpiry }}
    >
      {children}
    </SessionContext.Provider>
  );
}

export function useSession(): SessionContextValue {
  const ctx = useContext(SessionContext);
  if (!ctx) {
    throw new Error("useSession must be used within <SessionProvider>");
  }
  return ctx;
}
