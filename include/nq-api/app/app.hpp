//
// Created by gustavo on 15/12/2026.
//

#ifndef NQ_APP_APP_HPP
#define NQ_APP_APP_HPP

#include <memory>
#include <string>
#ifndef _WIN32
#include <gtkmm.h>
#endif

#include "nq-api/window/window.hpp"
#include "nq-api/event/events.hpp"

/**
 * Namespace to store all config arrays for each class.
 */
namespace NQ_CONFIGS {
    /**
     * App config array.
     */
    struct App {
        // The application UUID.
        std::string uuid = "dev.gusdev-p.nq-ui";
    };
}

/**
 * Base namespace where all classes about UI management are.
 */
namespace NQ_UI {
    /**
     * Represents the NQ-UI App.
     * @param config The config array provided by NQ_CONFIGS, for default values use an empty one.
     */
#ifdef _WIN32
    class App {
#else
    class App : public Gtk::Application {
#endif
    public:
        App(const NQ_CONFIGS::App& config);
#ifdef _WIN32
        ~App();
        int run();
        int run(int argc, char** argv);
#endif

        /**
         * Receives and attach a Window into the App, allowing the UI to work.
         * @param window The NQ_UI::Window, with a NQ_UI::WebView already included.
         */
        void mount(NQ_UI::Window& window);

        /**
         * Event triggered every time your app is closed.
         * @note This event is only triggered when the main loop dies. Good to save settings before really close the app.
         */
        NQ_EVENT::Event<> onClose;

#ifdef _WIN32
        Window* main_window = nullptr;
    private:
        struct Impl;
        std::unique_ptr<Impl> impl;
#else
        Gtk::Window* main_window;
#endif

    };
}

#endif //NQ_APP_APP_HPP
