#include "ProcessContext.h"

wchar_t* GetWC(const char* c)
{
    const size_t size = strlen(c) + 1;
    wchar_t* wc = new wchar_t[size];
    //mbstowcs(wc, c, size);
    mbstowcs_s(nullptr, wc, size, c, size - 1);
    return wc;
}

bool ProcessContext::Find(const char* processName, PROCESSENTRY32& entry)
{
    wchar_t* targetName = GetWC(processName);

    bool isFound = false;

    entry.dwSize = sizeof(entry);

    HANDLE hSnapshot = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);

    if (hSnapshot != INVALID_HANDLE_VALUE)
    {
        if (Process32First(hSnapshot, &entry))
        {
            while (Process32Next(hSnapshot, &entry))
            {
                if (wcscmp(targetName, entry.szExeFile) == 0)
                {
                    isFound = true;
                    break;
                }
            }
        }
    }

    free(targetName);

    CloseHandle(hSnapshot);

    return isFound;
}
