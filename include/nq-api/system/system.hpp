//
// Created by gustavo on 22/12/2026.
//

#ifndef NQ_APP_SYSTEM_HPP
#define NQ_APP_SYSTEM_HPP

#include <string>
#include <gtkmm/widget.h>

namespace NQ_APP {
    class System {
    public:
        /**
         * Return a boolean value that represents if the system is using dark mode.
         * @return A boolean value that represents if the system is using dark mode.
         */
        static bool use_dark_mode();

        /**
         * Return the current accent color from the system, in the RGBA CSS style.
         * @param widget Your app window.
         * @return The current accent color in RGBA CSS style.
         */
        static std::string get_accent_color(Gtk::Widget& widget);

        /**
         * Returns the path of the current user directory.
         * @return The path of the current user directory.
         */
        static std::string get_home_directory();

        /**
         * Returns the current config directory.
         * @return The current config directory.
         */
        static std::string get_config_directory();

        /**
         * Returns the default temporary directory.
         * @return The default temporary directory.
         */
        static std::string get_temp_directory();

        /**
         * Returns the default cache directory.
         * @return The default cache directory.
         */
        static std::string get_cache_directory();

        static void open_url(const std::string& url);
    };
}

#endif //NQ_APP_SYSTEM_HPP