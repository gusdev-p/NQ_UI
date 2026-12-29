# NQ_CONFIGS Namespace

`NQ_CONFIGS` contains the structures passed to framework constructors. Each structure has defaults, so `{}` is enough when you want the default settings.

## `NQ_CONFIGS::App`

Used by `NQ_UI::App`.

```c++
std::string uuid = "dev.gusdev-p.nq-ui";
```

- `uuid`: application identifier passed to `Gtk::Application`. Use a unique identifier for your application. The default is `dev.gusdev-p.nq-ui`.

Example:

```c++
NQ_UI::App app({.uuid = "com.example.notes"});
```

## `NQ_CONFIGS::Window`

Used by `NQ_UI::Window`.

```c++
unsigned int width = 600;
unsigned int height = 400;
bool set_size = true;
std::string title = "NQ-UI";
bool resizable = true;
bool frame = true;
bool modal = false;
bool closable = true;
```

- `width`, `height`: initial default window size, in pixels; defaults to `600` by `400`.
- `set_size`: whether to apply `width` and `height` as the initial default size; defaults to `true`. Set it to `false` to let the window choose its size automatically.
- `title`: title shown in the window frame; defaults to `NQ-UI`.
- `resizable`: whether the user can resize the window; defaults to `true`.
- `frame`: whether the window has its normal desktop decorations, such as a title bar; defaults to `true`.
- `modal`: whether the window is modal; defaults to `false`.
- `closable`: whether the window can be closed using the window manager's close control; defaults to `true`.

Example:

```c++
NQ_UI::WebView webview({.filepath = "index.html"});
NQ_UI::Window window(
    {.width = 900, .height = 600, .set_size = true, .title = "My application", .resizable = true},
    webview.get_widget()
);
```

## `NQ_CONFIGS::WebView`

Used by `NQ_UI::WebView`.

```c++
std::optional<std::string> url;
std::optional<std::string> filepath;
bool context_menu = false;
bool print_console = true;
```

- `url`: optional web address to load.
- `filepath`: optional local file path to load.
- `context_menu`: whether the browser's default right-click context menu is enabled; defaults to `false`.
- `print_console`: whether WebKit JavaScript `console.*` output is printed to the application console; defaults to `true`.

Set at most one of `url` and `filepath`. If neither is set, create the view and load a page later with `loadURL` or `loadFile`.

```c++
NQ_UI::WebView remote_page({.url = "https://example.com"});
NQ_UI::WebView local_page({.filepath = "examples/index.html", .context_menu = true});
```

Setting both `url` and `filepath` throws `NQ_EXCEPTIONS::WebView::ToManyOptionsException`.