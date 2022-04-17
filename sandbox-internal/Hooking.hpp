#pragma once
#include <Windows.h>
#include <cstdint>

// https://guidedhacking.com/threads/x86-trampoline-hook-source-code-swapbuffers-hook.14414/
// https://www.youtube.com/watch?v=HLh_9qOkzy0
// https://www.youtube.com/watch?v=eOVk6-IXfhA
// http://kylehalladay.com/blog/2020/11/13/Hooking-By-Example.html

namespace Hooking
{
    void Patch(uintptr_t destination, uintptr_t source, size_t size)
    {
        DWORD currentProtection;
        VirtualProtect((LPVOID)destination, size, PAGE_EXECUTE_READWRITE, &currentProtection);
        memcpy((LPVOID)destination, (LPVOID)source, size);
        VirtualProtect((LPVOID)destination, size, currentProtection, &currentProtection);
    }

    bool Detour32(uintptr_t source, uintptr_t destination, int length)
    {
        if (length < 5) return false;

        DWORD currentProtection;
        VirtualProtect((void*)source, length, PAGE_EXECUTE_READWRITE, &currentProtection);

        // nop all bytes in case length is greater than 5
        memset((void*)source, 0x90, length);

        uintptr_t relativeAddress = destination - (source + 5);

        *(int*)source = 0xE9;
        *(int*)(source + 1) = relativeAddress;

        VirtualProtect((void*)source, length, currentProtection, &currentProtection);
        return true;
    }

    void WriteAbsoluteJump64(void* absJumpMemory, void* addrToJumpTo)
    {
        uint8_t absJumpInstructions[] =
        {
            0x49, 0xBA, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, //mov r10, addr
            0x41, 0xFF, 0xE2 //jmp r10
        };

        uint64_t addrToJumpTo64 = (uint64_t)addrToJumpTo;
        memcpy(&absJumpInstructions[2], &addrToJumpTo64, sizeof(addrToJumpTo64));
        memcpy(absJumpMemory, absJumpInstructions, sizeof(absJumpInstructions));
    }

    uintptr_t TrampolineHook(uintptr_t source, uintptr_t destination, int length)
    {
        if (length < 5) return 0;

        uintptr_t gateway = (uintptr_t)VirtualAlloc(nullptr, length, MEM_COMMIT | MEM_RESERVE, PAGE_EXECUTE_READWRITE);

        if (gateway == 0)
        {
            return 0;
        }

        memcpy((void*)gateway, (void*)source, length);

        // x32
        //uintptr_t relativeAddress = source - gateway - 5;
        //*(int*)(gateway + length) = 0xE9;
        //*(int*)(gateway + length + 1) = relativeAddress;

        // x64
        WriteAbsoluteJump64((void*)(gateway + length), (void*)(source + 5));

        Detour32(source, destination, length);

        return gateway;
    }
}