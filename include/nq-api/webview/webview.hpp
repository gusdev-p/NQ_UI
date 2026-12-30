//
// Created by gustavo on 15/12/2026.
//

#ifndef NQ_APP_WEBVIEW_HPP
#define NQ_APP_WEBVIEW_HPP

#include <memory>
#include <optional>
#include <string>
#include <vector>
#ifndef _WIN32
#include <gtkmm.h>
#include <webkit/webkit.h>
#endif

#include "nq-api/event/events.hpp"
#include "nq-api/api/api.hpp"
#include "nq-api/webview/json_traductor.hpp"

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

        // if true, browser console operations will be displayed in the app console. Usually used for debug.
        bool print_console = true;
    };
}

namespace NQ_UI {
    /**
     * Represents the entire WebView.
     * @param config The config array provided by NQ_CONFIGS, for default values use an empty one.
     * @note Use platform-specific native APIs to configure the underlying widget when needed.
     */
    class WebView {
    public:
        WebView(const NQ_CONFIGS::WebView& config);
        ~WebView();

        /**
         * Return the native WebView widget handle for the current platform.
         * @return A GtkWidget pointer on Linux or an opaque native handle on Windows.
         */
#ifdef _WIN32
        void* get_widget() const;
#else
        GtkWidget* get_widget() const;
#endif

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

        void setAPI(const NQ_UI::API& api);

        /**
         * Sends JSON-serializable data to JavaScript as a CustomEvent on window.
         * @param channel The event name listened to with window.addEventListener.
         * @param infos A supported scalar, vector, string-keyed map, or return type.
         */
        template<typename T>
        void send(const std::string& channel, const T& infos) {
            sendJSON(channel, NQ_JSON::encodeValue(infos));
        }

        NQ_EVENT::Event<std::string> onURLChange;
        NQ_EVENT::Event<std::string, bool> onPageLoaded;
        NQ_EVENT::Event<std::string, std::string> onPageFailed;
    private:
#ifdef _WIN32
        friend class Window;
        struct Impl;
        static void attachWidget(void* widget, void* parent);
        void sendJSON(const std::string& channel, const std::string& json);
        std::unique_ptr<Impl> impl;
#else
        static void handleIPCMessage(
            WebKitUserContentManager* manager,
            JSCValue* message,
            WebKitScriptMessageReply* reply,
            gpointer data
        );

        void sendJSON(const std::string& channel, const std::string& json);

        WebKitWebView* webview;
        bool pageFailed = false;
        bool apiInstalled = false;
        gulong ipcSignalId = 0;
        std::string ipcHandlerName;
        std::shared_ptr<API> api;
        WebKitUserScript* ipcScript = nullptr;
#endif
    };
}

#endif //NQ_APP_WEBVIEW_HPP
