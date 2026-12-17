//
// Created by gustavo on 15/12/2026.
//

#include "nq-ui.hpp"
#include <iostream>

int main() {
    NQ_UI::App app({.uuid = "dev.gusdev.meuapphe"});
    NQ_UI::WebView webview({.url = "https://www.google.com"});
    NQ_UI::Window window({.title = "Meu App HEHE"}, webview.get_widget());

    app.mount(window);

    auto closeCallback = app.onClose.connect([&]() {
        std::cout << "app closed!" << std::endl;
    });

    auto newUrlCallback = webview.onURLChange.connect([&](std::string url) {
        std::cout << "new URL: "<< url << std::endl;
    });

    auto urlLoadedCallback = webview.onPageLoaded.connect([&](std::string url, bool failedBefore) {
        std::cout << "page loaded: " << url << " Failed Before: " << failedBefore << std::endl;
    });

    auto urlFailedCallback = webview.onPageFailed.connect([&](std::string url, std::string error) {
        std::cerr << "Error in url: '" << url << "' error: " << error << std::endl;
    });

    return app.run();
}