// GangOverflow PROBE (AML mod, GTA SA Android 2.00)
// Does NOT change the game. Writes a status/symbol file for diagnosis.
#include <mod/amlmod.h>
#include <mod/logger.h>
#include <mod/config.h>
#include <stdio.h>
#include <dlfcn.h>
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
    void* handle = aml->GetLibHandle("libGTASA.so");
    logger->Info("GangOverflowProbe: libGTASA base = %p", (void*)base);

    static const char* keywords[] = {
        "PedGroup", "Membership", "FindPlayerPed", "CGame7Process",
        "EnterCar", "CTaskComplexFollow", "CTaskComplexDrive", "CPedIntelligence"
    };
    const int n = sizeof(keywords) / sizeof(keywords[0]);

    // Guessed exported names, looked up directly (does not depend on the reader)
    static const char* guesses[] = {
        "_Z13FindPlayerPedi",
        "_ZN5CGame7ProcessEv",
        "_ZN10CPedGroups9ms_groupsE",
        "_ZN19CPedGroupMembership11AddFollowerEP4CPed",
        "_ZN19CPedGroupMembership9AddMemberEP4CPed",
        "_ZN19CPedGroupMembership27CountMembersExcludingLeaderEv"
    };

    const char* outputs[] = {
        "/storage/emulated/0/android_unprotected/data/com.rockstargames.gtasa/GangOverflowProbe.txt",
        "/storage/emulated/0/Android/data/com.rockstargames.gtasa/files/GangOverflowProbe.txt",
        "/storage/emulated/0/GangOverflowProbe.txt"
    };
    for (int i = 0; i < 3; ++i)
    {
        const char* p = outputs[i];
        Note(p, "w", "MOD LOADED. base=0x%lx\n", (long)base);

        // First 16 bytes at the base address, to see what is really there
        FILE* f = fopen(p, "a");
        if (f)
        {
            const unsigned char* b = (const unsigned char*)base;
            fprintf(f, "bytes@base:");
            for (int k = 0; k < 16; ++k) fprintf(f, " %02x", b[k]);
            fprintf(f, "\n");
            fclose(f);
        }

        // Direct symbol guesses
        for (int g = 0; g < (int)(sizeof(guesses) / sizeof(guesses[0])); ++g)
        {
            void* addr = handle ? dlsym(handle, guesses[g]) : NULL;
            f = fopen(p, "a");
            if (f) { fprintf(f, "GUESS %s -> %p\n", guesses[g], addr); fclose(f); }
        }

        // Full symbol dump (overwrites the file on success)
        int written = DumpSymbols(base, p, keywords, n);
        Note(p, "a", "RESULT=%ld (-2 no ELF header, -3 no dynamic, -4 no symtab, -5 fopen)\n", (long)written);
    }
}
