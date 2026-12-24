#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>
#include <dwmapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <knownfolders.h>
#include <wincodec.h>
#include <objbase.h>
#include <mmdeviceapi.h>
#include <endpointvolume.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>
#include <time.h>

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

// Explicitly define Shell known-folder / item / image-factory GUIDs for C
static const KNOWNFOLDERID FOLDERID_AppsFolder_C = {
    0x1E87508D, 0x89C2, 0x42F0, { 0x8A, 0x7E, 0x64, 0x5A, 0x0F, 0x50, 0xCA, 0x58 }
};
static const IID IID_IShellItem_C = {
    0x43826D1E, 0xE718, 0x42EE, { 0xBC, 0x55, 0xA1, 0xE2, 0x61, 0xC3, 0x7B, 0xFE }
};
static const IID IID_IEnumShellItems_C = {
    0x70629033, 0xE363, 0x4A28, { 0xA5, 0x67, 0x0D, 0xB7, 0x80, 0x06, 0xE6, 0xD7 }
};
static const GUID BHID_EnumItems_C = {
    0x4621A4E3, 0xF0D6, 0x4773, { 0x8A, 0x9C, 0x46, 0xE7, 0x7B, 0x17, 0x48, 0x40 }
};
static const IID IID_IShellItemImageFactory_C = {
    0xBCC18B79, 0xBA16, 0x442F, { 0x80, 0xC4, 0x8A, 0x59, 0xC3, 0x0C, 0x46, 0x3B }
};

#ifndef SIIGBF_ICONONLY
#define SIIGBF_ICONONLY 0x00000004
#endif

#ifndef __IShellItemImageFactory_INTERFACE_DEFINED__
#define __IShellItemImageFactory_INTERFACE_DEFINED__
typedef struct IShellItemImageFactory IShellItemImageFactory;
typedef struct IShellItemImageFactoryVtbl {
    HRESULT (STDMETHODCALLTYPE *QueryInterface)(IShellItemImageFactory *This, REFIID riid, void **ppvObject);
    ULONG   (STDMETHODCALLTYPE *AddRef)(IShellItemImageFactory *This);
    ULONG   (STDMETHODCALLTYPE *Release)(IShellItemImageFactory *This);
    HRESULT (STDMETHODCALLTYPE *GetImage)(IShellItemImageFactory *This, SIZE size, int flags, HBITMAP *phbm);
} IShellItemImageFactoryVtbl;
struct IShellItemImageFactory {
    const IShellItemImageFactoryVtbl *lpVtbl;
};
#endif

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "dwmapi.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "iphlpapi.lib")
#pragma comment(lib, "ws2_32.lib")
#endif

// --- Config Limits ---
#define BAR_HEIGHT_DEFAULT 28
#define GAP_DEFAULT        5
#define MAX_WS             10
#define MAX_WINS           64
#define MAX_APPS           1024
#define MAX_APP_CATS       64
#define MAX_BAR_ITEMS      32
#define MAX_CUSTOM_BINDS   64
#define MAX_RULES          64
#define MAX_DISKS          8
#define APP_ICON_SIZE      16
#define ROFI_ITEM_H        24
#define TIMER_CLOCK        1
#define TIMER_STATS        2
#define TIMER_WALLPAPER    3
#define TIMER_RETILE       4
#define TIMER_VOL_OSD      5
#define TIMER_SLOW_STATS   6

// Volume popup dimensions
#define VOL_OSD_W          180
#define VOL_OSD_H          44
#define VOL_SLIDER_PAD_L   12
#define VOL_SLIDER_PAD_R   52

// Colors (COLORREF is 0x00BBGGRR)
#define COL_BAR_BG         RGB(30, 30, 30)
#define COL_BAR_FG         RGB(212, 212, 212)
#define COL_WS_ACTIVE_BG   RGB(76, 120, 153)
#define COL_WS_ACTIVE_FG   RGB(255, 255, 255)
#define COL_WS_INACT_BG    RGB(51, 51, 51)
#define COL_WS_INACT_FG    RGB(136, 136, 136)
#define COL_WS_OCC_FG      RGB(255, 255, 255)
#define COL_QUIT_BG        RGB(43, 43, 43)
#define COL_QUIT_HOVER     RGB(196, 43, 28)
#define COL_CPU_FG         RGB(181, 206, 168)
#define COL_RAM_FG         RGB(156, 220, 254)
#define COL_EXTRA_FG       RGB(220, 220, 170)
#define COL_WALLPAPER_BG   RGB(24, 26, 27)
#define COL_ROFI_BG        RGB(35, 38, 41)
#define COL_ROFI_INPUT     RGB(46, 52, 54)
#define COL_ROFI_SEL       RGB(76, 120, 153)
#define COL_MUTED_RED      RGB(232, 72, 85)
#define COL_SLIDER_BG      RGB(60, 60, 60)

// Hotkey IDs
#define HK_TILE            1
#define HK_QUIT            2
#define HK_TERMINAL        4
#define HK_PREV_WS         5
#define HK_NEXT_WS         6
#define HK_CLOSE_WIN       7
#define HK_LAUNCHER_D      8
#define HK_TOGGLE_LAYOUT   9
#define HK_VOL_UP          10
#define HK_VOL_DOWN        11
#define HK_VOL_MUTE        12
#define HK_LOCK            13
#define HK_RELOAD_CFG      14
#define HK_LAUNCHER_SPACE  15
#define HK_SWITCH_BASE     100
#define HK_MOVE_BASE       200
#define HK_CUSTOM_BASE     1000

// Power menu IDs
#define IDM_SHUTDOWN       9001
#define IDM_REBOOT         9002
#define IDM_LOCK           9003
#define IDM_LOGOFF         9004

// Volume menu IDs
#define IDM_VOL_100        9100
#define IDM_VOL_75         9101
#define IDM_VOL_50         9102
#define IDM_VOL_25         9103
#define IDM_VOL_MUTE       9104

// Apps menu ID base
#define IDM_APP_BASE       10000

// Custom messages
#define WM_OPEN_LAUNCHER   (WM_APP + 1)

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
    WCHAR target[MAX_PATH * 2];
    WCHAR category[64];
    BOOL is_shortcut;
    BOOL is_apps_folder;
    BOOL icon_loaded;
    HBITMAP hbmp;
} AppEntry;

typedef struct {
    WCHAR pattern[64];
    int ws_id;
} WsRule;

typedef struct {
    WCHAR letter;
    WCHAR label[48];
    BOOL available;
} DiskStat;

typedef enum {
    BAR_ITEM_NONE = 0,
    BAR_ITEM_APPS,
    BAR_ITEM_WORKSPACES,
    BAR_ITEM_TITLE,
    BAR_ITEM_CPU,
    BAR_ITEM_RAM,
    BAR_ITEM_DISK,
    BAR_ITEM_IP,
    BAR_ITEM_BATTERY,
    BAR_ITEM_UPTIME,
    BAR_ITEM_CLOCK,
    BAR_ITEM_VOLUME,
    BAR_ITEM_POWER,
    BAR_ITEM_QUIT
} BarItemType;

typedef enum {
    BAR_ZONE_LEFT = 0,
    BAR_ZONE_CENTER,
    BAR_ZONE_RIGHT
} BarZone;

typedef struct {
    BarItemType type;
    BarZone zone;
    RECT rect;
    int ws_rects_count;
    int ws_ids[MAX_WS];
    RECT ws_rects[MAX_WS];
    int disk_rects_count;
    RECT disk_rects[MAX_DISKS];
} BarItem;

typedef struct {
    UINT mods;
    UINT vk;
} HotkeySpec;

typedef struct {
    int id;
    HotkeySpec hk;
    WCHAR cmd[MAX_PATH * 2];
} CustomBind;

// --- Global State ---
static HINSTANCE g_hInst = NULL;
static Workspace g_ws[MAX_WS + 1];
static SavedStyle g_saved_styles[MAX_WINS * 4];
static int g_saved_style_count = 0;

static int g_current_ws = 1;
static int g_layout_columns = 0;

static int g_bar_height = BAR_HEIGHT_DEFAULT;
static int g_gap = GAP_DEFAULT;
static WCHAR g_date_format[128] = L"%Y-%m-%d  %H:%M:%S";

static DiskStat g_disks[MAX_DISKS];
static int g_disk_count = 0;

static BarItem g_bar_items[MAX_BAR_ITEMS];
static int g_bar_item_count = 0;

static WsRule g_rules[MAX_RULES];
static int g_rule_count = 0;

static HotkeySpec g_hk_tile          = { MOD_CONTROL | MOD_ALT, 'T' };
static HotkeySpec g_hk_quit          = { MOD_CONTROL | MOD_ALT, 'Q' };
static HotkeySpec g_hk_close_win     = { MOD_ALT | MOD_SHIFT,   'Q' };
static HotkeySpec g_hk_launcher      = { MOD_ALT,               'D' };
static HotkeySpec g_hk_toggle_layout = { MOD_ALT,               'V' };
static HotkeySpec g_hk_terminal      = { MOD_ALT,               VK_RETURN };
static HotkeySpec g_hk_prev_ws       = { MOD_CONTROL,           VK_LEFT };
static HotkeySpec g_hk_next_ws       = { MOD_CONTROL,           VK_RIGHT };
static HotkeySpec g_hk_lock          = { MOD_CONTROL,           'L' };
static HotkeySpec g_hk_reload        = { MOD_CONTROL | MOD_ALT, 'R' };
static HotkeySpec g_hk_vol_up        = { 0,                     VK_VOLUME_UP };
static HotkeySpec g_hk_vol_down      = { 0,                     VK_VOLUME_DOWN };
static HotkeySpec g_hk_vol_mute      = { 0,                     VK_VOLUME_MUTE };
static UINT       g_switch_mods      = MOD_ALT;
static UINT       g_move_mods        = MOD_ALT | MOD_SHIFT;

static CustomBind g_custom_binds[MAX_CUSTOM_BINDS];
static int g_custom_bind_count = 0;
static BOOL g_hotkeys_registered = FALSE;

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
static WCHAR g_cpu_text[32] = L"CPU  0.0%";
static WCHAR g_ram_text[48] = L"RAM --%";
static WCHAR g_ip_text[64] = L"IP --";
static WCHAR g_battery_text[48] = L"BAT --";
static WCHAR g_uptime_text[48] = L"UP 0m";
static WCHAR g_clock_text[128] = L"";
static int g_apps_hovered = 0;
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

// Launcher state (lazy-indexed on first use)
static AppEntry g_apps[MAX_APPS];
static int g_app_count = 0;
static BOOL g_apps_indexed = FALSE;
static BOOL g_apps_folder_scanned = FALSE;
static int g_match_idx[12];
static int g_match_count = 0;

// Static IP adapter buffer
static PIP_ADAPTER_ADDRESSES g_ip_buf = NULL;
static ULONG g_ip_buf_len = 0;

// Pending launch detection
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

// Forward declarations
static void close_launcher(void);
static void hide_volume_osd(void);
static void show_volume_osd(BOOL auto_hide);
static void toggle_volume_osd(void);
static void show_volume_menu(HWND hwnd);
static void show_power_menu(HWND hwnd);
static void show_apps_menu(HWND hwnd, const RECT *btn_rc);
static void switch_workspace(int target_ws);
static void launch_target(const WCHAR *target);
static void tile_workspace(int ws_id);
static RECT get_work_area(void);
static void register_hotkeys(void);
static void unregister_hotkeys(void);
static void ensure_apps_indexed(BOOL include_apps_folder);
static HBITMAP ensure_app_icon(int idx);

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

static int match_window_rule(HWND hwnd) {
    if (g_rule_count == 0 || !hwnd || !IsWindow(hwnd)) return 0;

    WCHAR title[128] = L"";
    GetWindowTextW(hwnd, title, 128);
    _wcslwr(title);

    WCHAR exe_name[MAX_PATH] = L"";
    DWORD pid = 0;
    GetWindowThreadProcessId(hwnd, &pid);
    if (pid) {
        HANDLE hp = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
        if (hp) {
            DWORD sz = MAX_PATH;
            WCHAR full[MAX_PATH] = L"";
            if (QueryFullProcessImageNameW(hp, 0, full, &sz)) {
                WCHAR *sl = wcsrchr(full, L'\\');
                wcsncpy(exe_name, sl ? sl + 1 : full, MAX_PATH - 1);
                exe_name[MAX_PATH - 1] = L'\0';
                _wcslwr(exe_name);
            }
            CloseHandle(hp);
        }
    }

    for (int i = 0; i < g_rule_count; i++) {
        if (g_rules[i].pattern[0] == L'\0') continue;
        if ((exe_name[0] && wcsstr(exe_name, g_rules[i].pattern)) ||
            (title[0] && wcsstr(title, g_rules[i].pattern))) {
            return g_rules[i].ws_id;
        }
    }
    return 0;
}

static ULONGLONG filetime_to_u64(const FILETIME *ft) {
    return (((ULONGLONG)ft->dwHighDateTime) << 32) | ft->dwLowDateTime;
}

static void trim_ws(WCHAR *s) {
    if (!s) return;
    WCHAR *p = s;
    while (*p == L' ' || *p == L'\t' || *p == L'\r' || *p == L'\n') p++;
    if (p != s) memmove(s, p, (wcslen(p) + 1) * sizeof(WCHAR));
    size_t len = wcslen(s);
    while (len > 0 && (s[len - 1] == L' ' || s[len - 1] == L'\t' || s[len - 1] == L'\r' || s[len - 1] == L'\n')) {
        s[--len] = L'\0';
    }
}

static void set_default_disks(void) {
    g_disk_count = 0;
    g_disks[g_disk_count].letter = L'C';
    wcscpy(g_disks[g_disk_count].label, L"C: --");
    g_disks[g_disk_count].available = FALSE;
    g_disk_count++;
}

static void parse_disk_drives(const WCHAR *val) {
    WCHAR copy[256];
    wcsncpy(copy, val, _countof(copy) - 1); copy[_countof(copy) - 1] = L'\0';
    g_disk_count = 0;
    WCHAR *ctx = NULL;
    for (WCHAR *tok = wcstok_s(copy, L",", &ctx); tok && g_disk_count < MAX_DISKS; tok = wcstok_s(NULL, L",", &ctx)) {
        trim_ws(tok);
        if (!tok[0]) continue;
        WCHAR drv = (WCHAR)towupper(tok[0]);
        if (drv < L'A' || drv > L'Z') continue;
        BOOL dup = FALSE;
        for (int i = 0; i < g_disk_count; i++) if (g_disks[i].letter == drv) { dup = TRUE; break; }
        if (dup) continue;
        g_disks[g_disk_count].letter = drv;
        wsprintfW(g_disks[g_disk_count].label, L"%c: --", drv);
        g_disks[g_disk_count].available = FALSE;
        g_disk_count++;
    }
    if (g_disk_count == 0) set_default_disks();
}

