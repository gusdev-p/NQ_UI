# NQ_EVENT Namespace

`NQ_EVENT::Event` is a small callback container used by `App`, `Window`, and `WebView`. The template arguments describe the values passed to every callback.

## `NQ_EVENT::Event<Args...>`

- **Base class:** none.
- **Public property:** none.
- **`std::string connect(std::function<void(Args...)> callback)`:** stores a callback and returns its generated UUID. Keep this ID if you may want to disconnect the callback later.
- **`void disconnect(std::string& uuid)`:** removes the callback associated with that UUID. The ID is passed by non-const reference.
- **`void emit(Args... args)`:** invokes every callback with the supplied arguments. Framework code normally emits its own events; calling `emit` yourself also invokes the connected callbacks.

Example:

```c++
#include <iostream>
#include "nq-ui.hpp"

NQ_UI::WebView webview({.filepath = "index.html"});
auto callback_id = webview.onPageLoaded.connect([](std::string url, bool failed) {
    std::cout << url << " failed: " << failed << '\n';
});

// Later, if the callback is no longer needed:
webview.onPageLoaded.disconnect(callback_id);
```

Connect callbacks before starting the application loop so that early events are not missed. Callbacks run when the event is emitted; they are not automatically moved to another thread.

## Events provided by framework classes

| Event | Type | When it is emitted |
| --- | --- | --- |
| `App::onClose` | `Event<>` | When the application shuts down. |
| `Window::onResize` | `Event<unsigned int, unsigned int>` | When its default width or height changes. The height-change path currently sends height then width; see [NQ_UI](./nq-ui.md). |
| `WebView::onURLChange` | `Event<std::string>` | When the WebView URI changes. |
| `WebView::onPageLoaded` | `Event<std::string, bool>` | After a successful page load; the current implementation emits `false` as the second argument. |
| `WebView::onPageFailed` | `Event<std::string, std::string>` | When loading fails; arguments are the URI and error message. |

These events are public properties on their respective classes, not global events.