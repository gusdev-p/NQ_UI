# NQ-UI

[![Build and tests](https://github.com/gusdev-p/NQ_UI/actions/workflows/ci.yml/badge.svg)](https://github.com/gusdev-p/NQ_UI/actions/workflows/ci.yml)

<p align="center">
    <img src="assets/logo.svg" width="300">
</p>

A simple framework that has focus on HTML/CSS/JS UI. Inspired in the [Electron](https://www.electronjs.org/) and [Tauri](https://v2.tauri.app/).

## What is this framework for?

The NQ-UI was designed for Web Apps that has as the frontend: HTML/CSS/JS. And as the backend: C++. Allowing the developer to create UI with ease because of the HTML, but have control of the system with C++.

## How to use?

To use the NQ-UI framework is simple! Just clone this repository, and if you want, use the `src` directory to put your app, and compile with CMake! If you want to use it separately or don't want to use CMake just make sure the `include` and `api` directories are included! that are the only dependencies for the framework, obviously, unconsidering the `GTKmm-4.0` and `WebKitGTK-6.0`.

### Example of usage

Here is a simple example to create a simple app that opens the [Google](https://www.google.com).

```c++
#include "nq-ui.hpp" // this includes the hole thing. Even the exceptions.

int main() {
    // "NQ_UI" The main namespace.
    NQ_UI::App app({}); // use the empty array for a default configuration.
    NQ_UI::WebView webview({.url = "https://www.google.com"}); // not that this guy here uses a custom 'url' parameter on the config array. The rest of the values will be the default ones.
    NQ_UI::Window window({}, webview.get_widget());
    
    app.mount(window) // it tells to the NQ-UI that the 'window' variable is the principal atraction here.
    app.run() // autoexplicative.
}
```

For more information about other namespaces or what parameter each class has you may like check the [documentation](./docs).

## C++ and JavaScript IPC

Attach an `API` to a `WebView` to expose native methods. JavaScript calls return promises, and exposed methods can accept `std::string`, `int`, `bool`, or vectors of those types. Return values use the matching classes in `return_types.hpp`.

```c++
NQ_UI::API api("nq");
api.expose_method("get_version", []() -> NQ_UI::API::ReturnPtr {
    auto result = std::make_unique<NQ_RETURN::StringReturnType>();
    result->value = NQ_UI_VERSION;
    return result;
});

NQ_UI::WebView webview({.filepath = "path/to/index.html"});
webview.setAPI(api);
```

The API name is the JavaScript namespace, so the method above is available as `window.nq.get_version()`:

```js
const version = await window.nq.get_version();
```

Native exceptions and invalid argument types reject the returned promise. Only expose the API to content you trust, since pages loaded in the WebView can call registered native methods.

### Sending events from C++ to JavaScript

`WebView::send` dispatches a `CustomEvent` on `window`; its `detail` contains the serialized data. Scalars, vectors, and maps with `std::string` keys are supported, including nested vectors/maps and the return types from `return_types.hpp`.

```c++
webview.send("download-progress", std::map<std::string, int>{{"percent", 75}});
```

Listen for the channel in JavaScript and read the payload from `event.detail`:

```js
window.addEventListener("download-progress", event => {
    console.log(event.detail.percent); // 75
});
```

Send events after the page has loaded and registered its listener, and call `send` from the GTK/WebKit UI thread.

## Automated tests

GitHub Actions builds the application and runs all native CTest suites (API, Event, JSON encoding, and UUID) on every push and pull request. The badge at the top of this README displays the latest workflow result. The test cases and their current scope are documented in [docs/testing.md](./docs/testing.md).

## Contributing and security

See [CONTRIBUTING.md](./CONTRIBUTING.md) for contribution guidelines. Report security vulnerabilities through the private process in [SECURITY.md](./SECURITY.md), not in a public issue.