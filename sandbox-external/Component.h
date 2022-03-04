#pragma once
#include "MemoryContext.h"

class Component
{
private:
	std::string m_Name;

public:
	Component(uintptr_t address)
	{
		uintptr_t fields = address + 0x28;
		uintptr_t nameAddress = MemoryContext::Instance()->ReadChain(fields, { 0x0, 0x0, 0x48, 0x0 });
		m_Name = MemoryContext::Instance()->ReadString(nameAddress);
	}

	std::string Name()
	{
		return m_Name;
	}
};
