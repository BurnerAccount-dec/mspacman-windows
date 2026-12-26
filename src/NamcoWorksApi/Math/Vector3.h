// NamcoWorksApi::Math::Vector3
#pragma once

namespace NamcoWorksApi { namespace Math {

class Vector3
{
public:
    float x, y, z;

    static Vector3 ZERO, UNIT, UNIT_X, UNIT_Y, UNIT_Z, MIN, MAX;

    Vector3() : x(0.0f), y(0.0f), z(0.0f) {}
    Vector3(float x_, float y_, float z_) : x(x_), y(y_), z(z_) {}
    Vector3(const Vector3 &other) : x(other.x), y(other.y), z(other.z) {}
    Vector3(const float *values);

    static Vector3 Max(const Vector3 &a, const Vector3 &b);
    static Vector3 Min(const Vector3 &a, const Vector3 &b);
    static Vector3 Rand(float length);
    static void _XFromYZ(const Vector3 &y, const Vector3 &z, Vector3 &x);
    static void _YFromXZ(const Vector3 &x, const Vector3 &z, Vector3 &y);
    static void _ZFromXY(const Vector3 &x, const Vector3 &y, Vector3 &z);
    static void _CreateYZNormalized(const Vector3 *a, const Vector3 *b, Vector3 *first, Vector3 *second);
    static void _CreateZYNormalized(const Vector3 *a, const Vector3 *b, Vector3 *first, Vector3 *second);
    static bool _verifyParalelVectorsX(const Vector3 &a, const Vector3 &b);
    static bool _verifyParalelVectorsY(const Vector3 &a, const Vector3 &b);
    static bool _verifyParalelVectorsZ(const Vector3 &a, const Vector3 &b);

    float Length() const;
    float LengthSquared() const;
    float Distance(const Vector3 &other) const;
    float SquaredDistance(const Vector3 &other) const;
    float DistanceToLine(const Vector3 &a, const Vector3 &b) const;
    Vector3 ProjectionToLine(const Vector3 &a, const Vector3 &b) const;
    float GetTOnLine(const Vector3 &a, const Vector3 &b) const;
    bool OnLine(const Vector3 &a, const Vector3 &b) const;
    bool onLine(const Vector3 &a, const Vector3 &b, const Vector3 &direction) const;
    float GetZAxisAngleWithPoint(const Vector3 &point) const;
    float MaxAbsoluteCoord() const;
    Vector3 Normal() const;
    void Normalise();
    void NormaliseFast();
    Vector3 Reflect(const Vector3 &normal) const;
    void RotateAxis(const Vector3 &axis, float angle);
    Vector3 Scale(const Vector3 &other) const;
    void SwapYZ();
    bool TestNaN() const;
    void UnaryMinus();
    void XOR_X();
    void XOR_Y();
    void XOR_Z();
    bool Equals(const Vector3 &other) const;
    void BuildABCPlaneEqXY(const Vector3 &a, const Vector3 &b, Vector3 *direction);
    float ComputeABCPlaneEq(float px, float py);

    Vector3 &operator=(const Vector3 &other);
    Vector3 &operator+=(const Vector3 &other);
    Vector3 &operator-=(const Vector3 &other);
    Vector3 &operator*=(float factor);
    Vector3 &operator/=(float divisor);
    Vector3 &operator^=(const Vector3 &other);
    Vector3 operator+(const Vector3 &other) const;
    Vector3 operator-(const Vector3 &other) const;
    Vector3 operator-() const;
    float operator*(const Vector3 &other) const;
    Vector3 operator*(float factor) const;
    Vector3 operator/(float divisor) const;
    Vector3 operator^(const Vector3 &other) const;
    bool operator==(const Vector3 &other) const;
    bool operator!=(const Vector3 &other) const;
};

} }
