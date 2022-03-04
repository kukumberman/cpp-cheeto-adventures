#pragma once
#include <Windows.h>
#include <TlHelp32.h>

bool FindProcess(const wchar_t* processName, PROCESSENTRY32& entry)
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
                if (wcscmp(processName, entry.szExeFile) == 0)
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
