#include <windows.h>
#include <stdio.h>
#include "Tools/ServiceManager/Framework/ISMPlugin.h"

int main(int count, char** arguments)
{
    if (count != 2) return 1;
    char path[MAX_PATH];
    sprintf_s(path, "%s\\CommonGuiControl.dll", arguments[1]);
    HMODULE gui = LoadLibraryA(path);
    if (!gui) { fprintf(stderr, "FAIL: GUI DLL load (%lu)\n", GetLastError()); return 1; }
    for (WORD ordinal = 1; ordinal <= 28; ++ordinal)
        if (!GetProcAddress(gui, MAKEINTRESOURCEA(ordinal))) return 1;
    const char* plugins[] = {
        "ServerControl", "Notice", "IPBlock", "UserControl", "UserStatistics", "Security",
        "CAS", "ConcurrentUserLog", "ModulePatch", "SR_Notice", "SR_Scheduler",
        "SR_UserData", "SR_UserEdit", "SR_UserLog", "SR_UserPunishment", "SR_Statistics"
    };
    for (unsigned i = 0; i < sizeof(plugins) / sizeof(plugins[0]); ++i)
    {
        sprintf_s(path, "%s\\SMPlugins\\%s.dll", arguments[1], plugins[i]);
        HMODULE library = LoadLibraryA(path);
        if (!library) { fprintf(stderr, "FAIL: %s load (%lu)\n", plugins[i], GetLastError()); return 1; }
        PFN_CREATE_PLUGIN create = reinterpret_cast<PFN_CREATE_PLUGIN>(
            GetProcAddress(library, SM_CREATE_PLUGIN_EXPORT));
        if (!create) { fprintf(stderr, "FAIL: %s factory export\n", plugins[i]); return 1; }
        sPluginCreateInfo info = {};
        info.dwReserved = 1;
        // Exercise the ABI without opening a window or connecting to a server.
        if (create(&info) || info.pPlugin) return 1;
        if (!FreeLibrary(library)) return 1;
        printf("OK: %s loaded, factory ABI verified, unloaded\n", plugins[i]);
        fflush(stdout);
    }
    FreeLibrary(gui);
    puts("PASS: all 16 SMC plugins and GUI ordinal exports");
    return 0;
}
