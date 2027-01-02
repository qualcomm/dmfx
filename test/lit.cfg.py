# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

import os
import platform
import shlex
import subprocess
from importlib.machinery import EXTENSION_SUFFIXES
import lit.formats
import lit.util

if os.name == "nt":
    config.available_features.add("windows")


def _which(tool):
    path = lit.util.which(tool, config.environment["PATH"])
    if path:
        return path.replace("\\", "/")
    return ""


def _find_any(candidates):
    for candidate in candidates:
        path = _which(candidate)
        if path:
            return path
    return ""


def _query_qt_plugins_dir():
    candidates = [
        (["qmake6"], ["-query", "QT_INSTALL_PLUGINS"]),
        (["qmake"], ["-query", "QT_INSTALL_PLUGINS"]),
        (["qtpaths6"], ["--query", "QT_INSTALL_PLUGINS"]),
        (["qtpaths"], ["--query", "QT_INSTALL_PLUGINS"]),
    ]
    for tools, args in candidates:
        tool = _find_any(tools)
        if not tool:
            continue
        try:
            result = subprocess.run(
                [tool, *args],
                stdout=subprocess.PIPE,
                stderr=subprocess.DEVNULL,
                text=True,
                timeout=10,
                check=False,
            )
        except OSError:
            continue
        except subprocess.TimeoutExpired:
            continue
        if result.returncode != 0:
            continue
        path = result.stdout.strip()
        if path and os.path.isdir(path):
            return path.replace("\\", "/")
    return ""


def _infer_qt_plugins_dir_from_dmfx():
    dmfx = os.path.join(
        config.dmfx_obj_root, "dmfx_app", "tools", "dmfx"
    )
    if not os.path.isfile(dmfx):
        return ""

    try:
        result = subprocess.run(
            ["ldd", dmfx],
            stdout=subprocess.PIPE,
            stderr=subprocess.DEVNULL,
            text=True,
            timeout=10,
            check=False,
        )
    except OSError:
        return ""
    except subprocess.TimeoutExpired:
        return ""

    if result.returncode != 0:
        return ""

    qt_core_path = ""
    for raw_line in result.stdout.splitlines():
        line = raw_line.strip()
        if "libQt6Core.so.6 => " not in line:
            continue
        qt_core_path = line.split(" => ", 1)[1].split(" (", 1)[0].strip()
        break

    if not qt_core_path or not os.path.isfile(qt_core_path):
        return ""

    qt_lib_dir = os.path.dirname(qt_core_path)
    qt_root_dir = os.path.dirname(qt_lib_dir)
    candidates = [
        os.path.join(qt_root_dir, "plugins"),
        os.path.join(qt_lib_dir, "plugins"),
    ]
    for candidate in candidates:
        if os.path.isdir(candidate):
            return candidate.replace("\\", "/")
    return ""


def _has_required_libcpp_symbols(lib_dir):
    libcpp = os.path.join(lib_dir, "libc++.so.1")
    if not os.path.isfile(libcpp):
        return False
    try:
        result = subprocess.run(
            ["nm", "-D", libcpp],
            stdout=subprocess.PIPE,
            stderr=subprocess.DEVNULL,
            text=True,
            timeout=10,
            check=False,
        )
    except OSError:
        return False
    except subprocess.TimeoutExpired:
        return False
    if result.returncode != 0:
        return False
    return "_ZTVNSt3__114basic_ifstreamIcNS_11char_traitsIcEEEE" in result.stdout


def _filter_runtime_library_paths(existing_ld_path):
    ld_candidates = []
    for path_entry in existing_ld_path.split(os.pathsep):
        path_entry = path_entry.strip()
        if path_entry and os.path.isdir(path_entry) and path_entry not in ld_candidates:
            ld_candidates.append(path_entry)

    compatible_libcpp_dirs = [
        path_entry for path_entry in ld_candidates
        if _has_required_libcpp_symbols(path_entry)
    ]
    compatible_libcpp_dirs.sort(
        key=lambda path_entry: (0 if "/build_tools/llvm-" in path_entry else 1, path_entry)
    )
    other_runtime_dirs = [
        path_entry for path_entry in ld_candidates
        if not os.path.lexists(os.path.join(path_entry, "libc++.so.1"))
    ]
    return os.pathsep.join(compatible_libcpp_dirs + other_runtime_dirs)


