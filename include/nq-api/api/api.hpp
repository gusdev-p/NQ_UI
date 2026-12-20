//
// Created by gustavo on 17/12/2026.
//

#ifndef NQ_APP_API_HPP
#define NQ_APP_API_HPP

#include <any>
#include <functional>
#include <memory>
#include <stdexcept>
#include <string>
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <utility>
#include <vector>

#include "return_type/return_types.hpp"

// I hate this part

namespace NQ_UI {
    namespace API_DETAIL {
        template<typename T>
        struct FunctionTraits : FunctionTraits<decltype(&T::operator())> {};

        template<typename R, typename... Args>
        struct FunctionTraits<R (*)(Args...)> {
            using ReturnType = R;
            using ArgumentTypes = std::tuple<Args...>;
        };

        template<typename R, typename... Args>
        struct FunctionTraits<R(Args...)> : FunctionTraits<R (*)(Args...)> {};

        template<typename C, typename R, typename... Args>
        struct FunctionTraits<R (C::*)(Args...) const> : FunctionTraits<R (*)(Args...)> {};

        template<typename C, typename R, typename... Args>
        struct FunctionTraits<R (C::*)(Args...)> : FunctionTraits<R (*)(Args...)> {};

        template<typename>
        inline constexpr bool always_false = false;
    }

    class API {
    public:
        explicit API(std::string codename);

        void expose(std::string filepath);

        using ReturnPtr = std::unique_ptr<NQ_RETURN::ReturnType>;

        template<typename Callable>
        void expose_method(std::string method_name, Callable&& callback) {
            using Function = std::decay_t<Callable>;
            using Traits = API_DETAIL::FunctionTraits<Function>;
            using ArgumentTypes = typename Traits::ArgumentTypes;
            using CallbackReturn = typename Traits::ReturnType;

            static_assert(std::is_convertible_v<CallbackReturn, ReturnPtr>,
                          "An exposed method must return API::ReturnPtr or a derived return pointer.");

            constexpr auto argument_count = std::tuple_size_v<ArgumentTypes>;
            std::vector<NQ_RETURN::RETURN_TYPE> argument_types;
            argument_types.reserve(argument_count);
            [&]<std::size_t... Index>(std::index_sequence<Index...>) {
                (argument_types.emplace_back(argument_type<std::tuple_element_t<Index, ArgumentTypes>>()), ...);
            }(std::make_index_sequence<argument_count>{});

            Function function(std::forward<Callable>(callback));
            register_method(
                std::move(method_name),
                std::move(argument_types),
                [function = std::move(function)](const std::vector<std::any>& arguments) mutable -> ReturnPtr {
                    return invoke_callback<Function, ArgumentTypes>(
                        function,
                        arguments,
                        std::make_index_sequence<argument_count>{}
                    );
                }
            );
        }

        template<typename... Args>
        requires (!(sizeof...(Args) == 1 &&
                    (std::is_same_v<std::decay_t<Args>, std::vector<std::any>> && ...)))
        ReturnPtr call(const std::string& method_name, Args&&... args) const {
            std::vector<std::any> arguments;
            arguments.reserve(sizeof...(Args));
            (arguments.emplace_back(std::forward<Args>(args)), ...);
            return call(method_name, static_cast<const std::vector<std::any>&>(arguments));
        }

        ReturnPtr call(const std::string& method_name, const std::vector<std::any>& arguments) const;

        std::string get_name() const;
        std::vector<std::string> get_scripts() const;
        std::vector<std::string> get_method_names() const;
        std::vector<NQ_RETURN::RETURN_TYPE> get_method_argument_types(const std::string& method_name) const;

    private:
        using Method = std::function<ReturnPtr(const std::vector<std::any>&)>;

        template<typename T>
        static constexpr NQ_RETURN::RETURN_TYPE argument_type() {
            using Value = std::decay_t<T>;

            if constexpr (std::is_same_v<Value, std::string>) {
                return NQ_RETURN::STRING;
            } else if constexpr (std::is_same_v<Value, int>) {
                return NQ_RETURN::NUMBER;
            } else if constexpr (std::is_same_v<Value, bool>) {
                return NQ_RETURN::BOOLEAN;
            } else if constexpr (std::is_same_v<Value, std::vector<std::string>>) {
                return NQ_RETURN::STRING_LIST;
            } else if constexpr (std::is_same_v<Value, std::vector<int>>) {
                return NQ_RETURN::NUMBER_LIST;
            } else if constexpr (std::is_same_v<Value, std::vector<bool>>) {
                return NQ_RETURN::BOOLEAN_LIST;
            } else {
                static_assert(API_DETAIL::always_false<Value>, "Unsupported argument type for an exposed API method.");
            }
        }

        template<typename Function, typename ArgumentTypes, std::size_t... Index>
        static ReturnPtr invoke_callback(
            Function& function,
            const std::vector<std::any>& arguments,
            std::index_sequence<Index...>
        ) {
            return std::invoke(
                function,
                std::any_cast<std::decay_t<std::tuple_element_t<Index, ArgumentTypes>>>(arguments[Index])...
            );
        }

        void register_method(
            std::string method_name,
            std::vector<NQ_RETURN::RETURN_TYPE> argument_types,
            Method callback
        );

        std::string api_to_expose;
        std::string exposed_api;
        std::unordered_map<std::string, Method> methods;
        std::unordered_map<std::string, std::vector<NQ_RETURN::RETURN_TYPE>> method_argument_types;
    };
}

#endif //NQ_APP_API_HPP