#pragma once
#include <cstdint>

namespace offsets
{
    constexpr ptrdiff_t Object_InstanceId = 0x8;

    constexpr ptrdiff_t Component_GameObject = 0x30;

    constexpr ptrdiff_t Transform_ChildCount = 0x80;

    constexpr ptrdiff_t GameObject_ComponentList = 0x30;
    constexpr ptrdiff_t GameObject_ComponentCount = 0x40;
    constexpr ptrdiff_t GameObject_Layer = 0x50;
    constexpr ptrdiff_t GameObject_Tag = 0x54;
    constexpr ptrdiff_t GameObject_Name = 0x60;

    constexpr ptrdiff_t Camera_WorldToCameraMatrix = 0x5C;
    constexpr ptrdiff_t Camera_ProjectionMatrix = 0x9C;
    constexpr ptrdiff_t Camera_ViewMatrix = 0xDC;
    constexpr ptrdiff_t Camera_FieldOfView = 0x15C;
}

namespace sandbox
{
    constexpr ptrdiff_t ListActiveGameObjects = 0x18;
    constexpr ptrdiff_t StringValue = 0x40;
    constexpr ptrdiff_t Camera = 0x60;
    constexpr ptrdiff_t IntArray = 0x50;
    constexpr ptrdiff_t FloatList = 0x58;
    constexpr ptrdiff_t Dict = 0x70;
    constexpr ptrdiff_t Dict_2 = 0x78;
}
