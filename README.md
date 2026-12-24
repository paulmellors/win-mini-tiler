# MiniTiler (`mini_tiler.c`)

A lightweight, single-file C tiling window manager and status bar for Windows with an INI-driven 3-zone bar, categorized XFCE-style **Apps** popup menu with 16x16 icons and `FOLDERID_AppsFolder` support, clickable per-drive disk pills, native Rofi-style launcher, Core Audio volume OSD, WIC wallpaper fallback, and screen-lock integration.

## Features

- **Tiling & Workspaces**
  - Dynamic spiral/BSP tiling plus column-stack toggle (`toggle_layout`).
  - Up to 10 workspaces (`1`–`10`) with per-workspace focus memory, `prev_ws` / `next_ws` cycling, and moving the active window between workspaces.
  - Strips/restores window title-bar buttons while tiled and restores original window states on exit.
  - WinEvent hooks for foreground tracking, automatic retiling on window close, and pending-launch adoption.
- **XFCE-Style Applications Menu (`apps`)**
  - Categorized popup menu with nested submenus built from Start Menu `.lnk` folders, `System` built-ins, and `FOLDERID_AppsFolder` (so Store/MSIX apps like **Affinity** appear by friendly display name without raw `.exe` registry clutter).
  - Sorted alphabetically by category and name.
  - Cached 16x16 menu icons via `IShellItemImageFactory` (`SIIGBF_ICONONLY`) for `AppsFolder` items and `SHGetFileInfoW` (`SHGFI_ICON | SHGFI_SMALLICON`) for `.lnk`/built-in entries, cleaned up on exit.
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

### Bar Config Notes
- Include `apps` in `order` (typically before the first `|`) so the **Apps** button appears; an existing `order` line overrides the built-in default.
- `disk_drives` accepts a comma-separated list of drive letters (up to 8); `disk_drive` is also accepted for single-drive compatibility.
- Use `|` in `order` to separate the left, center, and right zones.

## Building (MSVC)

If `VsDevCmd.bat` works cleanly in your environment:

    cl /O2 /W3 /D_CRT_SECURE_NO_WARNINGS mini_tiler.c /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib dwmapi.lib shell32.lib advapi32.lib ole32.lib windowscodecs.lib iphlpapi.lib ws2_32.lib

### Direct `build.bat` (Bypassing Broken `VsDevCmd.bat` / Side-by-Side VS 18 Hooks)

If `VsDevCmd.bat` errors out due to side-by-side Visual Studio 18 / extension scripts, set the confirmed MSVC toolset and Windows SDK paths directly in `build.bat` to compile both `mini_tiler.exe` and `plasma_lock.exe`:

    @echo off
    set "VCTOOLS=C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207"
    set "SDK=C:\Program Files (x86)\Windows Kits\10"
    set "SDKVER=10.0.26100.0"

    set "PATH=%VCTOOLS%\bin\Hostx64\x64;%SDK%\bin\%SDKVER%\x64;%PATH%"
    set "INCLUDE=%VCTOOLS%\include;%SDK%\Include\%SDKVER%\ucrt;%SDK%\Include\%SDKVER%\um;%SDK%\Include\%SDKVER%\shared"
    set "LIB=%VCTOOLS%\lib\x64;%SDK%\Lib\%SDKVER%\ucrt\x64;%SDK%\Lib\%SDKVER%\um\x64"

    cl /O2 /W3 /D_CRT_SECURE_NO_WARNINGS mini_tiler.c /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib dwmapi.lib shell32.lib advapi32.lib ole32.lib windowscodecs.lib iphlpapi.lib ws2_32.lib

    if exist plasma_lock.c (
        cl /O2 /W3 /D_CRT_SECURE_NO_WARNINGS plasma_lock.c /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib advapi32.lib
    )

### Compiling the Plasma Screen Saver (`plasma_lock.exe`) Standalone

Place `plasma_lock.exe` in the same folder as `mini_tiler.exe` so `Ctrl+L` and the Power menu find it automatically:

    cl /O2 /W3 /D_CRT_SECURE_NO_WARNINGS plasma_lock.c /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib advapi32.lib

## Verification Checklist

1. Run `build.bat` and confirm both `mini_tiler.exe` and `plasma_lock.exe` compile cleanly with no errors.
2. Confirm `apps` is in `order` inside `mini_tiler.ini` and reload (`Ctrl+Alt+R`) or restart.
3. Click **Apps**, verify categories and items are sorted alphabetically with 16x16 icons, and confirm Store/MSIX apps (e.g., **Affinity**) appear by friendly name and launch.
4. Test launching a space-containing Start Menu shortcut from the Rofi launcher (`Alt+D` or `Alt+Space`).
5. Confirm `C:` and `D:` pills, `IP`, `BAT`/`AC`, `UP`, `CPU`, `RAM`, volume OSD/wheel/presets, power menu, and `plasma_lock.exe` (`Ctrl+L`).
