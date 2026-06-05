"use client";

import { useCallback, useEffect, useRef, useState } from "react";
import { useSession } from "@/components/SessionProvider";
import { debounce } from "@/lib/debounce";
import { mergeConfig, normalizeConfigSnapshot } from "@/lib/config";
import { OrionWebSocket } from "@/lib/websocket";
import { DEFAULT_CONFIG, type OrionConfig } from "@/lib/types";

const SLIDER_DEBOUNCE_MS = 75;

type UpdateOptions = { debounce?: boolean };

export function useConfigSync(
  apiKey: string,
  wsUrl: string,
  onSessionLost?: () => void
) {
  const { setExpiry } = useSession();
  const [config, setConfig] = useState<OrionConfig>(DEFAULT_CONFIG);
  const [connected, setConnected] = useState(false);
  const [cppOnline, setCppOnline] = useState(false);

  const wsRef = useRef<OrionWebSocket | null>(null);
  const configRef = useRef<OrionConfig>(DEFAULT_CONFIG);
  const syncingFromServerRef = useRef(false);

  const debouncedSendRef = useRef(
    debounce((cfg: OrionConfig) => {
      wsRef.current?.sendConfigUpdate(cfg);
    }, SLIDER_DEBOUNCE_MS)
  );

  useEffect(() => {
    configRef.current = config;
  }, [config]);

  const flushToServer = useCallback((next: OrionConfig) => {
    debouncedSendRef.current.cancel();
    wsRef.current?.sendConfigUpdate(next);
  }, []);

  const applyPatch = useCallback(
    (patch: Partial<OrionConfig>, options?: UpdateOptions) => {
      if (syncingFromServerRef.current) return;

      setConfig((prev) => {
        const next = mergeConfig(prev, patch);
        configRef.current = next;

        if (options?.debounce) {
          debouncedSendRef.current(next);
        } else {
          flushToServer(next);
        }

        return next;
      });
    },
    [flushToServer]
  );

  useEffect(() => {
    const ws = new OrionWebSocket(wsUrl, apiKey);
    wsRef.current = ws;

    const onConnected = () => {
      setConnected(true);
      // config_request is sent from OrionWebSocket on open; re-request if C++ was offline
    };

    const onDisconnected = () => {
      setConnected(false);
      setCppOnline(false);
    };

    const handleSessionLost = () => {
      setConnected(false);
      setCppOnline(false);
      onSessionLost?.();
    };

    const onAuthOk = (data: Record<string, unknown>) => {
      if (typeof data.expiry === "string" && data.expiry) {
        setExpiry(data.expiry);
      }
    };

    const onPresence = (data: Record<string, unknown>) => {
      const online = (data.cpp_clients as number) > 0;
      setCppOnline(online);
      if (online) {
        ws.requestConfigSnapshot();
      }
    };

    const onConfigSnapshot = (data: Record<string, unknown>) => {
      if (!data.payload) return;
      syncingFromServerRef.current = true;
      debouncedSendRef.current.cancel();
      const normalized = normalizeConfigSnapshot(data.payload);
      configRef.current = normalized;
      setConfig(normalized);
      queueMicrotask(() => {
        syncingFromServerRef.current = false;
      });
    };

    ws.on("connected", onConnected);
    ws.on("disconnected", onDisconnected);
    ws.on("session_lost", handleSessionLost);
    ws.on("auth_ok", onAuthOk);
    ws.on("presence", onPresence);
    ws.on("config_snapshot", onConfigSnapshot);

    ws.connect().catch(() => {
      handleSessionLost();
    });

    return () => {
      debouncedSendRef.current.cancel();
      ws.off("connected", onConnected);
      ws.off("disconnected", onDisconnected);
      ws.off("session_lost", handleSessionLost);
      ws.off("auth_ok", onAuthOk);
      ws.off("presence", onPresence);
      ws.off("config_snapshot", onConfigSnapshot);
      ws.disconnect();
      wsRef.current = null;
    };
  }, [apiKey, wsUrl, onSessionLost, setExpiry]);

  const updateAimbot = useCallback(
    (
      key: keyof OrionConfig["aimbot"],
      value: OrionConfig["aimbot"][typeof key],
      options?: UpdateOptions
    ) => {
      applyPatch({ aimbot: { [key]: value } as OrionConfig["aimbot"] }, options);
    },
    [applyPatch]
  );

  const updateTrigger = useCallback(
    (
      key: keyof OrionConfig["triggerbot"],
      value: OrionConfig["triggerbot"][typeof key],
      options?: UpdateOptions
    ) => {
      applyPatch(
        { triggerbot: { [key]: value } as OrionConfig["triggerbot"] },
        options
      );
    },
    [applyPatch]
  );

  const updateSettings = useCallback(
    (
      key: keyof OrionConfig["settings"],
      value: OrionConfig["settings"][typeof key],
      options?: UpdateOptions
    ) => {
      applyPatch(
        { settings: { [key]: value } as OrionConfig["settings"] },
        options
      );
    },
    [applyPatch]
  );

  const sliderOpts = { debounce: true } as const;

  return {
    config,
    connected,
    cppOnline,
    updateAimbot,
    updateTrigger,
    updateSettings,
    sliderOpts,
  };
}
