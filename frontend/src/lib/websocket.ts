"use client";

import type { OrionConfig } from "./types";

type MessageHandler = (data: Record<string, unknown>) => void;

export class OrionWebSocket {
  private ws: WebSocket | null = null;
  private apiKey: string;
  private url: string;
  private handlers = new Map<string, MessageHandler[]>();
  private reconnectTimer: ReturnType<typeof setTimeout> | null = null;
  private intentionalClose = false;

  constructor(serverUrl: string, apiKey: string) {
    this.url = serverUrl;
    this.apiKey = apiKey;
  }

  connect(): Promise<void> {
    return new Promise((resolve, reject) => {
      this.intentionalClose = false;
      const wsUrl = `${this.url}?apiKey=${encodeURIComponent(this.apiKey)}&role=web`;

      try {
        this.ws = new WebSocket(wsUrl);
      } catch {
        reject(new Error("Failed to create WebSocket"));
        return;
      }

      this.ws.onopen = () => {
        this.emit("connected", {});
        this.requestConfigSnapshot();
        resolve();
      };

      this.ws.onmessage = (event) => {
        try {
          const data = JSON.parse(event.data);
          if (data && typeof data.type === "string") {
            this.emit(data.type, data);
          }
        } catch {
          /* ignore malformed messages */
        }
      };

      this.ws.onerror = () => {
        reject(new Error("WebSocket connection failed"));
      };

      this.ws.onclose = () => {
        this.emit("disconnected", {});
        if (!this.intentionalClose) {
          this.scheduleReconnect();
        }
      };
    });
  }

  private scheduleReconnect() {
    if (this.reconnectTimer) return;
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
