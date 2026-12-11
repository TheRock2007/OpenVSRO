#include <windows.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "GFXFileManager/FileManager.h"
#include "GFXFileManager/AutoFileManager.h"

static void Require(bool condition, const char* message)
{
    if (!condition) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
    printf("OK: %s\n", message);
    fflush(stdout);
}

static unsigned callbackCount = 0;
static int __cdecl ReportError(int, const char* text, const char*)
{
    ++callbackCount;
    fprintf(stderr, "File manager: %s\n", text);
    return 1;
}

int main(int count, char** arguments)
{
    Require(count == 3 || (count == 4 && strcmp(arguments[3], "--read-existing") == 0),
            "DLL and private test directory supplied");
    const bool readExisting = count == 4;
    HMODULE library = LoadLibraryA(arguments[1]);
    Require(library != NULL, "native GFX DLL loaded");
    typedef int (__stdcall* Create)(DWORD, IFileManager**, DWORD);
    typedef int (__stdcall* Release)(IFileManager*);
    Create create = reinterpret_cast<Create>(GetProcAddress(library, "GFXDllCreateObject"));
    Release release = reinterpret_cast<Release>(GetProcAddress(library, "GFXDllReleaseObject"));
    Require(create && release, "factory exports found");
    CreateDirectoryA(arguments[2], NULL);
    for (DWORD type = 1; type <= 2; ++type)
    {
        IFileManager* manager = NULL;
        create(type, &manager, 0x1007);
        Require(manager && manager->GetType() == type, "factory returned correct manager");
        manager->SetCallback(ReportError);
        char pack[MAX_PATH];
        sprintf_s(pack, "%s\\encrypted.pk2", arguments[2]);
        if (type == 1)
        {
            if (readExisting)
                Require(manager->OpenContainer(pack, "native-test", 0), "foreign pack opened");
            else
                Require(manager->CreateContainer(pack, "native-test"), "encrypted pack created");
        }
        else
        {
            char root[MAX_PATH];
            sprintf_s(root, "%s\\", arguments[2]);
            Require(manager->SetRootDirectory(root), "plain root configured");
            Require(manager->OpenContainer(root, "", 1), "plain manager registered");
        }
        const char* filename = type == 1 ? "payload.bin" : "plain.bin";
        const char payload[] = "OpenVSRO native file manager\n";
        HANDLE file;
        DWORD transferred = 0;
        if (!readExisting)
        {
            file = manager->CreateWriteFile(filename, sizeof(payload));
            Require(file != INVALID_HANDLE_VALUE, "file created");
            Require(manager->Write(file, payload, sizeof(payload), &transferred)
                    && transferred == sizeof(payload), "file written");
            Require(manager->Close(file), "writer closed");
            if (type == 1)
            {
                manager->CloseContainer();
                Require(manager->OpenContainer(pack, "native-test", 0), "encrypted pack reopened");
            }
        }
        file = manager->Open(filename, GENERIC_READ, 0);
        Require(file != INVALID_HANDLE_VALUE, "file reopened");
        char buffer[sizeof(payload)] = {0};
        Require(manager->Read(file, buffer, sizeof(buffer), &transferred)
                && transferred == sizeof(payload) && memcmp(buffer, payload, sizeof(payload)) == 0,
                "persisted contents match");
        Require(manager->Close(file), "reader closed");
        manager->CloseContainer();
        release(manager);
    }
    {
        CAutoFileManager owner;
        Require(owner.LoadDll(AUTOFM_STRING(arguments[1])), "production DLL owner loads native module");
        char root[MAX_PATH];
        sprintf_s(root, "%s\\", arguments[2]);
        IFileManager* manager = owner.CreateObject(AUTOFM_STRING(root), 2, 1, &ReportError, "");
        Require(manager && owner.m_nRef == 1, "production owner creates and counts a file manager");
        const unsigned before = callbackCount;
        Require(!manager->Close(INVALID_HANDLE_VALUE), "invalid file handle is rejected");
        Require(callbackCount == before + 1, "DLL calls the original full-width callback through its owner");
        manager->CloseContainer();
        owner.ReleaseObject(manager);
        Require(owner.m_nRef == 0 && owner.FreeDll() && owner.m_hDll == NULL,
                "production owner releases managers and unloads the module");
    }
    FreeLibrary(library);
    printf("PASS: native %u-bit DLL factory, plain files and encrypted pack persistence\n",
           unsigned(sizeof(void*) * 8));
    return 0;
}
