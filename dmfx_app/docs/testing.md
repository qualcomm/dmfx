# Building and Testing

## Requirements and Dependencies

A full repository build needs CMake 3.25+, Ninja, a C++17 compiler, LLVM
development files and `FileCheck`, the compatible ELD toolchain, Qt 6 development
packages (`Core`, `Widgets`, `Charts`, and `Core5Compat`), Bitsery headers, and
Python 3.11+ development files with pybind11. See [Getting Started](getting-started.md)
for the application and toolchain setup.

The C++ assertion tests additionally use GoogleTest. CMake first looks for an
installed package providing `GTest::gtest`. If none is found, it downloads
GoogleTest 1.17.0 from GitHub and verifies the archive's SHA-256 checksum.
GoogleMock and GoogleTest installation are disabled for this bundled dependency.
The Windows source build uses the shared CRT to match the project's Qt build.

GoogleTest is needed to configure and build the full repository because its
test binaries are included in the build. It is not a Python package and is not
a runtime dependency of the installed DMFX application. Do not add it to
`dmfx_app/docs/requirements.txt`; that file contains only documentation build
tools. The standalone documentation project needs neither GoogleTest nor a
compiled application.

LLVM `lit` is required to execute the full test suite. Browser tests also need
Chrome or Chromium and access to the dashboard's CDN libraries; otherwise the
browser checks can be unavailable. Other test fixtures use the configured
linker/compiler tools and the built `DMFXPy` extension.

## Configure GoogleTest

With HTTPS access to GitHub, no separate GoogleTest installation is required:

```console
cmake -S . -B build -G Ninja -DTOOLCHAIN_PATH=/path/to/eld-toolchain
cmake --build build
```

For an offline build, supply either an installed package or an extracted source
tree. Add one of these options to the same configure command:

```console
cmake -S . -B build -G Ninja -DTOOLCHAIN_PATH=/path/to/eld-toolchain \
  -DGTest_DIR=/path/to/lib/cmake/GTest

cmake -S . -B build -G Ninja -DTOOLCHAIN_PATH=/path/to/eld-toolchain \
  -DFETCHCONTENT_SOURCE_DIR_GOOGLETEST=/path/to/googletest-1.17.0
```

The source path is the extracted repository root containing `CMakeLists.txt`
and the `googletest` subdirectory, not the `googletest/include` directory.
The installed package must match the compiler, C++ standard library, and runtime
used by the project; on Windows, prefer a static GoogleTest library with the
same shared CRT as Qt. A source build naturally uses the project's toolchain.
If using a shared GoogleTest package on Windows, its DLL directory must be on
`PATH` when running the test binaries.

## Run Tests

```console
cmake --build build --target check-dmfx
```

Lit generates map, ELF, archive, and plugin fixtures and runs the C++ GoogleTest
binaries alongside the existing CLI, Python, and browser checks. The executable
names, positional fixture arguments, and success messages remain compatible
with the lit suite. `html-dashboard-data-probe` is a JSON reference exporter,
not an assertion test, and intentionally retains its original entry point.

Individual C++ cases can be listed or filtered:

```console
build/test/mapdata-api-probe --gtest_list_tests
build/test/mapdata-api-probe sample.map.bin --gtest_filter=MapDataAPI.SymbolFilters
build/test/maptableview-columns-probe --gtest_filter=MapTableViewColumns.HeaderSorting
build/test/maptableview-columns-probe --gtest_shuffle --gtest_repeat=2
```

Listing tests does not need a fixture. Executing a fixture-dependent test still
needs its original map, ELF, archive, or plugin arguments. GoogleTest options
are removed before the remaining arguments reach Qt or the application parser.
Running binaries directly does not generate fixtures automatically; use lit to
reproduce the complete integration workflow.

GUI tests create one shared `QApplication`, defaulting to
`QT_QPA_PLATFORM=offscreen` only when the environment has not selected a platform.
The shared runner clears the default DMFX context after each test for isolation.
Logger tests use `QCoreApplication`. The application shutdown test deliberately
lets DMFX create and destroy its own Qt application so lifecycle checks remain
meaningful. No display server is required for offscreen GUI tests.

`GoogleTestRuntime.test` checks discovery, filtering, repetition, shuffled GUI
cases, and nonzero exit status when assertions fail.

## Sanitizers

Use a separate build directory with Clang's `-fsanitize=address,undefined`,
`-fno-omit-frame-pointer`, and `-fno-sanitize-recover=all` compile flags, and
matching sanitizer link flags. Keep the ELD plugin's C++ standard library
compatible with `libLW`; it can differ from the application's LLVM libraries.

When loading an instrumented `DMFXPy` into an uninstrumented Python, preload
the matching Clang ASan runtime and set `PYTHONMALLOC=malloc`. Lit preserves
this setting so Python's small-object allocator does not obscure allocation
tracking. Use pybind11 3.0.3 or newer, or a compatible 2.x release; pybind11
3.0.0 through 3.0.2 leak binding objects at interpreter shutdown.

Run tests with `ASAN_OPTIONS=detect_leaks=1:halt_on_error=1:detect_odr_violation=1`
and `UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1`. ODR level 1 retains
checks for differently sized globals while allowing identical RTTI globals
from static support libraries linked into both DMFX and its shared app-plugin
library. Use `QT_QPA_PLATFORM=offscreen` for headless GUI checks; no leak
suppressions are required for this configuration.

## Coverage

The existing coverage targets still execute tests through lit:

Python execution coverage additionally requires the `coverage` package for the
Python interpreter used by the coverage runner. This is optional test tooling,
not a GoogleTest or documentation requirement.

```console
cmake --build build --target dmfx-coverage-report
cmake --build build --target dmfx-python-cov
```

`dmfx-coverage-report` reports named API/field coverage, not executed line
coverage. For Clang source-based coverage, configure a separate build with
`-DDMFX_ENABLE_LLVM_COV=ON`, build it, and run:

```console
cmake --build build-cov --target dmfx-llvm-cov
```

That target requires `llvm-profdata` and `llvm-cov`. Its existing exclusions
omit test sources and downloaded `_deps` sources from application coverage.
These coverage targets do not suppress test failures; fix or investigate a
failing suite before treating a coverage run as successful.
