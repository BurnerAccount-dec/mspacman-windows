#include "NamcoWorksApi/Math/Vector2.h"
#include "NamcoWorksApi/Math/Utils.h"
#include <cmath>

// The game's arm64 build fuses some multiply-adds; std::fma gives the same single rounding here.

namespace NamcoWorksApi { namespace Math {

Vector2 Vector2::ZERO(0.0f, 0.0f);
Vector2 Vector2::ONE(1.0f, 1.0f);

// 0x2d1374
float Vector2::DistSquared(const Vector2 &a, const Vector2 &b)
{
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    return std::fma(dx, dx, dy * dy);
}

// 0x2d1350
float Vector2::Dist(const Vector2 &a, const Vector2 &b)
{
    return Utils::Sqrt(DistSquared(a, b));
}

// 0x2d1424
float Vector2::DistSquaredByScale(const Vector2 &a, const Vector2 &b, float scaleX, float scaleY)
{
    float dx = std::fma(a.x, scaleX, -(scaleX * b.x));
    float dy = std::fma(a.y, scaleY, -(scaleY * b.y));
    return std::fma(dx, dx, dy * dy);
}

// 0x2d1450: the point of the segment nearest to "point"; the start for a segment of no length
Vector2 Vector2::ClosestInSegment(const Vector2 &start, const Vector2 &end, const Vector2 &point)
{
    float lengthSquared = DistSquared(start, end);
    if (lengthSquared == 0.0f)
        return Vector2(start.x, start.y);
    float ex = end.x - start.x, ey = end.y - start.y;
    float t = std::fma(point.x - start.x, ex, (point.y - start.y) * ey) / lengthSquared;
    if (t < 0.0f)
        return Vector2(start.x, start.y);
    if (1.0f < t)
        return Vector2(end.x, end.y);
    return Vector2(std::fma(t, ex, start.x), std::fma(t, ey, start.y));
}

// 0x2d1508
float Vector2::DistToSegmentSquared(const Vector2 &start, const Vector2 &end, const Vector2 &point)
{
    Vector2 closest = ClosestInSegment(start, end, point);
    return DistSquared(point, closest);
}

// 0x2d1540: on the line (within 1e-5) and between the ends; true at the start, and at the end only when the product
// over the squared length is within 1e-5
bool Vector2::IsOnTheSegment(const Vector2 &start, const Vector2 &end, const Vector2 &point)
{
    float px = point.x - start.x, py = point.y - start.y;
    float ex = end.x - start.x, ey = end.y - start.y;
    float cross = std::fma(-py, ex, px * ey);
    if (1e-05f < std::fabs(cross))
        return false;
    float dot = std::fma(px, ex, py * ey);
    if (dot < 0.0f)
        return false;
    float lengthSquared = std::fma(ex, ex, ey * ey);
    if (dot <= lengthSquared)
        return true;
    return dot - lengthSquared <= 1e-05f;
}

// 0x2d1eb0
Vector2 Vector2::Direction(float angle, float length)
{
    float c = cosf(angle);
    float s = sinf(angle);
    return Vector2(c * length, s * length);
}

// 0x2d1600
float Vector2::Length() const
{
    return Utils::Sqrt(std::fma(x, x, y * y));
}

// 0x2d1a48
float Vector2::LengthSquared() const
{
    return std::fma(x, x, y * y);
}

// 0x2d1bd8: left as it is when shorter than 1e-5
void Vector2::Normalise()
{
    float length = Length();
    if (length < 1e-05f)
        return;
    *this /= length;
}

// 0x2d15bc: y first, then x
void Vector2::Limit(float minimum, float maximum)
{
    if (y < minimum)
        y = minimum;
    if (maximum < y)
        y = maximum;
    if (x < minimum)
        x = minimum;
    if (maximum < x)
        x = maximum;
}

// 0x2d1a60: within 0.002, compared in double
bool Vector2::Equals(const Vector2 &other) const
{
    if (0.002 < (double)std::fabs(x - other.x))
        return false;
    return (double)std::fabs(y - other.y) <= 0.002;
}

// 0x2d1614
Vector2 &Vector2::operator=(const Vector2 &other)
{
    if (this != &other) {
        x = other.x;
        y = other.y;
    }
    return *this;
}

// 0x2d1790
Vector2 &Vector2::operator+=(const Vector2 &other)
{
    x = x + other.x;
    y = y + other.y;
    return *this;
}

// 0x2d1a24
Vector2 &Vector2::operator-=(const Vector2 &other)
{
    x = x - other.x;
    y = y - other.y;
    return *this;
}

// 0x2d1b80
Vector2 &Vector2::operator*=(float factor)
{
    x = x * factor;
    y = y * factor;
    return *this;
}

// 0x2d1bbc
Vector2 &Vector2::operator/=(float divisor)
{
    x = x / divisor;
    y = y / divisor;
    return *this;
}

// 0x2d17b4
Vector2 Vector2::operator+(const Vector2 &other) const
{
    return Vector2(other.x + x, other.y + y);
}

// 0x2d17dc
Vector2 Vector2::operator-(const Vector2 &other) const
{
    return Vector2(x - other.x, y - other.y);
}

// 0x2d1e90
Vector2 Vector2::operator-() const
{
    return Vector2(-x, -y);
}

// 0x2d123c: the dot product
float Vector2::operator*(const Vector2 &other) const
{
    return std::fma(x, other.x, y * other.y);
}

// 0x2d1258
Vector2 Vector2::operator*(float factor) const
{
    return Vector2(x * factor, factor * y);
}

// 0x2d1b9c
Vector2 Vector2::operator/(float divisor) const
{
    return Vector2(x / divisor, y / divisor);
}

// 0x2d1aa8
bool Vector2::operator==(const Vector2 &other) const
{
    return x == other.x && y == other.y;
}

// 0x2d1ad4
bool Vector2::operator!=(const Vector2 &other) const
{
    return x != other.x || y != other.y;
}

} }
