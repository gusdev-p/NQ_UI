#ifndef NQ_APP_JSON_TRADUCTOR_HPP
#define NQ_APP_JSON_TRADUCTOR_HPP

#include <any>
#include <charconv>
#include <cmath>
#include <concepts>
#include <limits>
#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <system_error>
#include <type_traits>
#include <unordered_map>
#include <vector>

#ifndef _WIN32
#include <webkit/webkit.h>
#else
#include "nq-api/webview/json_value.hpp"
#endif

#include "nq-api/api/return_type/return_types.hpp"

namespace NQ_JSON {
    inline std::string jsonString(const std::string& value) {
        constexpr char hex[] = "0123456789abcdef";
        std::string result = "\"";

        for (const unsigned char character : value) {
            switch (character) {
                case '"': result += "\\\""; break;
                case '\\': result += "\\\\"; break;
                case '\b': result += "\\b"; break;
                case '\f': result += "\\f"; break;
                case '\n': result += "\\n"; break;
                case '\r': result += "\\r"; break;
                case '\t': result += "\\t"; break;
                default:
                    if (character < 0x20) {
                        result += "\\u00";
                        result += hex[character >> 4];
                        result += hex[character & 0x0f];
                    } else {
                        result += static_cast<char>(character);
                    }
            }
        }

        result += '"';
        return result;
    }

#ifndef _WIN32
    struct JSCValueUnref {
        void operator()(JSCValue* value) const {
            if (value) {
                g_object_unref(value);
            }
        }
    };

    using JSCValuePtr = std::unique_ptr<JSCValue, JSCValueUnref>;


    inline std::string readString(JSCValue* value) {
        if (!jsc_value_is_string(value)) {
            throw std::invalid_argument("Expected a string argument.");
        }

        gchar* raw = jsc_value_to_string(value);
        std::string result = raw ? raw : "";
        g_free(raw);
        return result;
    }

    inline int readNumber(JSCValue* value) {
        if (!jsc_value_is_number(value)) {
            throw std::invalid_argument("Expected a number argument.");
        }

        const double number = jsc_value_to_double(value);
        if (!std::isfinite(number) || std::trunc(number) != number ||
            number < std::numeric_limits<int>::min() || number > std::numeric_limits<int>::max()) {
            throw std::invalid_argument("Number arguments must be integers in the supported range.");
        }

        return static_cast<int>(number);
    }

    template<typename T, typename Converter>
    std::vector<T> readArray(JSCValue* value, Converter converter) {
        if (!jsc_value_is_array(value)) {
            throw std::invalid_argument("Expected an array argument.");
        }

        JSCValuePtr length_value(jsc_value_object_get_property(value, "length"));
        const double length_number = jsc_value_to_double(length_value.get());
        if (!std::isfinite(length_number) || std::trunc(length_number) != length_number || length_number < 0 ||
            length_number > std::numeric_limits<guint>::max()) {
            throw std::invalid_argument("Invalid array length.");
        }

        const auto length = static_cast<guint>(length_number);
        std::vector<T> result;
        result.reserve(length);

        for (guint index = 0; index < length; ++index) {
            JSCValuePtr item(jsc_value_object_get_property_at_index(value, index));
            result.emplace_back(converter(item.get()));
        }

        return result;
    }

    inline std::any decodeArgument(JSCValue* value, NQ_RETURN::RETURN_TYPE type) {
        switch (type) {
            case NQ_RETURN::STRING:
                return readString(value);
            case NQ_RETURN::NUMBER:
                return readNumber(value);
            case NQ_RETURN::BOOLEAN:
                if (!jsc_value_is_boolean(value)) {
                    throw std::invalid_argument("Expected a boolean argument.");
                }
                return static_cast<bool>(jsc_value_to_boolean(value));
            case NQ_RETURN::STRING_LIST:
                return readArray<std::string>(value, readString);
            case NQ_RETURN::NUMBER_LIST:
                return readArray<int>(value, readNumber);
            case NQ_RETURN::BOOLEAN_LIST:
                return readArray<bool>(value, [](JSCValue* item) {
                    if (!jsc_value_is_boolean(item)) {
                        throw std::invalid_argument("Expected boolean values in the array argument.");
                    }
                    return static_cast<bool>(jsc_value_to_boolean(item));
                });
        }

        throw std::invalid_argument("Unsupported argument type.");
    }

    inline std::string decodeMethodName(JSCValue* request) {
        if (!jsc_value_is_object(request) || jsc_value_is_array(request)) {
            throw std::invalid_argument("Invalid IPC request.");
        }

        JSCValuePtr method_value(jsc_value_object_get_property(request, "method"));
        return readString(method_value.get());
    }

    inline std::vector<std::any> decodeArguments(
        JSCValue* request,
        const std::string& method_name,
        const std::vector<NQ_RETURN::RETURN_TYPE>& argument_types
    ) {
        JSCValuePtr arguments_value(jsc_value_object_get_property(request, "args"));
        if (!jsc_value_is_array(arguments_value.get())) {
            throw std::invalid_argument("IPC method arguments must be an array.");
        }

        JSCValuePtr length_value(jsc_value_object_get_property(arguments_value.get(), "length"));
        const double length_number = jsc_value_to_double(length_value.get());
        if (!std::isfinite(length_number) || std::trunc(length_number) != length_number ||
            length_number < 0 || length_number != argument_types.size()) {
            throw std::invalid_argument("Invalid argument count for API method `" + method_name + "`.");
        }

        std::vector<std::any> arguments;
        arguments.reserve(argument_types.size());
        for (guint index = 0; index < argument_types.size(); ++index) {
            JSCValuePtr argument(jsc_value_object_get_property_at_index(arguments_value.get(), index));
            arguments.emplace_back(decodeArgument(argument.get(), argument_types[index]));
        }

        return arguments;
    }
#endif

