#include "nq-api/dialog/dialog.hpp"

#include "win_utils.hpp"

#include <shobjidl.h>
#include <wrl/client.h>

#include <utility>

namespace {
    void selectPath(NQ_UI::Window& window, NQ_UI::Dialog::PathCallback callback, bool directory) {
        Microsoft::WRL::ComPtr<IFileOpenDialog> dialog;
        HRESULT result = CoCreateInstance(
            CLSID_FileOpenDialog,
            nullptr,
            CLSCTX_INPROC_SERVER,
            IID_PPV_ARGS(dialog.GetAddressOf())
        );
        if (FAILED(result)) {
            callback(std::nullopt);
            return;
        }

        const wchar_t* title = directory ? L"Select a Directory" : L"Select a File";
        if (FAILED(dialog->SetTitle(title))) {
            callback(std::nullopt);
            return;
        }

        DWORD options = 0;
        if (FAILED(dialog->GetOptions(&options))) {
            callback(std::nullopt);
            return;
        }
        options |= FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST;
        options |= directory ? FOS_PICKFOLDERS : FOS_FILEMUSTEXIST;
        if (FAILED(dialog->SetOptions(options))) {
            callback(std::nullopt);
            return;
        }

        result = dialog->Show(static_cast<HWND>(window.get_native_handle()));
        if (result == HRESULT_FROM_WIN32(ERROR_CANCELLED) || FAILED(result)) {
            callback(std::nullopt);
            return;
        }

        Microsoft::WRL::ComPtr<IShellItem> item;
        if (FAILED(dialog->GetResult(item.GetAddressOf()))) {
            callback(std::nullopt);
            return;
        }

        PWSTR path = nullptr;
        if (FAILED(item->GetDisplayName(SIGDN_FILESYSPATH, &path)) || !path) {
            callback(std::nullopt);
            return;
        }
        std::string value;
        try {
            value = NQ_UI::Windows::toUtf8(path);
        } catch (...) {
            CoTaskMemFree(path);
            callback(std::nullopt);
            return;
        }
        CoTaskMemFree(path);
        callback(value);
    }
}

void NQ_UI::Dialog::ask_permission(
    NQ_UI::Window& window,
    const std::string& message,
    std::function<void(bool)> callback
) {
    const auto text = Windows::toWide(message);
    const int result = MessageBoxW(
        static_cast<HWND>(window.get_native_handle()),
        text.c_str(),
        L"NQ-UI",
        MB_YESNO | MB_ICONQUESTION | MB_TASKMODAL | MB_SETFOREGROUND
    );
    callback(result == IDYES);
}

void NQ_UI::Dialog::warn(NQ_UI::Window& window, const std::string& message) {
    const auto text = Windows::toWide(message);
    MessageBoxW(
        static_cast<HWND>(window.get_native_handle()),
        text.c_str(),
        L"NQ-UI",
        MB_OK | MB_ICONWARNING | MB_TASKMODAL | MB_SETFOREGROUND
    );
}

void NQ_UI::Dialog::ask_for_file(NQ_UI::Window& window, PathCallback callback) {
    selectPath(window, std::move(callback), false);
}

void NQ_UI::Dialog::ask_for_directory(NQ_UI::Window& window, PathCallback callback) {
    selectPath(window, std::move(callback), true);
}