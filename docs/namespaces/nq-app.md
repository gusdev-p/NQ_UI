# NQ_APP Namespace

`NQ_APP` contains helpers for command-line arguments and system integration. Include `nq-ui.hpp` to use these classes.

## `NQ_APP::ArgumentParser`

Registers a callback for an exact argument string and invokes it when that string appears in `argv`.

- **Constructor:** `ArgumentParser(bool strict = true)`; strict mode rejects every command-line argument that has not been registered.
- **`void add_argument(const std::string& argument, std::function<void()> callback)`:** registers one callback. Registering the same argument twice throws `NQ_EXCEPTIONS::ArgumentParser::CallbackAlreadyExists`; passing an empty callback throws `NQ_EXCEPTIONS::ArgumentParser::EmptyCallback`.
- **`void parse(int argc, char** argv)`:** scans arguments starting at `argv[1]`. In non-strict mode, unregistered arguments are ignored. A registered callback runs for every matching occurrence.
- **`bool is_strict() const`:** reports whether strict mode is enabled.

```c++
#include <iostream>
#include "nq-ui.hpp"

int main(int argc, char** argv) {
    NQ_APP::ArgumentParser args(false);
    args.add_argument("--help", [] {
        std::cout << "Usage: my-app [--help]" << '\n';
    });
    args.parse(argc, argv);
}
```

`parse` does not consume or rewrite arguments, and this parser does not parse option values. In strict mode, an unknown argument throws `NQ_EXCEPTIONS::ArgumentParser::UnknownArgument`. Include `nq-api/exceptions/argument_parser/argument_parser_exceptions.hpp` if you need to catch any of these specific exception types.

## `NQ_APP::System`

Static helpers for common desktop environment details:

- **`bool use_dark_mode()`**: returns GTK's current preference for a dark application theme.
- **`std::string get_accent_color(Gtk::Widget& widget)`**: returns the widget's `accent_color` as an RGBA string, or an empty string when the color is unavailable.
- **`std::string get_home_directory()`**: returns the current user's home directory, or an empty string if it cannot be determined.
- **`std::string get_config_directory()`**: uses `XDG_CONFIG_HOME`, falling back to `$HOME/.config`.
- **`std::string get_cache_directory()`**: uses `XDG_CACHE_HOME`, falling back to `$HOME/.cache`.
- **`std::string get_temp_directory()`**: uses `TMPDIR`, falling back to `/tmp`.
- **`void open_url(const std::string& url)`**: asks `xdg-open` to open a non-empty URL using the desktop's default handler. This helper depends on `xdg-open` being available.

```c++
#include <iostream>
#include "nq-ui.hpp"

// After creating a NQ_UI::Window named `window`:
std::cout << "Dark theme: " << NQ_APP::System::use_dark_mode() << '\n';
std::cout << "Config directory: " << NQ_APP::System::get_config_directory() << '\n';
std::cout << "Accent color: " << NQ_APP::System::get_accent_color(window) << '\n';
NQ_APP::System::open_url("https://example.com");
```