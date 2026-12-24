# mini_tiler

A lightweight, minimalist, distraction-free tiling window manager and Windows shell replacement written in pure C (`user32.lib`, `gdi32.lib`, `dwmapi.lib`, Core Audio, WIC). Designed to replace `explorer.exe` with a single self-contained executable (`mini_tiler.exe`), an INI configuration file (`mini_tiler.ini`), and a companion password-protected plasma lock screen (`plasma_lock.exe`).

## Overview

* **Single-file C architecture:** Compiles cleanly with MSVC (`cl.exe`) and the Windows SDK with no third-party libraries or runtimes.
* **Shell replacement ready:** Renders your Windows wallpaper directly via WIC when `explorer.exe` is not running and includes a built-in power menu, lock screen trigger, app menu, and Rofi-style launcher.
* **Minimalist chrome:** Automatically removes minimize, maximize, and close titlebar buttons from tiled windows and restores original window styles cleanly on exit.
* **Zero-animation tiling:** Disables DWM workspace transition animations for instant, snappy window switching.

## Features

* **Tiling & Workspaces:** Binary-split and column tiling across 10 workspaces (`1`–`10`) with per-workspace active window memory.
* **Automatic `[rules]` Workspace Routing:** Route applications to specific workspaces on launch by executable name or window title substring (e.g. `steam.exe = 4`).
* **Rofi-Style Application Launcher:** Keyboard-driven popup (`Alt+Space` / `Alt+D`) with **16×16 owner-drawn app icons** pulled from the cached `HBITMAP` icon store. `Alt+Space` is bound via `RegisterHotKey` with a low-level keyboard hook guard.
* **XFCE-Style Applications Menu:** Clickable `Apps` button on the status bar with categorized Start Menu and `shell:AppsFolder` shortcuts.
* **Lazy Indexing & Icon Loading:** Start Menu shortcuts, `AppsFolder` entries, and 16×16 icons are loaded on first use rather than at startup, keeping launch time fast and idle RAM low.
* **3-Zone Configurable Status Bar:** Left, center, and right zones defined in `mini_tiler.ini` with workspaces, active window title, CPU, RAM, separate clickable disk pills (e.g. `C:`, `D:`), IP address (reusing a static adapter buffer), battery, uptime, customizable clock format, volume, power menu, and quit button.
* **Granular Volume Control:** Core Audio integration with **1% volume increments**, mouse-wheel adjustment over the bar/OSD, right-click preset menu (`100%`, `75%`, `50%`, `25%`, `Mute`), and an interactive slider OSD.
* **Power & Lock Menu:** Quick access to `plasma_lock.exe` (`Ctrl+L`), Shutdown, Reboot, and Sign Out. *(No Sleep option.)*
* **Hardened Multi-Window Hygiene:** Tightened `win_event_cb` and `move_active_to_ws` teardown keeps workspace lists clean for multi-window/CEF apps (such as Steam) and prevents getting stranded on an empty workspace when a hidden background window closes.
* **Built-In Wallpaper Support:** Renders `%APPDATA%\Microsoft\Windows\Themes\TranscodedWallpaper` via WIC when `explorer.exe` is not running.
* **Companion Lock Screen (`plasma_lock.exe`):** Password-protected fullscreen plasma lock screen launched from the Power menu or `Ctrl+L`.
* **Low Idle Footprint:** Paced timers (`1s` clock, `5s` CPU/RAM, `15s` wallpaper visibility check, `30s` disk/IP/battery/uptime).

## Files

```text
mini_tiler.c       Main tiling window manager and status bar source
mini_tiler.ini     Runtime configuration (hotkeys, bar layout, rules, binds)
plasma_lock.c      Companion password-protected plasma lock screen source
build.bat          Build script for MSVC (cl.exe)
```

## Building

Requires **Visual Studio 2022 Build Tools** (`cl.exe`) and the **Windows SDK**. Run from a Developer Command Prompt (or via `build.bat`):

```bat
cl /O2 /W3 mini_tiler.c /Fe:mini_tiler.exe /link user32.lib gdi32.lib dwmapi.lib shell32.lib advapi32.lib ole32.lib windowscodecs.lib iphlpapi.lib ws2_32.lib
```

If compiling `plasma_lock.c` alongside it:

```bat
cl /O2 /W3 plasma_lock.c /Fe:plasma_lock.exe /link user32.lib gdi32.lib dwmapi.lib
```

Place `mini_tiler.exe`, `mini_tiler.ini`, and `plasma_lock.exe` in the same folder.

## Configuration (`mini_tiler.ini`)

Press **`Ctrl+Alt+R`** at any time to reload `mini_tiler.ini` live without restarting `mini_tiler.exe`.

### Starter `mini_tiler.ini`

```ini
[bar]
height = 28
gap = 5
date_format = %Y-%m-%d  %H:%M:%S
disk_drives = C, D
order = apps, workspaces, title, |, clock, |, disk, ip, battery, uptime, cpu, ram, volume, power, quit

[keys]
tile = Ctrl+Alt+T
quit = Ctrl+Alt+Q
close_win = Alt+Shift+Q
launcher = Alt+D
toggle_layout = Alt+V
terminal = Alt+Enter
lock = Ctrl+L
reload = Ctrl+Alt+R
prev_ws = Ctrl+Left
next_ws = Ctrl+Right
vol_up = vol_up
vol_down = vol_down
vol_mute = vol_mute
switch_ws_prefix = Alt
move_ws_prefix = Alt+Shift

[binds]
# Custom application launchers
# bind = Alt+B = exec:firefox.exe
# bind = Alt+E = exec:explorer.exe

[rules]
# Route apps automatically to a workspace (1-10)
# Matches executable name or window title substring (case-insensitive)
steam.exe = 4
spotify.exe = 5
```

