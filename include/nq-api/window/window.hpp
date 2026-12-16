//
// Created by gustavo on 15/12/2026.
//

#ifndef NQ_APP_WINDOW_HPP
#define NQ_APP_WINDOW_HPP

#include <gtkmm.h>

namespace NQ_CONFIGS {
    struct Window {
        unsigned int width = 600;
        unsigned int height = 400;

        std::string title = "NQ-UI";
    };
}

namespace NQ_UI {
    class Window: public Gtk::Window {
    public:
        Window(const NQ_CONFIGS::Window& config, GtkWidget* webview);
    private:
        Gtk::Box container;
    };
}

#endif //NQ_APP_WINDOW_HPP
