// probe.h - dumps matching exported symbols of an already-loaded ELF (read from memory)
#pragma once
#include <stdint.h>

// base     : load address of the library (e.g. aml->GetLib("libGTASA.so"))
// outPath  : text file to write
// keywords : symbol is written if its name contains ANY of these substrings
// Returns number of symbols written, or -1 if the dynamic section could not be read.
int DumpSymbols(uintptr_t base, const char* outPath, const char* const* keywords, int nKeywords);
