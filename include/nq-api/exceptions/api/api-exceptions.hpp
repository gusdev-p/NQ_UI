//
// Created by gustavo on 25/12/2026.
//

#ifndef NQ_APP_API_EXCEPTIONS_HPP
#define NQ_APP_API_EXCEPTIONS_HPP

#include <string>
#include <exception>

namespace NQ_EXCEPTIONS {
    namespace API {
        /**
         * When the API name is blank.
         */
        class APINameBlank: public std::exception {
        private:
            std::string message;
        public:
            APINameBlank(const std::string& message): message(message) {}

            const char* what() const noexcept {
                return message.c_str();
            }
        };

        /**
         * When the API Method name is blank
         */
        class APIMethodBlank: public APINameBlank {
        public:
            APIMethodBlank(const std::string& message) : APINameBlank(message) {}
        };

        /**
         * When the specified API Method don't exist.
         */
        class NoAPIMethodFound: std::exception {
        private:
            std::string message;
        public:
            NoAPIMethodFound(const std::string& message) : message(message) {}

            const char* what() const noexcept {
                return message.c_str();
            }
        };

        /**
         * When you give the wrong arguments to the API Method.
         * @note It can be thrown because of too much/few arguments, or invalid types.
         */
        class InvalidAPIMethodArguments : public std::exception {
        private:
            std::string message;
        public:
            InvalidAPIMethodArguments(const std::string& message) : message(message) {}

            const char* what() const noexcept {
                return message.c_str();
            }
        };

        /**
         * When the file specified can't be opened to expose the frontend of the API
         * @note This can happen because the file don't exist or by other reasons.
         */
        class CantOpenAPIFile: public std::exception {
        private:
            std::string message;
        public:
            CantOpenAPIFile(const std::string& message) : message(message) {}

            const char* what() const noexcept {
                return message.c_str();
            }
        };
    }
}

#endif //NQ_APP_API_EXCEPTIONS_HPP