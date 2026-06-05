static HWND hwnd = NULL;
static ID3D11Device* g_pd3dDevice = NULL;
static ID3D11DeviceContext* g_pd3dDeviceContext = NULL;
static IDXGISwapChain* g_pSwapChain = NULL;
static ID3D11RenderTargetView* g_mainRenderTargetView = NULL;

bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

namespace Keybind {
    static const char* keyNames[] = {
            "",
            "LButton",
            "RButton",
            "Cancel",
            "MMB",
            "Macro 1",
            "Macro 2",
            "",
            "Back",
            "Tab",
            "Reserved",
            "Reserved",
            "Clear",
            "Enter",
            "",
            "",
            "Shift",
            "CTRL",
            "Alt",
            "PsBrk",
            "Caps",
            "",
            "",
            "",
            "",
            "",
            "",
            "ESC",
            "",
            "",
            "",
            "",
            "Space",
            "Page Up",
            "Page Dn",
            "End",
            "Home",
            "Left",
            "Up",
            "Right",
            "Down",
            "Select",
            "Print",
            "Execute",
            "Prt Scr",
            "Insert",
            "Delete",
            "Help",
            "0",
            "1",
            "2",
            "3",
            "4",
            "5",
            "6",
            "7",
            "8",
            "9",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "Key A",
            "Key B",
            "Key C",
            "Key D",
            "Key E",
            "Key F",
            "Key G",
            "Key H",
            "Key I",
            "Key J",
            "Key K",
            "Key L",
            "Key M",
            "Key N",
            "Key O",
            "Key P",
            "Key Q",
            "Key R",
            "Key S",
            "Key T",
            "Key U",
            "Key V",
            "Key W",
            "Key X",
            "Key Y",
            "Key Z",
            "LWin",
            "RWin",
            "Apps",
            "",
            "",
            "Num 0",
            "Num 1",
            "Num 2",
            "Num 3",
            "Num 4",
            "Num 5",
            "Num 6",
            "Num 7",
            "Num 8",
            "Num 9",
            "Multiply",
            "Add",
            "Separator",
            "Minus",
            "Comma",
            "Divide",
            "F1",
            "F2",
            "F3",
            "F4",
            "F5",
            "F6",
            "F7",
            "F8",
            "F9",
            "F10",
            "F11",
            "F12",
            "F13",
            "F14",
            "F15",
            "F16",
            "F17",
            "F18",
            "F19",
            "F20",
            "F21",
            "F22",
            "F23",
            "F24",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "Numlock",
            "Scroll Lock",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "LShift",
            "RShift",
            "RCtrl",
            "LCtrl",
            "LAlt",
            "RAlt",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "Comma",
            "Minus",
            "Period",
            "",
            "Quote",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "",
            "Oem Key 7",
            "Multiply"
    };

    static bool Items_ArrayGetter(void* data, int idx, const char** out_text) {
        const char* const* items = (const char* const*)data;
        if (out_text)
            *out_text = items[idx];

        return true;
    }

    void Button(int* key, bool* setkey, std::string name) {
        const char* preview_value = NULL;
        if (*key >= 0 && *key < IM_ARRAYSIZE(keyNames)) {
            Items_ArrayGetter(keyNames, *key, &preview_value);
        }

        const char* key_str = xorstr("None");
        if (*setkey == true) {
            key_str = xorstr("Press key");
        }
        else if (preview_value == "") {
            key_str = xorstr("None");
            *key = 0;
        }
        else if (preview_value != NULL) {
            key_str = preview_value;
        }

        if (ImGui::Button((std::string(key_str) + xorstr("##") + name).c_str(), ImVec2(ImGui::CalcTextSize(key_str).x + 10, 23))) {
            auto now = std::chrono::high_resolution_clock::now();
            if (std::chrono::duration_cast<std::chrono::milliseconds>(now - config::keytimer).count() >= 200)
                *setkey = !*setkey;
        }
    }
}

int page = 81271;

