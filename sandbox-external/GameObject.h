#pragma once
#include "MemoryContext.h"
#include "offsets.h"

extern uintptr_t g_GOM;

class GameObject
{
private:
	uintptr_t m_Address;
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
		if (address == 0)
		{
			return;
		}

		m_Address = address;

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

	uint16_t Tag()
	{
		return m_Tag;
	}

	std::string ToString()
	{
		char buffer[128];
		snprintf(buffer, sizeof(buffer), "%llx %s %d %d %d", m_Address, m_Name.c_str(), m_InstanceID, m_Tag, m_Layer);
		return std::string(buffer);
	}

	static bool FindByName(std::string name, GameObject& gameObject);

	static bool FindWithTag(uint16_t tag, GameObject& gameObject);

	static std::vector<uintptr_t> FindActiveObjects(int limit);

	static std::vector<uintptr_t> FindTaggedObjects();

	static std::vector<GameObject> FindGameObjectsWithTag(int16_t tag);

	static bool FindMainCamera(GameObject& gameObject);
};
