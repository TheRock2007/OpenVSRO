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
#include "SilkroadOnline/Client/client/MsgStreamBuffer.h"
#include "SilkroadOnline/Client/client/SItemOperation.h"
#include "SilkroadOnline/Client/client/CEFEffect.h"
#include "SilkroadOnline/Client/client/CRStateMgr.h"
#include "SilkroadOnline/Client/client/IVertexBuffer.h"
#include "SilkroadOnline/Client/client/CDungeonObj.h"
#include "SilkroadOnline/Client/client/CRTMesh.h"
#include "SilkroadOnline/Client/client/CRTGeometry.h"

#include "SilkroadOnline/Client/client/SMsgMap.h"
#include "SilkroadOnline/Client/client/SGWndRuntimeClass.h"
#include "SilkroadOnline/Client/client/CRuntimeClassRegistry.h"
#include "SilkroadOnline/Client/client/CGFXMainFrame.h"
#include "SilkroadOnline/Client/client/CIFTSection.h"
#include "SilkroadOnline/Client/client/IIndexBuffer.h"
#include "SilkroadOnline/Client/client/IVBDynamic.h"
#include "SilkroadOnline/Client/client/CVBDynamic.h"
#include "SilkroadOnline/Client/client/CIBDynamic.h"
#include "SilkroadOnline/Client/client/STextureCacheEntry.h"
#include "SilkroadOnline/Client/client/CTextureCache.h"
#include "SilkroadOnline/Client/client/CTextureLoadingManager.h"
#include "SilkroadOnline/Client/client/SEFResourceCaches.h"
#include "SilkroadOnline/Client/client/SEFControllerRegistry.h"
#include "SilkroadOnline/Client/client/ClientMsg.h"
#include "SilkroadOnline/Client/client/CGlobalDataManager.h"
#include "SilkroadOnline/Client/client/CGlobalObj.h"
#include "SilkroadOnline/Client/client/CIEntity.h"
#include "SilkroadOnline/Client/client/CharacterVisualChange.h"
#include "SilkroadOnline/Client/client/CRTBranch.h"
#include "SilkroadOnline/Client/client/CPrimBranch.h"
#include "SilkroadOnline/Client/client/SSiegeItemForgeRecord.h"
#include "SilkroadOnline/Client/client/IInterfaceControl.h"
#include "SilkroadOnline/Client/client/CObjChild.h"
#include "gfx/gfxmainframe/ETime.h"

const char* MsgStreamCurrentProcessName() { return "client_record_tests"; }
void BSDebugOutput(const char*, ...) {}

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

struct MessageLeft { virtual ~MessageLeft() {} int left; };
struct MessageRight {
    virtual ~MessageRight() {}
    int right;
    int ReadValue() { return right; }
};
struct MessageDerived : MessageLeft, MessageRight {};

static void CheckMessageHandler()
{
    MessageDerived object;
    object.right = 0x12345678;
    typedef int (MessageDerived::*Member)();
    Member member = static_cast<Member>(&MessageRight::ReadValue);
    SMsgMapHandler handler = MsgMapHandlerFromPointer(member);
    Require(handler.nThisAdjust == reinterpret_cast<BYTE*>(static_cast<MessageRight*>(&object)) -
            reinterpret_cast<BYTE*>(&object), "message handler retains the multiple-inheritance this adjustment");
    typedef int (__thiscall *Invoke)(void*);
    Require(reinterpret_cast<Invoke>(handler.pfn)(reinterpret_cast<BYTE*>(&object) + handler.nThisAdjust)
            == object.right, "production message encoder preserves the complete native callback address");
    SMsgMapHandler direct = MsgMapHandlerFromPointer(&MessageRight::ReadValue);
    Require(direct.nThisAdjust == 0 && reinterpret_cast<Invoke>(direct.pfn)(static_cast<MessageRight*>(&object))
            == object.right, "single-inheritance callbacks retain a zero adjustment");
}

int main()
{
    CheckMessageHandler();
    {
        CObj object;
        Require(object.GetClassMetadataValue() == NULL && object.IsExactKindOf(&g_CObjRuntimeClass),
                "production metadata accessor returns the native root link");
        SGWndRuntimeClass derived("NativeMetadataTest", &g_CObjRuntimeClass, sizeof(CObj), 0);
        Require(derived.pParent == &g_CObjRuntimeClass &&
                SGWndRuntimeClass::IsDerivedFrom(&derived, &g_CObjRuntimeClass) &&
                g_RuntimeClassRegistry.FindClass(LString("NativeMetadataTest")) == &derived,
                "production registry preserves complete native parent and lookup pointers");
    }
    {
        BYTE payload[9001], restored[9001];
        for (unsigned i = 0; i < sizeof(payload); ++i) payload[i] = BYTE(i * 37);
        CMsgStreamBuffer stream;
        stream.BeginWrite();
        stream.WriteBytes(payload, sizeof(payload));
        Require(stream.m_nWritten == sizeof(payload), "message stream grows across three native nodes");
        stream.BeginRead();
        Require(stream.ReadBytes(restored, sizeof(restored)) == sizeof(restored) &&
                memcmp(payload, restored, sizeof(payload)) == 0, "message stream preserves cross-node bytes");
        CMsgStreamBuffer borrowed(0x7034, payload, sizeof(payload), 0);
        CMsgStreamBuffer copied(0x7034, payload, sizeof(payload), 1);
        payload[0] ^= 0xFF;
        borrowed.ReadBytes(restored, sizeof(restored));
        Require(restored[0] == payload[0], "borrowed message nodes retain the native source pointer");
        copied.ReadBytes(restored, sizeof(restored));
        Require(restored[0] == BYTE(payload[0] ^ 0xFF), "copied message nodes own independent bytes");
    }
    {
        SItemOperation operation;
        operation.byOperation = 0x10;
        operation.dwCosId = 0x78563412;
        operation.bySlotFrom = 13;
        operation.bySlotTo = 14;
        operation.wQuantity = 0x1234;
        CMsgStreamBuffer stream;
        stream.BeginWrite();
        operation.Serialize(&stream, 0);
        const BYTE expected[] = {0x10,0x12,0x34,0x56,0x78,13,14,0x34,0x12};
        Require(stream.m_nWritten == sizeof(expected) &&
                memcmp(stream.m_pHead->pData, expected, sizeof(expected)) == 0,
                "COS item move retains its exact nine-byte network representation");
        stream.BeginRead();
        SItemOperation decoded;
        decoded.Read(&stream, 1);
        Require(decoded.byOperation == operation.byOperation && decoded.dwCosId == operation.dwCosId &&
                decoded.bySlotFrom == 13 && decoded.bySlotTo == 14 && decoded.wQuantity == 0x1234 &&
                stream.m_nRead == stream.m_nWritten, "production item-move serializer and reader agree");
    }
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