static void update_clock_text(void) {
    SYSTEMTIME st;
    GetLocalTime(&st);

    struct tm tmv;
    ZeroMemory(&tmv, sizeof(tmv));
    tmv.tm_year = st.wYear - 1900;
    tmv.tm_mon  = st.wMonth - 1;
    tmv.tm_mday = st.wDay;
    tmv.tm_hour = st.wHour;
    tmv.tm_min  = st.wMinute;
    tmv.tm_sec  = st.wSecond;
    tmv.tm_wday = st.wDayOfWeek;

    const WCHAR *fmt = g_date_format[0] ? g_date_format : L"%Y-%m-%d  %H:%M:%S";
    if (wcsftime(g_clock_text, _countof(g_clock_text), fmt, &tmv) == 0) {
        wsprintfW(g_clock_text, L"%04d-%02d-%02d  %02d:%02d:%02d",
            st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
    }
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
        wsprintfW(g_cpu_text, L"CPU %2d.%d%%", whole, frac);
    }

    MEMORYSTATUSEX ms;
    ms.dwLength = sizeof(ms);
    if (GlobalMemoryStatusEx(&ms)) {
        double used_gb = (double)(ms.ullTotalPhys - ms.ullAvailPhys) / (1024.0 * 1024.0 * 1024.0);
        double total_gb = (double)ms.ullTotalPhys / (1024.0 * 1024.0 * 1024.0);
        int used_i = (int)used_gb;
        int used_f = (int)((used_gb - used_i) * 10.0);
        int total_i = (int)(total_gb + 0.5);
        wsprintfW(g_ram_text, L"RAM %d.%d/%dG (%lu%%)", used_i, used_f, total_i, ms.dwMemoryLoad);
    }
}

static void update_disk_stat(void) {
    for (int i = 0; i < g_disk_count; i++) {
        WCHAR root[16];
        WCHAR drv = g_disks[i].letter;
        wsprintfW(root, L"%c:\\", drv);

        ULARGE_INTEGER free_avail, total_bytes, total_free;
        if (GetDiskFreeSpaceExW(root, &free_avail, &total_bytes, &total_free) && total_bytes.QuadPart > 0) {
            int free_gb = (int)((double)free_avail.QuadPart / (1024.0 * 1024.0 * 1024.0) + 0.5);
            int used_pct = (int)(((double)(total_bytes.QuadPart - free_avail.QuadPart) * 100.0) / (double)total_bytes.QuadPart + 0.5);
            wsprintfW(g_disks[i].label, L"%c: %dG (%d%%)", drv, free_gb, used_pct);
            g_disks[i].available = TRUE;
        } else {
            wsprintfW(g_disks[i].label, L"%c: N/A", drv);
            g_disks[i].available = FALSE;
        }
    }
}

static void update_ip_stat(void) {
    wcscpy(g_ip_text, L"IP --");
    if (!g_ip_buf) {
        g_ip_buf_len = 16384;
        g_ip_buf = (PIP_ADAPTER_ADDRESSES)malloc(g_ip_buf_len);
        if (!g_ip_buf) return;
    }

    ULONG flags = GAA_FLAG_SKIP_ANYCAST | GAA_FLAG_SKIP_MULTICAST | GAA_FLAG_SKIP_DNS_SERVER;
    ULONG len = g_ip_buf_len;
    DWORD ret = GetAdaptersAddresses(AF_INET, flags, NULL, g_ip_buf, &len);
    if (ret == ERROR_BUFFER_OVERFLOW) {
        PIP_ADAPTER_ADDRESSES grown = (PIP_ADAPTER_ADDRESSES)realloc(g_ip_buf, len);
        if (!grown) return;
        g_ip_buf = grown;
        g_ip_buf_len = len;
        ret = GetAdaptersAddresses(AF_INET, flags, NULL, g_ip_buf, &len);
    }

    if (ret == NO_ERROR) {
        for (PIP_ADAPTER_ADDRESSES a = g_ip_buf; a; a = a->Next) {
            if (a->OperStatus != IfOperStatusUp) continue;
            if (a->IfType == IF_TYPE_SOFTWARE_LOOPBACK || a->IfType == IF_TYPE_TUNNEL) continue;
            for (PIP_ADAPTER_UNICAST_ADDRESS u = a->FirstUnicastAddress; u; u = u->Next) {
                if (u->Address.lpSockaddr && u->Address.lpSockaddr->sa_family == AF_INET) {
                    SOCKADDR_IN *sin = (SOCKADDR_IN *)u->Address.lpSockaddr;
                    char ip_a[INET_ADDRSTRLEN] = { 0 };
                    if (inet_ntop(AF_INET, &sin->sin_addr, ip_a, sizeof(ip_a))) {
                        WCHAR ip_w[INET_ADDRSTRLEN] = { 0 };
                        MultiByteToWideChar(CP_ACP, 0, ip_a, -1, ip_w, INET_ADDRSTRLEN);
                        if (wcscmp(ip_w, L"127.0.0.1") != 0) {
                            wsprintfW(g_ip_text, L"IP %s", ip_w);
                            return;
                        }
                    }
                }
            }
        }
    }
}

static void update_battery_stat(void) {
    SYSTEM_POWER_STATUS sps;
    if (!GetSystemPowerStatus(&sps)) { wcscpy(g_battery_text, L"BAT N/A"); return; }
    if (sps.BatteryFlag == 128 || sps.BatteryLifePercent == 255) {
        wcscpy(g_battery_text, sps.ACLineStatus == 1 ? L"AC" : L"BAT --");
        return;
    }
    const WCHAR *state = (sps.BatteryFlag & 8) ? L"+" : (sps.ACLineStatus == 1 ? L"AC" : L"");
    wsprintfW(g_battery_text, L"BAT %u%%%s%s", (unsigned)sps.BatteryLifePercent, state[0] ? L" " : L"", state);
}

static void update_uptime_stat(void) {
    ULONGLONG ms = GetTickCount64();
    ULONGLONG total_min = ms / 60000ULL;
    ULONGLONG days = total_min / (60ULL * 24ULL);
    ULONGLONG hours = (total_min / 60ULL) % 24ULL;
    ULONGLONG mins = total_min % 60ULL;
    if (days > 0) wsprintfW(g_uptime_text, L"UP %llud %lluh", days, hours);
    else if (hours > 0) wsprintfW(g_uptime_text, L"UP %lluh %llum", hours, mins);
    else wsprintfW(g_uptime_text, L"UP %llum", mins);
}

static void update_slow_stats(void) {
    update_disk_stat();
    update_ip_stat();
    update_battery_stat();
    update_uptime_stat();
}

// --- INI Config Parser ---
static UINT parse_mods_only(const WCHAR *spec) {
    UINT mods = 0;
    WCHAR copy[256];
    wcsncpy(copy, spec, _countof(copy) - 1); copy[_countof(copy) - 1] = L'\0'; _wcslwr(copy);
    WCHAR *ctx = NULL;
    for (WCHAR *tok = wcstok_s(copy, L"+", &ctx); tok; tok = wcstok_s(NULL, L"+", &ctx)) {
        trim_ws(tok);
        if (wcscmp(tok, L"ctrl") == 0 || wcscmp(tok, L"control") == 0) mods |= MOD_CONTROL;
        else if (wcscmp(tok, L"alt") == 0) mods |= MOD_ALT;
        else if (wcscmp(tok, L"shift") == 0) mods |= MOD_SHIFT;
        else if (wcscmp(tok, L"win") == 0 || wcscmp(tok, L"super") == 0) mods |= MOD_WIN;
    }
    return mods;
}

static BOOL parse_hotkey_spec(const WCHAR *spec, HotkeySpec *out) {
    if (!spec || !spec[0] || !out) return FALSE;
    UINT mods = 0, vk = 0;
    WCHAR copy[256];
    wcsncpy(copy, spec, _countof(copy) - 1); copy[_countof(copy) - 1] = L'\0'; _wcslwr(copy);
    WCHAR *ctx = NULL;
    for (WCHAR *tok = wcstok_s(copy, L"+", &ctx); tok; tok = wcstok_s(NULL, L"+", &ctx)) {
        trim_ws(tok);
        if (!tok[0]) continue;
        if (wcscmp(tok, L"ctrl") == 0 || wcscmp(tok, L"control") == 0) { mods |= MOD_CONTROL; continue; }
        if (wcscmp(tok, L"alt") == 0) { mods |= MOD_ALT; continue; }
        if (wcscmp(tok, L"shift") == 0) { mods |= MOD_SHIFT; continue; }
        if (wcscmp(tok, L"win") == 0 || wcscmp(tok, L"super") == 0) { mods |= MOD_WIN; continue; }
        if (wcslen(tok) == 1) {
            WCHAR c = tok[0];
            if (c >= L'a' && c <= L'z') vk = (UINT)(L'A' + (c - L'a'));
            else if (c >= L'0' && c <= L'9') vk = (UINT)c;
        } else if (wcscmp(tok, L"enter") == 0 || wcscmp(tok, L"return") == 0) vk = VK_RETURN;
        else if (wcscmp(tok, L"space") == 0) vk = VK_SPACE;
        else if (wcscmp(tok, L"esc") == 0 || wcscmp(tok, L"escape") == 0) vk = VK_ESCAPE;
        else if (wcscmp(tok, L"tab") == 0) vk = VK_TAB;
        else if (wcscmp(tok, L"left") == 0) vk = VK_LEFT;
        else if (wcscmp(tok, L"right") == 0) vk = VK_RIGHT;
        else if (wcscmp(tok, L"up") == 0) vk = VK_UP;
        else if (wcscmp(tok, L"down") == 0) vk = VK_DOWN;
        else if (wcscmp(tok, L"volume_up") == 0 || wcscmp(tok, L"vol_up") == 0) vk = VK_VOLUME_UP;
        else if (wcscmp(tok, L"volume_down") == 0 || wcscmp(tok, L"vol_down") == 0) vk = VK_VOLUME_DOWN;
        else if (wcscmp(tok, L"volume_mute") == 0 || wcscmp(tok, L"vol_mute") == 0) vk = VK_VOLUME_MUTE;
        else if (tok[0] == L'f' && tok[1] != L'\0') {
            int fnum = _wtoi(tok + 1);
            if (fnum >= 1 && fnum <= 24) vk = (UINT)(VK_F1 + (fnum - 1));
        }
    }
    if (vk == 0) return FALSE;
    out->mods = mods; out->vk = vk;
    return TRUE;
}

static BarItemType parse_bar_item_type(const WCHAR *tok) {
    if (_wcsicmp(tok, L"apps") == 0 || _wcsicmp(tok, L"menu") == 0) return BAR_ITEM_APPS;
    if (_wcsicmp(tok, L"workspaces") == 0) return BAR_ITEM_WORKSPACES;
    if (_wcsicmp(tok, L"title") == 0)      return BAR_ITEM_TITLE;
    if (_wcsicmp(tok, L"cpu") == 0)        return BAR_ITEM_CPU;
    if (_wcsicmp(tok, L"ram") == 0)        return BAR_ITEM_RAM;
    if (_wcsicmp(tok, L"disk") == 0)       return BAR_ITEM_DISK;
    if (_wcsicmp(tok, L"ip") == 0)         return BAR_ITEM_IP;
    if (_wcsicmp(tok, L"battery") == 0 || _wcsicmp(tok, L"bat") == 0) return BAR_ITEM_BATTERY;
    if (_wcsicmp(tok, L"uptime") == 0)     return BAR_ITEM_UPTIME;
    if (_wcsicmp(tok, L"clock") == 0 || _wcsicmp(tok, L"date") == 0) return BAR_ITEM_CLOCK;
    if (_wcsicmp(tok, L"volume") == 0)     return BAR_ITEM_VOLUME;
    if (_wcsicmp(tok, L"power") == 0)      return BAR_ITEM_POWER;
    if (_wcsicmp(tok, L"quit") == 0)       return BAR_ITEM_QUIT;
    return BAR_ITEM_NONE;
}

static void set_default_bar_order(void) {
    g_bar_item_count = 0;
    const BarItemType defaults[] = {
        BAR_ITEM_APPS, BAR_ITEM_WORKSPACES, BAR_ITEM_TITLE,
        BAR_ITEM_CLOCK,
        BAR_ITEM_DISK, BAR_ITEM_IP, BAR_ITEM_BATTERY, BAR_ITEM_UPTIME, BAR_ITEM_CPU, BAR_ITEM_RAM, BAR_ITEM_VOLUME, BAR_ITEM_POWER, BAR_ITEM_QUIT
    };
    const BarZone zones[] = {
        BAR_ZONE_LEFT, BAR_ZONE_LEFT, BAR_ZONE_LEFT,
        BAR_ZONE_CENTER,
        BAR_ZONE_RIGHT, BAR_ZONE_RIGHT, BAR_ZONE_RIGHT, BAR_ZONE_RIGHT, BAR_ZONE_RIGHT, BAR_ZONE_RIGHT, BAR_ZONE_RIGHT, BAR_ZONE_RIGHT, BAR_ZONE_RIGHT
    };
    for (int i = 0; i < _countof(defaults); i++) {
        g_bar_items[g_bar_item_count].type = defaults[i];
        g_bar_items[g_bar_item_count].zone = zones[i];
        g_bar_item_count++;
    }
}

