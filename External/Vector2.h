#pragma once
#include <cmath>

struct Vector2
{
    float x, y;

    Vector2()
    {
        x = 0;
        y = 0;
    }

    Vector2(float x, float y)
    {
        this->x = x;
        this->y = y;
    }

    Vector2 operator *(float other)
    {
        return { this->x * other, this->y * other };
    }

    Vector2 operator /(float other)
    {
        return { this->x / other, this->y / other };
    }

    Vector2 operator +(Vector2 other)
    {
        return { this->x + other.x, this->y + other.y };
    }

    Vector2 operator -(Vector2 other)
    {
        return { this->x - other.x, this->y - other.y };
    }

    Vector2 operator +=(Vector2 other)
    {
        return { this->x + other.x, this->y + other.y };
    }

    Vector2 operator -=(Vector2 other)
    {
        return { this->x - other.x, this->y - other.y };
    }

    static float Magnitude(Vector2 vector)
    {
        return sqrt(vector.x * vector.x + vector.y * vector.y);
    }

    static float Distance(Vector2 a, Vector2 b)
    {
        return Magnitude(a - b);
    }

    static Vector2 Normalize(Vector2 vector)
    {
        float length = Magnitude(vector);
        return
        {
            vector.x / length,
            vector.y / length
        };
    }

    static Vector2 Scale(Vector2 a, Vector2 b)
    {
        return { a.x * b.x, a.y * b.y };
    }

    static Vector2 RotatePoint(Vector2 point, Vector2 center, float angle)
    {
        angle *= 3.14159 / 180;
        float cosTheta = cos(angle);
        float sinTheta = sin(angle);
        Vector2 dir = point - center;

        Vector2 result;
        result.x = cosTheta * dir.x - sinTheta * dir.y;
        result.y = sinTheta * dir.x + cosTheta * dir.y;

        result += center;

        return result;
    }
};
