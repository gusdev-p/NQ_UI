#include "nq-api/event/events.hpp"

#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace {
    void require(bool condition, const std::string& message) {
        if (!condition) {
            throw std::runtime_error(message);
        }
    }

    void testCallbacksReceiveEmittedArguments() {
        NQ_EVENT::Event<int, std::string> event;
        int received_number = 0;
        std::string received_text;
        event.connect([&](int number, std::string text) {
            received_number = number;
            received_text = std::move(text);
        });

        event.emit(42, "payload");

        require(received_number == 42, "Callback did not receive the emitted number.");
        require(received_text == "payload", "Callback did not receive the emitted string.");
    }

    void testAllConnectedCallbacksReceiveEvent() {
        NQ_EVENT::Event<int> event;
        int first_count = 0;
        int second_count = 0;
        event.connect([&first_count](int) {
            ++first_count;
        });
        event.connect([&second_count](int) {
            ++second_count;
        });

        event.emit(1);
        event.emit(2);

        require(first_count == 2, "First callback did not receive every event.");
        require(second_count == 2, "Second callback did not receive every event.");
    }

    void testDisconnectRemovesOnlySelectedCallback() {
        NQ_EVENT::Event<> event;
        int disconnected_count = 0;
        int connected_count = 0;
        std::string disconnected_id = event.connect([&disconnected_count] {
            ++disconnected_count;
        });
        event.connect([&connected_count] {
            ++connected_count;
        });

        event.disconnect(disconnected_id);
        event.emit();

        require(disconnected_count == 0, "Disconnected callback was still invoked.");
        require(connected_count == 1, "Disconnecting one callback affected another callback.");
    }

    void runTest(const char* name, void (*test)()) {
        test();
        std::cout << "[PASS] " << name << '\n';
    }
}

int main() {
    try {
        runTest("callbacks receive emitted arguments", testCallbacksReceiveEmittedArguments);
        runTest("all connected callbacks receive each event", testAllConnectedCallbacksReceiveEvent);
        runTest("disconnect removes only the selected callback", testDisconnectRemovesOnlySelectedCallback);
    } catch (const std::exception& exception) {
        std::cerr << "[FAIL] " << exception.what() << '\n';
        return 1;
    }

    return 0;
}