static void parse_bar_order(const WCHAR *val) {
    WCHAR copy[512];
    wcsncpy(copy, val, _countof(copy) - 1); copy[_countof(copy) - 1] = L'\0';
    g_bar_item_count = 0;
    int pipes = 0;
    WCHAR *ctx = NULL;
    for (WCHAR *tok = wcstok_s(copy, L",", &ctx); tok && g_bar_item_count < MAX_BAR_ITEMS; tok = wcstok_s(NULL, L",", &ctx)) {
        trim_ws(tok);
        if (!tok[0]) continue;
        if (wcscmp(tok, L"|") == 0) { pipes++; continue; }
        BarItemType t = parse_bar_item_type(tok);
        if (t == BAR_ITEM_NONE) continue;
        BarZone z = (pipes == 1) ? BAR_ZONE_CENTER : (pipes >= 2 ? BAR_ZONE_RIGHT : BAR_ZONE_LEFT);
        g_bar_items[g_bar_item_count].type = t;
        g_bar_items[g_bar_item_count].zone = z;
        g_bar_item_count++;
    }
    if (g_bar_item_count == 0) set_default_bar_order();
}

static void load_config(void) {
    g_bar_height = BAR_HEIGHT_DEFAULT;
    g_gap = GAP_DEFAULT;
    wcscpy(g_date_format, L"%Y-%m-%d  %H:%M:%S");
    set_default_disks();
    set_default_bar_order();
    g_custom_bind_count = 0;
    g_rule_count = 0;

    WCHAR ini_path[MAX_PATH] = L"mini_tiler.ini";
    DWORD n = GetModuleFileNameW(NULL, ini_path, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        WCHAR *slash = wcsrchr(ini_path, L'\\');
        if (slash) {
            *(slash + 1) = L'\0';
            if (wcslen(ini_path) + wcslen(L"mini_tiler.ini") < MAX_PATH)
                wcscat(ini_path, L"mini_tiler.ini");
        }
    }

    FILE *fp = NULL;
    if (_wfopen_s(&fp, ini_path, L"r, ccs=UTF-8") != 0 || !fp) {
        if (_wfopen_s(&fp, ini_path, L"r") != 0 || !fp) {
            update_clock_text();
            return;
        }
    }

    WCHAR section[64] = L"";
    WCHAR line[2048];
    while (fgetws(line, _countof(line), fp)) {
        WCHAR *hash = wcschr(line, L'#'); if (hash) *hash = L'\0';
        WCHAR *semi = wcschr(line, L';'); if (semi) *semi = L'\0';
        trim_ws(line);
        if (!line[0]) continue;
        if (line[0] == L'[') {
            WCHAR *end = wcschr(line, L']');
            if (end) {
                *end = L'\0';
                wcsncpy(section, line + 1, _countof(section) - 1); section[_countof(section) - 1] = L'\0';
                trim_ws(section); _wcslwr(section);
            }
            continue;
        }
        WCHAR *eq = wcschr(line, L'='); if (!eq) continue;
        *eq = L'\0';
        WCHAR *key = line, *val = eq + 1;
        trim_ws(key); trim_ws(val); _wcslwr(key);

        if (wcscmp(section, L"bar") == 0) {
            if (wcscmp(key, L"height") == 0) { int h = _wtoi(val); if (h >= 20 && h <= 64) g_bar_height = h; }
            else if (wcscmp(key, L"gap") == 0) { int g = _wtoi(val); if (g >= 0 && g <= 32) g_gap = g; }
            else if (wcscmp(key, L"order") == 0) parse_bar_order(val);
            else if (wcscmp(key, L"date_format") == 0 && val[0]) {
                wcsncpy(g_date_format, val, _countof(g_date_format) - 1); g_date_format[_countof(g_date_format) - 1] = L'\0';
            } else if (wcscmp(key, L"disk_drives") == 0 && val[0]) parse_disk_drives(val);
            else if (wcscmp(key, L"disk_drive") == 0 && val[0]) parse_disk_drives(val);
        } else if (wcscmp(section, L"keys") == 0) {
            HotkeySpec tmp;
            if (wcscmp(key, L"tile") == 0 && parse_hotkey_spec(val, &tmp)) g_hk_tile = tmp;
            else if (wcscmp(key, L"quit") == 0 && parse_hotkey_spec(val, &tmp)) g_hk_quit = tmp;
            else if (wcscmp(key, L"close_win") == 0 && parse_hotkey_spec(val, &tmp)) g_hk_close_win = tmp;
            else if (wcscmp(key, L"launcher") == 0 && parse_hotkey_spec(val, &tmp)) g_hk_launcher = tmp;
            else if (wcscmp(key, L"toggle_layout") == 0 && parse_hotkey_spec(val, &tmp)) g_hk_toggle_layout = tmp;
            else if (wcscmp(key, L"terminal") == 0 && parse_hotkey_spec(val, &tmp)) g_hk_terminal = tmp;
            else if (wcscmp(key, L"lock") == 0 && parse_hotkey_spec(val, &tmp)) g_hk_lock = tmp;
            else if (wcscmp(key, L"reload") == 0 && parse_hotkey_spec(val, &tmp)) g_hk_reload = tmp;
            else if (wcscmp(key, L"prev_ws") == 0 && parse_hotkey_spec(val, &tmp)) g_hk_prev_ws = tmp;
            else if (wcscmp(key, L"next_ws") == 0 && parse_hotkey_spec(val, &tmp)) g_hk_next_ws = tmp;
            else if (wcscmp(key, L"vol_up") == 0 && parse_hotkey_spec(val, &tmp)) g_hk_vol_up = tmp;
            else if (wcscmp(key, L"vol_down") == 0 && parse_hotkey_spec(val, &tmp)) g_hk_vol_down = tmp;
            else if (wcscmp(key, L"vol_mute") == 0 && parse_hotkey_spec(val, &tmp)) g_hk_vol_mute = tmp;
            else if (wcscmp(key, L"switch_ws_prefix") == 0) g_switch_mods = parse_mods_only(val);
            else if (wcscmp(key, L"move_ws_prefix") == 0) g_move_mods = parse_mods_only(val);
        } else if (wcscmp(section, L"binds") == 0) {
            if (wcscmp(key, L"bind") == 0 && g_custom_bind_count < MAX_CUSTOM_BINDS) {
                WCHAR *eq2 = wcschr(val, L'='); if (!eq2) continue;
                *eq2 = L'\0';
                WCHAR *spec = val, *cmd = eq2 + 1;
                trim_ws(spec); trim_ws(cmd);
                if (_wcsnicmp(cmd, L"exec:", 5) == 0) { cmd += 5; trim_ws(cmd); }
                HotkeySpec hk;
                if (cmd[0] && parse_hotkey_spec(spec, &hk)) {
                    CustomBind *cb = &g_custom_binds[g_custom_bind_count];
                    cb->id = HK_CUSTOM_BASE + g_custom_bind_count;
                    cb->hk = hk;
                    wcsncpy(cb->cmd, cmd, _countof(cb->cmd) - 1); cb->cmd[_countof(cb->cmd) - 1] = L'\0';
                    g_custom_bind_count++;
                }
            }
        } else if (wcscmp(section, L"rules") == 0) {
            int ws_id = _wtoi(val);
            if (key[0] && ws_id >= 1 && ws_id <= MAX_WS && g_rule_count < MAX_RULES) {
                wcsncpy(g_rules[g_rule_count].pattern, key, 63);
                g_rules[g_rule_count].pattern[63] = L'\0';
                g_rules[g_rule_count].ws_id = ws_id;
                g_rule_count++;
            }
        }
    }
    fclose(fp);
    update_clock_text();
}

static void reload_config(void) {
    unregister_hotkeys();
    load_config();
    register_hotkeys();
    update_slow_stats();

    RECT wa = get_work_area();
    if (g_bar_hwnd) SetWindowPos(g_bar_hwnd, HWND_TOPMOST, wa.left, wa.top, wa.right - wa.left, g_bar_height, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    if (g_vol_osd_hwnd) SetWindowPos(g_vol_osd_hwnd, HWND_TOPMOST, wa.right - VOL_OSD_W - 36, wa.top + g_bar_height + 4, VOL_OSD_W, VOL_OSD_H, SWP_NOACTIVATE);
    tile_workspace(g_current_ws);
    refresh_bar();
}

// --- Core Audio Volume Control ---
static void init_audio(void) {
    IMMDeviceEnumerator *enumerator = NULL;
    IMMDevice *device = NULL;
    if (SUCCEEDED(CoCreateInstance(&CLSID_MMDeviceEnumerator, NULL, CLSCTX_INPROC_SERVER, &IID_IMMDeviceEnumerator, (LPVOID *)&enumerator)) && enumerator) {
        if (SUCCEEDED(enumerator->lpVtbl->GetDefaultAudioEndpoint(enumerator, eRender, eConsole, &device)) && device) {
            device->lpVtbl->Activate(device, &IID_IAudioEndpointVolume, CLSCTX_INPROC_SERVER, NULL, (LPVOID *)&g_ep_vol);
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
    if (level > 0.0f && g_vol_muted) g_ep_vol->lpVtbl->SetMute(g_ep_vol, FALSE, NULL);
    sync_volume_state();
    refresh_bar(); refresh_vol_osd();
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
    refresh_bar(); refresh_vol_osd();
}

// --- Popup Volume Slider OSD ---
static void hide_volume_osd(void) {
    if (g_bar_hwnd) KillTimer(g_bar_hwnd, TIMER_VOL_OSD);
    if (g_vol_osd_hwnd && g_vol_osd_visible) {
        ShowWindow(g_vol_osd_hwnd, SW_HIDE);
        g_vol_osd_visible = FALSE; g_vol_dragging = FALSE;
    }
}

static void show_volume_osd(BOOL auto_hide) {
    if (!g_vol_osd_hwnd || !g_bar_hwnd) return;
    sync_volume_state();
    RECT brc; GetWindowRect(g_bar_hwnd, &brc);
    SetWindowPos(g_vol_osd_hwnd, HWND_TOPMOST, brc.right - VOL_OSD_W - 36, brc.bottom + 4, VOL_OSD_W, VOL_OSD_H, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    g_vol_osd_visible = TRUE;
    InvalidateRect(g_vol_osd_hwnd, NULL, FALSE);
    if (auto_hide) SetTimer(g_bar_hwnd, TIMER_VOL_OSD, 2000, NULL);
    else KillTimer(g_bar_hwnd, TIMER_VOL_OSD);
}

static void toggle_volume_osd(void) {
    if (g_vol_osd_visible) hide_volume_osd();
    else show_volume_osd(FALSE);
}

static void set_volume_from_x(int x) {
    int left = VOL_SLIDER_PAD_L, right = VOL_OSD_W - VOL_SLIDER_PAD_R, width = right - left;
    if (width <= 0) return;
    int pct = (int)(((float)(x - left) / (float)width) * 100.0f + 0.5f);
    if (pct < 0) pct = 0; if (pct > 100) pct = 100;
    set_volume_scalar((float)pct / 100.0f);
}

static void paint_vol_osd(HWND hwnd, HDC hdc) {
    (void)hwnd;
    RECT rc; GetClientRect(g_vol_osd_hwnd, &rc);
    HBRUSH bg = CreateSolidBrush(COL_ROFI_BG); FillRect(hdc, &rc, bg); DeleteObject(bg);
    int track_l = VOL_SLIDER_PAD_L, track_r = rc.right - VOL_SLIDER_PAD_R, track_cy = rc.bottom / 2;
    RECT track_rc = { track_l, track_cy - 4, track_r, track_cy + 4 };
    HBRUSH tb = CreateSolidBrush(COL_SLIDER_BG); FillRect(hdc, &track_rc, tb); DeleteObject(tb);
    int fill_w = (int)((track_r - track_l) * g_vol_level);
    if (fill_w > 0) {
        RECT fill_rc = { track_l, track_rc.top, track_l + fill_w, track_rc.bottom };
        HBRUSH fb = CreateSolidBrush(g_vol_muted ? COL_MUTED_RED : COL_WS_ACTIVE_BG); FillRect(hdc, &fill_rc, fb); DeleteObject(fb);
    }
    RECT thumb_rc = { track_l + fill_w - 3, track_cy - 8, track_l + fill_w + 3, track_cy + 8 };
    HBRUSH thb = CreateSolidBrush(RGB(255, 255, 255)); FillRect(hdc, &thumb_rc, thb); DeleteObject(thb);
    SelectObject(hdc, g_font); SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, g_vol_muted ? COL_MUTED_RED : COL_BAR_FG);
    WCHAR lbl[16];
    if (g_vol_muted) wcscpy(lbl, L"MUTE");
    else wsprintfW(lbl, L"%d%%", (int)(g_vol_level * 100.0f + 0.5f));
    RECT text_rc = { track_r + 6, 0, rc.right - 6, rc.bottom };
    DrawTextW(hdc, lbl, -1, &text_rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static LRESULT CALLBACK vol_osd_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc; GetClientRect(hwnd, &rc);
            HDC mem_dc = CreateCompatibleDC(hdc);
            HBITMAP mem_bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
            HGDIOBJ old_bmp = SelectObject(mem_dc, mem_bmp);
            paint_vol_osd(hwnd, mem_dc);
            BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem_dc, 0, 0, SRCCOPY);
            SelectObject(mem_dc, old_bmp); DeleteObject(mem_bmp); DeleteDC(mem_dc);
            EndPaint(hwnd, &ps); return 0;
        }
        case WM_LBUTTONDOWN: KillTimer(g_bar_hwnd, TIMER_VOL_OSD); g_vol_dragging = TRUE; SetCapture(hwnd); set_volume_from_x((short)LOWORD(lp)); return 0;
        case WM_MOUSEMOVE: if (g_vol_dragging) set_volume_from_x((short)LOWORD(lp)); return 0;
        case WM_LBUTTONUP: if (g_vol_dragging) { g_vol_dragging = FALSE; ReleaseCapture(); } return 0;
        case WM_RBUTTONDOWN: KillTimer(g_bar_hwnd, TIMER_VOL_OSD); toggle_mute(); return 0;
        case WM_MOUSEWHEEL: adjust_volume(GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 0.01f : -0.01f); show_volume_osd(TRUE); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void show_volume_menu(HWND hwnd) {
    hide_volume_osd();
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, IDM_VOL_100, L"100%"); AppendMenuW(menu, MF_STRING, IDM_VOL_75, L"75%");
    AppendMenuW(menu, MF_STRING, IDM_VOL_50, L"50%"); AppendMenuW(menu, MF_STRING, IDM_VOL_25, L"25%");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, IDM_VOL_MUTE, g_vol_muted ? L"Unmute" : L"Mute");
    RECT rc; GetWindowRect(hwnd, &rc); SetForegroundWindow(hwnd);
    UINT cmd = (UINT)TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTALIGN | TPM_TOPALIGN, rc.right - 72, rc.bottom, 0, hwnd, NULL);
    DestroyMenu(menu);
    if (cmd == IDM_VOL_100) set_volume_scalar(1.00f);
    else if (cmd == IDM_VOL_75) set_volume_scalar(0.75f);
    else if (cmd == IDM_VOL_50) set_volume_scalar(0.50f);
    else if (cmd == IDM_VOL_25) set_volume_scalar(0.25f);
    else if (cmd == IDM_VOL_MUTE) toggle_mute();
}

