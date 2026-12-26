//
// Created by gustavo on 22/12/2026.
//

#ifndef NQ_APP_EXECUTER_HPP
#define NQ_APP_EXECUTER_HPP

#include <iostream>
#include <cstdio>
#include <memory>
#include <array>
#include <string>


namespace NQ_UTILS {
    /**
     * Executes a command and return the output.
     * @param cmd The command to be executed
     * @return The command output
     */
    inline std::string execute(const char* cmd) {
        std::array<char, 128> buffer;
        std::string result;

        std::unique_ptr<FILE, decltype(&pclose)> pipe(
            popen(cmd, "r"),
            pclose
        );

        if (!pipe) {
            throw std::runtime_error("popen() failed");
        }

        while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
            result += buffer.data();
        }

        return result;
    }
}

#endif //NQ_APP_EXECUTER_HPP