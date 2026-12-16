# NQ_EXCEPTIONS Namespace

Here is a dedicated namespace just to store all exceptions that the framework may throw on you face before your app runs perfectly. Got stuck in some exception? here you probably will find out how to solve.

## Exceptions

- `NoWebViewFoundException`: Some of the most simple and at the same time one of the most hard ones to fix. As the name says, this happens when your **WebView** don't exist anymore, probably because the lifecycle of C++ classes.

- `ToManyOptionsException`: This error is one of the most simple ones, basically it tells you that you give too many parameters for a class to configure. Here an example:

```c++
#include "nq-ui.hpp"

// [...]
NQ_UI::WebView webview({ .url = "https://www.google.com", .filepath = "/home/user/index.html" });
// [...]
```

Notice something out? if this exception pops up to you probably not. Basically here in the **WebView** you CAN'T give the parameters `url` and `filepath` at the same time, because each one overrides each one.

So... How do I fix? Simple, just remove `url` or the `filepath` parameter and done! this exception may not appear to you anymore.