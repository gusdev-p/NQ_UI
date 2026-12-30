#include "nq-api/system/system.hpp"

#include "win_utils.hpp"

#include <dwmapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <winreg.h>

#include <cstdlib>
#include <iomanip>
#include <sstream>
#include <vector>

#include "nq-api/window/window.hpp"

namespace {
    std::string knownFolderPath(REFKNOWNFOLDERID folder) {
        PWSTR path = nullptr;
        if (FAILED(SHGetKnownFolderPath(folder, KF_FLAG_DEFAULT, nullptr, &path)) || !path) {
            if (path) CoTaskMemFree(path);
            return {};
        }
        try {
            const std::string result = NQ_UI::Windows::toUtf8(path);
            CoTaskMemFree(path);
            return result;
        } catch (...) {
            CoTaskMemFree(path);
            return {};
        }
    }
}

bool NQ_APP::System::use_dark_mode() {
    DWORD apps_use_light_theme = 1;
    DWORD size = sizeof(apps_use_light_theme);
    const LSTATUS result = RegGetValueW(
        HKEY_CURRENT_USER,
        L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
        L"AppsUseLightTheme",
        RRF_RT_REG_DWORD,
        nullptr,
        &apps_use_light_theme,
        &size
    );
    return result == ERROR_SUCCESS && apps_use_light_theme == 0;
}

std::string NQ_APP::System::get_accent_color(NQ_UI::Window&) {
    DWORD color = 0;
    BOOL opaque = FALSE;
    if (FAILED(DwmGetColorizationColor(&color, &opaque))) return {};

    const unsigned int red = (color >> 16) & 0xff;
    const unsigned int green = (color >> 8) & 0xff;
    const unsigned int blue = color & 0xff;
    const unsigned int alpha = opaque ? 0xff : ((color >> 24) & 0xff);
    std::ostringstream result;
    result << "rgba(" << red << ", " << green << ", " << blue << ", "
           << std::fixed << std::setprecision(3) << (static_cast<double>(alpha) / 255.0) << ")";
    return result.str();
}

std::string NQ_APP::System::get_home_directory() {
    return knownFolderPath(FOLDERID_Profile);
}

std::string NQ_APP::System::get_config_directory() {
    return knownFolderPath(FOLDERID_RoamingAppData);
}

std::string NQ_APP::System::get_cache_directory() {
    return knownFolderPath(FOLDERID_LocalAppData);
}

std::string NQ_APP::System::get_temp_directory() {
    DWORD capacity = MAX_PATH;
    for (;;) {
        std::vector<wchar_t> path(capacity, L'\0');
        const DWORD length = GetTempPathW(capacity, path.data());
        if (!length) return {};
        if (length < capacity) {
            try {
                return NQ_UI::Windows::toUtf8(path.data());
            } catch (...) {
                return {};
            }
        }
        capacity = length + 1;
    }
}

void NQ_APP::System::open_url(const std::string& url) {
    if (url.empty()) return;
    const auto target = NQ_UI::Windows::toWide(url);
    ShellExecuteW(nullptr, L"open", target.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}