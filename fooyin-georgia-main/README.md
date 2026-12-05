# fooyin-georgia

A port of the [Georgia-ReBORN](https://github.com/TT-ReBORN/Georgia-ReBORN) foobar2000 theme to
[fooyin](https://github.com/fooyin/fooyin), written as native C++/Qt widgets.

Georgia's own colour engine runs inside the plugin (embedded through `QJSEngine`), so the colours
picked from each album cover match the original theme.

![Main view](docs/screenshots/main.jpg)

| Details | Library |
|---|---|
| ![Details](docs/screenshots/details.jpg) | ![Library](docs/screenshots/library.jpg) |

## Features

- **Layout:** Georgia's full layout with a frameless window, its own top menu and the lower
  transport bar.
- **Top menu:** the ☰ Menu button opens the File / Edit / View / Playback / Library / Help menus
  with an animation.
- **Album art:**
  - a 50/50 split between the album art and the side panel;
  - the mouse wheel over the art cycles through the other images in the album folder.
- **Playlist:**
  - album headers with disc subheaders and an average rating;
  - "feat." aware album grouping;
  - drag & drop, sorting and playlist history arrows;
  - jump search: start typing to jump to an artist or album.
- **Details:**
  - CD/vinyl disc art, which can spin (optional);
  - codec and channel logos, release country flags;
  - a full metadata grid with a timeline.
- **Lyrics:**
  - synced `.lrc` files, embedded lyrics, or [LRCLIB](https://lrclib.net) online (optional);
  - a modern style (blurred cover backdrop) or Georgia's classic style.
- **Library:**
  - an album art grid or a tree view, with search;
  - views by artist, album artist, album, genre, year or label.
- **Library Explorer:**
  - an artist page (album grid) and an album page (header, genres and labels, disc grouped track list);
  - open it from the library's right-click menu or by right-clicking **Library** in the top menu.
- **Biography:** taken from Wikipedia (English, then Turkish), cached locally.
- **Rating:** a rating menu in the top bar.
- **Artist country flags:** shown in the lower bar, read from the `ARTISTCOUNTRY` tag.
- **Animation:** panels crossfade into each other and scrolling is smooth.

**☰ Menu → Options** has Georgia's **Theme** menu (all 12 themes), its colour **Styles** (Night,
Alternative, Black and white, the Reborn and Random styles) and **Brightness**, plus the panel options.

Not ported yet:
- the drawing styles Bevel, Blend and Gradient;
- the theme presets;
- custom themes;
- Library Explorer's online views (missing releases, similar artists), which need a Last.fm account.

## Install

Works on any Linux distribution with **fooyin 0.15 or newer** (Arch, CachyOS, Ubuntu, Debian,
Fedora, openSUSE, …):

```sh
curl -fsSL https://github.com/barisegebalci/fooyin-georgia/releases/latest/download/install.sh | bash
```

Then restart fooyin and choose **Layout → Georgia**.

The installer:

1. Finds your fooyin, whether it is a distribution package or the Flatpak.
2. Downloads the ready-made plugin and checks that it matches your fooyin.
3. Builds the plugin from source if no matching ready-made build exists, for example on ARM. It
   offers to install the build tools with your package manager (`pacman`, `apt`, `dnf` or
   `zypper`).
4. Downloads Georgia-ReBORN's fonts (see [Fonts](#fonts)).
5. Installs a small background service (a systemd user unit). When fooyin is updated, the service
   checks the plugin and reinstalls it if needed, then shows a notification.

Everything goes into your home directory. Root is only needed if you agree to install missing
packages.

To remove the plugin:

```sh
curl -fsSL https://github.com/barisegebalci/fooyin-georgia/releases/latest/download/install.sh | bash -s -- --uninstall
```

Use `--purge` instead of `--uninstall` to also delete the caches and the saved layout.

### Other ways to install

- **From fooyin itself:** download `fooyin-georgia-linux-x64.fyplugin` from the
  [latest release](https://github.com/barisegebalci/fooyin-georgia/releases/latest) and install it
  from fooyin's plugin settings. The fonts then have to be installed separately, for example with
  the installer above.
- **From a source checkout:** run `git clone https://github.com/barisegebalci/fooyin-georgia`,
  then `cd fooyin-georgia` and `./install.sh`. This builds the checkout.

### Installer options

| Option | Effect |
|---|---|
| `--from-source` | Build from source even when a ready-made build is available |
| `--flatpak` | Install into the Flatpak version of fooyin (experimental) |
| `--no-fonts` | Skip the font download; the plugin falls back to system fonts |
| `--no-auto-update` | Don't install the background service |
| `--uninstall` / `--purge` | Remove the plugin (`--purge` also removes caches and the layout) |

Pass options after `bash -s --`, for example `… | bash -s -- --no-fonts`.

### Compatibility

The ready-made build is compiled against fooyin's official plugin SDK (Ubuntu 24.04, Qt 6.4). It
runs on x86_64 distributions with glibc 2.38 or newer and Qt 6.4 or newer.

fooyin keeps its plugin ABI stable until it changes the plugin IID. So the plugin keeps working on
newer fooyin releases without a rebuild. A weekly check against new fooyin releases flags any
release that needs a plugin update.

### Fonts

Georgia-ReBORN uses Helvetica Neue LT Pro and Segoe UI. These are commercial fonts, so **this
repository does not contain them**.

`install.sh` downloads them, together with Reborn-Symbols and Open Sans, from the
[Georgia-ReBORN repository](https://github.com/TT-ReBORN/Georgia-ReBORN). It takes them from a
pinned commit and checks a SHA-256 checksum for each file.

To skip the font download, pass `--no-fonts`. The plugin then falls back to your
system fonts.

## Online services

The plugin contacts two online services:

- **Lyrics:** when a track has no local lyrics, its artist, title, album and duration are sent to
  [LRCLIB](https://lrclib.net).
- **Biographies:** the artist name is sent to Wikipedia.

Both lookups can be turned off in **☰ Menu → Options**. Results are cached in
`~/.cache/fooyin/georgia`.

## Development

The colour engine (`resources/georgia-colors.js`) is generated from Georgia-ReBORN's own scripts:

```sh
cd tools && npm install
GR_BASE=/path/to/Georgia-ReBORN/profile/georgia-reborn/scripts/Base node build-bundle.js
```

`parity.js` and `qjstest/` compare the bundled engine running in `QJSEngine` against the original
scripts running in Node.

`cmake -DGEORGIA_DEV_HOOKS=ON` enables the environment-variable hooks used for headless
screenshot testing. They are off in normal builds.

## License

- **This plugin:** GPL-3.0-or-later (see [LICENSE](LICENSE)), because it links against fooyin,
  which is GPL-3.0.
- **Code and images from Georgia-ReBORN:** the colour engine, the disc art, the codec and channel
  logos and the flags are © TT-ReBORN, MIT license (see
  [resources/GEORGIA-REBORN-LICENSE.md](resources/GEORGIA-REBORN-LICENSE.md)).

This is an unofficial port. It is not affiliated with Georgia-ReBORN or fooyin.
