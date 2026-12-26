//
// Created by gustavo on 26/12/2026.
//

#ifndef NQ_APP_ARGUMENT_PARSER_EXCEPTIONS_HPP
#define NQ_APP_ARGUMENT_PARSER_EXCEPTIONS_HPP

#include <string>
#include <exception>

namespace NQ_EXCEPTIONS {
    namespace ArgumentParser {
        /**
         * When you register two callbacks for the same argument.
         */
        class CallbackAlreadyExists : public std::exception {
        private:
            std::string message;
        public:
            CallbackAlreadyExists(std::string message) : message(message) {}

            const char* what() const noexcept {
                return message.c_str();
            }
        };

        /**
         * When the parser found an argument that was not specified.
         * @note Only will be thrown if the 'strict' mode is 'true'.
         */
        class UnknownArgument : public std::exception {
        private:
            std::string message;
        public:
            UnknownArgument(std::string message) : message(message) {}

            const char* what() const noexcept {
                return message.c_str();
            }
        };

        /**
         * When you don't specify any callback for the argument, like 'nullptr'
         */
        class EmptyCallback : public std::exception {
        private:
            std::string message;
        public:
            EmptyCallback(std::string message) : message(message) {}

            const char* what() const noexcept {
                return message.c_str();
            }
        };
    }
}

#endif //NQ_APP_ARGUMENT_PARSER_EXCEPTIONS_HPP