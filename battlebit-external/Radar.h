#pragma once
#include <vector>
#include "Vector2.h"
#include "Overlay.h"

class Radar
{
	std::vector<Vector2> m_Points;

    float m_Radius = 100;
    float m_ZoomAmount = 1;

	float m_Angle = 0;
    Vector2 m_Center;

public:
	void Update(Vector2 center, float angle)
	{
        m_Center = center;
		m_Angle = angle;
	}

	void Clear()
	{
		m_Points.clear();
	}

    void Add(Vector2 target)
    {
        Vector2 result = Vector2::RotatePoint(target, m_Center, m_Angle);
        result.y *= -1;
        m_Points.push_back(result);
    }

	void Draw(OverlayApp* overlay)
	{
        Vector2 screenSize = { (float)overlay->Width(), (float)overlay->Height() };

        int offset = 50;

        Vector2 radarCenter;
        radarCenter.x = screenSize.x - m_Radius - offset;
        radarCenter.y = m_Radius + offset;

        overlay->Draw()->Circle(radarCenter.x, radarCenter.y, m_Radius);
        overlay->Draw()->Circle(radarCenter.x, radarCenter.y, 2);

        float radiusInPixels = m_Radius * m_ZoomAmount;

        for (size_t i = 0; i < m_Points.size(); i++)
        {
            Vector2 relative = m_Points[i];

            if (Vector2::Magnitude(relative) > radiusInPixels)
            {
                continue;
            }

            Vector2 pos = relative / m_ZoomAmount + radarCenter;
            overlay->Draw()->Circle(pos.x, pos.y, 5);
        }
	}
};
