//
// Created by gustavo on 21/12/2026.
//

#ifndef NQ_APP_DIALOG_HPP
#define NQ_APP_DIALOG_HPP

#include <string>
#include <vector>

#include "nq-api/window/window.hpp"

namespace NQ_UI {
    class Dialog {
    public:
        static void ask_permission(NQ_UI::Window& window, const std::string& message, std::function<void(bool)> callback);
        static void warn(NQ_UI::Window& window, const std::string& message);
    };
}

#endif //NQ_APP_DIALOG_HPP