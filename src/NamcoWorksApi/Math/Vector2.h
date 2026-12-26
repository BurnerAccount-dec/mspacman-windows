// NamcoWorksApi::Math::Vector2
#pragma once

namespace NamcoWorksApi { namespace Math {

class Vector2
{
public:
    float x, y;

    static Vector2 ZERO, ONE;

    Vector2() : x(0.0f), y(0.0f) {}
    Vector2(float x_, float y_) : x(x_), y(y_) {}
    Vector2(const Vector2 &other) : x(other.x), y(other.y) {}

    static float Dist(const Vector2 &a, const Vector2 &b);
    static float DistSquared(const Vector2 &a, const Vector2 &b);
    static float DistSquaredByScale(const Vector2 &a, const Vector2 &b, float scaleX, float scaleY);
    static float DistToSegmentSquared(const Vector2 &start, const Vector2 &end, const Vector2 &point);
    static Vector2 ClosestInSegment(const Vector2 &start, const Vector2 &end, const Vector2 &point);
    static bool IsOnTheSegment(const Vector2 &start, const Vector2 &end, const Vector2 &point);
    static Vector2 Direction(float angle, float length);

    float Length() const;
    float LengthSquared() const;
    void Normalise();
    void Limit(float minimum, float maximum);
    bool Equals(const Vector2 &other) const;

    Vector2 &operator=(const Vector2 &other);
    Vector2 &operator+=(const Vector2 &other);
    Vector2 &operator-=(const Vector2 &other);
    Vector2 &operator*=(float factor);
    Vector2 &operator/=(float divisor);
    Vector2 operator+(const Vector2 &other) const;
    Vector2 operator-(const Vector2 &other) const;
    Vector2 operator-() const;
    float operator*(const Vector2 &other) const;
    Vector2 operator*(float factor) const;
    Vector2 operator/(float divisor) const;
    bool operator==(const Vector2 &other) const;
    bool operator!=(const Vector2 &other) const;
};

} }
