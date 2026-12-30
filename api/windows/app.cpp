#include "nq-api/app/app.hpp"

#include "win_utils.hpp"

#include <objbase.h>
#include <shobjidl.h>

#include <stdexcept>

struct NQ_UI::App::Impl {
    bool ownsCom = false;

    Impl() {
        const HRESULT result = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
        if (FAILED(result)) {
            throw std::runtime_error(NQ_UI::Windows::hresultMessage("COM initialization", result));
        }
        ownsCom = true;
    }

    ~Impl() {
        if (ownsCom) CoUninitialize();
    }
};

NQ_UI::App::App(const NQ_CONFIGS::App& config) : impl(std::make_unique<Impl>()) {
    const auto app_id = Windows::toWide(config.uuid);
    const HRESULT result = SetCurrentProcessExplicitAppUserModelID(app_id.c_str());
    if (FAILED(result)) {
        throw std::runtime_error(Windows::hresultMessage("Setting the Windows application ID", result));
    }
}

NQ_UI::App::~App() = default;

void NQ_UI::App::mount(NQ_UI::Window& window) {
    if (main_window && main_window != &window) {
        throw std::logic_error("An application window has already been mounted.");
    }
    main_window = &window;
    window.mark_as_application_window();
}

int NQ_UI::App::run() {
    if (!main_window || !main_window->get_native_handle()) {
        throw std::logic_error("Mount a window before running the application.");
    }

    main_window->present();
    MSG message{};
    int result = 0;
    while ((result = GetMessageW(&message, nullptr, 0, 0)) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    if (result == -1) {
        throw std::runtime_error("The Windows application message loop failed.");
    }

    onClose.emit();
    return static_cast<int>(message.wParam);
}

int NQ_UI::App::run(int, char**) {
    return run();
}