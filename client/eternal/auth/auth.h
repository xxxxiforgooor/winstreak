class DynamicAuthState {
private:
    struct AuthData {
        uint64_t canary_start;
        char padding1[128];
        bool authenticated;
        char padding2[64];
        uint64_t auth_checksum;
        char padding3[96];
        uint64_t message_checksum;
        char padding4[32];
        uint64_t ioctlcode_checksum;
        char padding5[48];
        uint64_t driverkey_checksum;
        char padding6[72];
        uint64_t master_checksum;
        char padding7[88];
        uint64_t canary_end;
    };

    std::unique_ptr<char[]> memory_pool;
    std::unique_ptr<char[]> auth_message_pool;
    std::unique_ptr<char[]> ioctlcode_pool;
    std::unique_ptr<char[]> driverkey_pool;

    size_t pool_size;
    size_t auth_message_pool_size;
    size_t ioctlcode_pool_size;
    size_t driverkey_pool_size;

    size_t auth_offset;
    size_t message_offset;
    size_t ioctlcode_offset;
    size_t driverkey_offset;

    uint64_t xor_key1;
    uint64_t xor_key2;
    uint64_t xor_key3;
    uint64_t xor_key4;
    uint64_t master_key;
    uint64_t canary_value;

public:

    // Generate hardware-based random value (64-bit)
    uint64_t getHardwareRandom() {
        uint64_t result = 0;
        if (!safefunctions::_random(reinterpret_cast<uint8_t*>(&result), sizeof(result))) {
            return 0;
        }
        return result;
    }

    // Generate random padding sizes using hardware randomization
    size_t getRandomPadding(size_t min_size, size_t max_size) {
        if (min_size >= max_size) return min_size;

        uint64_t range = static_cast<uint64_t>(max_size - min_size);
        uint64_t random_val = getHardwareRandom();

        return min_size + static_cast<size_t>(random_val % range);
    }

    // Validate memory access bounds
    bool isValidOffset(char* pool, size_t pool_size, size_t offset, size_t required_size) {
        if (!pool || pool_size == 0) return false;
        if (offset >= pool_size) return false;
        if (offset + required_size > pool_size) return false;
        return true;
    }

    // Safe string length calculation with bounds checking
    size_t safeStrLen(char* pool, size_t pool_size, size_t offset, size_t max_len = 8192) {
        if (!isValidOffset(pool, pool_size, offset, 1)) return 0;
        
        char* start = pool + offset;
        size_t available = pool_size - offset;
        size_t limit = (available < max_len) ? available : max_len;
        
        size_t len = 0;
        while (len < limit && start[len] != '\0') {
            len++;
        }
        return len;
    }

    uint64_t calculateAuthChecksum(bool auth_state) {
        return (auth_state ? 0xDEADBEEFCAFEBABEULL : 0xCAFEBABEDEADBEEFULL) ^ xor_key1;
    }

    uint64_t calculateMessageChecksum(size_t msg_len) {
        return ((msg_len > 0 ? 0xBEEFCAFEFEEDFACEULL : 0xFEEDFACEBEEFCAFEULL) ^ xor_key2) + static_cast<uint64_t>(msg_len);
    }

    uint64_t calculateIoctlCodeChecksum(size_t ioctlcode_len) {
        return ((ioctlcode_len > 0 ? 0x123456789ABCDEF0ULL : 0xFEDCBA9876543210ULL) ^ xor_key3) + static_cast<uint64_t>(ioctlcode_len);
    }

    uint64_t calculateDriverKeyChecksum(size_t driverkey_len) {
        return ((driverkey_len > 0 ? 0x0FF1CE0BADF00D42ULL : 0xBADF00D420FF1CE0ULL) ^ xor_key4) + static_cast<uint64_t>(driverkey_len);
    }

    uint64_t calculateMasterChecksum(bool auth, size_t msg_len, size_t ioctlcode_len, size_t driverkey_len) {
        return (auth ? 0x1122334455667788ULL : 0x8877665544332211ULL) ^
            (xor_key1 ^ xor_key2 ^ xor_key3 ^ xor_key4 ^ master_key) ^
            static_cast<uint64_t>(msg_len + ioctlcode_len + driverkey_len);
    }

    AuthData* getAuthData() {
        if (!isValidOffset(memory_pool.get(), pool_size, auth_offset, sizeof(AuthData))) {
            return nullptr;
        }
        AuthData* data = reinterpret_cast<AuthData*>(memory_pool.get() + auth_offset);
        
        // Verify canary values to detect buffer overflows
        if (data->canary_start != canary_value || data->canary_end != canary_value) {
            return nullptr;
        }
        
        return data;
    }

    DynamicAuthState() {
        if (getHardwareRandom() == 0)
            _EXIT();

        xor_key1     = getHardwareRandom();
        xor_key2     = getHardwareRandom();
        xor_key3     = getHardwareRandom();
        xor_key4     = getHardwareRandom();
        master_key   = getHardwareRandom();
        canary_value = getHardwareRandom();

        size_t base_size      = sizeof(AuthData);
        size_t extra_padding  = getRandomPadding(300, 1000);
        pool_size = base_size + extra_padding;

        auth_message_pool_size  = 8192 + getRandomPadding(200, 800);
        ioctlcode_pool_size     = 1024 + getRandomPadding(100, 400);
        driverkey_pool_size     = 1024 + getRandomPadding(100, 400);

        memory_pool       = std::make_unique<char[]>(pool_size);
        auth_message_pool = std::make_unique<char[]>(auth_message_pool_size);
        ioctlcode_pool    = std::make_unique<char[]>(ioctlcode_pool_size);
        driverkey_pool    = std::make_unique<char[]>(driverkey_pool_size);

        auto clamp_offset = [](size_t off, size_t pool_sz, size_t needed) -> size_t {
            return (off + needed <= pool_sz) ? off : 0;
        };

        auth_offset      = clamp_offset(getRandomPadding(0, extra_padding / 2), pool_size, sizeof(AuthData));
        message_offset   = clamp_offset(getRandomPadding(0, 800), auth_message_pool_size, 1);
        ioctlcode_offset = clamp_offset(getRandomPadding(0, 400), ioctlcode_pool_size, 1);
        driverkey_offset = clamp_offset(getRandomPadding(0, 400), driverkey_pool_size, 1);

        auto fill_pool = [&](char* p, size_t sz) {
            for (size_t i = 0; i < sz; ++i)
                p[i] = static_cast<char>(getHardwareRandom() % 256);
        };

        fill_pool(memory_pool.get(),       pool_size);
        fill_pool(auth_message_pool.get(), auth_message_pool_size);
        fill_pool(ioctlcode_pool.get(),    ioctlcode_pool_size);
        fill_pool(driverkey_pool.get(),    driverkey_pool_size);

        auth_message_pool.get()[message_offset]   = '\0';
        ioctlcode_pool.get()[ioctlcode_offset]    = '\0';
        driverkey_pool.get()[driverkey_offset]    = '\0';

        AuthData* auth_data = reinterpret_cast<AuthData*>(memory_pool.get() + auth_offset);
        auth_data->canary_start = canary_value;
        auth_data->canary_end   = canary_value;

        updateAllChecksums(false, 0, 0, 0);
    }

    void updateAllChecksums(bool auth, size_t msg_len, size_t ioctlcode_len, size_t driverkey_len) {
        AuthData* auth_data = getAuthData();
        if (!auth_data) return;

        auth_data->authenticated         = auth;
        auth_data->auth_checksum         = calculateAuthChecksum(auth);
        auth_data->message_checksum      = calculateMessageChecksum(msg_len);
        auth_data->ioctlcode_checksum    = calculateIoctlCodeChecksum(ioctlcode_len);
        auth_data->driverkey_checksum    = calculateDriverKeyChecksum(driverkey_len);
        auth_data->master_checksum       = calculateMasterChecksum(auth, msg_len, ioctlcode_len, driverkey_len);
    }

    bool verifyIntegrity() {
        AuthData* auth_data = getAuthData();
        if (!auth_data) return false;

        size_t msg_len       = safeStrLen(auth_message_pool.get(), auth_message_pool_size, message_offset);
        size_t ioctlcode_len = safeStrLen(ioctlcode_pool.get(),    ioctlcode_pool_size,    ioctlcode_offset);
        size_t driverkey_len = safeStrLen(driverkey_pool.get(),    driverkey_pool_size,    driverkey_offset);

        int ok = 0;
        ok |= (auth_data->auth_checksum      != calculateAuthChecksum(auth_data->authenticated));
        ok |= (auth_data->message_checksum   != calculateMessageChecksum(msg_len));
        ok |= (auth_data->ioctlcode_checksum != calculateIoctlCodeChecksum(ioctlcode_len));
        ok |= (auth_data->driverkey_checksum != calculateDriverKeyChecksum(driverkey_len));
        ok |= (auth_data->master_checksum    != calculateMasterChecksum(auth_data->authenticated, msg_len, ioctlcode_len, driverkey_len));

        return ok == 0;
    }

    bool isAuthenticated() {
        return verifyIntegrity() && getAuthData() && getAuthData()->authenticated;
    }

    void setSecureString(char* pool, size_t pool_size, size_t offset, const secure_string& data) {
        if (!pool || !isValidOffset(pool, pool_size, offset, 512)) {
            return;
        }

        char* dest = pool + offset;
        const char* src = data.c_str();
        size_t len = data.size();
        size_t available = pool_size - offset;

        // Clear the destination area first (limited to available space)
        size_t clear_size = (available < 512) ? available : 512;
        std::memset(dest, 0, clear_size);

        // Copy the secure string data with bounds checking
        if (len > 0) {
            size_t copy_size = (len < 511) ? len : 511;
            if (copy_size < available) {
                std::memcpy(dest, src, copy_size);
                dest[copy_size] = '\0';
            }
        }
    }

    secure_string getSecureString(char* pool, size_t pool_size, size_t offset) {
        if (!pool || !isValidOffset(pool, pool_size, offset, 1)) {
            return secure_string();
        }

        char* src = pool + offset;
        size_t max_len = safeStrLen(pool, pool_size, offset, 511);
        
        return secure_string(src, max_len);
    }

    void setAuthMessage(const secure_string& message) {
        setSecureString(auth_message_pool.get(), auth_message_pool_size, message_offset, message);
    }

    void setIoctlCode(const secure_string& ioctlcode) {
        setSecureString(ioctlcode_pool.get(), ioctlcode_pool_size, ioctlcode_offset, ioctlcode);
    }

    void setDriverKey(const secure_string& driverkey) {
        setSecureString(driverkey_pool.get(), driverkey_pool_size, driverkey_offset, driverkey);
    }

    secure_string getAuthMessage() {
        return getSecureString(auth_message_pool.get(), auth_message_pool_size, message_offset);
    }

    secure_string getIoctlCode() {
        return getSecureString(ioctlcode_pool.get(), ioctlcode_pool_size, ioctlcode_offset);
    }

    secure_string getDriverKey() {
        return getSecureString(driverkey_pool.get(), driverkey_pool_size, driverkey_offset);
    }
};

