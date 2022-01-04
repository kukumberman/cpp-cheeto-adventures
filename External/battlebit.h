#pragma once
#include <iostream>
#include <vector>
#include "Process.h"
#include "Memory.h"
#include "Utils.h"

namespace battlebit
{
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

    void RunOld()
    {
        PROCESSENTRY32 processModule;

        if (!Process::FindProcess("BattleBit.exe", processModule))
        {
            std::cout << "Unable to find the process!" << std::endl;
            getchar();
            return;
        }

        HANDLE hProcess = OpenProcess(PROCESS_ALL_ACCESS, false, processModule.th32ProcessID);

        uintptr_t start = 0;
        uintptr_t end = 0;

        start = 0x0;
        end = 0x7fffffffffff;

        const char* signature = "55 48 8b ec 48 81 ec ?? ?? ?? ?? 48 89 75 ?? 48 89 7d ?? 4c 89 6d ?? 4c 89 75 ?? 4c 89 7d ?? 48 8b f1 c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? c7 85 ?? ?? ?? ?? ?? ?? ?? ?? 48 8b 86";

        std::vector<char> pattern;
        std::vector<char> mask;
        Memory::ParsePattern(signature, pattern, mask);

        char* value = Memory::PatternScanEx(hProcess, pattern.data(), mask.data(), (char*)start, (char*)end);

        // works only with ??
        // double question mark is required - parse function looks broken
        //char* value = Memory::FindPatternEx(hProcess, signature, (char*)start, (char*)end);

        if (value == nullptr)
        {
            std::cout << "Not found" << std::endl;
            getchar();
            return;
        }

        std::cout << "Found!" << std::endl;
        //std::cout << value << std::endl;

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

                std::cout << "Is enabled: " << (isNopped ? "yes" : "no") << std::endl;
            }
            else if (GetAsyncKeyState(VK_END) & 1)
            {
                break;
            }

