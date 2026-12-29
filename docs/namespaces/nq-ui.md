# NQ_UI Namespace

`NQ_UI` contains the main classes used to build an application. Include `nq-ui.hpp` to use them.

## Classes

### `NQ_UI::App`

Represents the application and starts its GTK event loop.

- **Base class:** `Gtk::Application`.
- **Constructor:** `App(const NQ_CONFIGS::App& config)`; pass `{}` to use defaults.
- **Public method:** `void mount(NQ_UI::Window& window)` adds and presents the window when the application activates.
- **Public property:** `NQ_EVENT::Event<> onClose` is emitted when the application shuts down.

```c++
#include "nq-ui.hpp"

int main() {
    NQ_UI::App app({.uuid = "com.example.myapp"});
    NQ_UI::WebView view({.filepath = "index.html"});
    NQ_UI::Window window({}, view.get_widget());
    app.mount(window);
    return app.run();
}
```

As a `Gtk::Application`, `App` also provides GTKmm's inherited public API; see GTKmm documentation for those methods.

### `NQ_UI::Window`

Represents the native application window and places the supplied WebView inside it.

- **Base class:** `Gtk::Window`.
- **Constructor:** `Window(const NQ_CONFIGS::Window& config, GtkWidget* webview)`.
- **`void ask_permission(const std::string& message, std::function<void(bool)> callback)`:** displays a modal Yes/No question; the callback receives `true` for Yes and `false` for No.
- **`void warn(const std::string& message)`:** displays a modal message with an OK button.
- **Public property:** `NQ_EVENT::Event<unsigned int, unsigned int> onResize` is emitted when the window's default width or height changes. It is intended to provide dimensions; the current implementation's height-change callback emits height before width, so check the order if relying on this event.

```c++
NQ_UI::WebView view({.filepath = "index.html"});
NQ_UI::Window window({.title = "My app", .width = 800, .height = 500}, view.get_widget());
```

The configuration also controls resizability, decorations, modality, and whether the close control is enabled. See [NQ_CONFIGS](./nq-configs.md). Because it is a `Gtk::Window`, GTKmm's inherited public API is available too.

The window-level dialog helpers can be used without creating a `NQ_UI::Dialog` directly:

```c++
window.ask_permission("Save changes?", [](bool confirmed) {
    if (confirmed) {
        // Save the changes.
    }
});
window.warn("The file could not be opened.");
```

### `NQ_UI::Dialog`

Provides static dialog helpers that take a parent window:

- **`static void ask_permission(NQ_UI::Window& window, const std::string& message, std::function<void(bool)> callback)`:** opens a modal Yes/No question and passes the user's choice to the callback.
- **`static void warn(NQ_UI::Window& window, const std::string& message)`:** opens a modal message with an OK button.
- **`using PathCallback = std::function<void(std::optional<std::string>)>`:** callback type used by the file and directory selectors; it receives the selected path or `std::nullopt` if the dialog is cancelled or fails.
- **`static void ask_for_file(NQ_UI::Window& window, PathCallback callback)`:** opens a file chooser and passes the selected file path to the callback.
- **`static void ask_for_directory(NQ_UI::Window& window, PathCallback callback)`:** opens a directory chooser and passes the selected directory path to the callback.

This class is declared in `nq-api/dialog/dialog.hpp`, which is not included by the `nq-ui.hpp` umbrella header. Include the dialog header to use these static helpers. `Window::ask_permission` and `Window::warn` are available as alternatives for the first two operations.

```c++
#include "nq-api/dialog/dialog.hpp"

NQ_UI::Dialog::ask_for_file(window, [](std::optional<std::string> path) {
    if (path) {
        // Use the selected file path.
    }
});

NQ_UI::Dialog::ask_for_directory(window, [](std::optional<std::string> path) {
    if (path) {
        // Use the selected directory path.
    }
});
```

### `NQ_UI::WebView`

Displays a local HTML file or a web address. It uses composition rather than inheriting from a GTK or WebKit widget; use `get_widget()` when placing it in a `Window`.