config.name = "DMFX"
config.test_format = lit.formats.ShTest(False)
config.suffixes = [".test"]
config.excludes = ["Inputs"]
config.test_source_root = os.path.dirname(__file__)
config.test_exec_root = os.path.join(config.dmfx_obj_root, "test")

config.environment["LC_ALL"] = "C"
if "PYTHONMALLOC" in os.environ:
    config.environment["PYTHONMALLOC"] = os.environ["PYTHONMALLOC"]
if os.name == "nt":
    runtime_paths = getattr(config, "dmfx_runtime_paths", "")
    existing_path = config.environment.get("PATH", "")
    path_entries = []
    for path_entry in runtime_paths.split(os.pathsep) + existing_path.split(
        os.pathsep
    ):
        path_entry = path_entry.strip()
        if path_entry and path_entry not in path_entries:
            path_entries.append(path_entry)
    config.environment["PATH"] = os.pathsep.join(path_entries)

runtime_library_path = _filter_runtime_library_paths(
    config.environment.get("LD_LIBRARY_PATH", "")
)
if runtime_library_path:
    config.environment["LD_LIBRARY_PATH"] = runtime_library_path
else:
    config.environment.pop("LD_LIBRARY_PATH", None)

qt_plugins_dir = _infer_qt_plugins_dir_from_dmfx()
if not qt_plugins_dir:
    qt_plugins_dir = _query_qt_plugins_dir()
if qt_plugins_dir:
    config.environment["QT_PLUGIN_PATH"] = qt_plugins_dir
    qpa_platform_dir = os.path.join(qt_plugins_dir, "platforms")
    if os.path.isdir(qpa_platform_dir):
        config.environment["QT_QPA_PLATFORM_PLUGIN_PATH"] = qpa_platform_dir

python = getattr(config, "dmfx_python", "")
if not python or not os.path.isfile(python):
    python = _find_any(["python3", "python"])
if not python:
    lit_config.fatal("python3/python not found in PATH")

nm = ""
if os.name != "nt":
    nm = _find_any(["llvm-nm", "nm"])
    if not nm:
        lit_config.fatal("llvm-nm/nm not found in PATH")

ar = _find_any(["llvm-ar", "ar"])
if not ar:
    lit_config.fatal("llvm-ar/ar not found in PATH")

filecheck = getattr(config, "dmfx_filecheck", "")
if not filecheck or not os.path.isfile(filecheck):
    filecheck = _find_any(["FileCheck"])
if not filecheck:
    lit_config.fatal("FileCheck not found")

python_command = shlex.quote(python)
coverage_launcher = os.environ.get("DMFX_PYTHON_COVERAGE_LAUNCHER", "")
if coverage_launcher:
    if not os.path.isfile(coverage_launcher):
        lit_config.fatal("Python coverage launcher not found: " + coverage_launcher)
    python_command += " " + shlex.quote(coverage_launcher)
config.substitutions.append(("%python", python_command))
config.substitutions.append(("%filecheck", filecheck))
config.substitutions.append(("%nm", nm))
config.substitutions.append(("%ar", shlex.quote(ar)))
dashboard_browser = _find_any(["google-chrome", "chromium", "chromium-browser"])
if dashboard_browser:
    config.available_features.add("html-dashboard-browser")
    config.substitutions.append(("%html_dashboard_browser", shlex.quote(dashboard_browser)))
executable_suffix = ".exe" if os.name == "nt" else ""
plugin_library_name = "DMFXPlugin.dll" if os.name == "nt" else "libDMFXPlugin.so"
my_api_test_plugin_name = (
    "my-api-test-plugin.dll" if os.name == "nt" else "libmy-api-test-plugin.so"
)
if os.name == "nt":
    plugin_symbols = "dumpbin /exports"
else:
    plugin_symbols = f"{shlex.quote(nm)} -D"
