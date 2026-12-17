//
// Created by gustavo on 15/12/2026.
//
#include "nq-api/webview/webview.hpp"

#include <iostream>

#include "nq-api/exceptions/webview/webview-exceptions.hpp"


//constructor
NQ_UI::WebView::WebView(const NQ_CONFIGS::WebView& config) {
    webview = WEBKIT_WEB_VIEW(webkit_web_view_new());

    // onPageLoaded event support
    g_signal_connect(
        webview,
        "load-changed",
        G_CALLBACK(+[](WebKitWebView* object, WebKitLoadEvent event, gpointer data) {
            auto* self = static_cast<NQ_UI::WebView*>(data);

            if (event == WEBKIT_LOAD_STARTED) {
                self->pageFailed = false;
            }

            if (event == WEBKIT_LOAD_FINISHED && !self->pageFailed) {
                const char* uri = webkit_web_view_get_uri(object);
                self->onPageLoaded.emit(
                    uri ? std::string(uri) : "",
                    self->pageFailed
                );
            }
        }),
        this
    );

    // debug too, probably will receive an event.
    g_signal_connect(
        webview,
        "load-failed",
        G_CALLBACK((+[](WebKitWebView*, WebKitLoadEvent, const gchar* uri,
                       GError* error, gpointer data) -> gboolean {
            auto* self = static_cast<NQ_UI::WebView*>(data);

            self->pageFailed = true;

            self->onPageFailed.emit(
                uri ? std::string(uri) : "",
                error ? std::string(error->message) : "Unkown error"
            );

            return false;
        })),
        this
    );

             // onURLChange event support.
             g_signal_connect(
                 webview,
                 "notify::uri",
                 G_CALLBACK(+[](GObject* object, GParamSpec* pspec, gpointer data) {
                     auto* event = static_cast<NQ_EVENT::Event<std::string>*>(data);
                     auto* webview = WEBKIT_WEB_VIEW(object);

                     const char* url = webkit_web_view_get_uri(webview);

                     event->emit(url ? std::string(url) : "");
                 }),
                 &onURLChange
             );

             // context_menu config support.
             if (!config.context_menu) {
                 g_signal_connect(
                     webview,
                     "context-menu",
                     G_CALLBACK(+[](
                         WebKitWebView* view,
                         WebKitContextMenu* menu,
                         GdkEvent* event,
                         WebKitHitTestResult* hit_test,
                         gpointer data
                     ) -> gboolean {
                         return true;
                     }),
                     nullptr
                 );
             }

             if (config.url.has_value() && config.filepath.has_value()) {
                 throw NQ_EXCEPTIONS::WebView::ToManyOptionsException("You can't specify the 'url' and 'filepath' parameters together.");
             }

             if (config.url.has_value()) {
                 std::cout << "URL: " << config.url.value() << std::endl;
                 webkit_web_view_load_uri(webview, config.url.value().c_str());
             }
             else if (config.filepath.has_value()) {
                 webkit_web_view_load_uri(webview, Glib::filename_to_uri(config.filepath.value()).c_str());
             }
         }

// load file
void NQ_UI::WebView::loadFile(const std::string& filepath) {
    if (!webview) {
        throw NQ_EXCEPTIONS::WebView::NoWebViewFoundException("No WebView found :(");
    }

    webkit_web_view_load_uri(webview, Glib::filename_to_uri(filepath).c_str());
}

// load URL
void NQ_UI::WebView::loadURL(const std::string& url) {
    if (!webview) {
        throw NQ_EXCEPTIONS::WebView::NoWebViewFoundException("No WebView found :(");
    }

    webkit_web_view_load_uri(webview, url.c_str());
}

// get widget
GtkWidget *NQ_UI::WebView::get_widget() const {
    return GTK_WIDGET(webview);
}
