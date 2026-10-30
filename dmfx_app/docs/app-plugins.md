# DMFX App Plugins

DMFX App Plugins extend the GUI Summary mode with custom Qt views.
Summary is the default view when no specific view flag is passed. Plugins are
shared libraries loaded at runtime with `--plugin-path` and built
against the app-plugin API in `dmfx_app/include/dm/Plugin`.

This is separate from the linker `DMFXPlugin` (`ld.eld` plugin). The app
plugin API is for GUI extensions.

## Runtime Integration

- App plugin loading supports Summary mode and direct plugin launch mode.
- Use `--plugin-path <path>` when launching the default Summary view, or pass
  `--summary --plugin-path <path>` explicitly.
- Use `--plugin-view --plugin-path <path>` to open the first loaded plugin
  window directly (without showing Summary first).
- Use `--plugin-inputs-dir <path>` to pass an input-data directory string to
  loaded app plugins (plugin-defined usage).
- `<path>` can be:
  - a single plugin library file; or
  - a directory containing plugin libraries.
- Supported library extensions:
  - Linux: `.so`
  - Windows: `.dll`

Example:

```console
dmfx --map-file build/app.map.bin \
  --plugin-path /path/to/libmy-custom-table-plugin.so
```

Direct plugin-view launch:

```console
dmfx --plugin-view \
  --plugin-path /path/to/libmy-custom-table-plugin.so
```

Direct launch with plugin input directory:

```console
dmfx --plugin-view \
  --plugin-path /path/to/libmy-custom-table-plugin.so \
  --plugin-inputs-dir /path/to/table-inputs
```

Directory example:

```console
dmfx --map-file build/app.map.bin \
  --plugin-path /path/to/plugins/
```

Loaded plugins are shown as toolbar actions in the Summary window. Clicking an
action opens that plugin's view in a separate window.

## API Surface

Primary headers:

- `dm/Plugin/DMFXAppPlugin.h`
- `dm/Plugin/DMFXAppPluginLoader.h`

### `DMFXAppPlugin`

Implement a class derived from `DMFX::DMFXAppPlugin`.

Key methods:

- constructor: `DMFXAppPlugin("<default name>")`
- `QString GetName() const`
- `virtual QString GetTitle() const`
- `virtual void Init(const QString &options)`
- `virtual void Destroy()`
- `virtual QWidget *CreateView(const MapConfig *config, QWidget *parent)`

Lifecycle:

1. Loader creates plugin instance (`CreateDMFXAppPlugin` export).
2. Loader calls `Init(options)`.
3. User triggers plugin action; app calls `CreateView(...)`.
4. On unload/app shutdown, loader calls `Destroy()` then destroys plugin
   instance (`DestroyDMFXAppPlugin` export) and unloads library.

### Factory Exports

Use `DMFX_DECLARE_APP_PLUGIN(YourPluginClass)` in exactly one source file.
This macro exports:

- `CreateDMFXAppPlugin`
- `DestroyDMFXAppPlugin`

If exports are missing, loading fails with
`does not export DMFX app factory`.

### View Helper APIs

`DMFXAppPlugin` also exposes generic static helpers for manipulating any
view -- the `QWidget *` returned by `CreateView` (yours or another
plugin's) -- regardless of how that view was built:

- `static QString GetViewTitle(const QWidget *view)` /
  `static void SetViewTitle(QWidget *view, const QString &title)` --
  read/write the view's window title. Works on any `QWidget`.
- `static void ShowStatusMessage(QWidget *view, const QString &message, StatusMessageSeverity severity = StatusMessageSeverity::Info)` /
  `static void ClearStatusMessage(QWidget *view)` -- show/clear a message on
  the status bar of the view's owning top-level window (resolved via
  `view->window()`). If that window has a `DMFXStatusBar` installed (for
  example via `DMFXStatusBar::enable()`, or by having been built with
  `CustomViewGenerator`), the message uses `DMFXStatusBar`'s
  severity-aware styling; otherwise it falls back to the window's plain
  `QStatusBar::showMessage()`/`clearMessage()`. A no-op if the view has no
  owning `QMainWindow`.
