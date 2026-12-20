# NQ_RETURN Namespace

`NQ_RETURN` contains the value classes returned by native C++ methods exposed through `NQ_UI::API`. Each returned value is converted to the matching JavaScript value.

## `RETURN_TYPE`

The enum identifies the supported return categories:

| Enum value | C++ value | JavaScript value |
| --- | --- | --- |
| `STRING` | `std::string` | string |
| `STRING_LIST` | `std::vector<std::string>` | array of strings |
| `NUMBER` | `int` | number |
| `NUMBER_LIST` | `std::vector<int>` | array of numbers |
| `BOOLEAN` | `bool` | boolean |
| `BOOLEAN_LIST` | `std::vector<bool>` | array of booleans |

## Base class: `ReturnType`

- **Base class:** none.
- **Public constructor:** `ReturnType(RETURN_TYPE type)` stores the value category.
- **Public destructor:** virtual destructor, so derived objects can be safely destroyed through a base pointer.
- **`RETURN_TYPE get_type() const`:** returns the stored category.
- **Public properties:** none; the type identifier is private.

## Concrete return classes

All six classes derive from `ReturnType`. Their constructors set the matching `RETURN_TYPE` value.

| Class | Public value property | Default value |
| --- | --- | --- |
| `StringReturnType` | `std::string value` | empty string |
| `StringListReturnType` | `std::vector<std::string> values` | empty vector |
| `NumberReturnType` | `int value` | `0` |
| `NumberListReturnType` | `std::vector<int> values` | empty vector |
| `BooleanReturnType` | `bool value` | `true` |
| `BooleanListReturnType` | `std::vector<bool> values` | empty vector |

Each concrete class has a public default constructor and no additional public methods. Set its `value` or `values` property before returning it from a callback:

```c++
#include "nq-ui.hpp"

NQ_UI::API api("native");
api.expose_method("get_count", []() -> NQ_UI::API::ReturnPtr {
    auto result = std::make_unique<NQ_RETURN::NumberReturnType>();
    result->value = 42;
    return result;
});
```

The JavaScript caller receives the primitive value (`42`), not a C++ wrapper object. `BooleanReturnType` defaults to `true`, so set `value` explicitly when returning false.