#pragma once
#include "MemoryContext.h"
#include "Object.h"

extern uintptr_t g_GOM;

class GameObject : public Object
{
private:
	std::string m_Name;
	uintptr_t m_ComponentList;
	int m_ComponentCount;
	uintptr_t m_Transform;
	int16_t m_Tag;
	int16_t m_Layer;

public:
	GameObject()
	{
		m_Address = 0;
	}

	GameObject(uintptr_t address) : Object(address)
	{
		uintptr_t nameAddress = MemoryContext::Instance()->ReadPointer(address + offsets::GameObject_Name);
		m_Name = MemoryContext::Instance()->ReadString(nameAddress);
		m_ComponentList = MemoryContext::Instance()->ReadPointer(address + offsets::GameObject_ComponentList);
		m_ComponentCount = MemoryContext::Instance()->Read<int>(address + offsets::GameObject_ComponentCount);
		m_Transform = GetComponent(0);
		
		// unsure about types
		m_Tag = MemoryContext::Instance()->Read<int16_t>(address + offsets::GameObject_Tag);
		m_Layer = MemoryContext::Instance()->Read<int16_t>(address + offsets::GameObject_Layer);
	}

	uintptr_t GetComponent(size_t index)
	{
		uintptr_t componentAddress = m_ComponentList + 0x8 + index * 0x10;

		return MemoryContext::Instance()->ReadPointer(componentAddress);
	}

	int ComponentCount()
	{
		return m_ComponentCount;
	}

	uintptr_t Transform()
	{
		return m_Transform;
	}

	std::string Name()
	{
		return m_Name;
	}

	uint16_t Tag()
	{
		return m_Tag;
	}

	std::string ToString() override
	{
		char buffer[128];
		snprintf(buffer, sizeof(buffer), "%llx %s %d %d %d", m_Address, m_Name.c_str(), m_InstanceID, m_Tag, m_Layer);
		return std::string(buffer);
	}

	static GameObject FindByName(std::string name);

	static GameObject FindWithTag(uint16_t tag);

	static std::vector<uintptr_t> FindActiveObjects(int limit);

	static std::vector<uintptr_t> FindTaggedObjects();

	static std::vector<GameObject> FindGameObjectsWithTag(int16_t tag);

	static GameObject FindMainCamera();
};
