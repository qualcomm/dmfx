#!/usr/bin/env bash

# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

set -euo pipefail

script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
repo_root=$(cd -- "${script_dir}/.." && pwd)
build_dir=${DMFX_BUILD_DIR:-"${repo_root}/../dmbld"}
output_dir=${DMFX_PACKAGE_DIR:-}
package_name=${DMFX_PACKAGE_NAME:-dmfx}
package_version=${DMFX_PACKAGE_VERSION:-1.0.0}
package_arch=${DMFX_PACKAGE_ARCH:-$(dpkg --print-architecture)}
platform_name=${DMFX_PACKAGE_PLATFORM:-}
distro_tag=${DMFX_PACKAGE_DISTRO:-}
extra_dependencies=${DMFX_PACKAGE_DEPENDS:-}
maintainer=${DMFX_PACKAGE_MAINTAINER:-"DMFX Maintainers <dmfx@example.invalid>"}
run_build=1
arch_option_set=0
output_dir_option_set=0
if [[ -n "${DMFX_PACKAGE_ARCH+x}" ]]; then
  arch_option_set=1
fi
if [[ -n "${DMFX_PACKAGE_DIR:-}" ]]; then
  output_dir_option_set=1
fi

usage() {
  cat <<USAGE
Usage: $0 [options]

Build a Debian package containing the DMFX application, dmfx-query,
text2binarymap, and bundled runtime libraries.

Options:
  --build-dir DIR       CMake build directory (default: ../dmbld)
  --output-dir DIR      Package output directory (default: BUILD_DIR/packages)
  --version VERSION     Debian package version (default: 1.0.0)
  --platform NAME       Target platform: amd64/x86_64 or aarch64/arm64
  --distro NAME         Distribution tag for the filename (default: ID+VERSION_ID)
  --arch ARCH           Debian architecture override (legacy alias)
  --depends DEPS        Extra comma-separated Debian dependencies
  --no-build            Do not run ninja before staging
  -h, --help            Show this help

Environment overrides:
  DMFX_BUILD_DIR, DMFX_PACKAGE_DIR, DMFX_PACKAGE_NAME,
  DMFX_PACKAGE_VERSION, DMFX_PACKAGE_PLATFORM, DMFX_PACKAGE_DISTRO,
  DMFX_PACKAGE_ARCH, DMFX_PACKAGE_DEPENDS, DMFX_PACKAGE_MAINTAINER
USAGE
}

