#pragma once
#include <cstdint>
#include "Vector2.h"

struct Vector3
{
    float x, y, z;

    Vector3()
    {
        x = 0;
        y = 0;
        z = 0;
    }

    Vector3(float x, float y, float z)
    {
        this->x = x;
        this->y = y;
        this->z = z;
    }

    Vector3 operator -(Vector3 other)
    {
        return { this->x - other.x, this->y - other.y, this->z - other.z };
    }
};

struct Vector4
{
    float x, y, z, w;
};

struct Vector2Int
{
    int x, y;
};

struct Matrix4x4
{
    float v[16];
};

bool World2Viewport(const float matrix[16], const Vector3 worldPos, Vector2& viewportPos)
{
    float w = matrix[3] * worldPos.x + matrix[7] * worldPos.y + matrix[11] * worldPos.z + matrix[15];

    if (w < 0.1f)
    {
        return false;
    }

    Vector3 clipCoords;
    clipCoords.x = matrix[0] * worldPos.x + matrix[4] * worldPos.y + matrix[8] * worldPos.z + matrix[12];
    clipCoords.y = matrix[1] * worldPos.x + matrix[5] * worldPos.y + matrix[9] * worldPos.z + matrix[13];
    clipCoords.z = matrix[2] * worldPos.x + matrix[6] * worldPos.y + matrix[10] * worldPos.z + matrix[14];

    // w2s original calculation
    /*screenPos.x = (screenSize.x * 0.5f) * (1.f + clipCoords.x / w);
    screenPos.y = (screenSize.y * 0.5f) * (1.f - clipCoords.y / w);*/

    viewportPos.x = 0.5f * (1.f + clipCoords.x / w);
    viewportPos.y = 0.5f * (1.f - clipCoords.y / w);

    return true;
}

bool World2Viewport(const Matrix4x4 matrix, const Vector3 worldPos, Vector2& viewportPos)
{
    return World2Viewport(matrix.v, worldPos, viewportPos);
}

Vector2 Viewport2Screen(const Vector2 vieportPos, const Vector2 screenSize)
{
    return Vector2{ vieportPos.x * screenSize.x, vieportPos.y * screenSize.y };
}

bool World2Screen(const Matrix4x4 matrix, const Vector2 screenSize, const Vector3 worldPos, Vector2& screenPos)
{
    Vector2 viewportPos;
    bool value = World2Viewport(matrix, worldPos, viewportPos);
    screenPos.x = viewportPos.x * screenSize.x;
    screenPos.y = viewportPos.y * screenSize.y;
    return value;
}

//Convert char* to wchar_t*
wchar_t* TO_WCHAR_T(char* string)
{
    size_t len = strlen(string) + 1;
    wchar_t* wc_string = new wchar_t[len];
    size_t numCharsRead;
    mbstowcs_s(&numCharsRead, wc_string, len, string, _TRUNCATE);
    return wc_string;
}

//Convert wchar_t* to char*
char* TO_CHAR(wchar_t* string)
{
    size_t len = wcslen(string) + 1;
    char* c_string = new char[len];
    size_t numCharsRead;
    wcstombs_s(&numCharsRead, c_string, len, string, _TRUNCATE);
    return c_string;
}

// Created with ReClass.NET 1.2 by KN4CK3R

class PlayerNetworkStatic
{
public:
    float MaxHP; //0x0000
    float ReviveHP; //0x0004
    class PlayerNetwork* LocalPlayer; //0x0008
    void* InstancesPreArray; //0x0010
    void* InstancesList; //0x0018
    void* LinearSortedPlayers; //0x0020
    int32_t NumberOfPlayers; //0x0028
    char pad_002C[4]; //0x002C
    void* vaultTimes; //0x0030
}; //Size: 0x0038

class PlayerNetwork
{
public:
    char pad_0000[28]; //0x0000
    bool IsMine; //0x001C
    char pad_001D[3]; //0x001D
    class FPController* FPManager; //0x0020
    class THPController* TPManager; //0x0028
    class PlayerNetworkState* State; //0x0030
}; //Size: 0x0038

class FPController
{
public:
    char pad_0000[64]; //0x0000
    class Camera* MainCamera; //0x0040
    class FPMouseLook* MouseLook; //0x0048
}; //Size: 0x0050

class THPController
{
public:
    char pad_0000[8]; //0x0000
}; //Size: 0x0008

class Camera
{
public:
    char pad_0000[16]; //0x0000
    void* m_CachedPtr; //0x0010
}; //Size: 0x0018

class FPMouseLook
{
public:
    char pad_0000[88]; //0x0000
    float Pitch; //0x0058
    char pad_005C[4]; //0x005C
    float Yaw; //0x0060
    char pad_0064[4]; //0x0064
}; //Size: 0x0068

class PlayerNetworkState
{
public:
    char pad_0000[16]; //0x0000
    bool isConnected; //0x0010
    bool isMine; //0x0011
    char pad_0012[2]; //0x0012
    float Health; //0x0014
    char pad_0018[80]; //0x0018
    bool isThrowing; //0x0068
    bool isBleeding; //0x0069
    bool isAlive; //0x006A
    bool isUp; //0x006B
    bool isDown; //0x006C
    bool isDead; //0x006D
    bool needsHealing; //0x006E
    char pad_006F[1]; //0x006F
    float DistanceToLocalPlayer; //0x0070
    bool inFrustum; //0x0074
    char pad_0075[35]; //0x0075
    bool isFriendly; //0x0098
    char pad_0099[39]; //0x0099
    void* BonePositions; //0x00C0
    void* HitBoxesArray; //0x00C8
    char pad_00D0[16]; //0x00D0
    Vector3 ServerPosition; //0x00E0
    Vector3 ClientPosition; //0x00EC
    Vector3 HeadPosition; //0x00F8
    Vector2 MouseLook; //0x0104
    char pad_010C[20]; //0x010C
    void* Primary; //0x0120
    void* Secondary; //0x0128
    void* FirstAid; //0x0130
    void* ToolA; //0x0138
    void* ToolB; //0x0140
    void* Throwable; //0x0148
}; //Size: 0x0150

#define STR_MERGE_IMPL(a, b) a##b
#define STR_MERGE(a, b) STR_MERGE_IMPL(a, b)
#define MAKE_PAD(size) STR_MERGE(_pad, __COUNTER__)[size]
#define DEFINE_MEMBER_N(type, name, offset) struct {unsigned char MAKE_PAD(offset); type name;}

class PlayerNetworkStateAuto
{
public:
    union
    {
        DEFINE_MEMBER_N(bool, isMine, 0x11);
        DEFINE_MEMBER_N(bool, isDown, 0x6C);
        DEFINE_MEMBER_N(float, DistanceToLocalPlayer, 0x70);
        DEFINE_MEMBER_N(bool, isFriendly, 0x98);
        DEFINE_MEMBER_N(uintptr_t, HitBoxesArray, 0xC8);
        DEFINE_MEMBER_N(Vector3, ClientPosition, 0xEC);
        DEFINE_MEMBER_N(Vector2, MouseLook, 0x104);
    };
};