- `static int AddTableRow(QWidget *view, const QStringList &values, const QString &tableName = QString(), int row = -1)` --
  inserts a row into a `QTableWidget` found in `view`, filling columns from
  `values` (extra values beyond the table's column count are ignored).
  `row < 0` or `row > rowCount()` appends at the end. Returns the inserted
  row index, or `-1` if no matching table was found.
- `static bool RemoveTableRow(QWidget *view, int row, const QString &tableName = QString())` --
  removes a row by index. Returns `false` if no matching table was found or
  `row` is out of range.
- `static bool SetTableCellText(QWidget *view, int row, int column, const QString &text, const QString &tableName = QString())` /
  `static QString GetTableCellText(QWidget *view, int row, int column, const QString &tableName = QString())` --
  set/get the text of a specific cell. The getter returns an empty string
  on failure (no matching table, or out-of-range row/column).

Table lookup rule (shared by all four table functions): an empty
`tableName` selects the first `QTableWidget` found via
`view->findChildren<QTableWidget *>()`; a non-empty `tableName` selects by
`QObject::objectName()` via `view->findChild<QTableWidget *>(tableName)`.
Give each `QTableWidget` in a multi-table view a distinct object name if
callers need to target a specific one.

Example:

```cpp
QWidget *view = plugin->CreateView(config, nullptr);
DMFXAppPlugin::SetViewTitle(view, "Allocations (refreshed)");
DMFXAppPlugin::ShowStatusMessage(view, "Loaded", StatusMessageSeverity::Info);
DMFXAppPlugin::AddTableRow(view, {"feature_c", "enabled"});
```

See `test/Utils/dmfx_app_plugin_api_probe.cpp` and
`test/AppPlugin/MyApiTestPlugin/MyApiTestPlugin.cpp` for a complete
exercise of these helpers, including against a real loaded plugin view.

### Building Qt views in `CreateView`

`DMFXAppPlugin::CreateView` only receives a `const MapConfig *` -- DMFX
itself has no dependency on any Qt-widget-building helper. Plugins are
free to build their returned `QWidget *` however they like (plain Qt
calls, their own helpers, or a third-party library).

The DMFXPlugins repo (sibling of this one) provides `CustomViewGenerator`,
a Qt-widget-building facade with helpers for common patterns (windows,
layouts, tables, charts, area graphs, toolbars/menus, status-bar
messaging). It is not part of DMFX's own API surface; plugins that want it
construct their own instance inside `CreateView` and link against the
`CustomViewGenerator` target built by DMFXPlugins. See
`DMFXPlugins/lib/include/dm/Plugin/CustomViewGenerator.h` for the complete
API.

## Minimal Plugin Example

```cpp
#include <dm/Plugin/DMFXAppPlugin.h>

#include <QTableWidget>
#include <QVBoxLayout>

using namespace DMFX;

class MyPlugin : public DMFXAppPlugin {
public:
  MyPlugin() : DMFXAppPlugin("My Plugin") {}

  QString GetTitle() const override { return "My Plugin"; }

  QWidget *CreateView(const MapConfig *config,
                      QWidget *parent = nullptr) override {
    auto *window = new QMainWindow(parent);
    window->setWindowTitle(GetTitle());
    auto *central = new QWidget(window);
    auto *layout = new QVBoxLayout(central);

    auto *table = new QTableWidget(2, 2, central);
    table->setHorizontalHeaderLabels({"Feature", "State"});
    table->setItem(0, 0, new QTableWidgetItem("feature_a"));
    table->setItem(0, 1, new QTableWidgetItem("enabled"));
    table->setItem(1, 0, new QTableWidgetItem("feature_b"));
    table->setItem(1, 1, new QTableWidgetItem("disabled"));
    layout->addWidget(table);
    window->setCentralWidget(central);
    return window;
  }
};

DMFX_DECLARE_APP_PLUGIN(MyPlugin)
```

See `DMFXPlugins/test/AppPlugin/MyCustomTablePlugin/MyCustomTablePlugin.cpp`
for an equivalent example that uses `CustomViewGenerator` instead of plain
Qt calls.

## Building Plugins

### In-tree Example (DMFXPlugins repo)

Reference plugin:

- `DMFXPlugins/test/AppPlugin/MyCustomTablePlugin/MyCustomTablePlugin.cpp`
- `DMFXPlugins/test/AppPlugin/MyCustomTablePlugin/CMakeLists.txt`

It links `CustomViewGenerator` and `DMFXCore` and writes
`libmy-custom-table-plugin.so` to the DMFXPlugins build `test` directory
for lit tests.

### Out-of-tree Example

Link directly against the `DMFXW` package exported by DMFX App install for
the plugin ABI, plus `CustomViewGenerator` from DMFXPlugins if you want its
helpers:

```cmake
cmake_minimum_required(VERSION 3.25)
project(MyDMFXAppPlugin LANGUAGES CXX)

find_package(DMFXW REQUIRED CONFIG)
find_package(CustomViewGenerator REQUIRED CONFIG)

add_library(my-dmfx-app-plugin SHARED MyPlugin.cpp)
target_link_libraries(my-dmfx-app-plugin PRIVATE DMFX::DMFXW DMFX::CustomViewGenerator)
```

If your plugin uses app core helpers (for example `JSONData`), also add include
paths and link libraries available in your build/deploy environment.

## Running and Testing Plugins

Quick runtime check:

```console
dmfx --map-file build/app.map.bin \
  --plugin-path /path/to/libmy-custom-table-plugin.so
```

Behavior to verify:

1. Summary window opens.
2. Plugin title appears as a toolbar action.
3. Clicking action opens your plugin window.

Headless test pattern used in DMFXPlugins:

```console
QT_QPA_PLATFORM=offscreen \
  test/custom-view-generator-probe test/libmy-custom-table-plugin.so
```

See `DMFXPlugins/test/AppPlugin/MyCustomTablePlugin/MyCustomTablePlugin.test`.

## Troubleshooting

- `--plugin-path requires --summary or --plugin-view`:
  remove conflicting view flags such as `--input-analysis`, `--diff`, or
  `--elf-diff`, or use `--plugin-view`.
- `--plugin-view requires --plugin-path`:
  provide a plugin library file or plugin directory path.
- `--plugin-inputs-dir requires --plugin-path`:
  provide plugin path when passing plugin input data.
- `Plugin path does not exist`:
  verify the file/directory path.
- `unsupported extension`:
  use a platform-supported shared library extension.
- `does not export DMFX app factory`:
  ensure `DMFX_DECLARE_APP_PLUGIN(...)` is present in one translation unit.
- plugin loads but shows no window:
  return a non-null `QWidget *` from `CreateView(...)`.
- plugin window opens but data is missing:
  verify plugin runtime inputs (for example JSON files) are reachable from the
  process working directory or loaded via absolute paths.
