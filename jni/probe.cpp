// probe.cpp - reads the dynamic symbol table straight from memory.
#include "probe.h"

#include <elf.h>
#include <link.h>
#include <stdio.h>
#include <string.h>

#if defined(__LP64__)
typedef Elf64_Ehdr Ehdr;
typedef Elf64_Phdr Phdr;
typedef Elf64_Dyn  Dyn;
typedef Elf64_Sym  Sym;
#else
typedef Elf32_Ehdr Ehdr;
typedef Elf32_Phdr Phdr;
typedef Elf32_Dyn  Dyn;
typedef Elf32_Sym  Sym;
#endif

// Dynamic-section pointers are plain offsets on bionic but already relocated on glibc.
static uintptr_t Fix(uintptr_t base, uintptr_t p) { return (p < base) ? base + p : p; }

// Number of entries in .dynsym, derived from DT_HASH or DT_GNU_HASH.
static uint32_t CountSymbols(uintptr_t hash, uintptr_t gnuHash)
{
    if (hash)
    {
        return ((const uint32_t*)hash)[1]; // nchain
    }
    if (!gnuHash) return 0;

    const uint32_t* h = (const uint32_t*)gnuHash;
    uint32_t nBuckets  = h[0];
    uint32_t symOffset = h[1];
    uint32_t bloomSize = h[2];
    const uint32_t* buckets = (const uint32_t*)((const char*)(h + 4) + bloomSize * sizeof(uintptr_t));
    const uint32_t* chain   = buckets + nBuckets;

    uint32_t last = 0;
    for (uint32_t i = 0; i < nBuckets; ++i)
        if (buckets[i] > last) last = buckets[i];
    if (last < symOffset) return symOffset;

    while (!(chain[last - symOffset] & 1)) ++last;
    return last + 1;
}

int DumpSymbols(uintptr_t base, const char* outPath, const char* const* keywords, int nKeywords)
{
    const Ehdr* eh = (const Ehdr*)base;
    if (!base || memcmp(eh->e_ident, ELFMAG, SELFMAG) != 0) return -1;

    const Phdr* ph = (const Phdr*)(base + eh->e_phoff);
    const Dyn* dyn = NULL;
    for (int i = 0; i < eh->e_phnum; ++i)
        if (ph[i].p_type == PT_DYNAMIC) { dyn = (const Dyn*)(base + ph[i].p_vaddr); break; }
    if (!dyn) return -1;

    uintptr_t symtab = 0, strtab = 0, hash = 0, gnuHash = 0;
    for (const Dyn* d = dyn; d->d_tag != DT_NULL; ++d)
    {
        switch (d->d_tag)
        {
            case DT_SYMTAB:   symtab  = Fix(base, d->d_un.d_ptr); break;
            case DT_STRTAB:   strtab  = Fix(base, d->d_un.d_ptr); break;
            case DT_HASH:     hash    = Fix(base, d->d_un.d_ptr); break;
            case DT_GNU_HASH: gnuHash = Fix(base, d->d_un.d_ptr); break;
        }
    }
    if (!symtab || !strtab) return -1;

    uint32_t count = CountSymbols(hash, gnuHash);
    FILE* f = fopen(outPath, "w");
    if (!f) return -1;

    fprintf(f, "base=0x%lx dynsym_count=%u\n", (unsigned long)base, count);
    fprintf(f, "name\toffset\tsize\n");

    int written = 0;
    const Sym* syms = (const Sym*)symtab;
    for (uint32_t i = 0; i < count; ++i)
    {
        if (syms[i].st_value == 0) continue; // imported, not defined here
        const char* name = (const char*)(strtab + syms[i].st_name);
        for (int k = 0; k < nKeywords; ++k)
        {
            if (strstr(name, keywords[k]))
            {
                fprintf(f, "%s\t0x%lx\t%lu\n", name, (unsigned long)syms[i].st_value, (unsigned long)syms[i].st_size);
                ++written;
                break;
            }
        }
    }
    fclose(f);
    return written;
}
