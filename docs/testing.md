# Automated tests and continuous integration

The GitHub Actions workflow at `.github/workflows/ci.yml` runs for every push, pull request, and manual dispatch. A successful workflow means the application and test executable compiled and the registered CTest checks passed. The status badge in the README shows the latest workflow result; it is updated by GitHub and does not require the workflow to commit changes back to the repository.

## Checks run by CI

1. Install the Linux build dependencies (`GTKmm 4`, `WebKitGTK 6`, `pkg-config`, and UUID development files).
2. Configure the CMake project with testing enabled.
3. Compile both the `nq-app` application and `nq-api-tests` test executable.
4. Run CTest with failure output enabled.

## Automated API test cases

The `api_tests` CTest suite currently checks:

- An API preserves its configured namespace name.
- An empty API namespace is rejected.
- API methods can be registered and invoked with all supported argument types: string, integer, boolean, and vectors of each type.
- Registered method names and argument type metadata match the callback signature.
- A method callback receives the supplied arguments and its string return value is preserved.
- An empty method name is rejected.
- Calling an unregistered method fails.
- Calling a method with an incorrect number of arguments fails.

## Scope and limitations

CI compiles the desktop application but does not launch a GTK/WebKit window. The current automated suite covers the native `API` registration and dispatch layer; it does not yet test rendering, WebKit page loading, JavaScript-to-C++ IPC end-to-end, dialogs, window lifecycle, or packaging on other operating systems. Those behaviors require additional integration tests and, for UI flows, a graphical or headless display environment.