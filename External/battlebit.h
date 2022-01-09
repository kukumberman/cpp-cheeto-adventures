#pragma once
#include <iostream>
#include <vector>
#include "Overlay.h"
#include "Process.h"
#include "Memory.h"
#include "Utils.h"
#include "MemoryContext.h"
#include "Gradient.h"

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

        if (!Process::FindProcess(L"BattleBit.exe", processModule))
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

    void* ReadBytes(const HANDLE hProcess, const uintptr_t address, const int count)
    {
        void* buffer = malloc(count);
        ReadProcessMemory(hProcess, (LPCVOID)address, buffer, count, 0);
        return buffer;
    }

    wchar_t* ReadUnityString(const HANDLE hProcess, const uintptr_t address)
    {
        int length = Memory::Read<int>(hProcess, address + 0x10);
        void* buffer = ReadBytes(hProcess, address + 0x14, length * 2);
        auto* b = static_cast<wchar_t*>(buffer);
        //b[length] = '\0'; // it helps if multibyte character set
        return b;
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

    OverlayApp* m_Overlay = nullptr;
    HANDLE m_ProcessHandle = 0;
    MemoryContext* m_Memory = nullptr;

    uintptr_t m_GameAssemblyBaseAddress = 0;
    uintptr_t m_StaticBase = 0;

    bool m_NoRecoil = false;

    BYTE bufferSpread[5];
    BYTE bufferAngles[5];
    BYTE bufferAnim[5];

    uintptr_t weaponAccuracyShot;
    uintptr_t fpsControllerAddRecoil;
    uintptr_t recoilSimulatorFire;

    float m_DistanceThreshold = 200;

    float m_RadarZoomAmount = 1;
    int m_RadarRadius = 100;

    std::vector<Vector2> m_PositionsOnRadar;

    D3DCOLOR m_WhiteColor = D3DCOLOR_XRGB(255, 255, 255);
    D3DCOLOR m_GrayColor = D3DCOLOR_XRGB(128, 128, 128);

    Gradient m_Gradient;

    std::vector<rgb> m_GradientColors
    {
        { 255, 0, 0 },
        { 255, 255, 0 },
        { 0, 255, 0 },
        { 0, 0, 255 },
    };

    PlayerNetworkState GetPlayerData(uintptr_t address)
    {
        uintptr_t stateAddress = m_Memory->Read<uintptr_t>(address + 0x30);
        PlayerNetworkState state = m_Memory->Read<PlayerNetworkState>(stateAddress);
        return state;
    }

    bool InitNoRecoil()
    {
        uintptr_t start = m_GameAssemblyBaseAddress;
        uintptr_t end = m_GameAssemblyBaseAddress + 30 * 1000 * 1000;

        // or instead of pattern scanning use GameAssembly.dll+3eda30 offset to find function base (outdated since update)

        const char* signature = "40 55 53 48 8d 6c 24 ? 48 81 ec ? ? ? ? 80 3d ? ? ? ? ? 48 8b d9 75 ? 8b 0d ? ? ? ? e8 ? ? ? ? c6 05 ? ? ? ? ? 48 8b 83";

        std::vector<char> pattern;
        std::vector<char> mask;
        Memory::ParsePattern(signature, pattern, mask);

        uintptr_t value = m_Memory->PatternScanEx(pattern.data(), mask.data(), start, end);

        if (value == 0)
        {
            std::cout << "Not found" << std::endl;
            getchar();
            return false;
        }

        std::cout << "Found!" << std::endl;
        std::cout << std::hex << value << std::dec << std::endl;

        weaponAccuracyShot = value + 0x347;      // WeaponAccuracy:Shoot - spread
        fpsControllerAddRecoil = value + 0xCFE;  // FPController:AddRecoil - euler angles
        recoilSimulatorFire = value + 0xD27;     // RecoilSimulator:Fire - weapon procedural animation

        // todo refactor
        ReadProcessMemory(m_ProcessHandle, (LPCVOID)weaponAccuracyShot, &bufferSpread, 5, 0);
        ReadProcessMemory(m_ProcessHandle, (LPCVOID)fpsControllerAddRecoil, &bufferAngles, 5, 0);
        ReadProcessMemory(m_ProcessHandle, (LPCVOID)recoilSimulatorFire, &bufferAnim, 5, 0);

        return true;
    }

    void ToggleRecoil()
    {
        m_NoRecoil = !m_NoRecoil;

        if (m_NoRecoil)
        {
            m_Memory->NopEx(weaponAccuracyShot, 5);
            m_Memory->NopEx(fpsControllerAddRecoil, 5);
            m_Memory->NopEx(recoilSimulatorFire, 5);
        }
        else
        {
            m_Memory->PatchEx(weaponAccuracyShot, bufferSpread, 5);
            m_Memory->PatchEx(fpsControllerAddRecoil, bufferAngles, 5);
            m_Memory->PatchEx(recoilSimulatorFire, bufferAnim, 5);
        }

        std::cout << "Is recoil disabled: " << (m_NoRecoil ? "yes" : "no") << std::endl;
    }

    void Render(OverlayApp* overlay)
    {
        overlay->Draw()->Text(50, 50, L"%d", (int)(1 / overlay->DeltaTime()));
        overlay->Draw()->Line(0, 0, 100, 100);
    }

    void Keyboard(OverlayApp* overlay)
    {
        if (GetAsyncKeyState(VK_NUMPAD2) & 1)
        {
            overlay->Close();
        }
        else if (GetAsyncKeyState(VK_NUMPAD5) & 1)
        {
            ToggleRecoil();
        }
    }

    void DrawRadar(OverlayApp* overlay)
    {
        Vector2 screenSize = { (float)overlay->Width(), (float)overlay->Height() };

        //Vector2 screenCenter = screenSize * 0.5f;

        int offset = 50;

        Vector2 radarCenter;
        radarCenter.x = screenSize.x - m_RadarRadius - offset;
        radarCenter.y = m_RadarRadius + offset;

        overlay->Draw()->Circle(radarCenter.x, radarCenter.y, m_RadarRadius);
        overlay->Draw()->Circle(radarCenter.x, radarCenter.y, 2);

        float radiusInPixels = m_RadarRadius * m_RadarZoomAmount;

        for (size_t i = 0; i < m_PositionsOnRadar.size(); i++)
        {
            Vector2 relative = m_PositionsOnRadar[i];
            
            if (Vector2::Magnitude(relative) > radiusInPixels)
            {
                continue;
            }

            Vector2 pos = relative / m_RadarZoomAmount + radarCenter;
            overlay->Draw()->Circle(pos.x, pos.y, 5);
        }
    }

    Vector3 GetShootingRangePosition()
    {
        return { -367, 22, -280 };
    }

    void ReadHandler(OverlayApp* overlay)
    {
        Vector2 screenSize = { (float)overlay->Width(), (float)overlay->Height() };

        uintptr_t localPlayerAddress = m_StaticBase + 0x8;

        uintptr_t localPlayerBase = m_Memory->Read<uintptr_t>(localPlayerAddress);

        if (localPlayerBase == 0)
        {
            //std::cout << "No player found!" << std::endl;
            return;
        }

        // playerNetworkBase + 0x58 = NetView (view)
        // view + 0x48 = NetworkClient (owner)
        // owner + 0x3c = lastSpawmTime (just for testing)
        // owner + 0x40 = PlayerStats
        // owner + 0x50 = nickname
        // owner + 0x58 = fullname
        // owner + 0x60 = scroreboardname
        // owner + 0x68 = chatname

        uintptr_t fpManagerBase = m_Memory->Read<uintptr_t>(localPlayerBase + 0x20);

        uintptr_t cameraAddress = m_Memory->Read<uintptr_t>(fpManagerBase + 0x40) + 0x10;
        uintptr_t viewMatrixAddress = m_Memory->Read<uintptr_t>(cameraAddress) + 0xDC;
        Matrix4x4 matrix = m_Memory->Read<Matrix4x4>(viewMatrixAddress);

        uintptr_t listAddress = m_Memory->Read<uintptr_t>(m_StaticBase + 0x18);
        std::vector<uintptr_t> players = Memory::ReadList<uintptr_t>(m_ProcessHandle, listAddress);

        //system("cls");

        /*Vector2Int windowSize = m_Memory->Read<Vector2Int>(gameoverlayrendererBase + 0x1941A4);
        printf("Window size: (%d, %d)\n", windowSize.x, windowSize.y);*/

        Vector2 screenCenter = screenSize * 0.5;

        PlayerNetworkState localState = GetPlayerData(localPlayerBase);

        Vector2 playerCenter = Vector2(localState.ClientPosition.x, localState.ClientPosition.z);

        m_PositionsOnRadar.clear();

        // radar shooting range example
        Vector3 world = GetShootingRangePosition();
        Vector2 target = Vector2(world.x, world.z);
        
        float angle = localState.MouseLook.x;
        Vector2 result = Vector2::RotatePoint(target, playerCenter, angle);
        Vector2 rotated = Vector2::Scale(result, Vector2(1, -1));
        m_PositionsOnRadar.push_back(rotated);

        /*Vector2 viewportPos;

        Vector2 screenSize = { 800, 600 };

        if (World2Viewport(matrix, world, viewportPos))
        {
            Vector2 screen = Viewport2Screen(viewportPos, screenSize);
            printf("(%d, %d) (%.2f, %.2f)\n", (int)(screen.x), (int)(screen.y), viewportPos.x, viewportPos.y);
        }*/

        //std::cout << std::hex << localPlayerBase << std::dec << std::endl;

        /*for (size_t i = 0; i < 4; i++)
        {
            int j = i * 4;
            printf("%-10.2f %-10.2f %-10.2f %-10.2f\n", matrix.v[j], matrix.v[j + 1], matrix.v[j + 2], matrix.v[j + 3]);
        }*/

        overlay->Draw()->SetColor(m_WhiteColor);

        for (size_t i = 0; i < players.size(); i++)
        {
            uintptr_t address = players[i];

            PlayerNetworkState state = GetPlayerData(address);

            if (state.isMine) continue;
            if (state.isFriendly) continue;

            uintptr_t netViewAddress = m_Memory->Read<uintptr_t>(address + 0x70);

            uintptr_t networkClientBase = m_Memory->Read<uintptr_t>(netViewAddress + 0x48);

            uintptr_t nicknameAddress = m_Memory->Read<uintptr_t>(networkClientBase + 0x50);

            //char* name = ReadUnicodeString(m_ProcessHandle, nicknameAddress);
            //wchar_t* name = ReadUnityString(m_ProcessHandle, nicknameAddress);
            //delete name;

            Vector3 pos = state.ClientPosition;
            //printf("%zd: %llx [%d] (%.2f, %.2f, %.2f) %s \n", i, stateAddress, state.isFriendly, pos.x, pos.y, pos.z, name);

            float distance01 = state.DistanceToLocalPlayer / m_DistanceThreshold;

            Vector2 viewportPos;
            if (World2Viewport(matrix, pos, viewportPos))
            {
                Vector2 screenPos = Viewport2Screen(viewportPos, screenSize);
                if (overlay->InsideScreen(screenPos.x, screenPos.y))
                {
                    if (state.isDown)
                    {
                        overlay->Draw()->SetColor(m_GrayColor);
                    }
                    else
                    {
                        rgb distanceColor = m_Gradient.getRgb(distance01);
                        overlay->Draw()->SetColor(D3DCOLOR_XRGB(distanceColor.red, distanceColor.green, distanceColor.blue));
                    }

                    overlay->Draw()->Circle(screenPos.x, screenPos.y, 2);

                    /*uintptr_t boneArray = (uintptr_t)state.BonePositions;
                    
                    std::vector<Vector3> bones = Memory::ReadArray<Vector3>(m_ProcessHandle, boneArray);

                    overlay->Draw()->Text(screenPos.x, screenPos.y - 20, L"%d", bones.size());

                    for (size_t i = 0; i < bones.size(); i++)
                    {
                        if (World2Viewport(matrix, bones[i], viewportPos))
                        {
                            screenPos = Viewport2Screen(viewportPos, screenSize);

                            overlay->Draw()->Circle(screenPos.x, screenPos.y, 2);
                            overlay->Draw()->Text(screenPos.x, screenPos.y - 10, L"%d", i);
                        }
                    }*/
                }
            }
        }
    }

	void RunNew()
	{
        PROCESSENTRY32 processModule;

        if (!Process::FindProcess(L"BattleBit.exe", processModule))
        {
            std::cout << "Unable to find the process!" << std::endl;
            getchar();
            return;
        }

        m_ProcessHandle = OpenProcess(PROCESS_ALL_ACCESS, false, processModule.th32ProcessID);

        MODULEENTRY32 gameAssemblyModule;
        if (!Process::GetProcessModule(processModule.th32ProcessID, L"GameAssembly.dll", gameAssemblyModule))
        {
            std::cout << "Unable to find GameAssembly.dll" << std::endl;
            getchar();
            return;
        }

        // used for getting window size
        MODULEENTRY32 gameoverlayrenderer;
        Process::GetProcessModule(processModule.th32ProcessID, L"gameoverlayrenderer64.dll", gameoverlayrenderer);
        uintptr_t gameoverlayrendererBase = (uintptr_t)gameoverlayrenderer.modBaseAddr;

        m_Memory = new MemoryContext(m_ProcessHandle);

        m_GameAssemblyBaseAddress = (uintptr_t)gameAssemblyModule.modBaseAddr;

        m_StaticBase = m_Memory->ReadChain(m_GameAssemblyBaseAddress + 0x18E1098, { 0xB8, 0x0 });

        std::cout << std::hex << m_StaticBase << std::dec << std::endl;

        InitNoRecoil();

        m_Gradient.initialize(0, 1, m_GradientColors);

        m_Overlay = new OverlayApp(L"BattleBit");
        m_Overlay->Create();
        m_Overlay->AddCallback(ReadHandler);
        m_Overlay->AddCallback(DrawRadar);
        m_Overlay->AddCallback(Render);
        m_Overlay->AddCallback(Keyboard);

        m_Overlay->Run();

        return;

        system("pause");

        // no recoil shit

        uintptr_t start = 0;
        uintptr_t end = 0;

        // it constantly finds the signature since function is inside module
        start = m_GameAssemblyBaseAddress;
        end = m_GameAssemblyBaseAddress + gameAssemblyModule.modBaseSize;

        // or instead of pattern scanning use GameAssembly.dll+3eda30 offset to find function base (outdated since update)

        const char* signature = "40 55 53 48 8d 6c 24 ? 48 81 ec ? ? ? ? 80 3d ? ? ? ? ? 48 8b d9 75 ? 8b 0d ? ? ? ? e8 ? ? ? ? c6 05 ? ? ? ? ? 48 8b 83";

        std::vector<char> pattern;
        std::vector<char> mask;
        Memory::ParsePattern(signature, pattern, mask);

        uintptr_t value = m_Memory->PatternScanEx(pattern.data(), mask.data(), start, end);

        if (value == 0)
        {
            std::cout << "Not found" << std::endl;
            getchar();
            return;
        }

        std::cout << "Found!" << std::endl;
        std::cout << std::hex << value << std::dec << std::endl;

        uintptr_t weaponAccuracyShot = value + 0x347;      // WeaponAccuracy:Shoot - spread
        uintptr_t fpsControllerAddRecoil = value + 0xCFE;  // FPController:AddRecoil - euler angles
        uintptr_t recoilSimulatorFire = value + 0xD27;     // RecoilSimulator:Fire - weapon procedural animation

        /*std::cout << std::hex << "0x" << uintptr_t(value) << std::dec << std::endl;
        std::cout << std::hex << "0x" << uintptr_t(weaponAccuracyShot) << std::dec << std::endl;
        std::cout << std::hex << "0x" << uintptr_t(fpsControllerAddRecoil) << std::dec << std::endl;
        std::cout << std::hex << "0x" << uintptr_t(recoilSimulatorFire) << std::dec << std::endl;*/

        BYTE bufferSpread[5];
        BYTE bufferAngles[5];
        BYTE bufferAnim[5];
        
        // todo refactor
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
                    m_Memory->NopEx(weaponAccuracyShot, 5);
                    m_Memory->NopEx(fpsControllerAddRecoil, 5);
                    m_Memory->NopEx(recoilSimulatorFire, 5);
                }
                else
                {
                    m_Memory->PatchEx(weaponAccuracyShot, bufferSpread, 5);
                    m_Memory->PatchEx(fpsControllerAddRecoil, bufferAngles, 5);
                    m_Memory->PatchEx(recoilSimulatorFire, bufferAnim, 5);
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

    void Foo(OverlayApp* overlay)
    {
        overlay->Draw()->Line(0, 0, overlay->Width(), overlay->Height());
        overlay->Draw()->Line(overlay->Width(), 0, 0, overlay->Height());
        overlay->Draw()->Circle(overlay->Width() * 0.5f, overlay->Height() * 0.5f, 50);
    }

    void Run()
    {
        /*m_Overlay = new OverlayApp(L"Calculator");
        m_Overlay->Create();
        m_Overlay->AddCallback(Foo);

        m_Overlay->Run();*/

        RunNew();
    }
}
