#include <windows.h>
#include "core.h"

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID reserved) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinst);
        return core::start(hinst);
    } else if (reason == DLL_PROCESS_DETACH && !reserved) {
        core::shutdown();
    }
    return TRUE;
}
