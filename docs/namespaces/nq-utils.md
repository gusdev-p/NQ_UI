# NQ_UTILS Namespace

`NQ_UTILS` contains small helper functions used by the framework.

## Functions

### `std::string generate_uuid()`

Generates and returns a random UUID string. The event system uses this function to identify connected callbacks. It is also available for application code that needs a UUID.

```c++
const std::string id = NQ_UTILS::generate_uuid();
```

This helper depends on the system UUID library (`libuuid`).