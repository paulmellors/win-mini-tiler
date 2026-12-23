#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <wincodec.h>
#include <objbase.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

// Explicitly define Core Audio GUIDs for C (MSVC doesn't emit them from headers)
const CLSID CLSID_MMDeviceEnumerator = {
    0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E }
};
const IID IID_IMMDeviceEnumerator = {
    0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 }
};
const IID IID_IAudioEndpointVolume = {
    0x5CDF2C82, 0x841E, 0x4546, { 0x97, 0x22, 0x0C, 0xF7, 0x40, 0x78, 0x22, 0x9A }
};

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "windowscodecs.lib")
#endif

// --- Config ---
#define BAR_HEIGHT       28
#define GAP              5
#define MAX_WS           10
#define MAX_WINS         64
#define MAX_APPS         512
#define TIMER_CLOCK      1
#define TIMER_STATS      2
#define TIMER_WALLPAPER  3
#define TIMER_RETILE     4
#define TIMER_VOL_OSD    5

// Volume popup dimensions
#define VOL_OSD_W        180
#define VOL_OSD_H        44
#define VOL_SLIDER_PAD_L 12
#define VOL_SLIDER_PAD_R 52

// Colors (COLORREF is 0x00BBGGRR)
#define COL_BAR_BG       RGB(30, 30, 30)
#define COL_BAR_FG       RGB(212, 212, 212)
#define COL_WS_ACTIVE_BG RGB(76, 120, 153)
#define COL_WS_ACTIVE_FG RGB(255, 255, 255)
#define COL_WS_INACT_BG  RGB(51, 51, 51)
#define COL_WS_INACT_FG  RGB(136, 136, 136)
#define COL_WS_OCC_FG    RGB(255, 255, 255)
#define COL_QUIT_BG      RGB(43, 43, 43)
#define COL_QUIT_HOVER   RGB(196, 43, 28)
#define COL_CPU_FG       RGB(181, 206, 168)
#define COL_RAM_FG       RGB(156, 220, 254)
#define COL_WALLPAPER_BG RGB(24, 26, 27)
#define COL_ROFI_BG      RGB(35, 38, 41)
#define COL_ROFI_INPUT   RGB(46, 52, 54)
#define COL_ROFI_SEL     RGB(76, 120, 153)
#define COL_MUTED_RED    RGB(232, 72, 85)
#define COL_SLIDER_BG    RGB(60, 60, 60)

// Hotkey IDs
#define HK_TILE          1
#define HK_QUIT          2
#define HK_TERMINAL      4
#define HK_PREV_WS       5
#define HK_NEXT_WS       6
#define HK_CLOSE_WIN     7
#define HK_LAUNCHER_D    8
#define HK_TOGGLE_LAYOUT 9
#define HK_VOL_UP        10
#define HK_VOL_DOWN      11
#define HK_VOL_MUTE      12
#define HK_SWITCH_BASE   100
#define HK_MOVE_BASE     200

// Power menu IDs
#define IDM_SHUTDOWN     9001
#define IDM_REBOOT       9002
#define IDM_LOGOFF       9004

// Volume menu IDs
#define IDM_VOL_100      9100
#define IDM_VOL_75       9101
#define IDM_VOL_50       9102
#define IDM_VOL_25       9103
#define IDM_VOL_MUTE     9104

// Custom messages
#define WM_OPEN_LAUNCHER (WM_APP + 1)

#ifndef DWMWA_EXTENDED_FRAME_BOUNDS
#define DWMWA_EXTENDED_FRAME_BOUNDS 9
#endif
#ifndef DWMWA_CLOAKED
#define DWMWA_CLOAKED 14
#endif
#ifndef DWMWA_TRANSITIONS_FORBIDDEN
#define DWMWA_TRANSITIONS_FORBIDDEN 3
#endif

// --- Structures ---
typedef struct {
    HWND wins[MAX_WINS];
    int count;
    HWND last_focused;
} Workspace;

typedef struct {
    HWND hwnd;
    LONG_PTR orig_style;
} SavedStyle;

typedef struct {
    WCHAR name[128];
    WCHAR target[MAX_PATH];
    BOOL is_shortcut;
} AppEntry;

// --- Global State ---
static HINSTANCE g_hInst = NULL;
static Workspace g_ws[MAX_WS + 1]; // 1-indexed (1..10)
static SavedStyle g_saved_styles[MAX_WINS * 4];
static int g_saved_style_count = 0;

static int g_current_ws = 1;
static int g_layout_columns = 0;   // 0 = dwindle, 1 = columns

static HWND g_bar_hwnd = NULL;
static HWND g_wp_hwnd = NULL;
static HBITMAP g_wp_bitmap = NULL;
static HWND g_rofi_hwnd = NULL;
static HWND g_rofi_edit = NULL;
static HWND g_rofi_list = NULL;
static WNDPROC g_orig_edit_proc = NULL;
static WNDPROC g_orig_list_proc = NULL;

static HFONT g_font = NULL;
static HFONT g_rofi_font = NULL;
static HBRUSH g_br_rofi_bg = NULL;
static HBRUSH g_br_rofi_input = NULL;

static WCHAR g_active_title[128] = L"";
static WCHAR g_cpu_text[32] = L"CPU  0.0%  |";
static WCHAR g_ram_text[48] = L"RAM --%";
static int g_quit_hovered = 0;
static int g_pwr_hovered = 0;
static int g_vol_hovered = 0;
static BOOL g_wp_visible = FALSE;

// Audio & Volume OSD state
static IAudioEndpointVolume *g_ep_vol = NULL;
static float g_vol_level = 0.5f;
static BOOL g_vol_muted = FALSE;
static HWND g_vol_osd_hwnd = NULL;
static BOOL g_vol_osd_visible = FALSE;
static BOOL g_vol_dragging = FALSE;

// CPU sampling state
static ULONGLONG g_prev_idle = 0, g_prev_kernel = 0, g_prev_user = 0;

// Launcher state
static AppEntry g_apps[MAX_APPS];
static int g_app_count = 0;
static int g_match_idx[12];
static int g_match_count = 0;

// Pending launch detection (for EVENT_OBJECT_SHOW)
static BOOL g_pending_active = FALSE;
static DWORD g_pending_expires = 0;
static HWND g_pending_existing[128];
static int g_pending_existing_count = 0;

// Hooks & mutex
static HHOOK g_kb_hook = NULL;
static BOOL g_alt_space_swallowed = FALSE;
static HWINEVENTHOOK g_hook_fg = NULL;
static HWINEVENTHOOK g_hook_obj = NULL;
static HANDLE g_mutex = NULL;

// --- Helpers ---
static void refresh_bar(void) {
    if (g_bar_hwnd) InvalidateRect(g_bar_hwnd, NULL, FALSE);
}

static void refresh_vol_osd(void) {
    if (g_vol_osd_hwnd && g_vol_osd_visible)
        InvalidateRect(g_vol_osd_hwnd, NULL, FALSE);
}

static int find_workspace_for_hwnd(HWND hwnd) {
    if (!hwnd) return 0;
    for (int w = 1; w <= MAX_WS; w++) {
        for (int i = 0; i < g_ws[w].count; i++) {
            if (g_ws[w].wins[i] == hwnd) return w;
        }
    }
    return 0;
}

static ULONGLONG filetime_to_u64(const FILETIME *ft) {
    return (((ULONGLONG)ft->dwHighDateTime) << 32) | ft->dwLowDateTime;
}

static void update_system_stats(void) {
    FILETIME idle, kernel, user;
    if (GetSystemTimes(&idle, &kernel, &user)) {
        ULONGLONG i = filetime_to_u64(&idle);
        ULONGLONG k = filetime_to_u64(&kernel);
        ULONGLONG u = filetime_to_u64(&user);
        ULONGLONG di = i - g_prev_idle;
        ULONGLONG dk = k - g_prev_kernel;
        ULONGLONG du = u - g_prev_user;
        g_prev_idle = i; g_prev_kernel = k; g_prev_user = u;
        ULONGLONG total = dk + du;
        double cpu = (total > 0) ? ((double)(total - di) * 100.0 / (double)total) : 0.0;
        if (cpu < 0.0) cpu = 0.0;
        if (cpu > 100.0) cpu = 100.0;
        int whole = (int)cpu;
        int frac = (int)((cpu - whole) * 10.0);
        wsprintfW(g_cpu_text, L"CPU %2d.%d%%  |", whole, frac);
    }

    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) {
        double used_gb = (double)(ms.ullTotalPhys - ms.ullAvailPhys) / (1024.0 * 1024.0 * 1024.0);
        double total_gb = (double)ms.ullTotalPhys / (1024.0 * 1024.0 * 1024.0);
        int used_i = (int)used_gb;
        int used_f = (int)((used_gb - used_i) * 10.0);
        int total_i = (int)(total_gb + 0.5);
        wsprintfW(g_ram_text, L"RAM %d.%d/%dG (%lu%%)  |", used_i, used_f, total_i, ms.dwMemoryLoad);
    }
}

