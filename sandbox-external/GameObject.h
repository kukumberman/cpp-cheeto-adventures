#pragma once
#include "MemoryContext.h"
#include "offsets.h"

class GameObject
{
private:
	std::string m_Name;
	uintptr_t m_ComponentList;
	uintptr_t m_ComponentCount;
	uintptr_t m_Transform;
	int m_InstanceID;
	int16_t m_Tag;
	int16_t m_Layer;

public:
	GameObject(uintptr_t address)
	{
		uintptr_t nameAddress = MemoryContext::Instance()->ReadPointer(address + offsets::GameObject_Name);
		m_Name = MemoryContext::Instance()->ReadString(nameAddress);
		m_ComponentList = MemoryContext::Instance()->ReadPointer(address + offsets::GameObject_ComponentList);
		m_ComponentCount = MemoryContext::Instance()->ReadPointer(address + offsets::GameObject_ComponentCount);
		m_Transform = GetComponent(0);
		
		// unsure about types
		m_Tag = MemoryContext::Instance()->Read<int16_t>(address + offsets::GameObject_Tag);
		m_Layer = MemoryContext::Instance()->Read<int16_t>(address + offsets::GameObject_Layer);

		// each object has instanceId
		m_InstanceID = MemoryContext::Instance()->Read<int>(address + offsets::Object_InstanceId);
	}

	uintptr_t GetComponent(size_t index)
	{
		uintptr_t componentAddress = m_ComponentList + 0x8 + index * 0x10;

		return MemoryContext::Instance()->ReadPointer(componentAddress);
	}

	uintptr_t Transform()
	{
		return m_Transform;
	}

	std::string Name()
	{
		return m_Name;
	}
};
