#pragma once
#include "MemoryContext.h"
#include "Component.h"
#include "Vector3.h"

class Transform : public Component
{
    int m_ChildCount;

public:
	Transform(uintptr_t address) : Component(address)
	{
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

    Vector3 GetPosition()
    {
        return GetPosition(m_Address);
    }

    static Vector3 GetPosition(uintptr_t transformInternal);
};
