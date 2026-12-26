//
// Created by gustavo on 26/12/2026.
//

#include "nq-api/argument_parser/argument_parser.hpp"
#include "nq-api/exceptions/argument_parser/argument_parser_exceptions.hpp"

void NQ_APP::ArgumentParser::add_argument(const std::string& argument, std::function<void()> callback) {
    if (!callback) {
        throw NQ_EXCEPTIONS::ArgumentParser::EmptyCallback("The callback for the argument: '" + argument + "' is empty");
    }

    auto [it, inserted] = callbacks.emplace(argument, std::move(callback));

    if (!inserted) {
        throw NQ_EXCEPTIONS::ArgumentParser::CallbackAlreadyExists("The callback for argument: '" + argument + "' already exists");
    }
}

void NQ_APP::ArgumentParser::parse(int argc, char** argv) {
    for (int i = 1; i < argc; i++) {
        std::string arg = argv[i];

        auto it = callbacks.find(arg);

        if (it == callbacks.end()) {
            if (strict) {
                throw NQ_EXCEPTIONS::ArgumentParser::UnknownArgument("Unknown argument: '" + arg + "'");
            }
            continue;
        }

        it->second();
    }
}