#include "pch.h"
#include <Windows.h>
#include <cstdint>
#include <vector>
#include <string>
#include "Hooking.hpp"
#include "Memory.h"
#include "List.h"

#pragma region SandboxTags

typedef uintptr_t(*_GetTagManager)();
typedef uintptr_t(__fastcall* _GetManagerPtrFromContext)(int index);
typedef uintptr_t* (__fastcall* _TagManager_TagToString)(uintptr_t tagManager, uint32_t index);
typedef uintptr_t* (__fastcall* _TagManager_LayerToString)(uintptr_t tagManager, uint32_t index);

// scene.handle
typedef uintptr_t* (__fastcall* _Scene_CUSTOM_GetRootCountInternal)(int handle); //97bef0
typedef uintptr_t* (__fastcall* _SceneManager_CUSTOM_GetActiveScene_Injected)(uintptr_t* pScene);// 97b7c0
typedef uintptr_t* (__fastcall* _SceneManagerBindings_GetActiveScene)();// 873f70

_GetTagManager GetTagManager;
_GetManagerPtrFromContext GetManagerPtrFromContext;
_TagManager_TagToString TagManager_TagToString;
_TagManager_LayerToString TagManager_LayerToString;

_Scene_CUSTOM_GetRootCountInternal Scene_CUSTOM_GetRootCountInternal;
_SceneManager_CUSTOM_GetActiveScene_Injected SceneManager_CUSTOM_GetActiveScene_Injected;
_SceneManagerBindings_GetActiveScene SceneManagerBindings_GetActiveScene;

char* GetTag(int index)
{
    return (char*)((uintptr_t)TagManager_TagToString(GetTagManager(), index) + 8);
}

char* GetLayer(int index)
{
    char* v3 = (char*)TagManager_LayerToString(GetTagManager(), index);
    char* v4 = *(char**)v3;
    if (!*(uintptr_t*)v3)
        v4 = v3 + 8;

    return v4;
}

void Sandbox()
{
    uintptr_t unityPlayerModule = (uintptr_t)GetModuleHandle(L"UnityPlayer.dll");

    GetTagManager = (_GetTagManager)(unityPlayerModule + 0x59a1d0);
    GetManagerPtrFromContext = (_GetManagerPtrFromContext)(unityPlayerModule + 0x5964a0);
    TagManager_TagToString = (_TagManager_TagToString)(unityPlayerModule + 0x59bdd0);
    TagManager_LayerToString = (_TagManager_LayerToString)(unityPlayerModule + 0x59a360);

    Scene_CUSTOM_GetRootCountInternal = (_Scene_CUSTOM_GetRootCountInternal)(unityPlayerModule + 0x97bef0);
    SceneManager_CUSTOM_GetActiveScene_Injected = (_SceneManager_CUSTOM_GetActiveScene_Injected)(unityPlayerModule + 0x97b7c0);
    SceneManagerBindings_GetActiveScene = (_SceneManagerBindings_GetActiveScene)(unityPlayerModule + 0x873f70);

    auto tagManager = (uintptr_t)GetTagManager();
    auto tagMan = (uintptr_t)GetManagerPtrFromContext(2);

    uintptr_t* scene = SceneManagerBindings_GetActiveScene();
    int sceneHandle = *(scene + 0x10);

    /*
    0: Untagged
    1: Respawn
    2: Finish
    3: EditorOnly
    4: -
    5: MainCamera
    6: Player
    7: GameController
    */

    std::vector<std::string> tags =
    {
        GetTag(0),
        GetTag(1),
        GetTag(2),
        GetTag(3),
        GetTag(5),
        GetTag(6),
        GetTag(7),
        GetTag(20000),
        GetTag(20001),
    };

    /*
    0: Default
    1: TransparentFX
    2: Ignore Raycast
    3: -
    4: Water
    5: UI
    6: -
    7: -
    */

    std::vector<std::string> layers =
    {
        GetLayer(0),
        GetLayer(1),
        GetLayer(2),
        GetLayer(4),
        GetLayer(5),
    };
}

#pragma endregion

#define STR_MERGE_IMPL(a, b) a##b
#define STR_MERGE(a, b) STR_MERGE_IMPL(a, b)
#define MAKE_PAD(size) STR_MERGE(_pad, __COUNTER__)[size]
#define DEFINE_MEMBER_N(type, name, offset) struct { unsigned char MAKE_PAD(offset); type name; }

struct Vector3
{
    float x, y, z;
};

struct Rect
{
    float x, y, width, height;

