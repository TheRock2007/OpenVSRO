#include <winsock2.h>
#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <set>
#include "SR_GameServer/sSpot.h"
#include "BSNet/Msg.h"
#include "ServerCommon/ByteStream.h"

// Test-only sinks; production builds retain their original assertion implementation.
BOOL BSAssertFail() { fputs("FAIL: production assertion\n", stderr); abort(); return FALSE; }
__declspec(noreturn) void BSAssertFailAndThrow() { fputs("FAIL: stream bounds assertion\n", stderr); abort(); }
void NetEngineLog(DWORD, const char*, ...) {}
void PoolObject_LogDoubleRelease(const char*) { fputs("FAIL: double spot release\n", stderr); abort(); }

static void Require(bool value, const char* message)
{
    if (!value) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
}

int main()
{
    std::set<DWORD> seen;
    for (int i = 0; i < 1200; ++i)
    {
        sSpot* spot = sSpot::New();
        const DWORD token = spot->GetID();
        Require(token != 0 && seen.insert(token).second, "spot tokens never repeat after pool reuse");
        Require(spot->GetID() == token, "live spot token remains stable");
        spot->m_byKind = (i & 1) ? 2 : 1;
        spot->m_by28 = 7;
        spot->m_Place.wRegionID = 0x1234;
        spot->m_Place.x = 11.0f;
        spot->m_Place.y = -22.0f;
        spot->m_Place.z = 33.0f;
        spot->m_dwObjID = 0xABCDEF01;
        BYTE buffer[32] = {};
        CByteStream stream;
        stream.m_pBuffer = buffer;
        stream.m_nCapacity = sizeof(buffer);
        stream.m_nWritePos = stream.m_nReadPos = 0;
        stream.m_dw08 = 0;
        spot->WriteToStream(&stream);
        CMsg message;
        message.Reset();
        spot->WriteToMsg(&message);
        const int size = (i & 1) ? 24 : 20;
        Require(stream.m_nWritePos == size && message.GetPayloadSize() == size,
                "spot wire size remains fixed on both architectures");
        Require(memcmp(buffer, message.m_pData + MSG_HEADER_SIZE, size) == 0, "message and stream encoders agree");
        DWORD encodedToken;
        memcpy(&encodedToken, buffer, sizeof(encodedToken));
        Require(encodedToken == token, "wire carries the stable 32-bit token");
        int coordinates[3];
        memcpy(coordinates, buffer + 8, sizeof(coordinates));
        Require(coordinates[0] == 11 && coordinates[1] == -22 && coordinates[2] == 33,
                "native place encodes fixed-width coordinates");
        if (i & 1) spot->Release();
        else { sSpot::Delete(&spot); Require(spot == NULL, "delete clears the caller pointer"); }
    }
    Require(sSpot::s_Pool.m_nInUse == 0, "all spot instances return to the pool");
    printf("PASS: native %u-bit spot token reuse and fixed-width serialization\n", unsigned(sizeof(void*) * 8));
    return 0;
}
