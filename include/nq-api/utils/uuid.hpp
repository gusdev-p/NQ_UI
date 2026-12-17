//
// Created by gustavo on 16/12/2026.
//

#ifndef NQ_APP_UUID_HPP
#define NQ_APP_UUID_HPP

#include <uuid/uuid.h>
#include <string>

/**
 * Namespace to provide miscellaneous functions.
 */
namespace NQ_UTILS {
    /**
     * Generates a random UUID.
     * @return The random UUID as std::string.
     */
    inline std::string generate_uuid() {
        uuid_t uuid;
        uuid_generate(uuid);

        char string_uuid[37];
        uuid_unparse(uuid, string_uuid);
        return std::string(string_uuid);
    }
}

#endif //NQ_APP_UUID_HPP
