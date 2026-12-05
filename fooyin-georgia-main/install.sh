#!/usr/bin/env bash
# fooyin-georgia installer - works on any Linux distribution.
#
#   curl -fsSL https://github.com/barisegebalci/fooyin-georgia/releases/latest/download/install.sh | bash
#
# Run from a source checkout (./install.sh) it builds that checkout instead of downloading a release.
#
# Options:
#   --from-source       build from source even when a ready-made binary is available
#   --flatpak           install into the Flatpak version of fooyin
#   --no-fonts          don't download the Georgia-ReBORN fonts (system fonts are used)
#   --no-auto-update    don't install the background service that repairs the plugin after fooyin updates
#   --uninstall         remove the plugin, fonts and background service (--purge: also caches and layout)
#   --update            used by the background service: reinstall only if fooyin changed
set -euo pipefail

REPO="barisegebalci/fooyin-georgia"
FONT_COMMIT="1b785b0a8285984554f91cf9d9388eb899f454a7"
FLATPAK_ID="org.fooyin.fooyin"

# ---- options -------------------------------------------------------------------------------------
from_source=0 flatpak=0 fonts=1 auto_update=1 update_mode=0 uninstall=0 purge=0
for arg in "$@"; do
    case "$arg" in
        --from-source) from_source=1 ;;
        --flatpak) flatpak=1 ;;
        --no-fonts) fonts=0 ;;
        --no-auto-update) auto_update=0 ;;
        --update) update_mode=1 ;;
        --uninstall) uninstall=1 ;;
        --purge) uninstall=1; purge=1 ;;
        -h|--help) sed -n '2,16p' "$0" 2>/dev/null | sed 's/^# \{0,1\}//'; exit 0 ;;
        *) echo "unknown option: $arg (see --help)" >&2; exit 2 ;;
    esac
done

# ---- output helpers ------------------------------------------------------------------------------
if [ -t 1 ]; then B=$'\033[1m' R=$'\033[31m' Y=$'\033[33m' N=$'\033[0m'; else B="" R="" Y="" N=""; fi
say()  { [ "$update_mode" = 1 ] || printf '%s\n' "$*"; }
step() { [ "$update_mode" = 1 ] || printf '%s==>%s %s\n' "$B" "$N" "$*"; }
warn() { printf '%swarning:%s %s\n' "$Y" "$N" "$*" >&2; }
notify() { command -v notify-send >/dev/null && notify-send -a "fooyin-georgia" "fooyin-georgia" "$1" 2>/dev/null || true; }
die()  {
    printf '%serror:%s %s\n' "$R" "$N" "$*" >&2
    [ "$update_mode" = 1 ] && notify "Could not update the Georgia plugin: $*"
    exit 1
}
# Ask a yes/no question; works when the script itself is piped into bash (reads the terminal).
ask() {
    [ "$update_mode" = 1 ] && return 1
    local answer
    if [ -r /dev/tty ]; then
        read -rp "$1 [Y/n] " answer </dev/tty || answer=n
    else
        return 1
    fi
    [[ "${answer:-y}" =~ ^[Yy] ]]
}
fetch() { curl -fsSL --retry 3 --connect-timeout 15 "$@"; }
version_ge() { [ "$(printf '%s\n%s\n' "$2" "$1" | sort -V | head -1)" = "$2" ]; } # $1 >= $2

# ---- locations -----------------------------------------------------------------------------------
self="$(readlink -f "${BASH_SOURCE[0]:-$0}" 2>/dev/null || true)"
checkout=""
if [ -n "$self" ] && [ -f "$(dirname "$self")/CMakeLists.txt" ] && grep -q "fooyin-georgia" "$(dirname "$self")/CMakeLists.txt"; then
    checkout="$(dirname "$self")"
fi
state_dir="${XDG_DATA_HOME:-$HOME/.local/share}/fooyin-georgia"
units_dir="${XDG_CONFIG_HOME:-$HOME/.config}/systemd/user"

