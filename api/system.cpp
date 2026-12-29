//
// Created by gustavo on 22/12/2026.
//

#include "nq-api/system/system.hpp"

#include <gtkmm.h>
#include <cstdlib>
#include <pwd.h>
#include <unistd.h>

#include "nq-api/utils/executer.hpp"

bool NQ_APP::System::use_dark_mode() {
    auto settings = Gtk::Settings::get_default();

    return settings->property_gtk_application_prefer_dark_theme();
}

std::string NQ_APP::System::get_accent_color(Gtk::Widget& widget) {
    Gdk::RGBA color;

    auto context = widget.get_style_context();

    if (context->lookup_color("accent_color", color)) {
        return color.to_string();
    } else {
        return "";
    }
}


std::string NQ_APP::System::get_home_directory() {
    const char* home = std::getenv("HOME");

    if (home && *home) {
        return home;
    }

    struct passwd* user = getpwuid(getuid());

    if (user && user->pw_dir) {
        return user->pw_dir;
    }

    return {};
}

std::string NQ_APP::System::get_config_directory() {
    const char* config = std::getenv("XDG_CONFIG_HOME");

    if (config && *config) {
        return config;
    }

    return get_home_directory() + "/.config";
}

std::string NQ_APP::System::get_cache_directory() {
    const char* cache = std::getenv("XDG_CACHE_HOME");

    if (cache && *cache) {
        return cache;
    }

    return get_home_directory() + "/.cache";
}

std::string NQ_APP::System::get_temp_directory() {
    const char* temp = std::getenv("TMPDIR");

    if (temp && *temp) {
        return temp;
    }

    return "/tmp";
}

void NQ_APP::System::open_url(const std::string &url) {
    if (url.empty()) {
        return;
    }

    pid_t pid = fork();

    if (pid == 0) {
        execlp(
            "xdg-open",
            "xdg-open",
            url.c_str(),
            nullptr
        );

        _exit(127);
    }
}
