#include "nq-api/webview/webview.hpp"

#include "win_utils.hpp"

#include <WebView2.h>
#include <objbase.h>
#include <shlwapi.h>
#include "webview2_callback.hpp"

#include <filesystem>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "nq-api/exceptions/webview/webview-exceptions.hpp"

namespace {
    constexpr wchar_t WEBVIEW_HOST_CLASS_NAME[] = L"NQ_UI_WebView2_Host";

    std::wstring fileUrl(const std::string& filepath) {
        const auto path = std::filesystem::absolute(std::filesystem::u8path(filepath)).wstring();
        DWORD capacity = 32768;
        for (;;) {
            std::vector<wchar_t> buffer(capacity, L'\0');
            DWORD length = capacity;
            const HRESULT result = UrlCreateFromPathW(path.c_str(), buffer.data(), &length, 0);
            if (result == E_POINTER && length > capacity) {
                capacity = length;
                continue;
            }
            if (FAILED(result)) {
                throw std::runtime_error(
                    NQ_UI::Windows::hresultMessage("Converting a file path to a WebView URL", result)
                );
            }
            return buffer.data();
        }
    }

    std::string sourceUri(ICoreWebView2* webview) {
        LPWSTR source = nullptr;
        const HRESULT result = webview->get_Source(&source);
        if (FAILED(result) || !source) {
            if (source) CoTaskMemFree(source);
            return {};
        }
        try {
            const std::string result = NQ_UI::Windows::toUtf8(source);
            CoTaskMemFree(source);
            return result;
        } catch (...) {
            CoTaskMemFree(source);
            throw;
        }
    }

    bool booleanProperty(const NQ_JSON::JsonValue& value, const std::string& name) {
        if (!value.isObject()) return false;
        const auto found = value.asObject().find(name);
        return found != value.asObject().end() && found->second.isBoolean() && found->second.asBoolean();
    }
}

struct NQ_UI::WebView::Impl {
    NQ_UI::WebView* owner;
    HWND host = nullptr;
    bool contextMenu = false;
    bool printConsole = true;
    bool pageFailed = false;
    bool failedBeforeNavigation = false;
    bool navigationCompleted = false;
    bool apiInstalled = false;
    bool scriptReady = false;
    bool scriptInstalling = false;
    bool scriptInstallRequested = false;
    bool consoleInstalled = false;
    bool initializationStarted = false;
    std::string pendingUrl;
    bool hasPendingUrl = false;
    std::vector<std::string> pendingScripts;
    std::shared_ptr<NQ_UI::API> api;
    std::shared_ptr<int> lifetime = std::make_shared<int>(0);
    Microsoft::WRL::ComPtr<ICoreWebView2Environment> environment;
    Microsoft::WRL::ComPtr<ICoreWebView2Controller> controller;
    Microsoft::WRL::ComPtr<ICoreWebView2> core;
    EventRegistrationToken sourceChangedToken{};
    EventRegistrationToken navigationStartingToken{};
    EventRegistrationToken navigationCompletedToken{};
    EventRegistrationToken webMessageToken{};
    bool hasSourceChangedToken = false;
    bool hasNavigationStartingToken = false;
    bool hasNavigationCompletedToken = false;
    bool hasWebMessageToken = false;

    explicit Impl(NQ_UI::WebView* owner, const NQ_CONFIGS::WebView& config) : owner(owner) {
        contextMenu = config.context_menu;
        printConsole = config.print_console;
        if (config.url.has_value() && config.filepath.has_value()) {
            throw NQ_EXCEPTIONS::WebView::ToManyOptionsException(
                "You can't specify the 'url' and 'filepath' parameters together."
            );
        }
        if (config.url) {
            pendingUrl = *config.url;
            hasPendingUrl = true;
        } else if (config.filepath) {
            pendingUrl = NQ_UI::Windows::toUtf8(fileUrl(*config.filepath).c_str());
            hasPendingUrl = true;
        }
        createHost();
    }

    ~Impl() {
        shutdown();
    }

