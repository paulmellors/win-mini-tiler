#define UNICODE
#define _UNICODE
#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <math.h>
#include <stdio.h>
#include <wchar.h>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#endif

// Change this to your desired unlock password/PIN
static const WCHAR *UNLOCK_PASSWORD = L"1234";

#define TIMER_PLASMA 1
#define RENDER_W     320
#define RENDER_H     180

static HINSTANCE g_hInst = NULL;
static HWND g_hwnd = NULL;
static HFONT g_font_title = NULL;
static HFONT g_font_input = NULL;

static BOOL g_locked_prompt = FALSE;
static WCHAR g_input[64] = L"";
static WCHAR g_status[128] = L"Move mouse or press a key to unlock";
static DWORD g_phase = 0;

static BITMAPINFO g_bmi;
static DWORD *g_pixels = NULL;

static void render_plasma(void) {
    if (!g_pixels) return;
    double t = (double)g_phase * 0.04;

    for (int y = 0; y < RENDER_H; y++) {
        double fy = (double)y / (double)RENDER_H;
        for (int x = 0; x < RENDER_W; x++) {
            double fx = (double)x / (double)RENDER_W;

            double v1 = sin(fx * 10.0 + t);
            double v2 = sin(10.0 * (fx * sin(t * 0.5) + fy * cos(t * 0.33)) + t);
            double cx = fx + 0.5 * sin(t * 0.2);
            double cy = fy + 0.5 * cos(t * 0.3);
            double v3 = sin(sqrt(100.0 * (cx * cx + cy * cy) + 1.0) + t);

            double v = (v1 + v2 + v3) / 3.0; // -1..1
            double hue = (v + 1.0) * 0.5;

            int r = (int)(127.5 + 127.5 * sin(hue * 6.2831853 + 0.0));
            int g = (int)(127.5 + 127.5 * sin(hue * 6.2831853 + 2.0943951));
            int b = (int)(127.5 + 127.5 * sin(hue * 6.2831853 + 4.1887902));

            g_pixels[y * RENDER_W + x] = (DWORD)((r << 16) | (g << 8) | b);
        }
    }
    g_phase++;
}

