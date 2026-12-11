#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include "BSLib/thread/ThreadManager.h"
#include "BSLib/thread/Task.h"

// Test-only assertion sink. Production code still links BSDebug.cpp.
BOOL g_bBSDebugAsserted = FALSE;
BOOL BSAssertFail() { fputs("BSLib assertion failed\n", stderr); abort(); return FALSE; }

static void Require(bool value, const char* message)
{
    if (!value) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
}

struct Payload
{
    HANDLE event;
    void* marker;
    void* received;
};

class Worker : public CSimpleThread
{
public:
    virtual void __stdcall Run(void* argument)
    {
        Payload* payload = static_cast<Payload*>(argument);
        payload->received = payload->marker;
        SetEvent(payload->event);
    }
};

int main()
{
    CCriticalSectionBS section;
    {
        CSingleLockBS first(&section, TRUE);
        Require(first.IsLocked() != FALSE, "critical section acquired");
        CSingleLockBS recursive(&section, TRUE);
        Require(recursive.IsLocked() != FALSE, "recursive critical section acquired");
    }
    CServiceObjectSock* unused = NULL;
    (void)unused;
    THREAD_DESC description;
    Require(!description.pOwner && !description.pJob && description.dw0C == DWORD(-1),
            "thread descriptor initialized");
    Payload payload;
    payload.event = CreateEventA(NULL, TRUE, FALSE, NULL);
    Require(payload.event != NULL, "event created");
    payload.marker = &description;
    payload.received = NULL;
    Worker worker;
    Require(worker.Create(&payload, 0, THREAD_PRIORITY_NORMAL) != FALSE, "thread created");
    Require(WaitForSingleObject(payload.event, 30) == WAIT_TIMEOUT, "thread starts suspended");
    Require(worker.Resume() != FALSE, "thread resumed");
    Require(WaitForSingleObject(payload.event, 5000) == WAIT_OBJECT_0, "thread ran");
    Require(worker.Close() != FALSE, "thread joined");
    Require(payload.received == payload.marker, "pointer retained at native width");
    Require(worker.m_hThread == NULL, "thread handle released");
    Require(worker.Close() == FALSE, "second close is harmless");
    CloseHandle(payload.event);
    printf("PASS: native %u-bit thread startup, suspension, context pointer, join and locks\n",
           unsigned(sizeof(void*) * 8));
    return 0;
}
