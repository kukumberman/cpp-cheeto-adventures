#pragma once
#include "common.h"

class MemoryContext
{
private:
	HANDLE m_Handle;

	static MemoryContext* s_Instance;

public:
	MemoryContext(HANDLE handle) : m_Handle(handle)
	{

	}

	static void Create(MemoryContext* instance)
	{
		s_Instance = instance;
	}

	static MemoryContext* Instance()
	{
		assert(s_Instance != nullptr && "MemoryContext is undefined");

		return s_Instance;
	}

	template<typename T>
	void Write(uintptr_t address, T value)
	{
		bool success = WriteProcessMemory(m_Handle, (LPVOID)address, &value, sizeof(T), nullptr);
		assert(success && "WriteMemory failed");
	}

	template<typename T>
	T Read(uintptr_t address)
	{
		T buffer;
		bool success = ReadProcessMemory(m_Handle, (LPCVOID)address, &buffer, sizeof(T), nullptr);
		assert(success && "ReadMemory failed");
		return buffer;
	}

	void ReadBytes(uintptr_t address, void* buffer, int size)
	{
		ReadProcessMemory(m_Handle, (LPCVOID)address, buffer, size, nullptr);
	}

	uintptr_t ReadPointer(uintptr_t address)
	{
		return Read<uintptr_t>(address);
	}

	uintptr_t ReadChain(uintptr_t baseAddress, std::vector<uintptr_t> offsets)
	{
		uintptr_t address = baseAddress;

		for (size_t i = 0, length = offsets.size(); i < length; i++)
		{
			uintptr_t temp = Read<uintptr_t>(address);

			if (temp == 0)
			{
				return 0;
			}

			address = temp + offsets[i];
		}

		return address;
	}

	std::string ReadString(uintptr_t address)
	{
		char buffer[64] = { '\0' };
		ReadBytes(address, buffer, 64);
		std::string str(buffer);
		return str;
	}

	std::string ReadUnicodeString(uintptr_t address)
	{
		int size = Read<int>(address + 0x10);
		char16_t buffer[64] = { '\0' };
		ReadBytes(address + 0x14, buffer, size * 2);
		std::string str = std::wstring_convert<std::codecvt_utf8_utf16<char16_t>, char16_t>().to_bytes(buffer);
		return str;
	}
};