void SetWindowBlur(HWND hwnd, bool enable) {
    struct AccentPolicy {
        int accentState;
        int accentFlags;
        int gradientColor;
        int animationId;
    };
    struct WindowCompositionAttributeData {
        int attribute;
        PVOID pData;
        ULONG dataSize;
    };
    const HMODULE user32dll = LI_FN(LoadLibraryA).get()(xorstr("user32.dll"));
    if (user32dll) {
        typedef BOOL(WINAPI* SetWindowCompositionAttributeFunc)(HWND, WindowCompositionAttributeData*);
        const SetWindowCompositionAttributeFunc SetWindowCompositionAttribute = (SetWindowCompositionAttributeFunc)LI_FN(GetProcAddress).get()(user32dll, xorstr("SetWindowCompositionAttribute"));
        if (SetWindowCompositionAttribute) {
            AccentPolicy policy = { (enable ? 3 : 0), 0, 0, 0 };
            WindowCompositionAttributeData data = { 19, &policy, sizeof(AccentPolicy) };
            SetWindowCompositionAttribute(hwnd, &data);
        }
        LI_FN(FreeLibrary).safe()(user32dll);
    }
}

int GUI() {
    LI_FN(FreeConsole)();

    static ImVec4 AccentColor = ImColor(134, 192, 116).Value;
    static ImVec2 windowSize(295, 371);

    WNDCLASSEXW wc = { sizeof(WNDCLASSEXW), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), nullptr, nullptr, nullptr, nullptr, xor_w(L"V=uixcPuU([6gSmb.#E/q81tv[.d2}"), nullptr };

    RegisterClassExW(&wc);
    hwnd = CreateWindowW(wc.lpszClassName, xor_w(L"V=uixcPuU([6gSmb.#E/q81tv[.d2}"), WS_POPUP, 300, 300, windowSize.x, windowSize.y, NULL, NULL, wc.hInstance, NULL);

    typedef HRESULT(WINAPI* PFN_DwmExtendFrameIntoClientArea)(
        HWND hWnd,
        const MARGINS* pMarInset);

    HMODULE h_dwmapi = safefunctions::_LoadLibrary(xorstr("dwmapi.dll"));
    if (!h_dwmapi)
        return 1;

    void* dwmextendframeintoclientarea_p = safefunctions::_GetProcAddress(h_dwmapi, xorstr("DwmExtendFrameIntoClientArea"));

    PFN_DwmExtendFrameIntoClientArea dwmextendframeintoclientarea =
        reinterpret_cast<PFN_DwmExtendFrameIntoClientArea>(dwmextendframeintoclientarea_p);

    if (!dwmextendframeintoclientarea)
        return 2;

    MARGINS margins = { -1 };
    dwmextendframeintoclientarea(hwnd, &margins);

    SetWindowBlur(hwnd, true);

    if (!CreateDeviceD3D(hwnd)) {
        CleanupDeviceD3D();
        LI_FN(UnregisterClassW)(wc.lpszClassName, wc.hInstance);
        return 3;
    }

    LI_FN(SetWindowPos)(hwnd, nullptr, (config::screen::width - windowSize.x) / 2, (config::screen::height - windowSize.y) / 2, 0, 0, SWP_NOSIZE);

    IMGUI_CHECKVERSION();
    ImGuiContext* context = ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;

    io.IniFilename = nullptr;
    io.LogFilename = nullptr;
    context->ConfigNavWindowingKeyNext = ImGuiKey_None;
    context->ConfigNavWindowingKeyPrev = ImGuiKey_None;

    ImFont* quicksand_20 = io.Fonts->AddFontFromMemoryTTF(font_quicksand, sizeof(font_quicksand), 20.f);
    ImFont* quicksand_21 = io.Fonts->AddFontFromMemoryTTF(font_quicksand, sizeof(font_quicksand), 21.f);
    ImFont* quicksand_22 = io.Fonts->AddFontFromMemoryTTF(font_quicksand, sizeof(font_quicksand), 22.f);
    ImFont* quicksand_26 = io.Fonts->AddFontFromMemoryTTF(font_quicksand, sizeof(font_quicksand), 26.f);

    auto* style = &ImGui::GetStyle();
    style->FrameRounding = 4.0f;
    style->FrameBorderSize = 1.0f;
    style->ScrollbarRounding = 15.0f;
    style->ScrollbarSize = 2.0f;
    style->WindowBorderSize = 0.0f;

    auto* colors = style->Colors;
    colors[ImGuiCol_Separator] = ImColor(255, 255, 255);
    colors[ImGuiCol_CheckMark] = ImColor(8, 108, 245);
    colors[ImGuiCol_SliderGrab] = ImColor(8, 108, 245);
    colors[ImGuiCol_PopupBg] = ImColor(9, 9, 10, 225);
    colors[ImGuiCol_WindowBg] = ImColor(0, 0, 0, 150);
    colors[ImGuiCol_FrameBg] = ImColor(16, 16, 16, 100);
    colors[ImGuiCol_FrameBgHovered] = ImColor(16, 16, 16, 100);
    colors[ImGuiCol_Text] = ImColor(200, 200, 200);
    colors[ImGuiCol_Button] = ImColor(16, 16, 16, 100);
    colors[ImGuiCol_ButtonHovered] = ImColor(16, 16, 16, 100);
    colors[ImGuiCol_ButtonActive] = ImColor(16, 16, 16, 100);
    colors[ImGuiCol_Border] = ImColor(240, 240, 240, 20);
    colors[ImGuiCol_ScrollbarBg] = ImColor(0, 0, 0, 0);
    colors[ImGuiCol_ModalWindowDimBg] = ImColor(11, 11, 11, 150);

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    auto last_check = std::chrono::high_resolution_clock::now();

    MSG msg;
    ZeroMemory(&msg, sizeof(msg));

    LI_FN(ShowWindow)(hwnd, SW_SHOWDEFAULT);
    LI_FN(UpdateWindow)(hwnd);

    while (msg.message != WM_QUIT) {

        while (::PeekMessage(&msg, NULL, 0U, 0U, PM_REMOVE)) {
            ::TranslateMessage(&msg);
            ::DispatchMessage(&msg);
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();

        auto* colors = style->Colors;
        colors[ImGuiCol_CheckMark] = AccentColor;
        colors[ImGuiCol_SliderGrab] = AccentColor;
        colors[ImGuiCol_ScrollbarGrab] = AccentColor;
        colors[ImGuiCol_ScrollbarGrabActive] = AccentColor;
        colors[ImGuiCol_ScrollbarGrabHovered] = AccentColor;
        colors[ImGuiCol_Header] = ImVec4(AccentColor.x, AccentColor.y, AccentColor.z, 160.f / 255.f);
        colors[ImGuiCol_HeaderHovered] = ImVec4(AccentColor.x, AccentColor.y, AccentColor.z, 210.f / 255.f);
        colors[ImGuiCol_HeaderActive] = ImVec4(AccentColor.x, AccentColor.y, AccentColor.z, 230.f / 255.f);
        colors[ImGuiCol_TextSelectedBg] = ImVec4(AccentColor.x, AccentColor.y, AccentColor.z, 0.2f);

        config::aimbot::offset_y = (config::aimbot::offset_y == -0) ? 0 : config::aimbot::offset_y;

        if (ImGui::Begin(xorstr("e786"), nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBringToFrontOnFocus)) {

            ImGui::SetWindowPos(ImVec2(0, 0));
            ImGui::SetWindowSize(windowSize);

            auto pos = ImGui::GetWindowPos();
            auto frgDraw = ImGui::GetForegroundDrawList();
            auto wndDraw = ImGui::GetWindowDrawList();
            auto bgrDraw = ImGui::GetBackgroundDrawList();

            //separator
            frgDraw->AddRectFilled(ImVec2(pos.x, pos.y + 50), ImVec2(windowSize.x, pos.y + 51), ImColor(240, 240, 240, 20));

            const char* text = xorstr("ORION");
            int textLen = strlen(text);

            ImVec4 whiteColor = ImVec4(245.f / 255.f, 245.f / 255.f, 245.f / 255.f, 1.f);

            float cursorX = 21.f;
            for (int i = 0; i < textLen; i++)
            {
                float t = (textLen > 1) ? (float)i / (float)(textLen - 1) : 0.f;

                // Lerp from AccentColor -> white
                ImVec4 letterColor = ImVec4(
                    AccentColor.x + (whiteColor.x - AccentColor.x) * t,
                    AccentColor.y + (whiteColor.y - AccentColor.y) * t,
                    AccentColor.z + (whiteColor.z - AccentColor.z) * t,
                    AccentColor.w + (whiteColor.w - AccentColor.w) * t
                );

                char letterStr[2] = { text[i], '\0' };
                wndDraw->AddText(quicksand_21, 20.f, ImVec2(cursorX, 16), ImGui::ColorConvertFloat4ToU32(letterColor), letterStr);

                cursorX += quicksand_21->CalcTextSizeA(20.f, FLT_MAX, 0.f, letterStr).x;
            }

            if (page == 81271) {
                config::load_config();
                page = 1;
            }

            if (colorbot::started == false) {
                colorbot::started = true;
                std::thread(colorbot::aimbot).detach();
                std::thread(colorbot::rcs).detach();
                std::thread(colorbot::triggerbot).detach();
                std::thread(StartHooks).detach();
                notify(xorstr("Started successfully"), 1, 3.5);
            }

            // Page Buttons
            wndDraw->AddText(quicksand_20, 20.f, ImVec2(112, 14), (page == 1 ? ImColor(200, 200, 200) : ImColor(120, 120, 120)), xorstr("Aim"));
            ImGui::SetCursorPos(ImVec2(112, 17));
            if (ImGui::InvisibleButton(xorstr("##xn1"), ImVec2(29, 16))) {
                page = 1;
            }
            wndDraw->AddText(quicksand_20, 20.f, ImVec2(151, 14), (page == 2 ? ImColor(200, 200, 200) : ImColor(120, 120, 120)), xorstr("Trigger"));
            ImGui::SetCursorPos(ImVec2(151, 17));
            if (ImGui::InvisibleButton(xorstr("##xn2"), ImVec2(57, 16))) {
                page = 2;
            }
            wndDraw->AddText(quicksand_20, 20.f, ImVec2(217, 14), (page == 3 ? ImColor(200, 200, 200) : ImColor(120, 120, 120)), xorstr("Settings"));
            ImGui::SetCursorPos(ImVec2(217, 17));
            if (ImGui::InvisibleButton(xorstr("##xn3"), ImVec2(64, 16))) {
                page = 3;
            }

            ImGui::PushFont(quicksand_21);

            if (page == 1) {
                wndDraw->AddRectFilled(ImVec2(10, 61), ImVec2(10 + 275, 61 + 300), ImColor(0, 0, 0, 100), 6);
                wndDraw->AddRect(ImVec2(10, 61), ImVec2(10 + 275, 61 + 300), ImColor(240, 240, 240, 20), 6);

                ImGui::PushFont(quicksand_22);
                ImGui::SetCursorPos(ImVec2(26, 80));
                ImGui::Checkbox(xorstr("Aimbot"), &config::aimbot::state);
                ImGui::PopFont();

                ImGui::SetCursorPos(ImVec2(26, 142));
                ImGui::SliderFloat(xorstr("Horizontal FOV"), &config::aimbot::fov_x, 10, 150, xorstr("%.f"));

                ImGui::SetCursorPos(ImVec2(26, 142 + 48));
                ImGui::SliderFloat(xorstr("Vertical FOV"), &config::aimbot::fov_y, 10, 150, xorstr("%.f"));

                ImGui::SetCursorPos(ImVec2(26, 142 + 48 + 48));
                ImGui::SliderFloat(xorstr("Aim Speed"), &config::aimbot::speed, 0.1f, 1.0f, xorstr("%.2f"));

                ImGui::SetCursorPos(ImVec2(26, 142 + 48 + 48 + 48));
                ImGui::SliderFloat(xorstr("Bone Offset"), &config::aimbot::offset_y, -7, 0, xorstr("%.f"));

                ImGui::SetCursorPos(ImVec2(26, 142 + 48 + 48 + 48 + 28));
                Keybind::Button(&config::aimbot::key_1, &config::aimbot::setkey_1, xorstr("Key 1"));

                ImGui::SameLine();
                Keybind::Button(&config::aimbot::key_2, &config::aimbot::setkey_2, xorstr("Key 2"));

                ImGui::SameLine();
                if (ImGui::Button(config::aimbot::toggle ? xorstr("Toggle") : xorstr("Hold"), ImVec2((config::aimbot::toggle ? 67 : 48), 24))) {

                    if (!config::aimbot::toggle && (config::aimbot::key_1 == VK_LBUTTON ||
                        config::aimbot::key_2 == VK_LBUTTON)) {
                        notify(xorstr("MB1 isn't supported"), 0, 3.5f);
                    }
                    else {
                        config::aimbot::toggle = !config::aimbot::toggle;
                    }

                }
            }

            if (page == 2) {
                wndDraw->AddRectFilled(ImVec2(10, 61), ImVec2(10 + 275, 61 + 300), ImColor(0, 0, 0, 100), 6);
                wndDraw->AddRect(ImVec2(10, 61), ImVec2(10 + 275, 61 + 300), ImColor(240, 240, 240, 20), 6);

                ImGui::PushFont(quicksand_22);
                ImGui::SetCursorPos(ImVec2(26, 80));
                ImGui::Checkbox(xorstr("Triggerbot"), &config::triggerbot::state);
                ImGui::PopFont();

                ImGui::SetCursorPos(ImVec2(26, 142));
                ImGui::SliderFloat(xorstr("Horizontal FOV"), &config::triggerbot::fov_x, 10, 150, xorstr("%.f"));

                ImGui::SetCursorPos(ImVec2(26, 142 + 48));
                ImGui::SliderFloat(xorstr("Vertical FOV"), &config::triggerbot::fov_y, 10, 150, xorstr("%.f"));

                ImGui::SetCursorPos(ImVec2(26, 142 + 48 + 48));
                ImGui::SliderFloat(xorstr("Shoot Delay"), &config::triggerbot::shootdelay, 0, 5, xorstr("%.f ms"));

                ImGui::SetCursorPos(ImVec2(26, 142 + 48 + 48 + 48));
                ImGui::SliderFloat(xorstr("Delay Between Shots"), &config::triggerbot::delaybetweenshots, 0, 750, xorstr("%.f ms"));

                ImGui::SetCursorPos(ImVec2(26, 142 + 48 + 48 + 48 + 28));
                Keybind::Button(&config::triggerbot::key, &config::triggerbot::setkey, xorstr("Key"));

                ImGui::SameLine();
                if (ImGui::Button(config::triggerbot::toggle ? xorstr("Toggle") : xorstr("Hold"), ImVec2((config::triggerbot::toggle ? 67 : 48), 24))) {
                    config::triggerbot::toggle = !config::triggerbot::toggle;
                }
            }

            if (page == 3) {
                wndDraw->AddRectFilled(ImVec2(10, 61), ImVec2(10 + 275, 61 + 120), ImColor(0, 0, 0, 100), 6);
                wndDraw->AddRect(ImVec2(10, 61), ImVec2(10 + 275, 61 + 120), ImColor(240, 240, 240, 20), 6);
                wndDraw->AddRectFilled(ImVec2(11, 61 + 36), ImVec2(9 + 275, 61 + 37), ImColor(240, 240, 240, 20));

                wndDraw->AddText(quicksand_22, 22.f, ImVec2(22, 69), ImColor(195, 195, 195), xorstr("User"));
                wndDraw->AddText(quicksand_22, 20.f, ImVec2(24, 106), ImColor(170, 170, 170), xorstr("Rank: Customer"));
                static const std::string expiry = std::string(auth->auth_message().c_str());
                wndDraw->AddText(quicksand_22, 20.f, ImVec2(24, 106 + 27), ImColor(170, 170, 170), (std::string(xorstr("Expiry: ")) + expiry).c_str());

                // // // // // // // // // // // // // // //

                wndDraw->AddRectFilled(ImVec2(10, 191), ImVec2(10 + 275, 191 + 120), ImColor(0, 0, 0, 100), 6);
                wndDraw->AddRect(ImVec2(10, 191), ImVec2(10 + 275, 191 + 120), ImColor(240, 240, 240, 20), 6);
                wndDraw->AddRectFilled(ImVec2(11, 191 + 36), ImVec2(9 + 275, 191 + 37), ImColor(240, 240, 240, 20));

                wndDraw->AddText(quicksand_22, 22.f, ImVec2(22, 199), ImColor(195, 195, 195), xorstr("Settings"));

                ImGui::SetCursorPos(ImVec2(24, 238));
                ImGui::PushFont(quicksand_20);
                ImGui::PushStyleColor(ImGuiCol_Text, ImColor(170, 170, 170).Value);
                ImGui::Text(xorstr("Fresnel Color:"));
                ImGui::PopStyleColor();
                ImGui::PopFont();
                ImGui::SetCursorPosX(6);
                ImGui::SameLine();

                switch (config::outlinecolor) {
                case config::outlinecolors::purple: {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImColor(135, 80, 240).Value);
                    if (ImGui::Button(xorstr("Purple"), ImVec2(85, 24))) {
                        config::outlinecolor = config::outlinecolors::red;
                    }
                    ImGui::PopStyleColor();
                    break;
                }
                case config::outlinecolors::red: {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImColor(235, 0, 40).Value);
                    if (ImGui::Button(xorstr("Red"), ImVec2(85, 24))) {
                        config::outlinecolor = config::outlinecolors::yellow;
                    }
                    ImGui::PopStyleColor();
                    break;
                }
                case config::outlinecolors::yellow: {
                    ImGui::PushStyleColor(ImGuiCol_Text, ImColor(220, 250, 0).Value);
                    if (ImGui::Button(xorstr("Yellow"), ImVec2(85, 24))) {
                        config::outlinecolor = config::outlinecolors::purple;
                    }
                    ImGui::PopStyleColor();
                    break;
                }
                }

                ImGui::PushFont(quicksand_22);
                ImGui::SetCursorPos(ImVec2(24, 238+36));
                ImGui::Checkbox(xorstr("Recoil Control"), &config::aimbot::recoilcontrolsystem::state);
                ImGui::PopFont();
            }

            if (notification.duration >= 0) {
                const char* title = notification.title.c_str();
                ImVec2 textSize = ImGui::CalcTextSize(title);
                ImVec2 notificationSize = ImVec2(textSize.x + 78, 38);
                ImVec2 notificationPos = ImVec2((windowSize.x - notificationSize.x) / 2, (windowSize.y - notificationSize.y) + 10.0f);
                notification.progress = ImLerp(notification.progress, (notification.duration > 1.0 ? 1.0 : -1.0), 0.1);
                notificationPos.y -= notificationSize.y * notification.progress;
                ImDrawList* drawList = ImGui::GetForegroundDrawList();
                drawList->AddRectFilled(notificationPos, notificationPos + notificationSize, ImColor(16, 16, 16, 218), 30.f);
                drawList->AddRect(notificationPos, notificationPos + notificationSize, ImColor(100, 100, 100, 38), 30.f);
                drawList->AddCircleFilled(notificationPos + ImVec2(19, 19), 18.0f, ImColor(30, 30, 30, 222));
                ImVec4 bgColor((ImColor)notification.getStyleColor());
                drawList->AddCircleFilled(notificationPos + ImVec2(19, 19), 8, ImColor(bgColor), 600);
                bgColor.w = 60 / 255.f;
                drawList->AddCircle(notificationPos + ImVec2(19, 19), 9, ImColor(bgColor), 600);
                bgColor.w = 40 / 255.f;
                drawList->AddCircle(notificationPos + ImVec2(19, 19), 10, ImColor(bgColor), 600);
                bgColor.w = 20 / 255.f;
                drawList->AddCircle(notificationPos + ImVec2(19, 19), 11, ImColor(bgColor), 600);
                bgColor.w = 10 / 255.f;
                drawList->AddCircle(notificationPos + ImVec2(19, 19), 12, ImColor(bgColor), 600);
                bgColor.w = 5 / 255.f;
                drawList->AddCircle(notificationPos + ImVec2(19, 19), 13, ImColor(bgColor), 600);
                ImVec2 textPos = ImVec2(notificationPos.x + (notificationSize.x - textSize.x) / 2, notificationPos.y + (notificationSize.y - textSize.y) / 2);
                drawList->AddText(textPos + ImVec2(18, -1), ImColor(250, 250, 250, 220), title);
                notification.duration -= ImGui::GetIO().DeltaTime;
            }

            config::check_and_save();

            ImGui::SetMouseCursor(ImGui::IsAnyItemHovered() ? 7 : 0);

            ImGui::PopFont();

            ImGui::End();
        }

        ImGui::Render();

        const float color[4] = { 0, 0, 0, 0 };
        g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, NULL);
        g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, color);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());

        g_pSwapChain->Present(1, 0);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();

    CleanupDeviceD3D();
    LI_FN(DestroyWindow)(hwnd);
    LI_FN(UnregisterClassW)(wc.lpszClassName, wc.hInstance);

    return 0;
}

bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0, };

    if (D3D11CreateDeviceAndSwapChain(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext) != S_OK)
        return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = NULL; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = NULL; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = NULL; }
}

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, NULL, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = NULL; }
}

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;

    switch (msg)
    {
    case WM_CLOSE:
        _EXIT();
        return 0;
    case WM_SIZE:
        return 0;
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;
        break;
    case WM_DESTROY:
        _EXIT();
        return 0;
    case WM_NCHITTEST:
    {
        auto pos = ImGui::GetMousePos();

        bool drag_area_1 = (pos.x >= 0 && pos.x <= 105 &&
            pos.y >= 0 && pos.y <= 50);

        bool drag_area_2 = (pos.y >= 0 && pos.y <= 17); // infinite X

        if (drag_area_1 || drag_area_2)
        {
            LRESULT hit = DefWindowProc(hWnd, msg, wParam, lParam);
            return (hit == HTCLIENT) ? HTCAPTION : hit;
        }
        break;
    }
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}