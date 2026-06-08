require("dotenv").config();
const express = require("express");
const http = require("http");
const net = require("net");
const { WebSocketServer } = require("ws");
const cors = require("cors");
const { v4: uuidv4 } = require("uuid");

const app = express();
app.use(cors());
app.use(express.json());

const PORT = parseInt(process.env.PORT, 10) || 8080;
const AUTH_SERVER_HOST = process.env.AUTH_SERVER_HOST || "5.133.102.145";
const AUTH_SERVER_PORT = parseInt(process.env.AUTH_SERVER_PORT, 10) || 8128;
const AUTH_TCP_TIMEOUT_MS = parseInt(process.env.AUTH_TCP_TIMEOUT_MS, 10) || 10000;

const server = http.createServer(app);
const wss = new WebSocketServer({ noServer: true });

// licenseKey -> Set<{ ws, type, id }>  (type: "web" | "cpp")
const activeConnections = new Map();

// licenseKey -> latest config payload (session-isolated state)
const activeConfigs = new Map();

function getSessionConnections(licenseKey) {
  if (!activeConnections.has(licenseKey)) {
    activeConnections.set(licenseKey, new Set());
  }
  return activeConnections.get(licenseKey);
}

function ensureSessionConfig(licenseKey) {
  if (!activeConfigs.has(licenseKey)) {
    activeConfigs.set(licenseKey, null);
  }
}

function hasActiveCppClient(licenseKey) {
  const session = activeConnections.get(licenseKey);
  if (!session) return false;

  for (const client of session) {
    if (client.type === "cpp" && client.ws.readyState === 1) {
      return true;
    }
  }

  return false;
}

function disconnectWebClients(licenseKey, reason = "Client program disconnected") {
  const session = activeConnections.get(licenseKey);
  if (!session) return;

  for (const client of session) {
    if (client.type === "web" && client.ws.readyState === 1) {
      try {
        client.ws.send(JSON.stringify({ type: "error", message: reason }));
      } catch {
        /* socket may already be closing */
      }
      client.ws.close(1000, reason);
    }
  }
}

function rejectUpgrade(socket, statusCode, statusText, message) {
  const body = message || statusText;
  socket.write(
    `HTTP/1.1 ${statusCode} ${statusText}\r\n` +
      `Content-Type: text/plain\r\n` +
      `Content-Length: ${Buffer.byteLength(body)}\r\n` +
      `\r\n` +
      body
  );
  socket.destroy();
}

function parseAuthResponse(response) {
  const trimmed = response.trim();
  if (!trimmed) return { valid: false, expiry: null };

  const lower = trimmed.toLowerCase();

  if (lower.startsWith("success")) {
    const pipeIdx = trimmed.indexOf("|");
    const expiry =
      pipeIdx >= 0 ? trimmed.slice(pipeIdx + 1).trim() || null : null;
    return { valid: true, expiry };
  }

  // Legacy auth server success token (see client auth protocol)
  if (trimmed.includes("C%W=j/MfC!G*],9@--")) {
    return { valid: true, expiry: null };
  }

  if (["true", "ok", "valid", "1", "yes"].includes(lower)) {
    return { valid: true, expiry: null };
  }

  try {
    const json = JSON.parse(trimmed);
    if (json.success === true || json.valid === true || json.status === "ok") {
      return { valid: true, expiry: json.expiry ?? null };
    }
  } catch {
    /* not JSON */
  }

  return { valid: false, expiry: null };
}

function verifyLicenseViaTCP(licenseKey) {
  return new Promise((resolve) => {
    let settled = false;
    let responseData = "";

    const finish = (result) => {
      if (settled) return;
      settled = true;
      clearTimeout(timer);
      if (!socket.destroyed) socket.destroy();
      resolve(result);
    };

    const socket = net.createConnection(
      { host: AUTH_SERVER_HOST, port: AUTH_SERVER_PORT },
      () => {
        socket.write(`${licenseKey}\n`);
      }
    );

    const timer = setTimeout(() => {
      console.log(`[-] Auth TCP timeout for license '${licenseKey.slice(0, 4)}...'`);
      finish({ valid: false, expiry: null });
    }, AUTH_TCP_TIMEOUT_MS);

    socket.on("data", (chunk) => {
      responseData += chunk.toString();
      finish(parseAuthResponse(responseData));
    });

    socket.on("end", () => {
      finish(parseAuthResponse(responseData));
    });

    socket.on("error", (err) => {
      console.log(`[-] Auth TCP error: ${err.message}`);
      finish({ valid: false, expiry: null });
    });

    socket.on("close", () => {
      if (!settled) {
        finish(parseAuthResponse(responseData));
      }
    });
  });
}

function broadcastToRole(licenseKey, targetType, payload) {
  const clients = getSessionConnections(licenseKey);
  const data = JSON.stringify(payload);
  for (const client of clients) {
    if (client.type === targetType && client.ws.readyState === 1) {
      client.ws.send(data);
    }
  }
}

function broadcastPresence(licenseKey) {
  const clients = getSessionConnections(licenseKey);
  const cppClients = [...clients].filter((c) => c.type === "cpp").length;
  const webClients = [...clients].filter((c) => c.type === "web").length;
  const presence = JSON.stringify({
    type: "presence",
    cpp_clients: cppClients,
    web_clients: webClients,
  });
  for (const client of clients) {
    if (client.ws.readyState === 1) client.ws.send(presence);
  }
}

