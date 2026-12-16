# NQ-UI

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