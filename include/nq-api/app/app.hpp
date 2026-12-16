//
// Created by gustavo on 15/12/2026.
//

#ifndef NQ_APP_APP_HPP
#define NQ_APP_APP_HPP

#include <gtkmm.h>

#include "nq-api/window/window.hpp"

namespace NQ_CONFIGS {
    struct App {
        std::string uuid = "dev.gusdev-p.nq-ui";
    };
}

namespace NQ_UI {
    class App : public Gtk::Application {
    public:
        App(const NQ_CONFIGS::App& config);

        void mount(NQ_UI::Window& window);
    };
}

#endif //NQ_APP_APP_HPP