while (($# > 0)); do
  case "$1" in
    --build-dir)
      [[ $# -ge 2 ]] || { echo "--build-dir requires a value" >&2; exit 2; }
      build_dir=$2
      shift 2
      ;;
    --output-dir)
      [[ $# -ge 2 ]] || { echo "--output-dir requires a value" >&2; exit 2; }
      output_dir=$2
      output_dir_option_set=1
      shift 2
      ;;
    --version)
      [[ $# -ge 2 ]] || { echo "--version requires a value" >&2; exit 2; }
      package_version=$2
      shift 2
      ;;
    --platform)
      [[ $# -ge 2 ]] || { echo "--platform requires a value" >&2; exit 2; }
      platform_name=$2
      shift 2
      ;;
    --distro)
      [[ $# -ge 2 ]] || { echo "--distro requires a value" >&2; exit 2; }
      distro_tag=$2
      shift 2
      ;;
    --arch)
      [[ $# -ge 2 ]] || { echo "--arch requires a value" >&2; exit 2; }
      package_arch=$2
      arch_option_set=1
      shift 2
      ;;
    --depends)
      [[ $# -ge 2 ]] || { echo "--depends requires a value" >&2; exit 2; }
      extra_dependencies=$2
      shift 2
      ;;
    --no-build)
      run_build=0
      shift
      ;;
    -h|--help)
      usage
      exit 0
      ;;
    *)
      echo "unknown option: $1" >&2
      usage >&2
      exit 2
      ;;
  esac
done

if (( ! output_dir_option_set )); then
  output_dir="${build_dir}/packages"
fi

if [[ -z "$distro_tag" ]]; then
  if [[ ! -r /etc/os-release ]]; then
    echo "cannot determine distribution tag; use --distro NAME" >&2
    exit 1
  fi
  distro_id=$(sed -n 's/^ID=//p' /etc/os-release | head -n 1 | tr -d '"')
  distro_version=$(sed -n 's/^VERSION_ID=//p' /etc/os-release | head -n 1 | tr -d '"')
  distro_tag="${distro_id}${distro_version}"
fi
distro_tag=${distro_tag,,}

require_command() {
  command -v "$1" >/dev/null 2>&1 || {
    echo "required command not found: $1" >&2
    exit 1
  }
}

require_command cmake
require_command dpkg
require_command dpkg-deb
require_command dpkg-query
require_command find
require_command file
require_command readelf
if ! command -v patchelf >/dev/null 2>&1; then
  require_command python3
fi
if ((run_build)); then
  require_command ninja
fi

validate_artifact_architecture() {
  local artifact=$1
  local description

  if [[ ! -f "$artifact" ]]; then
    echo "required build artifact not found: $artifact" >&2
    exit 1
  fi
  description=$(file -Lb "$artifact")
  if [[ "$description" != *"$expected_binary_pattern"* ]]; then
    echo "build artifact does not match --platform ${platform_name:-$package_arch} ($package_arch):" >&2
    echo "  $artifact" >&2
    echo "  $description" >&2
    echo "Build a native $package_arch tree before packaging." >&2
    exit 1
  fi
}

validate_installed_architecture() {
  local artifact description

  while IFS= read -r -d '' artifact; do
    description=$(file -Lb "$artifact")
    [[ "$description" == *ELF* ]] || continue
    validate_artifact_architecture "$artifact"
  done < <(find "$install_root/app" -type f -print0)
}

bundle_qt_runtime() {
  local library_dir="${install_root}/app/lib"
  local dependency source_path source_name target_name
  local changed=1

  while ((changed)); do
    changed=0
    while IFS= read -r -d '' elf; do
      while IFS= read -r dependency; do
        [[ -n "$dependency" && -e "$dependency" ]] || continue
        case "$dependency" in
          "$stage_dir"/*) continue ;;
        esac
        source_path=$(realpath -e "$dependency" 2>/dev/null || true)
        [[ -n "$source_path" && -f "$source_path" ]] || continue
        case "$(basename "$source_path")" in
          libQt6*.so*|libts.so*) ;;
          *) continue ;;
        esac

        source_name=$(basename "$dependency")
        target_name=$(basename "$source_path")
        if [[ ! -e "$library_dir/$target_name" &&
              ! -L "$library_dir/$target_name" ]]; then
          cp -L -- "$source_path" "$library_dir/$target_name"
          changed=1
        fi
        if [[ "$source_name" != "$target_name" &&
              ! -e "$library_dir/$source_name" &&
              ! -L "$library_dir/$source_name" ]]; then
          ln -s "$target_name" "$library_dir/$source_name"
          changed=1
        fi
      done < <(
        LD_LIBRARY_PATH="${library_dir}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}" \
          ldd "$elf" 2>/dev/null |
          sed -nE 's/.*=> ([^ ]+) \(.*/\1/p; s#^([^ ]+) \(0x[0-9a-f]+\)$#\1#p'
      )
    done < <(find "$install_root/app" -type f \
      \( -name '*.so*' -o -perm -111 \) -print0)
  done
}

mirror_qt_libraries_for_plugin_rpath() {
  local library
  local library_name

  while IFS= read -r -d '' library; do
    library_name=$(basename "$library")
    if [[ ! -e "$install_root/app/$library_name" &&
          ! -L "$install_root/app/$library_name" ]]; then
      ln -s "lib/$library_name" "$install_root/app/$library_name"
    fi
  done < <(find "$install_root/app/lib" -maxdepth 1 \
    \( -type f -o -type l \) \
    \( -name 'libQt6*.so*' -o -name 'libts.so*' \) -print0)
}

fix_rpath() {
  local binary=$1
  local desired_rpath=$2
  local actual_rpath

  actual_rpath=$(readelf -d "$binary" | sed -n 's/.*Library \(rpath\|runpath\): \[\(.*\)\].*/\2/p')
  if [[ "$actual_rpath" == "$desired_rpath" ]]; then
    return
  fi

  if command -v patchelf >/dev/null 2>&1; then
    patchelf --set-rpath "$desired_rpath" "$binary"
  else
    python3 - "$binary" "$desired_rpath" <<'PY'
import struct
import sys
from pathlib import Path

binary_path = Path(sys.argv[1])
desired_rpath = sys.argv[2].encode() + b"\x00"
data = bytearray(binary_path.read_bytes())

if data[:4] != b"\x7fELF":
    raise SystemExit(f"not an ELF file: {binary_path}")
if data[4] != 2 or data[5] != 1:
    raise SystemExit(
        f"unsupported ELF format for RPATH patching: {binary_path}"
    )

unpack = lambda format_string, offset: struct.unpack_from(
    "<" + format_string, data, offset
)[0]
program_header_offset = unpack("Q", 32)
program_header_size = unpack("H", 54)
program_header_count = unpack("H", 56)

dynamic_offset = None
dynamic_size = None
load_segments = []
for index in range(program_header_count):
    header = program_header_offset + index * program_header_size
    program_type = unpack("I", header)
    if program_type == 1:
        load_segments.append(
            (unpack("Q", header + 8), unpack("Q", header + 16),
             unpack("Q", header + 32), unpack("Q", header + 40))
        )
    elif program_type == 2:
        dynamic_offset = unpack("Q", header + 8)
        dynamic_size = unpack("Q", header + 32)

if dynamic_offset is None or dynamic_size is None:
    raise SystemExit(f"ELF has no dynamic section: {binary_path}")

string_table_address = None
string_table_size = None
rpath_string_offset = None
for offset in range(dynamic_offset, dynamic_offset + dynamic_size, 16):
    tag = unpack("Q", offset)
    value = unpack("Q", offset + 8)
    if tag == 5:
        string_table_address = value
    elif tag == 10:
        string_table_size = value
    elif tag in (15, 29) and rpath_string_offset is None:
        rpath_string_offset = value

if string_table_address is None or string_table_size is None:
    raise SystemExit(f"ELF has no dynamic string table: {binary_path}")
if rpath_string_offset is None:
    raise SystemExit(
        f"ELF has no existing RPATH/RUNPATH slot: {binary_path}; install patchelf"
    )

string_table_file_offset = None
for file_offset, virtual_address, _, memory_size in load_segments:
    if virtual_address <= string_table_address < virtual_address + memory_size:
        string_table_file_offset = (
            file_offset + string_table_address - virtual_address
        )
        break
if string_table_file_offset is None:
    raise SystemExit(f"cannot locate ELF dynamic string table: {binary_path}")

rpath_file_offset = string_table_file_offset + rpath_string_offset
end = data.find(b"\x00", rpath_file_offset)
if end < 0:
    raise SystemExit(f"unterminated ELF RPATH/RUNPATH: {binary_path}")
old_length = end - rpath_file_offset + 1
if len(desired_rpath) > old_length:
    raise SystemExit(
        f"new RPATH is longer than the existing slot in {binary_path}; install patchelf"
    )

data[rpath_file_offset:end + 1] = desired_rpath.ljust(old_length, b"\x00")
binary_path.write_bytes(data)
PY
  fi

  actual_rpath=$(readelf -d "$binary" | sed -n 's/.*Library \(rpath\|runpath\): \[\(.*\)\].*/\2/p')
  if [[ "$actual_rpath" != "$desired_rpath" ]]; then
    echo "failed to set RPATH for $binary: $actual_rpath" >&2
    exit 1
  fi
}

if [[ ! -d "$build_dir" ]]; then
  echo "build directory does not exist: $build_dir" >&2
  exit 1
fi

expected_binary_pattern=
if [[ -n "$platform_name" ]]; then
  case "${platform_name,,}" in
    amd64|x86_64)
      normalized_arch=amd64
      expected_binary_pattern='x86-64'
      ;;
    aarch64|arm64)
      normalized_arch=arm64
      expected_binary_pattern='ARM aarch64'
      ;;
    *)
      echo "unsupported platform: $platform_name (use amd64 or aarch64)" >&2
      exit 2
      ;;
  esac
  if ((arch_option_set)) && [[ "$package_arch" != "$normalized_arch" ]]; then
    echo "--platform and --arch specify different architectures" >&2
    exit 2
  fi
  package_arch=$normalized_arch
else
  case "$package_arch" in
    amd64) expected_binary_pattern='x86-64' ;;
    arm64) expected_binary_pattern='ARM aarch64' ;;
    *)
      echo "unsupported Debian architecture: $package_arch (use amd64 or arm64)" >&2
      exit 2
      ;;
  esac