// --- Core Audio Volume Control ---
static void init_audio(void) {
    IMMDeviceEnumerator *enumerator = NULL;
    IMMDevice *device = NULL;
    HRESULT hr = CoCreateInstance(
        &CLSID_MMDeviceEnumerator, NULL, CLSCTX_INPROC_SERVER,
        &IID_IMMDeviceEnumerator, (LPVOID *)&enumerator
    );
    if (SUCCEEDED(hr) && enumerator) {
        hr = enumerator->lpVtbl->GetDefaultAudioEndpoint(
            enumerator, eRender, eConsole, &device
        );
        if (SUCCEEDED(hr) && device) {
            device->lpVtbl->Activate(
                device, &IID_IAudioEndpointVolume,
                CLSCTX_INPROC_SERVER, NULL, (LPVOID *)&g_ep_vol
            );
            device->lpVtbl->Release(device);
        }
        enumerator->lpVtbl->Release(enumerator);
    }
    if (g_ep_vol) {
        g_ep_vol->lpVtbl->GetMasterVolumeLevelScalar(g_ep_vol, &g_vol_level);
        g_ep_vol->lpVtbl->GetMute(g_ep_vol, &g_vol_muted);
    }
}

static void sync_volume_state(void) {
    if (!g_ep_vol) return;
    g_ep_vol->lpVtbl->GetMasterVolumeLevelScalar(g_ep_vol, &g_vol_level);
    g_ep_vol->lpVtbl->GetMute(g_ep_vol, &g_vol_muted);
}

static void set_volume_scalar(float level) {
    if (!g_ep_vol) return;
    if (level < 0.0f) level = 0.0f;
    if (level > 1.0f) level = 1.0f;
    g_ep_vol->lpVtbl->SetMasterVolumeLevelScalar(g_ep_vol, level, NULL);
    if (level > 0.0f && g_vol_muted) {
        g_ep_vol->lpVtbl->SetMute(g_ep_vol, FALSE, NULL);
    }
    sync_volume_state();
    refresh_bar();
    refresh_vol_osd();
}

static void adjust_volume(float delta) {
    sync_volume_state();
    int cur_pct = (int)(g_vol_level * 100.0f + 0.5f);
    int step_pct = (int)(delta * 100.0f + (delta >= 0.0f ? 0.5f : -0.5f));
    int next_pct = cur_pct + step_pct;
    if (next_pct < 0) next_pct = 0;
    if (next_pct > 100) next_pct = 100;
    set_volume_scalar((float)next_pct / 100.0f);
}

static void toggle_mute(void) {
    if (!g_ep_vol) return;
    sync_volume_state();
    g_ep_vol->lpVtbl->SetMute(g_ep_vol, !g_vol_muted, NULL);
    sync_volume_state();
    refresh_bar();
    refresh_vol_osd();
}

// --- Popup Volume Slider OSD ---
static void hide_volume_osd(void) {
    if (g_bar_hwnd) KillTimer(g_bar_hwnd, TIMER_VOL_OSD);
    if (g_vol_osd_hwnd && g_vol_osd_visible) {
        ShowWindow(g_vol_osd_hwnd, SW_HIDE);
        g_vol_osd_visible = FALSE;
        g_vol_dragging = FALSE;
    }
}

static void show_volume_osd(BOOL auto_hide) {
    if (!g_vol_osd_hwnd || !g_bar_hwnd) return;
    sync_volume_state();

    RECT brc;
    GetWindowRect(g_bar_hwnd, &brc);
    int px = brc.right - VOL_OSD_W - 36;
    int py = brc.bottom + 4;

    SetWindowPos(
        g_vol_osd_hwnd, HWND_TOPMOST,
        px, py, VOL_OSD_W, VOL_OSD_H,
        SWP_NOACTIVATE | SWP_SHOWWINDOW
    );
    g_vol_osd_visible = TRUE;
    InvalidateRect(g_vol_osd_hwnd, NULL, FALSE);

    if (auto_hide) {
        SetTimer(g_bar_hwnd, TIMER_VOL_OSD, 2000, NULL);
    } else {
        KillTimer(g_bar_hwnd, TIMER_VOL_OSD);
    }
}

static void toggle_volume_osd(void) {
    if (g_vol_osd_visible) {
        hide_volume_osd();
    } else {
        show_volume_osd(FALSE);
    }
}

static void set_volume_from_x(int x) {
    int left = VOL_SLIDER_PAD_L;
    int right = VOL_OSD_W - VOL_SLIDER_PAD_R;
    int width = right - left;
    if (width <= 0) return;
    float frac = (float)(x - left) / (float)width;
    int pct = (int)(frac * 100.0f + 0.5f);
    if (pct < 0) pct = 0;
    if (pct > 100) pct = 100;
    set_volume_scalar((float)pct / 100.0f);
}

static void paint_vol_osd(HWND hwnd, HDC hdc) {
    (void)hwnd;
    RECT rc;
    GetClientRect(g_vol_osd_hwnd, &rc);

    HBRUSH bg = CreateSolidBrush(COL_ROFI_BG);
    FillRect(hdc, &rc, bg);
    DeleteObject(bg);

    int track_l = VOL_SLIDER_PAD_L;
    int track_r = rc.right - VOL_SLIDER_PAD_R;
    int track_cy = rc.bottom / 2;
    int track_h = 8;

    RECT track_rc = { track_l, track_cy - track_h / 2, track_r, track_cy + track_h / 2 };
    HBRUSH tb = CreateSolidBrush(COL_SLIDER_BG);
    FillRect(hdc, &track_rc, tb);
    DeleteObject(tb);

    int fill_w = (int)((track_r - track_l) * g_vol_level);
    if (fill_w > 0) {
        RECT fill_rc = { track_l, track_rc.top, track_l + fill_w, track_rc.bottom };
        HBRUSH fb = CreateSolidBrush(g_vol_muted ? COL_MUTED_RED : COL_WS_ACTIVE_BG);
        FillRect(hdc, &fill_rc, fb);
        DeleteObject(fb);
    }

    int thumb_x = track_l + fill_w;
    RECT thumb_rc = { thumb_x - 3, track_cy - 8, thumb_x + 3, track_cy + 8 };
    HBRUSH thb = CreateSolidBrush(RGB(255, 255, 255));
    FillRect(hdc, &thumb_rc, thb);
    DeleteObject(thb);

    SelectObject(hdc, g_font);
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, g_vol_muted ? COL_MUTED_RED : COL_BAR_FG);
    WCHAR lbl[16];
    if (g_vol_muted) {
        wcscpy(lbl, L"MUTE");
    } else {
        wsprintfW(lbl, L"%d%%", (int)(g_vol_level * 100.0f + 0.5f));
    }
    RECT text_rc = { track_r + 6, 0, rc.right - 6, rc.bottom };
    DrawTextW(hdc, lbl, -1, &text_rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static LRESULT CALLBACK vol_osd_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);

            HDC mem_dc = CreateCompatibleDC(hdc);
            HBITMAP mem_bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
            HGDIOBJ old_bmp = SelectObject(mem_dc, mem_bmp);

            paint_vol_osd(hwnd, mem_dc);
            BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem_dc, 0, 0, SRCCOPY);

            SelectObject(mem_dc, old_bmp);
            DeleteObject(mem_bmp);
            DeleteDC(mem_dc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_LBUTTONDOWN: {
            KillTimer(g_bar_hwnd, TIMER_VOL_OSD);
            g_vol_dragging = TRUE;
            SetCapture(hwnd);
            set_volume_from_x((short)LOWORD(lp));
            return 0;
        }
        case WM_MOUSEMOVE: {
            if (g_vol_dragging) {
                set_volume_from_x((short)LOWORD(lp));
            }
            return 0;
        }
        case WM_LBUTTONUP: {
            if (g_vol_dragging) {
                g_vol_dragging = FALSE;
                ReleaseCapture();
            }
            return 0;
        }
        case WM_RBUTTONDOWN: {
            KillTimer(g_bar_hwnd, TIMER_VOL_OSD);
            toggle_mute();
            return 0;
        }
        case WM_MOUSEWHEEL: {
            int delta = GET_WHEEL_DELTA_WPARAM(wp);
            adjust_volume(delta > 0 ? 0.01f : -0.01f);
            show_volume_osd(TRUE);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void show_volume_menu(HWND hwnd) {
    hide_volume_osd();
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, IDM_VOL_100,  L"100%");
    AppendMenuW(menu, MF_STRING, IDM_VOL_75,   L"75%");
    AppendMenuW(menu, MF_STRING, IDM_VOL_50,   L"50%");
    AppendMenuW(menu, MF_STRING, IDM_VOL_25,   L"25%");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, IDM_VOL_MUTE, g_vol_muted ? L"Unmute" : L"Mute");

    RECT rc;
    GetWindowRect(hwnd, &rc);
    SetForegroundWindow(hwnd);
    UINT cmd = (UINT)TrackPopupMenu(
        menu,
        TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTALIGN | TPM_TOPALIGN,
        rc.right - 72, rc.bottom,
        0, hwnd, NULL
    );
    DestroyMenu(menu);

    if (cmd == IDM_VOL_100)       set_volume_scalar(1.00f);
    else if (cmd == IDM_VOL_75)   set_volume_scalar(0.75f);
    else if (cmd == IDM_VOL_50)   set_volume_scalar(0.50f);
    else if (cmd == IDM_VOL_25)   set_volume_scalar(0.25f);
    else if (cmd == IDM_VOL_MUTE) toggle_mute();
}

