#include "nq-api/api/api.hpp"
#include "nq-api/exceptions/api/api-exceptions.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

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

    void testApiName() {
        NQ_UI::API api("editor");
        require(api.get_name() == "editor", "API name was not preserved.");
    }

    void testEmptyApiNameIsRejected() {
        requireThrows<NQ_EXCEPTIONS::API::APINameBlank>([] {
            NQ_UI::API api("");
        }, "An empty API name should be rejected.");
    }

    void testMethodRegistrationAndInvocation() {
        NQ_UI::API api("editor");
        api.expose_method("summarize", [](
            std::string label,
            int amount,
            bool enabled,
            std::vector<std::string> names,
            std::vector<int> scores,
            std::vector<bool> flags
        ) -> NQ_UI::API::ReturnPtr {
            auto result = std::make_unique<NQ_RETURN::StringReturnType>();
            result->value = label + std::to_string(amount) + (enabled ? ":enabled" : ":disabled") + ":" +
                std::to_string(names.size()) + ":" + std::to_string(scores.size()) + ":" +
                std::to_string(flags.size());
            return result;
        });

        const auto argument_types = api.get_method_argument_types("summarize");
        require(argument_types == std::vector<NQ_RETURN::RETURN_TYPE>{
            NQ_RETURN::STRING,
            NQ_RETURN::NUMBER,
            NQ_RETURN::BOOLEAN,
            NQ_RETURN::STRING_LIST,
            NQ_RETURN::NUMBER_LIST,
            NQ_RETURN::BOOLEAN_LIST
        }, "Registered argument types do not match the callback signature.");

        const auto methods = api.get_method_names();
        require(methods == std::vector<std::string>{"summarize"}, "Registered method name was not listed.");

        auto result = api.call(
            "summarize",
            std::string("items-"),
            7,
            true,
            std::vector<std::string>{"one", "two"},
            std::vector<int>{3, 5, 8},
            std::vector<bool>{true, false}
        );
        const auto* string_result = dynamic_cast<const NQ_RETURN::StringReturnType*>(result.get());
        require(string_result != nullptr, "Method did not return the expected string type.");
        require(string_result->value == "items-7:enabled:2:3:2", "Method callback received incorrect arguments.");
    }

    void testEmptyMethodNameIsRejected() {
        NQ_UI::API api("editor");
        requireThrows<NQ_EXCEPTIONS::API::APIMethodBlank>([&api] {
            api.expose_method("", []() -> NQ_UI::API::ReturnPtr {
                return std::make_unique<NQ_RETURN::StringReturnType>();
            });
        }, "An empty method name should be rejected.");
    }

    void testUnknownMethodIsRejected() {
        NQ_UI::API api("editor");
        requireThrows<NQ_EXCEPTIONS::API::NoAPIMethodFound>([&api] {
            api.call("missing");
        }, "Calling an unknown method should fail.");
    }

    void testWrongArgumentCountIsRejected() {
        NQ_UI::API api("editor");
        api.expose_method("needs_argument", [](int) -> NQ_UI::API::ReturnPtr {
            return std::make_unique<NQ_RETURN::NumberReturnType>();
        });

        requireThrows<NQ_EXCEPTIONS::API::InvalidAPIMethodArguments>([&api] {
            api.call("needs_argument");
        }, "Calling a method with the wrong argument count should fail.");
    }

    void testWrongArgumentTypeIsRejected() {
        NQ_UI::API api("editor");
        api.expose_method("needs_number", [](int) -> NQ_UI::API::ReturnPtr {
            return std::make_unique<NQ_RETURN::NumberReturnType>();
        });

        requireThrows<std::bad_any_cast>([&api] {
            api.call("needs_number", std::string("not a number"));
        }, "Calling a method with an argument of the wrong type should fail.");
    }

    void testMethodCanBeReplaced() {
        NQ_UI::API api("editor");
        api.expose_method("value", []() -> NQ_UI::API::ReturnPtr {
            auto result = std::make_unique<NQ_RETURN::StringReturnType>();
            result->value = "old";
            return result;
        });
        api.expose_method("value", [](int input) -> NQ_UI::API::ReturnPtr {
            auto result = std::make_unique<NQ_RETURN::NumberReturnType>();
            result->value = input;
            return result;
        });

        require(api.get_method_names() == std::vector<std::string>{"value"}, "Replacing a method added a duplicate method name.");
        require(
            api.get_method_argument_types("value") == std::vector<NQ_RETURN::RETURN_TYPE>{NQ_RETURN::NUMBER},
            "Replacing a method did not update its argument metadata."
        );

        auto result = api.call("value", 27);
        const auto* number_result = dynamic_cast<const NQ_RETURN::NumberReturnType*>(result.get());
        require(number_result != nullptr, "Replaced method did not return its new result type.");
        require(number_result->value == 27, "Replaced method callback was not invoked.");
    }

    void testMissingMethodMetadataIsRejected() {
        NQ_UI::API api("editor");
        requireThrows<NQ_EXCEPTIONS::API::NoAPIMethodFound>([&api] {
            api.get_method_argument_types("missing");
        }, "Looking up argument metadata for an unknown method should fail.");
    }

    void testExposedScriptIsLoadedAndMissingScriptIsRejected() {
        NQ_UI::API api("editor");
        api.expose(std::string(NQ_TEST_SOURCE_DIR) + "/src/js/nq_ui_api.js");

        const auto scripts = api.get_scripts();
        require(scripts.size() == 1, "Exposing a valid script did not register exactly one script.");
        require(scripts.front().find("NQ.internal") != std::string::npos, "Exposed script contents were not preserved.");

        requireThrows<NQ_EXCEPTIONS::API::CantOpenAPIFile>([&api] {
            api.expose(std::string(NQ_TEST_SOURCE_DIR) + "/tests/missing_api_script_for_tests.js");
        }, "Exposing a missing script should fail.");
    }

    void runTest(const char* name, void (*test)()) {
        test();
        std::cout << "[PASS] " << name << '\n';
    }
}

int main() {
    try {
        runTest("API name is preserved", testApiName);
        runTest("empty API name is rejected", testEmptyApiNameIsRejected);
        runTest("method registration, supported argument types, and invocation", testMethodRegistrationAndInvocation);
        runTest("empty method name is rejected", testEmptyMethodNameIsRejected);
        runTest("unknown method is rejected", testUnknownMethodIsRejected);
        runTest("wrong argument count is rejected", testWrongArgumentCountIsRejected);
        runTest("wrong argument type is rejected", testWrongArgumentTypeIsRejected);
        runTest("registered method can be replaced", testMethodCanBeReplaced);
        runTest("metadata lookup for unknown method is rejected", testMissingMethodMetadataIsRejected);
        runTest("valid exposed script is loaded and missing script is rejected", testExposedScriptIsLoadedAndMissingScriptIsRejected);
    } catch (const std::exception& exception) {
        std::cerr << "[FAIL] " << exception.what() << '\n';
        return 1;
    }

    return 0;
}