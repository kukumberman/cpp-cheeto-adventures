#include <iostream>
#include <Windows.h>
#include <TlHelp32.h>
#include "Memory.h"

bool FindProcess(const char* processName, PROCESSENTRY32& entry)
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

bool GetProcessModule(const DWORD processId, const char* moduleName, MODULEENTRY32& entry)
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

uintptr_t GetModuleBaseAddress(const DWORD processId, const char* moduleName)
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

void PrintMemory(const HANDLE hProcess)
{
    // https://stackoverflow.com/questions/61419055/c-read-memory-addresses-within-process-range-only
    MEMORY_BASIC_INFORMATION mbi;

    unsigned char* addr = 0;

    size_t maxSize = 0;

    while (VirtualQueryEx(hProcess, addr, &mbi, sizeof(mbi)))
    {
        if (mbi.State == MEM_COMMIT && mbi.Protect != PAGE_NOACCESS && mbi.Protect != PAGE_GUARD)
        {
            if (mbi.RegionSize > maxSize)
            {
                maxSize = mbi.RegionSize;
            }
            std::cout << "base : 0x" << std::hex << mbi.BaseAddress << " end : 0x" << std::hex << (uintptr_t)mbi.BaseAddress + mbi.RegionSize << " size: " << std::dec << mbi.RegionSize << "\n";
        }
        addr += mbi.RegionSize;
    }

    std::cout << maxSize << std::endl;
}

bool FindMemoryRange(const HANDLE hProcess, const uintptr_t address, uintptr_t& start, uintptr_t& end)
{
    MEMORY_BASIC_INFORMATION mbi;

    unsigned char* addr = 0;

    while (VirtualQueryEx(hProcess, addr, &mbi, sizeof(mbi)))
    {
        if (mbi.State == MEM_COMMIT && mbi.Protect != PAGE_NOACCESS && mbi.Protect != PAGE_GUARD)
        {
            if ((uintptr_t)mbi.BaseAddress < address && address < (uintptr_t)mbi.BaseAddress + mbi.RegionSize)
            {
                start = (uintptr_t)mbi.BaseAddress;
                end = (uintptr_t)mbi.BaseAddress + mbi.RegionSize;
                return true;
            }
        }
        addr += mbi.RegionSize;
    }

    return false;
}

void UnityHack()
{
    PROCESSENTRY32 processModule;
    HANDLE hProcess = 0;

    // unity-hacking-sandbox.exe

    if (!FindProcess("BattleBit.exe", processModule))
    {
        std::cout << "Unable to find the process!" << std::endl;
        return;
    }

    hProcess = OpenProcess(PROCESS_ALL_ACCESS, false, processModule.th32ProcessID);

    uintptr_t start = 0;
    uintptr_t end = 0;

    /*uintptr_t address = 0x26F3EDCE298;
    if (FindMemoryRange(hProcess, address, start, end))
    {
        std::cout << std::hex << start << std::endl;
        std::cout << end << std::endl;
        std::cout << std::dec << end - start << std::endl;
    }*/

    start = 0x0;
    end = 0x7fffffffffffffff;

    //char signature[] = "41 ff d3 89 86"; // sandbox

    // finds only in shooting range
    // double question mark is required - parse function looks broken
    // not tested in multiplayer mode

    const char* signature = "55 48 8b ec 48 81 ec ?? ?? ?? ?? 48 89 75 ?? 48 89 7d ?? 4c 89 6d ?? 4c 89 75 ?? 4c 89 7d ?? 48 8b f1 c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? 48 8b 86";

    char* value = Memory::FindPatternEx(hProcess, signature, (char*)start, (char*)end);

    if (value == nullptr)
    {
        std::cout << "Not found" << std::endl;
        return;
    }

    std::cout << "Found!" << std::endl;

    BYTE* weaponAccuracyShot = (BYTE*)(value + 0x468);      // WeaponAccuracy:Shoot - spread
    BYTE* fpsControllerAddRecoil = (BYTE*)(value + 0x1300); // FPController:AddRecoil - euler angles
    BYTE* recoilSimulatorFire = (BYTE*)(value + 0x1338);    // RecoilSimulator:Fire - weapon procedural animation

    bool isNopped = false;

    while (true)
    {
        if (GetAsyncKeyState(VK_NUMPAD5) & 1)
        {
            isNopped = !isNopped;

            if (isNopped)
            {
                Memory::NopEx(hProcess, weaponAccuracyShot, 3);
                Memory::NopEx(hProcess, fpsControllerAddRecoil, 3);
                Memory::NopEx(hProcess, recoilSimulatorFire, 3);
            }
            else
            {
                Memory::PatchEx(hProcess, weaponAccuracyShot, (BYTE*)"\x41\xff\xd3", 3);
                Memory::PatchEx(hProcess, fpsControllerAddRecoil, (BYTE*)"\x41\xff\xd3", 3);
                Memory::PatchEx(hProcess, recoilSimulatorFire, (BYTE*)"\x41\xff\xd3", 3);
            }
        }
        else if (GetAsyncKeyState(VK_END) & 1)
        {
            break;
        }

        Sleep(50);
    }

    std::cout << "Finish" << std::endl;

    //std::vector<byte> data(9);
    //ReadProcessMemory(hProcess, value, data, sizeof(data), 0);

    //unsigned char* p = (unsigned char*)data;
    //for (int i = 0; i < strlen(data); ++i) {
    //    //if (!(i % 16) && i) printf("\n");
    //    printf("0x%02x ", p[i]);
    //}
}

void PrintCombo(const char* combopattern)
{
    //size_t patternLen = ((strlen(combopattern) + 1) / 3) + 1;
    size_t patternLen = Memory::GetComboLength(combopattern) + 1;

    char* pattern = new char[patternLen];
    char* mask = new char[patternLen];
    Memory::ParsePattern(combopattern, pattern, mask);

    std::cout << "patternLen: " << patternLen - 1 << std::endl;

    std::cout << "pattern: " << pattern << std::endl;
    std::cout << "pattern len: " << strlen(pattern) << std::endl;
    std::cout << "mask: " << mask << std::endl;
    std::cout << "mask len: " << strlen(mask) << std::endl;

    delete[] pattern;
    delete[] mask;
}

void ComboCompareBullshit()
{
    /*PrintCombo("a1 a2 ? a4 a5 a4 a5");
    PrintCombo("a1 a2 ?? a4 a5 a4 a5");*/

    PrintCombo("55 48 8b ec 48 81 ec ? ? ? ? 48 89 75 ? 48 89 7d ? 4c 89 6d ? 4c 89 75 ? 4c 89 7d ? 48 8b f1 c7 85 ? ? ? ? ? ? ? ? c7 85 ? ? ? ? ? ? ? ? c7 85 ? ? ? ? ? ? ? ? c7 85 ? ? ? ? ? ? ? ? c7 85 ? ? ? ? ? ? ? ? c7 85 ? ? ? ? ? ? ? ? c7 85 ? ? ? ? ? ? ? ? 48 8b 86");
    PrintCombo("55 48 8b ec 48 81 ec ?? ?? ?? ?? 48 89 75 ?? 48 89 7d ?? 4c 89 6d ?? 4c 89 75 ?? 4c 89 7d ?? 48 8b f1 c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? 48 8b 86");
}

int main()
{
    //UnityHack();
    ComboCompareBullshit();

    return 0;
}
