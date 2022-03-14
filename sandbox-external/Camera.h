#pragma once
#include "MemoryContext.h"
#include "offsets.h"
#include "Component.h"

struct Matrix4x4
{
	float v[16];
};

class Camera : public Component
{
private:
	float m_FieldOfView;
	Matrix4x4 m_ViewMatrix;

public:
	Camera(uintptr_t address) : Component(address)
	{
		m_FieldOfView = MemoryContext::Instance()->Read<float>(address + offsets::Camera_FieldOfView);
		m_ViewMatrix = MemoryContext::Instance()->Read<Matrix4x4>(address + offsets::Camera_ViewMatrix);
	}

	float FieldOfView()
	{
		return m_FieldOfView;
	}
};
