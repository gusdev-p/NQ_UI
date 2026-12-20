//
// Created by gustavo on 15/12/2026.
//
#include "nq-api/webview/webview.hpp"

#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "nq-api/exceptions/webview/webview-exceptions.hpp"
#include "nq-api/webview/json_traductor.hpp"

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

     NQ_UI::WebView::~WebView() {
         if (!webview) {
             return;
         }

         g_signal_handlers_disconnect_by_data(webview, this);
         g_signal_handlers_disconnect_by_data(webview, &onURLChange);

         WebKitUserContentManager* manager = webkit_web_view_get_user_content_manager(webview);
         if (apiInstalled) {
             if (ipcSignalId) {
                 g_signal_handler_disconnect(manager, ipcSignalId);
             }
             webkit_user_content_manager_unregister_script_message_handler(
                 manager,
                 ipcHandlerName.c_str(),
                 nullptr
             );
         }

         if (ipcScript) {
             webkit_user_content_manager_remove_script(manager, ipcScript);
             webkit_user_script_unref(ipcScript);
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

void NQ_UI::WebView::setAPI(const NQ_UI::API& api) {
    if (apiInstalled) {
        throw std::runtime_error("An API has already been attached to this WebView.");
    }

    WebKitUserContentManager* manager = webkit_web_view_get_user_content_manager(webview);
    ipcHandlerName = api.get_name();
    this->api = std::make_shared<NQ_UI::API>(api);

    const std::string signal_name = "script-message-with-reply-received::" + ipcHandlerName;
    ipcSignalId = g_signal_connect(
        manager,
        signal_name.c_str(),
        G_CALLBACK(&NQ_UI::WebView::handleIPCMessage),
        this
    );

    if (!webkit_user_content_manager_register_script_message_handler_with_reply(
        manager,
        ipcHandlerName.c_str(),
        nullptr
    )) {
        g_signal_handler_disconnect(manager, ipcSignalId);
        ipcSignalId = 0;
        this->api.reset();
        ipcHandlerName.clear();
        throw std::runtime_error("Could not register the WebView IPC message handler.");
    }

    apiInstalled = true;

    std::ostringstream bridge;
    bridge << "(function(){"
           << "const apiName=" << NQ_JSON::jsonString(ipcHandlerName) << ";"
           << "const handlerName=" << NQ_JSON::jsonString(ipcHandlerName) << ";"
           << "window.NQ=window.NQ||{};"
           << "let api=window[apiName];"
           << "if(!api||(typeof api!=='object'&&typeof api!=='function')){api={};window[apiName]=api;}"
           << "const channel=window.webkit.messageHandlers[handlerName];";

    for (const auto& method_name : this->api->get_method_names()) {
        bridge << "api[" << NQ_JSON::jsonString(method_name) << "]=(...args)=>channel.postMessage({method:"
               << NQ_JSON::jsonString(method_name) << ",args});";
    }
    bridge << "})();\n";

    std::string source = bridge.str();
    for (const auto& script : this->api->get_scripts()) {
        source += '\n';
        source += script;
    }

    ipcScript = webkit_user_script_new(
        source.c_str(),
        WEBKIT_USER_CONTENT_INJECT_TOP_FRAME,
        WEBKIT_USER_SCRIPT_INJECT_AT_DOCUMENT_START,
        nullptr,
        nullptr
    );

    webkit_user_content_manager_add_script(manager, ipcScript);
}

void NQ_UI::WebView::sendJSON(const std::string& channel, const std::string& json) {
    if (!webview) {
        throw NQ_EXCEPTIONS::WebView::NoWebViewFoundException("No WebView found :(");
    }
    if (channel.empty()) {
        throw std::invalid_argument("The event channel can't be blank.");
    }

    const std::string script = "window.dispatchEvent(new CustomEvent(" + NQ_JSON::jsonString(channel) +
                               ",{detail:JSON.parse(" + NQ_JSON::jsonString(json) + ")}));";
    webkit_web_view_evaluate_javascript(
        webview,
        script.c_str(),
        -1,
        nullptr,
        nullptr,
        nullptr,
        +[](GObject* source, GAsyncResult* result, gpointer) {
            GError* error = nullptr;
            JSCValue* value = webkit_web_view_evaluate_javascript_finish(
                WEBKIT_WEB_VIEW(source),
                result,
                &error
            );
            if (value) {
                g_object_unref(value);
            }
            if (error) {
                g_warning("Could not send an event to the WebView: %s", error->message);
                g_error_free(error);
            }
        },
        nullptr
    );
}

void NQ_UI::WebView::handleIPCMessage(
    WebKitUserContentManager*,
    JSCValue* message,
    WebKitScriptMessageReply* reply,
    gpointer data
) {
    auto* self = static_cast<NQ_UI::WebView*>(data);

    try {
        if (!self->api) {
            throw std::invalid_argument("Invalid IPC request.");
        }

        const std::string method_name = NQ_JSON::decodeMethodName(message);
        const auto argument_types = self->api->get_method_argument_types(method_name);
        const auto arguments = NQ_JSON::decodeArguments(message, method_name, argument_types);

        const auto result = self->api->call(method_name, arguments);
        const std::string result_json = NQ_JSON::encodeReturnValue(result.get());
        auto reply_value = NQ_JSON::parseJson(jsc_value_get_context(message), result_json);
        if (!reply_value) {
            throw std::runtime_error("Could not serialize the IPC response.");
        }

        webkit_script_message_reply_return_value(reply, reply_value.get());
    } catch (const std::exception& error) {
        webkit_script_message_reply_return_error_message(reply, error.what());
    } catch (...) {
        webkit_script_message_reply_return_error_message(reply, "Unknown native IPC error.");
    }
}