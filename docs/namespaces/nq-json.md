# NQ_JSON Namespace

`NQ_JSON` contains the JSON conversion helpers used internally by the IPC bridge and `NQ_UI::WebView::send`. Most application code should call `WebView::send` or return an `NQ_RETURN` object rather than using the low-level JavaScriptCore helpers directly.

## Common use: `encodeValue`

`encodeValue(value)` returns a JSON string. Supported values include strings, booleans, integral and floating-point numbers, vectors, `std::map` or `std::unordered_map` with `std::string` keys, and `NQ_RETURN::ReturnType` objects or pointers. Vectors and maps can contain supported values recursively. Non-finite floating-point numbers are rejected.

```c++
#include <map>
#include <vector>
#include "nq-ui.hpp"

const auto json = NQ_JSON::encodeValue(
    std::map<std::string, std::vector<int>>{{"scores", {7, 9}}}
);
// {"scores":[7,9]}
```

A null `NQ_RETURN::ReturnType` pointer is encoded as JSON `null`. `WebView::send` uses the same encoding and then dispatches a `CustomEvent`; see [NQ_UI](./nq-ui.md).

## Public helper types and functions

The following functions are available in the header. Helpers taking `JSCValue*` or `JSCContext*` are intended for the WebKit IPC implementation, not ordinary application logic.

- **`JSCValueUnref::operator()(JSCValue*)`** releases a non-null JavaScriptCore value. `JSCValuePtr` is a `std::unique_ptr<JSCValue, JSCValueUnref>` alias that uses it.
- **`jsonString(const std::string&)`** encodes a string literal with JSON escaping.
- **`readString(JSCValue*)`** reads a JavaScript string or throws `std::invalid_argument` when the value is not a string.
- **`readNumber(JSCValue*)`** reads an integer-valued JavaScript number in the C++ `int` range; other values are rejected.
- **`readArray<T>(JSCValue*, Converter)`** reads a JavaScript array by applying the supplied converter to each element.
- **`decodeArgument(JSCValue*, NQ_RETURN::RETURN_TYPE)`** converts one IPC argument into the corresponding `std::any` value.
- **`decodeMethodName(JSCValue*)`** reads the method name from an IPC request object.
- **`decodeArguments(JSCValue*, const std::string&, const std::vector<NQ_RETURN::RETURN_TYPE>&)`** validates and converts an IPC argument array.
- **`requireReturnType<T>(const NQ_RETURN::ReturnType*)`** checks that a return object has the expected derived type; otherwise throws `std::runtime_error`.
- **`jsonArray<T>(const std::vector<T>&, Encoder)`** serializes a vector using a supplied element encoder.
- **`encodeReturnValue(const NQ_RETURN::ReturnType*)`** converts one of the six supported return objects to JSON; a null pointer becomes `null`.
- **`encodeValue(...)` overloads** serialize strings and string views, C strings, booleans, integral or floating-point numbers, return objects or pointers, vectors, and maps with string keys.
- **`parseJson(JSCContext*, const std::string&)`** parses JSON into a managed JavaScriptCore value (`JSCValuePtr`).

These helpers depend on WebKitGTK's JavaScriptCore types and may throw standard exceptions for invalid values or unsupported return types.