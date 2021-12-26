#include "Process.h"

bool Process::FindProcess(const char* processName, PROCESSENTRY32& entry)
{
    bool isFound = false;

    entry.dwSize = sizeof(entry);

    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

    if (hSnapshot != INVALID_HANDLE_VALUE)
    {
        if (Process32First(hSnapshot, &entry))
        {
            while (Process32Next(hSnapshot, &entry))
            {
                if (strcmp(processName, entry.szExeFile) == 0)
                {
                    isFound = true;
                    break;
                }
            }
        }
    }

    CloseHandle(hSnapshot);

    return isFound;
}

bool Process::GetProcessModule(const DWORD processId, const char* moduleName, MODULEENTRY32& entry)
{
    bool isFound = false;

    entry.dwSize = sizeof(entry);

    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId);

    if (hSnapshot != INVALID_HANDLE_VALUE)
    {
        if (Module32First(hSnapshot, &entry))
        {
            while (Module32Next(hSnapshot, &entry))
            {
                if (strcmp(moduleName, entry.szModule) == 0)
                {
                    isFound = true;
                    break;
                }
            }
        }
    }

    CloseHandle(hSnapshot);

    return isFound;
}

uintptr_t Process::GetModuleBaseAddress(const DWORD processId, const char* moduleName)
{
    uintptr_t address = 0;

    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE | TH32CS_SNAPMODULE32, processId);

    if (hSnapshot != INVALID_HANDLE_VALUE)
    {
        MODULEENTRY32 entry;
        entry.dwSize = sizeof(entry);

        while (Module32Next(hSnapshot, &entry))
        {
            if (strcmp(entry.szModule, moduleName) == 0)
            {
                address = (uintptr_t)entry.modBaseAddr;
                break;
            }
        }

        CloseHandle(hSnapshot);
    }

    return address;
}
