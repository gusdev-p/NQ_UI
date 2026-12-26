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
        /**
         * Creates an API with the specified name.
         * @param codename Name exposed to the client; must not be empty.
         * @throws NQ_EXCEPTIONS::API::APINameBlank if codename is empty.
         */
        explicit API(std::string codename);

        /**
         * Loads a script file to be exposed by this API.
         * @param filepath Path to the script file.
         * @throws NQ_EXCEPTIONS::API::CantOpenAPIFile if the file cannot be opened.
         */
        void expose(std::string filepath);

        using ReturnPtr = std::unique_ptr<NQ_RETURN::ReturnType>;

        /**
         * Registers a callback under the specified method name, replacing any existing method with that name.
         * The callback must return a value convertible to ReturnPtr and accept parameters of type std::string,
         * int, bool, std::vector<std::string>, std::vector<int>, or std::vector<bool>.
         * @param method_name Name used to invoke the callback; must not be empty.
         * @param callback Callable to invoke when the method is called.
         * @throws NQ_EXCEPTIONS::API::APIMethodBlank if method_name is empty.
         */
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

        /**
         * Invokes a registered method with its arguments supplied individually.
         * @param method_name Name of the method to invoke.
         * @param args Arguments forwarded to the registered callback.
         * @return The callback's result.
         * @throws NQ_EXCEPTIONS::API::NoAPIMethodFound if no method has the specified name.
         * @throws NQ_EXCEPTIONS::API::InvalidAPIMethodArguments if the argument count is incorrect.
         * @throws std::bad_any_cast if an argument's type does not match the callback's parameter type.
         */
        template<typename... Args>
        requires (!(sizeof...(Args) == 1 &&
                    (std::is_same_v<std::decay_t<Args>, std::vector<std::any>> && ...)))
        ReturnPtr call(const std::string& method_name, Args&&... args) const {
            std::vector<std::any> arguments;
            arguments.reserve(sizeof...(Args));
            (arguments.emplace_back(std::forward<Args>(args)), ...);
            return call(method_name, static_cast<const std::vector<std::any>&>(arguments));
        }

        /**
         * Invokes a registered method with its arguments supplied as std::any values.
         * @param method_name Name of the method to invoke.
         * @param arguments Arguments passed to the registered callback.
         * @return The callback's result.
         * @throws NQ_EXCEPTIONS::API::NoAPIMethodFound if no method has the specified name.
         * @throws NQ_EXCEPTIONS::API::InvalidAPIMethodArguments if the argument count is incorrect.
         * @throws std::bad_any_cast if an argument's type does not match the callback's parameter type.
         */
        ReturnPtr call(const std::string& method_name, const std::vector<std::any>& arguments) const;

        /** @return The name assigned to this API. */
        std::string get_name() const;

        /** @return The exposed script contents, or an empty vector if no script has been loaded. */
        std::vector<std::string> get_scripts() const;

        /** @return Names of all registered methods; their order is unspecified. */
        std::vector<std::string> get_method_names() const;

        /**
         * Returns the declared argument types for a registered method.
         * @param method_name Name of the method to inspect.
         * @return Argument types in callback parameter order.
         * @throws NQ_EXCEPTIONS::API::NoAPIMethodFound if no method has the specified name.
         */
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