    void createHost() {
        static const ATOM registered = [] {
            WNDCLASSEXW window_class{};
            window_class.cbSize = sizeof(window_class);
            window_class.lpfnWndProc = &Impl::hostProc;
            window_class.hInstance = GetModuleHandleW(nullptr);
            window_class.lpszClassName = WEBVIEW_HOST_CLASS_NAME;
            const ATOM result = RegisterClassExW(&window_class);
            if (!result && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
                throw std::runtime_error("Could not register the WebView2 host window class.");
            }
            return result ? result : static_cast<ATOM>(1);
        }();
        static_cast<void>(registered);

        host = CreateWindowExW(
            0,
            WEBVIEW_HOST_CLASS_NAME,
            L"",
            WS_POPUP | WS_CLIPCHILDREN | WS_CLIPSIBLINGS,
            0,
            0,
            1,
            1,
            nullptr,
            nullptr,
            GetModuleHandleW(nullptr),
            this
        );
        if (!host) throw std::runtime_error("Could not create the WebView2 host window.");
    }

    static LRESULT CALLBACK hostProc(HWND handle, UINT message, WPARAM wparam, LPARAM lparam) {
        auto* self = reinterpret_cast<Impl*>(GetWindowLongPtrW(handle, GWLP_USERDATA));
        if (message == WM_NCCREATE) {
            const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lparam);
            self = static_cast<Impl*>(create->lpCreateParams);
            self->host = handle;
            SetWindowLongPtrW(handle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }
        if (!self) return DefWindowProcW(handle, message, wparam, lparam);

        if (message == WM_SIZE) {
            self->resizeController();
            return 0;
        }
        if (message == WM_NCDESTROY) {
            SetWindowLongPtrW(handle, GWLP_USERDATA, 0);
            self->host = nullptr;
        }
        return DefWindowProcW(handle, message, wparam, lparam);
    }

    void shutdown() {
        lifetime.reset();
        if (core) {
            if (hasSourceChangedToken) core->remove_SourceChanged(sourceChangedToken);
            if (hasNavigationStartingToken) core->remove_NavigationStarting(navigationStartingToken);
            if (hasNavigationCompletedToken) core->remove_NavigationCompleted(navigationCompletedToken);
            if (hasWebMessageToken) core->remove_WebMessageReceived(webMessageToken);
        }
        if (host && IsWindow(host)) {
            SetWindowLongPtrW(host, GWLP_USERDATA, 0);
            DestroyWindow(host);
        }
        host = nullptr;
        core.Reset();
        controller.Reset();
        environment.Reset();
    }