static void draw_volume_icon(HDC hdc, const RECT *vr, COLORREF color) {
    int cx = (vr->left + vr->right) / 2 - 2, cy = (vr->top + vr->bottom) / 2;
    HPEN pen = CreatePen(PS_SOLID, 1, color); HBRUSH brush = CreateSolidBrush(color);
    HGDIOBJ old_pen = SelectObject(hdc, pen), old_brush = SelectObject(hdc, brush);
    POINT cone[6] = { { cx - 6, cy - 3 }, { cx - 3, cy - 3 }, { cx + 1, cy - 6 }, { cx + 1, cy + 6 }, { cx - 3, cy + 3 }, { cx - 6, cy + 3 } };
    Polygon(hdc, cone, 6); SelectObject(hdc, old_brush); DeleteObject(brush);
    if (g_vol_muted || g_vol_level <= 0.01f) {
        HPEN rpen = CreatePen(PS_SOLID, 2, COL_MUTED_RED); SelectObject(hdc, rpen);
        MoveToEx(hdc, cx + 4, cy - 3, NULL); LineTo(hdc, cx + 9, cy + 3);
        MoveToEx(hdc, cx + 9, cy - 3, NULL); LineTo(hdc, cx + 4, cy + 3);
        SelectObject(hdc, pen); DeleteObject(rpen);
    } else {
        if (g_vol_level >= 0.15f) Arc(hdc, cx + 1, cy - 4, cx + 6, cy + 4, cx + 4, cy + 4, cx + 4, cy - 4);
        if (g_vol_level >= 0.55f) Arc(hdc, cx + 2, cy - 7, cx + 10, cy + 7, cx + 7, cy + 7, cx + 7, cy - 7);
    }
    SelectObject(hdc, old_pen); DeleteObject(pen);
}

static BOOL is_explorer_running(void) { HWND tray = FindWindowW(L"Shell_TrayWnd", NULL); return (tray && IsWindow(tray)); }

static RECT get_work_area(void) {
    POINT pt = { 0, 0 }; HMONITOR hmon = MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi; mi.cbSize = sizeof(mi); GetMonitorInfoW(hmon, &mi);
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
    for (int i = 0; i < g_saved_style_count; i++) if (g_saved_styles[i].hwnd == hwnd) { found = TRUE; break; }
    if (!found && g_saved_style_count < (MAX_WINS * 4)) {
        g_saved_styles[g_saved_style_count].hwnd = hwnd; g_saved_styles[g_saved_style_count].orig_style = style; g_saved_style_count++;
    }
    LONG_PTR new_style = style & ~(WS_SYSMENU | WS_MINIMIZEBOX | WS_MAXIMIZEBOX);
    if (new_style != style) {
        SetWindowLongPtrW(hwnd, GWL_STYLE, new_style);
        SetWindowPos(hwnd, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
    }
}

static void restore_window_buttons(void) {
    for (int i = 0; i < g_saved_style_count; i++) {
        HWND h = g_saved_styles[i].hwnd;
        if (IsWindow(h)) {
            SetWindowLongPtrW(h, GWL_STYLE, g_saved_styles[i].orig_style);
            SetWindowPos(h, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
        }
    }
    g_saved_style_count = 0;
}

static BOOL is_ignored_window(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd) || !IsWindowVisible(hwnd) || IsIconic(hwnd)) return TRUE;
    if (hwnd == g_bar_hwnd || hwnd == g_wp_hwnd || hwnd == g_rofi_hwnd || hwnd == g_vol_osd_hwnd) return TRUE;
    DWORD cloaked = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked != 0) return TRUE;
    WCHAR title[128];
    if (GetWindowTextW(hwnd, title, 128) == 0) return TRUE;
    if (wcscmp(title, L"MiniTilerBar") == 0 || wcscmp(title, L"MiniTilerLauncher") == 0 ||
        wcscmp(title, L"MiniTilerWallpaper") == 0 || wcscmp(title, L"MiniTilerVolOSD") == 0 ||
        wcscmp(title, L"MiniTilerPlasmaLock") == 0 || wcscmp(title, L"Program Manager") == 0 ||
        wcscmp(title, L"Windows Input Experience") == 0 || wcscmp(title, L"Microsoft Text Input Application") == 0 ||
        (wcscmp(title, L"Settings") == 0 && (GetWindowLongPtrW(hwnd, GWL_EXSTYLE) & WS_EX_NOREDIRECTIONBITMAP))) return TRUE;
    LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
    if ((ex & WS_EX_TOOLWINDOW) || (ex & WS_EX_NOACTIVATE)) return TRUE;
    RECT r; GetWindowRect(hwnd, &r);
    return ((r.right - r.left) < 50 || (r.bottom - r.top) < 50);
}

static void place_window_with_insets(HWND hwnd, int vx, int vy, int vw, int vh) {
    if (!IsWindow(hwnd)) return;
    ShowWindow(hwnd, SW_RESTORE);
    RECT wr, er; GetWindowRect(hwnd, &wr);
    int il = 0, it = 0, ir = 0, ib = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &er, sizeof(er)))) {
        il = er.left - wr.left; it = er.top - wr.top; ir = wr.right - er.right; ib = wr.bottom - er.bottom;
    }
    SetWindowPos(hwnd, HWND_TOP, vx - il, vy - it, vw + il + ir, vh + it + ib, SWP_NOZORDER | SWP_SHOWWINDOW);
}

static void focus_window(HWND hwnd) {
    if (!hwnd || !IsWindow(hwnd)) return;
    ShowWindow(hwnd, SW_RESTORE);
    BringWindowToTop(hwnd);
    SetForegroundWindow(hwnd);
}

static void cleanup_dead_windows(void) {
    for (int w = 1; w <= MAX_WS; w++) {
        int dst = 0;
        for (int i = 0; i < g_ws[w].count; i++) if (IsWindow(g_ws[w].wins[i])) g_ws[w].wins[dst++] = g_ws[w].wins[i];
        g_ws[w].count = dst;
        if (g_ws[w].last_focused && (!IsWindow(g_ws[w].last_focused) || find_workspace_for_hwnd(g_ws[w].last_focused) != w))
            g_ws[w].last_focused = (g_ws[w].count > 0) ? g_ws[w].wins[g_ws[w].count - 1] : NULL;
    }
}

static BOOL is_tracked(HWND hwnd) { return find_workspace_for_hwnd(hwnd) != 0; }

static void add_window_to_ws(int ws_id, HWND hwnd) {
    if (ws_id < 1 || ws_id > MAX_WS || is_tracked(hwnd)) return;
    if (g_ws[ws_id].count < MAX_WINS) {
        g_ws[ws_id].wins[g_ws[ws_id].count++] = hwnd; g_ws[ws_id].last_focused = hwnd;
        set_dwm_transitions_disabled(hwnd, TRUE); strip_window_buttons(hwnd);
    }
}

static void tile_workspace(int ws_id) {
    cleanup_dead_windows();
    Workspace *ws = &g_ws[ws_id]; int n = ws->count; if (n == 0) return;
    RECT wa = get_work_area();
    int ax = wa.left + g_gap, ay = wa.top + g_bar_height + g_gap;
    int aw = (wa.right - wa.left) - (g_gap * 2), ah = (wa.bottom - wa.top - g_bar_height) - (g_gap * 2);
    if (n == 1) { place_window_with_insets(ws->wins[0], ax, ay, aw, ah); return; }
    if (g_layout_columns) {
        int col_w = (aw - g_gap * (n - 1)) / n;
        for (int i = 0; i < n; i++) {
            int vx = ax + i * (col_w + g_gap), vw = (i < n - 1) ? col_w : (ax + aw) - vx;
            place_window_with_insets(ws->wins[i], vx, ay, vw, ah);
        }
        return;
    }
    int rx = ax, ry = ay, rw = aw, rh = ah;
    for (int i = 0; i < n; i++) {
        if (i == n - 1) { place_window_with_insets(ws->wins[i], rx, ry, rw, rh); break; }
        if (i % 2 == 0) { int w1 = (rw - g_gap) / 2; place_window_with_insets(ws->wins[i], rx, ry, w1, rh); rx += w1 + g_gap; rw -= w1 + g_gap; }
        else { int h1 = (rh - g_gap) / 2; place_window_with_insets(ws->wins[i], rx, ry, rw, h1); ry += h1 + g_gap; rh -= h1 + g_gap; }
    }
}

static BOOL CALLBACK enum_adopt_cb(HWND hwnd, LPARAM lp) {
    (void)lp;
    if (!is_ignored_window(hwnd)) {
        int target_ws = match_window_rule(hwnd);
        if (target_ws < 1 || target_ws > MAX_WS) target_ws = g_current_ws;
        add_window_to_ws(target_ws, hwnd);
        if (target_ws != g_current_ws) ShowWindow(hwnd, SW_HIDE);
    }
    return TRUE;
}
static void adopt_and_tile(void) { EnumWindows(enum_adopt_cb, 0); tile_workspace(g_current_ws); refresh_bar(); }
static BOOL CALLBACK enum_snapshot_cb(HWND hwnd, LPARAM lp) { (void)lp; if (!is_ignored_window(hwnd) && g_pending_existing_count < 128) g_pending_existing[g_pending_existing_count++] = hwnd; return TRUE; }

static void switch_workspace(int target_ws) {
    if (target_ws < 1 || target_ws > MAX_WS || target_ws == g_current_ws) return;
    HWND fg = GetForegroundWindow();
    if (find_workspace_for_hwnd(fg) == g_current_ws) g_ws[g_current_ws].last_focused = fg;
    for (int i = 0; i < g_ws[g_current_ws].count; i++) if (IsWindow(g_ws[g_current_ws].wins[i])) ShowWindow(g_ws[g_current_ws].wins[i], SW_HIDE);
    g_current_ws = target_ws; cleanup_dead_windows();
    for (int i = 0; i < g_ws[g_current_ws].count; i++) if (IsWindow(g_ws[g_current_ws].wins[i])) ShowWindow(g_ws[g_current_ws].wins[i], SW_SHOW);
    tile_workspace(g_current_ws);
    Workspace *cur = &g_ws[g_current_ws];
    if (cur->count > 0) {
        HWND target = cur->last_focused;
        if (find_workspace_for_hwnd(target) != g_current_ws) target = cur->wins[cur->count - 1];
        cur->last_focused = target; focus_window(target);
    } else cur->last_focused = NULL;
    refresh_bar();
}

static void cycle_workspace(int dir) {
    cleanup_dead_windows();
    int open_ws[MAX_WS], open_count = 0;
    for (int w = 1; w <= MAX_WS; w++) if (w == 1 || w == g_current_ws || g_ws[w].count > 0) open_ws[open_count++] = w;
    if (open_count <= 1) return;
    int cur_idx = 0;
    for (int i = 0; i < open_count; i++) if (open_ws[i] == g_current_ws) { cur_idx = i; break; }
    switch_workspace(open_ws[(cur_idx + dir + open_count) % open_count]);
}

static void move_active_to_ws(int target_ws) {
    if (target_ws < 1 || target_ws > MAX_WS || target_ws == g_current_ws) return;
    HWND hwnd = GetForegroundWindow();
    if (!hwnd || is_ignored_window(hwnd)) return;
    int old_ws = find_workspace_for_hwnd(hwnd);
    if (old_ws > 0) {
        for (int i = 0; i < g_ws[old_ws].count; i++) {
            if (g_ws[old_ws].wins[i] == hwnd) {
                for (int j = i; j < g_ws[old_ws].count - 1; j++) g_ws[old_ws].wins[j] = g_ws[old_ws].wins[j + 1];
                g_ws[old_ws].count--;
                if (g_ws[old_ws].last_focused == hwnd)
                    g_ws[old_ws].last_focused = (g_ws[old_ws].count > 0) ? g_ws[old_ws].wins[g_ws[old_ws].count - 1] : NULL;
                break;
            }
        }
    }
    add_window_to_ws(target_ws, hwnd);
    ShowWindow(hwnd, SW_HIDE);
    cleanup_dead_windows();
    tile_workspace(g_current_ws);
    if (g_ws[g_current_ws].last_focused && IsWindow(g_ws[g_current_ws].last_focused))
        focus_window(g_ws[g_current_ws].last_focused);
    refresh_bar();
}

static void restore_all_windows(void) {
    restore_window_buttons();
    for (int w = 1; w <= MAX_WS; w++) {
        for (int i = 0; i < g_ws[w].count; i++) {
            HWND h = g_ws[w].wins[i];
            if (IsWindow(h)) { set_dwm_transitions_disabled(h, FALSE); ShowWindow(h, SW_SHOW); }
        }
    }
}

// --- Screen Lock Launcher ---
static void launch_plasma_lock(void) {
    hide_volume_osd(); close_launcher();
    WCHAR exe_path[MAX_PATH] = L"", lock_path[MAX_PATH] = L"plasma_lock.exe";
    DWORD n = GetModuleFileNameW(NULL, exe_path, MAX_PATH);
    if (n > 0 && n < MAX_PATH) {
        WCHAR *slash = wcsrchr(exe_path, L'\\');
        if (slash) {
            *(slash + 1) = L'\0';
            if (wcslen(exe_path) + wcslen(L"plasma_lock.exe") < MAX_PATH) {
                wcscpy(lock_path, exe_path); wcscat(lock_path, L"plasma_lock.exe");
                if (GetFileAttributesW(lock_path) == INVALID_FILE_ATTRIBUTES) wcscpy(lock_path, L"plasma_lock.exe");
            }
        }
    }
    ShellExecuteW(NULL, L"open", lock_path, NULL, NULL, SW_SHOWNORMAL);
}

