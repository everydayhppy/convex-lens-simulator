#define WIN32_LEAN_AND_MEAN
#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <wchar.h>

#define BENCH_CM 130.0
#define F_MIN 4.0
#define F_MAX 30.0
#define SUPERSAMPLE 2
#define PREVIEW_W 230
#define PREVIEW_H 220
#define LENS_R_MIN 1.8
#define LENS_R_MAX 7.5
#define ID_EDIT_F 101
#define ID_EDIT_U 102
#define ID_EDIT_V 103
#define ID_EDIT_D 104

enum { DRAG_NONE = 0, DRAG_OBJ, DRAG_OBJH, DRAG_LENS, DRAG_SCREEN, DRAG_F, DRAG_PREVIEW, DRAG_LENSD };

static HWND  g_hwnd;
static int   g_W = 1280, g_H = 820;
static double g_scale = 9.7, g_left = 10.0;
static int   g_axisY = 447, g_canvasTop = 64, g_canvasBottom = 702;

static double g_objX = 28.0, g_lensX = 58.0, g_screenX = 73.0;
static double g_f = 10.0, g_objH = 2.5;
static double g_lensR = 3.4; /* 透镜半口径（cm），可拖动上下边缘调整 */
static int    g_showRays = 1;
static int    g_showRay1 = 1, g_showRay2 = 1, g_showRay3 = 1;
static int    g_showNormal = 0;
static int    g_showGuides = 1;
static int    g_fullscreen = 0;
static DWORD  g_toastUntil = 0;
static wchar_t g_toast[160] = L"";
static LONG   g_savedStyle = 0;
static WINDOWPLACEMENT g_savedPlace;
static int    g_drag = DRAG_NONE;
static int    g_srcType = 0; /* 0 = F light source, 1 = arrow */
static int    g_showPreview = 1;
static int    g_showScreen = 1;
static int    g_previewX = 0, g_previewY = 0;
static int    g_previewDragDX = 0, g_previewDragDY = 0;
static int    g_previewInit = 0;

static HFONT g_fTitle, g_fHead, g_fBody, g_fSmall, g_fBold, g_fValue;
static HDC   g_backDC;
static HBITMAP g_backBmp;
static int   g_backW, g_backH;

static RECT g_btnRays, g_btnReset, g_btnHelp, g_btnFull, g_btnCopy, g_btnSource, g_btnScreen, g_slider;
static RECT g_optRays, g_optRay1, g_optRay2, g_optRay3, g_optNormal, g_optGuides, g_optPreview;
static RECT g_previewRect, g_previewHeader;
static void SyncEditFields(void);
static RECT g_edF, g_edU, g_edV, g_edD;
static HWND g_hEdF, g_hEdU, g_hEdV, g_hEdD;
static WNDPROC g_oldEditProc;
static int g_inSync = 0;

typedef struct {
    double u, v, m, hi;
    int state; /* 0 none, 1 real, 2 virtual */
} Calc;

static double clampd(double v, double a, double b) {
    if (v < a) return a;
    if (v > b) return b;
    return v;
}

static COLORREF blendc(COLORREF a, COLORREF b, double t) {
    if (t < 0) t = 0;
    if (t > 1) t = 1;
    int r = (int)(GetRValue(a) + (GetRValue(b) - GetRValue(a)) * t);
    int g = (int)(GetGValue(a) + (GetGValue(b) - GetGValue(a)) * t);
    int bl = (int)(GetBValue(a) + (GetBValue(b) - GetBValue(a)) * t);
    return RGB(r, g, bl);
}

static void ResetSim(void) {
    g_objX = 28.0;
    g_lensX = 58.0;
    g_screenX = 73.0;
    g_f = 10.0;
    g_objH = 2.5;
    g_lensR = 3.4;
    g_showRays = 1;
    g_showScreen = 1;
    g_showRay1 = 1;
    g_showRay2 = 1;
    g_showRay3 = 1;
    g_showNormal = 0;
    g_showGuides = 1;
    g_srcType = 0;
    g_showPreview = 1;
    g_showScreen = 1;
    g_drag = DRAG_NONE;
}

static void UpdateMetrics(void) {
    RECT rc;
    GetClientRect(g_hwnd, &rc);
    g_W = rc.right;
    g_H = rc.bottom;
    if (g_W < 400) g_W = 400;
    if (g_H < 300) g_H = 300;
    g_left = 10.0;
    g_scale = (g_W - 20.0) / BENCH_CM;
    g_canvasTop = 64;
    g_canvasBottom = g_H - 176;
    g_axisY = g_canvasTop + (int)((g_canvasBottom - g_canvasTop) * 0.60);

    g_btnRays  = (RECT){ 24, g_H - 160, 176, g_H - 128 };
    g_btnReset = (RECT){ 188, g_H - 160, 288, g_H - 128 };
    g_btnHelp  = (RECT){ 300, g_H - 160, 400, g_H - 128 };
    g_btnFull  = (RECT){ 412, g_H - 160, 512, g_H - 128 };
    g_btnCopy  = (RECT){ 524, g_H - 160, 624, g_H - 128 };
    g_btnSource = (RECT){ 636, g_H - 160, 768, g_H - 128 };
    g_btnScreen = (RECT){ 780, g_H - 160, 880, g_H - 128 };

    if (!g_previewInit) {
        g_previewX = g_W - PREVIEW_W - 18;
        g_previewY = 280;
        g_previewInit = 1;
    }
    if (g_previewX < 8) g_previewX = 8;
    if (g_previewY < g_canvasTop + 4) g_previewY = g_canvasTop + 4;
    if (g_previewX + PREVIEW_W > g_W - 8) g_previewX = g_W - PREVIEW_W - 8;
    if (g_previewY + PREVIEW_H > g_canvasBottom - 6) g_previewY = g_canvasBottom - PREVIEW_H - 6;
    g_previewRect = (RECT){ g_previewX, g_previewY, g_previewX + PREVIEW_W, g_previewY + PREVIEW_H };
    g_previewHeader = (RECT){ g_previewX, g_previewY, g_previewX + PREVIEW_W, g_previewY + 34 };

    g_slider.left  = 230;
    g_slider.right = g_W - 60;
    g_slider.top   = g_H - 112;
    g_slider.bottom= g_H - 84;

    g_edF = (RECT){ 82, g_H - 70, 160, g_H - 40 };
    g_edU = (RECT){ 234, g_H - 70, 312, g_H - 40 };
    g_edV = (RECT){ 386, g_H - 70, 464, g_H - 40 };
    g_edD = (RECT){ 546, g_H - 70, 630, g_H - 40 };
    if (g_hEdF) MoveWindow(g_hEdF, g_edF.left, g_edF.top, g_edF.right - g_edF.left, g_edF.bottom - g_edF.top, TRUE);
    if (g_hEdU) MoveWindow(g_hEdU, g_edU.left, g_edU.top, g_edU.right - g_edU.left, g_edU.bottom - g_edU.top, TRUE);
    if (g_hEdV) MoveWindow(g_hEdV, g_edV.left, g_edV.top, g_edV.right - g_edV.left, g_edV.bottom - g_edV.top, TRUE);
    if (g_hEdD) MoveWindow(g_hEdD, g_edD.left, g_edD.top, g_edD.right - g_edD.left, g_edD.bottom - g_edD.top, TRUE);

    int ox = g_W - 304;
    int oy = 74;
    g_optRays   = (RECT){ ox + 10, oy + 34, g_W - 26, oy + 56 };
    g_optRay1   = (RECT){ ox + 10, oy + 56, g_W - 26, oy + 78 };
    g_optRay2   = (RECT){ ox + 10, oy + 78, g_W - 26, oy + 100 };
    g_optRay3   = (RECT){ ox + 10, oy + 100, g_W - 26, oy + 122 };
    g_optNormal = (RECT){ ox + 10, oy + 122, g_W - 26, oy + 144 };
    g_optGuides = (RECT){ ox + 10, oy + 144, g_W - 26, oy + 166 };
    g_optPreview = (RECT){ ox + 10, oy + 166, g_W - 26, oy + 188 };
}

static int X2S(double x) { return (int)(g_left + x * g_scale + 0.5); }
static double S2X(int px) { return (px - g_left) / g_scale; }
static int Y2S(double y) { return g_axisY - (int)(y * g_scale + (y >= 0 ? 0.5 : -0.5)); }

static Calc Compute(void) {
    Calc c;
    c.u = g_lensX - g_objX;
    c.v = 0;
    c.m = 0;
    c.hi = 0;
    c.state = 0;
    if (c.u <= 0.01) return c;
    if (fabs(c.u - g_f) < 0.04) return c;
    c.v = c.u * g_f / (c.u - g_f);
    c.m = fabs(c.v / c.u);
    c.hi = -g_objH * (c.v / c.u);
    c.state = (c.v > 0) ? 1 : 2;
    return c;
}

/* ---------- GDI helpers ---------- */

