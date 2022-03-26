#include <iostream>
#include "ProcessContext.h"

#define PRINT(...) printf(__VA_ARGS__)
#define PRINT_LINE(format, ...) printf(format "\n", __VA_ARGS__)

int ErrorExit(const char* message)
{
    std::cout << message << std::endl;
    return 0;
}

int InjectViaLoadLibrary(int processId, const char* dllPath)
{
    HANDLE processHandle = OpenProcess(PROCESS_ALL_ACCESS, 0, processId);

    void* address = VirtualAllocEx(processHandle, nullptr, MAX_PATH, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);

    if (address == nullptr)
    {
        return ErrorExit("VirtualAllocEx failed");
    }

    if (!WriteProcessMemory(processHandle, address, dllPath, strlen(dllPath), nullptr))
    {
        return ErrorExit("WriteProcessMemory failed");
    }

    HANDLE threadHandle = CreateRemoteThread(processHandle, nullptr, 0, (LPTHREAD_START_ROUTINE)LoadLibraryA, address, 0, nullptr);

    if (!threadHandle)
    {
        return ErrorExit("CreateRemoteThread failed");
    }

    WaitForSingleObject(threadHandle, INFINITE);

    if (threadHandle)
    {
        CloseHandle(threadHandle);
    }
    
    if (!VirtualFreeEx(processHandle, address, 0, MEM_RELEASE))
    {
        std::cout << "VirtualFreeEx failed" << std::endl;
    }

    if (processHandle)
    {
        CloseHandle(processHandle);
    }

    return ErrorExit("success!");
}

/*
0: path injector executable (not used)
1: process name
2: path to dll
3: inject mode (not used at the moment)
*/
int main(int argc, char* argv[])
{
    if (argc < 3)
    {
        return ErrorExit("Invalid arguments");
    }

    char path[MAX_PATH];
    GetFullPathNameA(argv[2], sizeof(path), path, nullptr);

    struct stat buffer;
    bool exists = (stat(path, &buffer) == 0);

    if (!exists)
    {
        return ErrorExit("dll file not exists");
    }

    const char* processName = argv[1];
    const char* dllPath = path;

    ProcessContext process = ProcessContext(processName);
    if (!process.isValid())
    {
        return ErrorExit("process not found");
    }

    return InjectViaLoadLibrary(process.Id(), dllPath);
}