// --- Power Menu ---
static void do_power_action(UINT cmd) {
    if (cmd == IDM_LOGOFF) { ExitWindowsEx(EWX_LOGOFF, 0); return; }
    HANDLE token;
    if (OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &token)) {
        TOKEN_PRIVILEGES tkp; LookupPrivilegeValueW(NULL, SE_SHUTDOWN_NAME, &tkp.Privileges[0].Luid);
        tkp.PrivilegeCount = 1; tkp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
        AdjustTokenPrivileges(token, FALSE, &tkp, 0, NULL, 0); CloseHandle(token);
    }
    if (cmd == IDM_SHUTDOWN) ExitWindowsEx(EWX_SHUTDOWN | EWX_POWEROFF | EWX_FORCEIFHUNG, SHTDN_REASON_MAJOR_OTHER);
    else if (cmd == IDM_REBOOT) ExitWindowsEx(EWX_REBOOT | EWX_FORCEIFHUNG, SHTDN_REASON_MAJOR_OTHER);
}

static void show_power_menu(HWND hwnd) {
    hide_volume_osd();
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, IDM_LOCK, L"Lock Screen"); AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(menu, MF_STRING, IDM_SHUTDOWN, L"Shutdown"); AppendMenuW(menu, MF_STRING, IDM_REBOOT, L"Reboot");
    AppendMenuW(menu, MF_SEPARATOR, 0, NULL); AppendMenuW(menu, MF_STRING, IDM_LOGOFF, L"Sign Out");
    RECT rc; GetWindowRect(hwnd, &rc); SetForegroundWindow(hwnd);
    UINT cmd = (UINT)TrackPopupMenu(menu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTALIGN | TPM_TOPALIGN, rc.right - 36, rc.bottom, 0, hwnd, NULL);
    DestroyMenu(menu);
    if (cmd == IDM_LOCK) launch_plasma_lock(); else if (cmd != 0) do_power_action(cmd);
}

static void draw_power_icon(HDC hdc, const RECT *pr, COLORREF color) {
    int cx = (pr->left + pr->right) / 2, cy = (pr->top + pr->bottom) / 2 + 1, r = 6;
    HPEN pen = CreatePen(PS_SOLID, 2, color); HGDIOBJ old_pen = SelectObject(hdc, pen);
    Arc(hdc, cx - r, cy - r, cx + r + 1, cy + r + 1, cx - 3, cy - r, cx + 3, cy - r);
    MoveToEx(hdc, cx, cy - r - 2, NULL); LineTo(hdc, cx, cy);
    SelectObject(hdc, old_pen); DeleteObject(pen);
}

// --- Native WIC Wallpaper Loader ---
static HBITMAP load_wallpaper_wic(int target_w, int target_h) {
    WCHAR path[MAX_PATH];
    if (!ExpandEnvironmentStringsW(L"%APPDATA%\\Microsoft\\Windows\\Themes\\TranscodedWallpaper", path, MAX_PATH)) return NULL;
    if (GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES) return NULL;
    IWICImagingFactory *factory = NULL; IWICBitmapDecoder *decoder = NULL; IWICBitmapFrameDecode *frame = NULL;
    IWICBitmapScaler *scaler = NULL; IWICFormatConverter *converter = NULL; HBITMAP hbmp = NULL;
    if (FAILED(CoCreateInstance(&CLSID_WICImagingFactory, NULL, CLSCTX_INPROC_SERVER, &IID_IWICImagingFactory, (LPVOID *)&factory)) || !factory) return NULL;
    if (SUCCEEDED(factory->lpVtbl->CreateDecoderFromFilename(factory, path, NULL, GENERIC_READ, WICDecodeMetadataCacheOnDemand, &decoder)) && decoder) {
        if (SUCCEEDED(decoder->lpVtbl->GetFrame(decoder, 0, &frame)) && frame) {
            if (SUCCEEDED(factory->lpVtbl->CreateBitmapScaler(factory, &scaler)) && scaler)
                scaler->lpVtbl->Initialize(scaler, (IWICBitmapSource *)frame, (UINT)target_w, (UINT)target_h, WICBitmapInterpolationModeFant);
            if (scaler && SUCCEEDED(factory->lpVtbl->CreateFormatConverter(factory, &converter)) && converter) {
                converter->lpVtbl->Initialize(converter, (IWICBitmapSource *)scaler, &GUID_WICPixelFormat32bppBGRA, WICBitmapDitherTypeNone, NULL, 0.0, WICBitmapPaletteTypeCustom);
                BITMAPINFO bmi = { 0 }; bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER); bmi.bmiHeader.biWidth = target_w;
                bmi.bmiHeader.biHeight = -target_h; bmi.bmiHeader.biPlanes = 1; bmi.bmiHeader.biBitCount = 32; bmi.bmiHeader.biCompression = BI_RGB;
                void *bits = NULL; HDC hdc = GetDC(NULL); hbmp = CreateDIBSection(hdc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0); ReleaseDC(NULL, hdc);
                if (hbmp && bits && FAILED(converter->lpVtbl->CopyPixels(converter, NULL, (UINT)(target_w * 4), (UINT)(target_w * 4 * target_h), (BYTE *)bits))) {
                    DeleteObject(hbmp); hbmp = NULL;
                }
            }
        }
    }
    if (converter) converter->lpVtbl->Release(converter); if (scaler) scaler->lpVtbl->Release(scaler);
    if (frame) frame->lpVtbl->Release(frame); if (decoder) decoder->lpVtbl->Release(decoder); if (factory) factory->lpVtbl->Release(factory);
    return hbmp;
}

static void sync_wallpaper_visibility(void) {
    if (!g_wp_hwnd) return;
    BOOL need = !is_explorer_running();
    if (need && !g_wp_visible) { ShowWindow(g_wp_hwnd, SW_SHOWNOACTIVATE); SetWindowPos(g_wp_hwnd, HWND_BOTTOM, 0, 0, 0, 0, SWP_NOACTIVATE | SWP_NOMOVE | SWP_NOSIZE); g_wp_visible = TRUE; }
    else if (!need && g_wp_visible) { ShowWindow(g_wp_hwnd, SW_HIDE); g_wp_visible = FALSE; }
}

static LRESULT CALLBACK wp_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps); RECT rc; GetClientRect(hwnd, &rc);
        if (g_wp_bitmap) { HDC mem_dc = CreateCompatibleDC(hdc); HGDIOBJ old = SelectObject(mem_dc, g_wp_bitmap); BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem_dc, 0, 0, SRCCOPY); SelectObject(mem_dc, old); DeleteDC(mem_dc); }
        else { HBRUSH b = CreateSolidBrush(COL_WALLPAPER_BG); FillRect(hdc, &rc, b); DeleteObject(b); }
        EndPaint(hwnd, &ps); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// --- Lazy Icon Helpers & App Indexing ---
static HBITMAP icon_to_hbitmap(HICON hicon, int size) {
    if (!hicon) return NULL;
    BITMAPINFO bmi = { 0 };
    bmi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth       = size;
    bmi.bmiHeader.biHeight      = -size;
    bmi.bmiHeader.biPlanes      = 1;
    bmi.bmiHeader.biBitCount    = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void *bits = NULL;
    HDC screen_dc = GetDC(NULL);
    HDC mem_dc = CreateCompatibleDC(screen_dc);
    HBITMAP hbmp = CreateDIBSection(screen_dc, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (hbmp) {
        HGDIOBJ old = SelectObject(mem_dc, hbmp);
        DrawIconEx(mem_dc, 0, 0, hicon, size, size, 0, NULL, DI_NORMAL);
        SelectObject(mem_dc, old);
    }
    DeleteDC(mem_dc);
    ReleaseDC(NULL, screen_dc);
    return hbmp;
}

static HBITMAP load_file_icon_bitmap(const WCHAR *path) {
    if (!path || !path[0]) return NULL;
    SHFILEINFOW sfi = { 0 };
    if (SHGetFileInfoW(path, 0, &sfi, sizeof(sfi), SHGFI_ICON | SHGFI_SMALLICON) && sfi.hIcon) {
        HBITMAP hbmp = icon_to_hbitmap(sfi.hIcon, APP_ICON_SIZE);
        DestroyIcon(sfi.hIcon);
        return hbmp;
    }
    return NULL;
}

static HBITMAP load_apps_folder_icon_bitmap(const WCHAR *target) {
    const WCHAR *prefix = L"explorer.exe shell:AppsFolder\\";
    size_t plen = wcslen(prefix);
    if (!target || _wcsnicmp(target, prefix, plen) != 0) return NULL;
    const WCHAR *app_id = target + plen;
    if (!app_id[0]) return NULL;

    IShellItem *apps_folder = NULL;
    if (FAILED(SHGetKnownFolderItem(&FOLDERID_AppsFolder_C, KF_FLAG_DEFAULT, NULL, &IID_IShellItem_C, (void **)&apps_folder)) || !apps_folder)
        return NULL;

    HBITMAP hbmp = NULL;
    IEnumShellItems *enum_items = NULL;
    if (SUCCEEDED(apps_folder->lpVtbl->BindToHandler(apps_folder, NULL, &BHID_EnumItems_C, &IID_IEnumShellItems_C, (void **)&enum_items)) && enum_items) {
        IShellItem *item = NULL;
        ULONG fetched = 0;
        while (enum_items->lpVtbl->Next(enum_items, 1, &item, &fetched) == S_OK && fetched == 1) {
            PWSTR cur_id = NULL;
            if (SUCCEEDED(item->lpVtbl->GetDisplayName(item, SIGDN_PARENTRELATIVEPARSING, &cur_id)) && cur_id) {
                if (_wcsicmp(cur_id, app_id) == 0) {
                    IShellItemImageFactory *img_factory = NULL;
                    if (SUCCEEDED(item->lpVtbl->QueryInterface(item, &IID_IShellItemImageFactory_C, (void **)&img_factory)) && img_factory) {
                        SIZE sz = { APP_ICON_SIZE, APP_ICON_SIZE };
                        if (FAILED(img_factory->lpVtbl->GetImage(img_factory, sz, SIIGBF_ICONONLY, &hbmp)))
                            hbmp = NULL;
                        img_factory->lpVtbl->Release(img_factory);
                    }
                    CoTaskMemFree(cur_id);
                    item->lpVtbl->Release(item);
                    break;
                }
                CoTaskMemFree(cur_id);
            }
            item->lpVtbl->Release(item);
        }
        enum_items->lpVtbl->Release(enum_items);
    }
    apps_folder->lpVtbl->Release(apps_folder);
    return hbmp;
}

static void free_app_icons(void) {
    for (int i = 0; i < g_app_count; i++) {
        if (g_apps[i].hbmp) {
            DeleteObject(g_apps[i].hbmp);
            g_apps[i].hbmp = NULL;
        }
        g_apps[i].icon_loaded = FALSE;
    }
}

static void add_app(const WCHAR *name, const WCHAR *target, const WCHAR *category, BOOL is_shortcut, BOOL is_apps_folder) {
    if (g_app_count >= MAX_APPS) return;
    for (int i = 0; i < g_app_count; i++) {
        if (_wcsicmp(g_apps[i].name, name) == 0) return;
    }
    wcsncpy(g_apps[g_app_count].name, name, 127); g_apps[g_app_count].name[127] = L'\0';
    wcsncpy(g_apps[g_app_count].target, target, (MAX_PATH * 2) - 1); g_apps[g_app_count].target[(MAX_PATH * 2) - 1] = L'\0';
    const WCHAR *cat = (category && category[0]) ? category : L"General";
    wcsncpy(g_apps[g_app_count].category, cat, 63); g_apps[g_app_count].category[63] = L'\0';
    g_apps[g_app_count].is_shortcut = is_shortcut;
    g_apps[g_app_count].is_apps_folder = is_apps_folder;
    g_apps[g_app_count].icon_loaded = FALSE;
    g_apps[g_app_count].hbmp = NULL;
    g_app_count++;
}

static void scan_dir_for_lnk(const WCHAR *dir, const WCHAR *category) {
    WCHAR pattern[MAX_PATH]; wsprintfW(pattern, L"%s\\*", dir);
    WIN32_FIND_DATAW fd; HANDLE hFind = FindFirstFileW(pattern, &fd);
    if (hFind == INVALID_HANDLE_VALUE) return;
    do {
        if (wcscmp(fd.cFileName, L".") == 0 || wcscmp(fd.cFileName, L"..") == 0) continue;
        WCHAR full[MAX_PATH]; wsprintfW(full, L"%s\\%s", dir, fd.cFileName);
        if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
            const WCHAR *next_cat = (category && category[0]) ? category : fd.cFileName;
            scan_dir_for_lnk(full, next_cat);
        } else {
            size_t len = wcslen(fd.cFileName);
            if (len > 4 && _wcsicmp(fd.cFileName + len - 4, L".lnk") == 0) {
                WCHAR name[128]; size_t nlen = (len - 4 < 127) ? (len - 4) : 127;
                wcsncpy(name, fd.cFileName, nlen); name[nlen] = L'\0';
                WCHAR lower[128]; wcscpy(lower, name); _wcslwr(lower);
                if (!wcsstr(lower, L"uninstall")) add_app(name, full, category, TRUE, FALSE);
            }
        }
    } while (FindNextFileW(hFind, &fd) && g_app_count < MAX_APPS);
    FindClose(hFind);
}

static void scan_apps_folder(void) {
    if (g_apps_folder_scanned) return;
    g_apps_folder_scanned = TRUE;

    IShellItem *apps_folder = NULL;
    if (FAILED(SHGetKnownFolderItem(&FOLDERID_AppsFolder_C, KF_FLAG_DEFAULT, NULL, &IID_IShellItem_C, (void **)&apps_folder)) || !apps_folder)
        return;

    IEnumShellItems *enum_items = NULL;
    if (SUCCEEDED(apps_folder->lpVtbl->BindToHandler(apps_folder, NULL, &BHID_EnumItems_C, &IID_IEnumShellItems_C, (void **)&enum_items)) && enum_items) {
        IShellItem *item = NULL;
        ULONG fetched = 0;
        while (enum_items->lpVtbl->Next(enum_items, 1, &item, &fetched) == S_OK && fetched == 1 && g_app_count < MAX_APPS) {
            PWSTR name = NULL, app_id = NULL;
            if (SUCCEEDED(item->lpVtbl->GetDisplayName(item, SIGDN_NORMALDISPLAY, &name)) &&
                SUCCEEDED(item->lpVtbl->GetDisplayName(item, SIGDN_PARENTRELATIVEPARSING, &app_id))) {
                if (name && name[0] && app_id && app_id[0]) {
                    WCHAR lower[128]; wcsncpy(lower, name, 127); lower[127] = L'\0'; _wcslwr(lower);
                    if (!wcsstr(lower, L"uninstall")) {
                        WCHAR cmd[MAX_PATH * 2]; wsprintfW(cmd, L"explorer.exe shell:AppsFolder\\%s", app_id);
                        add_app(name, cmd, L"Apps", TRUE, TRUE);
                    }
                }
            }
            if (name) CoTaskMemFree(name);
            if (app_id) CoTaskMemFree(app_id);
            item->lpVtbl->Release(item);
        }
        enum_items->lpVtbl->Release(enum_items);
    }
    apps_folder->lpVtbl->Release(apps_folder);
}

