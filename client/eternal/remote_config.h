#pragma once
#pragma once

#include <string>
#include <thread>
#include <mutex>
#include <atomic>
#include <functional>

#include <ixwebsocket/IXWebSocket.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace remote {

    inline std::atomic<bool> g_connected{ false };
    inline std::mutex        g_config_mutex;

    enum class OutlineColor { purple, red, yellow };

    inline OutlineColor parse_outline_color(const std::string& s) {
        if (s == "red")    return OutlineColor::red;
        if (s == "yellow") return OutlineColor::yellow;
        return OutlineColor::purple;
    }

    inline std::string outline_color_str(OutlineColor c) {
        switch (c) {
        case OutlineColor::red:    return "red";
        case OutlineColor::yellow: return "yellow";
        default:                   return "purple";
        }
    }

    inline void apply_config_payload(const json& p) {
        std::lock_guard<std::mutex> lock(g_config_mutex);
        std::cout << "[~] Yeni ayarlar alindi: " << p.dump(4) << std::endl;

        if (p.contains("aimbot")) {
            auto& a = p["aimbot"];
            if (a.contains("state"))    config::aimbot::state = a["state"].get<bool>();
            if (a.contains("fov_x"))    config::aimbot::fov_x = a["fov_x"].get<float>();
            if (a.contains("fov_y"))    config::aimbot::fov_y = a["fov_y"].get<float>();
            if (a.contains("speed"))    config::aimbot::speed = a["speed"].get<float>();
            if (a.contains("offset_y")) config::aimbot::offset_y = a["offset_y"].get<float>();
            if (a.contains("key_1"))    config::aimbot::key_1 = a["key_1"].get<int>();
            if (a.contains("key_2"))    config::aimbot::key_2 = a["key_2"].get<int>();
            if (a.contains("toggle"))   config::aimbot::toggle = a["toggle"].get<bool>();
        }

        if (p.contains("triggerbot")) {
            auto& t = p["triggerbot"];
            if (t.contains("state"))            config::triggerbot::state = t["state"].get<bool>();
            if (t.contains("fov_x"))            config::triggerbot::fov_x = t["fov_x"].get<float>();
            if (t.contains("fov_y"))            config::triggerbot::fov_y = t["fov_y"].get<float>();
            if (t.contains("shootdelay"))       config::triggerbot::shootdelay = t["shootdelay"].get<float>();
            if (t.contains("delaybetweenshots"))config::triggerbot::delaybetweenshots = t["delaybetweenshots"].get<float>();
            if (t.contains("key"))              config::triggerbot::key = t["key"].get<int>();
            if (t.contains("toggle"))           config::triggerbot::toggle = t["toggle"].get<bool>();
        }

        if (p.contains("settings")) {
            auto& s = p["settings"];
            if (s.contains("outlinecolor"))
                config::outlinecolor = static_cast<config::outlinecolors>(
                    static_cast<int>(parse_outline_color(s["outlinecolor"].get<std::string>()))
                    );
            if (s.contains("recoil_control"))
                config::aimbot::recoilcontrolsystem::state = s["recoil_control"].get<bool>();
        }

        config::check_and_save();
    }

    inline json build_config_snapshot() {
        std::lock_guard<std::mutex> lock(g_config_mutex);

        std::string oc_str;
        switch (static_cast<int>(config::outlinecolor)) {
        case 1:  oc_str = "red";    break;
        case 2:  oc_str = "yellow"; break;
        default: oc_str = "purple"; break;
        }

        return {
            {"aimbot", {
                {"state",    config::aimbot::state},
                {"fov_x",    config::aimbot::fov_x},
                {"fov_y",    config::aimbot::fov_y},
                {"speed",    config::aimbot::speed},
                {"offset_y", config::aimbot::offset_y},
                {"key_1",    config::aimbot::key_1},
                {"key_2",    config::aimbot::key_2},
                {"toggle",   config::aimbot::toggle}
            }},
            {"triggerbot", {
                {"state",            config::triggerbot::state},
                {"fov_x",            config::triggerbot::fov_x},
                {"fov_y",            config::triggerbot::fov_y},
                {"shootdelay",       config::triggerbot::shootdelay},
                {"delaybetweenshots",config::triggerbot::delaybetweenshots},
                {"key",              config::triggerbot::key},
                {"toggle",           config::triggerbot::toggle}
            }},
            {"settings", {
                {"outlinecolor",   oc_str},
                {"recoil_control", config::aimbot::recoilcontrolsystem::state}
            }}
        };
    }

    class RelayClient {
    public:
        RelayClient(const std::string& server_url, const std::string& api_key)
            : m_url(server_url + "?apiKey=" + api_key + "&role=cpp")
        {
        }

        void start() {
            m_ws.setUrl(m_url);
            m_ws.setOnMessageCallback([this](const ix::WebSocketMessagePtr& msg) {
                on_message(msg);
                });
            m_ws.enableAutomaticReconnection();
            m_ws.setMinWaitBetweenReconnectionRetries(3000);
            m_ws.setMaxWaitBetweenReconnectionRetries(10000);
            m_ws.start();
        }

        void stop() {
            m_ws.stop();
            g_connected.store(false);
        }

        bool is_connected() const { return g_connected.load(); }

    private:
        void on_message(const ix::WebSocketMessagePtr& msg) {
            if (msg->type == ix::WebSocketMessageType::Error) {
                std::cout << "[-] WebSocket Hatasi: " << msg->errorInfo.reason << std::endl;
                return;
            }
            if (msg->type == ix::WebSocketMessageType::Open) {
                std::cout << "[+] Node.js Sunucusuna Baglanti Kuruldu!" << std::endl; // Bunu da ekleyelim, icimiz rahat etsin
                g_connected.store(true);
                return;
            }

            if (msg->type == ix::WebSocketMessageType::Close) {
                g_connected.store(false);
                return;
            }

            if (msg->type != ix::WebSocketMessageType::Message)
                return;

            json data;
            try {
                data = json::parse(msg->str);
            }
            catch (...) {
                return;
            }

            std::string type = data.value("type", "");

            if (type == "config_update" && data.contains("payload")) {
                apply_config_payload(data["payload"]);
            }

            if (type == "config_request") {
                json response = {
                    {"type", "config_snapshot"},
                    {"payload", build_config_snapshot()}
                };
                m_ws.send(response.dump());
            }
        }

        std::string    m_url;
        ix::WebSocket  m_ws;
    };

} // namespace remote
