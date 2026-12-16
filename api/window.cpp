//
// Created by gustavo on 15/12/2026.
//

#include "../include/nq-api/window/window.hpp"

NQ_UI::Window::Window(const NQ_CONFIGS::Window& config, GtkWidget* webview) {
    set_size_request(
        static_cast<int>(config.width),
        static_cast<int>(config.height)
    );

    container.set_vexpand();
    container.set_hexpand();

    gtk_widget_set_hexpand(webview, true);
    gtk_widget_set_vexpand(webview, true);

    set_title(config.title);

    set_child(container);

    gtk_box_append(
        GTK_BOX(container.gobj()),
        GTK_WIDGET(webview)
    );
}