static void draw_volume_icon(HDC hdc, const RECT *vr, COLORREF color) {
    int cx = (vr->left + vr->right) / 2 - 2;
    int cy = (vr->top + vr->bottom) / 2;

    HPEN pen = CreatePen(PS_SOLID, 1, color);
    HBRUSH brush = CreateSolidBrush(color);
    HGDIOBJ old_pen = SelectObject(hdc, pen);
    HGDIOBJ old_brush = SelectObject(hdc, brush);

    POINT cone[6] = {
        { cx - 6, cy - 3 },
        { cx - 3, cy - 3 },
        { cx + 1, cy - 6 },
        { cx + 1, cy + 6 },
        { cx - 3, cy + 3 },
        { cx - 6, cy + 3 }
    };
    Polygon(hdc, cone, 6);

    SelectObject(hdc, old_brush);
    DeleteObject(brush);

    if (g_vol_muted || g_vol_level <= 0.01f) {
        HPEN rpen = CreatePen(PS_SOLID, 2, COL_MUTED_RED);
        SelectObject(hdc, rpen);
        MoveToEx(hdc, cx + 4, cy - 3, NULL);
        LineTo(hdc, cx + 9, cy + 3);
        MoveToEx(hdc, cx + 9, cy - 3, NULL);
        LineTo(hdc, cx + 4, cy + 3);
        SelectObject(hdc, pen);
        DeleteObject(rpen);
    } else {
        if (g_vol_level >= 0.15f) {
            Arc(hdc, cx + 1, cy - 4, cx + 6, cy + 4,
                cx + 4, cy + 4, cx + 4, cy - 4);
        }
        if (g_vol_level >= 0.55f) {
            Arc(hdc, cx + 2, cy - 7, cx + 10, cy + 7,
                cx + 7, cy + 7, cx + 7, cy - 7);
        }
    }

    SelectObject(hdc, old_pen);
    DeleteObject(pen);
}

static BOOL is_explorer_running(void) {
    HWND tray = FindWindowW(L"Shell_TrayWnd", NULL);
    return (tray && IsWindow(tray));
}

static RECT get_work_area(void) {
    POINT pt = { 0, 0 };
    HMONITOR hmon = MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi;
    mi.cbSize = sizeof(mi);
    GetMonitorInfoW(hmon, &mi);
    return is_explorer_running() ? mi.rcWork : mi.rcMonitor;
}

static void set_dwm_transitions_disabled(HWND hwnd, BOOL disabled) {
    if (!hwnd || !IsWindow(hwnd)) return;
    BOOL val = disabled ? TRUE : FALSE;
    DwmSetWindowAttribute(hwnd, DWMWA_TRANSITIONS_FORBIDDEN, &val, sizeof(val));
}

static void strip_window_buttons(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd)) return;
    LONG_PTR style = GetWindowLongPtrW(hwnd, GWL_STYLE);

    BOOL found = FALSE;
    for (int i = 0; i < g_saved_style_count; i++) {
        if (g_saved_styles[i].hwnd == hwnd) { found = TRUE; break; }
    }
    if (!found && g_saved_style_count < (MAX_WINS * 4)) {
        g_saved_styles[g_saved_style_count].hwnd = hwnd;
        g_saved_styles[g_saved_style_count].orig_style = style;
        g_saved_style_count++;
    }

    LONG_PTR new_style = style & ~(WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
    if (new_style != style) {
        SetWindowLongPtrW(hwnd, GWL_STYLE, new_style);
        SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }
}

static void restore_window_buttons(void) {
    for (int i = 0; i < g_saved_style_count; i++) {
        HWND h = g_saved_styles[i].hwnd;
        if (IsWindow(h)) {
            SetWindowLongPtrW(h, GWL_STYLE, g_saved_styles[i].orig_style);
            SetWindowPos(h, NULL, 0, 0, 0, 0,
                SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }
    }
    g_saved_style_count = 0;
}

static BOOL is_ignored_window(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd) || !IsWindowVisible(hwnd) || IsIconic(hwnd))
        return TRUE;
    if (hwnd == g_bar_hwnd || hwnd == g_wp_hwnd || hwnd == g_rofi_hwnd || hwnd == g_vol_osd_hwnd)
        return TRUE;

    DWORD cloaked = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked != 0)
        return TRUE;

    WCHAR title[128];
    if (GetWindowTextW(hwnd, title, 128) == 0)
        return TRUE;

    if (wcscmp(title, L"MiniTilerBar") == 0 ||
        wcscmp(title, L"MiniTilerLauncher") == 0 ||
        wcscmp(title, L"MiniTilerWallpaper") == 0 ||
        wcscmp(title, L"MiniTilerVolOSD") == 0 ||
        wcscmp(title, L"Program Manager") == 0 ||
        wcscmp(title, L"Windows Input Experience") == 0 ||
        wcscmp(title, L"Microsoft Text Input Application") == 0 ||
        (wcscmp(title, L"Settings") == 0 && (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_NOREDIRECTIONBITMAP))) {
        return TRUE;
    }

    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if ((ex & WS_EX_TOOLWINDOW) || (ex & WS_EX_NOACTIVATE))
        return TRUE;

    RECT r;
    GetWindowRect(hwnd, &r);
    if ((r.right - r.left) < 50 || (r.bottom - r.top) < 50)
        return TRUE;

    return FALSE;
}

static void place_window_with_insets(HWND hwnd, int vx, int vy, int vw, int vh) {
    if (!IsWindow(hwnd)) return;
    ShowWindow(hwnd, SW_RESTORE);

    RECT wr, er;
    GetWindowRect(hwnd, &wr);
    int il = 0, it = 0, ir = 0, ib = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &er, sizeof(er)))) {
        il = er.left - wr.left;
        it = er.top - wr.top;
        ir = wr.right - er.right;
        ib = wr.bottom - er.bottom;
    }

    SetWindowPos(
        hwnd, HWND_TOP,
        vx - il, vy - it,
        vw + il + ir, vh + it + ib,
        SWP_NOZORDER | SWP_SHOWWINDOW
    );
}

