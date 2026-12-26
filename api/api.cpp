//
// Created by gustavo on 17/12/2026.
//

#include "nq-api/api/api.hpp"
#include "nq-api/exceptions/api/api-exceptions.hpp"

#include <fstream>
#include <sstream>
#include <stdexcept>
#include <utility>

NQ_UI::API::API(std::string codename) {
    if (codename.empty()) {
        throw NQ_EXCEPTIONS::API::APINameBlank("The API name can't be blank :(");
    }
    exposed_api = codename;
}

void NQ_UI::API::expose(std::string filepath) {
    std::ifstream file(filepath);

    if (!file.is_open()) {
        throw NQ_EXCEPTIONS::API::CantOpenAPIFile("Could not open file");
    }

    std::stringstream buffer;
    buffer << file.rdbuf();

    api_to_expose = buffer.str();
}

void NQ_UI::API::register_method(
    std::string method_name,
    std::vector<NQ_RETURN::RETURN_TYPE> argument_types,
    Method callback
) {
    if (method_name.empty()) {
        throw NQ_EXCEPTIONS::API::APIMethodBlank("The API method name can't be blank.");
    }

    methods.insert_or_assign(method_name, std::move(callback));
    method_argument_types.insert_or_assign(std::move(method_name), std::move(argument_types));
}

NQ_UI::API::ReturnPtr NQ_UI::API::call(
    const std::string& method_name,
    const std::vector<std::any>& arguments
) const {
    auto it = methods.find(method_name);

    if (it == methods.end()) {
        throw NQ_EXCEPTIONS::API::NoAPIMethodFound("No such `" + method_name + "`");
    }

    const auto argument_types = method_argument_types.find(method_name);
    if (argument_types == method_argument_types.end() || argument_types->second.size() != arguments.size()) {
        throw NQ_EXCEPTIONS::API::InvalidAPIMethodArguments("Invalid argument count for API method `" + method_name + "`.");
    }

    return it->second(arguments);
}

std::string NQ_UI::API::get_name() const {
    return exposed_api;
}

std::vector<std::string> NQ_UI::API::get_scripts() const {
    if (api_to_expose.empty()) {
        return {};
    }

    return {api_to_expose};
}

std::vector<std::string> NQ_UI::API::get_method_names() const {
    std::vector<std::string> names;
    names.reserve(methods.size());

    for (const auto& [name, callback] : methods) {
        names.push_back(name);
    }

    return names;
}

std::vector<NQ_RETURN::RETURN_TYPE> NQ_UI::API::get_method_argument_types(const std::string& method_name) const {
    auto it = method_argument_types.find(method_name);
    if (it == method_argument_types.end()) {
        throw NQ_EXCEPTIONS::API::NoAPIMethodFound("No such `" + method_name + "`");
    }

    return it->second;
}
