//
// Created by gustavo on 16/12/2026.
//

#ifndef NQ_APP_EVENTS_HPP
#define NQ_APP_EVENTS_HPP

#include <functional>
#include <unordered_map>

#include "nq-api/utils/uuid.hpp"

namespace NQ_EVENT {
    /**
     * Represents a triggerred event when something happens.
     */
    template<typename... Args>
    class Event {
    private:
        std::unordered_map<std::string, std::function<void(Args...)>> callbacks;

    public:
        /**
         * Connects a function or a lambda to the event.
         * @param callback A function or a lambda that can have any arguments.
         * @return The callback generated UUID.
         */
        std::string connect(std::function<void(Args...)> callback) {
            auto uuid = NQ_UTILS::generate_uuid();

            callbacks.emplace(uuid, std::move(callback));

            return uuid;
        }

        /**
         * Disconnect a function or a lambda using the callback UUID.
         * @param uuid The callback UUID.
         */
        void disconnect(std::string& uuid) {
            callbacks.erase(uuid);
        }

        /**
         * Emits the event and trigger all the callbacks.
         * @param args Arguments to be passed to each callback.
         */
        void emit(Args... args) {
            for (auto& [uuid, callback]: callbacks) {
                callback(args...);
            }
        }
    };
}

#endif //NQ_APP_EVENTS_HPP
