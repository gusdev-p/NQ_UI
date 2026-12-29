//
// Created by gustavo on 21/12/2026.
//

#include "nq-api/dialog/dialog.hpp"

#include <iostream>

void NQ_UI::Dialog::ask_permission(
    NQ_UI::Window& window,
    const std::string& message,
    std::function<void(bool)> callback
) {
    auto* window_dialog = new NQ_UI::Window(
        { .set_size = false, .title = message, .resizable = false, .modal = true },
        nullptr
    );

    window_dialog->set_transient_for(window);

    auto& container = window_dialog->container;

    auto main_container = Gtk::make_managed<Gtk::Box>();
    main_container->set_orientation(Gtk::Orientation::VERTICAL);
    main_container->set_halign(Gtk::Align::FILL);
    main_container->set_valign(Gtk::Align::FILL);
    main_container->set_hexpand();
    main_container->set_vexpand();
    main_container->set_spacing(15);
    main_container->set_margin(24);

    // Question
    auto question_title = Gtk::make_managed<Gtk::Label>();
    question_title->set_halign(Gtk::Align::CENTER);
    question_title->set_valign(Gtk::Align::CENTER);
    question_title->set_markup(
        "<span size='large' weight='bold'>" +
        Glib::Markup::escape_text(message)+
        "</span>"
    );

    // Buttons
    auto buttons_box = Gtk::make_managed<Gtk::CenterBox>();
    buttons_box->set_halign(Gtk::Align::FILL);
    buttons_box->set_valign(Gtk::Align::CENTER);
    buttons_box->set_hexpand();
    buttons_box->set_vexpand();

    auto button_group = Gtk::make_managed<Gtk::Box>();
    button_group->set_orientation(Gtk::Orientation::HORIZONTAL);
    button_group->set_spacing(10);
    button_group->set_halign(Gtk::Align::CENTER);

    auto yes_button = Gtk::make_managed<Gtk::Button>("Yes");
    auto no_button = Gtk::make_managed<Gtk::Button>("No");

    yes_button->signal_clicked().connect([window_dialog, callback]() {
        callback(true);
        window_dialog->close();
    });

    no_button->signal_clicked().connect([window_dialog, callback]() {
        callback(false);
        window_dialog->close();
    });

    button_group->append(*yes_button);
    button_group->append(*no_button);

    buttons_box->set_center_widget(*button_group);

    main_container->append(*question_title);
    main_container->append(*buttons_box);

    container.append(*main_container);

    window_dialog->present();
}

void NQ_UI::Dialog::warn(NQ_UI::Window &window, const std::string &message) {
    auto* window_dialog = new NQ_UI::Window(
        { .set_size = false, .title = message, .resizable = false, .modal = true },
        nullptr
    );

    window_dialog->set_transient_for(window);

    auto& container = window_dialog->container;

    auto main_container = Gtk::make_managed<Gtk::Box>();
    main_container->set_orientation(Gtk::Orientation::VERTICAL);
    main_container->set_halign(Gtk::Align::FILL);
    main_container->set_valign(Gtk::Align::FILL);
    main_container->set_hexpand();
    main_container->set_vexpand();
    main_container->set_spacing(15);
    main_container->set_margin(24);

    // Question
    auto question_title = Gtk::make_managed<Gtk::Label>();
    question_title->set_halign(Gtk::Align::CENTER);
    question_title->set_valign(Gtk::Align::CENTER);
    question_title->set_markup(
        "<span size='large' weight='bold'>" +
        Glib::Markup::escape_text(message)+
        "</span>"
    );

    // Buttons
    auto buttons_box = Gtk::make_managed<Gtk::CenterBox>();
    buttons_box->set_halign(Gtk::Align::FILL);
    buttons_box->set_valign(Gtk::Align::CENTER);
    buttons_box->set_hexpand();
    buttons_box->set_vexpand();

    auto button_group = Gtk::make_managed<Gtk::Box>();
    button_group->set_orientation(Gtk::Orientation::HORIZONTAL);
    button_group->set_spacing(10);
    button_group->set_halign(Gtk::Align::CENTER);

    auto ok_button = Gtk::make_managed<Gtk::Button>("Ok");

    ok_button->signal_clicked().connect([window_dialog]() {
        window_dialog->close();
    });

    button_group->append(*ok_button);

    buttons_box->set_center_widget(*button_group);

    main_container->append(*question_title);
    main_container->append(*buttons_box);

    container.append(*main_container);

    window_dialog->present();
}


void NQ_UI::Dialog::ask_for_directory(NQ_UI::Window &window, PathCallback callback) {
    auto dialog = Gtk::FileDialog::create();

    dialog->set_title("Select a Directory");

    dialog->select_folder(
        window,
        [dialog, callback](const Glib::RefPtr<Gio::AsyncResult>& result) {
            try {
                auto folder = dialog->select_folder_finish(result);

                callback(folder->get_path());
            } catch (const Gtk::DialogError&) {
                callback(std::nullopt);
            }
    });
}

void NQ_UI::Dialog::ask_for_file(NQ_UI::Window &window, PathCallback callback) {
    auto dialog = Gtk::FileDialog::create();

    dialog->set_title("Select a File");

    dialog->open(
        window,
        [dialog, callback](const Glib::RefPtr<Gio::AsyncResult>& result) {
            try {
                auto file = dialog->open_finish(result);

                callback(file->get_path());
            } catch (const Gtk::DialogError&) {
                callback(std::nullopt);
            }
        }
    );
}