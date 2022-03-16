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
#include "Transform.h"

MemoryContext* MemoryContext::s_Instance = nullptr;

uintptr_t g_GOM = 0x17E1BD8;

const wchar_t* processName = L"...";

uintptr_t GetSandboxInstance()
{
    return 0;
}

void PrintGOM()
{
    std::vector<uintptr_t> active_two = GameObject::FindActiveObjects(20);

    printf("Active: %d\n", active_two.size());

    for (size_t i = 0; i < active_two.size(); i++)
    {
        auto a = active_two.at(i);
        auto go = GameObject(a);
        printf("%d: %s\n", i, go.ToString().c_str());
    }

    printf("\n");

    /*
    0 untagged
    1 respawn
    2 finish
    3 editor only
    5 main camera
    6 player
    7 game controller
    */

    auto tagged = GameObject::FindTaggedObjects();

    printf("All tagged: %d\n", tagged.size());

    for (size_t i = 0; i < tagged.size(); i++)
    {
        auto a = tagged.at(i);
        auto go = GameObject(a);
        printf("%d: %s\n", i, go.ToString().c_str());
    }

    printf("\n");

    std::cout << "Finding" << std::endl;

    // todo: fix if address is 0
    GameObject target = GameObject();

    target = GameObject::FindByName("[Demo Sandbox]");
    if (target)
    {
        printf("Found by name: %s \n", target.ToString().c_str());
    }

    target = GameObject::FindWithTag(7);
    if (target)
    {
        printf("Found with tag: %s \n", target.ToString().c_str());
    }

    target = GameObject::FindMainCamera();
    if (target)
    {
        printf("Found main camera: %s \n", target.ToString().c_str());
    }

    printf("\n");

    auto tag = 2;

    auto taggedWithCertain = GameObject::FindGameObjectsWithTag(tag);
    
    printf("Tagged (%d): %d\n", tag, taggedWithCertain.size());

    for (size_t i = 0; i < taggedWithCertain.size(); i++)
    {
        auto go = taggedWithCertain.at(i);
        printf("%d: %s\n", i, go.ToString().c_str());
    }

    printf("\n");
}

void PrintSandboxActiveObjects(uintptr_t instanceBase)
{
    List<uintptr_t> active_one(MemoryContext::Instance()->ReadPointer(instanceBase + sandbox::ListActiveGameObjects));

    for (size_t i = 0; i < active_one.Size(); i++)
    {
        auto a = active_one.At(i);
        if (a > 0)
        {
            auto b = MemoryContext::Instance()->ReadPointer(a + 0x10);
            auto go = GameObject(b);
            printf("%d %llx %s\n", i, a, go.ToString().c_str());
        }
    }

    printf("\n");
}

void PrintSandbox(uintptr_t instanceBase)
{
    auto strAddr = MemoryContext::Instance()->Read<uintptr_t>(instanceBase + sandbox::StringValue);
    std::cout << MemoryContext::Instance()->ReadUnicodeString(strAddr) << std::endl;

    auto cameraField = MemoryContext::Instance()->ReadPointer(instanceBase + sandbox::Camera);
    auto cameraInternal = MemoryContext::Instance()->ReadPointer(cameraField + 0x10);
    Camera camera(cameraInternal);

    std::cout << camera.FieldOfView() << std::endl;

    auto targetTransform = MemoryContext::Instance()->ReadPointer(instanceBase + 0x38);
    auto targetTransformInternal = MemoryContext::Instance()->ReadPointer(targetTransform + 0x10);
    std::cout << std::hex << targetTransformInternal << std::dec << std::endl;

    Array<int> array(MemoryContext::Instance()->ReadPointer(instanceBase + sandbox::IntArray));

    List<float> list(MemoryContext::Instance()->ReadPointer(instanceBase + sandbox::FloatList));

    Dictionary<int, uintptr_t> dict1(MemoryContext::Instance()->ReadPointer(instanceBase + sandbox::Dict));

    Dictionary<Vector3, float> dict2(MemoryContext::Instance()->ReadPointer(instanceBase + sandbox::Dict_2));
}

