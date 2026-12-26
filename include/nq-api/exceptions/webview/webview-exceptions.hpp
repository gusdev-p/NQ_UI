//
// Created by gustavo on 15/12/2026.
//

#ifndef NQ_APP_WEBVIEW_EXCEPTIONS_HPP
#define NQ_APP_WEBVIEW_EXCEPTIONS_HPP

#include <string>
#include <exception>

/**
 * Namespace to store all exceptions, split into each class.
 */
namespace NQ_EXCEPTIONS {
    namespace WebView {
        /**
         * Exception that are throw when you try to make any operation on a NQ_UI::WebView without the WebView even exists.
         */
        class NoWebViewFoundException : public std::exception {
        private:
            std::string message;
        public:
            NoWebViewFoundException(const std::string& message) : message(message) {}

            const char* what() const noexcept {
                return message.c_str();
            }
        };

        /**
         * Exception that are throw when you give too many custom parameters in the WebView.
         */
        class ToManyOptionsException : public std::exception {
        private:
            std::string message;
        public:
            ToManyOptionsException(const std::string& message) : message(message) {}

            const char* what() const noexcept {
                return message.c_str();
            }
        };

        /**
         * When you try to expose more than 1 API in the same webview
         */
        class TooManyAPIsToAttach : public std::exception {
        private:
            std::string message;
        public:
            TooManyAPIsToAttach(const std::string& message) : message(message) {}

            const char* what() const noexcept {
                return message.c_str();
            }
        };

        /**
         * When some error happen in the process to attach the IPC Handler.
         */
        class CantRegisterIPCHandler : public std::exception {
        private:
            std::string message;
        public:
            CantRegisterIPCHandler(const std::string& message) : message(message) {}

            const char* what() const noexcept {
                return message.c_str();
            }
        };
    }
}


#endif //NQ_APP_WEBVIEW_EXCEPTIONS_HPP
