class antidebug_utils {
public:
    static void loop() {
        while (auth->is_authenticated() == false) {
            BOOL bCheckRemoteDebuggerPresent = FALSE;
            CheckRemoteDebuggerPresent(safefunctions::_GetCurrentProcess(), &bCheckRemoteDebuggerPresent);
            if (bCheckRemoteDebuggerPresent == TRUE) {
                _EXIT();
            }

            if (IsDebuggerPresent() == TRUE) {
                _EXIT();
            }

            if (antidebug_utils::hardware_breakpoints()) {
                _EXIT();
            }

            safefunctions::_Sleep(2000);
        }
    }
#define SCAN_HOOK(address)\
    do {\
        for (size_t i = 0; i <= 6; i++) {\
            if (*((BYTE*)(address) + i) == (BYTE)(0xE9)) {\
                _EXIT(); \
                return;\
            }\
        }\
    } while (0)
    static void checkhooks() {
        while (true) {
            if (auth->is_authenticated() == false) {
                SCAN_HOOK(send);
                SCAN_HOOK(recv);
                SCAN_HOOK(connect);
                SCAN_HOOK(GetCurrentThread);
                SCAN_HOOK(GetProcAddress);

                //SCAN_HOOK(antibreak);
                //SCAN_HOOK(hardware_breakpoints);
                //SCAN_HOOK(loop);
            }


            //SCAN_HOOK(Sleep);
            //SCAN_HOOK(DeviceIoControl);

            //SCAN_HOOK(stringcrypt::encryption_key);
            //SCAN_HOOK(stringcrypt::encrypt);
            //SCAN_HOOK(stringcrypt::decrypt);

            SCAN_HOOK(safefunctions::_connect);
            SCAN_HOOK(safefunctions::_exit);
            SCAN_HOOK(safefunctions::_time);
            //mouse->IOCTL_MOUSE_MOVE = auth::driver_key;
            safefunctions::_Sleep(1500);
        }
    }
    static bool antibreak() {
        HMODULE h_ntdll = safefunctions::_GetModuleHandle(xorstr("ntdll.dll"));

        if (!h_ntdll)
            return false;

        PVOID p_dbg_break_point = safefunctions::_GetProcAddress(h_ntdll, xorstr("DbgBreakPoint"));
        PVOID p_dbg_user_break_point = safefunctions::_GetProcAddress(h_ntdll, xorstr("DbgUserBreakPoint"));

        if (!p_dbg_break_point || !p_dbg_user_break_point)
            return false;

        DWORD dw_old_protect;
        BOOL vp_res = VirtualProtect(p_dbg_break_point, 1, PAGE_EXECUTE_READWRITE, &dw_old_protect);

        *reinterpret_cast<PBYTE>(p_dbg_break_point) = static_cast<BYTE>(0xC3);
        *reinterpret_cast<PBYTE>(p_dbg_user_break_point) = static_cast<BYTE>(0xC3);

        return true;
    }
    static inline BOOL hardware_breakpoints() {
        PCONTEXT ctx = PCONTEXT(VirtualAlloc(NULL, sizeof(ctx), MEM_COMMIT, PAGE_READWRITE));
        if (ctx != NULL) {
            RtlSecureZeroMemory(ctx, sizeof(CONTEXT));
            ctx->ContextFlags = CONTEXT_DEBUG_REGISTERS;
            if (GetThreadContext(GetCurrentThread(), ctx) == NULL) {
                return TRUE;
            }
            if (ctx->Dr0 != 0 || ctx->Dr1 != 0 || ctx->Dr2 != 0 || ctx->Dr3 != 0) {
                return TRUE;
            }
            else {
                return FALSE;
            }
        }
        return true;
    }
};