//
// Created by gustavo on 15/12/2026.
//
#include "nq-api/webview/webview.hpp"
#include "nq-api/exceptions/webview/webview-exceptions.hpp"

NQ_UI::WebView::WebView(const NQ_CONFIGS::WebView& config) {
    webview = WEBKIT_WEB_VIEW(webkit_web_view_new());

    g_signal_connect(
        webview,
        "load-changed",
        G_CALLBACK(+[](WebKitWebView*, WebKitLoadEvent event, gpointer) {
            std::cout << "Load event: " << event << std::endl;
        }),
        nullptr
    );

    g_signal_connect(
        webview,
        "load-failed",
        G_CALLBACK(+[](WebKitWebView*, WebKitLoadEvent, const gchar* uri,
                       GError* error, gpointer) -> gboolean {
            std::cerr << "Load failed: "
                      << uri << " - "
                      << error->message << std::endl;
            return FALSE;
        }),
        nullptr
    );

    if (config.url.has_value() && config.filepath.has_value()) {
        throw NQ_EXCEPTIONS::WebView::ToManyOptionsException("You can't specify the 'url' and 'filepath' parameters together.");
    }
    else if (config.url.has_value()) {
        std::cout << "URL: " << config.url.value() << std::endl;
        webkit_web_view_load_uri(webview, config.url.value().c_str());
    }
    else if (config.filepath.has_value()) {
        webkit_web_view_load_uri(webview, Glib::filename_to_uri(config.filepath.value()).c_str());
    }
}

void NQ_UI::WebView::loadFile(const std::string& filepath) {
    if (!webview) {
        throw NQ_EXCEPTIONS::WebView::NoWebViewFoundException("No WebView found :(");
    }

    webkit_web_view_load_uri(webview, Glib::filename_to_uri(filepath).c_str());
}

void NQ_UI::WebView::loadURL(const std::string& url) {
    if (!webview) {
        throw NQ_EXCEPTIONS::WebView::NoWebViewFoundException("No WebView found :(");
    }

    webkit_web_view_load_uri(webview, url.c_str());
}

GtkWidget *NQ_UI::WebView::get_widget() const {
    return GTK_WIDGET(webview);
}
