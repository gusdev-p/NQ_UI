#include "nq-api/window/window.hpp"

#include "nq-api/dialog/dialog.hpp"
#include "nq-api/webview/webview.hpp"
#include "win_utils.hpp"

namespace {
    constexpr wchar_t WINDOW_CLASS_NAME[] = L"NQ_UI_Win32_Window";
}

struct NQ_UI::Window::Impl {
    NQ_UI::Window* owner;
    HWND handle = nullptr;
    HWND webview = nullptr;
    HWND transientParent = nullptr;
    bool closable = true;
    bool modal = false;
    bool parentDisabled = false;
    bool applicationWindow = false;

    explicit Impl(NQ_UI::Window* owner) : owner(owner) {}

    static LRESULT CALLBACK windowProc(HWND handle, UINT message, WPARAM wparam, LPARAM lparam) {
        Impl* self = reinterpret_cast<Impl*>(GetWindowLongPtrW(handle, GWLP_USERDATA));
        if (message == WM_NCCREATE) {
            const auto* create = reinterpret_cast<const CREATESTRUCTW*>(lparam);
            self = static_cast<Impl*>(create->lpCreateParams);
            self->handle = handle;
            SetWindowLongPtrW(handle, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        }

        if (!self) return DefWindowProcW(handle, message, wparam, lparam);

        switch (message) {
            case WM_SIZE: {
                if (self->webview && IsWindow(self->webview)) {
                    RECT bounds{};
                    GetClientRect(handle, &bounds);
                    MoveWindow(self->webview, 0, 0, bounds.right, bounds.bottom, TRUE);
                }
                try {
                    self->owner->onResize.emit(
                        static_cast<unsigned int>(LOWORD(lparam)),
                        static_cast<unsigned int>(HIWORD(lparam))
                    );
                } catch (...) {
                    OutputDebugStringW(L"An NQ-UI resize callback threw an exception.\n");
                }
                return 0;
            }
            case WM_CLOSE:
                if (self->closable) DestroyWindow(handle);
                return 0;
            case WM_DESTROY:
                if (self->applicationWindow) PostQuitMessage(0);
                return 0;
            case WM_NCDESTROY:
                if (self->parentDisabled && self->transientParent && IsWindow(self->transientParent)) {
                    EnableWindow(self->transientParent, TRUE);
                    SetActiveWindow(self->transientParent);
                    self->parentDisabled = false;
                }
                SetWindowLongPtrW(handle, GWLP_USERDATA, 0);
                self->handle = nullptr;
                return DefWindowProcW(handle, message, wparam, lparam);
            default:
                return DefWindowProcW(handle, message, wparam, lparam);
        }
    }
};

NQ_UI::Window::Window(const NQ_CONFIGS::Window& config, void* webview)
    : impl(std::make_unique<Impl>(this)) {
    static const ATOM registered = [] {
        WNDCLASSEXW window_class{};
        window_class.cbSize = sizeof(window_class);
        window_class.lpfnWndProc = &Impl::windowProc;
        window_class.hInstance = GetModuleHandleW(nullptr);
        window_class.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        window_class.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
        window_class.lpszClassName = WINDOW_CLASS_NAME;
        const ATOM result = RegisterClassExW(&window_class);
        if (!result && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            throw std::runtime_error("Could not register the NQ-UI window class.");
        }
        return result ? result : static_cast<ATOM>(1);
    }();
    static_cast<void>(registered);

    impl->closable = config.closable;
    impl->modal = config.modal;
    impl->webview = static_cast<HWND>(webview);

    DWORD style = config.frame ? WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN : WS_POPUP | WS_CLIPCHILDREN;
    if (!config.resizable) style &= ~(WS_THICKFRAME | WS_MAXIMIZEBOX);
    const DWORD extended_style = config.modal ? WS_EX_DLGMODALFRAME : 0;

    RECT bounds{0, 0, static_cast<LONG>(config.width), static_cast<LONG>(config.height)};
    if (config.set_size) AdjustWindowRectEx(&bounds, style, FALSE, extended_style);

    const auto title = Windows::toWide(config.title);
    impl->handle = CreateWindowExW(
        extended_style,
        WINDOW_CLASS_NAME,
        title.c_str(),
        style,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        config.set_size ? bounds.right - bounds.left : CW_USEDEFAULT,
        config.set_size ? bounds.bottom - bounds.top : CW_USEDEFAULT,
        nullptr,
        nullptr,
        GetModuleHandleW(nullptr),
        impl.get()
    );
    if (!impl->handle) {
        throw std::runtime_error("Could not create the NQ-UI window.");
    }

    if (!config.closable) {
        if (HMENU system_menu = GetSystemMenu(impl->handle, FALSE)) {
            EnableMenuItem(system_menu, SC_CLOSE, MF_BYCOMMAND | MF_GRAYED);
            DrawMenuBar(impl->handle);
        }
    }

    if (impl->webview) {
        try {
            WebView::attachWidget(impl->webview, impl->handle);
        } catch (...) {
            DestroyWindow(impl->handle);
            impl->handle = nullptr;
            throw;
        }
    }
}

NQ_UI::Window::~Window() {
    if (impl && impl->handle && IsWindow(impl->handle)) DestroyWindow(impl->handle);
}

void* NQ_UI::Window::get_native_handle() const {
    return impl ? impl->handle : nullptr;
}

void NQ_UI::Window::present() {
    if (impl && impl->handle) {
        if (impl->modal && impl->transientParent && IsWindow(impl->transientParent) &&
            !impl->parentDisabled && IsWindowEnabled(impl->transientParent)) {
            EnableWindow(impl->transientParent, FALSE);
            impl->parentDisabled = true;
        }
        ShowWindow(impl->handle, SW_SHOWDEFAULT);
        UpdateWindow(impl->handle);
        if (impl->webview && IsWindow(impl->webview)) {
            RECT bounds{};
            GetClientRect(impl->handle, &bounds);
            MoveWindow(impl->webview, 0, 0, bounds.right, bounds.bottom, TRUE);
        }
    }
}

void NQ_UI::Window::close() {
    if (impl && impl->handle) PostMessageW(impl->handle, WM_CLOSE, 0, 0);
}

void NQ_UI::Window::set_transient_for(NQ_UI::Window& parent) {
    if (this == &parent || !impl || !impl->handle || !parent.impl || !parent.impl->handle) {
        throw std::logic_error("Both windows must have valid native handles.");
    }
    SetLastError(ERROR_SUCCESS);
    const LONG_PTR previous = SetWindowLongPtrW(
        impl->handle,
        GWLP_HWNDPARENT,
        reinterpret_cast<LONG_PTR>(parent.impl->handle)
    );
    if (!previous && GetLastError() != ERROR_SUCCESS) {
        throw std::runtime_error("Could not assign the transient parent window.");
    }
    impl->transientParent = parent.impl->handle;
}

void NQ_UI::Window::ask_permission(const std::string& message, std::function<void(bool)> callback) {
    NQ_UI::Dialog::ask_permission(*this, message, std::move(callback));
}

void NQ_UI::Window::warn(const std::string& message) {
    NQ_UI::Dialog::warn(*this, message);
}

void NQ_UI::Window::mark_as_application_window() {
    if (impl) impl->applicationWindow = true;
}