    void attach(HWND parent) {
        if (!host || !IsWindow(host) || !parent || !IsWindow(parent)) {
            throw std::runtime_error("The WebView2 host or parent window is not valid.");
        }
        if (initializationStarted) throw std::logic_error("The WebView2 host is already attached.");

        SetLastError(ERROR_SUCCESS);
        const HWND previous_parent = SetParent(host, parent);
        if (!previous_parent && GetLastError() != ERROR_SUCCESS) {
            throw std::runtime_error("Could not attach the WebView2 host to its parent window.");
        }
        SetLastError(ERROR_SUCCESS);
        const LONG_PTR previous_style = GetWindowLongPtrW(host, GWL_STYLE);
        if (!previous_style && GetLastError() != ERROR_SUCCESS) {
            throw std::runtime_error("Could not read the WebView2 host window style.");
        }
        SetWindowLongPtrW(host, GWL_STYLE, (previous_style & ~WS_POPUP) | WS_CHILD | WS_VISIBLE);
        SetWindowPos(host, nullptr, 0, 0, 1, 1, SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);

        initializationStarted = true;
        const std::weak_ptr<int> weak_lifetime = lifetime;
        Impl* self = this;
        const HRESULT result = CreateCoreWebView2EnvironmentWithOptions(
            nullptr,
            nullptr,
            nullptr,
            NQ_UI::Windows::makeWebViewCallback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
                [weak_lifetime, self](HRESULT error, ICoreWebView2Environment* created_environment) -> HRESULT {
                    if (weak_lifetime.expired()) return S_OK;
                    if (FAILED(error) || !created_environment) {
                        self->failInitialization(FAILED(error) ? error : E_FAIL);
                        return S_OK;
                    }
                    self->environment = created_environment;
                    const HRESULT create_result = self->environment->CreateCoreWebView2Controller(
                        self->host,
                        NQ_UI::Windows::makeWebViewCallback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
                            [weak_lifetime, self](HRESULT controller_error, ICoreWebView2Controller* created_controller) -> HRESULT {
                                if (weak_lifetime.expired()) return S_OK;
                                if (FAILED(controller_error) || !created_controller) {
                                    self->failInitialization(FAILED(controller_error) ? controller_error : E_FAIL);
                                    return S_OK;
                                }
                                self->controller = created_controller;
                                const HRESULT core_result = self->controller->get_CoreWebView2(&self->core);
                                if (FAILED(core_result) || !self->core) {
                                    self->failInitialization(FAILED(core_result) ? core_result : E_FAIL);
                                    return S_OK;
                                }
                                try {
                                    self->initializeCore();
                                } catch (const std::exception& exception) {
                                    std::cerr << "Could not initialize WebView2: " << exception.what() << std::endl;
                                    self->failInitialization(E_FAIL);
                                }
                                return S_OK;
                            }
                        ).Get()
                    );
                    if (FAILED(create_result)) self->failInitialization(create_result);
                    return S_OK;
                }
            ).Get()
        );
        if (FAILED(result)) failInitialization(result);
    }

    void failInitialization(HRESULT result) {
        pageFailed = true;
        const std::string target = pendingUrl;
        const std::string error = NQ_UI::Windows::hresultMessage("WebView2 initialization", result);
        try {
            owner->onPageFailed.emit(target, error);
        } catch (...) {
            OutputDebugStringW(L"An NQ-UI page-failed callback threw during WebView2 initialization.\n");
        }
    }

    void resizeController() {
        if (!controller || !host || !IsWindow(host)) return;
        RECT bounds{};
        GetClientRect(host, &bounds);
        const HRESULT result = controller->put_Bounds(bounds);
        if (FAILED(result)) OutputDebugStringW(L"Could not update the WebView2 bounds.\n");
    }

    void initializeCore() {
        resizeController();
        controller->put_IsVisible(TRUE);

        Microsoft::WRL::ComPtr<ICoreWebView2Settings> settings;
        HRESULT result = core->get_Settings(&settings);
        if (SUCCEEDED(result) && settings) {
            result = settings->put_AreDefaultContextMenusEnabled(contextMenu ? TRUE : FALSE);
        }
        if (SUCCEEDED(result) && settings) result = settings->put_IsWebMessageEnabled(TRUE);
        if (FAILED(result)) {
            failInitialization(result);
            return;
        }

        const std::weak_ptr<int> weak_lifetime = lifetime;
        Impl* self = this;
        result = core->add_SourceChanged(
            NQ_UI::Windows::makeWebViewCallback<ICoreWebView2SourceChangedEventHandler>(
                [weak_lifetime, self](ICoreWebView2* webview, ICoreWebView2SourceChangedEventArgs*) -> HRESULT {
                    if (!weak_lifetime.expired()) {
                        try {
                            self->owner->onURLChange.emit(sourceUri(webview));
                        } catch (...) {
                            OutputDebugStringW(L"An NQ-UI URL-change callback threw an exception.\n");
                        }
                    }
                    return S_OK;
                }
            ).Get(),
            &sourceChangedToken
        );
        if (FAILED(result)) { failInitialization(result); return; }
        hasSourceChangedToken = true;

        result = core->add_NavigationStarting(
            NQ_UI::Windows::makeWebViewCallback<ICoreWebView2NavigationStartingEventHandler>(
                [weak_lifetime, self](ICoreWebView2*, ICoreWebView2NavigationStartingEventArgs*) -> HRESULT {
                    if (!weak_lifetime.expired()) {
                        self->failedBeforeNavigation = self->pageFailed;
                        self->pageFailed = false;
                        self->navigationCompleted = false;
                    }
                    return S_OK;
                }
            ).Get(),
            &navigationStartingToken
        );
        if (FAILED(result)) { failInitialization(result); return; }
        hasNavigationStartingToken = true;

        result = core->add_NavigationCompleted(
            NQ_UI::Windows::makeWebViewCallback<ICoreWebView2NavigationCompletedEventHandler>(
                [weak_lifetime, self](ICoreWebView2* webview, ICoreWebView2NavigationCompletedEventArgs* args) -> HRESULT {
                    if (weak_lifetime.expired()) return S_OK;
                    BOOL success = FALSE;
                    args->get_IsSuccess(&success);
                    std::string uri;
                    try {
                        uri = sourceUri(webview);
                    } catch (...) {
                        return S_OK;
                    }
                    if (!success) {
                        COREWEBVIEW2_WEB_ERROR_STATUS status{};
                        args->get_WebErrorStatus(&status);
                        self->pageFailed = true;
                        try {
                            self->owner->onPageFailed.emit(
                                uri,
                                "WebView2 navigation failed (WebErrorStatus " +
                                    std::to_string(static_cast<int>(status)) + ")."
                            );
                        } catch (...) {
                            OutputDebugStringW(L"An NQ-UI page-failed callback threw an exception.\n");
                        }
                        return S_OK;
                    }

                    self->navigationCompleted = true;
                    try {
                        self->owner->onPageLoaded.emit(uri, self->failedBeforeNavigation);
                    } catch (...) {
                        OutputDebugStringW(L"An NQ-UI page-loaded callback threw an exception.\n");
                    }
                    self->failedBeforeNavigation = false;
                    self->flushPendingScripts();
                    return S_OK;
                }
            ).Get(),
            &navigationCompletedToken
        );
        if (FAILED(result)) { failInitialization(result); return; }
        hasNavigationCompletedToken = true;

        result = core->add_WebMessageReceived(
            NQ_UI::Windows::makeWebViewCallback<ICoreWebView2WebMessageReceivedEventHandler>(
                [weak_lifetime, self](ICoreWebView2*, ICoreWebView2WebMessageReceivedEventArgs* args) -> HRESULT {
                    if (!weak_lifetime.expired()) self->handleMessage(args);
                    return S_OK;
                }
            ).Get(),
            &webMessageToken
        );
        if (FAILED(result)) { failInitialization(result); return; }
        hasWebMessageToken = true;

        installDocumentScript();
    }

    std::string makeDocumentScript(bool include_console) const {
        std::ostringstream script;
        if (api) {
            const std::string api_name = NQ_JSON::jsonString(api->get_name());
            script << "(()=>{if(window!==window.top||!window.chrome||!window.chrome.webview)return;"
                   << "const apiName=" << api_name << ";const bridge=window.chrome.webview;"
                   << "const pending=new Map();let sequence=0;"
                   << "bridge.addEventListener('message',event=>{const message=event.data;"
                   << "if(!message||message.__nqReply!==true)return;const item=pending.get(message.id);"
                   << "if(!item)return;pending.delete(message.id);if(Object.prototype.hasOwnProperty.call(message,'error'))"
                   << "item.reject(new Error(message.error));else item.resolve(message.result);});"
                   << "const channel={postMessage(request){const id=++sequence;return new Promise((resolve,reject)=>{"
                   << "pending.set(id,{resolve,reject});try{bridge.postMessage({__nqIPC:true,id,request});}"
                   << "catch(error){pending.delete(id);reject(error);}});}};"
                   << "window.NQ=window.NQ||{};let api=window[apiName];"
                   << "if(!api||(typeof api!=='object'&&typeof api!=='function')){api={};window[apiName]=api;}";
            for (const auto& method_name : api->get_method_names()) {
                script << "api[" << NQ_JSON::jsonString(method_name)
                       << "]=(...args)=>channel.postMessage({method:" << NQ_JSON::jsonString(method_name)
                       << ",args});";
            }
            script << "})();\n";
            for (const auto& user_script : api->get_scripts()) {
                script << user_script << '\n';
            }
        }

        if (include_console) {
            script << "(()=>{if(window!==window.top||!window.chrome||!window.chrome.webview)return;"
                   << "const bridge=window.chrome.webview;['log','info','warn','error','debug'].forEach(level=>{"
                   << "const original=console[level].bind(console);console[level]=(...values)=>{original(...values);"
                   << "try{bridge.postMessage({__nqConsole:true,level,text:values.map(value=>{"
                   << "if(typeof value==='string')return value;try{return JSON.stringify(value)}catch(_){return String(value)}}).join(' ')});}"
                   << "catch(_){}};});})();\n";
        }
        return script.str();
    }

    void installDocumentScript() {
        if (!core) return;
        if (scriptInstalling) {
            scriptInstallRequested = true;
            return;
        }
        scriptInstallRequested = false;
        if (!api && (!printConsole || consoleInstalled)) {
            scriptReady = true;
            navigatePending();
            return;
        }

        const bool include_console = printConsole && !consoleInstalled;
        const std::string source = makeDocumentScript(include_console);
        if (source.empty()) {
            scriptReady = true;
            navigatePending();
            return;
        }

        scriptReady = false;
        scriptInstalling = true;
        const std::weak_ptr<int> weak_lifetime = lifetime;
        Impl* self = this;
        const auto wide_source = NQ_UI::Windows::toWide(source);
        const HRESULT result = core->AddScriptToExecuteOnDocumentCreated(
            wide_source.c_str(),
            NQ_UI::Windows::makeWebViewCallback<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler>(
                [weak_lifetime, self, include_console](HRESULT error, PCWSTR) -> HRESULT {
                    if (weak_lifetime.expired()) return S_OK;
                    self->scriptInstalling = false;
                    if (FAILED(error)) {
                        self->failInitialization(error);
                        return S_OK;
                    }
                    if (include_console) self->consoleInstalled = true;
                    self->scriptReady = true;
                    if (self->scriptInstallRequested) {
                        try {
                            self->installDocumentScript();
                        } catch (const std::exception& exception) {
                            std::cerr << "Could not install a WebView2 script: " << exception.what() << std::endl;
                            self->failInitialization(E_INVALIDARG);
                        }
                    } else {
                        try {
                            self->navigatePending();
                        } catch (const std::exception& exception) {
                            std::cerr << "Could not start WebView2 navigation: " << exception.what() << std::endl;
                            self->failInitialization(E_INVALIDARG);
                        }
                    }
                    return S_OK;
                }
            ).Get()
        );
        if (FAILED(result)) {
            scriptInstalling = false;
            failInitialization(result);
        }
    }

    void navigatePending() {
        if (!core || !scriptReady || !hasPendingUrl) return;
        HRESULT result = E_FAIL;
        try {
            const auto target = NQ_UI::Windows::toWide(pendingUrl);
            result = core->Navigate(target.c_str());
        } catch (const std::exception& exception) {
            pageFailed = true;
            try {
                owner->onPageFailed.emit(pendingUrl, exception.what());
            } catch (...) {
                OutputDebugStringW(L"An NQ-UI page-failed callback threw during navigation.\n");
            }
            hasPendingUrl = false;
            return;
        }
        hasPendingUrl = false;
        if (FAILED(result)) {
            pageFailed = true;
            try {
                owner->onPageFailed.emit(pendingUrl, NQ_UI::Windows::hresultMessage("WebView2 navigation", result));
            } catch (...) {
                OutputDebugStringW(L"An NQ-UI page-failed callback threw during navigation.\n");
            }
        }
    }

    void execute(const std::string& script) {
        if (!core) {
            pendingScripts.emplace_back(script);
            return;
        }
        const auto wide_script = NQ_UI::Windows::toWide(script);
        const HRESULT result = core->ExecuteScript(wide_script.c_str(), nullptr);
        if (FAILED(result)) OutputDebugStringW(L"Could not execute a script in WebView2.\n");
    }

    void flushPendingScripts() {
        auto scripts = std::move(pendingScripts);
        pendingScripts.clear();
        for (const auto& script : scripts) {
            try {
                execute(script);
            } catch (...) {
                OutputDebugStringW(L"Could not flush a queued script to WebView2.\n");
            }
        }
    }

    void handleMessage(ICoreWebView2WebMessageReceivedEventArgs* args) {
        LPWSTR raw_message = nullptr;
        if (FAILED(args->get_WebMessageAsJson(&raw_message)) || !raw_message) return;
        std::string json;
        try {
            json = NQ_UI::Windows::toUtf8(raw_message);
        } catch (...) {
            CoTaskMemFree(raw_message);
            return;
        }
        CoTaskMemFree(raw_message);

        try {
            const auto message = NQ_JSON::parseJson(json);
            if (booleanProperty(message, "__nqConsole")) {
                const auto& level_value = message.at("level");
                const auto& text_value = message.at("text");
                if (level_value.isString() && text_value.isString()) {
                    std::ostream& output = level_value.asString() == "error" ? std::cerr : std::cout;
                    output << "[WebView " << level_value.asString() << "] " << text_value.asString() << std::endl;
                }
                return;
            }

            if (!message.isObject()) return;
            const auto id_found = message.asObject().find("id");
            if (id_found == message.asObject().end() || !id_found->second.isNumber()) return;
            const double id = id_found->second.asNumber();

            std::string response;
            try {
                if (!api) throw std::invalid_argument("Invalid IPC request.");
                const auto& request = message.at("request");
                const std::string method_name = NQ_JSON::decodeMethodName(request);
                const auto argument_types = api->get_method_argument_types(method_name);
                const auto arguments = NQ_JSON::decodeArguments(request, method_name, argument_types);
                const auto result = api->call(method_name, arguments);
                response = "{\"__nqReply\":true,\"id\":" + NQ_JSON::encodeValue(id) +
                           ",\"result\":" + NQ_JSON::encodeReturnValue(result.get()) + "}";
            } catch (const std::exception& error) {
                response = "{\"__nqReply\":true,\"id\":" + NQ_JSON::encodeValue(id) +
                           ",\"error\":" + NQ_JSON::jsonString(error.what()) + "}";
            } catch (...) {
                response = "{\"__nqReply\":true,\"id\":" + NQ_JSON::encodeValue(id) +
                           ",\"error\":\"Unknown native IPC error.\"}";
            }

            const auto wide_response = NQ_UI::Windows::toWide(response);
            const HRESULT result = core->PostWebMessageAsJson(wide_response.c_str());
            if (FAILED(result)) OutputDebugStringW(L"Could not post an IPC response to WebView2.\n");
        } catch (const std::exception& error) {
            std::cerr << "Could not decode a WebView2 message: " << error.what() << std::endl;
        }
    }
};

