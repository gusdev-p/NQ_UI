# Contributing to NQ-UI

Thank you for your interest in improving NQ-UI. Contributions are welcome through GitHub pull requests.

## Issues and pull requests

- Check existing issues and pull requests before starting work to avoid duplicating an effort.
- You may open a pull request directly; an issue is not required first. For large changes, discussing the approach in an issue before implementation is encouraged.
- For bug reports, include the NQ-UI version or commit, operating system, relevant dependency versions, steps to reproduce, and expected versus actual behavior.
- For feature proposals, describe the use case and the behavior you expect.
- Keep each pull request focused. Include a clear summary, explain why the change is needed, and link related issues when applicable.
- Update documentation or examples when the public behavior or API changes.
- Ensure the CI workflow passes and request maintainer review. Changes are merged after CI passes and a maintainer has reviewed them.

## Build and tests

On Linux, install GTKmm 4, WebKitGTK 6, `pkg-config`, and UUID development files. On Windows, install the WebView2 SDK and Runtime and set `NQ_WEBVIEW2_ROOT` to the extracted SDK package root. Then configure, build, and run the tests:

```sh
cmake -S . -B build -DBUILD_TESTING=ON
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

The automated tests cover API registration, events, UUID generation, and JSON encoding; Windows also tests JSON IPC decoding. They do not launch a native window or provide end-to-end WebView coverage; see [docs/testing.md](./docs/testing.md) for the current scope.

## Code and collaboration

- Follow the style and conventions used by nearby code. The project uses C++20.
- Add or update tests for behavior changes where practical, and include the test commands you ran in the pull request description.
- Keep discussion constructive and focused on the code and its behavior.
- NQ-UI does not currently require a Contributor License Agreement (CLA) or Developer Certificate of Origin (DCO).

Opening a pull request does not guarantee that it will be accepted; maintainers may request changes or discuss alternatives before merging.