static int cmp_app_entry(const void *a, const void *b) {
    const AppEntry *ea = (const AppEntry *)a;
    const AppEntry *eb = (const AppEntry *)b;
    int c = _wcsicmp(ea->category, eb->category);
    if (c != 0) return c;
    return _wcsicmp(ea->name, eb->name);
}

static void ensure_apps_indexed(BOOL include_apps_folder) {
    if (!g_apps_indexed) {
        g_app_count = 0;
        add_app(L"Terminal",             L"wt.exe",         L"System", FALSE, FALSE);
        add_app(L"PowerShell",           L"powershell.exe", L"System", FALSE, FALSE);
        add_app(L"Command Prompt (cmd)", L"cmd.exe",        L"System", FALSE, FALSE);
        add_app(L"Notepad",              L"notepad.exe",    L"System", FALSE, FALSE);
        add_app(L"Calculator",           L"calc.exe",       L"System", FALSE, FALSE);
        add_app(L"File Explorer",        L"explorer.exe",   L"System", FALSE, FALSE);

        WCHAR path[MAX_PATH];
        if (ExpandEnvironmentStringsW(L"%PROGRAMDATA%\\Microsoft\\Windows\\Start Menu\\Programs", path, MAX_PATH))
            scan_dir_for_lnk(path, L"");
        if (ExpandEnvironmentStringsW(L"%APPDATA%\\Microsoft\\Windows\\Start Menu\\Programs", path, MAX_PATH))
            scan_dir_for_lnk(path, L"");

        g_apps_indexed = TRUE;
        qsort(g_apps, (size_t)g_app_count, sizeof(AppEntry), cmp_app_entry);
    }

    if (include_apps_folder && !g_apps_folder_scanned) {
        scan_apps_folder();
        qsort(g_apps, (size_t)g_app_count, sizeof(AppEntry), cmp_app_entry);
    }
}

static HBITMAP ensure_app_icon(int idx) {
    if (idx < 0 || idx >= g_app_count) return NULL;
    AppEntry *a = &g_apps[idx];
    if (a->icon_loaded) return a->hbmp;
    a->icon_loaded = TRUE;
    if (a->is_apps_folder) a->hbmp = load_apps_folder_icon_bitmap(a->target);
    else a->hbmp = load_file_icon_bitmap(a->target);
    return a->hbmp;
}

static void launch_target(const WCHAR *target) {
    if (!target || !target[0]) return;
    g_pending_existing_count = 0; EnumWindows(enum_snapshot_cb, 0);
    g_pending_expires = GetTickCount() + 6000; g_pending_active = TRUE;

    if (GetFileAttributesW(target) != INVALID_FILE_ATTRIBUTES) {
        ShellExecuteW(NULL, L"open", target, NULL, NULL, SW_SHOWNORMAL);
        return;
    }

    WCHAR cmdline[MAX_PATH * 2]; wcsncpy(cmdline, target, _countof(cmdline) - 1); cmdline[_countof(cmdline) - 1] = L'\0';
    WCHAR *args = NULL;
    if (cmdline[0] == L'"') {
        WCHAR *q = wcschr(cmdline + 1, L'"');
        if (q) { *q = L'\0'; args = q + 1; while (*args == L' ') args++; }
        ShellExecuteW(NULL, L"open", cmdline + 1, (args && *args) ? args : NULL, NULL, SW_SHOWNORMAL);
        return;
    }
    WCHAR *sp = wcschr(cmdline, L' ');
    if (sp) { *sp = L'\0'; args = sp + 1; while (*args == L' ') args++; }
    ShellExecuteW(NULL, L"open", cmdline, (args && *args) ? args : NULL, NULL, SW_SHOWNORMAL);
}

// --- XFCE-Style Applications Popup Menu ---
static void show_apps_menu(HWND hwnd, const RECT *btn_rc) {
    hide_volume_osd();
    close_launcher();
    ensure_apps_indexed(TRUE);

    HMENU root = CreatePopupMenu();
    WCHAR cats[MAX_APP_CATS][64];
    HMENU submenus[MAX_APP_CATS];
    int cat_count = 0;

    for (int i = 0; i < g_app_count; i++) {
        const WCHAR *c = g_apps[i].category[0] ? g_apps[i].category : L"General";
        int ci = -1;
        for (int k = 0; k < cat_count; k++) {
            if (_wcsicmp(cats[k], c) == 0) { ci = k; break; }
        }
        if (ci < 0 && cat_count < MAX_APP_CATS) {
            ci = cat_count++;
            wcsncpy(cats[ci], c, 63); cats[ci][63] = L'\0';
            submenus[ci] = CreatePopupMenu();
            AppendMenuW(root, MF_POPUP, (UINT_PTR)submenus[ci], cats[ci]);
        }
        if (ci >= 0) {
            HBITMAP hbmp = ensure_app_icon(i);
            MENUITEMINFOW mii = { 0 };
            mii.cbSize = sizeof(mii);
            mii.fMask = MIIM_ID | MIIM_STRING | (hbmp ? MIIM_BITMAP : 0);
            mii.wID = (UINT)(IDM_APP_BASE + i);
            mii.dwTypeData = g_apps[i].name;
            mii.hbmpItem = hbmp;
            InsertMenuItemW(submenus[ci], (UINT)GetMenuItemCount(submenus[ci]), TRUE, &mii);
        }
    }

    if (cat_count == 0) AppendMenuW(root, MF_STRING | MF_GRAYED, 0, L"No applications indexed");

    RECT brc; GetWindowRect(hwnd, &brc);
    SetForegroundWindow(hwnd);
    UINT cmd = (UINT)TrackPopupMenu(
        root, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_TOPALIGN,
        brc.left + btn_rc->left, brc.bottom, 0, hwnd, NULL
    );
    DestroyMenu(root);

    if (cmd >= IDM_APP_BASE && (int)(cmd - IDM_APP_BASE) < g_app_count) {
        launch_target(g_apps[cmd - IDM_APP_BASE].target);
    }
}

// --- Native Rofi-Style Launcher Popup (with 16x16 Icons) ---
static void close_launcher(void) {
    if (g_rofi_hwnd && IsWindow(g_rofi_hwnd)) {
        DestroyWindow(g_rofi_hwnd);
        g_rofi_hwnd = NULL; g_rofi_edit = NULL; g_rofi_list = NULL;
    }
}

static void update_launcher_results(void) {
    if (!g_rofi_edit || !g_rofi_list) return;
    WCHAR q[128]; GetWindowTextW(g_rofi_edit, q, 128); _wcslwr(q);
    SendMessageW(g_rofi_list, LB_RESETCONTENT, 0, 0); g_match_count = 0;
    for (int i = 0; i < g_app_count && g_match_count < 12; i++) {
        WCHAR lower[128]; wcscpy(lower, g_apps[i].name); _wcslwr(lower);
        if (q[0] == L'\0' || wcsncmp(lower, q, wcslen(q)) == 0) g_match_idx[g_match_count++] = i;
    }
    if (q[0] != L'\0') {
        for (int i = 0; i < g_app_count && g_match_count < 12; i++) {
            WCHAR lower[128]; wcscpy(lower, g_apps[i].name); _wcslwr(lower);
            if (wcsstr(lower, q) && wcsncmp(lower, q, wcslen(q)) != 0) g_match_idx[g_match_count++] = i;
        }
    }
    for (int i = 0; i < g_match_count; i++) {
        AppEntry *a = &g_apps[g_match_idx[i]];
        SendMessageW(g_rofi_list, LB_ADDSTRING, 0, (LPARAM)a->name);
    }
    if (g_match_count > 0) SendMessageW(g_rofi_list, LB_SETCURSEL, 0, 0);
}

static void submit_launcher(void) {
    if (!g_rofi_edit || !g_rofi_list) return;
    int sel = (int)SendMessageW(g_rofi_list, LB_GETCURSEL, 0, 0);
    WCHAR raw[128]; GetWindowTextW(g_rofi_edit, raw, 128);
    WCHAR target[MAX_PATH * 2] = L"";
    if (sel != LB_ERR && sel < g_match_count) wcscpy(target, g_apps[g_match_idx[sel]].target);
    else if (raw[0] != L'\0') wcscpy(target, raw);
    close_launcher(); if (target[0] != L'\0') launch_target(target);
}

static LRESULT CALLBACK edit_sub_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_KEYDOWN) {
        if (wp == VK_ESCAPE) { close_launcher(); return 0; }
        if (wp == VK_RETURN) { submit_launcher(); return 0; }
        if (wp == VK_DOWN || wp == VK_UP) {
            int cur = (int)SendMessageW(g_rofi_list, LB_GETCURSEL, 0, 0), next = (wp == VK_DOWN) ? cur + 1 : cur - 1;
            if (next < 0) next = 0; if (next >= g_match_count) next = g_match_count - 1;
            if (g_match_count > 0) SendMessageW(g_rofi_list, LB_SETCURSEL, next, 0); return 0;
        }
    }
    return CallWindowProcW(g_orig_edit_proc, hwnd, msg, wp, lp);
}

static LRESULT CALLBACK list_sub_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_KEYDOWN) { if (wp == VK_ESCAPE) { close_launcher(); return 0; } if (wp == VK_RETURN) { submit_launcher(); return 0; } }
    return CallWindowProcW(g_orig_list_proc, hwnd, msg, wp, lp);
}

static LRESULT CALLBACK rofi_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_MEASUREITEM: {
            MEASUREITEMSTRUCT *mis = (MEASUREITEMSTRUCT *)lp;
            if (mis->CtlID == 102) { mis->itemHeight = ROFI_ITEM_H; return TRUE; }
            break;
        }
        case WM_DRAWITEM: {
            DRAWITEMSTRUCT *dis = (DRAWITEMSTRUCT *)lp;
            if (dis->CtlID == 102 && dis->itemID != (UINT)-1 && (int)dis->itemID < g_match_count) {
                BOOL selected = (dis->itemState & ODS_SELECTED) != 0;
                HBRUSH bg = CreateSolidBrush(selected ? COL_ROFI_SEL : COL_ROFI_BG);
                FillRect(dis->hDC, &dis->rcItem, bg);
                DeleteObject(bg);

                int app_idx = g_match_idx[dis->itemID];
                HBITMAP hbmp = ensure_app_icon(app_idx);
                if (hbmp) {
                    HDC mem_dc = CreateCompatibleDC(dis->hDC);
                    HGDIOBJ old = SelectObject(mem_dc, hbmp);
                    int iy = dis->rcItem.top + ((dis->rcItem.bottom - dis->rcItem.top) - APP_ICON_SIZE) / 2;
                    BitBlt(dis->hDC, dis->rcItem.left + 6, iy, APP_ICON_SIZE, APP_ICON_SIZE, mem_dc, 0, 0, SRCCOPY);
                    SelectObject(mem_dc, old);
                    DeleteDC(mem_dc);
                }

                RECT tr = dis->rcItem;
                tr.left += 28;
                SetBkMode(dis->hDC, TRANSPARENT);
                SetTextColor(dis->hDC, selected ? RGB(255, 255, 255) : COL_BAR_FG);
                SelectObject(dis->hDC, g_rofi_font);
                DrawTextW(dis->hDC, g_apps[app_idx].name, -1, &tr, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
                return TRUE;
            }
            break;
        }
        case WM_COMMAND:
            if (LOWORD(wp) == 101 && HIWORD(wp) == EN_CHANGE) update_launcher_results();
            else if (LOWORD(wp) == 102 && HIWORD(wp) == LBN_DBLCLK) submit_launcher();
            return 0;
        case WM_CTLCOLOREDIT: SetTextColor((HDC)wp, RGB(255, 255, 255)); SetBkColor((HDC)wp, COL_ROFI_INPUT); return (LRESULT)g_br_rofi_input;
        case WM_CTLCOLORLISTBOX: SetTextColor((HDC)wp, COL_BAR_FG); SetBkColor((HDC)wp, COL_ROFI_BG); return (LRESULT)g_br_rofi_bg;
        case WM_DESTROY: g_rofi_hwnd = NULL; return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

static void toggle_launcher(void) {
    hide_volume_osd();
    if (g_rofi_hwnd && IsWindow(g_rofi_hwnd)) { close_launcher(); return; }
    ensure_apps_indexed(FALSE);
    RECT wa = get_work_area(); int pw = 560, ph = 340;
    int px = wa.left + ((wa.right - wa.left) - pw) / 2, py = wa.top + ((wa.bottom - wa.top) - ph) / 3;
    g_rofi_hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"MiniTilerRofiClass", L"MiniTilerLauncher", WS_POPUP | WS_BORDER | WS_VISIBLE, px, py, pw, ph, NULL, NULL, g_hInst, NULL);
    g_rofi_edit = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL, 10, 10, pw - 20, 26, g_rofi_hwnd, (HMENU)101, g_hInst, NULL);
    SendMessageW(g_rofi_edit, WM_SETFONT, (WPARAM)g_rofi_font, TRUE); g_orig_edit_proc = (WNDPROC)SetWindowLongPtrW(g_rofi_edit, GWLP_WNDPROC, (LONG_PTR)edit_sub_proc);
    g_rofi_list = CreateWindowExW(0, L"LISTBOX", L"", WS_CHILD | WS_VISIBLE | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | LBS_OWNERDRAWFIXED | LBS_HASSTRINGS, 10, 44, pw - 20, ph - 54, g_rofi_hwnd, (HMENU)102, g_hInst, NULL);
    SendMessageW(g_rofi_list, WM_SETFONT, (WPARAM)g_rofi_font, TRUE); g_orig_list_proc = (WNDPROC)SetWindowLongPtrW(g_rofi_list, GWLP_WNDPROC, (LONG_PTR)list_sub_proc);
    update_launcher_results(); focus_window(g_rofi_hwnd); SetFocus(g_rofi_edit);
}

