#include "nq-api/webview/json_traductor.hpp"

#include <exception>
#include <iostream>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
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

    class MismatchedReturnType final : public NQ_RETURN::ReturnType {
    public:
        MismatchedReturnType() : ReturnType(NQ_RETURN::STRING) {}
    };

    void testStringEscaping() {
        std::string value = "quote \" slash \\\n\t";
        value += '\x01';
        const std::string expected = std::string("\"") + "quote " + "\\\"" + " slash " + "\\\\" + "\\n" +
            "\\t" + "\\u0001" + "\"";

        require(NQ_JSON::jsonString(value) == expected, "JSON string escaping did not preserve or escape characters correctly.");
        require(NQ_JSON::encodeValue(std::string_view("view")) == "\"view\"", "String views were not serialized as JSON strings.");
    }

    void testScalarAndCollectionEncoding() {
        require(NQ_JSON::encodeValue(7) == "7", "Integer was not serialized correctly.");
        require(NQ_JSON::encodeValue(-2.5) == "-2.5", "Floating-point number was not serialized correctly.");
        require(NQ_JSON::encodeValue(true) == "true", "Boolean true was not serialized correctly.");
        require(NQ_JSON::encodeValue(false) == "false", "Boolean false was not serialized correctly.");
        require(NQ_JSON::encodeValue(std::vector<int>{1, -2, 3}) == "[1,-2,3]", "Integer vector was not serialized correctly.");
        require(
            NQ_JSON::encodeValue(std::vector<std::string>{"one", "two"}) == "[\"one\",\"two\"]",
            "String vector was not serialized correctly."
        );
        require(NQ_JSON::encodeValue(std::vector<bool>{true, false}) == "[true,false]", "Boolean vector was not serialized correctly.");

        const std::map<std::string, std::vector<int>> nested_values{
            {"items", {4, 5}},
            {"empty", {}}
        };
        require(
            NQ_JSON::encodeValue(nested_values) == "{\"empty\":[],\"items\":[4,5]}",
            "Nested map values were not serialized correctly."
        );
        require(
            NQ_JSON::encodeValue(std::map<std::string, int>{{"escaped\"key", 9}}) == "{\"escaped\\\"key\":9}",
            "Map keys were not escaped correctly."
        );
    }

    void testAllReturnTypesAreEncoded() {
        NQ_RETURN::StringReturnType string_value;
        string_value.value = "text";
        require(NQ_JSON::encodeValue(string_value) == "\"text\"", "String return type was not serialized correctly.");

        NQ_RETURN::StringListReturnType string_list;
        string_list.values = {"one", "two"};
        require(NQ_JSON::encodeValue(string_list) == "[\"one\",\"two\"]", "String-list return type was not serialized correctly.");

        NQ_RETURN::NumberReturnType number;
        number.value = -12;
        require(NQ_JSON::encodeValue(number) == "-12", "Number return type was not serialized correctly.");

        NQ_RETURN::NumberListReturnType number_list;
        number_list.values = {1, -2};
        require(NQ_JSON::encodeValue(number_list) == "[1,-2]", "Number-list return type was not serialized correctly.");

        NQ_RETURN::BooleanReturnType boolean;
        boolean.value = false;
        require(NQ_JSON::encodeValue(boolean) == "false", "Boolean return type was not serialized correctly.");

        NQ_RETURN::BooleanListReturnType boolean_list;
        boolean_list.values = {true, false};
        require(NQ_JSON::encodeValue(boolean_list) == "[true,false]", "Boolean-list return type was not serialized correctly.");

        require(NQ_JSON::encodeValue(static_cast<const NQ_RETURN::ReturnType*>(nullptr)) == "null", "Null return value was not serialized correctly.");
    }

    void testInvalidValuesAreRejected() {
        requireThrows<std::invalid_argument>([] {
            NQ_JSON::encodeValue(std::numeric_limits<double>::infinity());
        }, "An infinite number should not be serialized as JSON.");

        MismatchedReturnType mismatched;
        requireThrows<std::runtime_error>([&mismatched] {
            NQ_JSON::encodeValue(mismatched);
        }, "A return type inconsistent with its reported type should be rejected.");
    }

    void runTest(const char* name, void (*test)()) {
        test();
        std::cout << "[PASS] " << name << '\n';
    }
}

int main() {
    try {
        runTest("JSON strings escape special and control characters", testStringEscaping);
        runTest("JSON scalars, collections, and nested maps are encoded", testScalarAndCollectionEncoding);
        runTest("all API return types and null are encoded", testAllReturnTypesAreEncoded);
        runTest("invalid JSON values are rejected", testInvalidValuesAreRejected);
    } catch (const std::exception& exception) {
        std::cerr << "[FAIL] " << exception.what() << '\n';
        return 1;
    }

    return 0;
}