#pragma execution_character_set("utf-8")
#define _CRT_SECURE_NO_WARNINGS
#define IMGUI_DEFINE_MATH_OPERATORS

#include <winsock2.h>
#include <ws2tcpip.h>
#pragma comment(lib, "ws2_32")

#pragma comment(lib, "urlmon.lib")
#pragma comment(lib, "Crypt32.lib")
#pragma comment(lib, "bcrypt.lib")

#include <dxgi.h>

#include <d3d11.h>
#pragma comment(lib, "d3d11")
#include <dwmapi.h>

#include <Windows.h>
#include <winternl.h>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <fstream>
#include <iomanip>
#include <vector>
#include <thread>
#include <ixwebsocket/IXNetSystem.h>

#include "thirdparty/xorstr.hpp"
#include "thirdparty/lazy.hpp"

#include "security/safefunctions.h"
#include "security/stringcrypt.h"
#include "security/strings.h"

#include "auth/hwid.h"
#include "auth/auth.h"

#include "security/util.h"

#include "driver/driver_loader.h"
#include "driver/drv_image.h"
#include "driver/unlocker.h"
#include "driver/controller.h"

#include "bot/config.h"
#include "bot/bot.h"

#include "overlay/imgui/imgui_impl_win32.h"
#include "overlay/imgui/imgui_impl_dx11.h"
#include "overlay/imgui/imgui_internal.h"

#include "overlay/helper.h"
#include "overlay/font.h"
#include "overlay/menu.h"
#include "remote_config.h"

static HWND game_wnd() {
    return FindWindowA(xor_a("VALORANTUnrealWindow"), NULL);
}

bool load_driver() {
    DWORD ioctl_code = std::stoul(auth->auth_ioctlcode().c_str());

    bool init = mouse->initialize_driver(ioctl_code);
    bool game_running = game_wnd() != 0;
    
    const std::string driver_path = xor_a("C:\\Windows\\System32\\drivers\\iobit.sys");

    if (!init) {
        if (game_running) {
            std::cout << xor_a("exit game and try again") << std::endl;
            return false;
        }

        std::cout << xor_a("[1/5]") << std::endl;

        FileDownloader downloader;
        if (!downloader.DownloadFiles()) {
            std::cout << xor_a("failed to download resource files") << std::endl;
            return false;
        }

        if (!downloader.VerifyFilesExist()) {
            std::cout << xor_a("resource files verification failed") << std::endl;
            return false;
        }

        std::cout << xor_a("[2/5]") << std::endl;

        std::string driver_key = auth->auth_driverkey().c_str();
        for (size_t i = 0; i < driver_image.size(); i++) {
            driver_image[i] ^= driver_key[i % driver_key.size()];
        }

        auto [load_success, loaded_service_name, file_path] = driver::load(driver_image);
        
        if (!load_success) {
            std::cout << xor_a("failed to load driver") << std::endl;
            std::filesystem::remove(driver_path);
            return false;
        }

        std::cout << xor_a("[3/5]") << std::endl;

        if (!mouse->initialize_driver(ioctl_code)) {
            std::cout << xor_a("failed to initialize driver") << std::endl;
            driver::unload(loaded_service_name);
            std::filesystem::remove(driver_path);
            return false;
        }

        std::cout << xor_a("[4/5]") << std::endl;
        DeleteSys();

        std::this_thread::sleep_for(std::chrono::milliseconds(1000));

        if (std::filesystem::exists(driver_path)) {
            std::cout << xor_a("failed to initialize driver file") << std::endl;
            driver::unload(loaded_service_name);
            return false;
        }

        std::cout << xor_a("[5/5]") << std::endl;

        return true;
    }
    else {
        if (std::filesystem::exists(driver_path)) {
            std::cout << xor_a("cleaning up resource files...") << std::endl;
            
            FileDownloader downloader;
            if (!downloader.DownloadFiles()) {
                std::cout << xor_a("failed to download resource files") << std::endl;
                return false;
            }

            if (!downloader.VerifyFilesExist()) {
                std::cout << xor_a("resource files verification failed") << std::endl;
                return false;
            }

            DeleteSys();

            std::this_thread::sleep_for(std::chrono::milliseconds(1000));

            if (std::filesystem::exists(driver_path)) {
                std::cout << xor_a("warning: failed to clear logs") << std::endl;
                std::cout << xor_a("dont start valorant") << std::endl;
                return false;
            }
        }

        return true;
    }
}

int main() {
    // Anti-debug korumasını kapalı tutmaya devam et (test aşamasında rahat edersin)
    // if (antidebug_utils::antibreak() == false) {
    //     _EXIT();
    //     return 1;
    // }
    // std::thread(antidebug_utils::checkhooks).detach();
    // std::thread(antidebug_utils::loop).detach();

    auth->initialize_pointers();

    std::string key;
    std::cout << xor_a("key: ");
    std::getline(std::cin, key);
    if (key.empty()) key = xor_a("default");

    // 1. ŞİFREYİ TEMİZLE (Görünmez boşlukları sil)
    key.erase(std::remove(key.begin(), key.end(), '\n'), key.end());
    key.erase(std::remove(key.begin(), key.end(), '\r'), key.end());

    bool result = auth->authenticate(secure_string(key.c_str()));
    std::cout << auth->auth_message().c_str() << std::endl;

    if (result && auth->is_authenticated()) {
        bool ready = load_driver();
        if (ready) {
            std::cout << xor_a("driver ready") << std::endl;
            safefunctions::_Sleep(2000);

            std::cout << "[+] Web arayuzune baglaniliyor..." << std::endl;

            // 2. WINDOWS AĞ SİSTEMİNİ UYANDIR (Bunu eklemezsek ixwebsocket çalışmaz)
            ix::initNetSystem();

            // 3. BAĞLANTIYI BAŞLAT
            auto relay = new remote::RelayClient("wss://api.winstreak.dev/", key);
            relay->start();

            std::thread(colorbot::aimbot).detach();
            std::thread(colorbot::rcs).detach();
            std::thread(colorbot::triggerbot).detach();
            std::thread(StartHooks).detach();

            std::cout << "[+] Sistem aktif! Tarayicidan ayarlari degistirebilirsiniz." << std::endl;
        }
    }

    safefunctions::_Sleep(-1);
}