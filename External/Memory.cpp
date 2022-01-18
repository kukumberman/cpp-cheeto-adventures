#include "Memory.h"

uintptr_t Memory::ReadChainEx(const HANDLE hProcess, const uintptr_t base, const std::vector<unsigned int> offsets)
{
    uintptr_t address = base;

    for (unsigned int i = 0; i < offsets.size(); i++)
    {
        ReadProcessMemory(hProcess, (LPCVOID)address, &address, sizeof(address), 0);
        if (address == 0)
        {
            return 0;
        }
        address += offsets[i];
    }

    return address;
}

void Memory::PatchEx(const HANDLE hProcess, BYTE* const destination, const BYTE* source, const size_t size)
{
    DWORD currentProtection;
    VirtualProtectEx(hProcess, destination, size, PAGE_EXECUTE_READWRITE, &currentProtection);
    WriteProcessMemory(hProcess, destination, source, size, nullptr);
    VirtualProtectEx(hProcess, destination, size, currentProtection, &currentProtection);
}

void Memory::NopEx(const HANDLE hProcess, BYTE* const destination, const size_t size)
{
    BYTE* nopBytes = new BYTE[size];
    memset(nopBytes, 0x90, size);
    PatchEx(hProcess, destination, nopBytes, size);
    delete[] nopBytes;
}

void Memory::ParsePattern(const char* combo, std::vector<char>& pattern, std::vector<char>& mask)
{
    for (unsigned int i = 0; i < strlen(combo); i++)
    {
        if (combo[i] == ' ')
        {
            continue;
        }
        else if (combo[i] == '?')
        {
            pattern.push_back('0');
            mask.push_back('?');

            if ((WORD)combo[i] == '??')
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
            char byte = (char)strtol(&combo[i], 0, 16);
            pattern.push_back(byte);
            mask.push_back('x');
            i += 2;
        }
    }

    pattern.push_back('\0');
    mask.push_back('\0');
}

void Memory::ParsePattern(const char* combo, char* const pattern, char* const mask)
{
    size_t patternLen = (strlen(combo) + 1) / 3;
    
    for (unsigned int i = 0; i < strlen(combo); i++)
    {
        if (combo[i] == ' ')
        {
            continue;
        }
        else if (combo[i] == '?')
        {
            if ((WORD)combo[i] == '??')
            {
                mask[(i + 1) / 3] = '?';
                i += 2;
            }
            else
            {
                mask[(i + 1) / 3] = '?';
                i += 1;
            }
        }
        else
        {
            char byte = (char)strtol(&combo[i], 0, 16);
            pattern[(i + 1) / 3] = byte;
            mask[(i + 1) / 3] = 'x';
            i += 2;
        }
    }
    pattern[patternLen] = '\0';
    mask[patternLen] = '\0';
}

char* Memory::PatternScan(const char* pattern, const char* mask, char* const begin, const size_t size)
{
    //strlen the mask, not the pattern if you use the pattern
    //you will get short length because null terminator
    size_t patternLength = strlen(mask);

    for (unsigned int i = 0; i < size - patternLength; i++)
    {
        bool found = true;
        for (unsigned int j = 0; j < patternLength; j++)
        {
            if (mask[j] != '?' && pattern[j] != *(begin + i + j))
            {
                found = false;
                break;
            }
        }
        if (found)
        {
            return (begin + i);
        }
    }
    return nullptr;
}

char* Memory::PatternScanEx(const HANDLE hProcess, const char* pattern, const char* mask, char* const begin, const char* end)
{
    char* currentChunk = begin;
    char* match = nullptr;
    SIZE_T bytesRead = 0;

    int goodCount = 0;
    int badCount = 0;

    while (currentChunk < end)
    {
        MEMORY_BASIC_INFORMATION mbi;

        if (!VirtualQueryEx(hProcess, currentChunk, &mbi, sizeof(mbi)))
        {
            return nullptr;
        }

        if (mbi.State == MEM_COMMIT && mbi.Protect != PAGE_NOACCESS)// && mbi.Protect != PAGE_GUARD)
        {
            DWORD oldprotect;
            if (VirtualProtectEx(hProcess, mbi.BaseAddress, mbi.RegionSize, PAGE_EXECUTE_READWRITE, &oldprotect))
            {
                goodCount++;

                char* buffer = new char[mbi.RegionSize];

                ReadProcessMemory(hProcess, mbi.BaseAddress, buffer, mbi.RegionSize, &bytesRead);
                VirtualProtectEx(hProcess, mbi.BaseAddress, mbi.RegionSize, oldprotect, &oldprotect);

                char* internalAddress = Memory::PatternScan(pattern, mask, buffer, bytesRead);

                if (internalAddress != nullptr)
                {
                    //calculate from internal to external
                    uintptr_t offsetFromBuffer = internalAddress - buffer;
                    match = currentChunk + offsetFromBuffer;
                    delete[] buffer;
                    break;
                }

                delete[] buffer;
            }
            else
            {
                badCount++;
            }
        }

        //std::cout <<  goodCount << "-" << badCount << std::endl;

        currentChunk = currentChunk + mbi.RegionSize;
    }

    return match;
}

char* Memory::FindPatternEx(const HANDLE hProcess, const char* combopattern, char* const start, const char* end)
{
    // looks broken
    // https://bitbucket.org/GH-Rake/patternscan/src/master/patterscan.cpp

    size_t patternLen = ((strlen(combopattern) + 1) / 3) + 1;

    char* pattern = new char[patternLen];
    char* mask = new char[patternLen];
    Memory::ParsePattern(combopattern, pattern, mask);

    char* value = Memory::PatternScanEx(hProcess, pattern, mask, start, end);

    delete[] pattern;
    delete[] mask;

    return value;
}
