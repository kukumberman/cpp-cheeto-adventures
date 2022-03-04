#pragma once
#include <iostream>
#include <vector>
#include <fstream>
#include <string>
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>
#include "Overlay.h"
#include "Process.h"
#include "Memory.h"
#include "Utils.h"
#include "MemoryContext.h"
#include "Gradient.h"
#include "Radar.h"
#include <emmintrin.h>
#include <xmmintrin.h>
#include "xorstr.hpp"
#include "Cipher.h"

namespace battlebit
{
    namespace offsets
    {
        struct NoRecoil
        {
            ptrdiff_t WeaponAccuracyShot;
            ptrdiff_t FPControllerAddRecoil;
            ptrdiff_t RecoilSimulatorFire;
        };

        struct PlayerNetworkStatic
        {
            ptrdiff_t LocalPlayer;
            ptrdiff_t InstancesList;
        };

        struct PlayerNetwork
        {
            ptrdiff_t FPController;
            ptrdiff_t THPController;
            ptrdiff_t PlayerNetworkState;
            ptrdiff_t NetView;
        };

        struct FPController
        {
            ptrdiff_t Camera;
            ptrdiff_t FPMouseLook;
        };

        struct FPMouseLook
        {
            ptrdiff_t Pitch;
            ptrdiff_t Yaw;
        };

        struct Offsets
        {
            NoRecoil NoRecoil;
            PlayerNetworkStatic PlayerNetworkStatic;
            PlayerNetwork PlayerNetwork;
            FPController FPController;
            FPMouseLook FPMouseLook;
        };
    }

    struct Bone
    {
        int index;
        Vector3 position;
    };

    std::string FromJson(std::string path);

    int GetOffset(std::string path);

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

    /*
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
    */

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

    Cipher m_Cipher = Cipher(xorstr_("best security ever"));

    nlohmann::json m_JsonData;
    offsets::Offsets m_Offsets;

    bool m_AllowExecution = true;

    MODULEENTRY32 m_GameAssemblyModule;

    OverlayApp* m_Overlay = nullptr;
    HANDLE m_ProcessHandle = 0;
    MemoryContext* m_Memory = nullptr;

    uintptr_t m_StaticBase = 0;

    bool m_NoRecoilInitialized = false;
    bool m_NoRecoil = false;

    bool m_DrawSkeleton = true;

    BYTE bufferSpread[5];
    BYTE bufferAngles[5];
    BYTE bufferAnim[5];

    uintptr_t weaponAccuracyShot;
    uintptr_t fpsControllerAddRecoil;
    uintptr_t recoilSimulatorFire;

    float m_DistanceThreshold = 200;