// --- Low-Level Keyboard Hook (guard for Alt+Space fallback) ---
static LRESULT CALLBACK kb_hook_proc(int nCode, WPARAM wp, LPARAM lp) {
    if (nCode == HC_ACTION) {
        KBDLLHOOKSTRUCT *kb = (KBDLLHOOKSTRUCT *)lp;
        if (kb->vkCode == VK_SPACE) {
            BOOL alt_down = ((kb->flags & LLKHF_ALTDOWN) != 0) ||
                            ((GetAsyncKeyState(VK_MENU) & 0x8000) != 0);
            if ((wp == WM_KEYDOWN || wp == WM_SYSKEYDOWN) && alt_down) {
                if (!g_alt_space_swallowed) {
                    g_alt_space_swallowed = TRUE;
                    PostMessageW(g_bar_hwnd, WM_OPEN_LAUNCHER, 0, 0);
                }
                return 1;
            }
            if ((wp == WM_KEYUP || wp == WM_SYSKEYUP) && g_alt_space_swallowed) {
                g_alt_space_swallowed = FALSE;
                return 1;
            }
        }
    }
    return CallNextHookEx(g_kb_hook, nCode, wp, lp);
}

// --- WinEvent Hooks (with [rules] routing & hardened Steam teardown) ---
static void CALLBACK win_event_cb(HWINEVENTHOOK hook, DWORD event, HWND hwnd, LONG idObject, LONG idChild, DWORD dwEventThread, DWORD dwmsEventTime) {
    (void)hook; (void)idChild; (void)dwEventThread; (void)dwmsEventTime;
    if (idObject != OBJID_WINDOW) return;
    if (event == EVENT_SYSTEM_FOREGROUND) {
        if (hwnd && hwnd != g_bar_hwnd && hwnd != g_wp_hwnd && hwnd != g_rofi_hwnd && hwnd != g_vol_osd_hwnd && IsWindow(hwnd)) {
            int ws_id = find_workspace_for_hwnd(hwnd); if (ws_id > 0) g_ws[ws_id].last_focused = hwnd;
            GetWindowTextW(hwnd, g_active_title, 128); refresh_bar();
        }
    } else if (event == EVENT_OBJECT_DESTROY) {
        int ws_of_win = find_workspace_for_hwnd(hwnd);
        if (ws_of_win > 0) {
            int before = g_ws[ws_of_win].count;
            cleanup_dead_windows();
            if (ws_of_win == g_current_ws && g_current_ws > 1 && before > 0 && g_ws[g_current_ws].count == 0) {
                int fallback = 1;
                for (int w = MAX_WS; w >= 1; w--) if (g_ws[w].count > 0) { fallback = w; break; }
                switch_workspace(fallback);
            } else {
                if (ws_of_win == g_current_ws) tile_workspace(g_current_ws);
                refresh_bar();
            }
        }
    } else if (event == EVENT_OBJECT_SHOW && g_pending_active) {
        if (GetTickCount() > g_pending_expires) { g_pending_active = FALSE; return; }
        BOOL existed = FALSE; for (int i = 0; i < g_pending_existing_count; i++) if (g_pending_existing[i] == hwnd) { existed = TRUE; break; }
        if (!existed && !is_ignored_window(hwnd)) {
            g_pending_active = FALSE;
            int target_ws = match_window_rule(hwnd);
            if (target_ws < 1 || target_ws > MAX_WS) target_ws = g_current_ws;
            add_window_to_ws(target_ws, hwnd);
            if (target_ws != g_current_ws) {
                ShowWindow(hwnd, SW_HIDE);
            } else {
                tile_workspace(g_current_ws);
                focus_window(hwnd);
                SetTimer(g_bar_hwnd, TIMER_RETILE, 500, NULL);
            }
            refresh_bar();
        }
    }
}

// --- 3-Zone Bar Layout & Painting ---
static int measure_bar_item_width(HDC hdc, BarItem *item, int *out_ws_count, int *out_ws_ids) {
    SIZE sz = { 0, 0 };
    const WCHAR *txt = NULL;
    switch (item->type) {
        case BAR_ITEM_APPS:
            GetTextExtentPoint32W(hdc, L"Apps", 4, &sz);
            return sz.cx + 20;
        case BAR_ITEM_WORKSPACES: {
            int cnt = 0, wsum = 0;
            for (int w = 1; w <= MAX_WS; w++) {
                if (w != g_current_ws && g_ws[w].count == 0 && w > 1) continue;
                out_ws_ids[cnt++] = w; wsum += (cnt > 1 ? 2 : 0) + 32;
            }
            *out_ws_count = cnt; return wsum;
        }
        case BAR_ITEM_DISK: {
            int wsum = 0;
            for (int d = 0; d < g_disk_count; d++) {
                GetTextExtentPoint32W(hdc, g_disks[d].label, (int)wcslen(g_disks[d].label), &sz);
                wsum += (d > 0 ? 4 : 0) + sz.cx + 16;
            }
            return wsum;
        }
        case BAR_ITEM_CPU:     txt = g_cpu_text; break;
        case BAR_ITEM_RAM:     txt = g_ram_text; break;
        case BAR_ITEM_IP:      txt = g_ip_text; break;
        case BAR_ITEM_BATTERY: txt = g_battery_text; break;
        case BAR_ITEM_UPTIME:  txt = g_uptime_text; break;
        case BAR_ITEM_CLOCK:   txt = g_clock_text; break;
        case BAR_ITEM_VOLUME:
        case BAR_ITEM_POWER:
        case BAR_ITEM_QUIT:    return 36;
        case BAR_ITEM_TITLE:
        default:               return 0;
    }
    GetTextExtentPoint32W(hdc, txt, (int)wcslen(txt), &sz);
    return sz.cx + 16;
}

static void populate_sub_rects(HDC hdc, BarItem *it, int left) {
    it->disk_rects_count = 0;
    if (it->type == BAR_ITEM_WORKSPACES) {
        int wx = left;
        for (int k = 0; k < it->ws_rects_count; k++) {
            SetRect(&it->ws_rects[k], wx, 0, wx + 32, g_bar_height);
            wx += 34;
        }
    } else if (it->type == BAR_ITEM_DISK) {
        int dx = left;
        for (int d = 0; d < g_disk_count; d++) {
            SIZE dsz = { 0, 0 };
            GetTextExtentPoint32W(hdc, g_disks[d].label, (int)wcslen(g_disks[d].label), &dsz);
            int dw = dsz.cx + 16;
            SetRect(&it->disk_rects[d], dx, 0, dx + dw, g_bar_height);
            dx += dw + 4;
        }
        it->disk_rects_count = g_disk_count;
    }
}

static void layout_bar(HWND hwnd, HDC hdc, const RECT *rc) {
    (void)hwnd;
    HGDIOBJ old_font = SelectObject(hdc, g_font);
    int left_x = rc->left + 2, right_x = rc->right - 2, title_idx = -1;
    int center_indices[MAX_BAR_ITEMS], center_widths[MAX_BAR_ITEMS], center_count = 0, center_total_w = 0;

    for (int i = 0; i < g_bar_item_count; i++) {
        BarItem *it = &g_bar_items[i]; it->ws_rects_count = 0; it->disk_rects_count = 0;
        if (it->zone != BAR_ZONE_LEFT) continue;
        if (it->type == BAR_ITEM_TITLE) { title_idx = i; continue; }
        int w = measure_bar_item_width(hdc, it, &it->ws_rects_count, it->ws_ids);
        SetRect(&it->rect, left_x, 0, left_x + w, g_bar_height);
        populate_sub_rects(hdc, it, left_x);
        left_x += w + 4;
    }
    for (int i = g_bar_item_count - 1; i >= 0; i--) {
        BarItem *it = &g_bar_items[i];
        if (it->zone != BAR_ZONE_RIGHT) continue;
        if (it->type == BAR_ITEM_TITLE) { title_idx = i; continue; }
        int w = measure_bar_item_width(hdc, it, &it->ws_rects_count, it->ws_ids);
        SetRect(&it->rect, right_x - w, 0, right_x, g_bar_height);
        populate_sub_rects(hdc, it, right_x - w);
        right_x -= (w + 4);
    }
    for (int i = 0; i < g_bar_item_count; i++) {
        BarItem *it = &g_bar_items[i];
        if (it->zone != BAR_ZONE_CENTER) continue;
        if (it->type == BAR_ITEM_TITLE) { title_idx = i; continue; }
        int w = measure_bar_item_width(hdc, it, &it->ws_rects_count, it->ws_ids);
        center_indices[center_count] = i; center_widths[center_count] = w; center_total_w += w + (center_count > 0 ? 4 : 0); center_count++;
    }
    int center_start = ((rc->left + rc->right) - center_total_w) / 2;
    if (center_start < left_x + 6) center_start = left_x + 6;
    if (center_start + center_total_w > right_x - 6) center_start = (right_x - 6) - center_total_w;
    if (center_start < left_x) center_start = left_x;
    int cx = center_start;
    for (int c = 0; c < center_count; c++) {
        BarItem *it = &g_bar_items[center_indices[c]]; int w = center_widths[c];
        SetRect(&it->rect, cx, 0, cx + w, g_bar_height);
        populate_sub_rects(hdc, it, cx);
        cx += w + 4;
    }
    if (title_idx >= 0) {
        int tr_right = (center_count > 0) ? (center_start - 8) : (right_x - 6), tr_left = left_x + 6;
        if (tr_right < tr_left) tr_right = tr_left;
        SetRect(&g_bar_items[title_idx].rect, tr_left, 0, tr_right, g_bar_height);
    }
    SelectObject(hdc, old_font);
}

static void paint_bar(HWND hwnd, HDC hdc) {
    RECT rc; GetClientRect(g_bar_hwnd, &rc);
    HBRUSH bg = CreateSolidBrush(COL_BAR_BG); FillRect(hdc, &rc, bg); DeleteObject(bg);
    layout_bar(hwnd, hdc, &rc);
    SelectObject(hdc, g_font); SetBkMode(hdc, TRANSPARENT);

    for (int i = 0; i < g_bar_item_count; i++) {
        BarItem *it = &g_bar_items[i];
        switch (it->type) {
            case BAR_ITEM_APPS: {
                HBRUSH ab = CreateSolidBrush(g_apps_hovered ? COL_WS_ACTIVE_BG : COL_WS_INACT_BG);
                FillRect(hdc, &it->rect, ab); DeleteObject(ab);
                SetTextColor(hdc, RGB(255, 255, 255));
                DrawTextW(hdc, L"Apps", -1, &it->rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                break;
            }
            case BAR_ITEM_WORKSPACES:
                for (int k = 0; k < it->ws_rects_count; k++) {
                    int w = it->ws_ids[k]; RECT wr = it->ws_rects[k];
                    HBRUSH wb = CreateSolidBrush(w == g_current_ws ? COL_WS_ACTIVE_BG : COL_WS_INACT_BG); FillRect(hdc, &wr, wb); DeleteObject(wb);
                    WCHAR lbl[8]; wsprintfW(lbl, L"%d", w);
                    SetTextColor(hdc, w == g_current_ws ? COL_WS_ACTIVE_FG : (g_ws[w].count > 0 ? COL_WS_OCC_FG : COL_WS_INACT_FG));
                    DrawTextW(hdc, lbl, -1, &wr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                }
                break;
            case BAR_ITEM_DISK:
                for (int d = 0; d < it->disk_rects_count; d++) {
                    RECT dr = it->disk_rects[d];
                    HBRUSH db = CreateSolidBrush(COL_WS_INACT_BG); FillRect(hdc, &dr, db); DeleteObject(db);
                    SetTextColor(hdc, g_disks[d].available ? COL_EXTRA_FG : COL_WS_INACT_FG);
                    DrawTextW(hdc, g_disks[d].label, -1, &dr, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
                }
                break;
            case BAR_ITEM_TITLE:   SetTextColor(hdc, COL_BAR_FG); DrawTextW(hdc, g_active_title, -1, &it->rect, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS); break;
            case BAR_ITEM_CPU:     SetTextColor(hdc, COL_CPU_FG); DrawTextW(hdc, g_cpu_text, -1, &it->rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE); break;
            case BAR_ITEM_RAM:     SetTextColor(hdc, COL_RAM_FG); DrawTextW(hdc, g_ram_text, -1, &it->rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE); break;
            case BAR_ITEM_IP:      SetTextColor(hdc, COL_EXTRA_FG); DrawTextW(hdc, g_ip_text, -1, &it->rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE); break;
            case BAR_ITEM_BATTERY: SetTextColor(hdc, COL_EXTRA_FG); DrawTextW(hdc, g_battery_text, -1, &it->rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE); break;
            case BAR_ITEM_UPTIME:  SetTextColor(hdc, COL_EXTRA_FG); DrawTextW(hdc, g_uptime_text, -1, &it->rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE); break;
            case BAR_ITEM_CLOCK:   SetTextColor(hdc, COL_BAR_FG); DrawTextW(hdc, g_clock_text, -1, &it->rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS); break;
            case BAR_ITEM_VOLUME:  { HBRUSH vb = CreateSolidBrush((g_vol_hovered || g_vol_osd_visible) ? COL_WS_ACTIVE_BG : COL_QUIT_BG); FillRect(hdc, &it->rect, vb); DeleteObject(vb); draw_volume_icon(hdc, &it->rect, RGB(255, 255, 255)); break; }
            case BAR_ITEM_POWER:   { HBRUSH pb = CreateSolidBrush(g_pwr_hovered ? COL_WS_ACTIVE_BG : COL_QUIT_BG); FillRect(hdc, &it->rect, pb); DeleteObject(pb); draw_power_icon(hdc, &it->rect, RGB(255, 255, 255)); break; }
            case BAR_ITEM_QUIT:    { HBRUSH qb = CreateSolidBrush(g_quit_hovered ? COL_QUIT_HOVER : COL_QUIT_BG); FillRect(hdc, &it->rect, qb); DeleteObject(qb); SetTextColor(hdc, RGB(255, 255, 255)); DrawTextW(hdc, L"X", -1, &it->rect, DT_CENTER | DT_VCENTER | DT_SINGLELINE); break; }
            default: break;
        }
    }
}

static BarItem *hit_test_bar(POINT pt) { for (int i = 0; i < g_bar_item_count; i++) if (PtInRect(&g_bar_items[i].rect, pt)) return &g_bar_items[i]; return NULL; }

static LRESULT CALLBACK bar_wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_ERASEBKGND: return 1;
        case WM_PAINT: {
            PAINTSTRUCT ps; HDC hdc = BeginPaint(hwnd, &ps); RECT rc; GetClientRect(hwnd, &rc);
            HDC mem_dc = CreateCompatibleDC(hdc); HBITMAP mem_bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
            HGDIOBJ old_bmp = SelectObject(mem_dc, mem_bmp); paint_bar(hwnd, mem_dc);
            BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem_dc, 0, 0, SRCCOPY);
            SelectObject(mem_dc, old_bmp); DeleteObject(mem_bmp); DeleteDC(mem_dc); EndPaint(hwnd, &ps); return 0;
        }
        case WM_OPEN_LAUNCHER: toggle_launcher(); return 0;
        case WM_TIMER:
            if (wp == TIMER_CLOCK) { update_clock_text(); refresh_bar(); }
            else if (wp == TIMER_STATS) { update_system_stats(); refresh_bar(); }
            else if (wp == TIMER_SLOW_STATS) { update_slow_stats(); refresh_bar(); }
            else if (wp == TIMER_WALLPAPER) { sync_wallpaper_visibility(); }
            else if (wp == TIMER_RETILE) { KillTimer(hwnd, TIMER_RETILE); tile_workspace(g_current_ws); }
            else if (wp == TIMER_VOL_OSD) { hide_volume_osd(); refresh_bar(); }
            return 0;
        case WM_MOUSEMOVE: {
            POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) }; BarItem *hit = hit_test_bar(pt);
            int ahov = (hit && hit->type == BAR_ITEM_APPS) ? 1 : 0;
            int qhov = (hit && hit->type == BAR_ITEM_QUIT) ? 1 : 0, phov = (hit && hit->type == BAR_ITEM_POWER) ? 1 : 0, vhov = (hit && hit->type == BAR_ITEM_VOLUME) ? 1 : 0;
            if (ahov != g_apps_hovered || qhov != g_quit_hovered || phov != g_pwr_hovered || vhov != g_vol_hovered) {
                g_apps_hovered = ahov; g_quit_hovered = qhov; g_pwr_hovered = phov; g_vol_hovered = vhov; refresh_bar();
            }
            return 0;
        }
        case WM_MOUSEWHEEL: {
            POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) }; ScreenToClient(hwnd, &pt); BarItem *hit = hit_test_bar(pt);
            if (hit && hit->type == BAR_ITEM_VOLUME) { adjust_volume(GET_WHEEL_DELTA_WPARAM(wp) > 0 ? 0.01f : -0.01f); show_volume_osd(TRUE); return 0; }
            break;
        }
        case WM_LBUTTONDOWN: {
            POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) }; BarItem *hit = hit_test_bar(pt);
            if (!hit) { hide_volume_osd(); return 0; }
            if (hit->type == BAR_ITEM_APPS) { show_apps_menu(hwnd, &hit->rect); return 0; }
            if (hit->type == BAR_ITEM_QUIT) { PostQuitMessage(0); return 0; }
            if (hit->type == BAR_ITEM_POWER) { show_power_menu(hwnd); return 0; }
            if (hit->type == BAR_ITEM_VOLUME) { toggle_volume_osd(); refresh_bar(); return 0; }
            hide_volume_osd();
            if (hit->type == BAR_ITEM_WORKSPACES) {
                for (int k = 0; k < hit->ws_rects_count; k++) if (PtInRect(&hit->ws_rects[k], pt)) { switch_workspace(hit->ws_ids[k]); return 0; }
            } else if (hit->type == BAR_ITEM_DISK) {
                for (int d = 0; d < hit->disk_rects_count; d++) {
                    if (PtInRect(&hit->disk_rects[d], pt)) {
                        WCHAR root[16]; wsprintfW(root, L"%c:\\", g_disks[d].letter); launch_target(root); return 0;
                    }
                }
            }
            return 0;
        }
        case WM_RBUTTONDOWN: {
            POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) }; BarItem *hit = hit_test_bar(pt);
            if (hit && hit->type == BAR_ITEM_VOLUME) { show_volume_menu(hwnd); return 0; }
            break;
        }
        case WM_DESTROY: PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// --- Hotkey Registration ---
