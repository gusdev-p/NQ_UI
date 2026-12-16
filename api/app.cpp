//
// Created by gustavo on 15/12/2026.
//
#include "../include/nq-api/app/app.hpp"

NQ_UI::App::App(const NQ_CONFIGS::App& config): Gtk::Application(config.uuid) {
}

void NQ_UI::App::mount(NQ_UI::Window &window) {
    signal_activate().connect([&]() {
        add_window(window);
        window.present();
    });
}
