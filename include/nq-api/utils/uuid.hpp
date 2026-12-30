//
// Created by gustavo on 16/12/2026.
//

#ifndef NQ_APP_UUID_HPP
#define NQ_APP_UUID_HPP

#include <string>
#ifdef _WIN32
#include <iomanip>
#include <objbase.h>
#include <sstream>
#include <stdexcept>
#else
#include <uuid/uuid.h>
#endif

/**
 * Namespace to provide miscellaneous functions.
 */
namespace NQ_UTILS {
    /**
     * Generates a random UUID.
     * @return The random UUID as std::string.
     */
    inline std::string generate_uuid() {
#ifdef _WIN32
        GUID uuid;
        if (FAILED(CoCreateGuid(&uuid))) {
            throw std::runtime_error("Could not generate a UUID.");
        }

        std::ostringstream result;
        result << std::hex << std::setfill('0')
               << std::setw(8) << uuid.Data1 << '-'
               << std::setw(4) << uuid.Data2 << '-'
               << std::setw(4) << uuid.Data3 << '-'
               << std::setw(2) << static_cast<unsigned int>(uuid.Data4[0])
               << std::setw(2) << static_cast<unsigned int>(uuid.Data4[1]) << '-';
        for (std::size_t index = 2; index < 8; ++index) {
            result << std::setw(2) << static_cast<unsigned int>(uuid.Data4[index]);
        }
        return result.str();
#else
        uuid_t uuid;
        uuid_generate(uuid);

        char string_uuid[37];
        uuid_unparse(uuid, string_uuid);
        return std::string(string_uuid);
#endif
    }
}

#endif //NQ_APP_UUID_HPP