fi

if ! dpkg --validate-pkgname -- "$package_name" >/dev/null 2>&1; then
  echo "invalid Debian package name: $package_name" >&2
  exit 1
fi
if ! dpkg --validate-version -- "$package_version" >/dev/null 2>&1; then
  echo "invalid Debian package version: $package_version" >&2
  exit 1
fi
if [[ ! "$distro_tag" =~ ^[a-z0-9][a-z0-9.+~-]*$ ]]; then
  echo "invalid distribution tag: $distro_tag" >&2
  exit 1
fi
if [[ "$maintainer" == *$'\n'* || "$maintainer" == *$'\r'* ]]; then
  echo "maintainer must be a single control-file line" >&2
  exit 1
fi
if [[ "$extra_dependencies" == *$'\n'* || "$extra_dependencies" == *$'\r'* ]]; then
  echo "dependencies must be a single control-file line" >&2
  exit 1
fi

if ((run_build)); then
  ninja -C "$build_dir" dmfx dmfx-query text2binarymap
fi

if [[ -n "$expected_binary_pattern" ]]; then
  for application_binary in dmfx dmfx-query text2binarymap; do
    validate_artifact_architecture "$build_dir/dmfx_app/tools/$application_binary"
  done
fi

stage_dir=$(mktemp -d "${TMPDIR:-/tmp}/dmfx-deb.XXXXXX")
cleanup() {
  rm -rf "$stage_dir"
}
trap cleanup EXIT