static void focus_window(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd)) return;
    HWND fg = GetForegroundWindow();
    DWORD cur_tid = GetCurrentThreadId();
    DWORD fg_tid = fg ? GetWindowThreadProcessId(fg, NULL) : 0;
    BOOL attached = FALSE;
    if (fg_tid && fg_tid != cur_tid)
        attached = AttachThreadInput(cur_tid, fg_tid, TRUE);

    ShowWindow(hwnd, SW_RESTORE);
    BringWindowToTop(hwnd);
    SetForegroundWindow(hwnd);

    if (attached)
        AttachThreadInput(cur_tid, fg_tid, FALSE);
}

static void cleanup_dead_windows(void) {
    for (int w = 1; w <= MAX_WS; w++) {
        int dst = 0;
        for (int i = 0; i < g_ws[w].count; i++) {
            if (IsWindow(g_ws[w].wins[i]))
                g_ws[w].wins[dst++] = g_ws[w].wins[i];
        }
        g_ws[w].count = dst;
        if (g_ws[w].last_focused &&
            (!IsWindow(g_ws[w].last_focused) || find_workspace_for_hwnd(g_ws[w].last_focused) != w)) {
            g_ws[w].last_focused = (g_ws[w].count > 0) ? g_ws[w].wins[g_ws[w].count - 1] : NULL;
        }
    }
}

static BOOL is_tracked(HWND hwnd) {
    return find_workspace_for_hwnd(hwnd) != 0;
}

static void add_window_to_ws(int ws_id, HWND hwnd) {
    if (ws_id < 1 || ws_id > MAX_WS || is_tracked(hwnd)) return;
    if (g_ws[ws_id].count < MAX_WINS) {
        g_ws[ws_id].wins[g_ws[ws_id].count++] = hwnd;
        g_ws[ws_id].last_focused = hwnd;
        set_dwm_transitions_disabled(hwnd, TRUE);
        strip_window_buttons(hwnd);
    }
}

static void tile_workspace(int ws_id) {
    cleanup_dead_windows();
    Workspace *ws = &g_ws[ws_id];
    int n = ws->count;
    if (n == 0) return;

    RECT wa = get_work_area();
    int ax = wa.left + GAP;
    int ay = wa.top + BAR_HEIGHT + GAP;
    int aw = (wa.right - wa.left) - (GAP * 2);
    int ah = (wa.bottom - wa.top - BAR_HEIGHT) - (GAP * 2);

    if (n == 1) {
        place_window_with_insets(ws->wins[0], ax, ay, aw, ah);
        return;
    }

    if (g_layout_columns) {
        int col_w = (aw - GAP * (n - 1)) / n;
        for (int i = 0; i < n; i++) {
            int vx = ax + i * (col_w + GAP);
            int vw = (i < n - 1) ? col_w : (ax + aw) - vx;
            place_window_with_insets(ws->wins[i], vx, ay, vw, ah);
        }
        return;
    }

    // i3-style Dwindle alternating split
    int rx = ax, ry = ay, rw = aw, rh = ah;
    for (int i = 0; i < n; i++) {
        if (i == n - 1) {
            place_window_with_insets(ws->wins[i], rx, ry, rw, rh);
            break;
        }
        if (i % 2 == 0) {
            int w1 = (rw - GAP) / 2;
            place_window_with_insets(ws->wins[i], rx, ry, w1, rh);
            rx += w1 + GAP;
            rw -= w1 + GAP;
        } else {
            int h1 = (rh - GAP) / 2;
            place_window_with_insets(ws->wins[i], rx, ry, rw, h1);
            ry += h1 + GAP;
            rh -= h1 + GAP;
        }
    }
}

static BOOL CALLBACK enum_adopt_cb(HWND hwnd, LPARAM lp) {
    (void)lp;
    if (!is_ignored_window(hwnd))
        add_window_to_ws(g_current_ws, hwnd);
    return TRUE;
}

static void adopt_and_tile(void) {
    EnumWindows(enum_adopt_cb, 0);
    tile_workspace(g_current_ws);
    refresh_bar();
}

static BOOL CALLBACK enum_snapshot_cb(HWND hwnd, LPARAM lp) {
    (void)lp;
    if (!is_ignored_window(hwnd) && g_pending_existing_count < 128)
        g_pending_existing[g_pending_existing_count++] = hwnd;
    return TRUE;
}

static void switch_workspace(int target_ws) {
    if (target_ws < 1 || target_ws > MAX_WS || target_ws == g_current_ws) return;

    HWND fg = GetForegroundWindow();
    if (find_workspace_for_hwnd(fg) == g_current_ws)
        g_ws[g_current_ws].last_focused = fg;

    for (int i = 0; i < g_ws[g_current_ws].count; i++) {
        HWND h = g_ws[g_current_ws].wins[i];
        if (IsWindow(h)) ShowWindow(h, SW_HIDE);
    }

    g_current_ws = target_ws;
    cleanup_dead_windows();

    for (int i = 0; i < g_ws[g_current_ws].count; i++) {
        HWND h = g_ws[g_current_ws].wins[i];
        if (IsWindow(h)) ShowWindow(h, SW_SHOW);
    }

    tile_workspace(g_current_ws);

    Workspace *cur = &g_ws[g_current_ws];
    if (cur->count > 0) {
        HWND target = cur->last_focused;
        if (find_workspace_for_hwnd(target) != g_current_ws)
            target = cur->wins[cur->count - 1];
        cur->last_focused = target;
        focus_window(target);
    } else {
        cur->last_focused = NULL;
    }

    refresh_bar();
}

static void cycle_workspace(int dir) {
    cleanup_dead_windows();
    int open_ws[MAX_WS], open_count = 0;
    for (int w = 1; w <= MAX_WS; w++) {
        if (w == 1 || w == g_current_ws || g_ws[w].count > 0)
            open_ws[open_count++] = w;
    }
    if (open_count <= 1) return;

    int cur_idx = 0;
    for (int i = 0; i < open_count; i++) {
        if (open_ws[i] == g_current_ws) { cur_idx = i; break; }
    }
    int next_idx = (cur_idx + dir + open_count) % open_count;
    switch_workspace(open_ws[next_idx]);
}

static void move_active_to_ws(int target_ws) {
    if (target_ws < 1 || target_ws > MAX_WS || target_ws == g_current_ws) return;
    HWND hwnd = GetForegroundWindow();
    if (!hwnd || is_ignored_window(hwnd)) return;

    for (int w = 1; w <= MAX_WS; w++) {
        for (int i = 0; i < g_ws[w].count; i++) {
            if (g_ws[w].wins[i] == hwnd) {
                for (int j = i; j < g_ws[w].count - 1; j++)
                    g_ws[w].wins[j] = g_ws[w].wins[j + 1];
                g_ws[w].count--;
                if (g_ws[w].last_focused == hwnd) {
                    g_ws[w].last_focused = (g_ws[w].count > 0) ? g_ws[w].wins[g_ws[w].count - 1] : NULL;
                }
                break;
            }
        }
    }

    add_window_to_ws(target_ws, hwnd);
    ShowWindow(hwnd, SW_HIDE);
    tile_workspace(g_current_ws);
    if (g_ws[g_current_ws].last_focused)
        focus_window(g_ws[g_current_ws].last_focused);
    refresh_bar();
}

static void restore_all_windows(void) {
    restore_window_buttons();
    for (int w = 1; w <= MAX_WS; w++) {
        for (int i = 0; i < g_ws[w].count; i++) {
            HWND h = g_ws[w].wins[i];
            if (IsWindow(h)) {
                set_dwm_transitions_disabled(h, FALSE);
                ShowWindow(h, SW_SHOW);
            }
        }
    }
}

// --- Power Menu (Shutdown / Reboot / Sign Out) ---
static void do_power_action(UINT cmd) {
    if (cmd == IDM_LOGOFF) {
        ExitWindowsEx(EWX_LOGOFF, 0);
        return;
    }

    HANDLE token;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token)) {
        TOKEN_PRIVILEGES tkp;
        LookupPrivilegeValueW(NULL, SE_SHUTDOWN_NAME, &tkp.Privileges[0].Luid);
        tkp.PrivilegeCount = 1;
        tkp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        AdjustTokenPrivileges(token, FALSE, &tkp, 0, NULL, 0);
        CloseHandle(token);
    }

    if (cmd == IDM_SHUTDOWN) {
        ExitWindowsEx(EWX_SHUTDOWN | EWX_POWEROFF | EWX_FORCEIFHUNG,
            SHTDN_REASON_MAJOR_OTHER);
    } else if (cmd == IDM_REBOOT) {
        ExitWindowsEx(EWX_REBOOT | EWX_FORCEIFHUNG,
            SHTDN_REASON_MAJOR_OTHER);
    }
}