void PrintGameObjectComponents(uintptr_t gameobject)
{
    int componentCount = MemoryContext::Instance()->Read<int>(gameobject + offsets::GameObject_ComponentCount);

    uintptr_t componentList = MemoryContext::Instance()->ReadPointer(gameobject + offsets::GameObject_ComponentList);

    for (size_t i = 0; i < componentCount; i++)
    {
        uintptr_t componentAddress = componentList + 0x8 + i * 0x10;
        componentAddress = MemoryContext::Instance()->ReadPointer(componentAddress);
        Component component = Component(componentAddress);

        printf("%d: %s\n", i, component.ToString().c_str());
    }
}

int main()
{
    PROCESSENTRY32 process;
    if (!FindProcess(processName, process))
    {
        std::cout << "process not found" << std::endl;
        exit(1);
    }

    MODULEENTRY32 unityPlayerModule;
    if (!GetProcessModule(process.th32ProcessID, L"UnityPlayer.dll", unityPlayerModule))
    {
        std::cout << "module not found" << std::endl;
        exit(1);
    }

    HANDLE handle = OpenProcess(PROCESS_ALL_ACCESS, 0, process.th32ProcessID);
    MemoryContext memory = MemoryContext(handle);

    MemoryContext::Create(&memory);

    g_GOM = (uintptr_t)unityPlayerModule.modBaseAddr + g_GOM;
    g_GOM = MemoryContext::Instance()->ReadPointer(g_GOM);
    
    uintptr_t sandboxInstanceBase = GetSandboxInstance();

    PrintGOM();
    PrintSandboxActiveObjects(sandboxInstanceBase);

    uintptr_t sandboxInternal = MemoryContext::Instance()->ReadPointer(sandboxInstanceBase + 0x10);

    printf("%llx %llx\n", sandboxInstanceBase, sandboxInternal);
    
    uintptr_t gameobject = MemoryContext::Instance()->ReadPointer(sandboxInternal + offsets::Component_GameObject);
    
    GameObject go(gameobject);
    std::cout << go.ToString() << std::endl;

    List<uintptr_t> active_one(MemoryContext::Instance()->ReadPointer(sandboxInstanceBase + sandbox::ListActiveGameObjects));
    GameObject sphere = GameObject(MemoryContext::Instance()->ReadPointer(active_one.At(3) + 0x10));
    //GameObject sphere = GameObject::FindByName("Sphere");

    std::cout << sphere.ToString() << std::endl;

    auto sandboxTransform = Transform(go.GetComponent(0));
    auto sphereTranform = Transform(sphere.GetComponent(0));

    auto sphereAsChild = sandboxTransform.GetChild(0);

    printf("%llx\n", sphereTranform.Address());
    printf("%llx\n", sphereAsChild);

    auto pos = sphereTranform.GetPosition();
    auto tagged_obj = GameObject::FindWithTag(20001);
    //tagged_obj = GameObject::FindByName("New tag (2)"); // <- produces nullpeter (uncorrect address)
    pos = Transform(tagged_obj.GetComponent(0)).GetPosition();
    auto t = pos;

    /*auto a = sandboxTransform.GameObject();
    auto b = sphereTranform.GameObject();
    
    std::cout << a.ToString() << std::endl;
    std::cout << b.ToString() << std::endl;*/

    PrintGameObjectComponents(gameobject);
    PrintGameObjectComponents(go.Address());
    PrintGameObjectComponents(sphere.Address());
    PrintGameObjectComponents(GameObject::FindMainCamera().Address());

    //uintptr_t meshRenderer = sphere.GetComponent(2);

    return 0;

    PrintGameObjectComponents(gameobject);

    PrintSandbox(sandboxInstanceBase);

    auto sandbox = MemoryContext::Instance()->ReadPointer(go.GetComponent(1) + 0x28);

    PrintSandbox(sandbox);
}
