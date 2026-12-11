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

int main()
{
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