static void show_power_menu(HWND hwnd) {
    hide_volume_osd();
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, IDM_SHUTDOWN, L"Shutdown");
    AppendMenuW(menu, MF_STRING, IDM_REBOOT,   L"Reboot");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, IDM_LOGOFF,   L"Sign Out");

    RECT rc;
    GetWindowRect(hwnd, &rc);
    SetForegroundWindow(hwnd);
    UINT cmd = (UINT)TrackPopupMenu(
        menu,
        TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTALIGN | TPM_TOPALIGN,
        rc.right - 36, rc.bottom,
        0, hwnd, NULL
    );
    DestroyMenu(menu);

    if (cmd != 0) do_power_action(cmd);
}

static void draw_power_icon(HDC hdc, const RECT *pr, COLORREF color) {
    int cx = (pr->left + pr->right) / 2;
    int cy = (pr->top + pr->bottom) / 2 + 1;
    int r = 6;

    HPEN pen = CreatePen(PS_SOLID, 2, color);
    HGDIOBJ old_pen = SelectObject(hdc, pen);

    Arc(hdc, cx - r, cy - r, cx + r + 1, cy + r + 1,
        cx - 3, cy - r,
        cx + 3, cy - r);

    MoveToEx(hdc, cx, cy - r - 2, NULL);
    LineTo(hdc, cx, cy);

    SelectObject(hdc, old_pen);
    DeleteObject(pen);
}

// --- Native WIC Wallpaper Loader ---
static HBITMAP load_wallpaper_wic(int target_w, int target_h) {
    WCHAR path[MAX_PATH];
    if (!ExpandEnvironmentStringsW(
            L"%APPDATA%\\Microsoft\\Windows\\Themes\\TranscodedWallpaper",
            path, MAX_PATH)) {
        return NULL;
    }
    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES)
        return NULL;

    IWICImagingFactory *factory = NULL;
    IWICBitmapDecoder *decoder = NULL;
    IWICBitmapFrameDecode *frame = NULL;
    IWICBitmapScaler *scaler = NULL;
    IWICFormatConverter *converter = NULL;
    HBITMAP hbmp = NULL;

    HRESULT hr = CoCreateInstance(
        &CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER,
        &IID_IWICImagingFactory, (LPVOID *)&factory
    );
    if (FAILED(hr) || !factory) return NULL;

    hr = factory->lpVtbl->CreateDecoderFromFilename(
        factory, path, NULL, GENERIC_READ,
        WICDecodeMetadataCacheOnDemand, &decoder
    );
    if (SUCCEEDED(hr) && decoder)
        hr = decoder->lpVtbl->GetFrame(decoder, 0, &frame);

    if (SUCCEEDED(hr) && frame) {
        hr = factory->lpVtbl->CreateBitmapScaler(factory, &scaler);
        if (SUCCEEDED(hr) && scaler) {
            hr = scaler->lpVtbl->Initialize(
                scaler, (IWICBitmapSource *)frame,
                (UINT)target_w, (UINT)target_h,
                WICBitmapInterpolationModeFant
            );
        }
    }
    if (SUCCEEDED(hr) && scaler) {
        hr = factory->lpVtbl->CreateFormatConverter(factory, &converter);
        if (SUCCEEDED(hr) && converter) {
            hr = converter->lpVtbl->Initialize(
                converter, (IWICBitmapSource *)scaler,
                &GUID_WICPixelFormat32bppBGRA,
                WICBitmapDitherTypeNone, NULL, 0.0,
                WICBitmapPaletteTypeCustom
            );
        }
    }
    if (SUCCEEDED(hr) && converter) {
        BITMAPINFO bmi = { 0 };
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = target_w;
        bmi.bmiHeader.biHeight = -target_h;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;

        void *bits = NULL;
        HDC hdc = GetDC(NULL);
        hbmp = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
        ReleaseDC(NULL, hdc);

        if (hbmp && bits) {
            UINT stride = (UINT)(target_w * 4);
            UINT buf_size = stride * (UINT)target_h;
            if (FAILED(converter->lpVtbl->CopyPixels(
                    converter, NULL, stride, buf_size, (BYTE *)bits))) {
                DeleteObject(hbmp);
                hbmp = NULL;
            }
        }
    }

    if (converter) converter->lpVtbl->Release(converter);
    if (scaler) scaler->lpVtbl->Release(scaler);
    if (frame) frame->lpVtbl->Release(frame);
    if (decoder) decoder->lpVtbl->Release(decoder);
    if (factory) factory->lpVtbl->Release(factory);
    return hbmp;
}

static void sync_wallpaper_visibility(void) {
    if (!g_wp_hwnd) return;
    BOOL need = !is_explorer_running();
    if (need && !g_wp_visible) {
        ShowWindow(g_wp_hwnd, SW_SHOWNOACTIVATE);
        SetWindowPos(g_wp_hwnd, HWND_BOTTOM, 0, 0, 0, 0,
            SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE);
        g_wp_visible = TRUE;
    } else if (!need && g_wp_visible) {
        ShowWindow(g_wp_hwnd, SW_HIDE);
        g_wp_visible = FALSE;
    }
}

static LRESULT CALLBACK wp_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hwnd, &ps);
        RECT rc;
        GetClientRect(hwnd, &rc);
        if (g_wp_bitmap) {
            HDC mem_dc = CreateCompatibleDC(hdc);
            HGDIOBJ old = SelectObject(mem_dc, g_wp_bitmap);
            BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem_dc, 0, 0, SRCCOPY);
            SelectObject(mem_dc, old);
            DeleteDC(mem_dc);
        } else {
            HBRUSH b = CreateSolidBrush(COL_WALLPAPER_BG);
            FillRect(hdc, &rc, b);
            DeleteObject(b);
        }
        EndPaint(hwnd, &ps);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// --- Start Menu App Indexing & Launching ---
static void add_app(const WCHAR *name, const WCHAR *target, BOOL is_shortcut) {
    if (g_app_count >= MAX_APPS) return;
    for (int i = 0; i < g_app_count; i++) {
        if (_wcsicmp(g_apps[i].name, name) == 0) return;
    }
    wcsncpy(g_apps[g_app_count].name, name, 127);
    g_apps[g_app_count].name[127] = L'\0';
    wcsncpy(g_apps[g_app_count].target, target, MAX_PATH - 1);
    g_apps[g_app_count].target[MAX_PATH - 1] = L'\0';
    g_apps[g_app_count].is_shortcut = is_shortcut;
    g_app_count++;
}

static void scan_dir_for_lnk(const WCHAR *dir) {
    WCHAR pattern[MAX_PATH];
    wsprintfW(pattern, L"%s\\*", dir);

    WIN32_FIND_DATAW fd;
    HANDLE hFind = FindFirstFileW(pattern, &fd);
    if (hFind == INVALID_HANDLE_VALUE) return;

    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0)
            continue;
        WCHAR full[MAX_PATH];
        wsprintfW(full, L"%s\\%s", dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            scan_dir_for_lnk(full);
        } else {
            size_t len = wcslen(fd.cFileName);
            if (len > 4 && _wcsicmp(fd.cFileName + len - 4, L".lnk") == 0) {
                WCHAR name[128];
                wcsncpy(name, fd.cFileName, len - 4 < 127 ? len - 4 : 127);
                name[len - 4 < 127 ? len - 4 : 127] = L'\0';
                WCHAR lower[128];
                wcscpy(lower, name);
                _wcslwr(lower);
                if (!wcsstr(lower, L"uninstall"))
                    add_app(name, full, TRUE);
            }
        }
    } while (FindNextFileW(hFind, &fd) && g_app_count < MAX_APPS);

    FindClose(hFind);
}

