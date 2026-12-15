// GangOverflow PROBE (AML mod, GTA SA Android 2.00)
// Does NOT change the game. It only writes a text file listing exported
// libGTASA.so symbols related to groups / car-entering.
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include "probe.h"

MYMODCFG(net.gangoverflow.probe, GangOverflowProbe, 0.1, you)

extern "C" void OnModLoad()
{
    uintptr_t base = aml->GetLib("libGTASA.so");
    logger->Info("GangOverflowProbe: libGTASA base = %p", (void*)base);

    static const char* keywords[] = {
        "PedGroup", "Membership", "FindPlayerPed", "CGame7Process",
        "EnterCar", "CTaskComplexFollow", "CTaskComplexDrive", "CPedIntelligence"
    };
    const int n = sizeof(keywords) / sizeof(keywords[0]);

    // Write to every location we can; whichever works, you can find.
    const char* outputs[] = {
        "/storage/emulated/0/android_unprotected/data/com.rockstargames.gtasa/GangOverflowProbe.txt",
        "/storage/emulated/0/android_unprotected/data/com.rockstargames.gtasa/files/GangOverflowProbe.txt",
        "/storage/emulated/0/Android/data/com.rockstargames.gtasa/files/GangOverflowProbe.txt",
        "/storage/emulated/0/GangOverflowProbe.txt"
    };
    for (int i = 0; i < 4; ++i)
    {
        int written = DumpSymbols(base, outputs[i], keywords, n);
        logger->Info("GangOverflowProbe: %s -> %d symbols", outputs[i], written);
    }
}