install_root="${stage_dir}/usr/lib/${package_name}"
mkdir -p "$output_dir" "$stage_dir/DEBIAN" "$stage_dir/usr/bin"
chmod 0755 "$stage_dir" "$stage_dir/DEBIAN" "$stage_dir/usr" "$stage_dir/usr/bin"

cmake --install "$build_dir" --prefix "$install_root"

if [[ ! -x "$install_root/app/bin/dmfx" ||
      ! -x "$install_root/app/bin/dmfx-query" ||
      ! -x "$install_root/app/bin/text2binarymap" ]]; then
  echo "CMake install did not produce all DMFX executables" >&2
  exit 1
fi

if [[ "$package_arch" == "$(dpkg --print-architecture)" ]]; then
  require_command ldd
  require_command realpath
  bundle_qt_runtime
  mirror_qt_libraries_for_plugin_rpath
else
  echo "warning: skipping native Qt library bundling for foreign architecture $package_arch; pass target dependencies with --depends" >&2
fi

rm -rf "$install_root/plugin" "$install_root/app/include" "$install_root/app/lib/cmake"

for application_binary in dmfx dmfx-query text2binarymap; do
  fix_rpath "$install_root/app/bin/$application_binary" '$ORIGIN/../lib'
done
while IFS= read -r -d '' plugin; do
  plugin_rpath=$(readelf -d "$plugin" |
    sed -n 's/.*Library \(rpath\|runpath\): \[\(.*\)\].*/\2/p')
  case "$plugin_rpath" in
    '$ORIGIN/../../../'|'$ORIGIN/../../../lib') ;;
    *) fix_rpath "$plugin" '$ORIGIN/../../../lib' ;;
  esac
done < <(find "$install_root/app/bin/plugins" -type f -name '*.so*' -print0)

if [[ -n "$expected_binary_pattern" ]]; then
  validate_installed_architecture
fi

