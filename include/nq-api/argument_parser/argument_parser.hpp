//
// Created by gustavo on 26/12/2026.
//

#ifndef NQ_APP_ARGUMENT_PARSER_HPP
#define NQ_APP_ARGUMENT_PARSER_HPP

#include <unordered_map>
#include <string>
#include <functional>

namespace NQ_APP {
    class ArgumentParser {
    private:
        std::unordered_map<std::string, std::function<void()>> callbacks;
        bool strict;
    public:
        ArgumentParser(bool strict = true) : strict(strict) {}

        /**
         * Add a callback to a specified argument.
         * @param argument The argument to receive the callback.
         * @param callback The callback to be executed when the argument is found.
         */
        void add_argument(const std::string& argument, std::function<void()> callback);

        /**
         * Search for the specified arguments.
         * @note When strict is 'true', if an argument was not found in the specified list, it will throw an exception.
         * @param argc The quantity of arguments.
         * @param argv The array of arguments.
         */
        void parse(int argc, char** argv);

        /**
         * Returns a boolean value that represents if the parser is using the 'strict' mode.
         * @return A boolean value that represents if the parser is using the 'strict' mode.
         */
        bool is_strict() const {
            return strict;
        }
    };
}

#endif //NQ_APP_ARGUMENT_PARSER_HPP