    template<typename T>
    const T& requireReturnType(const NQ_RETURN::ReturnType* value) {
        const auto* typed_value = dynamic_cast<const T*>(value);
        if (!typed_value) {
            throw std::runtime_error("The API method returned an invalid return type.");
        }
        return *typed_value;
    }

    template<typename T, typename Encoder>
    std::string jsonArray(const std::vector<T>& values, Encoder encoder) {
        std::string result = "[";
        bool first = true;
        for (const auto& value : values) {
            if (!first) {
                result += ',';
            }
            first = false;
            result += encoder(value);
        }
        result += ']';
        return result;
    }

    inline std::string encodeReturnValue(const NQ_RETURN::ReturnType* value) {
        if (!value) {
            return "null";
        }

        switch (value->get_type()) {
            case NQ_RETURN::STRING:
                return jsonString(requireReturnType<NQ_RETURN::StringReturnType>(value).value);
            case NQ_RETURN::STRING_LIST:
                return jsonArray(requireReturnType<NQ_RETURN::StringListReturnType>(value).values, jsonString);
            case NQ_RETURN::NUMBER:
                return std::to_string(requireReturnType<NQ_RETURN::NumberReturnType>(value).value);
            case NQ_RETURN::NUMBER_LIST:
                return jsonArray(requireReturnType<NQ_RETURN::NumberListReturnType>(value).values, [](int item) {
                    return std::to_string(item);
                });
            case NQ_RETURN::BOOLEAN:
                return requireReturnType<NQ_RETURN::BooleanReturnType>(value).value ? "true" : "false";
            case NQ_RETURN::BOOLEAN_LIST:
                return jsonArray(requireReturnType<NQ_RETURN::BooleanListReturnType>(value).values, [](bool item) {
                    return item ? "true" : "false";
                });
        }

        throw std::runtime_error("The API method returned an unsupported type.");
    }

    inline std::string encodeValue(const std::string& value) {
        return jsonString(value);
    }

    inline std::string encodeValue(std::string_view value) {
        return jsonString(std::string(value));
    }

    inline std::string encodeValue(const char* value) {
        return jsonString(value ? value : "");
    }

    inline std::string encodeValue(bool value) {
        return value ? "true" : "false";
    }

    template<std::integral T>
    requires (!std::same_as<std::remove_cv_t<T>, bool>)
    std::string encodeValue(T value) {
        char buffer[std::numeric_limits<T>::digits10 + 4];
        const auto [end, error] = std::to_chars(std::begin(buffer), std::end(buffer), value);
        if (error != std::errc{}) {
            throw std::runtime_error("Could not serialize an integer to JSON.");
        }
        return std::string(buffer, end);
    }

    template<std::floating_point T>
    std::string encodeValue(T value) {
        if (!std::isfinite(value)) {
            throw std::invalid_argument("JSON numbers must be finite.");
        }

        char buffer[std::numeric_limits<T>::max_digits10 + 16];
        const auto [end, error] = std::to_chars(std::begin(buffer), std::end(buffer), value);
        if (error != std::errc{}) {
            throw std::runtime_error("Could not serialize a floating-point number to JSON.");
        }
        return std::string(buffer, end);
    }

    inline std::string encodeValue(const NQ_RETURN::ReturnType& value) {
        return encodeReturnValue(&value);
    }

    inline std::string encodeValue(const NQ_RETURN::ReturnType* value) {
        return encodeReturnValue(value);
    }

    template<typename T>
    std::string encodeValue(const std::vector<T>& values) {
        std::string result = "[";
        bool first = true;
        for (const auto& value : values) {
            if (!first) {
                result += ',';
            }
            first = false;
            result += encodeValue(static_cast<T>(value));
        }
        result += ']';
        return result;
    }

    template<typename T, typename Compare, typename Allocator>
    std::string encodeValue(const std::map<std::string, T, Compare, Allocator>& values) {
        std::string result = "{";
        bool first = true;
        for (const auto& [key, value] : values) {
            if (!first) {
                result += ',';
            }
            first = false;
            result += jsonString(key);
            result += ':';
            result += encodeValue(value);
        }
        result += '}';
        return result;
    }

    template<typename T, typename Hash, typename KeyEqual, typename Allocator>
    std::string encodeValue(const std::unordered_map<std::string, T, Hash, KeyEqual, Allocator>& values) {
        std::string result = "{";
        bool first = true;
        for (const auto& [key, value] : values) {
            if (!first) {
                result += ',';
            }
            first = false;
            result += jsonString(key);
            result += ':';
            result += encodeValue(value);
        }
        result += '}';
        return result;
    }

#ifndef _WIN32
    inline JSCValuePtr parseJson(JSCContext* context, const std::string& json) {
        return JSCValuePtr(jsc_value_new_from_json(context, json.c_str()));
    }
#endif
}

#endif // NQ_APP_JSON_TRADUCTOR_HPP