namespace config {
    auto keytimer = std::chrono::high_resolution_clock::now();

    enum class outlinecolors {
        purple = 0,
        red = 1,
        yellow = 2
    };

    outlinecolors outlinecolor = outlinecolors::purple;
    int offset_x = 1;

    namespace screen {
        int width = GetSystemMetrics(SM_CXSCREEN);
        int height = GetSystemMetrics(SM_CYSCREEN);
    }

    namespace aimbot {
        bool setkey_1 = false;
        bool setkey_2 = false;

        bool state = false;
        float fov_x = 45;
        float fov_y = 45;
        float speed = 0.4f;
        float offset_y = -1;

        int key_1 = 0;
        int key_2 = 0;
        bool toggle = false;

        namespace recoilcontrolsystem {
            bool state = true;
            float speed = 1.5f;
            float max = 40;
            int value = 2;
        }
    }

    namespace triggerbot {
        bool setkey = false;

        bool state = false;
        float fov_x = 5;
        float fov_y = 5;
        float shootdelay = 0;
        float delaybetweenshots = 200;

        int key = 0;
        bool toggle = false;
    }

    // --- Config persistence ---

    static std::string get_config_path() {
        char userProfile[MAX_PATH];
        LI_FN(GetEnvironmentVariableA).get()(xorstr("USERPROFILE"), userProfile, MAX_PATH);
        return std::string(userProfile) + xorstr("\\cfg.dat");
    }

    static void save_config() {
        std::string path = get_config_path();
        std::ofstream file(path);
        if (!file.is_open()) return;

        file << (int)outlinecolor << ","
             << offset_x << ","
             << (int)aimbot::state << ","
             << aimbot::fov_x << ","
             << aimbot::fov_y << ","
             << aimbot::speed << ","
             << aimbot::offset_y << ","
             << aimbot::key_1 << ","
             << aimbot::key_2 << ","
             << (int)aimbot::toggle << ","
             << (int)aimbot::recoilcontrolsystem::state << ","
             << aimbot::recoilcontrolsystem::speed << ","
             << aimbot::recoilcontrolsystem::max << ","
             << (int)triggerbot::state << ","
             << triggerbot::fov_x << ","
             << triggerbot::fov_y << ","
             << triggerbot::shootdelay << ","
             << triggerbot::delaybetweenshots << ","
             << triggerbot::key << ","
             << (int)triggerbot::toggle;

        file.close();
    }

    static void load_config() {
        std::string path = get_config_path();
        std::ifstream file(path);
        if (!file.is_open()) return;

        std::string line;
        if (!std::getline(file, line)) { file.close(); return; }
        file.close();

        std::stringstream ss(line);
        std::string token;
        int idx = 0;

        while (std::getline(ss, token, ',')) {
            switch (idx) {
                case 0:  outlinecolor = (outlinecolors)std::stoi(token); break;
                case 1:  offset_x = std::stoi(token); break;
                case 2:  aimbot::state = std::stoi(token) != 0; break;
                case 3:  aimbot::fov_x = std::stof(token); break;
                case 4:  aimbot::fov_y = std::stof(token); break;
                case 5:  aimbot::speed = std::stof(token); break;
                case 6:  aimbot::offset_y = std::stof(token); break;
                case 7:  aimbot::key_1 = std::stoi(token); break;
                case 8:  aimbot::key_2 = std::stoi(token); break;
                case 9:  aimbot::toggle = std::stoi(token) != 0; break;
                case 10: aimbot::recoilcontrolsystem::state = std::stoi(token) != 0; break;
                case 11: aimbot::recoilcontrolsystem::speed = std::stof(token); break;
                case 12: aimbot::recoilcontrolsystem::max = std::stof(token); break;
                case 13: triggerbot::state = std::stoi(token) != 0; break;
                case 14: triggerbot::fov_x = std::stof(token); break;
                case 15: triggerbot::fov_y = std::stof(token); break;
                case 16: triggerbot::shootdelay = std::stof(token); break;
                case 17: triggerbot::delaybetweenshots = std::stof(token); break;
                case 18: triggerbot::key = std::stoi(token); break;
                case 19: triggerbot::toggle = std::stoi(token) != 0; break;
            }
            idx++;
        }
    }

    // Snapshot struct to detect changes
    struct ConfigSnapshot {
        int outlinecolor;
        int offset_x;
        bool aim_state;
        float aim_fov_x, aim_fov_y, aim_speed, aim_offset_y;
        int aim_key_1, aim_key_2;
        bool aim_toggle;
        bool rcs_state;
        float rcs_speed, rcs_max;
        bool trig_state;
        float trig_fov_x, trig_fov_y, trig_shootdelay, trig_delaybetweenshots;
        int trig_key;
        bool trig_toggle;

        bool operator!=(const ConfigSnapshot& o) const {
            return outlinecolor != o.outlinecolor || offset_x != o.offset_x ||
                   aim_state != o.aim_state || aim_fov_x != o.aim_fov_x || aim_fov_y != o.aim_fov_y ||
                   aim_speed != o.aim_speed || aim_offset_y != o.aim_offset_y ||
                   aim_key_1 != o.aim_key_1 || aim_key_2 != o.aim_key_2 || aim_toggle != o.aim_toggle ||
                   rcs_state != o.rcs_state || rcs_speed != o.rcs_speed || rcs_max != o.rcs_max ||
                   trig_state != o.trig_state || trig_fov_x != o.trig_fov_x || trig_fov_y != o.trig_fov_y ||
                   trig_shootdelay != o.trig_shootdelay || trig_delaybetweenshots != o.trig_delaybetweenshots ||
                   trig_key != o.trig_key || trig_toggle != o.trig_toggle;
        }
    };

    static ConfigSnapshot take_snapshot() {
        return {
            (int)outlinecolor, offset_x,
            aimbot::state, aimbot::fov_x, aimbot::fov_y, aimbot::speed, aimbot::offset_y,
            aimbot::key_1, aimbot::key_2, aimbot::toggle,
            aimbot::recoilcontrolsystem::state, aimbot::recoilcontrolsystem::speed, aimbot::recoilcontrolsystem::max,
            triggerbot::state, triggerbot::fov_x, triggerbot::fov_y, triggerbot::shootdelay, triggerbot::delaybetweenshots,
            triggerbot::key, triggerbot::toggle
        };
    }

    static ConfigSnapshot last_snapshot = {};
    static bool snapshot_initialized = false;

    // Call this every frame to auto-save on change
    static void check_and_save() {
        ConfigSnapshot current = take_snapshot();
        if (!snapshot_initialized) {
            last_snapshot = current;
            snapshot_initialized = true;
            return;
        }
        if (current != last_snapshot) {
            save_config();
            last_snapshot = current;
        }
    }
}