if [ "$update_mode" = 1 ] && [ -f "$state_dir/state" ]; then
    # shellcheck disable=SC1091
    source "$state_dir/state"
    flatpak="${STATE_FLATPAK:-0}" fonts="${STATE_FONTS:-1}" from_source="${STATE_FROM_SOURCE:-0}"
    [ -n "${STATE_CHECKOUT:-}" ] && [ -d "$STATE_CHECKOUT" ] && checkout="$STATE_CHECKOUT"
fi

# ---- find fooyin ---------------------------------------------------------------------------------
fooyin_libdir="" fooyin_version="" flatpak_location=""
find_native() {
    local d
    for d in /usr/lib/fooyin /usr/lib64/fooyin /usr/lib/x86_64-linux-gnu/fooyin /usr/lib/aarch64-linux-gnu/fooyin \
             /usr/local/lib/fooyin /usr/local/lib64/fooyin; do
        if ls "$d"/libfooyin_core.so* >/dev/null 2>&1; then fooyin_libdir="$d"; return 0; fi
    done
    d="$(find /usr /opt -maxdepth 5 -name 'libfooyin_core.so*' -print -quit 2>/dev/null || true)"
    [ -n "$d" ] && fooyin_libdir="$(dirname "$d")"
    [ -n "$fooyin_libdir" ]
}
find_flatpak() {
    command -v flatpak >/dev/null || return 1
    flatpak_location="$(flatpak info --show-location "$FLATPAK_ID" 2>/dev/null || true)"
    [ -n "$flatpak_location" ] || return 1
    fooyin_libdir="$(find "$flatpak_location/files" -maxdepth 4 -name 'libfooyin_core.so*' -print -quit 2>/dev/null | xargs -r dirname)"
    [ -n "$fooyin_libdir" ]
}
native_version() {
    local f v=""
    for f in "$fooyin_libdir"/../cmake/fooyin/FooyinConfigVersion.cmake /usr/lib*/cmake/fooyin/FooyinConfigVersion.cmake \
             /usr/lib/*/cmake/fooyin/FooyinConfigVersion.cmake; do
        [ -f "$f" ] && v="$(sed -n 's/^set(PACKAGE_VERSION "\(.*\)")/\1/p' "$f")" && [ -n "$v" ] && break
    done
    if [ -z "$v" ]; then
        if command -v pacman >/dev/null; then v="$(pacman -Q fooyin 2>/dev/null | awk '{print $2}')"
        elif command -v dpkg-query >/dev/null; then v="$(dpkg-query -W -f='${Version}' fooyin 2>/dev/null || true)"
        elif command -v rpm >/dev/null; then v="$(rpm -q --qf '%{VERSION}' fooyin 2>/dev/null || true)"; fi
    fi
    printf '%s' "$v" | sed 's/^[0-9]*://; s/[-+~].*//'
}

if [ "$flatpak" = 0 ] && find_native; then
    fooyin_version="$(native_version)"
    plugins_dir="$HOME/.local/lib/fooyin/plugins"
    data_dir="${XDG_DATA_HOME:-$HOME/.local/share}/fooyin"
    watch_path="$fooyin_libdir"
elif find_flatpak; then
    flatpak=1
    fooyin_version="$(flatpak info "$FLATPAK_ID" 2>/dev/null | sed -n 's/^ *Version: *//p' | head -1)"
    plugins_dir="$HOME/.var/app/$FLATPAK_ID/.local/lib/fooyin/plugins"
    data_dir="$HOME/.var/app/$FLATPAK_ID/data/fooyin"
    watch_path="$(dirname "$flatpak_location")"
elif [ "$uninstall" = 0 ]; then
    die "fooyin was not found. Install fooyin first (https://github.com/fooyin/fooyin#installation)."
else
    plugins_dir="$HOME/.local/lib/fooyin/plugins"
    data_dir="${XDG_DATA_HOME:-$HOME/.local/share}/fooyin"
fi
fonts_dir="$data_dir/georgia/fonts"

