// NamcoWorksApi::Math::Ray
#pragma once
#include "NamcoWorksApi/Math/Vector2.h"
#include "NamcoWorksApi/Math/Vector3.h"

namespace NamcoWorksApi { namespace Math {

class Matrix;

class Ray
{
public:
    Vector3 m_Origin;       // 0x0
    Vector3 m_Direction;    // 0xc

    Ray();
    Ray(const Vector3 &origin, const Vector3 &direction);
    Ray(const Ray &other);

    void Transform(const Matrix &matrix);
    Ray &operator=(const Ray &other);
};

class Plane
{
public:
    Vector3 m_Normal;       // 0x0
    float m_fDistance;      // 0xc

    float Distance(const Vector3 &point) const;
    void Normalize();
};

class Cubic
{
public:
    float a, b, c, d;       // a + b t + c t^2 + d t^3

    float eval(float t);
    float tangent(float t);
};

// Two 16-bit fixed-point values with 10 bits of fraction
class Vector2x
{
public:
    short x, y;

    Vector2x() : x(0), y(0) {}
    Vector2x(const Vector2x &other) : x(other.x), y(other.y) {}

    float Length() const;
    float LengthSquared() const;
    void Normalise();
    bool Equals(const Vector2x &other) const;

    Vector2x &operator=(const Vector2x &other);
    Vector2x &operator=(const Vector2 &other);
    Vector2x &operator+=(const Vector2x &other);
    Vector2x &operator-=(const Vector2x &other);
    Vector2x &operator*=(float factor);
    Vector2x &operator/=(float divisor);
    Vector2x operator+(const Vector2x &other) const;
    Vector2x operator-(const Vector2x &other) const;
    Vector2x operator-() const;
    Vector2x operator*(float factor) const;
    Vector2x operator/(float divisor) const;
    bool operator==(const Vector2x &other) const;
    bool operator!=(const Vector2x &other) const;
};

} }
