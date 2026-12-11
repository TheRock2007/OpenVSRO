#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <memory>
#ifndef BSLIB_POOLED_ALLOCATOR_DEFINED
#error Client pooled allocator was bypassed by the standard library include path.
#endif
#if _MSC_VER >= 1900
static_assert(std::is_same<std::allocator_traits<std::allocator<char>>::rebind_alloc<char>,
                          std::allocator<char>>::value, "client allocator rebind must retain pool");
#endif
#include <string>
#include <vector>
#include <list>
#include <map>
#include "BSLib/PoolStl.h"

static void Require(bool condition, const char* message)
{
    if (!condition) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
}

struct __declspec(align(32)) AlignedValue { char data[32]; };

int main()
{
    const size_t baseline = CPoolAlloc<true>::GetLiveSmallBlockCount();
    {
        std::string text(64, 'p');
        Require(CPoolAlloc<true>::GetLiveSmallBlockCount() > baseline,
                "standard strings allocate from the locked client pool");
    }
    Require(CPoolAlloc<true>::GetLiveSmallBlockCount() == baseline,
            "standard string destruction returns its block to the client pool");
    for (int cycle = 0; cycle < 3; ++cycle)
    {
        void* blocks[260];
        for (size_t n = 0; n < 260; ++n)
        {
            blocks[n] = CPoolAlloc<true>::Allocate(n);
            Require(blocks[n] != NULL, "pool allocation");
            Require(reinterpret_cast<UINT_PTR>(blocks[n]) % (sizeof(void*) == 8 ? 16 : 8) == 0,
                    "pool preserves native alignment in every size class");
            if (n) memset(blocks[n], int(n), n);
        }
        for (size_t n = 260; n-- > 0;)
        {
            for (size_t i = 0; i < n; ++i)
                Require(static_cast<unsigned char*>(blocks[n])[i] == (n & 255), "independent blocks");
            CPoolAlloc<true>::Deallocate(blocks[n], n);
        }
    }
    for (int cycle = 0; cycle < 100; ++cycle)
    {
        std::vector<std::string> strings;
        std::list<std::string> list;
        std::map<int, std::string> map;
        LVector<LWString>::Type unlocked;
        for (int i = 0; i < 150; ++i)
        {
            std::string text(i, 'x');
            strings.push_back(text); list.push_back(text); map[i] = text;
            unlocked.push_back(LWString(i, L'y'));
        }
        std::vector<std::string> copy(strings);
        strings.clear();
        Require(copy[149] == std::string(149, 'x') && map[148].size() == 148,
                "pooled standard containers survive growth, copying and independent destruction");
        Require(unlocked[149] == LWString(149, L'y'), "unlocked pooled wide strings");
    }
    std::allocator<AlignedValue> aligned;
    AlignedValue* values = aligned.allocate(3);
    Require(reinterpret_cast<UINT_PTR>(values) % 32 == 0, "over-aligned allocation");
    aligned.deallocate(values, 3);
    bool overflow = false;
    try { aligned.allocate(size_t(-1)); } catch (const std::bad_alloc&) { overflow = true; }
    Require(overflow, "allocation size overflow rejected");
    puts("PASS: client pooled STL, native alignment, reuse, over-aligned types and overflow");
    return 0;
}