NQ_UI::WebView::WebView(const NQ_CONFIGS::WebView& config)
    : impl(std::make_unique<Impl>(this, config)) {}

NQ_UI::WebView::~WebView() = default;

void* NQ_UI::WebView::get_widget() const {
    return impl ? impl->host : nullptr;
}

void NQ_UI::WebView::attachWidget(void* widget, void* parent) {
    const HWND host = static_cast<HWND>(widget);
    if (!host) throw NQ_EXCEPTIONS::WebView::NoWebViewFoundException("No WebView found :(");
    auto* impl = reinterpret_cast<Impl*>(GetWindowLongPtrW(host, GWLP_USERDATA));
    if (!impl) throw std::runtime_error("The WebView2 host is no longer available.");
    impl->attach(static_cast<HWND>(parent));
}

void NQ_UI::WebView::loadFile(const std::string& filepath) {
    if (!impl || !impl->host) throw NQ_EXCEPTIONS::WebView::NoWebViewFoundException("No WebView found :(");
    impl->pendingUrl = Windows::toUtf8(fileUrl(filepath).c_str());
    impl->hasPendingUrl = true;
    impl->navigatePending();
}

void NQ_UI::WebView::loadURL(const std::string& url) {
    if (!impl || !impl->host) throw NQ_EXCEPTIONS::WebView::NoWebViewFoundException("No WebView found :(");
    impl->pendingUrl = url;
    impl->hasPendingUrl = true;
    impl->navigatePending();
}

void NQ_UI::WebView::setAPI(const NQ_UI::API& api) {
    if (!impl || !impl->host) throw NQ_EXCEPTIONS::WebView::NoWebViewFoundException("No WebView found :(");
    if (impl->apiInstalled) {
        throw NQ_EXCEPTIONS::WebView::TooManyAPIsToAttach("An API has already been attached to this WebView.");
    }
    impl->api = std::make_shared<NQ_UI::API>(api);
    impl->apiInstalled = true;
    if (impl->core) impl->installDocumentScript();
}

void NQ_UI::WebView::sendJSON(const std::string& channel, const std::string& json) {
    if (!impl || !impl->host) throw NQ_EXCEPTIONS::WebView::NoWebViewFoundException("No WebView found :(");
    if (channel.empty()) throw std::invalid_argument("The event channel can't be blank.");

    const std::string script = "window.dispatchEvent(new CustomEvent(" + NQ_JSON::jsonString(channel) +
                               ",{detail:JSON.parse(" + NQ_JSON::jsonString(json) + ")}));";
    if (!impl->core || !impl->navigationCompleted) {
        impl->pendingScripts.emplace_back(script);
    } else {
        impl->execute(script);
    }
}