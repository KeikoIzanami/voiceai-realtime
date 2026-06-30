#include "hooks/gdi_hooks.h"

#include "text_filter.h"
#include "text_output.h"

#include <MinHook.h>
#include <Windows.h>

namespace uth {

namespace {

using TextOutW_t = BOOL(WINAPI*)(HDC, int, int, LPCWSTR, int);
using ExtTextOutW_t = BOOL(WINAPI*)(HDC, int, int, UINT, const RECT*, LPCWSTR, UINT, const INT*);
using DrawTextW_t = int(WINAPI*)(HDC, LPCWSTR, int, LPRECT, UINT);
using DrawTextExW_t = int(WINAPI*)(HDC, LPWSTR, int, LPRECT, UINT, LPDRAWTEXTPARAMS);
using PolyTextOutW_t = BOOL(WINAPI*)(HDC, const POLYTEXTW*, int);

TextOutW_t g_origTextOutW = nullptr;
ExtTextOutW_t g_origExtTextOutW = nullptr;
DrawTextW_t g_origDrawTextW = nullptr;
DrawTextExW_t g_origDrawTextExW = nullptr;
PolyTextOutW_t g_origPolyTextOutW = nullptr;

void Capture(const wchar_t* source, LPCWSTR text, int length) {
    if (!text || length == 0) {
        return;
    }
    if (length < 0) {
        length = static_cast<int>(wcslen(text));
    }
    if (length <= 0) {
        return;
    }

    std::wstring value(text, text + length);
    if (!ShouldEmit(value.c_str())) {
        return;
    }
    EmitText(source, value.c_str());
}

BOOL WINAPI Hook_TextOutW(HDC hdc, int x, int y, LPCWSTR text, int length) {
    Capture(L"gdi.TextOutW", text, length);
    return g_origTextOutW(hdc, x, y, text, length);
}

BOOL WINAPI Hook_ExtTextOutW(HDC hdc, int x, int y, UINT options, const RECT* rect, LPCWSTR text, UINT length, const INT* spacing) {
    Capture(L"gdi.ExtTextOutW", text, static_cast<int>(length));
    return g_origExtTextOutW(hdc, x, y, options, rect, text, length, spacing);
}

int WINAPI Hook_DrawTextW(HDC hdc, LPCWSTR text, int length, LPRECT rect, UINT format) {
    Capture(L"gdi.DrawTextW", text, length);
    return g_origDrawTextW(hdc, text, length, rect, format);
}

int WINAPI Hook_DrawTextExW(HDC hdc, LPWSTR text, int length, LPRECT rect, UINT format, LPDRAWTEXTPARAMS params) {
    Capture(L"gdi.DrawTextExW", text, length);
    return g_origDrawTextExW(hdc, text, length, rect, format, params);
}

BOOL WINAPI Hook_PolyTextOutW(HDC hdc, const POLYTEXTW* ppt, int count) {
    if (ppt) {
        for (int i = 0; i < count; ++i) {
            Capture(L"gdi.PolyTextOutW", ppt[i].lpstr, ppt[i].n);
        }
    }
    return g_origPolyTextOutW(hdc, ppt, count);
}

bool CreateHook(const wchar_t* module, const char* name, void* detour, void** original) {
    const HMODULE mod = GetModuleHandleW(module);
    if (!mod) {
        return false;
    }
    void* target = reinterpret_cast<void*>(GetProcAddress(mod, name));
    if (!target) {
        return false;
    }
    if (MH_CreateHook(target, detour, original) != MH_OK) {
        return false;
    }
    return MH_EnableHook(target) == MH_OK;
}

}  // namespace

bool InstallGdiHooks() {
    bool ok = true;
    ok = CreateHook(L"gdi32.dll", "TextOutW", &Hook_TextOutW, reinterpret_cast<void**>(&g_origTextOutW)) && ok;
    ok = CreateHook(L"gdi32.dll", "ExtTextOutW", &Hook_ExtTextOutW, reinterpret_cast<void**>(&g_origExtTextOutW)) && ok;
    ok = CreateHook(L"user32.dll", "DrawTextW", &Hook_DrawTextW, reinterpret_cast<void**>(&g_origDrawTextW)) && ok;
    ok = CreateHook(L"user32.dll", "DrawTextExW", &Hook_DrawTextExW, reinterpret_cast<void**>(&g_origDrawTextExW)) && ok;
    ok = CreateHook(L"gdi32.dll", "PolyTextOutW", &Hook_PolyTextOutW, reinterpret_cast<void**>(&g_origPolyTextOutW)) && ok;
    return ok;
}

void RemoveGdiHooks() {
}

}  // namespace uth
