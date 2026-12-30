#ifndef NQ_APP_JSON_VALUE_HPP
#define NQ_APP_JSON_VALUE_HPP

#include <any>
#include <charconv>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <map>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <variant>
#include <vector>
#include <utility>

#include "nq-api/api/return_type/return_types.hpp"

namespace NQ_JSON {
    class JsonValue {
    public:
        using Array = std::vector<JsonValue>;
        using Object = std::map<std::string, JsonValue>;

        explicit JsonValue(std::nullptr_t value) : value(value) {}
        explicit JsonValue(bool value) : value(value) {}
        explicit JsonValue(double value) : value(value) {}
        explicit JsonValue(std::string value) : value(std::move(value)) {}
        explicit JsonValue(Array value) : value(std::move(value)) {}
        explicit JsonValue(Object value) : value(std::move(value)) {}

        bool isObject() const { return std::holds_alternative<Object>(value); }
        bool isArray() const { return std::holds_alternative<Array>(value); }
        bool isString() const { return std::holds_alternative<std::string>(value); }
        bool isBoolean() const { return std::holds_alternative<bool>(value); }
        bool isNumber() const { return std::holds_alternative<double>(value); }

        const Object& asObject() const { return std::get<Object>(value); }
        const Array& asArray() const { return std::get<Array>(value); }
        const std::string& asString() const { return std::get<std::string>(value); }
        bool asBoolean() const { return std::get<bool>(value); }
        double asNumber() const { return std::get<double>(value); }

        const JsonValue& at(const std::string& key) const {
            const auto& object = asObject();
            const auto found = object.find(key);
            if (found == object.end()) {
                throw std::invalid_argument("Missing JSON property `" + key + "`.");
            }
            return found->second;
        }

    private:
        std::variant<std::nullptr_t, bool, double, std::string, Array, Object> value;
    };

    namespace JSON_DETAIL {
        class Parser {
        public:
            explicit Parser(std::string_view input) : input(input) {}

            JsonValue parse() {
                skipWhitespace();
                auto result = parseValue(0);
                skipWhitespace();
                if (position != input.size()) {
                    fail("Unexpected characters after the JSON value.");
                }
                return result;
            }

        private:
            std::string_view input;
            std::size_t position = 0;

            [[noreturn]] void fail(const char* message) const {
                throw std::invalid_argument(std::string(message) + " At JSON offset " + std::to_string(position) + ".");
            }

            void skipWhitespace() {
                while (position < input.size() &&
                       (input[position] == ' ' || input[position] == '\t' ||
                        input[position] == '\n' || input[position] == '\r')) {
                    ++position;
                }
            }

            bool consume(char character) {
                if (position < input.size() && input[position] == character) {
                    ++position;
                    return true;
                }
                return false;
            }

            void expect(char character) {
                if (!consume(character)) {
                    fail("Unexpected JSON token.");
                }
            }

            JsonValue parseValue(unsigned int depth) {
                if (depth > 128) {
                    fail("JSON nesting is too deep.");
                }
                skipWhitespace();
                if (position == input.size()) {
                    fail("Unexpected end of JSON input.");
                }

                switch (input[position]) {
                    case 'n': return parseLiteral("null", JsonValue(nullptr));
                    case 't': return parseLiteral("true", JsonValue(true));
                    case 'f': return parseLiteral("false", JsonValue(false));
                    case '"': return JsonValue(parseString());
                    case '[': return parseArray(depth + 1);
                    case '{': return parseObject(depth + 1);
                    default:
                        if (input[position] == '-' || (input[position] >= '0' && input[position] <= '9')) {
                            return JsonValue(parseNumber());
                        }
                        fail("Invalid JSON value.");
                }
            }

            JsonValue parseLiteral(std::string_view literal, JsonValue value) {
                if (input.substr(position, literal.size()) != literal) {
                    fail("Invalid JSON literal.");
                }
                position += literal.size();
                return value;
            }

            unsigned int parseHexQuad() {
                if (input.size() - position < 4) {
                    fail("Incomplete JSON Unicode escape.");
                }
                unsigned int value = 0;
                for (unsigned int index = 0; index < 4; ++index) {
                    const char character = input[position++];
                    value <<= 4;
                    if (character >= '0' && character <= '9') value |= character - '0';
                    else if (character >= 'a' && character <= 'f') value |= character - 'a' + 10;
                    else if (character >= 'A' && character <= 'F') value |= character - 'A' + 10;
                    else fail("Invalid JSON Unicode escape.");
                }
                return value;
            }