static void index_apps(void) {
    g_app_count = 0;
    add_app(L"Terminal",             L"wt.exe",         FALSE);
    add_app(L"PowerShell",           L"powershell.exe", FALSE);
    add_app(L"Command Prompt (cmd)", L"cmd.exe",        FALSE);
    add_app(L"Notepad",              L"notepad.exe",    FALSE);
    add_app(L"Calculator",           L"calc.exe",       FALSE);
    add_app(L"File Explorer",        L"explorer.exe",   FALSE);

    WCHAR path[MAX_PATH];
    if (ExpandEnvironmentStringsW(L"%PROGRAMDATA%\\Microsoft\\Windows\\Start Menu\\Programs", path, MAX_PATH))
        scan_dir_for_lnk(path);
    if (ExpandEnvironmentStringsW(L"%APPDATA%\\Microsoft\\Windows\\Start Menu\\Programs", path, MAX_PATH))
        scan_dir_for_lnk(path);
}

static void launch_target(const WCHAR *target) {
    g_pending_existing_count = 0;
    EnumWindows(enum_snapshot_cb, 0);
    g_pending_expires = GetTickCount() + 6000;
    g_pending_active = TRUE;
    ShellExecuteW(NULL, L"open", target, NULL, NULL, SW_SHOWNORMAL);
}

// --- Native Rofi-Style Launcher Popup ---
static void close_launcher(void) {
    if (g_rofi_hwnd && IsWindow(g_rofi_hwnd)) {
        DestroyWindow(g_rofi_hwnd);
        g_rofi_hwnd = NULL;
        g_rofi_edit = NULL;
        g_rofi_list = NULL;
    }
}

static void update_launcher_results(void) {
    if (!g_rofi_edit || !g_rofi_list) return;
    WCHAR q[128];
    GetWindowTextW(g_rofi_edit, q, 128);
    _wcslwr(q);

    SendMessageW(g_rofi_list, LB_RESETCONTENT, 0, 0);
    g_match_count = 0;

    for (int i = 0; i < g_app_count && g_match_count < 12; i++) {
        WCHAR lower[128];
        wcscpy(lower, g_apps[i].name);
        _wcslwr(lower);
        if (q[0] == L'\0' || wcsncmp(lower, q, wcslen(q)) == 0)
            g_match_idx[g_match_count++] = i;
    }
    if (q[0] != L'\0') {
        for (int i = 0; i < g_app_count && g_match_count < 12; i++) {
            WCHAR lower[128];
            wcscpy(lower, g_apps[i].name);
            _wcslwr(lower);
            if (wcsstr(lower, q) && wcsncmp(lower, q, wcslen(q)) != 0)
                g_match_idx[g_match_count++] = i;
        }
    }

    for (int i = 0; i < g_match_count; i++) {
        WCHAR line[140];
        AppEntry *a = &g_apps[g_match_idx[i]];
        wsprintfW(line, L"%s%s", a->is_shortcut ? L"  " : L"* ", a->name);
        SendMessageW(g_rofi_list, LB_ADDSTRING, 0, (LPARAM)line);
    }
    if (g_match_count > 0)
        SendMessageW(g_rofi_list, LB_SETCURSEL, 0, 0);
}

static void submit_launcher(void) {
    if (!g_rofi_edit || !g_rofi_list) return;
    int sel = (int)SendMessageW(g_rofi_list, LB_GETCURSEL, 0, 0);
    WCHAR raw[128];
    GetWindowTextW(g_rofi_edit, raw, 128);

    WCHAR target[MAX_PATH] = L"";
    if (sel != LB_ERR && sel < g_match_count)
        wcscpy(target, g_apps[g_match_idx[sel]].target);
    else if (raw[0] != L'\0')
        wcscpy(target, raw);

    close_launcher();
    if (target[0] != L'\0') launch_target(target);
}

static LRESULT CALLBACK edit_sub_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_KEYDOWN) {
        if (wp == VK_ESCAPE) { close_launcher(); return 0; }
        if (wp == VK_RETURN) { submit_launcher(); return 0; }
        if (wp == VK_DOWN || wp == VK_UP) {
            int cur = (int)SendMessageW(g_rofi_list, LB_GETCURSEL, 0, 0);
            int next = (wp == VK_DOWN) ? cur + 1 : cur - 1;
            if (next < 0) next = 0;
            if (next >= g_match_count) next = g_match_count - 1;
            if (g_match_count > 0) SendMessageW(g_rofi_list, LB_SETCURSEL, next, 0);
            return 0;
        }
    }
    return CallWindowProcW(g_orig_edit_proc, hwnd, msg, wp, lp);
}

static LRESULT CALLBACK list_sub_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_KEYDOWN) {
        if (wp == VK_ESCAPE) { close_launcher(); return 0; }
        if (wp == VK_RETURN) { submit_launcher(); return 0; }
    }
    return CallWindowProcW(g_orig_list_proc, hwnd, msg, wp, lp);
}

static LRESULT CALLBACK rofi_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND:
            if (LOWORD(wp) == 101 && HIWORD(wp) == EN_CHANGE)
                update_launcher_results();
            else if (LOWORD(wp) == 102 && HIWORD(wp) == LBN_DBLCLK)
                submit_launcher();
            return 0;
        case WM_CTLCOLOREDIT: {
            HDC hdc = (HDC)wp;
            SetTextColor(hdc, RGB(255, 255, 255));
            SetBkColor(hdc, COL_ROFI_INPUT);
            return (LRESULT)g_br_rofi_input;
        }
        case WM_CTLCOLORLISTBOX: {
            HDC hdc = (HDC)wp;
            SetTextColor(hdc, COL_BAR_FG);
            SetBkColor(hdc, COL_ROFI_BG);
            return (LRESULT)g_br_rofi_bg;
        }
        case WM_DESTROY:
            g_rofi_hwnd = NULL;
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void toggle_launcher(void) {
    hide_volume_osd();
    if (g_rofi_hwnd && IsWindow(g_rofi_hwnd)) {
        close_launcher();
        return;
    }

    RECT wa = get_work_area();
    int pw = 560, ph = 340;
    int px = wa.left + ((wa.right - wa.left) - pw) / 2;
    int py = wa.top + ((wa.bottom - wa.top) - ph) / 3;

    g_rofi_hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        L"MiniTilerRofiClass", L"MiniTilerLauncher",
        WS_POPUP | WS_BORDER | WS_VISIBLE,
        px, py, pw, ph,
        NULL, NULL, g_hInst, NULL
    );

    g_rofi_edit = CreateWindowExW(
        0, L"EDIT", L"",
        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        10, 10, pw - 20, 26,
        g_rofi_hwnd, (HMENU)101, g_hInst, NULL
    );
    SendMessageW(g_rofi_edit, WM_SETFONT, (WPARAM)g_rofi_font, TRUE);
    g_orig_edit_proc = (WNDPROC)SetWindowLongPtrW(g_rofi_edit, GWLP_WNDPROC, (LONG_PTR)edit_sub_proc);

    g_rofi_list = CreateWindowExW(
        0, L"LISTBOX", L"",
        WS_CHILD | WS_VISIBLE | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
        10, 44, pw - 20, ph - 54,
        g_rofi_hwnd, (HMENU)102, g_hInst, NULL
    );
    SendMessageW(g_rofi_list, WM_SETFONT, (WPARAM)g_rofi_font, TRUE);
    g_orig_list_proc = (WNDPROC)SetWindowLongPtrW(g_rofi_list, GWLP_WNDPROC, (LONG_PTR)list_sub_proc);

    update_launcher_results();
    focus_window(g_rofi_hwnd);
    SetFocus(g_rofi_edit);
}

// --- Low-Level Keyboard Hook (Alt+Space swallowed + Media pass-through) ---
static LRESULT CALLBACK kb_hook_proc(int nCode, WPARAM wp, LPARAM lp) {
    if (nCode >= 0) {
        KBDLLHOOKSTRUCT *kb = (KBDLLHOOKSTRUCT *)lp;
        if (kb->vkCode == VK_SPACE) {
            BOOL alt_down = (kb->flags & LLKHF_ALTDOWN) != 0 || (GetAsyncKeyState(VK_MENU) & 0x8000) != 0;
            if ((wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN) && alt_down) {
                g_alt_space_swallowed = TRUE;
                PostMessageW(g_bar_hwnd, WM_OPEN_LAUNCHER, 0, 0);
                return 1;
            }
            if ((wp == WM_KEYUP || wp == WM_SYSKEYUP) && (g_alt_space_swallowed || alt_down)) {
                g_alt_space_swallowed = FALSE;
                return 1;
            }
        }
    }
    return CallNextHookEx(g_kb_hook, nCode, wp, lp);
}

