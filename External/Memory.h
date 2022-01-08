#pragma once
#include <Windows.h>
#include <vector>

// https://guidedhacking.com/threads/external-signature-scanning-address-outside-of-module.11087/

namespace Memory
{
	template <typename T>
	void Write(const HANDLE hProcess, const uintptr_t address, const T value)
	{
		WriteProcessMemory(hProcess, (LPCVOID)address, &value, sizeof(T), 0);
	}

	template<typename T>
	T Read(const HANDLE hProcess, const uintptr_t address)
	{
		T buffer;
		ReadProcessMemory(hProcess, (LPCVOID)address, &buffer, sizeof(T), 0);
		return buffer;
	}

	template<typename T>
	std::vector<T> ReadList(const HANDLE hProcess, const uintptr_t address)
	{
		std::vector<T> items;

		int count = Read<int>(hProcess, address + 0x18);

		uintptr_t base = Read<uintptr_t>(hProcess, address + 0x10) + 0x20;

		int size = sizeof(T);

		for (size_t i = 0; i < count; i++)
		{
			T item = Read<T>(hProcess, base + i * size);
			items.push_back(item);
		}

		return items;
	}

	template<typename T>
	std::vector<T> ReadArray(const HANDLE hProcess, const uintptr_t address)
	{
		std::vector<T> items;

		int count = Read<int>(hProcess, address + 0x18);

		uintptr_t base = address + 0x20;

		int size = sizeof(T);

		for (size_t i = 0; i < count; i++)
		{
			T item = Read<T>(hProcess, base + i * size);
			items.push_back(item);
		}

		return items;
	}

	uintptr_t ReadChainEx(const HANDLE hProcess, const uintptr_t base, const std::vector<unsigned int> offsets);
	void PatchEx(const HANDLE hProcess, BYTE* const destination, const BYTE* source, const size_t size);
	void NopEx(const HANDLE hProcess, BYTE* const destination, const size_t size);
	
	void ParsePattern(const char* combo, std::vector<char>& pattern, std::vector<char>& mask);

	void ParsePattern(const char* combo, char* const pattern, char* const mask);
	char* PatternScan(const char* pattern, const char* mask, char* const begin, const size_t size);
	char* PatternScanEx(const HANDLE hProcess, const char* pattern, const char* mask, char* const begin, const char* end);
	char* FindPatternEx(const HANDLE hProcess, const char* combopattern, char* const start, const char* end);
}