    std::string ToString()
    {
        char buffer[32];
        sprintf_s(buffer, sizeof(buffer), "(%.2f, %.2f, %.2f, %.2f)", x, y, width, height);
        return std::string(buffer);
    }
};

#pragma region Warmode

// public sealed class ProjectileEffectInfo : Il2CppSystem.ValueType
/*
public int projectileIndex { get; set; }
public Vector3 traceEndPoint { get; set; }
public List<BulletHitData> hits { get; set; }
*/

// public struct BulletHitData
/*
public int surfaceId;
public Vector3 position;
public Vector3 direction;
public float scale;
*/

class BulletHitData
{
public:
    union
    {
        DEFINE_MEMBER_N(int, surfaceId, 0x10);
        DEFINE_MEMBER_N(Vector3, position, 0x14);
        DEFINE_MEMBER_N(Vector3, direction, 0x20);
        DEFINE_MEMBER_N(float, scale, 0x2C);
    };
};

class ProjectileEffectInfo
{
public:
    union
    {
        DEFINE_MEMBER_N(int, projectileIndex, 0x10);
        DEFINE_MEMBER_N(Vector3, traceEndPoint, 0x14);
        DEFINE_MEMBER_N(void*, hits, 0x20);
    };
};

void ModifyList(uintptr_t address)
{
    int size = *(int*)(address + 0x18);

    printf("size: %d\n", size);

    uintptr_t arrayAddress = *(uintptr_t*)(address + 0x10);

    for (size_t i = 0; i < size; i++)
    {
        uintptr_t item = *(uintptr_t*)(arrayAddress + 0x20 + 8 * i);
        int foo = 0;



        /*int projectileIndex = *(int*)(item + 0x10);
        Vector3 traceEndPoint = *(Vector3*)(item + 0x14);
        printf("%d %s\n", projectileIndex, ToString(traceEndPoint).c_str());*/

        /*ProjectileEffectInfo* projectile = *(ProjectileEffectInfo**)itemAddress;
        printf("%d %s\n", projectile->projectileIndex, ToString(projectile->traceEndPoint).c_str());*/

    }

    void* instance = malloc(24);

    *(uintptr_t*)((uintptr_t)instance + 0x10) = address;

    free(instance);

    //List<ProjectileEffectInfo> projectiles = address;
}

// ent* localPlayer = (ent*)*(uintptr_t*)(base + 0x10f4f4)
// ent* localPlayer = *(ent**)(base + 0x10f4f4);

//__int64 __fastcall sub_1808FE7D0(__int64 a1)
//using NetClient_SendAttack = __int64(__fastcall*)(__int64 list);
typedef __int64(__fastcall* NetClient_SendAttack)(__int64 list);

NetClient_SendAttack Send_Attack;

__int64 __fastcall SendAttack(__int64 list)
{
    uintptr_t address = (uintptr_t)list;
    printf("SendAttack has been called (%llx)\n", address);

    ModifyList(address);


    return Send_Attack(list);
}

void Warmode()
{
    uintptr_t gameAssembly = (uintptr_t)GetModuleHandle(L"GameAssembly.dll");

    printf("gameAssembly: %llx\n", gameAssembly);

    /*Send_Attack = (NetClient_SendAttack)(gameAssembly + 0x8FE7D0);

    uintptr_t source = gameAssembly + 0xC18B1A;
    uintptr_t destination = (uintptr_t)SendAttack;

    if (Hooking::Detour32(source, destination, 5))
    {
        printf("hooked\n");
    }*/

    uintptr_t source = gameAssembly + 0x8FE7D0;
    uintptr_t destination = (uintptr_t)SendAttack;

    uintptr_t hooked = Hooking::TrampolineHook(source, destination, 5);
    Send_Attack = (NetClient_SendAttack)hooked;
}

#pragma endregion

//std::vector<std::string> Split(std::string text, std::string delimiter)
//{
//    std::vector<std::string> data;
//
//    auto start = 0U;
//    auto end = text.find(delimiter);
//
//    while (end != std::string::npos)
//    {
//        data.push_back(text.substr(start, end - start));
//        start = end + delimiter.length();
//        end = text.find(delimiter, start);
//    }
//
//    data.push_back(text.substr(start, end));
//
//    return data;
//}

