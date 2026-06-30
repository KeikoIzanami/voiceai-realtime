#include "engine_detect.h"

#include "text_output.h"

#include <Windows.h>
#include <tlhelp32.h>

#include <string>

namespace uth {

namespace {

bool HasModule(const wchar_t* name) {
    return GetModuleHandleW(name) != nullptr;
}

bool HasModuleContaining(const wchar_t* needle) {
    const DWORD pid = GetCurrentProcessId();
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, pid);
    if (snapshot == INVALID_HANDLE_VALUE) {
        return false;
    }

    MODULEENTRY32W entry{};
    entry.dwSize = sizeof(entry);
    bool found = false;
    if (Module32FirstW(snapshot, &entry)) {
        do {
            if (wcsstr(entry.szModule, needle) != nullptr) {
                found = true;
                break;
            }
        } while (Module32NextW(snapshot, &entry));
    }
    CloseHandle(snapshot);
    return found;
}

}  // namespace

EngineInfo DetectEngine() {
    EngineInfo info;

    if (HasModule(L"UnityPlayer.dll")) {
        info.kind = EngineKind::Unity;
        if (HasModule(L"GameAssembly.dll")) {
            info.detail = L"Unity IL2CPP";
        } else if (HasModule(L"mono-2.0-bdwgc.dll") || HasModule(L"mono.dll")) {
            info.detail = L"Unity Mono";
        } else {
            info.detail = L"Unity";
        }
        return info;
    }

    if (HasModuleContaining(L"UE4") || HasModuleContaining(L"Unreal") || HasModule(L"EOSSDK-Win64-Shipping.dll")) {
        info.kind = EngineKind::Unreal;
        info.detail = L"Unreal Engine";
        return info;
    }

    if (HasModuleContaining(L"godot")) {
        info.kind = EngineKind::Godot;
        info.detail = L"Godot";
        return info;
    }

    if (HasModule(L"renpy.exe") || HasModule(L"librenpython.dll")) {
        info.kind = EngineKind::RenPy;
        info.detail = L"Ren'Py";
        return info;
    }

    info.kind = EngineKind::Unknown;
    info.detail = L"Unknown / custom";
    return info;
}

void LogEngineAdvice(const EngineInfo& info) {
    EmitText(L"engine", info.detail.c_str());

    switch (info.kind) {
        case EngineKind::Unity:
            EmitText(
                L"advice",
                L"Unity: dung them BepInEx plugin (DaveTheDiverSubtitleHook) de lay dialogue chuan hon GDI hook.");
            break;
        case EngineKind::Unreal:
            EmitText(
                L"advice",
                L"Unreal: GDI/DWrite thuong khong du. Nen dung UE4SS hook UTextBlock::SetText.");
            break;
        case EngineKind::Godot:
            EmitText(L"advice", L"Godot: can mod GDExtension hoac OCR.");
            break;
        case EngineKind::RenPy:
            EmitText(L"advice", L"Ren'Py: doc script / hook say() chuan hon.");
            break;
        default:
            EmitText(L"advice", L"GDI + DirectWrite hook dang chay. Xem UniversalTextHook.log trong thu muc game.");
            break;
    }
}

}  // namespace uth
