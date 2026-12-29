//
// Created by gustavo on 15/12/2026.
//

#include "nq-ui.hpp"
#include <iostream>
#include <filesystem>
#include <map>

int main(int argc, char **argv) {
    // create the app
    NQ_UI::App app({.uuid = "dev.gusdev.meuapphe"});

    // create the API
    NQ_UI::API api("nq");

    const auto project_root = std::filesystem::path(__FILE__).parent_path().parent_path();

    // expose the API
    api.expose((project_root / "src/js/nq_ui_api.js").string());

    // expose some methods
    api.expose_method("get_version", []() -> NQ_UI::API::ReturnPtr {
        auto version = std::make_unique<NQ_RETURN::StringReturnType>();
        version->value = NQ_UI_VERSION;
        return version;
    });

    api.expose_method("greet", [](std::string name, int age) -> NQ_UI::API::ReturnPtr {
        auto greet = std::make_unique<NQ_RETURN::StringReturnType>();
        greet->value = "Hello " + name + "! You are " + std::to_string(age) + " years old!";
        return greet;
    });

    // create the WebView
    NQ_UI::WebView webview({.filepath = (project_root / "examples/teste.html").string() });

    // set the WebView API
    webview.setAPI(api);

    // create the window
    NQ_UI::Window window({.title = "Meu App HEHE"}, webview.get_widget());

    // add the window to the app
    app.mount(window);

    // some callbacks example for the events

    // when the app is closed.
    auto closeCallback = app.onClose.connect([&]() {
        std::cout << "app closed!" << std::endl;
    });

    // when the WebView change the file or URL.
    auto newUrlCallback = webview.onURLChange.connect([&](std::string url) {
        std::cout << "new URL: "<< url << std::endl;
    });

    // when the URL or file was loaded
    auto urlLoadedCallback = webview.onPageLoaded.connect([&](std::string url, bool failedBefore) {
        std::cout << "page loaded: " << url << " Failed Before: " << failedBefore << std::endl;

        // send the message 'cpp-message' to the IPC
        webview.send("cpp-message", std::map<std::string, std::string>{
            {"message", "Hello from C++!"},
            {"source", "NQ_UI"}
        });

        // example of dialog usage
        window.ask_permission("Do you like NQ-UI?", [&](bool result) {
            if (result) {
                std:: cout << "user like!" << std::endl;
                window.warn("Thanks to like it!");
            } else {
                std:: cout << "user unlike!" << std::endl;
                window.warn("Why? :(");
            }
        });

        std::cout << "use dark mode? " << NQ_APP::System::use_dark_mode() << std::endl;
        std::cout << "accent color: " << NQ_APP::System::get_accent_color(window) << std::endl;
    });

    // when the URL or file fails on loading.
    auto urlFailedCallback = webview.onPageFailed.connect([&](std::string url, std::string error) {
        std::cerr << "Error in url: '" << url << "' error: " << error << std::endl;
    });

    // add custom help argument support
    NQ_APP::ArgumentParser args;

    args.add_argument("--help",  [&]() {
       std::cout << "Help to you? nah" << std::endl;
    });

    args.parse(argc, argv);

    // return the app execution
    return app.run();
}