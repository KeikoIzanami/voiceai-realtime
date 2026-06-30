#include "hook_manager.h"

#include "hooks/dwrite_hooks.h"
#include "hooks/gdi_hooks.h"

namespace uth {

bool InstallAllHooks() {
    bool ok = true;
    ok = InstallGdiHooks() && ok;
    ok = InstallDWriteHooks() && ok;
    return ok;
}

void RemoveAllHooks() {
    RemoveDWriteHooks();
    RemoveGdiHooks();
}

}  // namespace uth