# ---- uninstall -----------------------------------------------------------------------------------
if [ "$uninstall" = 1 ]; then
    if command -v systemctl >/dev/null; then
        systemctl --user disable --now fooyin-georgia-update.path fooyin-georgia-update.timer >/dev/null 2>&1 || true
    fi
    rm -f "$units_dir"/fooyin-georgia-update.{path,timer,service}
    command -v systemctl >/dev/null && systemctl --user daemon-reload >/dev/null 2>&1 || true
    for p in "$HOME/.local/lib/fooyin/plugins" "$HOME/.var/app/$FLATPAK_ID/.local/lib/fooyin/plugins"; do
        rm -f "$p/fyplugin_georgia.so"
    done
    rm -rf "${XDG_DATA_HOME:-$HOME/.local/share}/fooyin/georgia" "$HOME/.var/app/$FLATPAK_ID/data/fooyin/georgia" "$state_dir"
    if [ "$purge" = 1 ]; then
        rm -rf "${XDG_CACHE_HOME:-$HOME/.cache}/fooyin/georgia" "$HOME/.var/app/$FLATPAK_ID/cache/fooyin/georgia"
        rm -f "${XDG_CONFIG_HOME:-$HOME/.config}/fooyin/layouts/Georgia.fyl" "$HOME/.var/app/$FLATPAK_ID/config/fooyin/layouts/Georgia.fyl"
    fi
    echo "fooyin-georgia removed. Restart fooyin and pick another layout."
    exit 0
fi

# The plugin IID is fooyin's plugin ABI contract; a plugin only loads into a fooyin with the same IID.
fooyin_iid="$(grep -aoh 'org\.fooyin\.fooyin\.plugin/[0-9]\+' "$fooyin_libdir"/libfooyin_core.so* 2>/dev/null | head -1 || true)"
arch="$(uname -m)"

# ---- update mode: nothing to do when fooyin is unchanged -----------------------------------------
fingerprint="$fooyin_version|$fooyin_iid|$(stat -Lc %Y "$fooyin_libdir"/libfooyin_core.so 2>/dev/null || stat -Lc %Y "$fooyin_libdir"/libfooyin_core.so* | head -1)"
if [ "$update_mode" = 1 ] && [ "${STATE_FINGERPRINT:-}" = "$fingerprint" ] && [ -f "$plugins_dir/fyplugin_georgia.so" ]; then
    exit 0
fi

step "fooyin ${fooyin_version:-?} found ($([ "$flatpak" = 1 ] && echo Flatpak || echo "$fooyin_libdir"))"
[ "$flatpak" = 1 ] && warn "Flatpak support is experimental."

# ---- distribution packages -----------------------------------------------------------------------
pkg_manager=""
for pm in pacman apt-get dnf zypper; do command -v "$pm" >/dev/null && { pkg_manager="$pm"; break; }; done
pkg_install() {
    [ $# -gt 0 ] || return 0
    local cmd
    case "$pkg_manager" in
        pacman)  cmd=(sudo pacman -S --needed "$@") ;;
        apt-get) cmd=(sudo apt-get install -y "$@") ;;
        dnf)     cmd=(sudo dnf install -y "$@") ;;
        zypper)  cmd=(sudo zypper install -y "$@") ;;
        *) die "please install: $*" ;;
    esac
    say "Missing packages: $*"
    ask "Install them with '${cmd[*]}'?" || die "missing packages: $*"
    "${cmd[@]}"
}
# Qt Qml runtime (the plugin runs Georgia's colour engine in QJSEngine)
qml_runtime_pkg() {
    case "$pkg_manager" in
        pacman) echo qt6-declarative ;; apt-get) echo libqt6qml6 ;;
        dnf) echo qt6-qtdeclarative ;; zypper) echo libQt6Qml6 ;;
    esac
}

workdir="$(mktemp -d)"
trap 'rm -rf "$workdir"' EXIT