server.on("upgrade", async (req, socket, head) => {
  const url = new URL(req.url, `http://${req.headers.host}`);

  let licenseKey =
    url.searchParams.get("key") ||
    url.searchParams.get("apiKey") ||
    req.headers["x-api-key"] ||
    "";
  licenseKey = licenseKey.trim();

  const role = url.searchParams.get("role"); // "web" or "cpp"

  if (!licenseKey) {
    socket.write("HTTP/1.1 401 Unauthorized\r\n\r\n");
    socket.destroy();
    return;
  }

  if (!["web", "cpp"].includes(role)) {
    rejectUpgrade(socket, 400, "Bad Request", "Invalid role. Expected role=web or role=cpp.");
    return;
  }

  if (role === "web" && !hasActiveCppClient(licenseKey)) {
    console.log(
      `[-] Web client rejected: no active C++ client for license '${licenseKey.slice(0, 4)}...'`
    );
    rejectUpgrade(
      socket,
      403,
      "Forbidden",
      "Client program must be running before connecting to the web panel."
    );
    return;
  }

  const auth = await verifyLicenseViaTCP(licenseKey);
  if (!auth.valid) {
    console.log(`[-] License rejected via Auth Server: '${licenseKey.slice(0, 4)}...'`);
    socket.write("HTTP/1.1 401 Unauthorized\r\n\r\n");
    socket.destroy();
    return;
  }

  wss.handleUpgrade(req, socket, head, (ws) => {
    wss.emit("connection", ws, req, { licenseKey, role, expiry: auth.expiry });
  });
});

wss.on("connection", (ws, _req, { licenseKey, role, expiry }) => {
  const clientId = uuidv4();
  const clientRecord = { ws, type: role, id: clientId };
  const session = getSessionConnections(licenseKey);
  ensureSessionConfig(licenseKey);
  session.add(clientRecord);

  console.log(
    `[+] ${role.toUpperCase()} client connected (${clientId.slice(0, 8)}). Session has ${session.size} client(s).`
  );

  ws.send(JSON.stringify({ type: "auth_ok", clientId, role, expiry: expiry ?? null }));
  broadcastPresence(licenseKey);

  ws.on("message", (raw) => {
    let msg;
    try {
      msg = JSON.parse(raw);
    } catch {
      ws.send(JSON.stringify({ type: "error", message: "Invalid JSON" }));
      return;
    }

    if (msg.type === "config_update" && clientRecord.type === "web") {
      activeConfigs.set(licenseKey, msg.payload ?? null);
      broadcastToRole(licenseKey, "cpp", {
        type: "config_update",
        payload: msg.payload,
        timestamp: Date.now(),
      });
    }

    if (msg.type === "config_request" && clientRecord.type === "web") {
      broadcastToRole(licenseKey, "cpp", { type: "config_request" });
    }

    if (msg.type === "config_snapshot" && clientRecord.type === "cpp") {
      activeConfigs.set(licenseKey, msg.payload ?? null);
      broadcastToRole(licenseKey, "web", {
        type: "config_snapshot",
        payload: msg.payload,
        timestamp: Date.now(),
      });
    }

    if (msg.type === "ping") {
      ws.send(JSON.stringify({ type: "pong", timestamp: Date.now() }));
    }
  });

  ws.on("close", () => {
    session.delete(clientRecord);
    console.log(
      `[-] ${clientRecord.type.toUpperCase()} client disconnected (${clientId.slice(0, 8)}). Session has ${session.size} client(s).`
    );

    if (clientRecord.type === "cpp") {
      disconnectWebClients(licenseKey);
    }

    broadcastPresence(licenseKey);
    if (session.size === 0) {
      activeConnections.delete(licenseKey);
      activeConfigs.delete(licenseKey);
    }
  });
});

app.get("/health", (_req, res) => {
  const totalClients = [...activeConnections.values()].reduce(
    (sum, session) => sum + session.size,
    0
  );
  res.json({
    status: "ok",
    sessions: activeConnections.size,
    totalClients,
  });
});

// --- CLOUDFLARE KOPMA ENGELLEYİCİ (GHOST RESEND) ---
// Her 20 saniyede bir çalışır, aktif C++ botlarına son bilinen ayarları tekrar yollar
setInterval(() => {
  for (const [licenseKey, session] of activeConnections.entries()) {
    // O anki lisansın son ayar verisini (payload) çek
    const currentConfig = activeConfigs.get(licenseKey);
    
    // Eğer henüz ayar yoksa (panelden veya bottan gelmediyse) boş yollama
    if (!currentConfig) continue;

    // C++ botunun beklediği o hassas ve hatasız JSON formatı
    const ghostPayload = JSON.stringify({
      type: "config_update",
      payload: currentConfig,
      timestamp: Date.now(),
    });

    for (const client of session) {
      // Sadece bağlı olan C++ botlarına bu paketi gönder
      if (client.type === "cpp" && client.ws.readyState === 1) {
        client.ws.send(ghostPayload);
      }
    }
  }
}, 20000);
// ----------------------------------------------------

server.listen(PORT, "0.0.0.0", () => {
  console.log(`[WINSTREAK Relay] listening on :${PORT}`);
  console.log(`[WINSTREAK Relay] Auth Server ${AUTH_SERVER_HOST}:${AUTH_SERVER_PORT}`);
});