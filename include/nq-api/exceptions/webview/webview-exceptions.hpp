//
// Created by gustavo on 15/12/2026.
//

#ifndef NQ_APP_WEBVIEW_EXCEPTIONS_HPP
#define NQ_APP_WEBVIEW_EXCEPTIONS_HPP

#include <string>
#include <iostream>
#include <exception>

namespace NQ_EXCEPTIONS {
    namespace WebView {
        class NoWebViewFoundException : public std::exception {
        private:
            std::string message;
        public:
            NoWebViewFoundException(const std::string& message) : message(message) {}

            const char* what() const noexcept {
                return message.c_str();
            }
        };

        class ToManyOptionsException : public std::exception {
        private:
            std::string message;
        public:
            ToManyOptionsException(const std::string& message) : message(message) {}

            const char* what() const noexcept {
                return message.c_str();
            }
        };
    }
}


#endif //NQ_APP_WEBVIEW_EXCEPTIONS_HPP
