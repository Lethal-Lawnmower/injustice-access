// SPDX-License-Identifier: GPL-3.0-only
#include "overlay.h"
#include <windows.h>
#include <MinHook.h>
#include <algorithm>

namespace ija::overlay {
namespace {

using Present = HRESULT(WINAPI*)(IDirect3DDevice9*, const RECT*, const RECT*, HWND, const RGNDATA*);
using Reset = HRESULT(WINAPI*)(IDirect3DDevice9*, D3DPRESENT_PARAMETERS*);
Present o_present; Reset o_reset; GetView g_get_view;

// The picture exists only while the menu is open. Used on the thread that presents.
IDirect3DSurface9* g_surface; IDirect3DDevice9* g_device; SIZE g_size; uint32_t g_version;

void release() { if (g_surface) g_surface->Release(); g_surface = nullptr; g_device = nullptr; }

constexpr COLORREF kBack = RGB(0, 0, 0), kText = RGB(255, 255, 255), kFocus = RGB(255, 224, 0);

void text(HDC dc, const std::wstring& s, RECT r, UINT format) { DrawTextW(dc, s.c_str(), -1, &r, format | DT_NOPREFIX); }
void fill(HDC dc, RECT r, COLORREF c) { SetBkColor(dc, c); ExtTextOutW(dc, 0, 0, ETO_OPAQUE, &r, nullptr, 0, nullptr); }

// Layout in units of the panel height, so text grows with the resolution.
void paint(HDC dc, SIZE size, const MenuView& view) {
    const int w = size.cx, h = size.cy, row = h / 14, pad = row / 2;
    const auto font = [&](int height, int weight) {
        return CreateFontW(-height, 0, 0, 0, weight, 0, 0, 0, DEFAULT_CHARSET, 0, 0, ANTIALIASED_QUALITY, FF_SWISS, L"Arial");
    };
    const HFONT big = font(row * 70 / 100, FW_BOLD), normal = font(row * 62 / 100, FW_BOLD), small_font = font(row * 48 / 100, FW_NORMAL);
    const HGDIOBJ before = SelectObject(dc, big);
    SetBkMode(dc, TRANSPARENT);
    fill(dc, {0, 0, w, h}, kText); fill(dc, {4, 4, w - 4, h - 4}, kBack);
    SetTextColor(dc, kText);
    const int total = static_cast<int>(view.lines.size()), shown = std::min(total, 9);
    text(dc, view.title, {pad, pad / 2, w - pad, pad / 2 + row}, DT_SINGLELINE | DT_VCENTER);
    text(dc, std::to_wstring(view.focus + 1) + L" / " + std::to_wstring(total), {pad, pad / 2, w - pad, pad / 2 + row}, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
    SelectObject(dc, normal);
    const int first = std::clamp(view.focus - shown / 2, 0, total - shown);
    int y = pad / 2 + row + pad / 2;
    for (int i = first; i < first + shown; ++i, y += row) {
        const bool focus = i == view.focus;
        const auto& line = view.lines[i];
        if (focus) fill(dc, {8, y, w - 8, y + row}, kFocus);
        const COLORREF ink = focus ? kBack : kText;
        SetTextColor(dc, ink);
        // The marker says the same as the colour, for people who do not see the colour.
        text(dc, (focus ? L"> " : L"   ") + line.label, {pad, y, w * 62 / 100, y + row}, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
        text(dc, line.value, {w * 62 / 100, y, w - pad, y + row}, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
        if (line.percent >= 0) {
            const RECT bar = {w * 63 / 100, y + row / 3, w * 84 / 100, y + row * 2 / 3};
            fill(dc, bar, ink);
            fill(dc, {bar.left + 3 + (bar.right - bar.left - 6) * line.percent / 100, bar.top + 3, bar.right - 3, bar.bottom - 3}, focus ? kFocus : kBack);
        }
    }
    SelectObject(dc, small_font); SetTextColor(dc, kText);
    y += pad / 2;
    fill(dc, {pad, y, w - pad, y + 3}, kText);
    text(dc, view.help, {pad, y + pad / 4, w - pad, h - row}, DT_WORDBREAK | DT_END_ELLIPSIS);
    text(dc, view.keys, {pad, h - row, w - pad, h - 6}, DT_SINGLELINE | DT_VCENTER);
    SelectObject(dc, before);
    DeleteObject(big); DeleteObject(normal); DeleteObject(small_font);
}

bool upload(IDirect3DDevice9* device, const MenuView& view, SIZE size, D3DFORMAT format) {
    if (g_device != device || g_size.cx != size.cx || g_size.cy != size.cy) release();
    if (!g_surface) {
        if (FAILED(device->CreateOffscreenPlainSurface(size.cx, size.cy, format, D3DPOOL_DEFAULT, &g_surface, nullptr))) return false;
        g_device = device; g_size = size;
    }
    BITMAPINFO info = {};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), size.cx, -size.cy, 1, 32, BI_RGB, 0, 0, 0, 0, 0};
    void* pixels = nullptr;
    const HDC dc = CreateCompatibleDC(nullptr);
    const HBITMAP bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
    D3DLOCKED_RECT lock;
    bool ok = false;
    if (bitmap) {
        const HGDIOBJ before = SelectObject(dc, bitmap);
        paint(dc, size, view);
        GdiFlush();
        if (SUCCEEDED(g_surface->LockRect(&lock, nullptr, 0))) {
            for (int y = 0; y < size.cy; ++y)
                memcpy(static_cast<char*>(lock.pBits) + y * lock.Pitch, static_cast<char*>(pixels) + y * size.cx * 4, size.cx * 4);
            ok = SUCCEEDED(g_surface->UnlockRect());
        }
        SelectObject(dc, before);
        DeleteObject(bitmap);
    }
    DeleteDC(dc);
    return ok;
}

void draw(IDirect3DDevice9* device) {
    const MenuView view = g_get_view();
    if (!view.open) return release();
    IDirect3DSurface9* target = nullptr;
    if (FAILED(device->GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &target))) return;
    D3DSURFACE_DESC d;
    target->GetDesc(&d);
    const LONG h = d.Height * 9 / 10, w = std::min<LONG>(d.Width * 94 / 100, h * 3 / 2);
    const bool current = g_surface && g_device == device && g_version == view.version && g_size.cx == w && g_size.cy == h;
    if (current || upload(device, view, {w, h}, d.Format)) {
        g_version = view.version;
        const LONG x = (d.Width - w) / 2, y = (d.Height - h) / 2;
        const RECT to = {x, y, x + w, y + h};
        // A plain copy: no render state, shader or texture of the game is touched.
        device->StretchRect(g_surface, nullptr, target, &to, D3DTEXF_NONE);
    }
    target->Release();
}

HRESULT WINAPI h_present(IDirect3DDevice9* device, const RECT* from, const RECT* to, HWND window, const RGNDATA* dirty) {
    draw(device);
    return o_present(device, from, to, window, dirty);
}

HRESULT WINAPI h_reset(IDirect3DDevice9* device, D3DPRESENT_PARAMETERS* parameters) {
    release();
    return o_reset(device, parameters);
}

}  // namespace

bool attach(IDirect3DDevice9* device, GetView get_view) {
    g_get_view = get_view;
    void** methods = *reinterpret_cast<void***>(device);
    return MH_CreateHook(methods[17], (void*)h_present, (void**)&o_present) == MH_OK &&
           MH_CreateHook(methods[16], (void*)h_reset, (void**)&o_reset) == MH_OK &&
           MH_EnableHook(methods[17]) == MH_OK && MH_EnableHook(methods[16]) == MH_OK;
}

}  // namespace ija::overlay
