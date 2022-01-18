#pragma once
#include <Windows.h>
#include "Memory.h"

class MemoryContext
{
	HANDLE m_ProcessHandle;

public:
	MemoryContext(HANDLE processHandle)
	{
		m_ProcessHandle = processHandle;
	}

	template <typename T>
	void Write(const uintptr_t address, const T value)
	{
		Memory::Write<T>(m_ProcessHandle, value);
	}

	template <typename T>
	T Read(const uintptr_t address)
	{
		return Memory::Read<T>(m_ProcessHandle, address);
	}

	uintptr_t ReadChain(const uintptr_t base, const std::vector<unsigned int> offsets)
	{
		return Memory::ReadChainEx(m_ProcessHandle, base, offsets);
	}

	uintptr_t PatternScanEx(const char* pattern, const char* mask, const uintptr_t begin, const uintptr_t end)
	{
		return (uintptr_t)Memory::PatternScanEx(m_ProcessHandle, pattern, mask, (char*)begin, (char*)end);
	}

	uintptr_t FindSignatureEx(const char* signature, const uintptr_t begin, const uintptr_t end)
	{
		std::vector<char> pattern;
		std::vector<char> mask;
		Memory::ParsePattern(signature, pattern, mask);
		return PatternScanEx(pattern.data(), mask.data(), begin, end);
	}

	uintptr_t FindSignatureEx(const char* signature)
	{
		std::vector<char> pattern;
		std::vector<char> mask;
		Memory::ParsePattern(signature, pattern, mask);
		return PatternScanEx(pattern.data(), mask.data(), 0x0, 0x7fffffffffff);
	}

	void PatchEx(const uintptr_t destination, const BYTE* source, const size_t size)
	{
		Memory::PatchEx(m_ProcessHandle, (BYTE*)destination, source, size);
	}

	void NopEx(const uintptr_t destination, const size_t size)
	{
		Memory::NopEx(m_ProcessHandle, (BYTE*)destination, size);
	}
};