### Section Reference

#### `[bar]`
* `height` — Bar height in pixels (`20`–`64`, default `28`).
* `gap` — Gap between tiled windows in pixels (`0`–`32`, default `5`).
* `date_format` — `wcsftime` format string (default `%Y-%m-%d  %H:%M:%S`).
* `disk_drives` — Comma-separated drive letters to show as separate clickable pills (e.g. `C, D`). Clicking a pill opens that drive root.
* `order` — Comma-separated items split into **Left | Center | Right** zones using `|`. Available items:
  * `apps`, `workspaces`, `title`, `cpu`, `ram`, `disk`, `ip`, `battery`, `uptime`, `clock`, `volume`, `power`, `quit`.

#### `[keys]`
Override default shortcuts using `+`-separated tokens:
* Modifiers: `ctrl` (`control`), `alt`, `shift`, `win` (`super`).
* Keys: `a`–`z`, `0`–`9`, `f1`–`f24`, `enter` (`return`), `space`, `esc` (`escape`), `tab`, `left`, `right`, `up`, `down`, `vol_up`, `vol_down`, `vol_mute`.
* `switch_ws_prefix` / `move_ws_prefix` — Modifier prefix for workspace keys `1`–`0`.

#### `[binds]`
Add custom application launchers using `bind = <hotkey> = exec:<command>`:
```ini
[binds]
bind = Alt+B = exec:firefox.exe
bind = Alt+N = exec:notepad.exe
```

#### `[rules]`
Automatically route newly opened windows to a specific workspace (`1`–`10`). Matches either the executable name (`steam.exe`) or a window title substring, case-insensitive:
```ini
[rules]
steam.exe = 4
discord.exe = 5
```

## Default Keybindings

| Shortcut | Action |
|---|---|
| `Alt+Space` / `Alt+D` | Toggle Rofi-style launcher (with 16×16 icons) |
| `Alt+Enter` | Launch Terminal (`wt.exe`) |
| `Alt+V` | Toggle binary-split / column layout |
| `Alt+1`–`0` | Switch to workspace `1`–`10` |
| `Alt+Shift+1`–`0` | Move active window to workspace `1`–`10` |
| `Ctrl+Left` / `Ctrl+Right` | Cycle open workspaces |
| `Alt+Shift+Q` | Close active window |
| `Ctrl+Alt+T` | Adopt and re-tile visible windows |
| `Ctrl+Alt+R` | Reload `mini_tiler.ini` live |
| `Ctrl+L` | Launch `plasma_lock.exe` |
| `Ctrl+Alt+Q` | Quit `mini_tiler.exe` and restore original window styles |
| `Volume Up / Down / Mute` | Adjust volume in 1% steps or mute with OSD |

## Replacing `explorer.exe` (Optional)

You can run `mini_tiler.exe` alongside `explorer.exe` for testing, or replace `explorer.exe` as your Windows shell.

### Test Mode (Safe)
Run `mini_tiler.exe` directly from your build folder. Press `Ctrl+Alt+Q` (or click `X` on the bar) to exit and restore all window styles and titlebar buttons.

### Shell Replacement (Per-User)
1. Open `regedit.exe` and navigate to:
   ```text
   HKEY_CURRENT_USER\Software\Microsoft\Windows NT\CurrentVersion\Winlogon
   ```
2. Create or edit the String Value (`REG_SZ`) named `Shell`.
3. Set its value to the full path of `mini_tiler.exe` (e.g. `C:\path\to\mini_tiler.exe`).
4. Sign out and sign back in.

To revert back to the default Windows shell:
* Press `Ctrl+Shift+Esc` to open Task Manager, run `regedit.exe`, and delete the `Shell` value under `HKEY_CURRENT_USER\Software\Microsoft\Windows NT\CurrentVersion\Winlogon` (or run `explorer.exe` directly).

## Companion Lock Screen (`plasma_lock.exe`)

* Triggered via **`Ctrl+L`** or **Power Menu → Lock Screen**.
* Looks for `plasma_lock.exe` in the same directory as `mini_tiler.exe` first, then falls back to `PATH`.
* Closing the launcher and volume OSD automatically before locking keeps focus clean when unlocking.

## Troubleshooting

* **`Alt+Space` opens the system window menu instead of Rofi:** `mini_tiler.exe` registers `Alt+Space` with `RegisterHotKey` and backs it up with a low-level keyboard hook. Check that no other tool (e.g. PowerToys Run) is already holding `Alt+Space`.
* **Apps not appearing in Rofi/Apps menu:** App indexing and `shell:AppsFolder` scanning are lazy-loaded on first use. Wait a moment on the very first open of the Apps menu while icons are cached.
* **Steam or Electron apps opening on the wrong workspace:** Add an entry under `[rules]` in `mini_tiler.ini` (e.g. `steam.exe = 4`) and press `Ctrl+Alt+R`.
* **Wallpaper not showing:** The built-in WIC wallpaper window only renders when `explorer.exe` is not running (`Shell_TrayWnd` is absent). If `explorer.exe` is running, Windows draws the wallpaper normally.
* **Exiting cleanly:** Always quit with `Ctrl+Alt+Q` or the bar's `X` button so `restore_all_windows()` unhides windows on other workspaces and restores original titlebar buttons.

## License

Personal project — modify and build freely.
