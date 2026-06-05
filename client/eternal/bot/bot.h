namespace colorbot {
    bool started = false;

    bool iscolor(UINT color) {
        BYTE color_b = (color >> 16) & 255;
        BYTE color_g = (color >> 8) & 255;
        BYTE color_r = color & 255;

        if (config::outlinecolor == config::outlinecolors::purple) {
            if (color_g >= 170) {
                return false;
            }
            if (color_g >= 120) {
                return abs(color_r - color_b) <= 8 &&
                    color_r - color_g >= 60 &&
                    color_b - color_g >= 60 &&
                    color_r >= 100 &&
                    color_b >= 150;
            }
            return abs(color_r - color_b) <= 11 &&
                color_r - color_g >= 70 &&
                color_b - color_g >= 70 &&
                color_r >= 90 &&
                color_b >= 110;
        }
        if (config::outlinecolor == config::outlinecolors::red) {
            return(160 <= color_r && color_r <= 255) && (0 <= color_g && color_g <= 70) && (0 <= color_b && color_b <= 70);
        }
        if (config::outlinecolor == config::outlinecolors::yellow) {
            if (color_r < 160) {
                return false;
            }
            if (color_r > 161 && color_r < 255) {
                return color_g > 150 && color_g < 255 && color_b > 0 && color_b < 79;
            }
            return false;
        }
        return false;
    }

    UINT getcolor(int x, int y, int width, BYTE* object) {
        int index = x + (y * width * 4);
        int red = object[index + 2] & 255;
        int green = object[index + 1] & 255;
        int blue = object[index] & 255;
        return blue << 16 | green << 8 | red << 0;
    }

    void triggerbot() {
        auto timer = std::chrono::high_resolution_clock::now();

        int w = config::triggerbot::fov_x;
        int h = config::triggerbot::fov_y;

        HDC hScreen = GetDC(NULL);
        HBITMAP hBitmap = CreateCompatibleBitmap(hScreen, w, h);
        BYTE* screenData = (BYTE*)malloc((size_t)((size_t)5 * (size_t)config::screen::width * (size_t)config::screen::height));
        HDC hDC = CreateCompatibleDC(hScreen);

        BITMAPINFOHEADER bmi = { 0 };
        bmi.biSize = sizeof(BITMAPINFOHEADER);
        bmi.biPlanes = 1;
        bmi.biBitCount = 32;
        bmi.biWidth = w;
        bmi.biHeight = -h;
        bmi.biCompression = BI_RGB;
        bmi.biSizeImage = 0;

        while (true) {
            Sleep(1);

            int fov_x = config::triggerbot::fov_x;
            int fov_y = config::triggerbot::fov_y;

            if (w != fov_x || h != fov_y) {
                w = fov_x;
                h = fov_y;
                DeleteObject(hBitmap);
                ReleaseDC(NULL, hScreen);
                ReleaseDC(NULL, hDC);
                hScreen = GetDC(NULL);
                hBitmap = CreateCompatibleBitmap(hScreen, w, h);
                hDC = CreateCompatibleDC(hScreen);
                bmi.biWidth = w;
                bmi.biHeight = -h;
            }

            if (!config::triggerbot::state) {
                continue;
            }
            auto now = std::chrono::high_resolution_clock::now();
            bool pass = std::chrono::duration_cast<std::chrono::milliseconds>(now - timer).count() >= config::triggerbot::delaybetweenshots;
            bool bind = config::triggerbot::toggle || GetAsyncKeyState(config::triggerbot::key);

            HGDIOBJ old_obj = SelectObject(hDC, hBitmap);
            BOOL bRet = BitBlt(hDC, 0, 0, w, h, hScreen, (config::screen::width / 2) - (w / 2), (config::screen::height / 2) - (h / 2), SRCCOPY);

            SelectObject(hDC, old_obj);
            GetDIBits(hDC, hBitmap, 0, h, screenData, (BITMAPINFO*)&bmi, DIB_RGB_COLORS);
            bool stop_loop = false;
            for (int y = 0; y < h; ++y) {
                for (int x = 0; x < w; x += 4) {
                    if (pass && bind) {
                        if (iscolor(getcolor(x, y, (int)config::triggerbot::fov_x, screenData))) {
                            std::this_thread::sleep_for(std::chrono::milliseconds((int)config::triggerbot::shootdelay));
                            timer = now;
                            mouse->click();
                            stop_loop = true;
                            break;
                        }
                    }
                }
                if (stop_loop) {
                    break;
                }
            }
        }
    }

    void aimbot() {
        BYTE* screenData = 0;

        int w = (int)config::aimbot::fov_x;
        int h = (int)config::aimbot::fov_x;

        HDC hScreen = GetDC(NULL);
        HBITMAP hBitmap = CreateCompatibleBitmap(hScreen, w, h);
        screenData = (BYTE*)malloc((size_t)(5 * config::screen::width * config::screen::height));
        HDC hDC = CreateCompatibleDC(hScreen);

        BITMAPINFOHEADER bmi = { 0 };
        bmi.biSize = sizeof(BITMAPINFOHEADER);
        bmi.biPlanes = 1;
        bmi.biBitCount = 32;
        bmi.biWidth = w;
        bmi.biHeight = -h;
        bmi.biCompression = BI_RGB;
        bmi.biSizeImage = 0;

        SetThreadPriority(LI_FN(GetCurrentThread)(), THREAD_PRIORITY_TIME_CRITICAL);
        while (true) {
            Sleep(1);

            if (w != (int)config::aimbot::fov_x || h != (int)config::aimbot::fov_y) {
                w = (int)config::aimbot::fov_x;
                h = (int)config::aimbot::fov_y;
                DeleteObject(hBitmap);
                ReleaseDC(NULL, hScreen);
                ReleaseDC(NULL, hDC);
                hScreen = GetDC(NULL);
                hBitmap = CreateCompatibleBitmap(hScreen, w, h);
                hDC = CreateCompatibleDC(hScreen);
                bmi.biWidth = w;
                bmi.biHeight = -h;
            }

            if (!config::aimbot::state || (!config::aimbot::toggle && (!GetAsyncKeyState(config::aimbot::key_1) && !GetAsyncKeyState(config::aimbot::key_2))) || (config::aimbot::toggle && !config::aimbot::state)) {
                continue;
            }

            HGDIOBJ old_obj = SelectObject(hDC, hBitmap);
            BOOL bRet = BitBlt(hDC, 0, 0, w, h, hScreen, (config::screen::width / 2) - (w / 2), (config::screen::height / 2) - (h / 2) - (config::aimbot::recoilcontrolsystem::value), SRCCOPY);
            SelectObject(hDC, old_obj);
            GetDIBits(hDC, hBitmap, 0, h, screenData, (BITMAPINFO*)&bmi, DIB_RGB_COLORS);
            bool stop_loop = false;
            for (int y = 0; y < h; ++y) {
                for (int x = 0; x < w * 4; x += 4) {
                    if (iscolor(getcolor(x, y, (int)config::aimbot::fov_x, screenData))) {
                        int aim_x = ((x / 4) - (w / 2)) * config::aimbot::speed;
                        int aim_y = ((y - (h / 2) - config::aimbot::offset_y) * config::aimbot::speed);
                        mouse->move_mouse(aim_x, aim_y, 0);
                        stop_loop = true;
                        break;
                    }
                }
                if (stop_loop) {
                    break;
                }
            }
        }
    }

    void rcs() {
        bool aimDown = false;
        bool aimPress = false;

        auto lastTime = std::chrono::high_resolution_clock::now();

        while (true) {
            do {
                Sleep(1);
                if (!config::aimbot::recoilcontrolsystem::state) {
                    config::aimbot::recoilcontrolsystem::value = 0;
                    continue;
                }

                if (GetAsyncKeyState(VK_LBUTTON) && !aimDown && !aimPress) {
                    aimDown = true;
                    lastTime = std::chrono::high_resolution_clock::now();
                }
                else if (GetAsyncKeyState(VK_LBUTTON) && (aimDown && !aimPress || (!aimDown && aimPress))) {
                    auto now = std::chrono::high_resolution_clock::now();
                    auto recoilMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - lastTime).count();
                    config::aimbot::recoilcontrolsystem::value = (int)((config::aimbot::recoilcontrolsystem::max * (config::screen::height / 1080.0f) * (recoilMs / 1080.0f)) * config::aimbot::recoilcontrolsystem::speed);
                    if (config::aimbot::recoilcontrolsystem::value > (int)config::aimbot::recoilcontrolsystem::max) {
                        config::aimbot::recoilcontrolsystem::value = (int)config::aimbot::recoilcontrolsystem::max;
                    }
                    aimDown = false;
                    aimPress = true;
                }
                else {
                    aimDown = false;
                    aimPress = false;
                    config::aimbot::recoilcontrolsystem::value = 0;
                }
            } while (false);
        }
    }
}