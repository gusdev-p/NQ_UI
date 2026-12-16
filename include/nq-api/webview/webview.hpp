//
// Created by gustavo on 15/12/2026.
//

#ifndef NQ_APP_WEBVIEW_HPP
#define NQ_APP_WEBVIEW_HPP

#include <gtkmm.h>
#include <webkit/webkit.h>
#include <optional>

namespace NQ_CONFIGS {
    struct WebView {
        std::optional<std::string> url;
        std::optional<std::string> filepath;
    };
}

namespace NQ_UI {
    class WebView {
    public:
        WebView(const NQ_CONFIGS::WebView& config);

        GtkWidget* get_widget() const;

        void loadFile(const std::string& filepath);
        void loadURL(const std::string& url);
    private:
        WebKitWebView* webview;
    };
}

#endif //NQ_APP_WEBVIEW_HPP