static void draw_lock_overlay(HDC hdc, const RECT *rc) {
    int box_w = 420;
    int box_h = 190;
    RECT box = {
        (rc->right - box_w) / 2,
        (rc->bottom - box_h) / 2,
        (rc->right + box_w) / 2,
        (rc->bottom + box_h) / 2
    };

    HBRUSH bg = CreateSolidBrush(RGB(20, 22, 26));
    HPEN border = CreatePen(PS_SOLID, 2, RGB(76, 120, 153));
    HGDIOBJ old_b = SelectObject(hdc, bg);
    HGDIOBJ old_p = SelectObject(hdc, border);
    Rectangle(hdc, box.left, box.top, box.right, box.bottom);
    SelectObject(hdc, old_p);
    SelectObject(hdc, old_b);
    DeleteObject(border);
    DeleteObject(bg);

    SetBkMode(hdc, TRANSPARENT);
    SelectObject(hdc, g_font_title);
    SetTextColor(hdc, RGB(240, 240, 240));
    RECT r_title = { box.left + 16, box.top + 18, box.right - 16, box.top + 52 };
    DrawTextW(hdc, L"SESSION LOCKED", -1, &r_title, DT_CENTER | DT_SINGLELINE);

    WCHAR masked[64] = L"";
    size_t len = wcslen(g_input);
    if (len > 63) len = 63;
    for (size_t i = 0; i < len; i++) masked[i] = L'*';
    masked[len] = L'\0';

    RECT r_box = { box.left + 40, box.top + 64, box.right - 40, box.top + 108 };
    HBRUSH in_bg = CreateSolidBrush(RGB(38, 42, 48));
    FillRect(hdc, &r_box, in_bg);
    DeleteObject(in_bg);
    FrameRect(hdc, &r_box, (HBRUSH)GetStockObject(WHITE_BRUSH));

    SelectObject(hdc, g_font_input);
    SetTextColor(hdc, RGB(255, 255, 255));
    DrawTextW(hdc, masked[0] ? masked : L"Enter password + Enter", -1, &r_box, DT_CENTER | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, g_font_title);
    SetTextColor(hdc, RGB(180, 190, 200));
    RECT r_stat = { box.left + 16, box.top + 126, box.right - 16, box.top + 168 };
    DrawTextW(hdc, g_status, -1, &r_stat, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static void wake_lock_prompt(void) {
    if (!g_locked_prompt) {
        g_locked_prompt = TRUE;
        ShowCursor(TRUE);
        wcscpy(g_status, L"Enter password and press Enter");
        if (g_hwnd) InvalidateRect(g_hwnd, NULL, FALSE);
    }
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CREATE:
            SetTimer(hwnd, TIMER_PLASMA, 33, NULL);
            ShowCursor(FALSE);
            return 0;

        case WM_TIMER:
            if (wp == TIMER_PLASMA) {
                render_plasma();
                InvalidateRect(hwnd, NULL, FALSE);
            }
            return 0;

        case WM_MOUSEMOVE: {
            static POINT last_pt = { -9999, -9999 };
            POINT pt = { (short)LOWORD(lp), (short)HIWORD(lp) };
            if (last_pt.x != -9999 &&
                (abs(pt.x - last_pt.x) > 8 || abs(pt.y - last_pt.y) > 8)) {
                wake_lock_prompt();
            }
            last_pt = pt;
            return 0;
        }

        case WM_LBUTTONDOWN:
        case WM_RBUTTONDOWN:
            wake_lock_prompt();
            return 0;

        case WM_CHAR: {
            wake_lock_prompt();
            WCHAR ch = (WCHAR)wp;
            if (ch == L'\r' || ch == L'\n') {
                if (wcscmp(g_input, UNLOCK_PASSWORD) == 0) {
                    DestroyWindow(hwnd);
                } else {
                    g_input[0] = L'\0';
                    wcscpy(g_status, L"Incorrect password");
                    InvalidateRect(hwnd, NULL, FALSE);
                }
                return 0;
            }
            if (ch == L'\b') {
                size_t len = wcslen(g_input);
                if (len > 0) g_input[len - 1] = L'\0';
                InvalidateRect(hwnd, NULL, FALSE);
                return 0;
            }
            if (ch >= 32) {
                size_t len = wcslen(g_input);
                if (len < 62) {
                    g_input[len] = ch;
                    g_input[len + 1] = L'\0';
                    InvalidateRect(hwnd, NULL, FALSE);
                }
            }
            return 0;
        }

        case WM_KEYDOWN:
            wake_lock_prompt();
            if (wp == VK_ESCAPE) {
                g_input[0] = L'\0';
                wcscpy(g_status, L"Cleared — enter password");
                InvalidateRect(hwnd, NULL, FALSE);
                return 0;
            }
            return 0;

        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);

            HDC mem_dc = CreateCompatibleDC(hdc);
            HBITMAP mem_bmp = CreateCompatibleBitmap(hdc, rc.right, rc.bottom);
            HGDIOBJ old_bmp = SelectObject(mem_dc, mem_bmp);

            StretchDIBits(
                mem_dc,
                0, 0, rc.right, rc.bottom,
                0, 0, RENDER_W, RENDER_H,
                g_pixels, &g_bmi, DIB_RGB_COLORS, SRCCOPY
            );

            if (g_locked_prompt) {
                draw_lock_overlay(mem_dc, &rc);
            }

            BitBlt(hdc, 0, 0, rc.right, rc.bottom, mem_dc, 0, 0, SRCCOPY);
            SelectObject(mem_dc, old_bmp);
            DeleteObject(mem_bmp);
            DeleteDC(mem_dc);
            EndPaint(hwnd, &ps);
            return 0;
        }

        case WM_DESTROY:
            KillTimer(hwnd, TIMER_PLASMA);
            ShowCursor(TRUE);
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    (void)hPrev; (void)lpCmd; (void)nShow;
    g_hInst = hInst;

    g_pixels = (DWORD *)VirtualAlloc(NULL, RENDER_W * RENDER_H * sizeof(DWORD), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
    if (!g_pixels) return 1;

    ZeroMemory(&g_bmi, sizeof(g_bmi));
    g_bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    g_bmi.bmiHeader.biWidth = RENDER_W;
    g_bmi.bmiHeader.biHeight = -RENDER_H;
    g_bmi.bmiHeader.biPlanes = 1;
    g_bmi.bmiHeader.biBitCount = 32;
    g_bmi.bmiHeader.biCompression = BI_RGB;

    g_font_title = CreateFontW(22, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");
    g_font_input = CreateFontW(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, FIXED_PITCH, L"Consolas");

    WNDCLASSW wc = { 0 };
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = hInst;
    wc.lpszClassName = L"MiniTilerPlasmaLockClass";
    RegisterClassW(&wc);

    int w = GetSystemMetrics(SM_CXSCREEN);
    int h = GetSystemMetrics(SM_CYSCREEN);

    g_hwnd = CreateWindowExW(
        WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
        wc.lpszClassName, L"MiniTilerPlasmaLock",
        WS_POPUP | WS_VISIBLE,
        0, 0, w, h,
        NULL, NULL, hInst, NULL
    );

    SetForegroundWindow(g_hwnd);
    SetFocus(g_hwnd);
    render_plasma();

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (g_font_title) DeleteObject(g_font_title);
    if (g_font_input) DeleteObject(g_font_input);
    if (g_pixels) VirtualFree(g_pixels, 0, MEM_RELEASE);
    return 0;
}