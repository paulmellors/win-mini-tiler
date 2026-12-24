# MiniTiler (`mini_tiler.c`)

A lightweight, single-file C tiling window manager and status bar for Windows with an INI-driven 3-zone bar, categorized XFCE-style **Apps** popup menu with 16×16 icons and `FOLDERID_AppsFolder` support, clickable per-drive disk pills, native Rofi-style launcher, Core Audio volume OSD, WIC wallpaper fallback, and screen-lock integration.

## Features

- **Tiling & Workspaces**
  - Dynamic spiral/BSP tiling plus column-stack toggle (`toggle_layout`).
  - Up to 10 workspaces (`1`–`10`) with per-workspace focus memory, `prev_ws` / `next_ws` cycling, and moving the active window between workspaces.
  - Strips/restores window title-bar buttons while tiled and restores original window states on exit.
  - WinEvent hooks for foreground tracking, automatic retiling on window close, and pending-launch adoption.
- **XFCE-Style Applications Menu (`apps`)**
  - Categorized popup menu with nested submenus built from Start Menu `.lnk` folders, `System` built-ins, and `FOLDERID_AppsFolder` (so Store/MSIX apps like **Affinity** appear by friendly display name without raw `.exe` registry clutter).
  - Sorted alphabetically by category and name.
  - Cached 16×16 menu icons via `IShellItemImageFactory` (`SIIGBF_ICONONLY`) for `AppsFolder` items and `SHGetFileInfoW` (`SHGFI_ICON | SHGFI_SMALLICON`) for `.lnk`/built-in entries, cleaned up on exit.
- **3-Zone Status Bar**
  - Configurable `left | center | right` item ordering, height, gap, and `strftime`-style `date_format`.
  - **Apps (`apps`)**: Clickable button opening the categorized popup menu.
  - **Workspaces**: Clickable workspace indicators showing active and occupied states.
  - **Active Title**: Ellipsized foreground window title.
  - **Clock**: Live local time updated every second.
  - **Disk Pills (`disk`)**: Separate clickable per-drive pills (`C:`, `D:`, etc.) showing free GB and used percentage; left-clicking a pill launches `explorer.exe <DRIVE>:\`.
  - **Network IP (`ip`)**: Active IPv4 address via `GetAdaptersAddresses` (skips loopback, tunnel, and down adapters).
  - **Battery (`battery` / `bat`)**: Percentage, charging (`+`), or `AC` status via `GetSystemPowerStatus`.
  - **Uptime (`uptime`)**: System uptime formatted as days/hours/minutes via `GetTickCount64()`.
  - **CPU & RAM (`cpu`, `ram`)**: Periodic CPU usage (`GetSystemTimes`) and physical memory usage (`GlobalMemoryStatusEx`).
  - **Volume (`volume`)**: Core Audio endpoint control with a click-toggled popup slider OSD, mouse-wheel 1% steps, and right-click preset menu (`100%`, `75%`, `50%`, `25%`, `Mute`).
  - **Power & Quit (`power`, `quit`)**: Power menu (`Lock Screen`, `Shutdown`, `Reboot`, `Sign Out`) and clean exit button.
- **App Launcher & Hotkeys**
  - Native popup launcher (`Alt+Space` via low-level keyboard hook or configured `launcher` hotkey) indexing built-ins, Start Menu `.lnk` shortcuts, and `FOLDERID_AppsFolder` entries.
  - Direct-file check in `launch_target()` so paths/shortcuts containing spaces are not split on the first space.
  - Configurable hotkeys under `[keys]` plus custom `exec:` bindings under `[binds]`, with live reload (`reload`).
- **Desktop & Lock Companion**
  - Native WIC wallpaper loader (`TranscodedWallpaper`) shown behind windows when `explorer.exe` isn't running.
  - Launches `plasma_lock.exe` from the executable directory (or `PATH`) on lock requests.

## Configuration (`mini_tiler.ini`)

Place `mini_tiler.ini` alongside `mini_tiler.exe` (UTF-8 or ANSI). Comments with `#` or `;` are supported.

```ini
[bar]
height = 28
gap = 5
disk_drives = C, D
order = apps, workspaces, title, |, clock, |, disk, ip, battery, uptime, cpu, ram, volume, power, quit
date_format = %a %d %b  %H:%M:%S

[keys]
tile = ctrl+alt+t
quit = ctrl+alt+q
close_win = alt+shift+q
launcher = alt+d
toggle_layout = alt+v
terminal = alt+enter
prev_ws = ctrl+left
next_ws = ctrl+right
lock = ctrl+l
reload = ctrl+alt+r
vol_up = volume_up
vol_down = volume_down
vol_mute = volume_mute
switch_ws_prefix = alt
move_ws_prefix = alt+shift

[binds]
bind = ctrl+alt+n = exec:notepad.exe
