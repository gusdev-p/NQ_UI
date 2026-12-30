#ifndef NQ_APP_WINDOWS_UTILS_HPP
#define NQ_APP_WINDOWS_UTILS_HPP

#include <windows.h>

#include <sstream>
#include <stdexcept>
#include <string>

namespace NQ_UI::Windows {
    inline std::wstring toWide(const std::string& value) {
        if (value.empty()) return {};
        const int length = MultiByteToWideChar(
            CP_UTF8,
            MB_ERR_INVALID_CHARS,
            value.data(),
            static_cast<int>(value.size()),
            nullptr,
            0
        );
        if (length <= 0) throw std::runtime_error("Could not convert UTF-8 text to UTF-16.");

        std::wstring result(static_cast<std::size_t>(length), L'\0');
        if (MultiByteToWideChar(
                CP_UTF8,
                MB_ERR_INVALID_CHARS,
                value.data(),
                static_cast<int>(value.size()),
                result.data(),
                length
            ) != length) {
            throw std::runtime_error("Could not convert UTF-8 text to UTF-16.");
        }
        return result;
    }

    inline std::string toUtf8(const wchar_t* value) {
        if (!value || !*value) return {};
        const int length = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, value, -1, nullptr, 0, nullptr, nullptr);
        if (length <= 0) throw std::runtime_error("Could not convert UTF-16 text to UTF-8.");

        std::string result(static_cast<std::size_t>(length), '\0');
        if (WideCharToMultiByte(
                CP_UTF8,
                WC_ERR_INVALID_CHARS,
                value,
                -1,
                result.data(),
                length,
                nullptr,
                nullptr
            ) != length) {
            throw std::runtime_error("Could not convert UTF-16 text to UTF-8.");
        }
        result.resize(static_cast<std::size_t>(length - 1));
        return result;
    }

    inline std::string hresultMessage(const char* operation, HRESULT result) {
        std::ostringstream message;
        message << operation << " failed (HRESULT 0x" << std::hex << static_cast<unsigned long>(result) << ").";
        return message.str();
    }
}

#endif // NQ_APP_WINDOWS_UTILS_HPP
