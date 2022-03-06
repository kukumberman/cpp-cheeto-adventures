#pragma once
#include "MemoryContext.h"

template<typename T>
class List
{
private:
	int m_Size;
	std::vector<T> m_Items;

public:
	List<T>(uintptr_t address)
	{
		uintptr_t arrayAddress = MemoryContext::Instance()->ReadPointer(address + 0x10);
		m_Size = MemoryContext::Instance()->ReadPointer(address + 0x18);

		for (size_t i = 0; i < m_Size; i++)
		{
			T item = MemoryContext::Instance()->Read<T>(arrayAddress + 0x20 + sizeof(T) * i);
			m_Items.push_back(item);
		}
	}

	T At(int index)
	{
		return m_Items[index];
	}

	int Size()
	{
		return m_Size;
	}
};
