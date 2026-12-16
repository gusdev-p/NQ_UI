//
// Created by gustavo on 15/12/2026.
//

#include "nq-ui.hpp"

int main() {
    NQ_UI::App app({.uuid = "dev.gusdev.meuapphe"});
    NQ_UI::WebView webview({.filepath = "/home/gustavo/CLionProjects/NQ-UI/include/nq-api/window/teste.html"});
    NQ_UI::Window window({.width = 1000, .title = "Meu App HEHE"}, webview.get_widget());

    app.mount(window);
    app.run();
}