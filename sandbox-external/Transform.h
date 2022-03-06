#pragma once
#include "MemoryContext.h"
#include "GameObject.h"

class Transform
{
	uintptr_t m_Address;
    int m_ChildCount;

public:
	Transform(uintptr_t address)
	{
		m_Address = address;

        m_ChildCount = MemoryContext::Instance()->Read<int>(m_Address + offsets::Transform_ChildCount);
	}

	uintptr_t GetChild(int index)
	{
        // @Yf04zKTh12Te
        // https://www.unknowncheats.me/forum/escape-from-tarkov/226519-escape-tarkov-reversal-structs-offsets-227.html

        if (index >= 0 && index < m_ChildCount)
        {
            uintptr_t hierarchy = MemoryContext::Instance()->ReadPointer(m_Address + 0x38);
            uintptr_t list = MemoryContext::Instance()->ReadPointer(hierarchy + 0x30);
            uintptr_t child = MemoryContext::Instance()->ReadPointer(list + (index + 1) * sizeof(uintptr_t));
            return child;
        }
        else
        {
            assert(false && "Transform child out of bounds");
            return 0;
        }
	}

    int ChildCount()
    {
        return m_ChildCount;
    }

    GameObject GameObject()
    {
        // each component has gameObject
        return MemoryContext::Instance()->ReadPointer(m_Address + offsets::Component_GameObject);
    }
};
