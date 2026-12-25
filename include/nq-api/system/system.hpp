//
// Created by gustavo on 22/12/2026.
//

#ifndef NQ_APP_SYSTEM_HPP
#define NQ_APP_SYSTEM_HPP

#include <string>
#include <gtkmm/widget.h>

namespace NQ_UI {
    class System {
    public:
        /**
         * Return a boolean value that represents if the system is using dark mode.
         * @return A boolean value that represents if the system is using dark mode.
         */
        static bool use_dark_mode();

        /**
         * Return the current accent color from the system, in the RGBA CSS style.
         * @param widget You app window.
         * @return The current accent color in RGBA CSS style.
         */
        static std::string get_accent_color(Gtk::Widget& widget);
    };
}

#endif //NQ_APP_SYSTEM_HPP