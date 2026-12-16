# NQ_CONFIGS Namespace

This namespace was created to store all the config arrays for each existent class. don't know how to change your app title? maybe here you will discover!

## Config arrays

- `App`: by this initial version it only has one parameter, the `UUID`, or `uuid`.

```c++
std::string uuid = "dev.gusdev-p.nq-ui"
```

The `uuid` parameter is a simple **string** that tells to the GTK what is your `application_id`, The default value is my own credits to `NQ-UI`. By this version this is useless, but in future versions it will be useful, trust in the process.

---

- `Window`: Because this class represents the app window, it has way more parameters: `title`, `width`, `height`.

```c++
unsigned int width = 600;
unsigned int height = 400;

std::string title = "NQ-UI";
```

Here the parameters **width** and **height** has this 'unsigned' that tells that this number MUST be greater than 0, because you can't have a window with `-20px` of width. The default values for these guys are the classic `600x400`.

The `title` is a simple **string** that is used to show your app title, like `My incredible app!`. The default value is `NQ-UI`.

---

- `WebView`: As the piece that will show your HTML it is way more simple than the others. Parameters: `url` and `filepath`.

```c++
std::optional<std::string> url;
std::optional<std::string> filepath;
```

The `url` and `filepath` parameters is optional, don't have any default value. Note: They can't coexist so only use one, or be prepared for the arrival of an [Exception](./nq-exceptions.md).