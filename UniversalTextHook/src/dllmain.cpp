#include "engine_detect.h"
#include "hook_manager.h"
#include "text_filter.h"
#include "text_output.h"

#include <MinHook.h>
#include <Windows.h>

namespace {

DWORD WINAPI InitThread(LPVOID) {
    uth::InitOutput();
    uth::ResetFilter();

    if (MH_Initialize() != MH_OK) {
        uth::EmitText(L"error", L"MinHook init failed");
        return 1;
    }

    if (!uth::InstallAllHooks()) {
        uth::EmitText(L"warn", L"Some hooks failed to install");
    } else {
        uth::EmitText(L"status", L"UniversalTextHook ready");
    }

    const uth::EngineInfo engine = uth::DetectEngine();
    uth::LogEngineAdvice(engine);
    return 0;
}

}  // namespace

BOOL APIENTRY DllMain(HMODULE module, DWORD reason, LPVOID) {
    switch (reason) {
        case DLL_PROCESS_ATTACH:
            DisableThreadLibraryCalls(module);
            CloseHandle(CreateThread(nullptr, 0, InitThread, nullptr, 0, nullptr));
            break;
        case DLL_PROCESS_DETACH:
            uth::RemoveAllHooks();
            MH_DisableHook(MH_ALL_HOOKS);
            MH_Uninitialize();
            uth::ShutdownOutput();
            break;
        default:
            break;
    }
    return TRUE;
}
