#include "common.h"
#include <iostream>
#include "utils.h"
#include "MemoryContext.h"
#include "GameObject.h"
#include "Component.h"
#include "Camera.h"
#include "Array.h"
#include "List.h"
#include "Dictionary.h"
#include "Vector3.h"

MemoryContext* MemoryContext::s_Instance = nullptr;

uintptr_t GetSandboxInstance()
{
    return 0;
}

int main()
{
    const wchar_t* processName = L"...";

    PROCESSENTRY32 process;
    if (!FindProcess(processName, process))
    {
        std::cout << "process not found" << std::endl;
        exit(1);
    }

    HANDLE handle = OpenProcess(PROCESS_ALL_ACCESS, 0, process.th32ProcessID);
    MemoryContext memory = MemoryContext(handle);

    MemoryContext::Create(&memory);

    uintptr_t sandboxInstanceBase = GetSandboxInstance();

    MemoryContext::Instance()->Write<int>(sandboxInstanceBase + 0xB0, 500);

    uintptr_t sandboxInternal = MemoryContext::Instance()->ReadPointer(sandboxInstanceBase + 0x10);
    std::cout << std::hex << sandboxInternal << std::dec << std::endl;
    
    uintptr_t gameobject = MemoryContext::Instance()->ReadPointer(sandboxInternal + 0x30);

    GameObject go(gameobject);
    std::cout << go.Name() << std::endl;

    int componentCount = MemoryContext::Instance()->Read<int>(gameobject + offsets::GameObject_ComponentCount);
    std::cout << componentCount << std::endl;

    uintptr_t componentList = MemoryContext::Instance()->ReadPointer(gameobject + offsets::GameObject_ComponentList);

    for (size_t i = 0; i < componentCount; i++)
    {
        uintptr_t componentAddress = componentList + 0x8 + i * 0x10;
        componentAddress = MemoryContext::Instance()->ReadPointer(componentAddress);
        Component component = Component(componentAddress);

        std::cout << component.Name() << std::endl;
    }

    // sandbox fields

    auto strAddr = MemoryContext::Instance()->Read<uintptr_t>(sandboxInstanceBase + 0x38);
    std::cout << MemoryContext::Instance()->ReadUnicodeString(strAddr) << std::endl;

    auto cameraField = MemoryContext::Instance()->ReadPointer(sandboxInstanceBase + 0x58);
    auto cameraInternal = MemoryContext::Instance()->ReadPointer(cameraField + 0x10);
    Camera camera(cameraInternal);

    std::cout << camera.FieldOfView() << std::endl;

    Array<int> array(MemoryContext::Instance()->ReadPointer(sandboxInstanceBase + 0x48));

    List<float> list(MemoryContext::Instance()->ReadPointer(sandboxInstanceBase + 0x50));

    Dictionary<int, uintptr_t> dict1(MemoryContext::Instance()->ReadPointer(sandboxInstanceBase + 0x68));

    Dictionary<Vector3, float> dict2(MemoryContext::Instance()->ReadPointer(sandboxInstanceBase + 0x70));
}
