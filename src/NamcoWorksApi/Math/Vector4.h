// NamcoWorksApi::Math::Vector4
#pragma once
#include "NamcoWorksApi/Math/Vector3.h"

namespace NamcoWorksApi { namespace Math {

class Vector4
{
public:
    float x, y, z, w;

    Vector4();
    Vector4(float x_, float y_, float z_, float w_);
    Vector4(const Vector3 &v);
    Vector4(const Vector4 &other);

    float Length() const;
    Vector4 Normal() const;
    void Normalise();
    void UnScale();

    Vector4 &operator=(const Vector4 &other);
    Vector4 &operator+=(const Vector4 &other);
    Vector4 &operator-=(const Vector4 &other);
    Vector4 &operator*=(float factor);
    Vector4 &operator/=(float divisor);
    Vector4 operator+(const Vector4 &other) const;
    Vector4 operator-(const Vector4 &other) const;
    Vector4 operator-() const;
    float operator*(const Vector4 &other) const;
    Vector4 operator*(float factor) const;
    Vector4 operator/(float divisor) const;
    bool operator==(const Vector4 &other) const;
    bool operator!=(const Vector4 &other) const;
};

} }