static HFONT MakeFont(int px, int weight) {
    return CreateFontW(-px, 0, 0, 0, weight, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");
}

static void FillC(HDC dc, RECT r, COLORREF c) {
    HBRUSH b = CreateSolidBrush(c);
    FillRect(dc, &r, b);
    DeleteObject(b);
}

static void RoundBox(HDC dc, RECT r, int rad, COLORREF fill, COLORREF border, int bw) {
    HBRUSH b = CreateSolidBrush(fill);
    HPEN p = CreatePen(PS_SOLID, bw, border);
    HGDIOBJ ob = SelectObject(dc, b);
    HGDIOBJ op = SelectObject(dc, p);
    RoundRect(dc, r.left, r.top, r.right, r.bottom, rad, rad);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(b);
    DeleteObject(p);
}

static void LineC(HDC dc, int x1, int y1, int x2, int y2, COLORREF c, int w) {
    HPEN p = CreatePen(PS_SOLID, w, c);
    HGDIOBJ op = SelectObject(dc, p);
    MoveToEx(dc, x1, y1, NULL);
    LineTo(dc, x2, y2);
    SelectObject(dc, op);
    DeleteObject(p);
}

static void DashC(HDC dc, int x1, int y1, int x2, int y2, COLORREF c) {
    HPEN p = CreatePen(PS_DASH, 1, c);
    HGDIOBJ op = SelectObject(dc, p);
    MoveToEx(dc, x1, y1, NULL);
    LineTo(dc, x2, y2);
    SelectObject(dc, op);
    DeleteObject(p);
}

static void DrawStr(HDC dc, int x, int y, const wchar_t *s, COLORREF c, HFONT f) {
    HGDIOBJ of = SelectObject(dc, f);
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    TextOutW(dc, x, y, s, (int)wcslen(s));
    SelectObject(dc, of);
}

static void DrawStrR(HDC dc, int right, int y, const wchar_t *s, COLORREF c, HFONT f) {
    SIZE sz;
    HGDIOBJ of = SelectObject(dc, f);
    GetTextExtentPoint32W(dc, s, (int)wcslen(s), &sz);
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    TextOutW(dc, right - sz.cx, y, s, (int)wcslen(s));
    SelectObject(dc, of);
}

static void DrawStrC(HDC dc, int cx, int y, const wchar_t *s, COLORREF c, HFONT f) {
    SIZE sz;
    HGDIOBJ of = SelectObject(dc, f);
    GetTextExtentPoint32W(dc, s, (int)wcslen(s), &sz);
    SetTextColor(dc, c);
    SetBkMode(dc, TRANSPARENT);
    TextOutW(dc, cx - sz.cx / 2, y, s, (int)wcslen(s));
    SelectObject(dc, of);
}

static void ArrowC(HDC dc, int x, int yBase, int yTip, COLORREF c, int width, BOOL dashed) {
    HPEN p = CreatePen(dashed ? PS_DASH : PS_SOLID, dashed ? 1 : width, c);
    HGDIOBJ op = SelectObject(dc, p);
    MoveToEx(dc, x, yBase, NULL);
    LineTo(dc, x, yTip);
    int dir = (yTip < yBase) ? -1 : 1;
    int len = abs(yTip - yBase);
    int ah = 11 + width * 2;
    int aw = 6 + width;
    if (ah > len * 2 / 3) ah = len * 2 / 3;
    if (ah < 4) ah = 4;
    if (aw > ah * 3 / 5) aw = ah * 3 / 5;
    if (aw < 3) aw = 3;
    MoveToEx(dc, x, yTip, NULL);
    LineTo(dc, x - aw, yTip - dir * ah);
    MoveToEx(dc, x, yTip, NULL);
    LineTo(dc, x + aw, yTip - dir * ah);
    SelectObject(dc, op);
    DeleteObject(p);
}

static void DrawSourcePx(HDC dc, int x, int axisY, int tipY, int type, COLORREF col, int thick, int dashed) {
    if (type == 0) {
        int h = abs(tipY - axisY);
        if (h < 4) return;
        int dir = (tipY < axisY) ? 1 : -1;
        int w = h * 62 / 100;
        if (w < 8) w = 8;
        int mid = (axisY + tipY) / 2;
        if (dashed) {
            DashC(dc, x, axisY, x, tipY, col);
            DashC(dc, x, tipY, x + dir * w, tipY, col);
            DashC(dc, x, mid, x + dir * (w * 2 / 3), mid, col);
        } else {
            LineC(dc, x, axisY, x, tipY, col, thick);
            LineC(dc, x, tipY, x + dir * w, tipY, col, thick);
            LineC(dc, x, mid, x + dir * (w * 2 / 3), mid, col, thick);
        }
    } else {
        ArrowC(dc, x, axisY, tipY, col, thick, dashed ? TRUE : FALSE);
    }
}

static void DrawBlurredSource(HDC dc, int x, int axisY, int tipY, int type,
                              COLORREF col, int thick, int blurPx) {
    if (blurPx < 1) {
        DrawSourcePx(dc, x, axisY, tipY, type, col, thick, 0);
        return;
    }
    for (int i = 0; i < 9; i++) {
        double t = 0.10 + 0.10 * (i % 4);
        COLORREF c2 = blendc(RGB(255, 255, 255), col, t);
        int dx = ((i % 3) - 1) * blurPx / 2;
        int dy = (((i / 3) % 3) - 1) * blurPx / 2;
        DrawSourcePx(dc, x + dx, axisY + dy, tipY + dy, type, c2, thick + 1, 0);
    }
    DrawSourcePx(dc, x, axisY, tipY, type, blendc(RGB(255, 255, 255), col, 0.48), 2, 0);
}

static void RayArrow(HDC dc, int x1, int y1, int x2, int y2, double t, COLORREF c) {
    double dx = x2 - x1, dy = y2 - y1;
    double len = sqrt(dx * dx + dy * dy);
    if (len < 18) return;
    double ux = dx / len, uy = dy / len;
    double px = x1 + dx * t, py = y1 + dy * t;
    POINT p[3];
    p[0].x = (LONG)(px + ux * 8);
    p[0].y = (LONG)(py + uy * 8);
    p[1].x = (LONG)(px - ux * 3 - uy * 4);
    p[1].y = (LONG)(py - uy * 3 + ux * 4);
    p[2].x = (LONG)(px - ux * 3 + uy * 4);
    p[2].y = (LONG)(py - uy * 3 - ux * 4);
    HBRUSH b = CreateSolidBrush(c);
    HPEN pen = CreatePen(PS_SOLID, 1, c);
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, pen);
    Polygon(dc, p, 3);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(b);
    DeleteObject(pen);
}

static void RaySeg(HDC dc, int x1, int y1, int x2, int y2, COLORREF c, int width, double arrowT) {
    LineC(dc, x1, y1, x2, y2, c, width);
    if (arrowT >= 0) RayArrow(dc, x1, y1, x2, y2, arrowT, c);
}

static void TagText(HDC dc, int x, int y, const wchar_t *s, COLORREF c, HFONT f) {
    SIZE sz;
    HGDIOBJ of = SelectObject(dc, f);
    GetTextExtentPoint32W(dc, s, (int)wcslen(s), &sz);
    SelectObject(dc, of);
    RECT r = { x - 5, y - 2, x + sz.cx + 5, y + sz.cy + 2 };
    RoundBox(dc, r, 5, RGB(255, 255, 255), RGB(226, 232, 240), 1);
    DrawStr(dc, x, y, s, c, f);
}

static void Checkbox(HDC dc, int x, int y, int checked, int enabled) {
    RECT r = { x, y, x + 14, y + 14 };
    COLORREF fill = checked && enabled ? RGB(37, 99, 235) : RGB(255, 255, 255);
    COLORREF border = enabled ? RGB(148, 163, 184) : RGB(203, 213, 225);
    if (!enabled) fill = RGB(248, 250, 252);
    RoundBox(dc, r, 3, fill, border, 1);
    if (checked && enabled) {
        HPEN p = CreatePen(PS_SOLID, 2, RGB(255, 255, 255));
        HGDIOBJ op = SelectObject(dc, p);
        MoveToEx(dc, x + 3, y + 7, NULL);
        LineTo(dc, x + 6, y + 10);
        LineTo(dc, x + 11, y + 4);
        SelectObject(dc, op);
        DeleteObject(p);
    }
}

static void DimLine(HDC dc, int x1, int x2, int y, const wchar_t *label, COLORREF col, int labelBelow) {
    if (abs(x2 - x1) < 4) return;
    LineC(dc, x1, y, x2, y, col, 1);
    LineC(dc, x1, y - 4, x1, y + 4, col, 1);
    LineC(dc, x2, y - 4, x2, y + 4, col, 1);
    DrawStrC(dc, (x1 + x2) / 2, labelBelow ? y + 4 : y - 19, label, col, g_fSmall);
}

static void CopyCanvasToClipboard(HWND hwnd) {
    if (!g_backDC) return;
    InvalidateRect(hwnd, NULL, FALSE);
    UpdateWindow(hwnd);
    HDC screen = GetDC(hwnd);
    HDC mem = CreateCompatibleDC(screen);
    HBITMAP bmp = CreateCompatibleBitmap(screen, g_W, g_H);
    HGDIOBJ old = SelectObject(mem, bmp);
    SetStretchBltMode(mem, HALFTONE);
    SetBrushOrgEx(mem, 0, 0, NULL);
    StretchBlt(mem, 0, 0, g_W, g_H, g_backDC, 0, 0,
        g_W * SUPERSAMPLE, g_H * SUPERSAMPLE, SRCCOPY);
    SelectObject(mem, old);
    DeleteDC(mem);
    ReleaseDC(hwnd, screen);

    int ok = 0;
    if (OpenClipboard(hwnd)) {
        EmptyClipboard();
        if (SetClipboardData(CF_BITMAP, bmp)) ok = 1;
        CloseClipboard();
    }
    if (!ok) DeleteObject(bmp);
    if (ok) wcscpy(g_toast, L"已复制到剪贴板，可粘贴到 Word / 画图 / PPT");
    else wcscpy(g_toast, L"复制失败，请稍后重试");
    g_toastUntil = GetTickCount() + 2300;
    SetTimer(hwnd, 1, 2400, NULL);
    InvalidateRect(hwnd, NULL, FALSE);
}