    Radar m_Radar;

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
        uintptr_t stateAddress = m_Memory->Read<uintptr_t>(address + m_Offsets.PlayerNetwork.PlayerNetworkState);
        PlayerNetworkState state = m_Memory->Read<PlayerNetworkState>(stateAddress);
        return state;
    }

    int NotifyPause(std::string message)
    {
        std::cout << message << std::endl;
        std::cout << xorstr_("Press any key to close") << std::endl;
        getchar();
        return 0;
    }

    bool InitNoRecoil()
    {
        uintptr_t start = (uintptr_t)m_GameAssemblyModule.modBaseAddr;
        uintptr_t end = start + m_GameAssemblyModule.modBaseSize;

        // or instead of pattern scanning use GameAssembly.dll+3eda30 offset to find function base (outdated since update)

        uintptr_t value = m_Memory->FindSignatureEx(FromJson(xorstr_("Signatures.HandleShootingBase")).c_str(), start, end);

        if (value == 0)
        {
            return false;
        }

        weaponAccuracyShot = value + m_Offsets.NoRecoil.WeaponAccuracyShot;
        fpsControllerAddRecoil = value + m_Offsets.NoRecoil.FPControllerAddRecoil;
        recoilSimulatorFire = value + m_Offsets.NoRecoil.RecoilSimulatorFire;

        // todo refactor
        ReadProcessMemory(m_ProcessHandle, (LPCVOID)weaponAccuracyShot, &bufferSpread, 5, 0);
        ReadProcessMemory(m_ProcessHandle, (LPCVOID)fpsControllerAddRecoil, &bufferAngles, 5, 0);
        ReadProcessMemory(m_ProcessHandle, (LPCVOID)recoilSimulatorFire, &bufferAnim, 5, 0);

#ifdef _DEBUG
        printf(xorstr_("No recoil found - %llx\n"), value);
#else
        printf(xorstr_("No recoil found!\n"));
#endif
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

        printf(xorstr_("Is recoil disabled: %s\n"), m_NoRecoil ? xorstr_("yes") : xorstr_("no"));
    }

    void ToggleSkeleton()
    {
        m_DrawSkeleton = !m_DrawSkeleton;

        printf(xorstr_("Draw skeleton: %s\n"), m_DrawSkeleton ? xorstr_("yes") : xorstr_("no"));
    }

    void Render(OverlayApp* overlay)
    {
        //overlay->Draw()->Text(50, 50, L"%d", (int)(1 / overlay->DeltaTime()));
        //overlay->Draw()->Line(0, 0, 100, 100);
        overlay->Draw()->Text(50, 50, L":-)");

        overlay->Draw()->Text(50, 100, L"%d", overlay->FrameCount() % 50);
    }

    void Keyboard(OverlayApp* overlay)
    {
        if (GetAsyncKeyState(VK_NUMPAD2) & 1)
        {
            overlay->Close();
        }
        else if (GetAsyncKeyState(VK_NUMPAD5) & 1)
        {
            if (m_NoRecoilInitialized)
            {
                ToggleRecoil();
            }
        }
        else if (GetAsyncKeyState(VK_NUMPAD7) & 1)
        {
            ToggleSkeleton();
        }
    }

    Vector3 GetShootingRangePosition()
    {
        return { -370, 22, -290 };
    }

    struct transform_access_read_only_t
    {
        uint64_t transform_data{};
    };

    struct transform_data_t
    {
        uint64_t transform_array{};
        uint64_t transform_indices{};
    };

    struct matrix34_t
    {
        Vector4 vec0{};
        Vector4 vec1{};
        Vector4 vec2{};
    };

    Vector3 get_bone_position(uintptr_t pTransform)
    {
        // https://github.com/krispybyte/Simple-Rust-Base/blob/f4906705b61f0dd20934dea94905b40a612237db/sdk/classes/bone.hpp

        __m128 result{};

        const __m128 mulVec0 = { -2.000, 2.000, -2.000, 0.000 };
        const __m128 mulVec1 = { 2.000, -2.000, -2.000, 0.000 };
        const __m128 mulVec2 = { -2.000, -2.000, 2.000, 0.000 };

        transform_access_read_only_t transform_access_read_only = m_Memory->Read<transform_access_read_only_t>(pTransform + 0x38);
        unsigned int index = m_Memory->Read<unsigned int>(pTransform + 0x40);
        transform_data_t transform_data = m_Memory->Read<transform_data_t>(transform_access_read_only.transform_data + 0x18);

        if (transform_data.transform_array && transform_data.transform_indices)
        {
            result = m_Memory->Read<__m128>(transform_data.transform_array + 0x30 * index);
            int transform_index = m_Memory->Read<int>(transform_data.transform_indices + 0x4 * index);
            int safe = 0;
            while (transform_index >= 0 && safe++ < 200)
            {
                matrix34_t matrix = m_Memory->Read<matrix34_t>(transform_data.transform_array + 0x30 * transform_index);

                __m128 xxxx = _mm_castsi128_ps(_mm_shuffle_epi32(*(__m128i*)(&matrix.vec1), 0x00));	// xxxx
                __m128 yyyy = _mm_castsi128_ps(_mm_shuffle_epi32(*(__m128i*)(&matrix.vec1), 0x55));	// yyyy
                __m128 zwxy = _mm_castsi128_ps(_mm_shuffle_epi32(*(__m128i*)(&matrix.vec1), 0x8E));	// zwxy
                __m128 wzyw = _mm_castsi128_ps(_mm_shuffle_epi32(*(__m128i*)(&matrix.vec1), 0xDB));	// wzyw
                __m128 zzzz = _mm_castsi128_ps(_mm_shuffle_epi32(*(__m128i*)(&matrix.vec1), 0xAA));	// zzzz
                __m128 yxwy = _mm_castsi128_ps(_mm_shuffle_epi32(*(__m128i*)(&matrix.vec1), 0x71));	// yxwy
                __m128 tmp7 = _mm_mul_ps(*(__m128*)(&matrix.vec2), result);

                result = _mm_add_ps(_mm_add_ps(
                    _mm_add_ps(
                        _mm_mul_ps(
                            _mm_sub_ps(
                                _mm_mul_ps(_mm_mul_ps(xxxx, mulVec1), zwxy),
                                _mm_mul_ps(_mm_mul_ps(yyyy, mulVec2), wzyw)),
                            _mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(tmp7), 0xAA))),
                        _mm_mul_ps(
                            _mm_sub_ps(
                                _mm_mul_ps(_mm_mul_ps(zzzz, mulVec2), wzyw),
                                _mm_mul_ps(_mm_mul_ps(xxxx, mulVec0), yxwy)),
                            _mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(tmp7), 0x55)))),
                    _mm_add_ps(
                        _mm_mul_ps(
                            _mm_sub_ps(
                                _mm_mul_ps(_mm_mul_ps(yyyy, mulVec0), yxwy),
                                _mm_mul_ps(_mm_mul_ps(zzzz, mulVec1), zwxy)),
                            _mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(tmp7), 0x00))),
                        tmp7)), *(__m128*)(&matrix.vec0));

                transform_index = m_Memory->Read<int>(transform_data.transform_indices + 0x4 * transform_index);
            }
        }

        return Vector3(result.m128_f32[0], result.m128_f32[1], result.m128_f32[2]);
    }

    Vector3 get_position(uintptr_t transform_internal)
    {
        // https://github.com/0x000223/EscapeFromTarkov/blob/dev/src/NativeExternalTest/unity_types/transform.hpp

        constexpr __m128 mul_vec0 = { -2.f,  2.f, -2.f, 0.f };
        constexpr __m128 mul_vec1 = { 2.f, -2.f, -2.f, 0.f };
        constexpr __m128 mul_vec2 = { -2.f, -2.f,  2.f, 0.f };

        void* matrix_buffer = nullptr;
        void* index_buffer = nullptr;

        int index = 0;

        try
        {
            //auto transform_internal = m_Memory->Read<uintptr_t>(address + 0x10);

            auto matrix = m_Memory->Read<uintptr_t>(transform_internal + 0x38);
            index = m_Memory->Read<int>(transform_internal + 0x40);

            auto matrix_list = m_Memory->Read<uintptr_t>(matrix + 0x18);
            auto index_list = m_Memory->Read<uintptr_t>(matrix + 0x20);

            auto matrix_size = sizeof(matrix34_t) * index + sizeof(matrix34_t);
            auto index_size = sizeof(int) * index + sizeof(int);

            if (matrix_size > 25000)
            {
                return Vector3(0, 0, 0); // TODO - bandaid temp fix
            }

            matrix_buffer = ReadBytes(m_ProcessHandle, matrix_list, matrix_size);
            index_buffer = ReadBytes(m_ProcessHandle, index_list, index_size);
        }
        catch (...)
        {
            printf("shit 41\n");
            return Vector3(0, 0, 0);
        }

        if (!matrix_buffer || !index_buffer)
        {
            free(matrix_buffer);
            free(index_buffer);

            printf("shit 41.5\n");
            return Vector3(0, 0, 0);
        }

        auto result = *reinterpret_cast<__m128*>(reinterpret_cast<uintptr_t>(matrix_buffer) + 0x30 * index);

        auto transform_index = *reinterpret_cast<int*>(reinterpret_cast<uintptr_t>(index_buffer) + 0x4 * index);

        int safe = 0;

        while (transform_index >= 0 && safe++ < 2000)
        {
            matrix34_t matrix_34;

            try
            {
                //matrix_34 = *reinterpret_cast<matrix34_t*>(reinterpret_cast<uintptr_t>(matrix_buffer) + 0x30 * transform_index);
                matrix_34 = m_Memory->Read<matrix34_t>(reinterpret_cast<uintptr_t>(matrix_buffer) + 0x30 * transform_index);

                __m128 xxxx = _mm_castsi128_ps(_mm_shuffle_epi32(*reinterpret_cast<__m128i*>(&matrix_34.vec1), 0x00));
                __m128 yyyy = _mm_castsi128_ps(_mm_shuffle_epi32(*reinterpret_cast<__m128i*>(&matrix_34.vec1), 0x55));
                __m128 zwxy = _mm_castsi128_ps(_mm_shuffle_epi32(*reinterpret_cast<__m128i*>(&matrix_34.vec1), 0x8E));
                __m128 wzyw = _mm_castsi128_ps(_mm_shuffle_epi32(*reinterpret_cast<__m128i*>(&matrix_34.vec1), 0xDB));
                __m128 zzzz = _mm_castsi128_ps(_mm_shuffle_epi32(*reinterpret_cast<__m128i*>(&matrix_34.vec1), 0xAA));
                __m128 yxwy = _mm_castsi128_ps(_mm_shuffle_epi32(*reinterpret_cast<__m128i*>(&matrix_34.vec1), 0x71));

                __m128 tmp7 = _mm_mul_ps(*reinterpret_cast<__m128*>(&matrix_34.vec2), result);

                result = _mm_add_ps(
                    _mm_add_ps(
                        _mm_add_ps(
                            _mm_mul_ps(
                                _mm_sub_ps(
                                    _mm_mul_ps(_mm_mul_ps(xxxx, mul_vec1), zwxy),
                                    _mm_mul_ps(_mm_mul_ps(yyyy, mul_vec2), wzyw)),
                                _mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(tmp7), 0xAA))),
                            _mm_mul_ps(
                                _mm_sub_ps(
                                    _mm_mul_ps(_mm_mul_ps(zzzz, mul_vec2), wzyw),
                                    _mm_mul_ps(_mm_mul_ps(xxxx, mul_vec0), yxwy)),
                                _mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(tmp7), 0x55)))),
                        _mm_add_ps(
                            _mm_mul_ps(
                                _mm_sub_ps(
                                    _mm_mul_ps(_mm_mul_ps(yyyy, mul_vec0), yxwy),
                                    _mm_mul_ps(_mm_mul_ps(zzzz, mul_vec1), zwxy)),
                                _mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(tmp7), 0x00))),
                            tmp7)), *reinterpret_cast<__m128*>(&matrix_34.vec0));

                //transform_index = *reinterpret_cast<int*>(reinterpret_cast<uintptr_t>(index_buffer) + 0x4 * transform_index);
                transform_index = m_Memory->Read<int>(reinterpret_cast<uintptr_t>(index_buffer) + 0x4 * transform_index);
            }
            catch (...)
            {
                printf("shit 42\n");
                free(matrix_buffer);
                free(index_buffer);
                return Vector3(0, 0, 0);
            }
        }

        free(matrix_buffer);
        free(index_buffer);

        return Vector3(result.m128_f32[0], result.m128_f32[1], result.m128_f32[2]);
    }

    Vector3 GetPosition(uintptr_t transform_internal)
    {
        // https://www.unknowncheats.me/forum/unity/280145-unity-external-bone-position-transform.html

        auto some_ptr = m_Memory->Read<uint64_t>(transform_internal + 0x38);
        auto index = m_Memory->Read<int32_t>(transform_internal + 0x38 + sizeof(uint64_t));
        if (!some_ptr)
            return Vector3();

        auto relation_array = m_Memory->Read<uint64_t>(some_ptr + 0x8);
        if (!relation_array)
            return Vector3();

        auto dependency_index_array = m_Memory->Read<uint64_t>(some_ptr + 0x10);
        if (!dependency_index_array)
            return Vector3();

        __m128i temp_0;
        __m128 xmmword_1410D1340 = { -2.f, 2.f, -2.f, 0.f };
        __m128 xmmword_1410D1350 = { 2.f, -2.f, -2.f, 0.f };
        __m128 xmmword_1410D1360 = { -2.f, -2.f, 2.f, 0.f };
        __m128 temp_1;
        __m128 temp_2;
        auto temp_main = m_Memory->Read<__m128>(relation_array + index * 48);
        auto dependency_index = m_Memory->Read<int32_t>(dependency_index_array + index);

        while (dependency_index >= 0)
        {
            auto relation_index = 6 * dependency_index;

            temp_0 = m_Memory->Read<__m128i>(relation_array + 8 * relation_index + 16);
            temp_1 = m_Memory->Read<__m128>(relation_array + 8 * relation_index + 32);
            temp_2 = m_Memory->Read<__m128>(relation_array + 8 * relation_index);

            __m128 v10 = _mm_mul_ps(temp_1, temp_main);
            __m128 v11 = _mm_castsi128_ps(_mm_shuffle_epi32(temp_0, 0));
            __m128 v12 = _mm_castsi128_ps(_mm_shuffle_epi32(temp_0, 85));
            __m128 v13 = _mm_castsi128_ps(_mm_shuffle_epi32(temp_0, -114));
            __m128 v14 = _mm_castsi128_ps(_mm_shuffle_epi32(temp_0, -37));
            __m128 v15 = _mm_castsi128_ps(_mm_shuffle_epi32(temp_0, -86));
            __m128 v16 = _mm_castsi128_ps(_mm_shuffle_epi32(temp_0, 113));
            __m128 v17 = _mm_add_ps(
                _mm_add_ps(
                    _mm_add_ps(
                        _mm_mul_ps(
                            _mm_sub_ps(
                                _mm_mul_ps(_mm_mul_ps(v11, xmmword_1410D1350), v13),
                                _mm_mul_ps(_mm_mul_ps(v12, xmmword_1410D1360), v14)),
                            _mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(v10), -86))),
                        _mm_mul_ps(
                            _mm_sub_ps(
                                _mm_mul_ps(_mm_mul_ps(v15, xmmword_1410D1360), v14),
                                _mm_mul_ps(_mm_mul_ps(v11, xmmword_1410D1340), v16)),
                            _mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(v10), 85)))),
                    _mm_add_ps(
                        _mm_mul_ps(
                            _mm_sub_ps(
                                _mm_mul_ps(_mm_mul_ps(v12, xmmword_1410D1340), v16),
                                _mm_mul_ps(_mm_mul_ps(v15, xmmword_1410D1350), v13)),
                            _mm_castsi128_ps(_mm_shuffle_epi32(_mm_castps_si128(v10), 0))),
                        v10)),
                temp_2);

            temp_main = v17;
            dependency_index = m_Memory->Read<int32_t>(dependency_index_array + dependency_index);
        }

        return *reinterpret_cast<Vector3*>(&temp_main);
    }

    struct Quaternion
    {
        float x, y, z, w;
    };

    //For sizeof(TMatrix) == 0x28
    /*struct TMatrix
    {
        Vector3 position;
        Quaternion rotation;
        Vector3 scale;
    };*/

    //For sizeof(TMatrix) == 0x30
    struct TMatrix
    {
        Vector4 position;
        Quaternion rotation;
        Vector4 scale;
    };

    Vector3 Transform_getPosition(uintptr_t transform_internal)
    {
        // https://www.unknowncheats.me/forum/unity/479921-external-world-position-transform.html

        uintptr_t matrix = m_Memory->Read<uintptr_t>(transform_internal + 0x38);
        uintptr_t index = m_Memory->Read<uintptr_t>(transform_internal + 0x40);

        uintptr_t matrix_list = m_Memory->Read<uintptr_t>(matrix + 0x18);
        uintptr_t matrix_indices = m_Memory->Read<uintptr_t>(matrix + 0x20);

        Vector3 result = m_Memory->Read<Vector3>(matrix_list + sizeof(TMatrix) * index);
        int transformIndex = m_Memory->Read<int>(matrix_indices + sizeof(int) * index);

        while (transformIndex >= 0)
        {
            TMatrix tMatrix = m_Memory->Read<TMatrix>(matrix_list + sizeof(TMatrix) * transformIndex);

            float rotX = tMatrix.rotation.x;
            float rotY = tMatrix.rotation.y;
            float rotZ = tMatrix.rotation.z;
            float rotW = tMatrix.rotation.w;

            float scaleX = result.x * tMatrix.scale.x;
            float scaleY = result.y * tMatrix.scale.y;
            float scaleZ = result.z * tMatrix.scale.z;

            result.x = tMatrix.position.x + scaleX +
                (scaleX * ((rotY * rotY * -2.0) - (rotZ * rotZ * 2.0))) +
                (scaleY * ((rotW * rotZ * -2.0) - (rotY * rotX * -2.0))) +
                (scaleZ * ((rotZ * rotX * 2.0) - (rotW * rotY * -2.0)));
            result.y = tMatrix.position.y + scaleY +
                (scaleX * ((rotX * rotY * 2.0) - (rotW * rotZ * -2.0))) +
                (scaleY * ((rotZ * rotZ * -2.0) - (rotX * rotX * 2.0))) +
                (scaleZ * ((rotW * rotX * -2.0) - (rotZ * rotY * -2.0)));
            result.z = tMatrix.position.z + scaleZ +
                (scaleX * ((rotW * rotY * -2.0) - (rotX * rotZ * -2.0))) +
                (scaleY * ((rotY * rotZ * 2.0) - (rotW * rotX * -2.0))) +
                (scaleZ * ((rotX * rotX * -2.0) - (rotY * rotY * 2.0)));

            transformIndex = m_Memory->Read<int>(matrix_indices + sizeof(int) * transformIndex);
        }

        return result;
    }

    std::vector<Bone> ReadBones(uintptr_t address)
    {
        std::vector<Bone> bones;

        std::vector<uintptr_t> hitboxes = Memory::ReadArray<uintptr_t>(m_ProcessHandle, address);

        for (size_t i = 0; i < hitboxes.size(); i++)
        {
            uintptr_t hitbox = hitboxes[i];

            int type = m_Memory->Read<int>(hitbox + 0x30);
            uintptr_t transformInternal = m_Memory->ReadChain(hitbox + 0x28, { 0x10, 0x0 });

            Vector3 pos;

            //pos = m_Memory->Read<Vector3>(m_Memory->Read<uintptr_t>(transformInternal + 0x38) + 0x90);
            pos = get_bone_position(transformInternal);

            // smth wrong
            //pos = get_position(transformInternal);
            //pos = GetPosition(transformInternal);
            //pos = Transform_getPosition(transformInternal);

            Bone b = { type, pos };
            bones.push_back(b);
        }

        return bones;
    }

    void ReadHandler(OverlayApp* overlay)
    {
        if (!m_AllowExecution)
        {
            return;
        }

        if (m_StaticBase == 0)
        {
            return;
        }

        Vector2 screenSize = { (float)overlay->Width(), (float)overlay->Height() };

        uintptr_t localPlayerAddress = m_StaticBase + m_Offsets.PlayerNetworkStatic.LocalPlayer;

        uintptr_t localPlayerBase = m_Memory->Read<uintptr_t>(localPlayerAddress);

        if (localPlayerBase == 0)
        {
            return;
        }

        uintptr_t fpManagerBase = m_Memory->Read<uintptr_t>(localPlayerBase + m_Offsets.PlayerNetwork.FPController);

        uintptr_t cameraAddress = m_Memory->Read<uintptr_t>(fpManagerBase + m_Offsets.FPController.Camera) + 0x10;
        uintptr_t viewMatrixAddress = m_Memory->Read<uintptr_t>(cameraAddress) + 0xDC;
        Matrix4x4 matrix = m_Memory->Read<Matrix4x4>(viewMatrixAddress);

        uintptr_t listAddress = m_Memory->Read<uintptr_t>(m_StaticBase + m_Offsets.PlayerNetworkStatic.InstancesList);
        std::vector<uintptr_t> players = Memory::ReadList<uintptr_t>(m_ProcessHandle, listAddress);

        PlayerNetworkState localState = GetPlayerData(localPlayerBase);

        float angle = localState.MouseLook.x;
        Vector2 playerCenter = Vector2(localState.ClientPosition.x, localState.ClientPosition.z);

        m_Radar.Clear();
        m_Radar.Update(playerCenter, angle);

        // radar shooting range example
        Vector3 world = GetShootingRangePosition();
        Vector2 target = Vector2(world.x, world.z);

        uintptr_t fpMouseLook = m_Memory->Read<uintptr_t>(fpManagerBase + m_Offsets.FPController.FPMouseLook);

        // aim stuff
        {
            uintptr_t trInternal = m_Memory->ReadChain(fpMouseLook + 0x10, { 0x30, 0x30, 0x8, 0x0 });
            Vector3 playerPos = get_bone_position(trInternal);

            float rad2deg = 180.f / 3.14159;

            Vector3 dir = world - playerPos;
            float len = sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);

            Vector2 angles;

            angles.x = asin(dir.y / len) * rad2deg;
            angles.y = atan2(dir.x, dir.z) * rad2deg;

            m_Memory->Write<float>(fpMouseLook + m_Offsets.FPMouseLook.Pitch, angles.x);
            m_Memory->Write<float>(fpMouseLook + m_Offsets.FPMouseLook.Yaw, angles.y);

            Vector2 sp;
            if (World2Screen(matrix, screenSize, world, sp))
            {
                overlay->Draw()->Circle(sp.x, sp.y, 5);
            }

            m_Radar.Add(target);
        }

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

            if (!state.isConnected) continue;

            if (state.isMine) continue;
            if (state.isFriendly) continue;

            Vector3 pos = state.ClientPosition;

            // radar stuff
            if (!state.isDown)
            {
                m_Radar.Add(Vector2(pos.x, pos.z));
            }

            if (!state.inFrustum)
            {
                continue;
            }

            /*uintptr_t netViewAddress = m_Memory->Read<uintptr_t>(address + 0x70);
            uintptr_t networkClientBase = m_Memory->Read<uintptr_t>(netViewAddress + 0x48);
            uintptr_t nicknameAddress = m_Memory->Read<uintptr_t>(networkClientBase + 0x50);*/

            //char* name = ReadUnicodeString(m_ProcessHandle, nicknameAddress);
            //wchar_t* name = ReadUnityString(m_ProcessHandle, nicknameAddress);
            //delete name;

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

                    if (state.isDown)
                    {
                        continue;
                    }

                    if (!m_DrawSkeleton)
                    {
                        continue;
                    }

                    std::vector<Bone> bones = ReadBones((uintptr_t)state.HitBoxesArray);

                    // remap bones

                    for (size_t i = 0; i < bones.size(); i++)
                    {
                        Bone b = bones[i];

                        if (World2Viewport(matrix, b.position, viewportPos))
                        {
                            screenPos = Viewport2Screen(viewportPos, screenSize);

                            bones[i].position = Vector3(screenPos.x, screenPos.y, 0);

                            /*overlay->Draw()->Circle(screenPos.x, screenPos.y, 2);
                            overlay->Draw()->Text(screenPos.x, screenPos.y - 10, L"%d: %d", i, b.index);*/
                        }
                    }

                    Vector3 head = bones[7].position;
                    Vector3 neck = bones[6].position;
                    Vector3 body = bones[5].position;
                    Vector3 torso = bones[4].position;

                    Vector3 leftLegUp = bones[0].position;
                    Vector3 leftLegDown = bones[1].position;
                    Vector3 rightLegUp = bones[2].position;
                    Vector3 rightLegDown = bones[3].position;

                    Vector3 leftArmUp = bones[8].position;
                    Vector3 leftArmDown = bones[9].position;
                    Vector3 rightArmUp = bones[10].position;
                    Vector3 rightArmDown = bones[11].position;

                    float headRadius = Vector2::Distance(Vector2(head.x, head.y), Vector2(neck.x, neck.y));

                    overlay->Draw()->Circle(head.x, head.y, headRadius);
                    overlay->Draw()->Line(head.x, head.y, neck.x, neck.y);
                    overlay->Draw()->Line(neck.x, neck.y, body.x, body.y);
                    overlay->Draw()->Line(body.x, body.y, torso.x, torso.y);

                    overlay->Draw()->Line(torso.x, torso.y, leftLegUp.x, leftLegUp.y);
                    overlay->Draw()->Line(leftLegUp.x, leftLegUp.y, leftLegDown.x, leftLegDown.y);
                    overlay->Draw()->Line(torso.x, torso.y, rightLegUp.x, rightLegUp.y);
                    overlay->Draw()->Line(rightLegUp.x, rightLegUp.y, rightLegDown.x, rightLegDown.y);

                    overlay->Draw()->Line(body.x, body.y, leftArmUp.x, leftArmUp.y);
                    overlay->Draw()->Line(leftArmUp.x, leftArmUp.y, leftArmDown.x, leftArmDown.y);
                    overlay->Draw()->Line(body.x, body.y, rightArmUp.x, rightArmUp.y);
                    overlay->Draw()->Line(rightArmUp.x, rightArmUp.y, rightArmDown.x, rightArmDown.y);
                }
            }
        }

        overlay->Draw()->SetColor(m_WhiteColor);
        m_Radar.Draw(overlay);
    }

    bool LoadFromFile(std::string& output)
    {
        //return std::filesystem::current_path().string();

        std::ifstream file;
        
        file.open(xorstr_("latest.json"));
        if (file.is_open())
        {
            output = std::string((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
            file.close();
            return true;
        }

        return false;
    }

    bool LoadViaNetwork(std::string& output)
    {
        std::string link;

#ifdef _DEBUG
        assert(false);
#else
        link = xorstr_("https://raw.githubusercontent.com/Earth-Power-Games/public/main/dubbletoke.json");
#endif
        cpr::Response r = cpr::Get(cpr::Url(link));

        if (r.error)
        {
            std::cout << r.status_code << std::endl;
            std::cout << r.error.message << std::endl;
            return false;
        }

        if (r.status_code == 200)
        {
            output = r.text;
            return true;
        }

        return false;
    }

    std::vector<std::string> Split(std::string text, std::string delimiter)
    {
        std::vector<std::string> data;

        auto start = 0U;
        auto end = text.find(delimiter);

        while (end != std::string::npos)
        {
            data.push_back(text.substr(start, end - start));
            start = end + delimiter.length();
            end = text.find(delimiter, start);
        }

        data.push_back(text.substr(start, end));

        return data;
    }

    std::string FromJson(std::string path)
    {
        auto splitted = Split(path, ".");

        nlohmann::json base = m_JsonData;

        for (size_t i = 0; i < splitted.size(); i++)
        {
            base = base[splitted[i]];
        }

        return base.get<std::string>();
    }

    int GetOffset(std::string path)
    {
        return strtol(FromJson(path).c_str(), 0, 16);
    }

    void LoadOffsets()
    {
        m_Offsets.NoRecoil.WeaponAccuracyShot = GetOffset(xorstr_("Offsets.Battlebit.NoRecoil.WeaponAccuracy:Shoot"));
        m_Offsets.NoRecoil.FPControllerAddRecoil = GetOffset(xorstr_("Offsets.Battlebit.NoRecoil.FPController:AddRecoil"));
        m_Offsets.NoRecoil.RecoilSimulatorFire = GetOffset(xorstr_("Offsets.Battlebit.NoRecoil.RecoilSimulator:Fire"));

        m_Offsets.PlayerNetworkStatic.LocalPlayer = GetOffset(xorstr_("Offsets.Battlebit.PlayerNetworkStatic.LocalPlayer"));
        m_Offsets.PlayerNetworkStatic.InstancesList = GetOffset(xorstr_("Offsets.Battlebit.PlayerNetworkStatic.InstancesList"));

        m_Offsets.PlayerNetwork.FPController = GetOffset(xorstr_("Offsets.Battlebit.PlayerNetwork.FPController"));
        m_Offsets.PlayerNetwork.THPController = 0;
        m_Offsets.PlayerNetwork.PlayerNetworkState = GetOffset(xorstr_("Offsets.Battlebit.PlayerNetwork.PlayerNetworkState"));
        m_Offsets.PlayerNetwork.NetView = 0;

        m_Offsets.FPController.Camera = GetOffset(xorstr_("Offsets.Battlebit.FPController.Camera"));
        m_Offsets.FPController.FPMouseLook = GetOffset(xorstr_("Offsets.Battlebit.FPController.FPMouseLook"));

        m_Offsets.FPMouseLook.Pitch = GetOffset(xorstr_("Offsets.Battlebit.FPMouseLook.Pitch"));;
        m_Offsets.FPMouseLook.Yaw = GetOffset(xorstr_("Offsets.Battlebit.FPMouseLook.Yaw"));;
    }

	int RunNew()
	{
        std::string str;
        
#ifdef _DEBUG
        if (!LoadFromFile(str))
        {
            return NotifyPause(xorstr_("Unable to get offsets from file"));
        }
#else
        if (!LoadViaNetwork(str))
        {
            return NotifyPause(xorstr_("Unable to get offsets"));
        }

        str = m_Cipher.Decrypt(str);
#endif
        m_JsonData = nlohmann::json::parse(str);

        if (m_JsonData[xorstr_("IsUnderMaintenance")].get<bool>())
        {
            return NotifyPause(xorstr_("This application is under maintenance"));
        }

        if (m_JsonData[xorstr_("ForceQuit")].get<bool>())
        {
            return 0;
        }

        m_AllowExecution = m_JsonData[xorstr_("AllowExecution")].get<bool>();

        LoadOffsets();

        PROCESSENTRY32 processModule;

        if (!Process::FindProcess(L"BattleBit.exe", processModule))
        {
            return NotifyPause(xorstr_("Unable to find the process!"));
        }

        m_ProcessHandle = OpenProcess(PROCESS_ALL_ACCESS, false, processModule.th32ProcessID);

        if (!Process::GetProcessModule(processModule.th32ProcessID, L"GameAssembly.dll", m_GameAssemblyModule))
        {
            return NotifyPause(xorstr_("Unable to find GameAssembly.dll"));
        }

        m_Memory = new MemoryContext(m_ProcessHandle);

        // this produces shit even with wrong offset
        //m_StaticBase = m_Memory->ReadChain((uintptr_t)m_GameAssemblyModule.modBaseAddr + 0x19178D8, { 0xB8, 0x0 });

        if (m_StaticBase == 0)
        {
            std::cout << xorstr_("Static base not found - trying to scan") << std::endl;
            
            m_StaticBase = m_Memory->FindSignatureEx(FromJson(xorstr_("Signatures.PlayerNetworkStaticBase")).c_str());

            if (m_StaticBase == 0)
            {
                std::cout << "Scan for static base not success" << std::endl;
            }
        }

#ifdef _DEBUG
        printf(xorstr_("Static base - %llx\n"), m_StaticBase);
#else
        printf(xorstr_("Player Found!\n"));
#endif
        
        m_NoRecoilInitialized = InitNoRecoil();
        if (!m_NoRecoilInitialized)
        {
            std::cout << xorstr_("No recoil hack is not allowed!") << std::endl;
        }

        m_Gradient.initialize(0, 1, m_GradientColors);

        m_Overlay = new OverlayApp(L"BattleBit");
        m_Overlay->Create();
        m_Overlay->AddCallback(ReadHandler);
        m_Overlay->AddCallback(Render);
        m_Overlay->AddCallback(Keyboard);

        m_Overlay->Run();

        return 0;
	}

    void Foo(OverlayApp* overlay)
    {
        overlay->Draw()->SetColor(D3DCOLOR_XRGB(255, 0, 0));
        //overlay->Draw()->FilledRect(0, 0, overlay->Width() * 0.5f, overlay->Height() * 0.5f);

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
