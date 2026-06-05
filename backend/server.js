require("dotenv").config();
const express = require("express");
const http = require("http");
const { WebSocketServer } = require("ws");
const cors = require("cors");
const { v4: uuidv4 } = require("uuid");

const app = express();
app.use(cors());
app.use(express.json());

const PORT = parseInt(process.env.PORT, 10) || 8080;
const VALID_API_KEYS = new Set(
  (process.env.VALID_API_KEYS || "").split(",").map((k) => k.trim()).filter(Boolean)
);

if (VALID_API_KEYS.size === 0) {
  console.error("[FATAL] No API keys configured. Set VALID_API_KEYS in .env");
  process.exit(1);
}

const server = http.createServer(app);
const wss = new WebSocketServer({ noServer: true });

// apiKey -> Set<{ ws, role, id }>
const rooms = new Map();

function getRoomClients(apiKey) {
  if (!rooms.has(apiKey)) rooms.set(apiKey, new Set());
  return rooms.get(apiKey);
}

function broadcastToRole(apiKey, targetRole, payload) {
  const clients = getRoomClients(apiKey);
  const data = JSON.stringify(payload);
  for (const client of clients) {
    if (client.role === targetRole && client.ws.readyState === 1) {
      client.ws.send(data);
    }
  }
}

function broadcastPresence(apiKey) {
  const clients = getRoomClients(apiKey);
  const cppClients = [...clients].filter((c) => c.role === "cpp").length;
  const webClients = [...clients].filter((c) => c.role === "web").length;
  const presence = JSON.stringify({
    type: "presence",
    cpp_clients: cppClients,
    web_clients: webClients,
  });
  for (const client of clients) {
    if (client.ws.readyState === 1) client.ws.send(presence);
  }
}

server.on("upgrade", (req, socket, head) => {
  const url = new URL(req.url, `http://${req.headers.host}`);
  
  // CRITICAL FIX: C++'tan veya başka yerden gelen şifrenin sonundaki görünmez boşlukları ( \r \n ) Node.js tarafında da zorla temizliyoruz!
  let apiKey = url.searchParams.get("apiKey") || req.headers["x-api-key"] || "";
  apiKey = apiKey.trim(); 
  
  const role = url.searchParams.get("role"); // "web" or "cpp"

  if (!apiKey || !VALID_API_KEYS.has(apiKey)) {
    // Reddedilme sebebini terminalde kabak gibi görelim
    console.log(`[-] Yetkisiz Giris Denemesi! Gelen Sifre: '${apiKey}' | Beklenen: '${[...VALID_API_KEYS].join(", ")}'`);
    socket.write("HTTP/1.1 401 Unauthorized\r\n\r\n");
    socket.destroy();
    return;
  }

  if (!["web", "cpp"].includes(role)) {
    socket.write("HTTP/1.1 400 Bad Request\r\n\r\n");
    socket.destroy();
    return;
  }

  wss.handleUpgrade(req, socket, head, (ws) => {
    wss.emit("connection", ws, req, { apiKey, role });
  });
});

wss.on("connection", (ws, _req, { apiKey, role }) => {
  const clientId = uuidv4();
  const clientRecord = { ws, role, id: clientId };
  const room = getRoomClients(apiKey);
  room.add(clientRecord);

  console.log(`[+] ${role.toUpperCase()} client connected (${clientId.slice(0, 8)}). Room has ${room.size} client(s).`);

  ws.send(JSON.stringify({ type: "auth_ok", clientId, role }));
  broadcastPresence(apiKey);

  ws.on("message", (raw) => {
    let msg;
    try {
      msg = JSON.parse(raw);
    } catch {
      ws.send(JSON.stringify({ type: "error", message: "Invalid JSON" }));
      return;
    }

    if (msg.type === "config_update" && role === "web") {
      broadcastToRole(apiKey, "cpp", {
        type: "config_update",
        payload: msg.payload,
        timestamp: Date.now(),
      });
    }

    if (msg.type === "config_request" && role === "web") {
      broadcastToRole(apiKey, "cpp", { type: "config_request" });
    }

    if (msg.type === "config_snapshot" && role === "cpp") {
      broadcastToRole(apiKey, "web", {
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
    room.delete(clientRecord);
    console.log(`[-] ${role.toUpperCase()} client disconnected (${clientId.slice(0, 8)}). Room has ${room.size} client(s).`);
    broadcastPresence(apiKey);
    if (room.size === 0) rooms.delete(apiKey);
  });
});

app.get("/health", (_req, res) => {
  const totalClients = [...rooms.values()].reduce((sum, r) => sum + r.size, 0);
  res.json({ status: "ok", rooms: rooms.size, totalClients });
});

server.listen(PORT, "0.0.0.0", () => {
  console.log(`[WINSTREAK Relay] listening on :${PORT}`);
  console.log(`[WINSTREAK Relay] ${VALID_API_KEYS.size} API key(s) loaded`);
});