class auth_t {
private:
    DynamicAuthState* dynamic_auth = nullptr;

    static void get_current_version(TEMPSTR& version_out) {
        constexpr auto encrypted_version = XOR_STR("1.0.0");
        XOR auth_version(encrypted_version);
        version_out = auth_version.decrypt_xor(encrypted_version);
        auth_version.clean();
    }

public:
    auth_t() {

    }

    ~auth_t() {
        if (dynamic_auth) delete dynamic_auth;
    }

    void initialize_pointers() {
        dynamic_auth = new DynamicAuthState();
    }

    // Public interface using dynamic storage
    secure_string auth_message() {
        if (!dynamic_auth) return secure_string();
        return dynamic_auth->getAuthMessage();
    }

    secure_string auth_ioctlcode() {
        if (!dynamic_auth) return secure_string();
        return dynamic_auth->getIoctlCode();
    }

    secure_string auth_driverkey() {//"e6f905d"
        if (!dynamic_auth) return secure_string();
        return dynamic_auth->getDriverKey();
    }

    bool authenticate(secure_string license)
    {
        if (!dynamic_auth) return false;

        //integrity_func();

        if (safefunctions::_WSAStartup() != 0) {
            dynamic_auth->setAuthMessage(secure_string(xor_a("Failed to initialize WSA")));
            dynamic_auth->updateAllChecksums(false, dynamic_auth->getAuthMessage().size(), 0, 0);
            return false;
        }

        SOCKET sock = safefunctions::_socket();
        if (sock == INVALID_SOCKET) {
            safefunctions::_WSACleanup();
            dynamic_auth->setAuthMessage(secure_string(xor_a("Failed to create socket")));
            dynamic_auth->updateAllChecksums(false, dynamic_auth->getAuthMessage().size(), 0, 0);
            return false;
        }

        sockaddr_in server_addr;
        constexpr auto encrypted_ip = XOR_STR("5.133.102.145");
        XOR xor_ip(encrypted_ip);
        TEMPSTR server_ip = xor_ip.decrypt_xor(encrypted_ip);
        
        if (!safefunctions::_sockInit(&server_addr, 8128, server_ip.c_str())) {
            safefunctions::_closesocket(sock);
            safefunctions::_WSACleanup();
            xor_ip.clean();
            server_ip.clear();
            dynamic_auth->setAuthMessage(secure_string(xor_a("Failed to initialize server address")));
            dynamic_auth->updateAllChecksums(false, dynamic_auth->getAuthMessage().size(), 0, 0);
            return false;
        }

        xor_ip.clean();
        server_ip.clear();

        if (safefunctions::_connect(sock, server_addr, 3) != 0) {
            safefunctions::_closesocket(sock);
            safefunctions::_WSACleanup();
            dynamic_auth->setAuthMessage(secure_string(xor_a("Failed to connect to server")));
            dynamic_auth->updateAllChecksums(false, dynamic_auth->getAuthMessage().size(), 0, 0);
            return false;
        }

        std::string* username = computer_env::get_username();
        std::string* domain_name = computer_env::get_domain_name();
        std::string* cpu_info = computer_env::cpu_info();
        std::string* gpu_info = computer_env::gpu_info();
        std::string* smbios_name = computer_env::smbios_name();
        std::string* smbios_uuid = computer_env::smbios_uuid();
        std::string* volume_id = computer_env::volume_id();
        std::string* disk_serial = computer_env::disk_serial();
        std::string* os_version = computer_env::os_version();

        //integrity_func();

        secure_string_builder builder;
        builder.reserve(4096);

        TEMPSTR client_version(xor_a("N/A"));
        this->get_current_version(client_version);

        //integrity_func();

        uint64_t nonce_val = dynamic_auth->getHardwareRandom();
        char nonce_hex[17] = {};
        snprintf(nonce_hex, sizeof(nonce_hex), xor_a("%016llx"), static_cast<unsigned long long>(nonce_val));
        safefunctions::secure_zero_memory(&nonce_val, sizeof(nonce_val));
        
        // Store nonce for later verification
        secure_string sent_nonce(nonce_hex);

        uint64_t timestamp_val = static_cast<uint64_t>(safefunctions::_time());
        char timestamp_str[21] = {};
        snprintf(timestamp_str, sizeof(timestamp_str), xor_a("%llu"), static_cast<unsigned long long>(timestamp_val));

        constexpr auto js_open        = XOR_STR("{\"action\":\"login\",\"version\":\"");
        constexpr auto js_key         = XOR_STR("\",\"key\":\"");
        constexpr auto js_hwid_open   = XOR_STR("\",\"hwid\":{\"username\":\"");
        constexpr auto js_domain      = XOR_STR("\",\"domain_name\":\"");
        constexpr auto js_cpu         = XOR_STR("\",\"cpu_info\":\"");
        constexpr auto js_gpu         = XOR_STR("\",\"gpu_info\":\"");
        constexpr auto js_smbios_name = XOR_STR("\",\"smbios_name\":\"");
        constexpr auto js_smbios_uuid = XOR_STR("\",\"smbios_uuid\":\"");
        constexpr auto js_volume      = XOR_STR("\",\"volume_id\":\"");
        constexpr auto js_disk        = XOR_STR("\",\"disk_serial\":\"");
        constexpr auto js_os          = XOR_STR("\",\"os_version\":\"");
        constexpr auto js_nonce       = XOR_STR("\"},\"nonce\":\"");
        constexpr auto js_timestamp   = XOR_STR("\",\"timestamp\":");
        constexpr auto js_close       = XOR_STR("}");

        XOR xjs_open(js_open);           TEMPSTR t_open        = xjs_open.decrypt_xor(js_open);
        XOR xjs_key(js_key);             TEMPSTR t_key         = xjs_key.decrypt_xor(js_key);
        XOR xjs_hwid(js_hwid_open);      TEMPSTR t_hwid_open   = xjs_hwid.decrypt_xor(js_hwid_open);
        XOR xjs_domain(js_domain);       TEMPSTR t_domain      = xjs_domain.decrypt_xor(js_domain);
        XOR xjs_cpu(js_cpu);             TEMPSTR t_cpu         = xjs_cpu.decrypt_xor(js_cpu);
        XOR xjs_gpu(js_gpu);             TEMPSTR t_gpu         = xjs_gpu.decrypt_xor(js_gpu);
        XOR xjs_sname(js_smbios_name);   TEMPSTR t_smbios_name = xjs_sname.decrypt_xor(js_smbios_name);
        XOR xjs_suuid(js_smbios_uuid);   TEMPSTR t_smbios_uuid = xjs_suuid.decrypt_xor(js_smbios_uuid);
        XOR xjs_volume(js_volume);       TEMPSTR t_volume      = xjs_volume.decrypt_xor(js_volume);
        XOR xjs_disk(js_disk);           TEMPSTR t_disk        = xjs_disk.decrypt_xor(js_disk);
        XOR xjs_os(js_os);               TEMPSTR t_os          = xjs_os.decrypt_xor(js_os);
        XOR xjs_nonce(js_nonce);         TEMPSTR t_nonce       = xjs_nonce.decrypt_xor(js_nonce);
        XOR xjs_ts(js_timestamp);        TEMPSTR t_timestamp   = xjs_ts.decrypt_xor(js_timestamp);
        XOR xjs_close(js_close);         TEMPSTR t_close       = xjs_close.decrypt_xor(js_close);

        secure_string auth_msg = builder
            .append(t_open.c_str())
            .append(client_version.c_str())
            .append(t_key.c_str())
            .append(license.c_str())
            .append(t_hwid_open.c_str())
            .append_and_clear(username)
            .append(t_domain.c_str())
            .append_and_clear(domain_name)
            .append(t_cpu.c_str())
            .append_and_clear(cpu_info)
            .append(t_gpu.c_str())
            .append_and_clear(gpu_info)
            .append(t_smbios_name.c_str())
            .append_and_clear(smbios_name)
            .append(t_smbios_uuid.c_str())
            .append_and_clear(smbios_uuid)
            .append(t_volume.c_str())
            .append_and_clear(volume_id)
            .append(t_disk.c_str())
            .append_and_clear(disk_serial)
            .append(t_os.c_str())
            .append_and_clear(os_version)
            .append(t_nonce.c_str())
            .append(nonce_hex)
            .append(t_timestamp.c_str())
            .append(timestamp_str)
            .append(t_close.c_str())
            .build();

        t_open.clear();        xjs_open.clean();
        t_key.clear();         xjs_key.clean();
        t_hwid_open.clear();   xjs_hwid.clean();
        t_domain.clear();      xjs_domain.clean();
        t_cpu.clear();         xjs_cpu.clean();
        t_gpu.clear();         xjs_gpu.clean();
        t_smbios_name.clear(); xjs_sname.clean();
        t_smbios_uuid.clear(); xjs_suuid.clean();
        t_volume.clear();      xjs_volume.clean();
        t_disk.clear();        xjs_disk.clean();
        t_os.clear();          xjs_os.clean();
        t_nonce.clear();       xjs_nonce.clean();
        t_timestamp.clear();   xjs_ts.clean();
        t_close.clear();       xjs_close.clean();

        safefunctions::secure_zero_memory(nonce_hex, sizeof(nonce_hex));
        safefunctions::secure_zero_memory(timestamp_str, sizeof(timestamp_str));

        client_version.clear();
        license.clear();

        secure_stringcrypt::encrypt_inplace(&auth_msg);

        //integrity_func();

        constexpr size_t BUFFER_SIZE = 8192;
        secure_string server_response;
        server_response.reserve(BUFFER_SIZE);

        {
            // Send auth message directly
            int sent_bytes = send(sock, auth_msg.c_str(), static_cast<int>(auth_msg.size()), 0);
            if (sent_bytes != static_cast<int>(auth_msg.size())) {
                safefunctions::_closesocket(sock);
                safefunctions::_WSACleanup();
                auth_msg.clear();
                sent_nonce.clear();
                dynamic_auth->setAuthMessage(secure_string(xor_a("Failed to send message")));
                dynamic_auth->updateAllChecksums(false, dynamic_auth->getAuthMessage().size(), 0, 0);
                return false;
            }

            auth_msg.clear();

            char temp_buffer[BUFFER_SIZE];
            int recv_bytes = recv(sock, temp_buffer, BUFFER_SIZE - 1, 0);
            
            if (recv_bytes <= 0) {
                safefunctions::_closesocket(sock);
                safefunctions::_WSACleanup();
                sent_nonce.clear();
                dynamic_auth->setAuthMessage(secure_string(xor_a("Failed to receive response")));
                dynamic_auth->updateAllChecksums(false, dynamic_auth->getAuthMessage().size(), 0, 0);
                return false;
            }

            temp_buffer[recv_bytes] = '\0';
            server_response.append(temp_buffer, recv_bytes);
            safefunctions::secure_zero_memory(temp_buffer, BUFFER_SIZE);

            safefunctions::_closesocket(sock);
            safefunctions::_WSACleanup();
        }

        //integrity_func();

        // Save original response before decryption in case parsing fails
        secure_string original_response(server_response.c_str(), server_response.size());

        secure_stringcrypt::decrypt_inplace(&server_response);

        constexpr auto separator = XOR_STR("\x01\x02\x03\x04\x05");
        XOR xor_separator(separator);
        TEMPSTR separator_decrypted = xor_separator.decrypt_xor(separator);

        std::vector<secure_string> response_data;
        response_data.reserve(10);

        //integrity_func();

        const char* response_str = server_response.c_str();
        size_t response_len = server_response.size();
        const char* sep_str = separator_decrypted.c_str();
        size_t sep_len = std::strlen(sep_str);

        size_t start = 0, pos = 0;

        // Parse the server response using separator
        if (response_len >= sep_len) {
            while (pos < response_len) {
                bool found_sep = false;
                for (size_t i = pos; i <= response_len - sep_len; ++i) {
                    if (std::memcmp(response_str + i, sep_str, sep_len) == 0) {
                        if (i > start) {
                            response_data.emplace_back(response_str + start, i - start);
                        }
                        start = i + sep_len;
                        pos = start;
                        found_sep = true;
                        break;
                    }
                }
                if (!found_sep) {
                    if (start < response_len) {
                        response_data.emplace_back(response_str + start, response_len - start);
                    }
                    break;
                }
            }
        }

        //integrity_func();
        
        xor_separator.clean(); separator_decrypted.clear();

        if (response_data.empty()) {
            // Use original plain response if parsing failed
            server_response.clear();
            dynamic_auth->setAuthMessage(std::move(original_response));
            dynamic_auth->updateAllChecksums(false, dynamic_auth->getAuthMessage().size(), 0, 0);
            sent_nonce.clear();
            return false;
        }

        original_response.clear();
        server_response.clear();

        //integrity_func();

        // Response type 1 (custom message): [0]="zHme7XDrBd4HxE8r74" | [1]=message
        // Response type 2 (success):        [0]="C%W=j/MfC!G*],9@--" | [1]=message | [2]=nonce | [3]=IoctlCode | [4]=DriverKey

        constexpr auto custom_str = XOR_STR("zHme7XDrBd4HxE8r74");
        XOR xor_custom(custom_str);
        TEMPSTR custom_decrypted = xor_custom.decrypt_xor(custom_str);

        constexpr auto success_str = XOR_STR("C%W=j/MfC!G*],9@--");
        XOR xor_success(success_str);
        TEMPSTR success_decrypted = xor_success.decrypt_xor(success_str);

        bool status = false;

        {
            const secure_string& first_param = response_data[0];
            const char* param_data    = first_param.c_str();
            size_t      param_len     = first_param.size();

            const char* custom_data   = custom_decrypted.c_str();
            size_t      custom_len    = std::strlen(custom_data);

            const char* success_data  = success_decrypted.c_str();
            size_t      success_len   = std::strlen(success_data);

            // Constant-time compare against both tokens simultaneously
            int cmp_custom  = static_cast<int>(param_len != custom_len);
            int cmp_success = static_cast<int>(param_len != success_len);

            size_t clen_c = (param_len < custom_len)  ? param_len : custom_len;
            size_t clen_s = (param_len < success_len) ? param_len : success_len;

            for (size_t i = 0; i < clen_c; ++i)
                cmp_custom  |= (static_cast<unsigned char>(param_data[i]) ^ static_cast<unsigned char>(custom_data[i]));

            for (size_t i = 0; i < clen_s; ++i)
                cmp_success |= (static_cast<unsigned char>(param_data[i]) ^ static_cast<unsigned char>(success_data[i]));

            xor_custom.clean();  custom_decrypted.clear();
            xor_success.clean(); success_decrypted.clear();

            if (cmp_custom == 0 && response_data.size() >= 2) {
                dynamic_auth->setAuthMessage(std::move(response_data[1]));
            } else if (cmp_success == 0 && response_data.size() >= 5) {
                // Verify nonce to prevent replay attacks
                const secure_string& received_nonce = response_data[2];
                
                // Constant-time compare nonces
                const char* sent_nonce_data = sent_nonce.c_str();
                const char* recv_nonce_data = received_nonce.c_str();
                size_t sent_nonce_len = sent_nonce.size();
                size_t recv_nonce_len = received_nonce.size();
                
                int nonce_mismatch = static_cast<int>(sent_nonce_len != recv_nonce_len);
                size_t nonce_clen = (sent_nonce_len < recv_nonce_len) ? sent_nonce_len : recv_nonce_len;
                
                for (size_t i = 0; i < nonce_clen; ++i)
                    nonce_mismatch |= (static_cast<unsigned char>(sent_nonce_data[i]) ^ static_cast<unsigned char>(recv_nonce_data[i]));
                
                if (nonce_mismatch != 0) {
                    sent_nonce.clear();
                    dynamic_auth->setAuthMessage(secure_string(xor_a("Verification failed")));
                    dynamic_auth->updateAllChecksums(false, dynamic_auth->getAuthMessage().size(), 0, 0);
                    for (auto& data : response_data) data.clear();
                    response_data.clear();
                    return false;
                }
                
                // [1]=message [2]=nonce [3]=IoctlCode [4]=DriverKey
                dynamic_auth->setAuthMessage(std::move(response_data[1]));
                dynamic_auth->setIoctlCode(std::move(response_data[3]));
                dynamic_auth->setDriverKey(std::move(response_data[4]));

                size_t v_ioctlcode_len = dynamic_auth->getIoctlCode().size();
                size_t v_driverkey_len = dynamic_auth->getDriverKey().size();

                status = (v_ioctlcode_len > 0) && (v_driverkey_len > 0);
            }
        }

        sent_nonce.clear();

        //integrity_func();

        size_t msg_len       = dynamic_auth->getAuthMessage().size();
        size_t ioctlcode_len = dynamic_auth->getIoctlCode().size();
        size_t driverkey_len = dynamic_auth->getDriverKey().size();

        dynamic_auth->updateAllChecksums(status, msg_len, ioctlcode_len, driverkey_len);

        for (auto& data : response_data)
            data.clear();

        response_data.clear();

        //integrity_func();

        return status && dynamic_auth->isAuthenticated();
    }

    bool is_authenticated() {
        if (!dynamic_auth) return false;
        return dynamic_auth->isAuthenticated();
    }
};

static auth_t* auth = new auth_t();