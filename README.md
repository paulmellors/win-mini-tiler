# mini-tiler

A lightweight, single-file C tiling window manager and status bar for Windows with 10 workspaces, dwindle and column layouts, per-workspace focus memory, a rofi-style app launcher, WIC wallpaper support, a Core Audio volume OSD, and a companion plasma screen lock (plasma_lock.c).

## Features

- 10 workspaces (1-10) with per-workspace active window memory (last_focused) and automatic window adoption.
- Layouts: alternating dwindle split (default) and equal-column tiling.
- Top status bar: double-buffered MiniTilerBar showing workspace pills, active window title, CPU usage, RAM usage, clock, volume control, power menu (including Lock Screen), and quit button.
- Popup volume OSD and Core Audio: 1% snapped volume steps, interactive click/drag slider popup, mouse-wheel support, quick preset menu, and auto-hiding keyboard OSD.
- Rofi-style launcher: indexes Start Menu .lnk shortcuts plus built-in targets (wt.exe, powershell.exe, cmd.exe, notepad.exe, calc.exe, explorer.exe).
- Plasma screen lock (plasma_lock.c): standalone Win32 animated plasma screensaver with a password/PIN unlock overlay (convenience/privacy locking, not OS-grade authentication).
- Wallpaper fallback: native WIC loader for %APPDATA%\Microsoft\Windows\Themes\TranscodedWallpaper when explorer.exe isn't running.
- Clean restore: strips WS_SYSMENU, WS_MINIMIZEBOX, and WS_MAXIMIZEBOX while tiling, disables DWM transition fades on tracked windows (DWMWA_TRANSITIONS_FORBIDDEN), and restores original styles and visibility on exit.

## Requirements

- Windows with MSVC Build Tools (cl.exe and link.exe)
- Windows SDK libraries: user32.lib, gdi32.lib, dwmapi.lib, shell32.lib, advapi32.lib, ole32.lib, windowscodecs.lib

## Compile

Run inside an MSVC Developer Command Prompt (x86 or x64):

cl /O2 /W3 /D_CRT_SECURE_NO_WARNINGS mini_tiler.c /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib dwmapi.lib shell32.lib advapi32.lib ole32.lib windowscodecs.lib
cl /O2 /W3 /D_CRT_SECURE_NO_WARNINGS plasma_lock.c /link /SUBSYSTEM:WINDOWS user32.lib gdi32.lib

Before compiling plasma_lock.c, update UNLOCK_PASSWORD in the source file to your desired PIN or password.

## Run

mini_tiler.exe

- Place plasma_lock.exe in the same folder as mini_tiler.exe (falls back to PATH if not found beside the binary).
- Single-instance guarded via Global\MiniTilerCSingleInstance.
- To exit cleanly and restore window styles/visibility, use Ctrl + Alt + Q or click the X button on the top bar.

## Keybindings & Controls

### Workspaces & Windows

| Keys | Action |
| --- | --- |
| Alt + 1-9, Alt + 0 | Switch to workspace 1-9, 10 |
| Alt + Shift + 1-9, Alt + Shift + 0 | Move active window to workspace 1-9, 10 |
| Ctrl + Left / Ctrl + Right | Cycle previous / next active workspace |
| Ctrl + Alt + T | Adopt visible windows and re-tile current workspace |
| Alt + V | Toggle between dwindle and column layouts |
| Alt + Shift + Q | Close active window (WM_CLOSE) |
| Ctrl + Alt + Q | Quit mini_tiler.exe and restore windows |

### Launcher, Terminal & Lock

| Keys | Action |
| --- | --- |
| Alt + D or Alt + Space | Toggle the rofi-style launcher (Alt + Space is swallowed by the low-level hook) |
| Alt + Enter | Launch Windows Terminal (wt.exe) |
| Ctrl + L | Launch plasma_lock.exe |
| Up / Down / Enter / Esc | Navigate, launch, or dismiss inside the launcher |

### Audio & Bar Mouse Controls

| Input | Action |
| --- | --- |
| Volume Up / Volume Down | Adjust volume by +/-1% and show OSD (auto-hides after 2s) |
| Volume Mute | Toggle mute and show OSD (auto-hides after 2s) |
| Left-click speaker icon | Toggle persistent popup volume slider |
| Right-click speaker icon | Open preset menu (100%, 75%, 50%, 25%, Mute/Unmute) |
| Mouse wheel (speaker or OSD) | Adjust volume by +/-1% |
| Left-click / drag inside OSD | Scrub volume slider; right-click inside OSD to toggle mute |
| Left-click power icon | Open Lock Screen / Shutdown / Reboot / Sign Out menu |

## License

This project is licensed under the MIT License. See the LICENSE file for details.