static void ToggleFullscreen(HWND hwnd) {
    if (!g_fullscreen) {
        g_savedStyle = GetWindowLongW(hwnd, GWL_STYLE);
        g_savedPlace.length = sizeof(g_savedPlace);
        GetWindowPlacement(hwnd, &g_savedPlace);
        MONITORINFO mi;
        mi.cbSize = sizeof(mi);
        HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        if (!GetMonitorInfoW(mon, &mi)) return;
        SetWindowLongW(hwnd, GWL_STYLE, (g_savedStyle & ~WS_OVERLAPPEDWINDOW) | WS_POPUP | WS_VISIBLE);
        SetWindowPos(hwnd, HWND_TOP,
            mi.rcMonitor.left, mi.rcMonitor.top,
            mi.rcMonitor.right - mi.rcMonitor.left,
            mi.rcMonitor.bottom - mi.rcMonitor.top,
            SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        g_fullscreen = 1;
    } else {
        SetWindowLongW(hwnd, GWL_STYLE, g_savedStyle);
        SetWindowPlacement(hwnd, &g_savedPlace);
        SetWindowPos(hwnd, NULL, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
        g_fullscreen = 0;
    }
    InvalidateRect(hwnd, NULL, FALSE);
}

/* ---------- drawing ---------- */

static void DrawGrid(HDC dc) {
    int x;
    for (double cm = 0; cm <= BENCH_CM; cm += 5.0) {
        x = X2S(cm);
        LineC(dc, x, g_canvasTop, x, g_canvasBottom, RGB(235, 241, 248), 1);
    }
    for (double ym = -40; ym <= 40; ym += 5.0) {
        int y = Y2S(ym);
        if (y >= g_canvasTop && y <= g_canvasBottom)
            LineC(dc, 0, y, g_W, y, RGB(240, 245, 250), 1);
    }
}

static void DrawAxis(HDC dc) {
    LineC(dc, 0, g_axisY, g_W - 18, g_axisY, RGB(148, 163, 184), 1);
    POINT p[3] = { { g_W - 6, g_axisY }, { g_W - 18, g_axisY - 4 }, { g_W - 18, g_axisY + 4 } };
    HBRUSH b = CreateSolidBrush(RGB(148, 163, 184));
    HPEN pen = CreatePen(PS_SOLID, 1, RGB(148, 163, 184));
    HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, pen);
    Polygon(dc, p, 3);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(b);
    DeleteObject(pen);

    DrawStr(dc, X2S(1.0), g_axisY - 24, L"主光轴", RGB(148, 163, 184), g_fSmall);

    if (g_showGuides) {
        int ry = g_canvasBottom - 24;
        LineC(dc, g_left, ry, g_W - 10, ry, RGB(203, 213, 225), 1);
        wchar_t buf[16];
        for (int cm = 0; cm <= 130; cm += 10) {
            int px = X2S((double)cm);
            LineC(dc, px, ry, px, ry + 5, RGB(148, 163, 184), 1);
            swprintf(buf, 16, L"%d", cm);
            DrawStrC(dc, px, ry - 18, buf, RGB(148, 163, 184), g_fSmall);
        }
    }
}

static void DrawDimensions(HDC dc, Calc c) {
    int yU = g_axisY + (int)(3.7 * g_scale);
    int yV = g_axisY + (int)(6.2 * g_scale);
    wchar_t buf[64];

    swprintf(buf, 64, L"u = %.1f cm", c.u);
    DimLine(dc, X2S(g_objX), X2S(g_lensX), yU, buf, RGB(148, 163, 184), 0);

    if (c.state != 0) {
        swprintf(buf, 64, L"v = %.1f cm", c.v);
        DimLine(dc, X2S(g_lensX + c.v), X2S(g_lensX), yV, buf,
            c.state == 2 ? RGB(194, 65, 12) : RGB(148, 163, 184), 1);
    }
}

static void DrawFocal(HDC dc) {
    double marks[4] = { -g_f, g_f, -2 * g_f, 2 * g_f };
    const wchar_t *labels[4] = { L"F", L"F′", L"2F", L"2F′" };
    for (int i = 0; i < 4; i++) {
        double xw = g_lensX + marks[i];
        if (xw < 0.5 || xw > BENCH_CM - 0.5) continue;
        int px = X2S(xw);
        if (abs(px - X2S(g_lensX)) < 10) continue;
        LineC(dc, px, g_axisY - 5, px, g_axisY + 5, RGB(100, 116, 139), 1);
        DrawStrC(dc, px, g_axisY - 24, labels[i], RGB(100, 116, 139), g_fSmall);
    }
}

static void DrawLens(HDC dc) {
    int lx = X2S(g_lensX);
    int hh = (int)(g_lensR * g_scale);
    int bulge = (int)(1.25 * g_scale);
    if (bulge < 7) bulge = 7;
    POINT pts[84];
    int n = 0;
    for (int i = 0; i <= 40; i++) {
        double t = -1.0 + 2.0 * i / 40.0;
        pts[n].x = lx - (int)(bulge * (1.0 - t * t));
        pts[n].y = g_axisY + (int)(t * hh);
        n++;
    }
    for (int i = 40; i >= 0; i--) {
        double t = -1.0 + 2.0 * i / 40.0;
        pts[n].x = lx + (int)(bulge * (1.0 - t * t));
        pts[n].y = g_axisY + (int)(t * hh);
        n++;
    }

    /* soft glass gradient clipped to the lens outline */
    SaveDC(dc);
    BeginPath(dc);
    Polygon(dc, pts, n);
    EndPath(dc);
    SelectClipPath(dc, RGN_AND);
    for (int x = lx - bulge; x <= lx + bulge; x++) {
        double t = 1.0 - fabs((double)(x - lx)) / (double)bulge;
        COLORREF c = blendc(RGB(191, 219, 254), RGB(255, 255, 255), t * 0.85);
        LineC(dc, x, g_axisY - hh - 2, x, g_axisY + hh + 2, c, 1);
    }
    RestoreDC(dc, -1);

    HPEN p = CreatePen(PS_SOLID, 2, RGB(59, 130, 246));
    HGDIOBJ op = SelectObject(dc, p);
    HBRUSH nb = (HBRUSH)GetStockObject(NULL_BRUSH);
    HGDIOBJ ob = SelectObject(dc, nb);
    Polygon(dc, pts, n);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(p);

    DashC(dc, lx, g_axisY - hh, lx, g_axisY + hh, RGB(147, 197, 253));
    /* 上下口径拖动手柄 */
    LineC(dc, lx - 12, g_axisY - hh, lx + 12, g_axisY - hh, RGB(37, 99, 235), 4);
    LineC(dc, lx - 12, g_axisY + hh, lx + 12, g_axisY + hh, RGB(37, 99, 235), 4);
    DrawStrC(dc, lx, g_axisY - hh - 26, L"凸透镜（拖上下边调口径）", RGB(37, 99, 235), g_fBold);
}

static void DrawNormals(HDC dc, Calc c) {
    int lx = X2S(g_lensX);
    int hh = (int)(g_lensR * g_scale);
    int ext = (int)(3.2 * g_scale);
    COLORREF nc = RGB(100, 116, 139);

    DashC(dc, lx, g_axisY - hh, lx, g_axisY + hh, RGB(203, 213, 225));

    int ys[2];
    int n = 0;
    if (g_showRay1) ys[n++] = g_axisY - (int)(g_objH * g_scale);
    double y3 = -g_objH * g_f / (c.u - g_f);
    if (g_showRay3 && fabs(y3) <= g_lensR * 0.95) ys[n++] = Y2S(y3);

    for (int i = 0; i < n; i++) {
        int y = ys[i];
        DashC(dc, lx - ext, y, lx + ext, y, nc);
        if (i == 0) {
            LineC(dc, lx, y - 8, lx + 8, y - 8, nc, 1);
            LineC(dc, lx + 8, y - 8, lx + 8, y, nc, 1);
            TagText(dc, lx + ext + 8, y - 21, L"法线", RGB(71, 85, 105), g_fSmall);
        }
    }
}

static void DrawRays(HDC dc, Calc c) {
    int ox = X2S(g_objX);
    int oy = g_axisY - (int)(g_objH * g_scale);
    int lx = X2S(g_lensX);
    int rx = g_W - 6;
    int screenPx = X2S(g_screenX) - 8;
    if (screenPx < rx) rx = screenPx;
    if (rx < lx + 2) rx = lx + 2;
    int ix = X2S(g_lensX + c.v);
    int iy = g_axisY - (int)(c.hi * g_scale);

    COLORREF c1 = RGB(245, 158, 11);
    COLORREF c2 = RGB(16, 185, 129);
    COLORREF c3 = RGB(59, 130, 246);

    /* Ray 1: parallel to axis, then through F' */
    if (g_showRay1) {
        RaySeg(dc, ox, oy, lx, oy, c1, 2, 0.55);
        if (g_f > 0.1) {
            double yEnd = oy + (double)(g_axisY - oy) * (rx - lx) / (g_f * g_scale);
            if (yEnd > -20000 && yEnd < 20000)
                RaySeg(dc, lx, oy, rx, (int)yEnd, c1, 2, 0.55);
        }
    }

    /* Ray 2: through lens center */
    if (g_showRay2) {
        double slope = (double)(g_axisY - oy) / (lx - ox);
        double yEnd = g_axisY + slope * (rx - lx);
        RaySeg(dc, ox, oy, lx, g_axisY, c2, 2, 0.55);
        if (yEnd > -20000 && yEnd < 20000)
            RaySeg(dc, lx, g_axisY, rx, (int)yEnd, c2, 2, 0.50);
    }

    /* Ray 3: through front focal point, emerges parallel */
    double y3 = -g_objH * g_f / (c.u - g_f);
    if (g_showRay3 && fabs(y3) <= g_lensR * 0.95) {
        int py3 = Y2S(y3);
        RaySeg(dc, ox, oy, lx, py3, c3, 2, 0.55);
        RaySeg(dc, lx, py3, rx, py3, c3, 2, 0.50);
    }

    if (c.state == 2) {
        /* backward extensions to the virtual image */
        if (g_showRay1) DashC(dc, lx, oy, ix, iy, RGB(251, 191, 36));
        if (g_showRay2) DashC(dc, lx, g_axisY, ix, iy, RGB(110, 231, 183));
        if (g_showRay3 && fabs(y3) <= g_lensR * 0.95)
            DashC(dc, lx, Y2S(y3), ix, iy, RGB(147, 197, 253));
    }
}

static void DrawObject(HDC dc) {
    int ox = X2S(g_objX);
    int h = (int)(g_objH * g_scale);
    int tip = g_axisY - h;
    int w = (g_srcType == 0) ? h * 62 / 100 : 0;
    int cx = ox + w / 2;

    HBRUSH gb = CreateSolidBrush(RGB(254, 226, 226));
    HPEN gp = CreatePen(PS_SOLID, 1, RGB(254, 226, 226));
    HGDIOBJ ob = SelectObject(dc, gb), op = SelectObject(dc, gp);
    Ellipse(dc, cx - 10, tip - 10, cx + 10, tip + 10);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(gb);
    DeleteObject(gp);

    DrawSourcePx(dc, ox, g_axisY, tip, g_srcType, RGB(220, 38, 38), 5, 0);

    HBRUSH b = CreateSolidBrush(RGB(220, 38, 38));
    SelectObject(dc, b);
    Ellipse(dc, ox - 3, g_axisY - 3, ox + 3, g_axisY + 3);
    SelectObject(dc, ob);
    DeleteObject(b);

    DrawStrC(dc, cx, tip - 30, g_srcType == 0 ? L"光源 F" : L"光源", RGB(220, 38, 38), g_fBold);
}

static void FillSourceShape(HDC dc, int x, int axisY, int tipY, int type, COLORREF col) {
    int h = abs(tipY - axisY);
    if (h < 3) return;
    int w = (int)(h * 0.62);
    if (w < 6) w = 6;
    int t = (int)(h * 0.16);
    if (t < 2) t = 2;
    int ytop = tipY < axisY ? tipY : axisY;
    int ybot = tipY < axisY ? axisY : tipY;
    if (type == 0) {
        FillC(dc, (RECT){ x - t / 2, ytop, x + t / 2, ybot }, col);
        int dir = (tipY < axisY) ? 1 : -1;
        int xa = x, xb = x + dir * w;
        if (xa > xb) { int tmp = xa; xa = xb; xb = tmp; }
        FillC(dc, (RECT){ xa, tipY - t / 2, xb, tipY + t / 2 }, col);
        int mid = (axisY + tipY) / 2;
        int mxb = x + dir * (w * 2 / 3);
        int mxa = mxb < x ? mxb : x;
        int mx2 = mxb < x ? x : mxb;
        FillC(dc, (RECT){ mxa, mid - t / 2, mx2, mid + t / 2 }, col);
    } else {
        FillC(dc, (RECT){ x - t / 2, ytop, x + t / 2, ybot }, col);
        POINT p[3];
        int ah = (int)(h * 0.35);
        if (ah > h) ah = h;
        int aw = (int)(ah * 0.6) + 2;
        int dir = (tipY < axisY) ? 1 : -1;
        p[0].x = x; p[0].y = tipY;
        p[1].x = x - aw; p[1].y = tipY + dir * ah;
        p[2].x = x + aw; p[2].y = tipY + dir * ah;
        HBRUSH b = CreateSolidBrush(col);
        HPEN pen = CreatePen(PS_SOLID, 1, col);
        HGDIOBJ ob = SelectObject(dc, b), op = SelectObject(dc, pen);
        Polygon(dc, p, 3);
        SelectObject(dc, ob);
        SelectObject(dc, op);
        DeleteObject(b);
        DeleteObject(pen);
    }
}

static void DrawDefocusShape(HDC dc, int x, int axisY, int tipY, int type,
                              COLORREF col, int thick, double blurPx, double alpha, COLORREF bg) {
    (void)thick;
    if (alpha <= 0.01) return;
    if (blurPx < 0.8) {
        COLORREF c2 = alpha >= 0.99 ? col : blendc(bg, col, alpha);
        FillSourceShape(dc, x, axisY, tipY, type, c2);
        return;
    }
    int n = 140;
    for (int i = 0; i < n; i++) {
        double rr = sqrt((i + 0.5) / n);
        double ang = i * 2.399963229728653;
        int dx = (int)(blurPx * rr * cos(ang));
        int dy = (int)(blurPx * rr * sin(ang));
        double a = alpha * 0.085 * (1.0 - 0.45 * rr);
        COLORREF c2 = blendc(bg, col, clampd(a, 0.0, 1.0));
        FillSourceShape(dc, x + dx, axisY + dy, tipY + dy, type, c2);
    }
    COLORREF cc = blendc(bg, col, clampd(alpha * 0.35, 0.0, 1.0));
    FillSourceShape(dc, x, axisY, tipY, type, cc);
}

static void BlurredShapeDraw(HDC dc, int x, int axisY, int tipY, int type, COLORREF col,
                             double blurPx, double alpha, COLORREF bg) {
    if (alpha <= 0.005) return;
    int h = abs(tipY - axisY);
    if (h < 3) return;
    if (blurPx < 0.6) {
        FillSourceShape(dc, x, axisY, tipY, type, blendc(bg, col, alpha));
        return;
    }
    int w = (int)(h * 0.62);
    if (w < 6) w = 6;
    int pad = (int)(blurPx * 1.9) + 10;
    int left = x - w - pad, right = x + w + pad;
    int ytop = tipY < axisY ? tipY : axisY;
    int ybot = tipY < axisY ? axisY : tipY;
    int top = ytop - pad, bot = ybot + pad;
    int bw = right - left, bh = bot - top;
    if (bw < 4 || bh < 4 || bw > 520 || bh > 520) return;

    BITMAPINFO bmi;
    ZeroMemory(&bmi, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = bw;
    bmi.bmiHeader.biHeight = -bh;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;
    void *bits = NULL;
    HBITMAP bmp = CreateDIBSection(NULL, &bmi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (!bmp || !bits) return;
    HDC mdc = CreateCompatibleDC(dc);
    HGDIOBJ ob = SelectObject(mdc, bmp);
    ZeroMemory(bits, (size_t)bw * bh * 4);
    SetViewportOrgEx(mdc, -left, -top, NULL);
    FillSourceShape(mdc, x, axisY, tipY, type, RGB(255, 255, 255));

    int n = bw * bh;
    float *a = (float *)malloc(sizeof(float) * n);
    float *tmp = (float *)malloc(sizeof(float) * n);
    if (a && tmp) {
        unsigned char *bb = (unsigned char *)bits;
        for (int i = 0; i < n; i++) a[i] = bb[i * 4 + 1] > 0 ? 1.0f : 0.0f;
        int rad = (int)(blurPx * 0.55);
        if (rad < 1) rad = 1;
        if (rad > 80) rad = 80;
        for (int pass = 0; pass < 3; pass++) {
            for (int y = 0; y < bh; y++) {
                double sum = 0;
                int cnt = 0;
                float *row = a + y * bw;
                for (int x2 = 0; x2 <= rad && x2 < bw; x2++) { sum += row[x2]; cnt++; }
                for (int x2 = 0; x2 < bw; x2++) {
                    tmp[y * bw + x2] = (float)(sum / cnt);
                    int add = x2 + rad + 1;
                    if (add < bw) { sum += row[add]; cnt++; }
                    int rem = x2 - rad;
                    if (rem >= 0) { sum -= row[rem]; cnt--; }
                }
            }
            for (int x2 = 0; x2 < bw; x2++) {
                double sum = 0;
                int cnt = 0;
                for (int y = 0; y <= rad && y < bh; y++) { sum += tmp[y * bw + x2]; cnt++; }
                for (int y = 0; y < bh; y++) {
                    a[y * bw + x2] = (float)(sum / cnt);
                    int add = y + rad + 1;
                    if (add < bh) { sum += tmp[add * bw + x2]; cnt++; }
                    int rem = y - rad;
                    if (rem >= 0) { sum -= tmp[rem * bw + x2]; cnt--; }
                }
            }
        }
        float amax = 0;
        for (int i = 0; i < n; i++) if (a[i] > amax) amax = a[i];
        if (amax > 0.0001f) { float inv = 1.0f / amax; for (int i = 0; i < n; i++) a[i] *= inv; }
        unsigned char *out = (unsigned char *)bits;
        int cr = GetRValue(col), cg = GetGValue(col), cb = GetBValue(col);
        int br = GetRValue(bg), bgc = GetGValue(bg), bbg = GetBValue(bg);
        for (int i = 0; i < n; i++) {
            double al = clampd((double)a[i] * alpha, 0.0, 1.0);
            out[i * 4 + 0] = (unsigned char)(cb * al + bbg * (1.0 - al) + 0.5);
            out[i * 4 + 1] = (unsigned char)(cg * al + bgc * (1.0 - al) + 0.5);
            out[i * 4 + 2] = (unsigned char)(cr * al + br * (1.0 - al) + 0.5);
            out[i * 4 + 3] = 0;
        }
        /* 目标 DC 有 supersample 世界变换；先复位为恒等变换，再用设备像素坐标 Blt */
        SetViewportOrgEx(mdc, 0, 0, NULL);
        SaveDC(dc);
        SetGraphicsMode(dc, GM_ADVANCED);
        ModifyWorldTransform(dc, NULL, MWT_IDENTITY);
        StretchBlt(dc, left * SUPERSAMPLE, top * SUPERSAMPLE,
                   bw * SUPERSAMPLE, bh * SUPERSAMPLE, mdc, 0, 0, bw, bh, SRCCOPY);
        RestoreDC(dc, -1);
    }
    if (a) free(a);
    if (tmp) free(tmp);
    SelectObject(mdc, ob);
    DeleteDC(mdc);
    DeleteObject(bmp);
}

static void DrawScreen(HDC dc, Calc c, int focused) {
    int sx = X2S(g_screenX);
    int sh = (int)(9.0 * g_scale);
    int top = g_axisY - sh;
    int bot = g_axisY + sh;
    RECT shadow = { sx - 8 + 2, top + 2, sx + 8 + 2, bot + 2 };
    FillC(dc, shadow, RGB(226, 232, 240));
    RECT r = { sx - 8, top, sx + 8, bot };
    FillC(dc, r, RGB(255, 255, 255));
    LineC(dc, r.left, r.top, r.right, r.top, RGB(100, 116, 139), 2);
    LineC(dc, r.left, r.bottom, r.right, r.bottom, RGB(100, 116, 139), 2);
    LineC(dc, r.left, r.top, r.left, r.bottom, RGB(148, 163, 184), 1);
    LineC(dc, r.right, r.top, r.right, r.bottom, RGB(148, 163, 184), 1);
    LineC(dc, sx - 14, bot + 9, sx + 14, bot + 9, RGB(148, 163, 184), 2);
    LineC(dc, sx, bot, sx, bot + 9, RGB(148, 163, 184), 2);
    if (focused) {
        RECT g = { r.left - 3, r.top - 3, r.right + 3, r.bottom + 3 };
        HBRUSH nb = (HBRUSH)GetStockObject(NULL_BRUSH);
        HPEN gp = CreatePen(PS_SOLID, 2, RGB(22, 163, 74));
        HGDIOBJ ob = SelectObject(dc, nb), op = SelectObject(dc, gp);
        Rectangle(dc, g.left, g.top, g.right, g.bottom);
        SelectObject(dc, ob);
        SelectObject(dc, op);
        DeleteObject(gp);
    }
    DrawStrC(dc, sx, top - 52, L"光屏", RGB(71, 85, 105), g_fBold);
    if (focused)
        DrawStrC(dc, sx, top - 27, L"清晰", RGB(22, 163, 74), g_fSmall);
    else if (c.state == 1)
        DrawStrC(dc, sx, top - 27, L"模糊", RGB(194, 65, 12), g_fSmall);
    else if (c.state == 2)
        DrawStrC(dc, sx, top - 27, L"无实像", RGB(148, 163, 184), g_fSmall);

    /* 光屏板上不再绘制投影效果，成像只在“光屏预览”中显示可开关 */
    (void)focused;
}

static void DrawPreview(HDC dc, Calc c, int focused) {
    (void)focused;
    if (!g_showPreview) return;
    int x = g_previewX, y = g_previewY, w = PREVIEW_W, h = PREVIEW_H;

    RECT sh = { x + 2, y + 2, x + w + 2, y + h + 2 };
    RoundBox(dc, sh, 12, RGB(226, 232, 240), RGB(226, 232, 240), 1);
    RECT r = { x, y, x + w, y + h };
    RoundBox(dc, r, 12, RGB(255, 255, 255), RGB(203, 213, 225), 1);

    DrawStr(dc, x + 14, y + 7, L"光屏预览", RGB(15, 23, 42), g_fHead);
    const wchar_t *st = L"无像";
    COLORREF sc = RGB(100, 116, 139);
    if (c.state == 1) {
        double d = g_screenX - g_lensX;
        if (fabs(c.hi) > 9.0) { st = L"像超出光屏"; sc = RGB(194, 65, 12); }
        else if (fabs(d - c.v) <= 0.3) { st = L"清晰"; sc = RGB(22, 163, 74); }
        else { st = L"模糊"; sc = RGB(194, 65, 12); }
    } else if (c.state == 2) {
        st = L"无实像"; sc = RGB(148, 163, 184);
    } else if (c.state == 0) {
        st = L"不成像"; sc = RGB(148, 163, 184);
    }
    DrawStrR(dc, x + w - 14, y + 12, st, sc, g_fSmall);
    LineC(dc, x + 12, y + 34, x + w - 12, y + 34, RGB(226, 232, 240), 1);

    int bx = x + 16, by = y + 44, bw = w - 32, bh = h - 58;
    RECT body = { bx, by, bx + bw, by + bh };
    RoundBox(dc, body, 8, RGB(248, 250, 252), RGB(226, 232, 240), 1);

    int sw = 120;
    int sh2 = bh - 16;
    int sx0 = bx + (bw - sw) / 2;
    int sy0 = by + 8;
    RECT shadow = { sx0 + 2, sy0 + 2, sx0 + sw + 2, sy0 + sh2 + 2 };
    FillC(dc, shadow, RGB(226, 232, 240));
    RECT scr = { sx0, sy0, sx0 + sw, sy0 + sh2 };
    RoundBox(dc, scr, 2, RGB(255, 255, 255), RGB(203, 213, 225), 1);

    if (c.state == 1) {
        double d = g_screenX - g_lensX;
        double blurCm = g_lensR * fabs(d - c.v) / (fabs(c.v) > 0.05 ? fabs(c.v) : 0.05);
        if (blurCm > 12.0) blurCm = 12.0;
        double pxPerCm;
        if (fabs(c.hi) < 7.2 && fabs(c.hi) > 0.1)
            pxPerCm = (double)sh2 * 0.40 / fabs(c.hi);
        else
            pxPerCm = (double)sh2 / 18.0;
        int cy = sy0 + sh2 / 2;
        int baseY = cy;
        int tipY = cy - (int)(c.hi * pxPerCm);
        double imgH = fabs((double)(tipY - baseY));
        double blurPx = blurCm * pxPerCm;
        double maxBlur = imgH * 0.35;
        if (maxBlur > (double)sh2 * 0.35) maxBlur = (double)sh2 * 0.35;
        if (blurPx > maxBlur) blurPx = maxBlur;
        double q = blurCm / (3.0 * g_lensR);
        double atten = 1.0 / (1.0 + q * q);
        if (atten < 0.45) atten = 0.45;
        int drawX = sx0 + sw / 2;
        if (g_srcType == 0) {
            int hh = abs(tipY - baseY);
            int fw = hh * 62 / 100;
            if (fw < 8) fw = 8;
            int dir = (tipY < baseY) ? 1 : -1;
            drawX -= dir * fw / 2;
        }
        /* 1) 先画溢出光屏的柔和光晕（落在面板上） */
        SaveDC(dc);
        IntersectClipRect(dc, bx + 1, by + 1, bx + bw - 1, by + bh - 1);
        BlurredShapeDraw(dc, drawX, baseY, tipY, g_srcType, RGB(13, 148, 136),
                         blurPx, atten * 0.55, RGB(248, 250, 252));
        RestoreDC(dc, -1);
        /* 2) 重画白色屏面，再把光屏范围内截取的像画上去 */
        RoundBox(dc, scr, 2, RGB(255, 255, 255), RGB(203, 213, 225), 1);
        SaveDC(dc);
        IntersectClipRect(dc, scr.left + 1, scr.top + 1, scr.right - 1, scr.bottom - 1);
        BlurredShapeDraw(dc, drawX, baseY, tipY, g_srcType, RGB(13, 148, 136),
                         blurPx, atten, RGB(255, 255, 255));
        RestoreDC(dc, -1);
    } else if (c.state == 2) {
        DrawStrC(dc, sx0 + sw / 2, sy0 + sh2 / 2 - 12, L"虚像", RGB(148, 163, 184), g_fSmall);
        DrawStrC(dc, sx0 + sw / 2, sy0 + sh2 / 2 + 12, L"光屏不能承接", RGB(148, 163, 184), g_fSmall);
    } else {
        DrawStrC(dc, sx0 + sw / 2, sy0 + sh2 / 2, L"无像", RGB(148, 163, 184), g_fSmall);
    }

}

static void DrawImage(HDC dc, Calc c, int focused) {
    if (c.state == 0) return;
    if (c.state == 1 && focused) return;
    int ix = X2S(g_lensX + c.v);
    int tip = g_axisY - (int)(c.hi * g_scale);
    if (ix < -200 || ix > g_W + 200) return;
    DrawSourcePx(dc, ix, g_axisY, tip, g_srcType, RGB(234, 88, 12), 3, c.state == 2 ? 1 : 0);
    DrawStrC(dc, ix, tip + (c.hi > 0 ? -26 : 12),
        c.state == 2 ? L"虚像" : L"像的位置", RGB(234, 88, 12), g_fSmall);
}

static void DrawInfoPanel(HDC dc, Calc c) {
    RECT sh = { 19, 77, 409, 303 };
    RoundBox(dc, sh, 12, RGB(226, 232, 240), RGB(226, 232, 240), 1);
    RECT r = { 16, 74, 406, 300 };
    RoundBox(dc, r, 12, RGB(255, 255, 255), RGB(203, 213, 225), 1);

    DrawStr(dc, 32, 84, L"实时数据", RGB(15, 23, 42), g_fHead);
    LineC(dc, 32, 112, 390, 112, RGB(226, 232, 240), 1);

    wchar_t buf[64];
    int y = 118;
    const int step = 21;
    const int lx = 32, vx = 150;

    DrawStr(dc, lx, y, L"焦距 f", RGB(71, 85, 105), g_fSmall);
    swprintf(buf, 64, L"%.1f cm", g_f);
    DrawStr(dc, vx, y, buf, RGB(15, 23, 42), g_fValue);
    y += step;

    DrawStr(dc, lx, y, L"透镜口径 D", RGB(71, 85, 105), g_fSmall);
    swprintf(buf, 64, L"%.1f cm（半径 %.1f）", 2.0 * g_lensR, g_lensR);
    DrawStr(dc, vx, y, buf, RGB(15, 23, 42), g_fValue);
    y += step;

    DrawStr(dc, lx, y, L"物距 u", RGB(71, 85, 105), g_fSmall);
    swprintf(buf, 64, L"%.1f cm", c.u);
    DrawStr(dc, vx, y, buf, RGB(15, 23, 42), g_fValue);
    y += step;

    DrawStr(dc, lx, y, L"像距 v", RGB(71, 85, 105), g_fSmall);
    if (c.state == 0) wcscpy(buf, L"—");
    else swprintf(buf, 64, L"%.1f cm", c.v);
    DrawStr(dc, vx, y, buf, c.state == 2 ? RGB(194, 65, 12) : RGB(15, 23, 42), g_fValue);
    y += step;

    DrawStr(dc, lx, y, L"放大率", RGB(71, 85, 105), g_fSmall);
    if (c.state == 0) wcscpy(buf, L"—");
    else swprintf(buf, 64, L"%.2f×", c.m);
    DrawStr(dc, vx, y, buf, RGB(15, 23, 42), g_fValue);
    y += step;

    DrawStr(dc, lx, y, L"物高/像高", RGB(71, 85, 105), g_fSmall);
    if (c.state == 0) swprintf(buf, 64, L"%.1f / — cm", g_objH);
    else swprintf(buf, 64, L"%.1f / %.1f cm", g_objH, fabs(c.hi));
    DrawStr(dc, vx, y, buf, RGB(15, 23, 42), g_fValue);
    y += step;

    DrawStr(dc, lx, y, L"像的性质", RGB(71, 85, 105), g_fSmall);
    const wchar_t *nature;
    if (c.state == 0) nature = L"不成像（u = f）";
    else if (c.state == 2) nature = L"正立 · 放大 · 虚像";
    else if (c.u > 2 * g_f + 0.25) nature = L"倒立 · 缩小 · 实像";
    else if (fabs(c.u - 2 * g_f) <= 0.25) nature = L"倒立 · 等大 · 实像";
    else nature = L"倒立 · 放大 · 实像";
    DrawStr(dc, vx, y, nature, c.state == 1 ? RGB(194, 65, 12) : RGB(37, 99, 235), g_fSmall);
    y += step;

    DrawStr(dc, lx, y, L"光屏", RGB(71, 85, 105), g_fSmall);
    COLORREF sc = RGB(100, 116, 139);
    if (c.state == 1) {
        double d = g_screenX - g_lensX;
        double dd = d - c.v;
        if (fabs(c.hi) > 9.0) {
            wcscpy(buf, L"像超出光屏");
            sc = RGB(194, 65, 12);
        } else if (fabs(dd) <= 0.3) {
            wcscpy(buf, L"清晰成像");
            sc = RGB(22, 163, 74);
        } else {
            swprintf(buf, 64, L"模糊（离焦 %.1f cm）", fabs(dd));
            sc = RGB(194, 65, 12);
        }
    } else if (c.state == 2) {
        wcscpy(buf, L"无实像（虚像）");
        sc = RGB(100, 116, 139);
    } else {
        wcscpy(buf, L"无像");
    }
    DrawStr(dc, vx, y, buf, sc, g_fSmall);
}

static void OptionRow(HDC dc, RECT row, int checked, int enabled,
                       const wchar_t *label, COLORREF swatch, int hasSwatch) {
    int x = row.left + 4;
    int y = row.top + 2;
    Checkbox(dc, x, y, checked, enabled);
    COLORREF tc = enabled ? RGB(51, 65, 85) : RGB(148, 163, 184);
    if (hasSwatch) {
        LineC(dc, x + 22, y + 7, x + 44, y + 7, enabled ? swatch : RGB(203, 213, 225), 2);
        DrawStr(dc, x + 52, row.top, label, tc, g_fSmall);
    } else {
        DrawStr(dc, x + 22, row.top, label, tc, g_fSmall);
    }
}

static void DrawOptions(HDC dc) {
    RECT sh = { g_W - 301, 77, g_W - 13, 279 };
    RoundBox(dc, sh, 12, RGB(226, 232, 240), RGB(226, 232, 240), 1);
    RECT r = { g_W - 304, 74, g_W - 16, 276 };
    RoundBox(dc, r, 12, RGB(255, 255, 255), RGB(203, 213, 225), 1);

    DrawStr(dc, r.left + 16, r.top + 10, L"显示选项", RGB(15, 23, 42), g_fHead);
    LineC(dc, r.left + 16, r.top + 32, r.right - 16, r.top + 32, RGB(226, 232, 240), 1);

    OptionRow(dc, g_optRays, g_showRays, 1, L"光路图", 0, 0);
    OptionRow(dc, g_optRay1, g_showRay1, g_showRays, L"平行主光轴 → 过焦点", RGB(245, 158, 11), 1);
    OptionRow(dc, g_optRay2, g_showRay2, g_showRays, L"过光心 → 方向不变", RGB(16, 185, 129), 1);
    OptionRow(dc, g_optRay3, g_showRay3, g_showRays, L"过焦点 → 平行射出", RGB(59, 130, 246), 1);
    OptionRow(dc, g_optNormal, g_showNormal, g_showRays, L"显示折射法线", RGB(148, 163, 184), 0);
    OptionRow(dc, g_optGuides, g_showGuides, 1, L"辅助线 / 标尺 / u·v", RGB(148, 163, 184), 0);
    OptionRow(dc, g_optPreview, g_showPreview, 1, L"光屏预览浮窗", RGB(148, 163, 184), 0);
}

static void DrawBottom(HDC dc) {
    RECT bar = { 0, g_H - 176, g_W, g_H };
    FillC(dc, bar, RGB(241, 245, 249));
    LineC(dc, 0, bar.top, g_W, bar.top, RGB(203, 213, 225), 1);

    RECT b1 = g_btnRays, b2 = g_btnReset, b3 = g_btnHelp, b4 = g_btnFull, b5 = g_btnCopy;
    if (g_showRays) {
        RoundBox(dc, b1, 8, RGB(37, 99, 235), RGB(37, 99, 235), 1);
        DrawStrC(dc, (b1.left + b1.right) / 2, b1.top + 7, L"光路图：开", RGB(255, 255, 255), g_fBold);
    } else {
        RoundBox(dc, b1, 8, RGB(255, 255, 255), RGB(203, 213, 225), 1);
        DrawStrC(dc, (b1.left + b1.right) / 2, b1.top + 7, L"光路图：关", RGB(71, 85, 105), g_fBold);
    }
    RoundBox(dc, b2, 8, RGB(255, 255, 255), RGB(203, 213, 225), 1);
    DrawStrC(dc, (b2.left + b2.right) / 2, b2.top + 7, L"重置", RGB(71, 85, 105), g_fBold);
    RoundBox(dc, b3, 8, RGB(255, 255, 255), RGB(203, 213, 225), 1);
    DrawStrC(dc, (b3.left + b3.right) / 2, b3.top + 7, L"说明", RGB(71, 85, 105), g_fBold);
    RoundBox(dc, b4, 8, RGB(255, 255, 255), RGB(203, 213, 225), 1);
    DrawStrC(dc, (b4.left + b4.right) / 2, b4.top + 7,
        g_fullscreen ? L"退出全屏" : L"全屏", RGB(71, 85, 105), g_fBold);
    RoundBox(dc, b5, 8, RGB(255, 255, 255), RGB(203, 213, 225), 1);
    DrawStrC(dc, (b5.left + b5.right) / 2, b5.top + 7, L"复制图像", RGB(71, 85, 105), g_fBold);
    RoundBox(dc, g_btnSource, 8, RGB(255, 255, 255), RGB(203, 213, 225), 1);
    DrawStrC(dc, (g_btnSource.left + g_btnSource.right) / 2, g_btnSource.top + 7,
        g_srcType == 0 ? L"光源：F" : L"光源：箭头", RGB(71, 85, 105), g_fBold);
    RoundBox(dc, g_btnScreen, 8, g_showScreen ? RGB(255, 255, 255) : RGB(226, 232, 240),
             RGB(203, 213, 225), 1);
    DrawStrC(dc, (g_btnScreen.left + g_btnScreen.right) / 2, g_btnScreen.top + 7,
        g_showScreen ? L"光屏：开" : L"光屏：关", RGB(71, 85, 105), g_fBold);

    int x0 = g_slider.left, x1 = g_slider.right;
    int cy = (g_slider.top + g_slider.bottom) / 2;
    wchar_t buf[64];
    swprintf(buf, 64, L"焦距 f = %.1f cm", g_f);
    DrawStr(dc, 24, cy - 12, buf, RGB(37, 99, 235), g_fBold);

    RECT track = { x0, cy - 4, x1, cy + 4 };
    RoundBox(dc, track, 8, RGB(203, 213, 225), RGB(203, 213, 225), 1);
    double frac = (g_f - F_MIN) / (F_MAX - F_MIN);
    int xk = x0 + (int)((x1 - x0) * frac);
    if (xk > x0) {
        RECT fill = { x0, cy - 4, xk, cy + 4 };
        RoundBox(dc, fill, 8, RGB(37, 99, 235), RGB(37, 99, 235), 1);
    }
    HBRUSH kb = CreateSolidBrush(RGB(255, 255, 255));
    HPEN kp = CreatePen(PS_SOLID, 2, RGB(37, 99, 235));
    HGDIOBJ ob = SelectObject(dc, kb), op = SelectObject(dc, kp);
    Ellipse(dc, xk - 9, cy - 9, xk + 9, cy + 9);
    SelectObject(dc, ob);
    SelectObject(dc, op);
    DeleteObject(kb);
    DeleteObject(kp);

    int ey = g_H - 70;
    DrawStr(dc, 24, ey + 6, L"f (cm)", RGB(71, 85, 105), g_fSmall);
    DrawStr(dc, 176, ey + 6, L"u (cm)", RGB(71, 85, 105), g_fSmall);
    DrawStr(dc, 328, ey + 6, L"v (cm)", RGB(71, 85, 105), g_fSmall);
    DrawStr(dc, 468, ey + 6, L"口径 D (cm)", RGB(71, 85, 105), g_fSmall);
    DrawStr(dc, 648, ey + 6, L"直接输入数值回车生效；也可拖动光源 / 透镜 / 光屏，拖透镜上下边调口径",
        RGB(100, 116, 139), g_fSmall);

    DrawStr(dc, 24, g_H - 30,
        L"空格：光路图　·　F11：全屏　·　R：重置　·　S：换光源　·　P：预览　·　滚轮：焦距",
        RGB(100, 116, 139), g_fSmall);
}

static void DrawToast(HDC dc) {
    if (!g_toast[0] || GetTickCount() > g_toastUntil) return;
    SIZE sz;
    HGDIOBJ of = SelectObject(dc, g_fSmall);
    GetTextExtentPoint32W(dc, g_toast, (int)wcslen(g_toast), &sz);
    SelectObject(dc, of);
    int w = sz.cx + 36;
    int h = 34;
    int x = (g_W - w) / 2;
    int y = g_canvasBottom - 52;
    RECT r = { x, y, x + w, y + h };
    RoundBox(dc, r, 10, RGB(15, 23, 42), RGB(15, 23, 42), 1);
    DrawStrC(dc, g_W / 2, y + 8, g_toast, RGB(255, 255, 255), g_fSmall);
}

static void DrawTitle(HDC dc) {
    DrawStr(dc, 24, 14, L"凸透镜成像模拟器", RGB(15, 23, 42), g_fTitle);
    DrawStr(dc, 26, 46, L"薄透镜公式  1/f = 1/u + 1/v　·　拖动探究", RGB(100, 116, 139), g_fSmall);
    DrawStrR(dc, g_W - 24, 24, L"初中物理 · 光学实验　v1.4.1", RGB(148, 163, 184), g_fSmall);
}

static void DrawAll(HDC dc) {
    UpdateMetrics();

    Calc c = Compute();
    int focused = 0;
    if (c.state == 1 && g_showScreen) {
        double d = g_screenX - g_lensX;
        focused = (fabs(d - c.v) <= 0.3 && fabs(c.hi) <= 9.0);
    }

    SaveDC(dc);
    IntersectClipRect(dc, 0, g_canvasTop, g_W, g_canvasBottom);
    DrawGrid(dc);
    DrawAxis(dc);
    if (g_showGuides) {
        DrawFocal(dc);
        DrawDimensions(dc, c);
    }
    DrawLens(dc);
    if (g_showNormal && g_showRays) DrawNormals(dc, c);
    if (g_showRays) DrawRays(dc, c);
    DrawObject(dc);
    if (g_showScreen) DrawScreen(dc, c, focused);
    DrawImage(dc, c, focused);
    RestoreDC(dc, -1);

    DrawTitle(dc);
    DrawInfoPanel(dc, c);
    DrawOptions(dc);
    DrawBottom(dc);
    DrawPreview(dc, c, focused);
    SyncEditFields();
    DrawToast(dc);
}

/* ---------- interaction ---------- */

static void SetFFromX(int px) {
    int x0 = g_slider.left, x1 = g_slider.right;
    double frac = (double)(px - x0) / (double)(x1 - x0);
    frac = clampd(frac, 0.0, 1.0);
    g_f = F_MIN + frac * (F_MAX - F_MIN);
    g_f = floor(g_f * 2.0 + 0.5) / 2.0;
    g_f = clampd(g_f, F_MIN, F_MAX);
}

static int HitObject(int mx, int my) {
    int ox = X2S(g_objX);
    int h = (int)(g_objH * g_scale);
    int tip = g_axisY - h;
    int w = (g_srcType == 0) ? h * 62 / 100 : 0;
    int x1 = ox - 12, x2 = ox + w + 12;
    if (mx >= x1 && mx <= x2 && my >= tip - 24 && my <= tip + 3) return 2;
    if (mx >= x1 && mx <= x2 && my > tip + 3 && my <= g_axisY + 10) return 1;
    return 0;
}

static int HitLens(int mx, int my) {
    int lx = X2S(g_lensX);
    int hh = (int)(g_lensR * g_scale);
    return (abs(mx - lx) <= 26 && my >= g_axisY - hh && my <= g_axisY + hh);
}

static int HitLensEdge(int mx, int my) {
    int lx = X2S(g_lensX);
    int hh = (int)(g_lensR * g_scale);
    if (abs(mx - lx) > 26) return 0;
    return (abs(my - (g_axisY - hh)) <= 10 || abs(my - (g_axisY + hh)) <= 10);
}

static int HitScreen(int mx, int my) {
    int sx = X2S(g_screenX);
    int sh = (int)(9.2 * g_scale);
    return (abs(mx - sx) <= 22 && my >= g_axisY - sh && my <= g_axisY + sh);
}

static void ApplyEditField(HWND h) {
    if (!h) return;
    wchar_t buf[64];
    GetWindowTextW(h, buf, 64);
    wchar_t *endp = NULL;
    double v = wcstod(buf, &endp);
    if (endp == buf) return;
    int id = GetDlgCtrlID(h);
    if (id == ID_EDIT_F) {
        g_f = clampd(v, F_MIN, F_MAX);
    } else if (id == ID_EDIT_U) {
        if (v >= 1.0) g_objX = clampd(g_lensX - v, 3.0, g_lensX - 2.0);
    } else if (id == ID_EDIT_V) {
        if (v >= 1.0) g_screenX = clampd(g_lensX + v, g_lensX + 2.0, 127.0);
    } else if (id == ID_EDIT_D) {
        if (v >= LENS_R_MIN * 2.0) g_lensR = clampd(v * 0.5, LENS_R_MIN, LENS_R_MAX);
    }
    InvalidateRect(g_hwnd, NULL, FALSE);
    SyncEditFields();
}

static LRESULT CALLBACK EditProc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_SETFOCUS) {
        LRESULT r = CallWindowProcW(g_oldEditProc, h, msg, wp, lp);
        SendMessageW(h, EM_SETSEL, 0, -1);
        return r;
    }
    if (msg == WM_KEYDOWN && wp == VK_RETURN) {
        ApplyEditField(h);
        SetFocus(GetParent(h));
        return 0;
    }
    if (msg == WM_CHAR) {
        wchar_t ch = (wchar_t)wp;
        if (ch >= 32) {
            if (!((ch >= '0' && ch <= '9') || ch == '.' || ch == '-')) return 0;
        }
    }
    return CallWindowProcW(g_oldEditProc, h, msg, wp, lp);
}

static void SyncEditFields(void) {
    if (g_inSync || !g_hEdF) return;
    g_inSync = 1;
    Calc c = Compute();
    wchar_t buf[64];
    HWND hs[4] = { g_hEdF, g_hEdU, g_hEdV, g_hEdD };
    for (int i = 0; i < 4; i++) {
        if (!hs[i] || GetFocus() == hs[i]) continue;
        buf[0] = 0;
        if (i == 0) swprintf(buf, 64, L"%.1f", g_f);
        else if (i == 1) swprintf(buf, 64, L"%.1f", c.u);
        else if (i == 2) { if (c.state == 1) swprintf(buf, 64, L"%.1f", c.v); else buf[0] = 0; }
        else swprintf(buf, 64, L"%.1f", 2.0 * g_lensR);
        wchar_t cur[64];
        GetWindowTextW(hs[i], cur, 64);
        if (wcscmp(cur, buf) != 0) SetWindowTextW(hs[i], buf);
    }
    g_inSync = 0;
}

static void ShowHelp(void) {
    MessageBoxW(g_hwnd,
        L"操作说明\n\n"
        L"• 拖动红色光源（F / 箭头）：左右移动；拖顶端：改变物高\n"
        L"• 拖动蓝色透镜：改变物距（焦距保持不变）；拖透镜上下边缘：改变透镜口径 D\n"
        L"• 拖动白色光屏：承接实像，观察清晰与模糊（离焦越远越晕并溢出光屏）\n"
        L"• 底部滑块 / 滚轮（指向透镜）：调节焦距\n"
        L"• 底部输入框：直接输入 f / u / v / 口径 D，回车生效\n"
        L"• 右上角“显示选项”：分别开关三条特殊光线、折射法线、辅助线\n"
        L"• 空格：快速显示/隐藏光路图；1/2/3：分别开关三条光线\n"
        L"• N：法线；G：辅助线；S：切换光源形状（F / 箭头）；P：光屏预览\n"
        L"• 右上角“光屏预览”悬浮窗：可拖标题栏移动，显示光屏上的像\n"
        L"• 右上角“显示选项”可关闭/重新打开“光屏预览浮窗”\n"
        L"• 底部“光屏：开/关”按钮：显示或隐藏光屏（光屏板不再直接画像，成像看预览窗）\n"
        L"• F11：全屏（Esc 退出）；R：重置实验\n"
        L"• “复制图像”或 Ctrl+C：把当前画面复制到剪贴板，方便粘贴到作业/PPT\n\n"
        L"采用薄透镜近轴近似；法线按薄透镜模型画为垂直于透镜平面的方向。\n"
        L"像距 v 为负表示虚像，像与物在透镜同侧。",
        L"操作说明", MB_OK | MB_ICONINFORMATION);
}

static void EnsureBackBuffer(HDC dc) {
    if (g_backDC && g_backW == g_W && g_backH == g_H) return;
    if (g_backDC) { DeleteDC(g_backDC); g_backDC = NULL; }
    if (g_backBmp) { DeleteObject(g_backBmp); g_backBmp = NULL; }
    g_backDC = CreateCompatibleDC(dc);
    g_backBmp = CreateCompatibleBitmap(dc, g_W * SUPERSAMPLE, g_H * SUPERSAMPLE);
    SelectObject(g_backDC, g_backBmp);
    g_backW = g_W;
    g_backH = g_H;
    SetBkMode(g_backDC, TRANSPARENT);
}

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
    case WM_CREATE: {
        g_hwnd = hwnd;
        {
            HICON hi = LoadIconW(GetModuleHandleW(NULL), MAKEINTRESOURCEW(1));
            if (hi) SendMessageW(hwnd, WM_SETICON, ICON_SMALL, (LPARAM)hi);
        }
        HDC dc = GetDC(NULL);
        g_fTitle = MakeFont(28, FW_BOLD);
        g_fHead  = MakeFont(20, FW_BOLD);
        g_fBody  = MakeFont(18, FW_NORMAL);
        g_fSmall = MakeFont(15, FW_NORMAL);
        g_fBold  = MakeFont(18, FW_BOLD);
        g_fValue = MakeFont(19, FW_BOLD);
        ReleaseDC(NULL, dc);
        g_hEdF = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_RIGHT | ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP,
            82, g_H - 70, 78, 30, hwnd, (HMENU)(INT_PTR)ID_EDIT_F, GetModuleHandleW(NULL), NULL);
        g_hEdU = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_RIGHT | ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP,
            234, g_H - 70, 78, 30, hwnd, (HMENU)(INT_PTR)ID_EDIT_U, GetModuleHandleW(NULL), NULL);
        g_hEdV = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_RIGHT | ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP,
            386, g_H - 70, 78, 30, hwnd, (HMENU)(INT_PTR)ID_EDIT_V, GetModuleHandleW(NULL), NULL);
        g_hEdD = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | ES_RIGHT | ES_AUTOHSCROLL | WS_BORDER | WS_TABSTOP,
            546, g_H - 70, 84, 30, hwnd, (HMENU)(INT_PTR)ID_EDIT_D, GetModuleHandleW(NULL), NULL);
        g_oldEditProc = (WNDPROC)SetWindowLongPtrW(g_hEdF, GWLP_WNDPROC, (LONG_PTR)EditProc);
        SetWindowLongPtrW(g_hEdU, GWLP_WNDPROC, (LONG_PTR)EditProc);
        SetWindowLongPtrW(g_hEdV, GWLP_WNDPROC, (LONG_PTR)EditProc);
        SetWindowLongPtrW(g_hEdD, GWLP_WNDPROC, (LONG_PTR)EditProc);
        SendMessageW(g_hEdF, WM_SETFONT, (WPARAM)g_fSmall, TRUE);
        SendMessageW(g_hEdU, WM_SETFONT, (WPARAM)g_fSmall, TRUE);
        SendMessageW(g_hEdV, WM_SETFONT, (WPARAM)g_fSmall, TRUE);
        SendMessageW(g_hEdD, WM_SETFONT, (WPARAM)g_fSmall, TRUE);
        UpdateMetrics();
        SyncEditFields();
        return 0;
    }
    case WM_SIZE:
        UpdateMetrics();
        InvalidateRect(hwnd, NULL, FALSE);
        return 0;
    case WM_COMMAND:
        if (HIWORD(wp) == EN_KILLFOCUS && LOWORD(wp) >= ID_EDIT_F && LOWORD(wp) <= ID_EDIT_D)
            ApplyEditField((HWND)lp);
        return 0;
    case WM_GETMINMAXINFO: {
        MINMAXINFO *mm = (MINMAXINFO *)lp;
        mm->ptMinTrackSize.x = 1100;
        mm->ptMinTrackSize.y = 680;
        return 0;
    }
    case WM_TIMER:
        if (wp == 1) {
            KillTimer(hwnd, 1);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        HDC dc = BeginPaint(hwnd, &ps);
        EnsureBackBuffer(dc);
        FillC(g_backDC, (RECT){ 0, 0, g_W * SUPERSAMPLE, g_H * SUPERSAMPLE }, RGB(246, 248, 251));
        SetGraphicsMode(g_backDC, GM_ADVANCED);
        XFORM xf;
        xf.eM11 = SUPERSAMPLE; xf.eM12 = 0;
        xf.eM21 = 0; xf.eM22 = SUPERSAMPLE;
        xf.eDx = 0; xf.eDy = 0;
        SetWorldTransform(g_backDC, &xf);
        DrawAll(g_backDC);
        ModifyWorldTransform(g_backDC, NULL, MWT_IDENTITY);
        SetStretchBltMode(dc, HALFTONE);
        SetBrushOrgEx(dc, 0, 0, NULL);
        StretchBlt(dc, 0, 0, g_W, g_H, g_backDC, 0, 0,
            g_W * SUPERSAMPLE, g_H * SUPERSAMPLE, SRCCOPY);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN: {
        int mx = GET_X_LPARAM(lp), my = GET_Y_LPARAM(lp);
        POINT p = { mx, my };
        if (g_showPreview && PtInRect(&g_previewHeader, p)) {
            g_drag = DRAG_PREVIEW;
            g_previewDragDX = mx - g_previewX;
            g_previewDragDY = my - g_previewY;
            SetCapture(hwnd);
            return 0;
        }
        if (g_showPreview && PtInRect(&g_previewRect, p)) return 0;
        if (PtInRect(&g_slider, p)) {
            g_drag = DRAG_F;
            SetFFromX(mx);
            SetCapture(hwnd);
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (PtInRect(&g_btnRays, p)) {
            g_showRays = !g_showRays;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (PtInRect(&g_btnReset, p)) {
            ResetSim();
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (PtInRect(&g_btnHelp, p)) {
            ShowHelp();
            return 0;
        }
        if (PtInRect(&g_btnFull, p)) {
            ToggleFullscreen(hwnd);
            return 0;
        }
        if (PtInRect(&g_btnCopy, p)) {
            CopyCanvasToClipboard(hwnd);
            return 0;
        }
        if (PtInRect(&g_btnSource, p)) {
            g_srcType = !g_srcType;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (PtInRect(&g_btnScreen, p)) {
            g_showScreen = !g_showScreen;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (PtInRect(&g_optRays, p)) {
            g_showRays = !g_showRays;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (g_showRays && PtInRect(&g_optRay1, p)) {
            g_showRay1 = !g_showRay1;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (g_showRays && PtInRect(&g_optRay2, p)) {
            g_showRay2 = !g_showRay2;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (g_showRays && PtInRect(&g_optRay3, p)) {
            g_showRay3 = !g_showRay3;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (g_showRays && PtInRect(&g_optNormal, p)) {
            g_showNormal = !g_showNormal;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (PtInRect(&g_optGuides, p)) {
            g_showGuides = !g_showGuides;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        if (PtInRect(&g_optPreview, p)) {
            g_showPreview = !g_showPreview;
            InvalidateRect(hwnd, NULL, FALSE);
            return 0;
        }
        int oh = HitObject(mx, my);
        if (oh == 2) {
            g_drag = DRAG_OBJH;
            SetCapture(hwnd);
            return 0;
        } else if (oh == 1) {
            g_drag = DRAG_OBJ;
            SetCapture(hwnd);
            return 0;
        }
        if (HitLensEdge(mx, my)) {
            g_drag = DRAG_LENSD;
            SetCapture(hwnd);
            return 0;
        }
        if (HitLens(mx, my)) {
            g_drag = DRAG_LENS;
            SetCapture(hwnd);
            return 0;
        }
        if (HitScreen(mx, my)) {
            g_drag = DRAG_SCREEN;
            SetCapture(hwnd);
            return 0;
        }
        return 0;
    }
    case WM_MOUSEMOVE: {
        int mx = GET_X_LPARAM(lp), my = GET_Y_LPARAM(lp);
        if (g_drag == DRAG_OBJH) {
            g_objH = clampd((g_axisY - my) / g_scale, 1.0, 4.0);
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (g_drag == DRAG_OBJ) {
            g_objX = clampd(S2X(mx), 3.0, g_lensX - 2.0);
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (g_drag == DRAG_LENS) {
            double lo = g_objX + 2.0;
            if (lo < 30.0) lo = 30.0;
            double hi = g_screenX - 2.0;
            if (hi > 100.0) hi = 100.0;
            if (hi > lo) g_lensX = clampd(S2X(mx), lo, hi);
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (g_drag == DRAG_SCREEN) {
            g_screenX = clampd(S2X(mx), g_lensX + 2.0, 127.0);
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (g_drag == DRAG_F) {
            SetFFromX(mx);
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (g_drag == DRAG_LENSD) {
            g_lensR = clampd(fabs((double)(my - g_axisY)) / g_scale, LENS_R_MIN, LENS_R_MAX);
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (g_drag == DRAG_PREVIEW) {
            g_previewX = mx - g_previewDragDX;
            g_previewY = my - g_previewDragDY;
            UpdateMetrics();
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_LBUTTONUP:
        if (g_drag != DRAG_NONE) {
            g_drag = DRAG_NONE;
            ReleaseCapture();
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_MOUSEWHEEL: {
        int delta = GET_WHEEL_DELTA_WPARAM(wp);
        POINT p;
        GetCursorPos(&p);
        ScreenToClient(hwnd, &p);
        if (g_showPreview && PtInRect(&g_previewRect, p)) return 0;
        if (HitObject(p.x, p.y)) {
            g_objH = clampd(g_objH + (delta > 0 ? 0.2 : -0.2), 1.0, 4.0);
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (HitLens(p.x, p.y) || PtInRect(&g_slider, p)) {
            g_f = clampd(g_f + (delta > 0 ? 0.5 : -0.5), F_MIN, F_MAX);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    }
    case WM_KEYDOWN:
        if (wp == VK_SPACE) {
            g_showRays = !g_showRays;
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wp == VK_F11) {
            ToggleFullscreen(hwnd);
        } else if (wp == VK_ESCAPE && g_fullscreen) {
            ToggleFullscreen(hwnd);
        } else if (wp == '1') {
            g_showRay1 = !g_showRay1;
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wp == '2') {
            g_showRay2 = !g_showRay2;
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wp == '3') {
            g_showRay3 = !g_showRay3;
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wp == 'N') {
            g_showNormal = !g_showNormal;
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wp == 'G') {
            g_showGuides = !g_showGuides;
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wp == 'P') {
            g_showPreview = !g_showPreview;
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wp == 'S') {
            g_srcType = !g_srcType;
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wp == 'C' && (GetKeyState(VK_CONTROL) & 0x8000)) {
            CopyCanvasToClipboard(hwnd);
        } else if (wp == 'R') {
            ResetSim();
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wp == VK_ADD || wp == VK_OEM_PLUS) {
            g_f = clampd(g_f + 0.5, F_MIN, F_MAX);
            InvalidateRect(hwnd, NULL, FALSE);
        } else if (wp == VK_SUBTRACT || wp == VK_OEM_MINUS) {
            g_f = clampd(g_f - 0.5, F_MIN, F_MAX);
            InvalidateRect(hwnd, NULL, FALSE);
        }
        return 0;
    case WM_SETCURSOR:
        if (LOWORD(lp) == HTCLIENT) {
            POINT p;
            GetCursorPos(&p);
            ScreenToClient(hwnd, &p);
            if (g_showPreview && PtInRect(&g_previewHeader, p)) {
                SetCursor(LoadCursor(NULL, IDC_SIZEALL));
            } else if (g_showPreview && PtInRect(&g_previewRect, p)) {
                SetCursor(LoadCursor(NULL, IDC_ARROW));
            } else if (PtInRect(&g_btnRays, p) || PtInRect(&g_btnReset, p) ||
                PtInRect(&g_btnHelp, p) || PtInRect(&g_btnFull, p) ||
                PtInRect(&g_btnCopy, p) || PtInRect(&g_btnSource, p) ||
                PtInRect(&g_slider, p) ||
                PtInRect(&g_optRays, p) || PtInRect(&g_optRay1, p) ||
                PtInRect(&g_optRay2, p) || PtInRect(&g_optRay3, p) ||
                PtInRect(&g_optNormal, p) || PtInRect(&g_optGuides, p) ||
                PtInRect(&g_optPreview, p)) {
                SetCursor(LoadCursor(NULL, IDC_HAND));
            } else {
                int oh = HitObject(p.x, p.y);
                if (oh == 2) SetCursor(LoadCursor(NULL, IDC_SIZENS));
                else if (oh == 1 || HitLens(p.x, p.y) || HitScreen(p.x, p.y))
                    SetCursor(LoadCursor(NULL, IDC_SIZEWE));
                else
                    SetCursor(LoadCursor(NULL, IDC_ARROW));
            }
            return TRUE;
        }
        break;
    case WM_DESTROY:
        if (g_fTitle) DeleteObject(g_fTitle);
        if (g_fHead) DeleteObject(g_fHead);
        if (g_fBody) DeleteObject(g_fBody);
        if (g_fSmall) DeleteObject(g_fSmall);
        if (g_fBold) DeleteObject(g_fBold);
        if (g_fValue) DeleteObject(g_fValue);
        if (g_backDC) { DeleteDC(g_backDC); g_backDC = NULL; }
        if (g_backBmp) { DeleteObject(g_backBmp); g_backBmp = NULL; }
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

int WINAPI WinMain(HINSTANCE hInst, HINSTANCE hPrev, LPSTR lpCmd, int nShow) {
    (void)hPrev;
    (void)lpCmd;
    SetProcessDPIAware();
    ResetSim();

    WNDCLASSW wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInst;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = NULL;
    wc.lpszClassName = L"ConvexLensSim";
    wc.hIcon = LoadIconW(hInst, MAKEINTRESOURCEW(1));
    if (!wc.hIcon) wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    RegisterClassW(&wc);

    RECT r = { 0, 0, 1280, 680 };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
    HWND hwnd = CreateWindowW(L"ConvexLensSim", L"凸透镜成像模拟器",
        WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
        r.right - r.left, r.bottom - r.top, NULL, NULL, hInst, NULL);
    if (!hwnd) return 1;
    ShowWindow(hwnd, nShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    return (int)msg.wParam;
}