# ---- 1. ready-made binary ------------------------------------------------------------------------
plugin_file="" georgia_version=""
try_prebuilt() {
    [ "$from_source" = 0 ] && [ -z "$checkout" ] || return 1
    [ "$arch" = x86_64 ] || { say "No ready-made build for $arch - building from source."; return 1; }
    step "Downloading the ready-made plugin..."
    local base="${GEORGIA_RELEASE_URL:-https://github.com/$REPO/releases/latest/download}"
    fetch -o "$workdir/build-info.json" "$base/build-info.json" \
        && fetch -o "$workdir/fyplugin_georgia-linux-x64.so" "$base/fyplugin_georgia-linux-x64.so" \
        && fetch -o "$workdir/SHA256SUMS" "$base/SHA256SUMS" || { warn "download failed"; return 1; }
    (cd "$workdir" && grep -E ' (fyplugin_georgia-linux-x64\.so|build-info\.json)$' SHA256SUMS | sha256sum -c --status) \
        || die "checksum mismatch for the downloaded plugin"
    local iid min
    iid="$(sed -n 's/.*"plugin_iid": *"\([^"]*\)".*/\1/p' "$workdir/build-info.json")"
    min="$(sed -n 's/.*"fooyin_min_version": *"\([^"]*\)".*/\1/p' "$workdir/build-info.json")"
    georgia_version="$(sed -n 's/.*"georgia_version": *"\([^"]*\)".*/\1/p' "$workdir/build-info.json")"
    if [ -n "$fooyin_iid" ] && [ "$iid" != "$fooyin_iid" ]; then
        say "The ready-made plugin targets $iid, your fooyin uses $fooyin_iid - building from source."; return 1
    fi
    if [ -n "$fooyin_version" ] && [ -n "$min" ] && ! version_ge "$fooyin_version" "$min"; then
        say "The ready-made plugin needs fooyin >= $min - building from source."; return 1
    fi
    plugin_file="$workdir/fyplugin_georgia-linux-x64.so"
    if [ "$flatpak" = 0 ]; then
        # every symbol must resolve against this fooyin and Qt
        local report
        report="$(LD_LIBRARY_PATH="$fooyin_libdir" ldd -r "$plugin_file" 2>&1 || true)"
        if grep -q "libQt6Qml.*not found" <<<"$report"; then
            pkg_install "$(qml_runtime_pkg)"
            report="$(LD_LIBRARY_PATH="$fooyin_libdir" ldd -r "$plugin_file" 2>&1 || true)"
        fi
        if grep -qE "not found|undefined symbol|version .* not found" <<<"$report"; then
            say "The ready-made plugin doesn't match this system - building from source."
            plugin_file=""; return 1
        fi
    fi
    return 0
}

# ---- 2. build from source ------------------------------------------------------------------------
build_from_source() {
    [ "$flatpak" = 1 ] && die "building from source for Flatpak fooyin is not supported; a ready-made x86_64 build is required."
    step "Building from source..."
    local need=()
    command -v cmake >/dev/null || need+=(cmake)
    command -v c++ >/dev/null || command -v g++ >/dev/null || case "$pkg_manager" in
        pacman) need+=(base-devel) ;; apt-get) need+=(build-essential) ;; *) need+=(gcc-c++) ;; esac
    local qml_cmake
    qml_cmake="$(find /usr/lib /usr/lib64 /usr/lib/*-linux-gnu -maxdepth 4 -name Qt6QmlConfig.cmake -print -quit 2>/dev/null || true)"
    if [ -z "$qml_cmake" ]; then
        case "$pkg_manager" in
            pacman) need+=(qt6-base qt6-declarative) ;; apt-get) need+=(qt6-base-dev qt6-declarative-dev) ;;
            dnf) need+=(qt6-qtbase-devel qt6-qtdeclarative-devel) ;; zypper) need+=(qt6-base-devel qt6-declarative-devel) ;;
        esac
    fi
    command -v xz >/dev/null || need+=(xz)
    [ ${#need[@]} -eq 0 ] || pkg_install "${need[@]}"

    # fooyin's development files: the distribution package if it has them, else the official SDK
    local prefix=()
    if ! find /usr/lib /usr/lib64 /usr/lib/*-linux-gnu /usr/local/lib -maxdepth 4 -name FooyinConfig.cmake 2>/dev/null | grep -q .; then
        [ "$arch" = x86_64 ] || die "fooyin's development files were not found and no SDK exists for $arch."
        [ -n "$fooyin_version" ] || die "could not determine the fooyin version to fetch its SDK."
        step "Fetching the fooyin $fooyin_version SDK..."
        local sdk
        sdk="$(fetch "https://api.github.com/repos/fooyin/fooyin/releases/tags/v$fooyin_version" \
            | grep -o '"browser_download_url": *"[^"]*fooyin-sdk-[^"]*linux-x64[^"]*\.tar\.xz"' | head -1 | sed 's/.*"\(http[^"]*\)"/\1/')"
        [ -n "$sdk" ] || die "no fooyin SDK was published for fooyin $fooyin_version."
        mkdir -p "$workdir/sdk"
        fetch "$sdk" | tar -xJ -C "$workdir/sdk" --strip-components=1
        prefix=(-DCMAKE_PREFIX_PATH="$workdir/sdk")
    fi

    local src="$checkout"
    if [ -z "$src" ]; then
        local tag
        tag="$(fetch "https://api.github.com/repos/$REPO/releases/latest" | sed -n 's/.*"tag_name": *"\([^"]*\)".*/\1/p' | head -1)"
        [ -n "$tag" ] || die "could not find the latest fooyin-georgia release."
        georgia_version="${tag#v}"
        mkdir -p "$workdir/src"
        fetch "https://github.com/$REPO/archive/refs/tags/$tag.tar.gz" | tar -xz -C "$workdir/src" --strip-components=1
        src="$workdir/src"
    fi
    local build="$src/build"
    [ -z "$checkout" ] || build="$checkout/build"
    if [ -f "$build/CMakeCache.txt" ] && ! grep -q "CMAKE_HOME_DIRECTORY:INTERNAL=$src$" "$build/CMakeCache.txt"; then
        rm -rf "$build"
    fi
    local gen=()
    command -v ninja >/dev/null && [ ! -f "$build/Makefile" ] && gen=(-G Ninja)
    cmake -S "$src" -B "$build" "${gen[@]}" -DCMAKE_BUILD_TYPE=Release "${prefix[@]}" >/dev/null
    if [ "$update_mode" = 1 ]; then cmake --build "$build" --parallel >/dev/null; else cmake --build "$build" --parallel; fi
    plugin_file="$build/fyplugin_georgia.so"
    [ -n "$georgia_version" ] || georgia_version="$(sed -n 's/^project(fooyin-georgia VERSION \([^ ]*\).*/\1/p' "$src/CMakeLists.txt")"
}

try_prebuilt || build_from_source
[ -f "$plugin_file" ] || die "the plugin was not built."

# ---- 3. fonts ------------------------------------------------------------------------------------
# Georgia-ReBORN's fonts come from its own repository (pinned commit, checksummed); they are not
# part of this project.
if [ "$fonts" = 1 ]; then
    step "Fetching the Georgia-ReBORN fonts..."
    base="https://raw.githubusercontent.com/TT-ReBORN/Georgia-ReBORN/$FONT_COMMIT/profile/georgia-reborn/fonts/Linux"
    mkdir -p "$fonts_dir"
    while read -r sum name; do
        target="$fonts_dir/$name"
        if [ -f "$target" ] && echo "$sum  $target" | sha256sum -c --status; then continue; fi
        fetch -o "$target.part" "$base/${name// /%20}" || die "font download failed: $name"
        echo "$sum  $target.part" | sha256sum -c --status || { rm -f "$target.part"; die "font checksum mismatch: $name"; }
        mv "$target.part" "$target"
        say "  $name"
    done <<'EOF'
ff3b2db8a57454c3cb1ba540d3b0f39e51d5d60b0d2a7f368033e8cf57cd09c4 Helvetica Neue LT Pro 35 Thin.ttf
f1c396b99c2d57079a9c7cc5fe5181ed4cc1d8622ed904143cc4c795d1a90ae0 Helvetica Neue LT Pro 45 Light.ttf
56f2cf936c9f8dca1e8d9f442158fe3efa00faa4730af005ce9e35e32cf86dbd Helvetica Neue LT Pro 55 Roman.ttf
b5a644294bcd43c303af094de8635bca8a3c2cb7e33ff8b2427aa4cd961a5b07 Helvetica Neue LT Pro 65 Medium.ttf
c3500d05e3406756c33b2a93914a83cee5446ef6f9b2e82155b7a4ddffbbeead Helvetica Neue LT Pro 75 Bold.ttf
73db31e13ef5151beb6a5272cff4c6de6ae2f0bbc3688f4046e5e63593f9953a segoeui.ttf
5a7421ef8999c70e960b79d5806a96cd1a35349e759123e07b83631c80df398e seguisb.ttf
a4a35dcc62cd30e1a6c97b695ecef83e59d2b149e3af834f6a49f11851d56b37 seguisym.ttf
e57e1ac5f333edba8ca94fd8f2c1d9285bdfc12ae165859c1c4b1b7e4b2bd2f6 Reborn-Symbols.ttf
4c4241959ddb26f3931a9bd611886cfb614250dfc64ff30bd3ee891bc15b6113 OpenSans-Regular.ttf
EOF
fi

# ---- 4. install ----------------------------------------------------------------------------------
# Copy next to the target and rename, so a running fooyin never sees a half-written library.
mkdir -p "$plugins_dir"
cp "$plugin_file" "$plugins_dir/.fyplugin_georgia.so.new"
chmod 644 "$plugins_dir/.fyplugin_georgia.so.new"
mv -f "$plugins_dir/.fyplugin_georgia.so.new" "$plugins_dir/fyplugin_georgia.so"
duplicate="$(find "$plugins_dir" -mindepth 2 -name fyplugin_georgia.so -not -path '*/.*' -print -quit 2>/dev/null || true)"
if [ -n "$duplicate" ]; then
    warn "another copy, installed from fooyin's plugin settings, is in ${duplicate%/fyplugin_georgia.so}; remove it in fooyin's plugin settings so Georgia isn't loaded twice."
fi

mkdir -p "$state_dir"
{
    echo "STATE_FINGERPRINT='$fingerprint'"
    echo "STATE_FLATPAK='$flatpak'"
    echo "STATE_FONTS='$fonts'"
    echo "STATE_FROM_SOURCE='$from_source'"
    echo "STATE_CHECKOUT='$checkout'"
    echo "STATE_VERSION='$georgia_version'"
} > "$state_dir/state"

# ---- 5. repair after fooyin updates --------------------------------------------------------------
if [ "$update_mode" = 0 ] && [ "$auto_update" = 1 ]; then
    if command -v systemctl >/dev/null && systemctl --user show-environment >/dev/null 2>&1; then
        step "Installing the background service that keeps the plugin working after fooyin updates..."
        # keep a copy of this installer for the service (the source may be a pipe or a temporary checkout)
        if [ -n "$self" ] && [ -f "$self" ]; then cp "$self" "$state_dir/install.sh"
        else fetch -o "$state_dir/install.sh" "https://github.com/$REPO/releases/latest/download/install.sh"; fi
        chmod 755 "$state_dir/install.sh"
        mkdir -p "$units_dir"
        cat > "$units_dir/fooyin-georgia-update.service" <<EOF
[Unit]
Description=Rebuild or re-download the fooyin Georgia plugin after fooyin updates

[Service]
Type=oneshot
ExecStart=/usr/bin/env bash "$state_dir/install.sh" --update
EOF
        cat > "$units_dir/fooyin-georgia-update.path" <<EOF
[Unit]
Description=Watch fooyin for updates (fooyin-georgia)

[Path]
PathChanged=$watch_path
Unit=fooyin-georgia-update.service

[Install]
WantedBy=default.target
EOF
        cat > "$units_dir/fooyin-georgia-update.timer" <<EOF
[Unit]
Description=Daily check that the fooyin Georgia plugin matches fooyin

[Timer]
OnStartupSec=2min
OnUnitActiveSec=1d
Unit=fooyin-georgia-update.service

[Install]
WantedBy=timers.target
EOF
        systemctl --user daemon-reload
        systemctl --user enable --now fooyin-georgia-update.path fooyin-georgia-update.timer >/dev/null 2>&1 \
            || warn "could not enable the background service"
    else
        warn "systemd user services are unavailable; after a fooyin update, run this installer again."
    fi
fi

if [ "$update_mode" = 1 ]; then
    notify "The Georgia plugin was updated for fooyin ${fooyin_version}. Restart fooyin to use it."
    exit 0
fi
step "Done."
say "Restart fooyin, then choose ${B}Layout > Georgia${N}."