// --- WinEvent Hooks ---
static void CALLBACK win_event_cb(
    HWINEVENTHOOK hook, DWORD event, HWND hwnd,
    LONG idObject, LONG idChild, DWORD dwEventThread, DWORD dwmsEventTime
) {
    (void)hook; (void)idChild; (void)dwEventThread; (void)dwmsEventTime;
    if (idObject != OBJID_WINDOW) return;

    if (event == EVENT_SYSTEM_FOREGROUND) {
        if (hwnd && hwnd != g_bar_hwnd && hwnd != g_wp_hwnd && hwnd != g_rofi_hwnd &&
            hwnd != g_vol_osd_hwnd && IsWindow(hwnd)) {
            int ws_id = find_workspace_for_hwnd(hwnd);
            if (ws_id > 0) g_ws[ws_id].last_focused = hwnd;
            GetWindowTextW(hwnd, g_active_title, 128);
            refresh_bar();
        }
    } else if (event == EVENT_OBJECT_DESTROY) {
        if (is_tracked(hwnd)) {
            int before = g_ws[g_current_ws].count;
            cleanup_dead_windows();
            if (g_current_ws > 1 && before > 0 && g_ws[g_current_ws].count == 0) {
                int fallback = 1;
                for (int w = MAX_WS; w >= 1; w--) {
                    if (g_ws[w].count > 0) { fallback = w; break; }
                }
                switch_workspace(fallback);
            } else {
                tile_workspace(g_current_ws);
                refresh_bar();
            }
        }
    } else if (event == EVENT_OBJECT_SHOW && g_pending_active) {
        if (GetTickCount() > g_pending_expires) {
            g_pending_active = FALSE;
            return;
        }
        BOOL existed = FALSE;
        for (int i = 0; i < g_pending_existing_count; i++) {
            if (g_pending_existing[i] == hwnd) { existed = TRUE; break; }
        }
        if (!existed && !is_ignored_window(hwnd)) {
            g_pending_active = FALSE;
            add_window_to_ws(g_current_ws, hwnd);
            tile_workspace(g_current_ws);
            focus_window(hwnd);
            refresh_bar();
            SetTimer(g_bar_hwnd, TIMER_RETILE, 500, NULL);
        }
    }
}

