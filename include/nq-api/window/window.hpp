//
// Created by gustavo on 15/12/2026.
//

#ifndef NQ_APP_WINDOW_HPP
#define NQ_APP_WINDOW_HPP

#include <functional>
#include <string>
#include <utility>
#ifdef _WIN32
#include <memory>
#else
#include <gtkmm.h>
#endif
#include "nq-api/event/events.hpp"

namespace NQ_CONFIGS {
    /**
     * Window config array.
     */
    struct Window {
        // The window width.
        unsigned int width = 600;
        // the window height.
        unsigned int height = 400;

        // if true, the specified size will be set as default, use false to use an automatic one.
        bool set_size = true;

        // the window title.
        std::string title = "NQ-UI";

        // a boolean value that represents if the window can resize.
        bool resizable = true;
        // a boolean value that represents if the window has a frame (the top bar with title and the buttons)
        bool frame = true;
        // a boolean value that represents if the window is a modal.
        bool modal = false;
        // a boolean value that represents if the window can be closed by the 'close button' in the top bar (frame).
        bool closable = true;
    };
}

namespace NQ_UI {
    /**
     * Represents the Window of your App. With the UI included!
     * @param config A NQ_CONFIGS config array, for default values use an empty one.
     * @note On Linux this class is a Gtk::Window; custom GTK widgets are platform-specific.
     */
#ifdef _WIN32
    class Window {
#else
    class Window: public Gtk::Window {
#endif
    public:
#ifdef _WIN32
        Window(const NQ_CONFIGS::Window& config, void* webview);
        ~Window();
        void* get_native_handle() const;
        void present();
        void close();
        void set_transient_for(Window& parent);
#else
        Window(const NQ_CONFIGS::Window& config, GtkWidget* webview);
#endif

        /**
         * Open a window with a question and buttons to confirm or deny it.
         * @param message The question to be displayed.
         * @param callback A callback that receives the boolean value that tells if the user confirmed or denied. Must return void.
         */
        void ask_permission(const std::string& message, std::function<void(bool)> callback);

        /**
         * Displays a warning message to the user.
         * @param message The warning to be displayed.
         */
        void warn(const std::string& message);

        /**
         * Event triggered every time the window is resized.
         * @warning Use it with knowledge, this event is triggered every frame.
         */
        NQ_EVENT::Event<unsigned int, unsigned int> onResize;

#ifdef _WIN32
    private:
        friend class App;
        struct Impl;
        std::unique_ptr<Impl> impl;
        void mark_as_application_window();
#else
    public:
        Gtk::Box container;
#endif
    };
}

#endif //NQ_APP_WINDOW_HPP
