# Examples

This example puts `main.cpp` and `index.html` in the same directory. It exposes a C++ method to JavaScript and sends a C++ event to the page after it loads.

## C++ application

```c++
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include "nq-ui.hpp"

int main() {
    NQ_UI::App app({.uuid = "com.example.nqui"});

    NQ_UI::API api("native");
    api.expose_method("greet", [](std::string name) -> NQ_UI::API::ReturnPtr {
        auto result = std::make_unique<NQ_RETURN::StringReturnType>();
        result->value = "Hello, " + name + "!";
        return result;
    });

    const auto page = (std::filesystem::path(__FILE__).parent_path() / "index.html").string();
    NQ_UI::WebView webview({.filepath = page});
    webview.setAPI(api);
    webview.onPageLoaded.connect([&webview](std::string, bool failed) {
        if (!failed) {
            webview.send("cpp-message", std::map<std::string, std::string>{
                {"message", "Hello from C++!"},
                {"source", "NQ-UI"}
            });
        }
    });

    NQ_UI::Window window({.title = "NQ-UI example"}, webview.get_widget());
    app.mount(window);
    return app.run();
}
```

## HTML page

```html
<!doctype html>
<html lang="en">
<head>
    <meta charset="utf-8">
    <title>NQ-UI example</title>
</head>
<body>
    <p id="greeting">Waiting for C++…</p>
    <p id="message">Waiting for an event…</p>
    <script>
        window.addEventListener("cpp-message", event => {
            document.getElementById("message").textContent =
                `${event.detail.message} (source: ${event.detail.source})`;
        });

        document.addEventListener("DOMContentLoaded", async () => {
            try {
                document.getElementById("greeting").textContent =
                    await window.native.greet("Ada");
            } catch (error) {
                document.getElementById("greeting").textContent = error.message;
            }
        });
    </script>
</body>
</html>
```

The API name (`native`) becomes a property on `window`, and exposed methods return JavaScript promises. `WebView::send` dispatches a `CustomEvent`; its payload is available as `event.detail`. Register the JavaScript event listener before sending the native event. See [NQ_UI](./namespaces/nq-ui.md) for the API details and [NQ_JSON](./namespaces/nq-json.md) for supported event payloads.