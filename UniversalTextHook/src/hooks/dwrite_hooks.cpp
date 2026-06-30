#include "hooks/dwrite_hooks.h"

#include "text_filter.h"
#include "text_output.h"

#include <MinHook.h>
#include <dwrite.h>
#include <Windows.h>

namespace uth {

namespace {

using DWriteCreateFactory_t = HRESULT(WINAPI*)(DWRITE_FACTORY_TYPE, REFIID, IUnknown**);
using CreateTextLayout_t = HRESULT(STDMETHODCALLTYPE*)(
    IDWriteFactory*,
    const WCHAR*,
    UINT32,
    IDWriteTextFormat*,
    FLOAT,
    FLOAT,
    IDWriteTextLayout**);

DWriteCreateFactory_t g_origDWriteCreateFactory = nullptr;
CreateTextLayout_t g_origCreateTextLayout = nullptr;
bool g_factoryHooked = false;

void CaptureString(const wchar_t* source, const WCHAR* string, UINT32 stringLength) {
    if (!string) {
        return;
    }
    const UINT32 len = stringLength == 0 ? static_cast<UINT32>(wcslen(string)) : stringLength;
    if (len == 0) {
        return;
    }
    std::wstring value(string, string + len);
    if (!ShouldEmit(value.c_str())) {
        return;
    }
    EmitText(source, value.c_str());
}

HRESULT STDMETHODCALLTYPE Hook_CreateTextLayout(
    IDWriteFactory* self,
    const WCHAR* string,
    UINT32 stringLength,
    IDWriteTextFormat* textFormat,
    FLOAT maxWidth,
    FLOAT maxHeight,
    IDWriteTextLayout** textLayout) {
    CaptureString(L"dwrite.CreateTextLayout", string, stringLength);
    return g_origCreateTextLayout(self, string, stringLength, textFormat, maxWidth, maxHeight, textLayout);
}

void TryHookFactory(IUnknown* factoryUnknown) {
    if (!factoryUnknown || g_factoryHooked) {
        return;
    }

    IDWriteFactory* factory = nullptr;
    if (FAILED(factoryUnknown->QueryInterface(__uuidof(IDWriteFactory), reinterpret_cast<void**>(&factory))) || !factory) {
        return;
    }

    void** vtable = *reinterpret_cast<void***>(factory);
    // IDWriteFactory::CreateTextLayout
    constexpr int kCreateTextLayoutIndex = 15;
    void* target = vtable[kCreateTextLayoutIndex];
    if (MH_CreateHook(target, &Hook_CreateTextLayout, reinterpret_cast<void**>(&g_origCreateTextLayout)) == MH_OK) {
        if (MH_EnableHook(target) == MH_OK) {
            g_factoryHooked = true;
        }
    }
    factory->Release();
}

HRESULT WINAPI Hook_DWriteCreateFactory(DWRITE_FACTORY_TYPE type, REFIID iid, IUnknown** factory) {
    const HRESULT hr = g_origDWriteCreateFactory(type, iid, factory);
    if (SUCCEEDED(hr) && factory && *factory) {
        TryHookFactory(*factory);
    }
    return hr;
}

bool CreateApiHook(const wchar_t* module, const char* name, void* detour, void** original) {
    HMODULE mod = GetModuleHandleW(module);
    if (!mod) {
        mod = LoadLibraryW(module);
    }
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

bool InstallDWriteHooks() {
    return CreateApiHook(
        L"dwrite.dll",
        "DWriteCreateFactory",
        &Hook_DWriteCreateFactory,
        reinterpret_cast<void**>(&g_origDWriteCreateFactory));
}

void RemoveDWriteHooks() {
    if (g_origCreateTextLayout) {
        MH_DisableHook(reinterpret_cast<void*>(g_origCreateTextLayout));
        g_origCreateTextLayout = nullptr;
    }
    g_factoryHooked = false;
}

}  // namespace uth
