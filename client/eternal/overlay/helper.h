struct notification_t {
    std::string title;
    int style;
    double duration;
    double progress;

    UINT getStyleColor() const {
        if (this->style == 0)
            return 200 << 24 | 45 << 16 | 31 << 8 | 254 << 0;
        else if (this->style == 1)
            return 200 << 24 | 10 << 16 | 201 << 8 | 54 << 0;
        else if (this->style == 2)
            return 200 << 24 | 255 << 16 | 146 << 8 | 31 << 0;

        return 0xFFFFFFFF;
    }

    notification_t(std::string title, int style, double duration)
        : title(title), style(style), duration(duration), progress(0.0f) {}
};

notification_t notification(xorstr(""), 0, -0.5);

//Error = 0, Success = 1, Info = 2
void notify(std::string title, int style, double duration) {
    notification = notification_t(title, style, duration);
}

HHOOK hKeyboardHook = NULL;
HHOOK hMouseHook = NULL;

void VkeyHandler(int vKey) {
    if (config::aimbot::toggle && (config::aimbot::key_1 == vKey || config::aimbot::key_2 == vKey)) {
        config::aimbot::state = !config::aimbot::state;
    }
    if (config::triggerbot::toggle && config::triggerbot::key == vKey) {
        config::triggerbot::state = !config::triggerbot::state;
    }

    auto now = std::chrono::high_resolution_clock::now();
    if (config::aimbot::setkey_1) {
        if (config::aimbot::toggle && vKey == VK_LBUTTON) {
            notify(xorstr("Left click is not supported with toggle mode"), 0, 4);
            config::aimbot::setkey_1 = false;
            config::keytimer = now;
            return;
        }
        config::aimbot::key_1 = (vKey == VK_ESCAPE ? 0 : vKey);
        config::aimbot::setkey_1 = false;

        if (vKey == VK_LBUTTON) {
            config::keytimer = now;
        }
    }

    if (config::aimbot::setkey_2) {
        if (config::aimbot::toggle && vKey == VK_LBUTTON) {
            notify(xorstr("Left click is not supported with toggle mode"), 0, 4);
            config::aimbot::setkey_2 = false;
            config::keytimer = now;
            return;
        }
        config::aimbot::key_2 = (vKey == VK_ESCAPE ? 0 : vKey);
        config::aimbot::setkey_2 = false;

        if (vKey == VK_LBUTTON) {
            config::keytimer = now;
        }
    }

    if (config::triggerbot::setkey) {

        if (vKey == VK_LBUTTON) {
            notify(xorstr("Left click is not supported"), 0, 4);
            config::triggerbot::setkey = false;
            return;
        }

        config::triggerbot::key = (vKey == VK_ESCAPE ? 0 : vKey);
        config::triggerbot::setkey = false;
    }
}

LRESULT CALLBACK MouseProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0) {
        MSLLHOOKSTRUCT* p = (MSLLHOOKSTRUCT*)lParam;

        if (p != NULL) {
            if (wParam == WM_LBUTTONDOWN) {
                VkeyHandler(VK_LBUTTON);
            }
            if (wParam == WM_RBUTTONDOWN) {
                VkeyHandler(VK_RBUTTON);
            }
            if (wParam == WM_MBUTTONDOWN) {
                VkeyHandler(VK_MBUTTON);
            }
            else if (wParam == WM_XBUTTONDOWN) {
                int key = GET_XBUTTON_WPARAM(p->mouseData);

                if (key == XBUTTON1)
                    VkeyHandler(VK_XBUTTON1);

                if (key == XBUTTON2)
                    VkeyHandler(VK_XBUTTON2);
            }
        }
    }
    return CallNextHookEx(hMouseHook, nCode, wParam, lParam);
}

LRESULT CALLBACK KeyboardProc(int nCode, WPARAM wParam, LPARAM lParam) {
    if (nCode >= 0 && lParam != NULL) {
        KBDLLHOOKSTRUCT* p = (KBDLLHOOKSTRUCT*)lParam;
        if (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN) {
            int key = p->vkCode;
            if ((p->flags & LLKHF_EXTENDED) != 0 && p->scanCode == 53) {
                key = VK_DIVIDE;
            }
            VkeyHandler(key);
        }
    }
    return CallNextHookEx(hKeyboardHook, nCode, wParam, lParam);
}

void StartHooks() {
    hKeyboardHook = SetWindowsHookExA(WH_KEYBOARD_LL, KeyboardProc, NULL, 0);
    hMouseHook = SetWindowsHookExA(WH_MOUSE_LL, MouseProc, NULL, 0);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);

        Sleep(50);
    }
}