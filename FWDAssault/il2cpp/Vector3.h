#pragma once
class Vector3 {
public:
    float x;
    float y;
    float z;
    Vector3(float x, float y, float z) : x(x), y(y), z(z) {}
    Vector3() = default;

    bool  operator==(const Vector3& other) const
    {
        return x == other.x && y == other.y && z == other.z;
    }

    Vector3  operator+(const Vector3& other) const
    {
        return Vector3(x + other.x, y + other.y, z + other.z);
    }
    Vector3  operator-(const Vector3& other) const
    {
        return Vector3(x - other.x, y - other.y, z - other.z);
    }
    Vector3  operator/(const Vector3& other) const
    {
        return Vector3(x / other.x, y / other.y, z / other.z);
    }

    void  Normalise()
    {
        float magnitude = sqrt(x * x + y * y + z * z);
        if (magnitude > 0.f) 
        {
            x /= magnitude;
            y /= magnitude;
            z /= magnitude;
        }
    }
};