static void register_hotkeys(void) {
    if (g_hotkeys_registered) return;
    RegisterHotKey(NULL, HK_TILE, g_hk_tile.mods, g_hk_tile.vk); RegisterHotKey(NULL, HK_QUIT, g_hk_quit.mods, g_hk_quit.vk);
    RegisterHotKey(NULL, HK_CLOSE_WIN, g_hk_close_win.mods, g_hk_close_win.vk); RegisterHotKey(NULL, HK_LAUNCHER_D, g_hk_launcher.mods, g_hk_launcher.vk);
    RegisterHotKey(NULL, HK_LAUNCHER_SPACE, MOD_ALT, VK_SPACE);
    RegisterHotKey(NULL, HK_TOGGLE_LAYOUT, g_hk_toggle_layout.mods, g_hk_toggle_layout.vk); RegisterHotKey(NULL, HK_TERMINAL, g_hk_terminal.mods, g_hk_terminal.vk);
    RegisterHotKey(NULL, HK_PREV_WS, g_hk_prev_ws.mods, g_hk_prev_ws.vk); RegisterHotKey(NULL, HK_NEXT_WS, g_hk_next_ws.mods, g_hk_next_ws.vk);
    RegisterHotKey(NULL, HK_LOCK, g_hk_lock.mods, g_hk_lock.vk); RegisterHotKey(NULL, HK_RELOAD_CFG, g_hk_reload.mods, g_hk_reload.vk);
    RegisterHotKey(NULL, HK_VOL_UP, g_hk_vol_up.mods, g_hk_vol_up.vk); RegisterHotKey(NULL, HK_VOL_DOWN, g_hk_vol_down.mods, g_hk_vol_down.vk); RegisterHotKey(NULL, HK_VOL_MUTE, g_hk_vol_mute.mods, g_hk_vol_mute.vk);
    for (int i = 1; i <= MAX_WS; i++) { UINT vk = (i < 10) ? ('0' + i) : '0'; RegisterHotKey(NULL, HK_SWITCH_BASE + i, g_switch_mods, vk); RegisterHotKey(NULL, HK_MOVE_BASE + i, g_move_mods, vk); }
    for (int i = 0; i < g_custom_bind_count; i++) RegisterHotKey(NULL, g_custom_binds[i].id, g_custom_binds[i].hk.mods, g_custom_binds[i].hk.vk);
    g_hotkeys_registered = TRUE;
}

static void unregister_hotkeys(void) {
    if (!g_hotkeys_registered) return;
    UnregisterHotKey(NULL, HK_TILE); UnregisterHotKey(NULL, HK_QUIT); UnregisterHotKey(NULL, HK_CLOSE_WIN); UnregisterHotKey(NULL, HK_LAUNCHER_D);
    UnregisterHotKey(NULL, HK_LAUNCHER_SPACE);
    UnregisterHotKey(NULL, HK_TOGGLE_LAYOUT); UnregisterHotKey(NULL, HK_TERMINAL); UnregisterHotKey(NULL, HK_PREV_WS); UnregisterHotKey(NULL, HK_NEXT_WS);
    UnregisterHotKey(NULL, HK_LOCK); UnregisterHotKey(NULL, HK_RELOAD_CFG); UnregisterHotKey(NULL, HK_VOL_UP); UnregisterHotKey(NULL, HK_VOL_DOWN); UnregisterHotKey(NULL, HK_VOL_MUTE);
    for (int i = 1; i <= MAX_WS; i++) { UnregisterHotKey(NULL, HK_SWITCH_BASE + i); UnregisterHotKey(NULL, HK_MOVE_BASE + i); }
    for (int i = 0; i < g_custom_bind_count; i++) UnregisterHotKey(NULL, g_custom_binds[i].id);
    g_hotkeys_registered = FALSE;
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    (void)hPrev; (void)lpCmd; (void)nShow; g_hInst = hInst;
    g_mutex = CreateMutexW(NULL, FALSE, L"Global\\MiniTilerCSingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) { if (g_mutex) CloseHandle(g_mutex); return 0; }

    CoInitializeEx(NULL, COINIT_APARTMENTTHREADED);
    init_audio(); load_config();

    g_br_rofi_bg = CreateSolidBrush(COL_ROFI_BG); g_br_rofi_input = CreateSolidBrush(COL_ROFI_INPUT);
    g_font = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");
    g_rofi_font = CreateFontW(17, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");

    WNDCLASSW wc = { 0 }; wc.hInstance = hInst; wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.lpfnWndProc = bar_wnd_proc; wc.lpszClassName = L"MiniTilerBarClass"; RegisterClassW(&wc);
    wc.lpfnWndProc = wp_wnd_proc; wc.lpszClassName = L"MiniTilerWallpaperClass"; RegisterClassW(&wc);
    wc.lpfnWndProc = vol_osd_wnd_proc; wc.lpszClassName = L"MiniTilerVolOSDClass"; RegisterClassW(&wc);
    wc.lpfnWndProc = rofi_wnd_proc; wc.hbrBackground = g_br_rofi_bg; wc.lpszClassName = L"MiniTilerRofiClass"; RegisterClassW(&wc);

    update_system_stats(); update_slow_stats();

    POINT pt = { 0, 0 }; MONITORINFO mi; mi.cbSize = sizeof(mi); GetMonitorInfoW(MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY), &mi);
    int mon_w = mi.rcMonitor.right - mi.rcMonitor.left, mon_h = mi.rcMonitor.bottom - mi.rcMonitor.top;
    g_wp_bitmap = load_wallpaper_wic(mon_w, mon_h);
    g_wp_hwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"MiniTilerWallpaperClass", L"MiniTilerWallpaper", WS_POPUP, mi.rcMonitor.left, mi.rcMonitor.top, mon_w, mon_h, NULL, NULL, hInst, NULL);
    sync_wallpaper_visibility();

    RECT wa = get_work_area();
    g_bar_hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"MiniTilerBarClass", L"MiniTilerBar", WS_POPUP | WS_VISIBLE, wa.left, wa.top, wa.right - wa.left, g_bar_height, NULL, NULL, hInst, NULL);
    g_vol_osd_hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"MiniTilerVolOSDClass", L"MiniTilerVolOSD", WS_POPUP | WS_BORDER, wa.right - VOL_OSD_W - 36, wa.top + g_bar_height + 4, VOL_OSD_W, VOL_OSD_H, NULL, NULL, hInst, NULL);

    register_hotkeys();
    g_kb_hook = SetWindowsHookExW(WH_KEYBOARD_LL, kb_hook_proc, NULL, 0);
    DWORD ev_flags = WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS;
    g_hook_fg = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_FOREGROUND, NULL, win_event_cb, 0, 0, ev_flags);
    g_hook_obj = SetWinEventHook(EVENT_OBJECT_DESTROY, EVENT_OBJECT_SHOW, NULL, win_event_cb, 0, 0, ev_flags);

    SetTimer(g_bar_hwnd, TIMER_CLOCK, 1000, NULL);
    SetTimer(g_bar_hwnd, TIMER_STATS, 5000, NULL);
    SetTimer(g_bar_hwnd, TIMER_SLOW_STATS, 30000, NULL);
    SetTimer(g_bar_hwnd, TIMER_WALLPAPER, 15000, NULL);

    adopt_and_tile();

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        if (msg.message == WM_HOTKEY) {
            int id = (int)msg.wParam;
            if (id == HK_TILE) adopt_and_tile();
            else if (id == HK_QUIT) break;
            else if (id == HK_CLOSE_WIN) { HWND fg = GetForegroundWindow(); if (fg && !is_ignored_window(fg)) PostMessageW(fg, WM_CLOSE, 0, 0); }
            else if (id == HK_LAUNCHER_D || id == HK_LAUNCHER_SPACE) toggle_launcher();
            else if (id == HK_TOGGLE_LAYOUT) { g_layout_columns = !g_layout_columns; tile_workspace(g_current_ws); }
            else if (id == HK_TERMINAL) launch_target(L"wt.exe");
            else if (id == HK_PREV_WS) cycle_workspace(-1);
            else if (id == HK_NEXT_WS) cycle_workspace(1);
            else if (id == HK_LOCK) launch_plasma_lock();
            else if (id == HK_RELOAD_CFG) reload_config();
            else if (id == HK_VOL_UP) { adjust_volume(0.01f); show_volume_osd(TRUE); }
            else if (id == HK_VOL_DOWN) { adjust_volume(-0.01f); show_volume_osd(TRUE); }
            else if (id == HK_VOL_MUTE) { toggle_mute(); show_volume_osd(TRUE); }
            else if (id > HK_SWITCH_BASE && id <= HK_SWITCH_BASE + MAX_WS) switch_workspace(id - HK_SWITCH_BASE);
            else if (id > HK_MOVE_BASE && id <= HK_MOVE_BASE + MAX_WS) move_active_to_ws(id - HK_MOVE_BASE);
            else if (id >= HK_CUSTOM_BASE && id < HK_CUSTOM_BASE + g_custom_bind_count) launch_target(g_custom_binds[id - HK_CUSTOM_BASE].cmd);
        }
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }

    unregister_hotkeys();
    if (g_hook_fg) UnhookWinEvent(g_hook_fg); if (g_hook_obj) UnhookWinEvent(g_hook_obj); if (g_kb_hook) UnhookWindowsHookEx(g_kb_hook);
    restore_all_windows();
    free_app_icons();
    if (g_ip_buf) { free(g_ip_buf); g_ip_buf = NULL; g_ip_buf_len = 0; }
    if (g_ep_vol) g_ep_vol->lpVtbl->Release(g_ep_vol);
    if (g_wp_bitmap) DeleteObject(g_wp_bitmap); if (g_font) DeleteObject(g_font); if (g_rofi_font) DeleteObject(g_rofi_font);
    if (g_br_rofi_bg) DeleteObject(g_br_rofi_bg); if (g_br_rofi_input) DeleteObject(g_br_rofi_input);
    CoUninitialize(); if (g_mutex) CloseHandle(g_mutex);
    return 0;
}