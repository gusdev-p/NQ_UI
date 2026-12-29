# NQ_EXCEPTIONS Namespace

This page documents the framework's WebView-specific exception classes in `NQ_EXCEPTIONS::WebView`. They derive from `std::exception`; catch them by reference and use `what()` to read the message. Argument parser exceptions are documented with [NQ_APP](./nq-app.md).

## Exceptions

### `NQ_EXCEPTIONS::WebView::NoWebViewFoundException`

- **Base class:** `std::exception`.
- **Public constructor:** `NoWebViewFoundException(const std::string& message)`.
- **Public method:** `const char* what() const noexcept` returns the stored message.

This exception is used when an operation cannot proceed because the WebView object has no underlying WebKit view.

### `NQ_EXCEPTIONS::WebView::ToManyOptionsException`

- **Base class:** `std::exception`.
- **Public constructor:** `ToManyOptionsException(const std::string& message)`.
- **Public method:** `const char* what() const noexcept` returns the stored message.

The constructor of `NQ_UI::WebView` throws this exception when both `url` and `filepath` are set in its configuration. The class name is spelled `ToManyOptionsException` in the current API.

```c++
#include <iostream>
#include "nq-ui.hpp"

try {
    NQ_UI::WebView view({.url = "https://example.com", .filepath = "index.html"});
} catch (const NQ_EXCEPTIONS::WebView::ToManyOptionsException& error) {
    std::cerr << error.what() << '\n';
}
```

Other errors in the project may use standard exceptions such as `std::runtime_error` or `std::invalid_argument`; they are not all defined in this namespace.