config.substitutions.append(("%dmfx_python_module", os.path.join(config.dmfx_obj_root, "dmfx_plugin", "DMFXPy" + EXTENSION_SUFFIXES[0]).replace("\\", "/")))
config.substitutions.append(("%my_api_test_plugin", my_api_test_plugin_name))
config.substitutions.append(("%plugin_symbols", plugin_symbols))
config.substitutions.append(("%srcroot", config.dmfx_src_root.replace("\\", "/")))
config.substitutions.append(("%objroot", config.dmfx_obj_root.replace("\\", "/")))
config.substitutions.append(("%testutils", os.path.join(config.test_source_root, "Utils").replace("\\", "/")))
config.substitutions.append(("%dmfx_plugin_dir", os.path.join(config.dmfx_obj_root, "dmfx_plugin").replace("\\", "/")))
config.substitutions.append(("%dmfx_plugin", os.path.join(config.dmfx_obj_root, "dmfx_plugin", plugin_library_name).replace("\\", "/")))
config.substitutions.append(("%dmfx_query", os.path.join(config.dmfx_obj_root, "dmfx_app", "tools", "dmfx-query" + executable_suffix).replace("\\", "/")))
config.substitutions.append(("%text2binarymap", os.path.join(config.dmfx_obj_root, "dmfx_app", "tools", "text2binarymap" + executable_suffix).replace("\\", "/")))
config.substitutions.append(("PYTHONPATH=", "env PYTHONPATH="))
config.substitutions.append(("QT_QPA_PLATFORM=", "env QT_QPA_PLATFORM="))

toolchain_path = getattr(config, "toolchain_path", "")
toolchain_bin = os.path.join(toolchain_path, "bin") if toolchain_path else ""
toolchain_lib = os.path.join(toolchain_path, "lib") if toolchain_path else ""

clang = ""
link = ""
if toolchain_bin:
    candidate_clang = os.path.join(toolchain_bin, "hexagon-clang").replace("\\", "/")
    candidate_link = os.path.join(toolchain_bin, "ld.eld").replace("\\", "/")
    if os.path.isfile(candidate_clang):
        clang = candidate_clang
    if os.path.isfile(candidate_link):
        link = candidate_link

host_clang = getattr(config, "dmfx_c_compiler", "")
if not host_clang or not os.path.isfile(host_clang):
    host_clang = _find_any(["clang", "cc"])


def _infer_toolchain_lib(*tools):
    for tool in tools:
        if not tool:
            continue
        tool_root = os.path.dirname(os.path.dirname(tool))
        candidate = os.path.join(tool_root, "lib")
        if os.path.isdir(candidate):
            return candidate.replace("\\", "/")
    return ""


def _query_compiler_target(compiler, runtime_lib_dir):
    if not compiler:
        return ""
    try:
        env = dict(config.environment)
        if runtime_lib_dir:
            env["LD_LIBRARY_PATH"] = runtime_lib_dir
        result = subprocess.run(
            [compiler, "-print-target-triple"],
            stdout=subprocess.PIPE,
            stderr=subprocess.DEVNULL,
            text=True,
            env=env,
            timeout=10,
            check=False,
        )
    except OSError:
        return ""
    except subprocess.TimeoutExpired:
        return ""
    if result.returncode != 0:
        return ""
    target = result.stdout.strip()
    if target == "hexagon":
        return "hexagon-unknown-none-elf"
    return target


def _platform_target_triple():
    machine = platform.machine().lower()
    system = platform.system()
    if machine in ("amd64", "x86_64"):
        if system == "Windows":
            return "x86_64-pc-windows-msvc"
        if system == "Darwin":
            return "x86_64-apple-darwin"
        return "x86_64-unknown-linux-gnu"
    if machine in ("arm64", "aarch64"):
        if system == "Windows":
            return "aarch64-pc-windows-msvc"
        if system == "Darwin":
            return "arm64-apple-darwin"
        return "aarch64-unknown-linux-gnu"
    if machine in ("i386", "i686", "x86"):
        if system == "Windows":
            return "i686-pc-windows-msvc"
        if system == "Darwin":
            return "i386-apple-darwin"
        return "i386-unknown-linux-gnu"
    return ""


