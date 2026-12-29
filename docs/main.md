# NQ-UI Documentation

NQ-UI is a C++ framework for desktop applications with an HTML, CSS, and JavaScript interface. It uses GTKmm 4 and WebKitGTK 6 to host web content in a native window and can expose selected C++ methods to JavaScript.

## Getting started

The project requires C++20, CMake 4.4 or newer, GTKmm 4, WebKitGTK 6, `pkg-config`, and the UUID development library. On Debian or Ubuntu, install the native dependencies with:

```sh
sudo apt-get install libgtkmm-4.0-dev libwebkitgtk-6.0-dev pkg-config uuid-dev
```

Configure and build the repository with CMake:

```sh
cmake -S . -B build
cmake --build build --parallel
```

Include `nq-ui.hpp` to access the main UI and application classes. A minimal application creates an `App`, a `WebView`, and a `Window`, then mounts the window and starts the application loop:

```c++
#include "nq-ui.hpp"

int main() {
    NQ_UI::App app({});
    NQ_UI::WebView webview({.filepath = "index.html"});
    NQ_UI::Window window({}, webview.get_widget());

    app.mount(window);
    return app.run();
}
```

Use either `filepath` to load a local page or `url` to load a web address. Do not set both. See [NQ_CONFIGS](./namespaces/nq-configs.md) for all settings and [NQ_EXCEPTIONS](./namespaces/nq-exceptions.md) for WebView-specific exceptions.

For a complete example that connects a JavaScript page to C++ and sends an event back to the page, see [Examples](./examples.md).

## Namespaces

- [NQ_UI](./namespaces/nq-ui.md): Main application, window, WebView, and native JavaScript API classes.

- [NQ_APP](./namespaces/nq-app.md): Command-line argument parsing and system integration helpers.

- [NQ_CONFIGS](./namespaces/nq-configs.md): Configuration structures and their default values.

- [NQ_EVENT](./namespaces/nq-event.md): Reusable callback events and the events exposed by framework classes.

- [NQ_RETURN](./namespaces/nq-return-types.md): Types used to return values from C++ methods exposed to JavaScript.

- [NQ_EXCEPTIONS](./namespaces/nq-exceptions.md): Exceptions specific to WebView configuration and use.

- [NQ_UTILS](./namespaces/nq-utils.md): Small utility functions included by the framework.

- [NQ_JSON](./namespaces/nq-json.md): Low-level JSON conversion helpers used by IPC and `WebView::send`.

## Suggested reading order

1. Read [NQ_CONFIGS](./namespaces/nq-configs.md) to choose the page and window settings.
2. Read [NQ_UI](./namespaces/nq-ui.md) to create the app and understand its public classes.
3. Follow the [complete example](./examples.md) to connect C++ and JavaScript.
4. Read [NQ_EVENT](./namespaces/nq-event.md) for native callbacks and [NQ_RETURN](./namespaces/nq-return-types.md) for IPC results.