find "$stage_dir/usr" -type d -exec chmod 0755 {} +
find "$stage_dir/usr" -type f -exec chmod 0644 {} +
chmod 0755 \
  "$install_root/app/bin/dmfx" \
  "$install_root/app/bin/dmfx-query" \
  "$install_root/app/bin/text2binarymap"

ln -s "../lib/${package_name}/app/bin/dmfx" "$stage_dir/usr/bin/dmfx"
ln -s "../lib/${package_name}/app/bin/dmfx-query" "$stage_dir/usr/bin/dmfx-query"
ln -s "../lib/${package_name}/app/bin/text2binarymap" "$stage_dir/usr/bin/text2binarymap"

mkdir -p "$stage_dir/usr/share/doc/${package_name}"
cat > "$stage_dir/usr/share/doc/${package_name}/README.Debian" <<DOC
DMFX is installed under /usr/lib/${package_name}.

Commands:
  dmfx
  dmfx-query
  text2binarymap
DOC

collect_dependencies() {
  local elf resolved owner package
  local -a resolved_paths=()
  local -a dependencies=()
  while IFS= read -r elf; do
    while IFS= read -r resolved; do
      [[ -n "$resolved" && -e "$resolved" ]] || continue
      case "$resolved" in
        "$stage_dir"/*) continue ;;
      esac
      resolved=$(realpath -e "$resolved" 2>/dev/null || true)
      [[ -n "$resolved" ]] || continue
      resolved_paths+=("$resolved")
    done < <(
      LD_LIBRARY_PATH="${install_root}/app/lib${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}" \
        ldd "$elf" 2>/dev/null |
        sed -nE 's/.*=> ([^ ]+) \(.*/\1/p; s#^([^ ]+) \(0x[0-9a-f]+\)$#\1#p'
    )
  done < <(
    {
      printf '%s\n' \
        "$install_root/app/bin/dmfx" \
        "$install_root/app/bin/dmfx-query" \
        "$install_root/app/bin/text2binarymap"
      find "$install_root/app/lib" "$install_root/app/bin/plugins" \
        -type f -name '*.so*' -print
    }
  )

  if ((${#resolved_paths[@]})); then
    while IFS= read -r owner; do
      package=${owner%%:*}
      case " ${dependencies[*]} " in
        *" ${package} "*) ;;
        *) dependencies+=("$package") ;;
      esac
    done < <(dpkg-query -S "${resolved_paths[@]}" 2>/dev/null || true)
  fi

  if ((${#dependencies[@]})); then
    printf '%s\n' "${dependencies[@]}" | sort -u | paste -sd, - | sed 's/,/, /g'
  fi
}

depends=""
append_dependencies() {
  local additions=$1
  if [[ -z "$depends" ]]; then
    depends=$additions
  else
    depends="${depends}, ${additions}"
  fi
}

if [[ "$package_arch" == "$(dpkg --print-architecture)" ]]; then
  resolved_dependencies=$(collect_dependencies)
  if [[ -n "$resolved_dependencies" ]]; then
    append_dependencies "$resolved_dependencies"
  fi
else
  echo "warning: skipping host shared-library dependency discovery for foreign architecture $package_arch" >&2
fi
if [[ -n "$extra_dependencies" ]]; then
  append_dependencies "$extra_dependencies"
fi

{
  cat <<CONTROL
Package: ${package_name}
Version: ${package_version}
Section: devel
Priority: optional
Architecture: ${package_arch}
Maintainer: ${maintainer}
CONTROL
  if [[ -n "$depends" ]]; then
    printf 'Depends: %s\n' "$depends"
  fi
  cat <<CONTROL
Description: DMFX map analysis tools
 DMFX desktop map viewer, dmfx-query, and text2binarymap for inspecting
 linker map data.
CONTROL
} > "$stage_dir/DEBIAN/control"

package_file="${output_dir}/${package_name}_${package_version}_${distro_tag}_${package_arch}.deb"
dpkg-deb --build --root-owner-group "$stage_dir" "$package_file" >/dev/null

echo "created: $package_file"
dpkg-deb --info "$package_file" | sed -n '1,24p'
