#include "nq-api/utils/uuid.hpp"

#include <cctype>
#include <exception>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>

namespace {
    void require(bool condition, const std::string& message) {
        if (!condition) {
            throw std::runtime_error(message);
        }
    }

    void testGeneratedUUIDFormatAndUniqueness() {
        std::set<std::string> generated;
        constexpr int count = 1000;

        for (int index = 0; index < count; ++index) {
            const std::string uuid = NQ_UTILS::generate_uuid();
            require(uuid.size() == 36, "Generated UUID did not have the canonical length.");

            for (std::size_t position = 0; position < uuid.size(); ++position) {
                const bool separator = position == 8 || position == 13 || position == 18 || position == 23;
                if (separator) {
                    require(uuid[position] == '-', "Generated UUID did not place a hyphen at a canonical position.");
                } else {
                    require(
                        std::isxdigit(static_cast<unsigned char>(uuid[position])) != 0,
                        "Generated UUID contained a non-hexadecimal character."
                    );
                }
            }

            require(generated.emplace(uuid).second, "UUID generator returned a duplicate value.");
        }

        require(generated.size() == count, "UUID generator returned fewer unique values than requested.");
    }

    void runTest(const char* name, void (*test)()) {
        test();
        std::cout << "[PASS] " << name << '\n';
    }
}

int main() {
    try {
        runTest("generated UUIDs have canonical format and are unique", testGeneratedUUIDFormatAndUniqueness);
    } catch (const std::exception& exception) {
        std::cerr << "[FAIL] " << exception.what() << '\n';
        return 1;
    }

    return 0;
}