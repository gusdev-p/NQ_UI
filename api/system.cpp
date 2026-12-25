//
// Created by gustavo on 22/12/2026.
//

#include "nq-api/system/system.hpp"

#include <gtkmm.h>

bool NQ_UI::System::use_dark_mode() {
    auto settings = Gtk::Settings::get_default();

    return settings->property_gtk_application_prefer_dark_theme();
}

std::string NQ_UI::System::get_accent_color(Gtk::Widget& widget) {
    Gdk::RGBA color;

    auto context = widget.get_style_context();

    if (context->lookup_color("accent_color", color)) {
        return color.to_string();
    } else {
        return "";
    }
}
