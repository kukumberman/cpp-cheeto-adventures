#pragma once
#include "MemoryContext.h"

template<typename T>
class Array
{
private:
	int m_Size;
	std::vector<T> m_Items;

public:
	Array<T>(uintptr_t address)
	{
		m_Size = MemoryContext::Instance()->Read<int>(address + 0x18);

		for (size_t i = 0; i < m_Size; i++)
		{
			T item = MemoryContext::Instance()->Read<T>(address + 0x20 + sizeof(T) * i);
			m_Items.push_back(item);
		}
	}

	int Size()
	{
		return m_Size;
	}
};
