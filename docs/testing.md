# Automated tests and continuous integration

The GitHub Actions workflow at `.github/workflows/ci.yml` runs for every push, pull request, and manual dispatch. A successful workflow means the application and all four test executables compiled and the registered CTest suites passed. The status badge in the README shows the latest workflow result; it is updated by GitHub and does not require the workflow to commit changes back to the repository.

## Checks run by CI

1. Install the platform dependencies: Linux uses `GTKmm 4`, `WebKitGTK 6`, `pkg-config`, and UUID development files; Windows uses the WebView2 SDK and Runtime.
2. Configure the CMake project with testing enabled. Windows builds must pass `NQ_WEBVIEW2_ROOT` pointing at the extracted SDK package.
3. Compile the `nq-app` application and the `nq-api-tests`, `nq-event-tests`, `nq-json-tests`, and `nq-uuid-tests` executables.
4. Run the `api_tests`, `event_tests`, `json_tests`, and `uuid_tests` CTest suites with failure output enabled.

## Automated test coverage

The `api_tests` suite checks:

- An API preserves its configured namespace name.
- An empty API namespace is rejected.
- API methods can be registered and invoked with all supported argument types: string, integer, boolean, and vectors of each type.
- Registered method names and argument type metadata match the callback signature.
- A method callback receives the supplied arguments and its string return value is preserved.
- An empty method name is rejected.
- Calling an unregistered method fails.
- Calling a method with an incorrect number of arguments fails.
- Calling a method with an incorrect argument type fails.
- Replacing a method updates its callback and argument metadata without adding a duplicate name.
- Looking up argument metadata for an unregistered method fails.
- A valid JavaScript file can be exposed and a missing file is rejected.

The `event_tests` suite checks:

- Connected callbacks receive emitted arguments and every event emission.
- Disconnecting one callback does not invoke it again or affect other callbacks.

The `json_tests` suite checks:

- JSON escaping for quotes, backslashes, control characters, and map keys.
- Serialization of scalar values, vectors, nested maps, and all six API return types.
- Null return values serialize as `null`; non-finite numbers and mismatched return types are rejected.
- Windows additionally checks JSON IPC parsing, Unicode escapes, all supported argument types, duplicate properties, malformed input, and type/range failures.

The `uuid_tests` suite checks:

- Generated UUIDs use the canonical 36-character hexadecimal form with hyphens.
- A sample of 1,000 generated UUIDs contains no duplicates.

## Scope and limitations

CI compiles the Linux desktop application but does not launch a GTK/WebKit window. The current Windows backend is not exercised by the repository's CI workflow; Windows compilation requires the Microsoft WebView2 SDK and Runtime. JSON unit tests cover Windows IPC decoding but not JavaScript-to-C++ IPC end-to-end. Rendering, page loading, dialogs, window lifecycle, and packaging remain outside the automated suites and require a Windows graphical environment for integration testing.