            static void appendUtf8(std::string& result, unsigned int codepoint) {
                if (codepoint <= 0x7f) {
                    result += static_cast<char>(codepoint);
                } else if (codepoint <= 0x7ff) {
                    result += static_cast<char>(0xc0 | (codepoint >> 6));
                    result += static_cast<char>(0x80 | (codepoint & 0x3f));
                } else if (codepoint <= 0xffff) {
                    result += static_cast<char>(0xe0 | (codepoint >> 12));
                    result += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f));
                    result += static_cast<char>(0x80 | (codepoint & 0x3f));
                } else {
                    result += static_cast<char>(0xf0 | (codepoint >> 18));
                    result += static_cast<char>(0x80 | ((codepoint >> 12) & 0x3f));
                    result += static_cast<char>(0x80 | ((codepoint >> 6) & 0x3f));
                    result += static_cast<char>(0x80 | (codepoint & 0x3f));
                }
            }

            std::string parseString() {
                expect('"');
                std::string result;
                while (position < input.size()) {
                    const unsigned char character = static_cast<unsigned char>(input[position++]);
                    if (character == '"') {
                        return result;
                    }
                    if (character < 0x20) {
                        fail("Unescaped control character in JSON string.");
                    }
                    if (character != '\\') {
                        result += static_cast<char>(character);
                        continue;
                    }
                    if (position == input.size()) {
                        fail("Incomplete JSON escape.");
                    }

                    switch (input[position++]) {
                        case '"': result += '"'; break;
                        case '\\': result += '\\'; break;
                        case '/': result += '/'; break;
                        case 'b': result += '\b'; break;
                        case 'f': result += '\f'; break;
                        case 'n': result += '\n'; break;
                        case 'r': result += '\r'; break;
                        case 't': result += '\t'; break;
                        case 'u': {
                            unsigned int codepoint = parseHexQuad();
                            if (codepoint >= 0xd800 && codepoint <= 0xdbff) {
                                if (input.size() - position < 2 || input[position] != '\\' || input[position + 1] != 'u') {
                                    fail("Missing low surrogate in JSON string.");
                                }
                                position += 2;
                                const unsigned int low = parseHexQuad();
                                if (low < 0xdc00 || low > 0xdfff) {
                                    fail("Invalid low surrogate in JSON string.");
                                }
                                codepoint = 0x10000 + ((codepoint - 0xd800) << 10) + (low - 0xdc00);
                            } else if (codepoint >= 0xdc00 && codepoint <= 0xdfff) {
                                fail("Unexpected low surrogate in JSON string.");
                            }
                            appendUtf8(result, codepoint);
                            break;
                        }
                        default: fail("Invalid JSON string escape.");
                    }
                }
                fail("Unterminated JSON string.");
            }

