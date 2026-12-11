#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <memory>
#ifndef BSLIB_POOLED_ALLOCATOR_DEFINED
#error Client records must use the production pooled allocator.
#endif
#include "SilkroadOnline/Client/client/ObjGeneralInfo.h"
#include "SilkroadOnline/Client/client/SLight.h"
#include "SilkroadOnline/Client/client/CRTDunBlock.h"
#include "GFXFileManager/JArchiveFm.h"
#include "Common/Framework/LauncherHandle.h"
#include "SilkroadOnline/Client/client/CEERefObject.h"
#include "SilkroadOnline/Client/client/CEELinkedList.h"
#include "SilkroadOnline/Client/client/SIFTVariable.h"
#include "SilkroadOnline/Client/client/CEFRenderSystem.h"
#include "SilkroadOnline/Client/client/CEFElement.h"

bool BSAssertDialog(int, const char*, const char*, ...)
{
    fputs("FAIL: production engine-pool assertion\n", stderr);
    abort();
    return false; // VC2005 does not infer the CRT abort path as non-returning here.
}

static void Require(bool condition, const char* message)
{
    if (!condition) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
}

static void CheckRecord(size_t length)
{
    ObjGeneralInfo source;
    source.packedType = 0x00031234;
    source.name.assign(length, 'R');
    source.fieldA = -17;
    source.fieldB = 0x12345678;

    // Exercise the real archive's buffer without opening a game resource file.
    CJArchiveFm archive;
    archive.m_bWrite = true;
    archive.m_pCur = archive.m_abBuffer;
    Require(source.Write(&archive) == 1, "production record writer");
    const size_t bytes = archive.m_pCur - archive.m_abBuffer;
    Require(bytes == 16 + length, "record file size is independent of native pointers");

    unsigned type = 0, storedLength = 0;
    int fieldA = 0, fieldB = 0;
    memcpy(&type, archive.m_abBuffer, 4);
    memcpy(&storedLength, archive.m_abBuffer + 4, 4);
    memcpy(&fieldA, archive.m_abBuffer + 8 + length, 4);
    memcpy(&fieldB, archive.m_abBuffer + 12 + length, 4);
    Require(type == source.packedType && storedLength == length &&
            fieldA == source.fieldA && fieldB == source.fieldB,
            "resource scalar fields keep their original four-byte encoding");
    Require(memcmp(archive.m_abBuffer + 8, source.name.c_str(), length) == 0,
            "resource name has no serialized native allocator or pointer");

    archive.m_bWrite = false;
    archive.m_pEnd = archive.m_pCur;
    archive.m_pCur = archive.m_abBuffer;
    ObjGeneralInfo restored;
    Require(restored.Read(&archive) == 1, "production record reader");
    Require(restored.name == source.name && restored.packedType == source.packedType &&
            restored.fieldA == source.fieldA && restored.fieldB == source.fieldB,
            "resource record round trip");
    Require(archive.m_pCur == archive.m_pEnd, "reader consumes exactly one record");
}

struct EffectReference : public CEERefObject
{
    EffectReference() : calls(0) {}
    virtual void OnRetirementReady() { ++calls; }
    unsigned calls;
};

struct EffectNode
{
    EffectNode* previous;
    EffectNode* next;
};

static void CheckEffectState()
{
    EffectReference ready;
    Require(ready.m_referenceCount == 0 && !ready.m_retirementRequested &&
            !ready.m_retirementDispatched, "effect reference initializes native state");
    Require(ready.RequestRetirement() == 1 && ready.calls == 1 &&
            ready.m_retirementRequested && ready.m_retirementDispatched,
            "unreferenced effect dispatches the production retirement hook");
    EffectReference held;
    held.m_referenceCount = 2;
    held.RequestRetirement();
    Require(held.calls == 0 && held.m_retirementRequested && !held.m_retirementDispatched,
            "referenced effect defers retirement");
    held.m_referenceCount = 0;
    held.RequestRetirement();
    Require(held.calls == 1 && held.m_retirementDispatched, "effect dispatches after references are released");

    CEELinkedList<EffectNode> list(&EffectNode::previous, &EffectNode::next);
    EffectNode first = {}, second = {}, middle = {};
    list.Append(&first);
    list.Append(&second);
    list.InsertBefore(&middle, &second);
    Require(list.GetCount() == 3 && list.GetHead() == &first && list.GetTail() == &second &&
            list.GetNext(&first) == &middle && list.GetPrev(&second) == &middle,
            "effect list retains native links and pointer-to-member selectors");
    Require(list.Remove(&middle) == &second && list.GetCount() == 2 &&
            list.GetNext(&first) == &second && list.GetPrev(&second) == &first,
            "effect list removes an interior node without corrupting its neighbors");
    Require(list.PopFront() == &first && !first.previous && !first.next &&
            list.GetHead() == &second && !second.previous,
            "effect list pops and clears native node links");
    Require(list.PopFront() == &second && !list.GetTail() && !list.PopFront(),
            "effect list handles the last node and empty state");
    list.Clear();
    Require(list.GetCount() == 0 && !list.GetHead() && !list.GetTail(), "effect list clears its native endpoints");
}

int main()
{
    CheckEffectState();
    const UINT_PTR handleValue = sizeof(void*) == 8
        ? static_cast<UINT_PTR>(0x1234567887654321ui64) : static_cast<UINT_PTR>(0x87654321u);
    HWND window = reinterpret_cast<HWND>(handleValue);
    char handleText[LAUNCHER_HANDLE_TEXT_CAPACITY];
    LauncherWindowToText(window, handleText);
    Require(LauncherWindowFromText(handleText) == window,
            "launcher/client handshake retains all native handle bits");
    Require(LauncherWindowFromText("123 /1 2 3") == reinterpret_cast<HWND>(UINT_PTR(123)),
            "handshake accepts the remaining launcher command-line arguments");
    CheckRecord(0);
    CheckRecord(7);
    CheckRecord(15);
    CheckRecord(16);
    CheckRecord(513);
    SLight light;
    Require(light.pLight == NULL, "native light has no runtime allocation on construction");
    printf("PASS: client resource layouts and production archive round trips (%u-bit)\n",
           unsigned(sizeof(void*) * 8));
    return 0;
}
