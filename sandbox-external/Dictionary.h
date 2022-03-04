#pragma once
#include "MemoryContext.h"

template<typename TKey, typename TValue>
class Dictionary
{
	struct Entry
	{
		int hashCode;
		int next;
		TKey key;
		TValue value;
	};


public:
	std::vector<Entry> m_Items;
	Dictionary<TKey, TValue>(uintptr_t address)
	{
		int count = MemoryContext::Instance()->Read<int>(address + 0x40);

		int freeCount = MemoryContext::Instance()->Read<int>(address + 0x4C);

		int size = count - freeCount;

		uintptr_t entriesAddress = MemoryContext::Instance()->ReadPointer(address + 0x18);

		for (size_t i = 0; i < size; i++)
		{
			Entry entry = MemoryContext::Instance()->Read<Entry>(entriesAddress + 0x20 + i * sizeof(Entry));
			m_Items.push_back(entry);
		}
	}
};
