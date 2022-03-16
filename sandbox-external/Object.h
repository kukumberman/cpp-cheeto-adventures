#pragma once
#include "MemoryContext.h"
#include "offsets.h"

class Object
{
protected:
    uintptr_t m_Address;
    int m_InstanceID;

public:
    Object()
    {
        m_Address = 0;
    }

    Object(uintptr_t address)
    {
        m_Address = address;

        // each object has instanceId
        m_InstanceID = MemoryContext::Instance()->Read<int>(address + offsets::Object_InstanceId);

        /*auto O_OBJECT_SCRIPTING_OBJECT = 0x28;
        auto O_MONO_CLASS_NAME = 0x48;
        auto O_MONO_CLASS_NAMESPACE = 0x50;

        auto m_scripting_object_address = MemoryContext::Instance()->ReadPointer(address + O_OBJECT_SCRIPTING_OBJECT);
        if (m_scripting_object_address == 0)
        {
            // idk why but sphere transform produces nullpeter
            return;
        }
        auto m_ScriptingClass = MemoryContext::Instance()->ReadChain(m_scripting_object_address, { 0x0, 0x0 });
        auto m_ScriptingClassName = MemoryContext::Instance()->ReadString(MemoryContext::Instance()->ReadPointer(m_ScriptingClass + O_MONO_CLASS_NAME));
        auto m_ScriptingClassNamespace = MemoryContext::Instance()->ReadString(MemoryContext::Instance()->ReadPointer(m_ScriptingClass + O_MONO_CLASS_NAMESPACE));*/
    }

    uintptr_t Address()
    {
        return m_Address;
    }

    operator bool()
    {
        return m_Address > 0;
    }

    virtual std::string ToString()
    {
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "%llx %d", m_Address, m_InstanceID);
        return std::string(buffer);
    }
};
