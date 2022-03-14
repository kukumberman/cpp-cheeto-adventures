#pragma once
#include "MemoryContext.h"
#include "Object.h"
#include "GameObject.h"

class Component : public Object
{
private:
	std::string m_Name;

public:
	Component(uintptr_t address) : Object(address)
	{
		uintptr_t fields = address + 0x28;
		uintptr_t nameAddress = MemoryContext::Instance()->ReadChain(fields, { 0x0, 0x0, 0x48, 0x0 });
		m_Name = MemoryContext::Instance()->ReadString(nameAddress);
	}

	std::string Name()
	{
		return m_Name;
	}

	std::string ToString() override
	{
		char buffer[128];
		snprintf(buffer, sizeof(buffer), "%llx %s", m_Address, m_Name.c_str());
		return std::string(buffer);
	}

	GameObject GameObject()
	{
		// each component has gameObject
		return MemoryContext::Instance()->ReadPointer(m_Address + offsets::Component_GameObject);
	}
};
