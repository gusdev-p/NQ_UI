#include "win_utils.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
    void require(bool condition, const std::string& message) {
        if (!condition) {
            throw std::runtime_error(message);
        }
    }

    template<typename Exception, typename Callable>
    void requireThrows(Callable&& callable, const std::string& message) {
        try {
            std::forward<Callable>(callable)();
        } catch (const Exception&) {
            return;
        }

        throw std::runtime_error(message);
    }

    void testUtf8AndUtf16RoundTrip() {
        const std::string text = "caf\xc3\xa9 \xf0\x9f\x8c\x8d";
        const std::wstring wide_text = NQ_UI::Windows::toWide(text);

        require(!wide_text.empty(), "UTF-8 text was not converted to UTF-16.");
        require(NQ_UI::Windows::toUtf8(wide_text.c_str()) == text, "UTF-16 text did not round-trip to UTF-8.");
    }

    void testInvalidUtf8IsRejected() {
        const std::string invalid_utf8("\xc3\x28", 2);
        requireThrows<std::runtime_error>([&invalid_utf8] {
            NQ_UI::Windows::toWide(invalid_utf8);
        }, "Invalid UTF-8 input should be rejected.");
    }

    void testInvalidUtf16IsRejected() {
        const std::wstring invalid_utf16(1, static_cast<wchar_t>(0xd800));
        requireThrows<std::runtime_error>([&invalid_utf16] {
            NQ_UI::Windows::toUtf8(invalid_utf16.c_str());
        }, "An unpaired UTF-16 surrogate should be rejected.");
    }

    void testEmptyAndNullValues() {
        require(NQ_UI::Windows::toWide("").empty(), "An empty UTF-8 string should remain empty.");
        require(NQ_UI::Windows::toUtf8(L"").empty(), "An empty UTF-16 string should remain empty.");
        require(NQ_UI::Windows::toUtf8(nullptr).empty(), "A null UTF-16 string should become empty.");
    }

    void runTest(const char* name, void (*test)()) {
        test();
        std::cout << "[PASS] " << name << '\n';
    }
}

int main() {
    try {
        runTest("UTF-8 and UTF-16 conversion round-trips Unicode", testUtf8AndUtf16RoundTrip);
        runTest("invalid UTF-8 is rejected", testInvalidUtf8IsRejected);
        runTest("invalid UTF-16 is rejected", testInvalidUtf16IsRejected);
        runTest("empty and null values are handled", testEmptyAndNullValues);
    } catch (const std::exception& exception) {
        std::cerr << "[FAIL] " << exception.what() << '\n';
        return 1;
    }

    return 0;
}