- **Constructor:** `WebView(const NQ_CONFIGS::WebView& config)`.
- **Destructor:** `~WebView()` releases IPC-related WebKit handlers and scripts installed by the view.
- **`GtkWidget* get_widget() const`:** returns the GTK widget to place in a container.
- **`void loadFile(const std::string& filepath)`:** loads a local file.
- **`void loadURL(const std::string& url)`:** loads a URL.
- **`void setAPI(const NQ_UI::API& api)`:** attaches one native API to this view. Calling it more than once throws `std::runtime_error`.
- **`template<typename T> void send(const std::string& channel, const T& infos)`:** serializes supported data and dispatches a JavaScript `CustomEvent` on `window`; the payload is available as `event.detail`. Empty channel names are invalid. See [NQ_JSON](./nq-json.md).
- **Public property:** `NQ_EVENT::Event<std::string> onURLChange` emits the current URI when it changes.
- **Public property:** `NQ_EVENT::Event<std::string, bool> onPageLoaded` emits the URI and a boolean after a successful load. In the current implementation this event is emitted only when the boolean is `false`; failed loads are reported through `onPageFailed` instead.
- **Public property:** `NQ_EVENT::Event<std::string, std::string> onPageFailed` emits the URI and error message when loading fails.

```c++
#include <iostream>
#include "nq-ui.hpp"

NQ_UI::WebView view({.filepath = "index.html"});
view.onPageLoaded.connect([](std::string url, bool failed) {
    std::cout << "Loaded " << url << ", failed: " << failed << '\n';
});
view.loadURL("https://example.com");
```

The context menu is disabled by default; set `context_menu = true` in its configuration to enable the default browser menu.

### `NQ_UI::API`

Registers C++ methods that JavaScript can call through the WebView. The API name becomes the JavaScript object name. For example, `API("native")` exposes registered methods as `window.native.methodName(...)`.

- **Constructor:** `explicit API(std::string codename)`; an empty name is rejected.
- **Type alias:** `API::ReturnPtr` is `std::unique_ptr<NQ_RETURN::ReturnType>` and is the return type required from exposed callbacks.
- **`void expose(std::string filepath)`:** reads a JavaScript file and injects its contents into the page alongside the bridge. Failure to open the file throws `std::runtime_error`.
- **`template<typename Callable> void expose_method(std::string method_name, Callable&& callback)`:** registers a C++ callable; its supported argument types are inferred from the callable signature.
- **`template<typename... Args> ReturnPtr call(const std::string& method_name, Args&&... args) const`:** calls a registered method directly from C++ using individual arguments.
- **`ReturnPtr call(const std::string& method_name, const std::vector<std::any>& arguments) const`:** calls a method using a dynamic argument vector.
- **`std::string get_name() const`:** returns the API name.
- **`std::vector<std::string> get_scripts() const`:** returns the JavaScript source loaded by `expose`; empty when no file was exposed.
- **`std::vector<std::string> get_method_names() const`:** returns registered method names.
- **`std::vector<NQ_RETURN::RETURN_TYPE> get_method_argument_types(const std::string& method_name) const`:** returns the declared argument types; throws if the method does not exist.

Supported IPC arguments are `std::string`, `int`, `bool`, and `std::vector` of each of those types. A callback must return one of the `NQ_RETURN` objects wrapped in `ReturnPtr` (or a null pointer). Wrong argument counts/types or C++ exceptions reject the JavaScript promise.

```c++
#include "nq-ui.hpp"

NQ_UI::API api("native");
api.expose_method("greet", [](std::string name) -> NQ_UI::API::ReturnPtr {
    auto result = std::make_unique<NQ_RETURN::StringReturnType>();
    result->value = "Hello, " + name + "!";
    return result;
});

NQ_UI::WebView view({.filepath = "index.html"});
view.setAPI(api);
```

JavaScript:

```js
const greeting = await window.native.greet("Ada");
```

Only attach native methods to pages you trust: page scripts can invoke every method registered on the WebView.