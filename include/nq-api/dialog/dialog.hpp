//
// Created by gustavo on 21/12/2026.
//

#ifndef NQ_APP_DIALOG_HPP
#define NQ_APP_DIALOG_HPP

#include <string>
#include <functional>
#include <optional>

#include "nq-api/window/window.hpp"

namespace NQ_UI {
    class Dialog {
    public:
        using PathCallback = std::function<void(std::optional<std::string>)>;

        /**
         *  Open a window with a question and buttons to confirm or deny.
         * @param window The parent window.
         * @param message The question to be displayed.
         * @param callback A callback that will receive a boolean value that tells if the user confirmed or denied.
         */
        static void ask_permission(NQ_UI::Window& window, const std::string& message, std::function<void(bool)> callback);

        /**
         * Display a warning message to the user.
         * @param window The parent window.
         * @param message The warning message to be displayed.
         */
        static void warn(NQ_UI::Window& window, const std::string& message);

        static void ask_for_file(NQ_UI::Window& window, PathCallback callback);

        static void ask_for_directory(NQ_UI::Window& window, PathCallback callback);
    };
}

#endif //NQ_APP_DIALOG_HPP