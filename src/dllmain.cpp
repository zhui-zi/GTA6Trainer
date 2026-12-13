#include <windows.h>
#include "core.h"

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinst);
        core::start(hinst);
    } else if (reason == DLL_PROCESS_DETACH) {
        core::shutdown();
    }
    return TRUE;
}
