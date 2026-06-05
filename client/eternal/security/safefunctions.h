#pragma once

#pragma warning(push)
#pragma warning(disable : 4309)
#pragma warning(disable : 4305)
namespace safefunctions {

    static void secure_zero_memory(void* ptr, size_t len) {
        volatile unsigned char* start = static_cast<volatile unsigned char*>(ptr);
        while (len--) *start++ = 0;
        if (*(volatile unsigned char*)ptr != 0) {
            *(volatile int*)nullptr = 0;
        }
        _ReadWriteBarrier();
    }

    void _Sleep(DWORD dwMs) {
        LI_FN(Sleep)(dwMs);
    }

    int _WSAStartup() {
        WSAData data;
        return WSAStartup(MAKEWORD(2, 2), &data);
    }

    int _WSACleanup() {
        return WSACleanup();
    }

    SOCKET _socket() {
        SOCKET sock = LI_FN(socket).get()(AF_INET, SOCK_STREAM, 0);

        if (sock != INVALID_SOCKET) {
            BOOL keepAlive = TRUE;
            LI_FN(setsockopt).get()(sock, SOL_SOCKET, SO_KEEPALIVE,
                (const char*)&keepAlive, sizeof(keepAlive));
        }

        return sock;
    }

    bool _sockInit(sockaddr_in* hint, u_short port, const char* ipAdr) {
        memset(hint, 0, sizeof(sockaddr_in));
        hint->sin_family = AF_INET;
        hint->sin_port = LI_FN(htons).get()(port);

        INT result = LI_FN(inet_pton).get()(AF_INET, ipAdr, &hint->sin_addr);
        if (result == 1) {
            return true;
        }

        return false;
    }

    int _connect(SOCKET sock, sockaddr_in hint, int max_retries = 3) {
        int attempt = 0;
        int last_error = 0;

        while (attempt < max_retries) {
            // Set socket to non-blocking mode for connect timeout
            u_long mode = 1;
            LI_FN(ioctlsocket).get()(sock, FIONBIO, &mode);

            // Attempt connection
            int result = LI_FN(connect).get()(sock, reinterpret_cast<sockaddr*>(&hint), sizeof(hint));

            if (result == SOCKET_ERROR) {
                int error = LI_FN(WSAGetLastError).get()();
                last_error = error;

                // WSAEWOULDBLOCK is expected for non-blocking connect
                if (error == WSAEWOULDBLOCK) {
                    // Wait for connection with timeout (decreasing timeout per retry)
                    fd_set writeSet, exceptSet;
                    FD_ZERO(&writeSet);
                    FD_ZERO(&exceptSet);
                    FD_SET(sock, &writeSet);
                    FD_SET(sock, &exceptSet);

                    timeval timeout;
                    // First attempt: 3 seconds, then 2, then 1
                    timeout.tv_sec = 3 - attempt;
                    if (timeout.tv_sec < 1) timeout.tv_sec = 1;
                    timeout.tv_usec = 0;

                    int selectResult = LI_FN(select).get()(0, NULL, &writeSet, &exceptSet, &timeout);

                    if (selectResult > 0) {
                        // Check if connection succeeded or failed
                        if (FD_ISSET(sock, &exceptSet)) {
                            result = SOCKET_ERROR;
                        }
                        else if (FD_ISSET(sock, &writeSet)) {
                            // Verify the connection is actually established
                            int optval;
                            int optlen = sizeof(optval);
                            if (LI_FN(getsockopt).get()(sock, SOL_SOCKET, SO_ERROR,
                                (char*)&optval, &optlen) == 0 && optval == 0) {
                                // Connection successful!
                                mode = 0;
                                LI_FN(ioctlsocket).get()(sock, FIONBIO, &mode);
                                return 0;
                            }
                            else {
                                result = SOCKET_ERROR;
                                last_error = optval;
                            }
                        }
                    }
                    else {
                        // Timeout or error
                        result = SOCKET_ERROR;
                    }
                }

                // Connection failed, maybe retry
                attempt++;
                if (attempt < max_retries) {
                    // Wait a bit before retry (exponential backoff: 100ms, 200ms, 400ms)
                    _Sleep(100 * (1 << (attempt - 1)));
                }
            }
            else {
                // Connection succeeded immediately
                mode = 0;
                LI_FN(ioctlsocket).get()(sock, FIONBIO, &mode);
                return 0;
            }

            // Set socket back to blocking mode before retry or return
            mode = 0;
            LI_FN(ioctlsocket).get()(sock, FIONBIO, &mode);
        }

        // All retries failed
        LI_FN(WSASetLastError).get()(last_error);
        return SOCKET_ERROR;
    }

    int _closesocket(SOCKET sock) {
        return LI_FN(closesocket).get()(sock);
    }

    HANDLE _GetCurrentProcess() {
        return LI_FN(GetCurrentProcess).get()();
    }

    HMODULE _GetModuleHandle(const char* modName) {
        return LI_FN(GetModuleHandleA).get()(modName);
    }

    HMODULE _LoadLibrary(const char* modName) {
        return LI_FN(LoadLibraryA).get()(modName);
    }

    BOOL _FreeLibrary(HMODULE hMod) {
        return LI_FN(FreeLibrary).get()(hMod);
    }

    FARPROC _GetProcAddress(HMODULE hMod, const char* procName) {
        return LI_FN(GetProcAddress).get()(hMod, procName);
    }

    __int64 _time() {
        return LI_FN(_time64).safe_cached()(NULL);
    }

    static bool rdrand64(uint64_t& out) {
        for (int i = 0; i < 10; ++i)
            if (_rdrand64_step(&out)) return true;
        return false;
    }

    bool _random(uint8_t* output, size_t size) {
        if (!output || size == 0) return false;

        uint8_t* p = output;
        while (size >= 8) {
            uint64_t v = 0;
            if (!rdrand64(v)) return false;
            memcpy(p, &v, 8);
            p += 8; size -= 8;
        }
        if (size) {
            uint64_t v = 0;
            if (!rdrand64(v)) return false;
            memcpy(p, &v, size);
        }
        return true;
    }

    void _SetConsoleTitle(const char* title) {
        LI_FN(SetConsoleTitleA).safe_cached()(title);
    }

    void _exit() {
        LI_FN(exit)(-1);
        LI_FN(TerminateProcess)(_GetCurrentProcess(), -1);
    }
}
#pragma warning(pop)

#define _EXIT() \
do { \
    safefunctions::_exit(); \
    *(volatile int*)nullptr = 0; \
    for (size_t j = 0; j < 1ULL << 20; j++) \
        reinterpret_cast<void(__fastcall*)(void*)>(malloc(1024 * 1024))(nullptr); \
} while (1)