target_runtime_lib = ""
if clang:
    if toolchain_lib and os.path.isdir(toolchain_lib):
        target_runtime_lib = toolchain_lib.replace("\\", "/")
    else:
        target_runtime_lib = _infer_toolchain_lib(clang)
clang_target = _query_compiler_target(clang or host_clang, target_runtime_lib)
if not clang_target and clang:
    clang_target = "hexagon-unknown-none-elf"
if not clang_target:
    clang_target = _platform_target_triple()
if any(platform_name in clang_target for platform_name in ("windows", "darwin", "apple")):
    clang_target = f"{clang_target.split('-', 1)[0]}-unknown-linux-gnu"
clang_opts = f"--target={clang_target}" if clang_target else ""
config.substitutions.append(("%clangOpts", clang_opts))


def _supports_toolchain(linker, runtime_lib_dir):
    try:
        env = dict(config.environment)
        if runtime_lib_dir:
            env["LD_LIBRARY_PATH"] = runtime_lib_dir
        else:
            env.pop("LD_LIBRARY_PATH", None)
        result = subprocess.run(
            [linker, "-m", "hexagonelf", "--version"],
            stdout=subprocess.DEVNULL,
            stderr=subprocess.DEVNULL,
            env=env,
            timeout=10,
            check=False,
        )
    except OSError:
        return False
    except subprocess.TimeoutExpired:
        return False
    return result.returncode == 0

if clang and link:
    selected_toolchain_lib = ""
    if toolchain_lib and os.path.isdir(toolchain_lib):
        selected_toolchain_lib = toolchain_lib.replace("\\", "/")
    if not selected_toolchain_lib:
        selected_toolchain_lib = _infer_toolchain_lib(clang, link)

    clang_cmd = shlex.quote(clang)
    link_cmd = shlex.quote(link)
    if selected_toolchain_lib:
        # Keep toolchain runtime libs scoped to %clang/%link so unrelated tests
        # do not pick up a conflicting libc++ from LD_LIBRARY_PATH.
        env_prefix = f"env LD_LIBRARY_PATH={shlex.quote(selected_toolchain_lib)}"
        clang_cmd = f"{env_prefix} {clang_cmd}"
        link_cmd = f"{env_prefix} {link_cmd}"

    config.substitutions.append(("%clang", clang_cmd))
    config.substitutions.append(("%link", link_cmd + " -m hexagonelf"))

    if _supports_toolchain(link, selected_toolchain_lib):
        config.available_features.add("toolchain")
    elif toolchain_path and os.environ.get("GITHUB_ACTIONS"):
        # CI always configures a real ELD toolchain; a failed probe there
        # means misconfiguration, not a reason to silently skip every
        # toolchain test. Local/stub-toolchain runs keep the soft skip.
        lit_config.fatal(
            "TOOLCHAIN_PATH is configured but the ld.eld probe failed; "
            "refusing to silently skip toolchain tests in CI"
        )
    else:
        config.available_features.add("no_toolchain")
else:
    config.available_features.add("no_toolchain")
    if not host_clang:
        lit_config.fatal("C compiler not found for %clang substitution")
    config.substitutions.append(("%clang", shlex.quote(host_clang)))

# Keep %dmfx after %dmfx_* substitutions to avoid prefix collisions.
config.substitutions.append(("%dmfx", os.path.join(config.dmfx_obj_root, "dmfx_app", "tools", "dmfx" + executable_suffix).replace("\\", "/")))


def _report_tool_substitution(name):
    for substitution, value in config.substitutions:
        if substitution == name:
            lit_config.note("using {}: {}".format(name, value))
            return
    lit_config.note("using {}: <not configured>".format(name))


lit_config.note("----------------------------------------------------------")
lit_config.note("DMFX test tool substitutions")
lit_config.note("----------------------------------------------------------")
for substitution in (
    "%python",
    "%filecheck",
    "%nm",
    "%ar",
    "%clangOpts",
    "%clang",
    "%link",
    "%dmfx",
    "%dmfx_query",
    "%text2binarymap",
    "%dmfx_plugin",
):
    _report_tool_substitution(substitution)
lit_config.note(
    "toolchain feature: {}".format(
        "enabled" if "toolchain" in config.available_features else "disabled"
    )
)