void ModifySandbox(uintptr_t base)
{
    int intValue = *(int*)(base + 0xB8);
    float floatValue = *(float*)(base + 0xBC);
    printf("%d\n", intValue);
    printf("%0.3f\n", floatValue);

    // this works properly but unable to find base if signature changed (im using rect w h int float)
    /*intValue = 10;
    floatValue = 146.123;
    printf("%d\n", *(int*)(base + 0xB8));
    printf("%0.3f\n", *(float*)(base + 0xBC));*/

    Rect& rect = *(Rect*)(base + 0xA8);
    printf("%s\n", rect.ToString().c_str());
    rect.x += 10;
    rect.y += 10;

    printf("***\n");

    uintptr_t selfGameobject = *(uintptr_t*)(base + 0x28);
    uintptr_t listOfActive = *(uintptr_t*)(base + 0x18);
    uintptr_t floatListAddress = *(uintptr_t*)(base + 0x58);

    List<float> floatList = floatListAddress;
    /*float* first = floatList.At(0);
    printf("%0.2f\n", *first);
    *first = 12.23;*/

    for (size_t i = 0; i < floatList.Size(); i++)
    {
        float value = *floatList.At(i);
        *floatList.At(i) = value + 1;
    }

    printf("***\n");

    List<uintptr_t> active = listOfActive;
    for (int i = 0; i < active.Size(); i++)
    {
        printf("%d: %llx\n", i, *active.At(i));
    }

    printf("***\n");

    for (int i = 0; i < active.Size(); i++)
    {
        *active.At(i) = selfGameobject;
    }
}

void SandboxHandler()
{
    // 500.0 700.0
    // 00 00 FA 43 00 00 2F 44

    // 100 100.146
    // 64 00 00 00 C1 4A C8 42

    uintptr_t address = FindSignature("00 00 FA 43 00 00 2F 44 64 00 00 00 C1 4A C8 42");

    if (address > 0)
    {
        int offset = 0xB0;
        uintptr_t base = address - offset;
        ModifySandbox(base);
    }
}

void SignatureHandler()
{
    const char* sigGood = "00 00 FA 43 00 00 2F 44 64 00 00 00 C1 4A C8 42";
    const char* sigFake = "10 00 FB 43 00 00 2F 44 64 00 00 00 C1 4A C8 42";

    printf("%llx\n", FindSignature(sigGood));
    printf("%llx\n", FindSignature(sigFake));

    printf("***\n");

    std::vector<uintptr_t> matchesGood = FindSignatures(sigGood);
    for (int i = 0; i < matchesGood.size(); i++)
    {
        printf("%d: %llx\n", i, matchesGood.at(i));
    }
    printf("***\n");

    std::vector<uintptr_t> matchesFake = FindSignatures(sigFake);
    for (int i = 0; i < matchesFake.size(); i++)
    {
        printf("%d: %llx\n", i, matchesFake.at(i));
    }
    printf("***\n");
}

void MemoryRegions()
{
    uintptr_t start = 0x0;
    uintptr_t end = 0x7fffffffffff;

    uintptr_t current = start;

    uintptr_t size = 0;

    while (current < end)
    {
        MEMORY_BASIC_INFORMATION mbi;
        size_t vq = VirtualQuery((void*)current, &mbi, sizeof(mbi));
        if (vq == 0)
        {
            break;
        }

        printf("%d - %d - %d\n", vq, sizeof(mbi), mbi.RegionSize);

        current += mbi.RegionSize;

        if (!(mbi.State & MEM_COMMIT) || mbi.Protect & PAGE_NOACCESS || mbi.Protect & PAGE_GUARD)
        {
            continue;
        }

        size += mbi.RegionSize;
    }

    printf("*** %d\n", size);
}

void Main(HMODULE hModule)
{
    //MessageBox(0, L"text", L"caption", MB_OK);

    AllocConsole();
    FILE* f;
    freopen_s(&f, "CONOUT$", "w", stdout);

    SandboxHandler();
    
    // doesn't work properly, need to figure out whats wrong
    //SignatureHandler();

    //MemoryRegions();

    while (true)
    {
        if (GetAsyncKeyState(VK_END) & 1)
        {
            break;
        }

        Sleep(50);
    }

    //MessageBox(0, L"text", L"caption", MB_OK);

    fclose(f);
    FreeConsole();

    FreeLibraryAndExitThread(hModule, 0);
}

BOOL APIENTRY DllMain(HMODULE hModule, DWORD  ul_reason_for_call, LPVOID lpReserved)
{
    switch (ul_reason_for_call)
    {
    case DLL_PROCESS_ATTACH:
    {
        HANDLE threadHandle = CreateThread(0, 0, (LPTHREAD_START_ROUTINE)Main, hModule, 0, 0);
        if (threadHandle)
        {
            CloseHandle(threadHandle);
        }
    }
        break;
    case DLL_THREAD_ATTACH:
    case DLL_THREAD_DETACH:
    case DLL_PROCESS_DETACH:
        break;
    }
    return TRUE;
}