// --- Top Bar Paint & WndProc (Double-Buffered) ---
static void paint_bar(HWND hwnd, HDC hdc) {
    (void)hwnd;
    RECT rc;
    GetClientRect(g_bar_hwnd, &rc);

    HBRUSH bg = CreateSolidBrush(COL_BAR_BG);
    FillRect(hdc, &rc, bg);
    DeleteObject(bg);

    SelectObject(hdc, g_font);
    SetBkMode(hdc, TRANSPARENT);

    int x = 0;
    for (int w = 1; w <= MAX_WS; w++) {
        if (w != g_current_ws && g_ws[w].count == 0 && w > 1)
            continue;
        RECT wr = { x, 0, x + 32, BAR_HEIGHT };
        HBRUSH wb = CreateSolidBrush(w == g_current_ws ? COL_WS_ACTIVE_BG : COL_WS_INACT_BG);
        FillRect(hdc, &wr, wb);
        DeleteObject(wb);

        WCHAR lbl[8];
        wsprintfW(lbl, L"%d", w);
        SetTextColor(hdc, w == g_current_ws ? COL_WS_ACTIVE_FG : (g_ws[w].count > 0 ? COL_WS_OCC_FG : COL_WS_INACT_FG));
        DrawTextW(hdc, lbl, -1, &wr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
        x += 34;
    }

    RECT qr = { rc.right - 36, 0, rc.right, BAR_HEIGHT };
    HBRUSH qb = CreateSolidBrush(g_quit_hovered ? COL_QUIT_HOVER : COL_QUIT_BG);
    FillRect(hdc, &qr, qb);
    DeleteObject(qb);
    SetTextColor(hdc, RGB(255, 255, 255));
    DrawTextW(hdc, L"X", -1, &qr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    RECT pr = { rc.right - 72, 0, rc.right - 36, BAR_HEIGHT };
    HBRUSH pb = CreateSolidBrush(g_pwr_hovered ? COL_WS_ACTIVE_BG : COL_QUIT_BG);
    FillRect(hdc, &pr, pb);
    DeleteObject(pb);
    draw_power_icon(hdc, &pr, RGB(255, 255, 255));

    RECT vr = { rc.right - 108, 0, rc.right - 72, BAR_HEIGHT };
    HBRUSH vb = CreateSolidBrush((g_vol_hovered || g_vol_osd_visible) ? COL_WS_ACTIVE_BG : COL_QUIT_BG);
    FillRect(hdc, &vr, vb);
    DeleteObject(vb);
    draw_volume_icon(hdc, &vr, RGB(255, 255, 255));

    SYSTEMTIME st;
    GetLocalTime(&st);
    WCHAR clock_buf[32];
    wsprintfW(clock_buf, L"%04d-%02d-%02d  %02d:%02d:%02d",
        st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    RECT cr = { rc.right - 268, 0, rc.right - 116, BAR_HEIGHT };
    SetTextColor(hdc, COL_BAR_FG);
    DrawTextW(hdc, clock_buf, -1, &cr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    RECT rr = { rc.right - 438, 0, rc.right - 276, BAR_HEIGHT };
    SetTextColor(hdc, COL_RAM_FG);
    DrawTextW(hdc, g_ram_text, -1, &rr, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    RECT cpur = { rc.right - 548, 0, rc.right - 444, BAR_HEIGHT };
    SetTextColor(hdc, COL_CPU_FG);
    DrawTextW(hdc, g_cpu_text, -1, &cpur, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);

    RECT tr = { x + 10, 0, rc.right - 558, BAR_HEIGHT };
    SetTextColor(hdc, COL_BAR_FG);
    DrawTextW(hdc, g_active_title, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
}

static LRESULT CALLBACK bar_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND:
            return 1;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);

            HDC mem_dc = CreateCompatibleDC(hdc);
            HBITMAP mem_bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
            HGDIOBJ old_bmp = SelectObject(mem_dc, mem_bmp);

            paint_bar(hwnd, mem_dc);
            BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem_dc, 0, 0, SRCCOPY);

            SelectObject(mem_dc, old_bmp);
            DeleteObject(mem_bmp);
            DeleteDC(mem_dc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_OPEN_LAUNCHER:
            toggle_launcher();
            return 0;
        case WM_TIMER:
            if (wp == TIMER_CLOCK) {
                refresh_bar();
            } else if (wp == TIMER_STATS) {
                update_system_stats();
                refresh_bar();
            } else if (wp == TIMER_WALLPAPER) {
                sync_wallpaper_visibility();
            } else if (wp == TIMER_RETILE) {
                KillTimer(hwnd, TIMER_RETILE);
                tile_workspace(g_current_ws);
            } else if (wp == TIMER_VOL_OSD) {
                hide_volume_osd();
                refresh_bar();
            }
            return 0;
        case WM_MOUSEMOVE: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            int mx = (short)LOWORD(lp);
            int qhov = (mx >= rc.right - 36);
            int phov = (mx >= rc.right - 72 && mx < rc.right - 36);
            int vhov = (mx >= rc.right - 108 && mx < rc.right - 72);
            if (qhov != g_quit_hovered || phov != g_pwr_hovered || vhov != g_vol_hovered) {
                g_quit_hovered = qhov;
                g_pwr_hovered = phov;
                g_vol_hovered = vhov;
                refresh_bar();
            }
            return 0;
        }
        case WM_MOUSEWHEEL: {
            RECT rc;
            GetWindowRect(hwnd, &rc);
            POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) };
            if (pt.x >= rc.right - 108 && pt.x < rc.right - 72) {
                int delta = GET_WHEEL_DELTA_WPARAM(wp);
                adjust_volume(delta > 0 ? 0.01f : -0.01f);
                show_volume_osd(TRUE);
                return 0;
            }
            break;
        }
        case WM_LBUTTONDOWN: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            int mx = (short)LOWORD(lp);
            if (mx >= rc.right - 36) {
                PostQuitMessage(0);
                return 0;
            }
            if (mx >= rc.right - 72 && mx < rc.right - 36) {
                show_power_menu(hwnd);
                return 0;
            }
            if (mx >= rc.right - 108 && mx < rc.right - 72) {
                toggle_volume_osd();
                refresh_bar();
                return 0;
            }
            hide_volume_osd();
            int x = 0;
            for (int w = 1; w <= MAX_WS; w++) {
                if (w != g_current_ws && g_ws[w].count == 0 && w > 1)
                    continue;
                if (mx >= x && mx < x + 32) {
                    switch_workspace(w);
                    return 0;
                }
                x += 34;
            }
            return 0;
        }
        case WM_RBUTTONDOWN: {
            RECT rc;
            GetClientRect(hwnd, &rc);
            int mx = (short)LOWORD(lp);
            if (mx >= rc.right - 108 && mx < rc.right - 72) {
                show_volume_menu(hwnd);
                return 0;
            }
            break;
        }
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void register_hotkeys(void) {
    RegisterHotKey(NULL, HK_TILE,          MOD_CONTROL | MOD_ALT, 'T');
    RegisterHotKey(NULL, HK_QUIT,          MOD_CONTROL | MOD_ALT, 'Q');
    RegisterHotKey(NULL, HK_CLOSE_WIN,     MOD_ALT | MOD_SHIFT,   'Q');
    RegisterHotKey(NULL, HK_LAUNCHER_D,    MOD_ALT,               'D');
    RegisterHotKey(NULL, HK_TOGGLE_LAYOUT, MOD_ALT,               'V');
    RegisterHotKey(NULL, HK_TERMINAL,      MOD_ALT,               VK_RETURN);
    RegisterHotKey(NULL, HK_PREV_WS,       MOD_CONTROL,           VK_LEFT);
    RegisterHotKey(NULL, HK_NEXT_WS,       MOD_CONTROL,           VK_RIGHT);

    RegisterHotKey(NULL, HK_VOL_UP,        0, VK_VOLUME_UP);
    RegisterHotKey(NULL, HK_VOL_DOWN,      0, VK_VOLUME_DOWN);
    RegisterHotKey(NULL, HK_VOL_MUTE,      0, VK_VOLUME_MUTE);

    for (int i = 1; i <= MAX_WS; i++) {
        UINT vk = (i < 10) ? ('0' + i) : '0';
        RegisterHotKey(NULL, HK_SWITCH_BASE + i, MOD_ALT, vk);
        RegisterHotKey(NULL, HK_MOVE_BASE + i,   MOD_ALT | MOD_SHIFT, vk);
    }
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    (void)hPrev; (void)lpCmd; (void)nShow;
    g_hInst = hInst;

    g_mutex = CreateMutexW(NULL, FALSE, L"Global\\MiniTilerCSingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (g_mutex) CloseHandle(g_mutex);
        return 0;
    }

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    init_audio();

    g_br_rofi_bg = CreateSolidBrush(COL_ROFI_BG);
    g_br_rofi_input = CreateSolidBrush(COL_ROFI_INPUT);
    g_font = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");
    g_rofi_font = CreateFontW(17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");

    WNDCLASSW wc = { 0 };
    wc.hInstance = hInst;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);

    wc.lpfnWndProc = bar_wnd_proc;
    wc.lpszClassName = L"MiniTilerBarClass";
    RegisterClassW(&wc);

    wc.lpfnWndProc = wp_wnd_proc;
    wc.lpszClassName = L"MiniTilerWallpaperClass";
    RegisterClassW(&wc);

    wc.lpfnWndProc = vol_osd_wnd_proc;
    wc.lpszClassName = L"MiniTilerVolOSDClass";
    RegisterClassW(&wc);

    wc.lpfnWndProc = rofi_wnd_proc;
    wc.hbrBackground = g_br_rofi_bg;
    wc.lpszClassName = L"MiniTilerRofiClass";
    RegisterClassW(&wc);

    index_apps();
    update_system_stats();

    POINT pt = { 0, 0 };
    MONITORINFO mi; mi.cbSize = sizeof(mi);
    GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY), &mi);
    int mon_w = mi.rcMonitor.right - mi.rcMonitor.left;
    int mon_h = mi.rcMonitor.bottom - mi.rcMonitor.top;
    g_wp_bitmap = load_wallpaper_wic(mon_w, mon_h);

    g_wp_hwnd = CreateWindowExW(
        WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        L"MiniTilerWallpaperClass", L"MiniTilerWallpaper",
        WS_POPUP,
        mi.rcMonitor.left, mi.rcMonitor.top, mon_w, mon_h,
        NULL, NULL, hInst, NULL
    );
    sync_wallpaper_visibility();

    RECT wa = get_work_area();
    g_bar_hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        L"MiniTilerBarClass", L"MiniTilerBar",
        WS_POPUP | WS_VISIBLE,
        wa.left, wa.top, wa.right - wa.left, BAR_HEIGHT,
        NULL, NULL, hInst, NULL
    );

    g_vol_osd_hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        L"MiniTilerVolOSDClass", L"MiniTilerVolOSD",
        WS_POPUP | WS_BORDER,
        wa.right - VOL_OSD_W - 36, wa.top + BAR_HEIGHT + 4, VOL_OSD_W, VOL_OSD_H,
        NULL, NULL, hInst, NULL
    );

    register_hotkeys();
    g_kb_hook = SetWindowsHookExW(WH_KEYBOARD_LL, kb_hook_proc, NULL, 0);

    DWORD ev_flags = WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS;
    g_hook_fg = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, NULL, win_event_cb, 0, 0, ev_flags);
    g_hook_obj = SetWinEventHook(EVENT_OBJECT_DESTROY, EVENT_OBJECT_SHOW, NULL, win_event_cb, 0, 0, ev_flags);

    SetTimer(g_bar_hwnd, TIMER_CLOCK, 1000, NULL);
    SetTimer(g_bar_hwnd, TIMER_STATS, 2000, NULL);
    SetTimer(g_bar_hwnd, TIMER_WALLPAPER, 2000, NULL);

    adopt_and_tile();

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (msg.message == WM_HOTKEY) {
            int id = (int)msg.wParam;
            if (id == HK_TILE) {
                adopt_and_tile();
            } else if (id == HK_QUIT) {
                break;
            } else if (id == HK_CLOSE_WIN) {
                HWND fg = GetForegroundWindow();
                if (fg && !is_ignored_window(fg)) PostMessageW(fg, WM_CLOSE, 0, 0);
            } else if (id == HK_LAUNCHER_D) {
                toggle_launcher();
            } else if (id == HK_TOGGLE_LAYOUT) {
                g_layout_columns = !g_layout_columns;
                tile_workspace(g_current_ws);
            } else if (id == HK_TERMINAL) {
                launch_target(L"wt.exe");
            } else if (id == HK_PREV_WS) {
                cycle_workspace(-1);
            } else if (id == HK_NEXT_WS) {
                cycle_workspace(1);
            } else if (id == HK_VOL_UP) {
                adjust_volume(0.01f);
                show_volume_osd(TRUE);
            } else if (id == HK_VOL_DOWN) {
                adjust_volume(-0.01f);
                show_volume_osd(TRUE);
            } else if (id == HK_VOL_MUTE) {
                toggle_mute();
                show_volume_osd(TRUE);
            } else if (id > HK_SWITCH_BASE && id <= HK_SWITCH_BASE + MAX_WS) {
                switch_workspace(id - HK_SWITCH_BASE);
            } else if (id > HK_MOVE_BASE && id <= HK_MOVE_BASE + MAX_WS) {
                move_active_to_ws(id - HK_MOVE_BASE);
            }
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_hook_fg) UnhookWinEvent(g_hook_fg);
    if (g_hook_obj) UnhookWinEvent(g_hook_obj);
    if (g_kb_hook) UnhookWindowsHookEx(g_kb_hook);
    restore_all_windows();
    if (g_ep_vol) g_ep_vol->lpVtbl->Release(g_ep_vol);
    if (g_wp_bitmap) DeleteObject(g_wp_bitmap);
    if (g_font) DeleteObject(g_font);
    if (g_rofi_font) DeleteObject(g_rofi_font);
    if (g_br_rofi_bg) DeleteObject(g_br_rofi_bg);
    if (g_br_rofi_input) DeleteObject(g_br_rofi_input);
    CoUninitialize();
    if (g_mutex) CloseHandle(g_mutex);
    return 0;
}