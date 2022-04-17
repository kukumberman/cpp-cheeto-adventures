#pragma once
#include <vector>
#include <Windows.h>

# define ABSOLUTE_MEMORY_START 0x0
# define ABSOLUTE_MEMORY_END 0x7fffffffffff

void ParseSignature(const char* signature, std::vector<char>* pattern, std::vector<char>* mask)
{
    for (size_t i = 0, length = strlen(signature); i < length; i++)
    {
        if (signature[i] == ' ')
        {
            continue;
        }
        else if (signature[i] == '?')
        {
            pattern->push_back('0');
            mask->push_back('?');

            if ((WORD)signature[i] == '??')
            {
                i += 2;
            }
            else
            {
                i += 1;
            }
        }
        else
        {
            char byte = (char)strtol(&signature[i], 0, 16);
            pattern->push_back(byte);
            mask->push_back('x');
            i += 2;
        }
    }

    pattern->push_back('\0');
    mask->push_back('\0');
}

int PatternScan(const char* pattern, const char* mask, uintptr_t start, size_t size)
{
    size_t length = strlen(mask);

    for (size_t i = 0; i < size - length; i++)
    {
        bool found = true;
        for (size_t j = 0; j < length; j++)
        {
            if (mask[j] != '?' && pattern[j] != *(char*)(start + i + j))
            {
                found = false;
                break;
            }
        }
        if (found)
        {
            return i;
        }
    }
    return -1;
}

uintptr_t FindSignature(const char* pattern, const char* mask, uintptr_t start, uintptr_t end)
{
    uintptr_t current = start;

    while (current < end)
    {
        MEMORY_BASIC_INFORMATION mbi;
        if (!VirtualQuery((void*)current, &mbi, sizeof(mbi)))
        {
            return 0;
        }

        current += mbi.RegionSize;

        /*if (mbi.State != MEM_COMMIT || mbi.Protect == PAGE_NOACCESS)
        {
            continue;
        }*/

        if (!(mbi.State & MEM_COMMIT) || mbi.Protect & PAGE_NOACCESS || mbi.Protect & PAGE_GUARD)
        {
            continue;
        }

        DWORD oldProtect;
        if (VirtualProtect(mbi.BaseAddress, mbi.RegionSize, PAGE_EXECUTE_READWRITE, &oldProtect))
        {
            auto offset = PatternScan(pattern, mask, (uintptr_t)mbi.BaseAddress, mbi.RegionSize);

            //printf("%llx: %d\n", current, offset);

            VirtualProtect(mbi.BaseAddress, mbi.RegionSize, oldProtect, &oldProtect);

            if (offset >= 0)
            {
                return (uintptr_t)mbi.BaseAddress + offset;
            }
        }
    }

    return 0;
}

uintptr_t FindSignature(const char* signature, uintptr_t start, uintptr_t end)
{
    std::vector<char> pattern;
    std::vector<char> mask;
    ParseSignature(signature, &pattern, &mask);
    return FindSignature(pattern.data(), mask.data(), start, end);
}

uintptr_t FindSignature(const char* signature)
{
    return FindSignature(signature, ABSOLUTE_MEMORY_START, ABSOLUTE_MEMORY_END);
}

std::vector<uintptr_t> FindSignatures(const char* pattern, const char* mask, uintptr_t start, uintptr_t end)
{
    std::vector<uintptr_t> matches;

    uintptr_t current = start;
    while (current < end)
    {
        uintptr_t address = FindSignature(pattern, mask, current, end);
        if (address > 0)
        {
            uintptr_t next = address + strlen(mask);
            printf("[+] [%llx - %llx]: %llx (-> %llx)\n", current, end, address, next);
            matches.push_back(address);
            current = next;
        }
        else
        {
            break;
        }
    }

    return matches;
}

std::vector<uintptr_t> FindSignatures(const char* signature, uintptr_t start, uintptr_t end)
{
    std::vector<char> pattern;
    std::vector<char> mask;
    ParseSignature(signature, &pattern, &mask);
    return FindSignatures(pattern.data(), mask.data(), start, end);
}

std::vector<uintptr_t> FindSignatures(const char* signature)
{
    return FindSignatures(signature, ABSOLUTE_MEMORY_START, ABSOLUTE_MEMORY_END);
}
