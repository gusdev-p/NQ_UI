//
// Created by gustavo on 15/12/2026.
//

#include "../include/nq-api/window/window.hpp"

// constructor
NQ_UI::Window::Window(const NQ_CONFIGS::Window& config, GtkWidget* webview) {
    set_default_size(
        static_cast<int>(config.width),
        static_cast<int>(config.height)
    );

    set_resizable(config.resizable);
    set_decorated(config.frame);
    set_deletable(config.closable);
    set_modal(config.modal);

    // onResize event support.
    property_default_width().signal_changed().connect([this]() {
        onResize.emit(
            static_cast<unsigned int>(get_width()),
            static_cast<unsigned int>(get_height())
        );
    });

    property_default_height().signal_changed().connect([this]() {
        onResize.emit(
            static_cast<unsigned int>(get_height()),
            static_cast<unsigned int>(get_width())
        );
    });

    // guarantee that the WebView and rest of the UI will be visible.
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