#ifndef NQ_APP_WEBVIEW2_CALLBACK_HPP
#define NQ_APP_WEBVIEW2_CALLBACK_HPP

#include <WebView2.h>
#include <wrl/client.h>

#include <atomic>
#include <type_traits>
#include <utility>

namespace NQ_UI::Windows {
    template<typename Interface>
    struct WebView2InterfaceId;

    template<>
    struct WebView2InterfaceId<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler> {
        static constexpr GUID value{0x4e8a3389, 0xc9d8, 0x4bd2, {0xb6, 0xb5, 0x12, 0x4f, 0xee, 0x6c, 0xc1, 0x4d}};
    };

    template<>
    struct WebView2InterfaceId<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler> {
        static constexpr GUID value{0x6c4819f3, 0xc9b7, 0x4260, {0x81, 0x27, 0xc9, 0xf5, 0xbd, 0xe7, 0xf6, 0x8c}};
    };

    template<>
    struct WebView2InterfaceId<ICoreWebView2SourceChangedEventHandler> {
        static constexpr GUID value{0x3c067f9f, 0x5388, 0x4772, {0x8b, 0x48, 0x79, 0xf7, 0xef, 0x1a, 0xb3, 0x7c}};
    };

    template<>
    struct WebView2InterfaceId<ICoreWebView2NavigationStartingEventHandler> {
        static constexpr GUID value{0x9adbe429, 0xf36d, 0x432b, {0x9d, 0xdc, 0xf8, 0x88, 0x1f, 0xbd, 0x76, 0xe3}};
    };

    template<>
    struct WebView2InterfaceId<ICoreWebView2NavigationCompletedEventHandler> {
        static constexpr GUID value{0xd33a35bf, 0x1c49, 0x4f98, {0x93, 0xab, 0x00, 0x6e, 0x05, 0x33, 0xfe, 0x1c}};
    };

    template<>
    struct WebView2InterfaceId<ICoreWebView2WebMessageReceivedEventHandler> {
        static constexpr GUID value{0x57213f19, 0x00e6, 0x49fa, {0x8e, 0x07, 0x89, 0x8e, 0xa0, 0x1e, 0xcb, 0xd2}};
    };

    template<>
    struct WebView2InterfaceId<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler> {
        static constexpr GUID value{0xb99369f3, 0x9b11, 0x47b5, {0xbc, 0x6f, 0x8e, 0x78, 0x95, 0xfc, 0xea, 0x17}};
    };

    template<typename Interface>
    class WebView2CallbackBase : public Interface {
    public:
        HRESULT STDMETHODCALLTYPE QueryInterface(REFIID interface_id, void** object) override {
            if (!object) return E_POINTER;
            *object = nullptr;
            if (!IsEqualIID(interface_id, IID_IUnknown) &&
                !IsEqualIID(interface_id, WebView2InterfaceId<Interface>::value)) {
                return E_NOINTERFACE;
            }
            *object = static_cast<Interface*>(this);
            AddRef();
            return S_OK;
        }

        ULONG STDMETHODCALLTYPE AddRef() override {
            return references.fetch_add(1, std::memory_order_relaxed) + 1;
        }

        ULONG STDMETHODCALLTYPE Release() override {
            const ULONG remaining = references.fetch_sub(1, std::memory_order_acq_rel) - 1;
            if (remaining == 0) delete this;
            return remaining;
        }

    protected:
        virtual ~WebView2CallbackBase() = default;

    private:
        std::atomic<ULONG> references{1};
    };

    template<typename Interface, typename Callable>
    class WebView2Callback;

    template<typename Callable>
    class WebView2Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler, Callable> final
        : public WebView2CallbackBase<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler> {
    public:
        explicit WebView2Callback(Callable callable) : callable(std::move(callable)) {}
        HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, ICoreWebView2Environment* environment) override {
            return callable(result, environment);
        }

    private:
        Callable callable;
    };

    template<typename Callable>
    class WebView2Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler, Callable> final
        : public WebView2CallbackBase<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler> {
    public:
        explicit WebView2Callback(Callable callable) : callable(std::move(callable)) {}
        HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, ICoreWebView2Controller* controller) override {
            return callable(result, controller);
        }

    private:
        Callable callable;
    };

    template<typename Callable>
    class WebView2Callback<ICoreWebView2SourceChangedEventHandler, Callable> final
        : public WebView2CallbackBase<ICoreWebView2SourceChangedEventHandler> {
    public:
        explicit WebView2Callback(Callable callable) : callable(std::move(callable)) {}
        HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* webview, ICoreWebView2SourceChangedEventArgs* args) override {
            return callable(webview, args);
        }

    private:
        Callable callable;
    };

    template<typename Callable>
    class WebView2Callback<ICoreWebView2NavigationStartingEventHandler, Callable> final
        : public WebView2CallbackBase<ICoreWebView2NavigationStartingEventHandler> {
    public:
        explicit WebView2Callback(Callable callable) : callable(std::move(callable)) {}
        HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* webview, ICoreWebView2NavigationStartingEventArgs* args) override {
            return callable(webview, args);
        }

    private:
        Callable callable;
    };

    template<typename Callable>
    class WebView2Callback<ICoreWebView2NavigationCompletedEventHandler, Callable> final
        : public WebView2CallbackBase<ICoreWebView2NavigationCompletedEventHandler> {
    public:
        explicit WebView2Callback(Callable callable) : callable(std::move(callable)) {}
        HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* webview, ICoreWebView2NavigationCompletedEventArgs* args) override {
            return callable(webview, args);
        }

    private:
        Callable callable;
    };

    template<typename Callable>
    class WebView2Callback<ICoreWebView2WebMessageReceivedEventHandler, Callable> final
        : public WebView2CallbackBase<ICoreWebView2WebMessageReceivedEventHandler> {
    public:
        explicit WebView2Callback(Callable callable) : callable(std::move(callable)) {}
        HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* webview, ICoreWebView2WebMessageReceivedEventArgs* args) override {
            return callable(webview, args);
        }

    private:
        Callable callable;
    };

    template<typename Callable>
    class WebView2Callback<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler, Callable> final
        : public WebView2CallbackBase<ICoreWebView2AddScriptToExecuteOnDocumentCreatedCompletedHandler> {
    public:
        explicit WebView2Callback(Callable callable) : callable(std::move(callable)) {}
        HRESULT STDMETHODCALLTYPE Invoke(HRESULT result, LPCWSTR script_id) override {
            return callable(result, script_id);
        }

    private:
        Callable callable;
    };

    template<typename Interface, typename Callable>
    Microsoft::WRL::ComPtr<Interface> makeWebViewCallback(Callable&& callable) {
        Microsoft::WRL::ComPtr<Interface> result;
        result.Attach(new WebView2Callback<Interface, std::decay_t<Callable>>(std::forward<Callable>(callable)));
        return result;
    }
}

#endif // NQ_APP_WEBVIEW2_CALLBACK_HPP