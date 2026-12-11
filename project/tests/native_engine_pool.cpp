#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "EngineCommon/MemPool.h"
#include "EngineCommon/InstPool.h"
#ifdef SRO_CLIENT
#include "EngineCommon/MemPoolManager.h"
#include "EngineCommon/AllocPoolAlign16.h"
#endif

static unsigned assertions;
bool BSAssertDialog(int, const char*, const char*, ...) { ++assertions; return true; }
static void Require(bool condition, const char* message)
{
    if (!condition) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
}

#ifdef _WIN64
struct __declspec(align(32)) Value
#else
struct Value
#endif
{
    static int live;
    Value() : marker(123) { ++live; }
    virtual ~Value() { --live; }
    virtual int Read() const { return marker; }
    void ResetForPool(int active) { marker = active ? 456 : 0; }
    int marker;
    char payload[29];
};
int Value::live;

int main()
{
    for (int bytes = 1; bytes <= 257; ++bytes)
    {
#ifdef SRO_CLIENT
        CAllocPool pool(0x54455354504F4F4Cui64, bytes, 7, 1, FALSE);
#else
        CAllocPool pool(0x54455354504F4F4Cui64, bytes, 7);
#endif
#ifdef _WIN64
        pool.m_bDebug = TRUE;
#endif
        std::vector<void*> objects;
        for (int i = 0; i < 31; ++i)
        {
            void* item = pool.Alloc();
            Require(item != NULL, "engine pool allocation");
#ifdef _WIN64
            Require(reinterpret_cast<UINT_PTR>(item) % 16 == 0, "native engine item alignment");
#endif
            memset(item, i, bytes);
            DWORD_PTR* block = NULL;
            Require(pool.FindItem(static_cast<BYTE*>(item) + bytes - 1, &block) == item && block,
                    "engine pool locates an object inside every grown block");
            objects.push_back(item);
        }
        Require(pool.m_nAlloc == 31 && pool.m_nBlock == 5, "engine pool grows and counts live objects");
        for (int i = 30; i >= 0; --i)
        {
            BYTE* data = static_cast<BYTE*>(objects[i]);
            for (int n = 0; n < bytes; ++n) Require(data[n] == i, "engine pool objects do not overlap");
            pool.CheckFree(data);
            pool.ReleaseItem(data);
        }
        Require(!pool.m_pFirstBlock && pool.m_nAlloc == 0 && pool.m_nBlock == 0,
                "last release frees all engine blocks");
        void* reused = pool.Alloc();
        pool.CheckFree(reused);
        pool.PushFree(reused);
    }
    {
        CMemPool<0x544553544D454D00ui64, Value, 3, 1> pool;
        Value* first = pool.New();
        Value* second = pool.New();
        Require(first->Read() == 123 && second->Read() == 123, "typed engine objects are constructed");
        Require(reinterpret_cast<UINT_PTR>(first) % __alignof(Value) == 0
                && reinterpret_cast<UINT_PTR>(second) % __alignof(Value) == 0,
                "typed engine pool preserves object alignment");
        pool.Delete(first); pool.Delete(second);
        Require(Value::live == 0, "typed engine pool runs destructors");
    }
    {
        CInstPool<0x54455354494E5354ui64, Value, 3, 1> pool;
        Value* first = pool.Alloc();
        Require(first->Read() == 456 && Value::live == 1, "instance pool initializes its object");
        pool.Free(first);
        Require(Value::live == 1 && pool.m_nInst == 1, "instance pool retains freed instances");
        Value* reused = pool.Alloc();
        Require(reused == first && reused->Read() == 456 && Value::live == 1,
                "instance pool restores the full native vtable on reuse");
        pool.Free(reused);
        pool.DestroyFreeInstances();
        Require(Value::live == 0 && pool.m_nInst == 0 && pool.m_nAlloc == 0,
                "instance pool destroys retained instances and releases blocks");
    }
#ifdef SRO_CLIENT
    {
        CMemPoolManager manager;
        void* allocations[80];
        for (int i = 0; i < 80; ++i)
        {
            allocations[i] = manager.Alloc(i);
#ifdef _WIN64
            Require(reinterpret_cast<UINT_PTR>(allocations[i]) % 16 == 0,
                    "client manager preserves alignment after its owner header");
#endif
            memset(allocations[i], i, i);
        }
        for (int i = 79; i >= 0; --i)
        {
            BYTE* bytes = static_cast<BYTE*>(allocations[i]);
            for (int j = 0; j < i; ++j) Require(bytes[j] == i, "client size classes do not overlap");
            Require(manager.Free(allocations[i]) != FALSE, "client manager resolves native pool owner");
        }
        manager.ClearAll();
    }
#endif
    Require(assertions == 0, "engine pool guards and ownership checks passed");
    printf("PASS: native %u-bit engine block ownership, growth, alignment, object and vtable reuse\n",
           unsigned(sizeof(void*) * 8));
    return 0;
}
