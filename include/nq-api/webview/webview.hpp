//
// Created by gustavo on 15/12/2026.
//

#ifndef NQ_APP_WEBVIEW_HPP
#define NQ_APP_WEBVIEW_HPP

#include <gtkmm.h>
#include <webkit/webkit.h>
#include <optional>

#include "nq-api/event/events.hpp"

namespace NQ_CONFIGS {
    /**
     * WebView config array.
     */
    struct WebView {
        // The URL to be passed to the WebView in the constructor
        std::optional<std::string> url;
        // The filepath to be passed to the WebView in the constructor.
        std::optional<std::string> filepath;

        // if true, every time you press the right click in your mouse it will show the classic menu of browsers.
        bool context_menu = false;
    };
}

namespace NQ_UI {
    /**
     * Represents the entire WebView.
     * @param config The config array provided by NQ_CONFIGS, for default values use an empty one.
     * @note To change WebView settings, use the get_widget() function.
     */
    class WebView {
    public:
        WebView(const NQ_CONFIGS::WebView& config);

        /**
         * Return the WebView as a default GtkWidget provided by the original GTK4 library.
         * @return The WebView as GtkWidget
         * @note The return is a GObject provided by the original GTK library written in C.
         */
        GtkWidget* get_widget() const;

        /**
         * Provides a file path to the WebView display.
         * @param filepath The file path.
         */
        void loadFile(const std::string& filepath);

        /**
         * Provides an URL to the WebView display.
         * @param url The URL.
         */
        void loadURL(const std::string& url);

        NQ_EVENT::Event<std::string> onURLChange;
        NQ_EVENT::Event<std::string, bool> onPageLoaded;
        NQ_EVENT::Event<std::string, std::string> onPageFailed;
    private:
        WebKitWebView* webview;
        bool pageFailed = false;
    };
}

#endif //NQ_APP_WEBVIEW_HPP