            Sleep(10);
        }

        std::cout << "Finish" << std::endl;
    }

    char* ReadUnicodeString(const HANDLE hProcess, const uintptr_t address)
    {
        int length = Memory::Read<int>(hProcess, address + 0x10);

        wchar_t* buffer = new wchar_t[length * 2];
        buffer[length] = '\0'; // it works
        ReadProcessMemory(hProcess, (LPCVOID)(address + 0x14), buffer, length * 2, 0);

        char* name = TO_CHAR(buffer);
        //std::wstring name(buffer);

        delete[] buffer;

        return name;
    }

	void RunNew()
	{
        PROCESSENTRY32 processModule;

        if (!Process::FindProcess("BattleBit.exe", processModule))
        {
            std::cout << "Unable to find the process!" << std::endl;
            getchar();
            return;
        }

        HANDLE m_ProcessHandle = OpenProcess(PROCESS_ALL_ACCESS, false, processModule.th32ProcessID);

        MODULEENTRY32 gameAssemblyModule;
        if (!Process::GetProcessModule(processModule.th32ProcessID, "GameAssembly.dll", gameAssemblyModule))
        {
            std::cout << "Unable to find GameAssembly.dll" << std::endl;
            getchar();
            return;
        }

        uintptr_t gameAssemblyBaseAddress = (uintptr_t)gameAssemblyModule.modBaseAddr;

        uintptr_t staticBase = Memory::ReadChainEx(m_ProcessHandle, gameAssemblyBaseAddress + 0x18DC010, { 0xB8, 0x0 });

        std::cout << std::hex << staticBase << std::dec << std::endl;
        std::cout << "1" << std::endl;

        while (true)
        {
            uintptr_t localPlayerAddress = staticBase + 0x8;

            uintptr_t localPlayerBase = Memory::Read<uintptr_t>(m_ProcessHandle, localPlayerAddress);

            if (localPlayerBase == 0)
            {
                std::cout << "No player found!" << std::endl;
                Sleep(1000);
                continue;
            }

            // playerNetworkBase + 0x58 = NetView (view)
            // view + 0x48 = NetworkClient (owner)
            // owner + 0x3c = lastSpawmTime (just for testing)
            // owner + 0x40 = PlayerStats
            // owner + 0x50 = nickname
            // owner + 0x58 = fullname
            // owner + 0x60 = scroreboardname
            // owner + 0x68 = chatname

            // 0x10 = string length
            // 0x14 = string value

            uintptr_t fpManagerBase = Memory::Read<uintptr_t>(m_ProcessHandle, localPlayerBase + 0x20);

            uintptr_t cameraAddress = Memory::Read<uintptr_t>(m_ProcessHandle, fpManagerBase + 0x40) + 0x10;
            uintptr_t viewMatrixAddress = Memory::Read<uintptr_t>(m_ProcessHandle, cameraAddress) + 0xDC;
            Matrix4x4 matrix = Memory::Read<Matrix4x4>(m_ProcessHandle, viewMatrixAddress);

            uintptr_t listAddress = Memory::Read<uintptr_t>(m_ProcessHandle, staticBase + 0x18);
            std::vector<uintptr_t> players = Memory::ReadList<uintptr_t>(m_ProcessHandle, listAddress);

            system("cls");

            /*Vector3 world = { -367, 22, -280 };
            Vector2 screen;

            if (World2Screen(matrix, { 800, 600 }, world, screen))
            {
                printf("%d %d\n", (int)screen.x, (int)screen.y);
            }*/

            std::cout << std::hex << localPlayerBase << std::dec << std::endl;
            
            for (size_t i = 0; i < 4; i++)
            {
                int j = i * 4;
                printf("%-10.2f %-10.2f %-10.2f %-10.2f\n", matrix.v[j], matrix.v[j + 1], matrix.v[j + 2], matrix.v[j + 3]);
            }

            for (size_t i = 0; i < players.size(); i++)
            {
                uintptr_t address = players[i];

                uintptr_t stateAddress = Memory::Read<uintptr_t>(m_ProcessHandle, address + 0x30);
                PlayerNetworkState state = Memory::Read<PlayerNetworkState>(m_ProcessHandle, stateAddress);
                uintptr_t viewAddress = Memory::Read<uintptr_t>(m_ProcessHandle, address + 0x58);

                uintptr_t clientAddress = viewAddress + 0x48;

                uintptr_t clientBase = Memory::Read<uintptr_t>(m_ProcessHandle, clientAddress);
                uintptr_t nicknameAddress = Memory::Read<uintptr_t>(m_ProcessHandle, clientBase + 0x50);
                
                /*printf("stateAddress: %llx\n", stateAddress);
                printf("viewAddress: %llx\n", viewAddress);
                printf("clientAddress: %llx\n", clientBase);
                printf("nicknameAddress: %llx\n", nicknameAddress);*/

                int length = Memory::Read<int>(m_ProcessHandle, nicknameAddress + 0x10);

                /*SIZE_T bytesRead = 0;
                wchar_t* buffer = new wchar_t[length * 2];
                buffer[length] = '\0'; // it works
                ReadProcessMemory(m_ProcessHandle, (LPCVOID)(nicknameAddress + 0x14), buffer, length * 2, &bytesRead);
                //std::wstring name(buffer);
                delete[] buffer;*/

                //std::wstring name = ReadWideString(m_ProcessHandle, nicknameAddress);
                char* name = ReadUnicodeString(m_ProcessHandle, nicknameAddress);

                Vector3 pos = state.ServerPosition;
                printf("%zd: %llx [%d] (%.2f, %.2f, %.2f) %s \n", i, stateAddress, state.isFriendly, pos.x, pos.y, pos.z, name);

                delete name;
            }

            Sleep(500);
        }

        // no recoil shit

        uintptr_t start = 0;
        uintptr_t end = 0;

        // it constantly finds the signature since function is inside module
        start = gameAssemblyBaseAddress;
        end = gameAssemblyBaseAddress + gameAssemblyModule.modBaseSize;

        // or instead of pattern scanning use GameAssembly.dll+3eda30 offset to find function base

        const char* signature = "40 55 53 48 8d 6c 24 ? 48 81 ec ? ? ? ? 80 3d ? ? ? ? ? 48 8b d9 75 ? 8b 0d ? ? ? ? e8 ? ? ? ? c6 05 ? ? ? ? ? 48 8b 83";

        std::vector<char> pattern;
        std::vector<char> mask;
        Memory::ParsePattern(signature, pattern, mask);

        char* value = Memory::PatternScanEx(m_ProcessHandle, pattern.data(), mask.data(), (char*)start, (char*)end);

        if (value == nullptr)
        {
            std::cout << "Not found" << std::endl;
            getchar();
            return;
        }

        std::cout << "Found!" << std::endl;

        BYTE* weaponAccuracyShot = (BYTE*)(value + 0x347);      // WeaponAccuracy:Shoot - spread
        BYTE* fpsControllerAddRecoil = (BYTE*)(value + 0xCFE);  // FPController:AddRecoil - euler angles
        BYTE* recoilSimulatorFire = (BYTE*)(value + 0xD27);     // RecoilSimulator:Fire - weapon procedural animation

        /*std::cout << std::hex << "0x" << uintptr_t(value) << std::dec << std::endl;
        std::cout << std::hex << "0x" << uintptr_t(weaponAccuracyShot) << std::dec << std::endl;
        std::cout << std::hex << "0x" << uintptr_t(fpsControllerAddRecoil) << std::dec << std::endl;
        std::cout << std::hex << "0x" << uintptr_t(recoilSimulatorFire) << std::dec << std::endl;*/

        BYTE bufferSpread[5];
        BYTE bufferAngles[5];
        BYTE bufferAnim[5];
        
        ReadProcessMemory(m_ProcessHandle, (LPCVOID)weaponAccuracyShot, &bufferSpread, 5, 0);
        ReadProcessMemory(m_ProcessHandle, (LPCVOID)fpsControllerAddRecoil, &bufferAngles, 5, 0);
        ReadProcessMemory(m_ProcessHandle, (LPCVOID)recoilSimulatorFire, &bufferAnim, 5, 0);

        bool isNopped = false;

        while (true)
        {
            if (GetAsyncKeyState(VK_NUMPAD5) & 1)
            {
                isNopped = !isNopped;

                if (isNopped)
                {
                    Memory::NopEx(m_ProcessHandle, weaponAccuracyShot, 5);
                    Memory::NopEx(m_ProcessHandle, fpsControllerAddRecoil, 5);
                    Memory::NopEx(m_ProcessHandle, recoilSimulatorFire, 5);
                }
                else
                {
                    Memory::PatchEx(m_ProcessHandle, weaponAccuracyShot, bufferSpread, 5);
                    Memory::PatchEx(m_ProcessHandle, fpsControllerAddRecoil, bufferAngles, 5);
                    Memory::PatchEx(m_ProcessHandle, recoilSimulatorFire, bufferAnim, 5);
                }

                std::cout << "Is enabled: " << (isNopped ? "yes" : "no") << std::endl;
            }
            else if (GetAsyncKeyState(VK_END) & 1)
            {
                break;
            }

            Sleep(10);
        }

        std::cout << "Finish" << std::endl;
	}

    void Run()
    {
        RunNew();
    }
}
