// Offline check of the native scanner: maps the game exe's sections at their RVAs (as data, never executed)
// and compares the result with the list derived from the exception table (natives.tsv: HASH<TAB>rva).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <unordered_map>
#include "../src/scan.h"

int main(int argc, char** argv)
{
    if (argc < 2) { printf("usage: scan_test game.exe [natives.tsv]\n"); return 2; }
    HANDLE f = CreateFileA(argv[1], GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if (f == INVALID_HANDLE_VALUE) { printf("cannot open exe\n"); return 2; }
    HANDLE m = CreateFileMappingA(f, 0, PAGE_READONLY, 0, 0, 0);
    const uint8_t* d = (const uint8_t*)MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0);
    const IMAGE_NT_HEADERS64* nt = (const IMAGE_NT_HEADERS64*)(d + ((const IMAGE_DOS_HEADER*)d)->e_lfanew);
    uint8_t* img = (uint8_t*)VirtualAlloc(0, nt->OptionalHeader.SizeOfImage, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    const IMAGE_SECTION_HEADER* s = IMAGE_FIRST_SECTION(nt);
    uint8_t* lo = 0; uint8_t* hi = 0;
    for (int i = 0; i < nt->FileHeader.NumberOfSections; ++i) {
        memcpy(img + s[i].VirtualAddress, d + s[i].PointerToRawData, s[i].SizeOfRawData);
        if (s[i].Characteristics & IMAGE_SCN_MEM_EXECUTE) { lo = img + s[i].VirtualAddress; hi = lo + s[i].Misc.VirtualSize; }
    }
    std::vector<ScanHit> hits;
    DWORD t0 = GetTickCount();
    ShviScanNatives(lo, hi, hits);
    printf("scan: %zu handlers in %lu ms\n", hits.size(), GetTickCount() - t0);
    std::unordered_map<uint64_t, uint32_t> got;
    int reloc5 = 0;
    for (auto& h : hits) { got[h.hash] = (uint32_t)(h.start - img); if (h.prologue >= 5) ++reloc5; }
    printf("distinct hashes: %zu, with a >=5 byte relocatable prologue: %d\n", got.size(), reloc5);
    if (argc > 2) {
        FILE* t = fopen(argv[2], "r"); char line[128]; int total = 0, same = 0, missing = 0, differ = 0;
        while (t && fgets(line, sizeof line, t)) {
            unsigned long long h; unsigned rva;
            if (sscanf(line, "%llx\t%x", &h, &rva) != 2) continue;
            ++total;
            auto it = got.find(h);
            if (it == got.end()) { ++missing; if (missing <= 5) printf("  missing %016llX rva %x\n", h, rva); }
            else if (it->second != rva) { ++differ; if (differ <= 5) printf("  differ %016llX want %x got %x\n", h, rva, it->second); }
            else ++same;
        }
        printf("reference %d: same %d, missing %d, different start %d, extra %d\n", total, same, missing, differ, (int)got.size() - same - differ);
    }
    return 0;
}