            double parseNumber() {
                const std::size_t start = position;
                consume('-');
                if (consume('0')) {
                    if (position < input.size() && input[position] >= '0' && input[position] <= '9') {
                        fail("Leading zero in JSON number.");
                    }
                } else {
                    if (position == input.size() || input[position] < '1' || input[position] > '9') {
                        fail("Invalid JSON number.");
                    }
                    while (position < input.size() && input[position] >= '0' && input[position] <= '9') ++position;
                }
                if (consume('.')) {
                    const std::size_t fraction = position;
                    while (position < input.size() && input[position] >= '0' && input[position] <= '9') ++position;
                    if (fraction == position) fail("Invalid JSON fraction.");
                }
                if (position < input.size() && (input[position] == 'e' || input[position] == 'E')) {
                    ++position;
                    if (position < input.size() && (input[position] == '+' || input[position] == '-')) ++position;
                    const std::size_t exponent = position;
                    while (position < input.size() && input[position] >= '0' && input[position] <= '9') ++position;
                    if (exponent == position) fail("Invalid JSON exponent.");
                }

                double value = 0;
                const auto token = input.substr(start, position - start);
                const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), value);
                if (error != std::errc{} || end != token.data() + token.size() || !std::isfinite(value)) {
                    fail("JSON number is outside the supported range.");
                }
                return value;
            }

            JsonValue parseArray(unsigned int depth) {
                expect('[');
                skipWhitespace();
                JsonValue::Array values;
                if (consume(']')) return JsonValue(std::move(values));
                do {
                    values.emplace_back(parseValue(depth));
                    skipWhitespace();
                    if (consume(']')) return JsonValue(std::move(values));
                    expect(',');
                    skipWhitespace();
                } while (true);
            }

            JsonValue parseObject(unsigned int depth) {
                expect('{');
                skipWhitespace();
                JsonValue::Object values;
                if (consume('}')) return JsonValue(std::move(values));
                do {
                    if (position == input.size() || input[position] != '"') {
                        fail("Expected a JSON object property name.");
                    }
                    auto key = parseString();
                    skipWhitespace();
                    expect(':');
                    auto value = parseValue(depth);
                    if (!values.emplace(std::move(key), std::move(value)).second) {
                        fail("Duplicate JSON object property.");
                    }
                    skipWhitespace();
                    if (consume('}')) return JsonValue(std::move(values));
                    expect(',');
                    skipWhitespace();
                } while (true);
            }
        };
    }

    inline JsonValue parseJson(const std::string& json) {
        return JSON_DETAIL::Parser(json).parse();
    }

    inline std::string readString(const JsonValue& value) {
        if (!value.isString()) throw std::invalid_argument("Expected a string argument.");
        return value.asString();
    }

    inline int readNumber(const JsonValue& value) {
        if (!value.isNumber()) throw std::invalid_argument("Expected a number argument.");
        const double number = value.asNumber();
        if (!std::isfinite(number) || std::trunc(number) != number ||
            number < std::numeric_limits<int>::min() || number > std::numeric_limits<int>::max()) {
            throw std::invalid_argument("Number arguments must be integers in the supported range.");
        }
        return static_cast<int>(number);
    }

    inline std::any decodeArgument(const JsonValue& value, NQ_RETURN::RETURN_TYPE type) {
        switch (type) {
            case NQ_RETURN::STRING: return readString(value);
            case NQ_RETURN::NUMBER: return readNumber(value);
            case NQ_RETURN::BOOLEAN:
                if (!value.isBoolean()) throw std::invalid_argument("Expected a boolean argument.");
                return value.asBoolean();
            case NQ_RETURN::STRING_LIST: {
                if (!value.isArray()) throw std::invalid_argument("Expected an array argument.");
                std::vector<std::string> result;
                for (const auto& item : value.asArray()) result.emplace_back(readString(item));
                return result;
            }
            case NQ_RETURN::NUMBER_LIST: {
                if (!value.isArray()) throw std::invalid_argument("Expected an array argument.");
                std::vector<int> result;
                for (const auto& item : value.asArray()) result.emplace_back(readNumber(item));
                return result;
            }
            case NQ_RETURN::BOOLEAN_LIST: {
                if (!value.isArray()) throw std::invalid_argument("Expected an array argument.");
                std::vector<bool> result;
                for (const auto& item : value.asArray()) {
                    if (!item.isBoolean()) throw std::invalid_argument("Expected boolean values in the array argument.");
                    result.emplace_back(item.asBoolean());
                }
                return result;
            }
        }
        throw std::invalid_argument("Unsupported argument type.");
    }

    inline std::string decodeMethodName(const JsonValue& request) {
        if (!request.isObject()) throw std::invalid_argument("Invalid IPC request.");
        return readString(request.at("method"));
    }

    inline std::vector<std::any> decodeArguments(
        const JsonValue& request,
        const std::string& method_name,
        const std::vector<NQ_RETURN::RETURN_TYPE>& argument_types
    ) {
        const auto& value = request.at("args");
        if (!value.isArray()) throw std::invalid_argument("IPC method arguments must be an array.");
        const auto& items = value.asArray();
        if (items.size() != argument_types.size()) {
            throw std::invalid_argument("Invalid argument count for API method `" + method_name + "`.");
        }

        std::vector<std::any> arguments;
        arguments.reserve(argument_types.size());
        for (std::size_t index = 0; index < argument_types.size(); ++index) {
            arguments.emplace_back(decodeArgument(items[index], argument_types[index]));
        }
        return arguments;
    }
}

#endif // NQ_APP_JSON_VALUE_HPP