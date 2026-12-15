// GangOverflow PROBE (AML mod, GTA SA Android 2.00)
// Does NOT change the game. Writes a status/symbol file for diagnosis.
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <stdio.h>
#include "probe.h"

MYMODCFG(net.gangoverflow.probe, GangOverflowProbe, 0.1, you)

static void Note(const char* path, const char* mode, const char* fmt, long v)
{
    FILE* f = fopen(path, mode);
    if (!f) return;
    fprintf(f, fmt, v);
    fclose(f);
}

extern "C" void OnModLoad()
{
    uintptr_t base = aml->GetLib("libGTASA.so");
    logger->Info("GangOverflowProbe: libGTASA base = %p", (void*)base);

    static const char* keywords[] = {
        "PedGroup", "Membership", "FindPlayerPed", "CGame7Process",
        "EnterCar", "CTaskComplexFollow", "CTaskComplexDrive", "CPedIntelligence"
    };
    const int n = sizeof(keywords) / sizeof(keywords[0]);

    const char* outputs[] = {
        "/storage/emulated/0/android_unprotected/data/com.rockstargames.gtasa/GangOverflowProbe.txt",
        "/storage/emulated/0/Android/data/com.rockstargames.gtasa/files/GangOverflowProbe.txt",
        "/storage/emulated/0/GangOverflowProbe.txt"
    };
    for (int i = 0; i < 3; ++i)
    {
        // 1) marker first: proves the mod loaded and what base it saw
        Note(outputs[i], "w", "MOD LOADED. base=0x%lx\n", (long)base);
        // 2) symbol dump (overwrites the file if it works)
        int written = DumpSymbols(base, outputs[i], keywords, n);
        // 3) always append the result code
        Note(outputs[i], "a", "RESULT=%ld (-1 = could not read library)\n", (long)written);
    }
}
