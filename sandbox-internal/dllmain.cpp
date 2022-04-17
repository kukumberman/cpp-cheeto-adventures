#include "pch.h"
#include <Windows.h>
#include <iostream>

void Main(HMODULE hModule)
{
    AllocConsole();
    FILE* f;
    freopen_s(&f, "CONOUT$", "w", stdout);

    std::cout << "injected!" << std::endl;

    MessageBox(0, L"text", L"title", MB_OK);

    fclose(f);
    FreeConsole();

    FreeLibraryAndExitThread(hModule, 0);
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD  ul_reason_for_call, LPVOID lpReserved)
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    {
        HANDLE threadHandle = CreateThread(0, 0, (LPTHREAD_START_ROUTINE)Main, hModule, 0, 0);
        if (threadHandle)
        {
            CloseHandle(threadHandle);
        }
    }
        break;
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

