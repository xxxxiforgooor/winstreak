"use client";

import type { OrionConfig } from "./types";

type MessageHandler = (data: Record<string, unknown>) => void;

export const CPP_REQUIRED_MESSAGE =
  "Lütfen önce programı çalıştırın. (Please start the application first.)";

export class WebSocketConnectionError extends Error {
  readonly code: "cpp_required" | "connection_failed" | "timeout";

  constructor(message: string, code: "cpp_required" | "connection_failed" | "timeout") {
    super(message);
    this.name = "WebSocketConnectionError";
    this.code = code;
  }
}

export function buildWebSocketUrl(serverUrl: string, apiKey: string): string {
  return `${serverUrl}?apiKey=${encodeURIComponent(apiKey)}&role=web`;
}

function isSessionTerminatedMessage(message: unknown): boolean {
  if (typeof message !== "string") return false;
  const lower = message.toLowerCase();
  return (
    lower.includes("client program") ||
    lower.includes("disconnected") ||
    lower.includes("must be running")
  );
}

/** One-shot connection probe used by the login page before entering the dashboard. */
export function probeWebSocketConnection(
  serverUrl: string,
  apiKey: string,
  timeoutMs = 5000
): Promise<void> {
  return new Promise((resolve, reject) => {
    const wsUrl = buildWebSocketUrl(serverUrl, apiKey);
    let opened = false;
    let settled = false;

    const finish = (action: () => void) => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      action();
    };

    let ws: WebSocket;
    try {
      ws = new WebSocket(wsUrl);
    } catch {
      reject(new WebSocketConnectionError(CPP_REQUIRED_MESSAGE, "cpp_required"));
      return;
    }

    const timer = setTimeout(() => {
      ws.close();
      finish(() =>
        reject(new WebSocketConnectionError("Connection timed out", "timeout"))
      );
    }, timeoutMs);

    ws.onopen = () => {
      opened = true;
      ws.close();
      finish(() => resolve());
    };

    ws.onerror = () => {
      finish(() =>
        reject(new WebSocketConnectionError(CPP_REQUIRED_MESSAGE, "cpp_required"))
      );
    };

    ws.onclose = () => {
      if (!opened) {
        finish(() =>
          reject(new WebSocketConnectionError(CPP_REQUIRED_MESSAGE, "cpp_required"))
        );
      }
    };
  });
}

export class OrionWebSocket {
  private ws: WebSocket | null = null;
  private apiKey: string;
  private url: string;
  private handlers = new Map<string, MessageHandler[]>();
  private reconnectTimer: ReturnType<typeof setTimeout> | null = null;
  private intentionalClose = false;
  private sessionLost = false;

  constructor(serverUrl: string, apiKey: string) {
    this.url = serverUrl;
    this.apiKey = apiKey;
  }

  connect(): Promise<void> {
    return new Promise((resolve, reject) => {
      this.intentionalClose = false;
      this.sessionLost = false;
      const wsUrl = buildWebSocketUrl(this.url, this.apiKey);
      let opened = false;
      let settled = false;

      const settle = (action: () => void) => {
        if (settled) return;
        settled = true;
        action();
      };

      try {
        this.ws = new WebSocket(wsUrl);
      } catch {
        reject(new WebSocketConnectionError("Failed to create WebSocket", "connection_failed"));
        return;
      }

      this.ws.onopen = () => {
        opened = true;
        this.emit("connected", {});
        this.requestConfigSnapshot();
        settle(() => resolve());
      };

      this.ws.onmessage = (event) => {
        try {
          const data = JSON.parse(event.data);
          if (data && typeof data.type === "string") {
            if (data.type === "error" && isSessionTerminatedMessage(data.message)) {
              this.handleSessionLost(data);
            }
            this.emit(data.type, data);
          }
        } catch {
          /* ignore malformed messages */
        }
      };

      this.ws.onerror = () => {
        if (!opened) {
          settle(() =>
            reject(new WebSocketConnectionError(CPP_REQUIRED_MESSAGE, "cpp_required"))
          );
        }
      };

      this.ws.onclose = (event) => {
        if (!this.sessionLost && isSessionTerminatedMessage(event.reason)) {
          this.handleSessionLost({ message: event.reason });
          return;
        }

        if (this.sessionLost || this.intentionalClose) {
          if (!opened) {
            settle(() =>
              reject(new WebSocketConnectionError(CPP_REQUIRED_MESSAGE, "cpp_required"))
            );
          }
          return;
        }

        this.emit("disconnected", { code: event.code, reason: event.reason });

        if (!opened) {
          settle(() =>
            reject(new WebSocketConnectionError(CPP_REQUIRED_MESSAGE, "cpp_required"))
          );
          return;
        }

        this.scheduleReconnect();
      };
    });
  }

  private handleSessionLost(data: Record<string, unknown>) {
    if (this.sessionLost) return;
    this.sessionLost = true;
    this.intentionalClose = true;
    if (this.reconnectTimer) {
      clearTimeout(this.reconnectTimer);
      this.reconnectTimer = null;
    }
    this.emit("session_lost", data);
    this.ws?.close();
  }

  private scheduleReconnect() {
    if (this.reconnectTimer || this.intentionalClose) return;
    this.reconnectTimer = setTimeout(() => {
      this.reconnectTimer = null;
      this.connect().catch(() => {});
    }, 3000);
  }

  on(event: string, handler: MessageHandler) {
    if (!this.handlers.has(event)) this.handlers.set(event, []);
    this.handlers.get(event)!.push(handler);
  }

  off(event: string, handler: MessageHandler) {
    const list = this.handlers.get(event);
    if (list) {
      this.handlers.set(event, list.filter((h) => h !== handler));
    }
  }

  private emit(event: string, data: Record<string, unknown>) {
    const list = this.handlers.get(event);
    if (list) list.forEach((h) => h(data));
  }

  /** Push full config to the relay → C++ client. */
  sendConfigUpdate(payload: OrionConfig) {
    if (this.ws?.readyState === WebSocket.OPEN) {
      this.ws.send(
        JSON.stringify({
          type: "config_update",
          payload,
        })
      );
    }
  }

  /** Ask the C++ client for its current settings via the relay. */
  requestConfigSnapshot() {
    if (this.ws?.readyState === WebSocket.OPEN) {
      this.ws.send(JSON.stringify({ type: "config_request" }));
    }
  }

  disconnect() {
    this.intentionalClose = true;
    if (this.reconnectTimer) {
      clearTimeout(this.reconnectTimer);
      this.reconnectTimer = null;
    }
    this.ws?.close();
    this.ws = null;
  }

  get connected(): boolean {
    return this.ws?.readyState === WebSocket.OPEN;
  }
}
