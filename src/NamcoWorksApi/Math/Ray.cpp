#include "NamcoWorksApi/Math/Ray.h"
#include "NamcoWorksApi/Math/Matrix.h"
#include "NamcoWorksApi/Math/Utils.h"
#include <cmath>
#include <climits>

namespace NamcoWorksApi { namespace Math {

// ---------------------------------------------------------------- Ray

// 0x2d0bd0
Ray::Ray()
{
}

// 0x2d2578
Ray::Ray(const Vector3 &origin, const Vector3 &direction)
{
    m_Origin = origin;
    m_Direction = direction;
}

// 0x2d25c0
Ray::Ray(const Ray &other)
{
    m_Origin = other.m_Origin;
    m_Direction = other.m_Direction;
}

// 0x2d5278: the origin and the point one direction along it are transformed, and the direction is normalised
void Ray::Transform(const Matrix &matrix)
{
    Vector3 origin = matrix.TransformPoint(m_Origin);
    Vector3 tip = m_Origin + m_Direction;
    Vector3 tipTransformed = matrix.TransformPoint(tip);
    m_Direction = tipTransformed - origin;
    m_Direction.Normalise();
    m_Origin = origin;
}

// 0x2d260c
Ray &Ray::operator=(const Ray &other)
{
    if (this != &other) {
        m_Origin = other.m_Origin;
        m_Direction = other.m_Direction;
    }
    return *this;
}

// ---------------------------------------------------------------- Plane

// 0x2d2c18
float Plane::Distance(const Vector3 &point) const
{
    return m_Normal * point + m_fDistance;
}

// 0x2d40c8: a zero normal is left as it is
void Plane::Normalize()
{
    float lengthSquared = m_Normal.LengthSquared();
    if (lengthSquared == 0.0f)
        return;
    float inverse = 1.0f / sqrtf(lengthSquared);
    m_Normal.x = m_Normal.x * inverse;
    m_Normal.y = m_Normal.y * inverse;
    m_Normal.z = m_Normal.z * inverse;
    m_fDistance = m_fDistance * inverse;
}

// ---------------------------------------------------------------- Cubic

// 0x2c170c
float Cubic::eval(float t)
{
    return std::fma(std::fma(std::fma(d, t, c), t, b), t, a);
}

// 0x2c195c
float Cubic::tangent(float t)
{
    return std::fma(std::fma(d * 3.0f, t, c + c), t, b);
}

// ---------------------------------------------------------------- Vector2x

// The arm64 float-to-int conversion the game uses: saturating, NaN gives 0
static int ToInt(float value)
{
    if (value != value)
        return 0;
    if (value >= 2147483648.0f)
        return INT_MAX;
    if (value <= -2147483648.0f)
        return INT_MIN;
    return (int)value;
}

// 0x2d1f00: the squares are summed as 32-bit integers
float Vector2x::Length() const
{
    unsigned int sum = (unsigned int)((int)y * (int)y) + (unsigned int)((int)x * (int)x);
    return Utils::Sqrt((float)(int)sum);
}

// 0x2d1ff0
float Vector2x::LengthSquared() const
{
    unsigned int sum = (unsigned int)((int)y * (int)y) + (unsigned int)((int)x * (int)x);
    return (float)(int)sum;
}

// 0x2d2144: left as it is when shorter than 1e-5
void Vector2x::Normalise()
{
    if (Length() < 1e-05f)
        return;
    *this /= Length();
}

// 0x2d2008
bool Vector2x::Equals(const Vector2x &other) const
{
    return x == other.x && y == other.y;
}

// 0x2d1f18
Vector2x &Vector2x::operator=(const Vector2x &other)
{
    x = other.x;
    y = other.y;
    return *this;
}

// 0x2d1f2c: times 1024, truncated to 16 bits
Vector2x &Vector2x::operator=(const Vector2 &other)
{
    x = (short)ToInt(other.x * 1024.0f);
    y = (short)ToInt(other.y * 1024.0f);
    return *this;
}

// 0x2d1f80
Vector2x &Vector2x::operator+=(const Vector2x &other)
{
    x = (short)(other.x + x);
    y = (short)(other.y + y);
    return *this;
}

// 0x2d1fcc
Vector2x &Vector2x::operator-=(const Vector2x &other)
{
    x = (short)(x - other.x);
    y = (short)(y - other.y);
    return *this;
}

// 0x2d20bc
Vector2x &Vector2x::operator*=(float factor)
{
    x = (short)ToInt((float)x * factor);
    y = (short)ToInt((float)y * factor);
    return *this;
}

// 0x2d2118
Vector2x &Vector2x::operator/=(float divisor)
{
    x = (short)ToInt((float)x / divisor);
    y = (short)ToInt((float)y / divisor);
    return *this;
}

// 0x2d1f58
Vector2x Vector2x::operator+(const Vector2x &other) const
{
    Vector2x result;
    result.y = (short)(y + other.y);
    result.x = (short)(x + other.x);
    return result;
}

// 0x2d1fa4
Vector2x Vector2x::operator-(const Vector2x &other) const
{
    Vector2x result;
    result.y = (short)(y - other.y);
    result.x = (short)(x - other.x);
    return result;
}

// 0x2d2188
Vector2x Vector2x::operator-() const
{
    Vector2x result;
    result.y = (short)-y;
    result.x = (short)-x;
    return result;
}

// 0x2d208c
Vector2x Vector2x::operator*(float factor) const
{
    Vector2x result;
    result.y = (short)ToInt((float)y * factor);
    result.x = (short)ToInt((float)x * factor);
    return result;
}

// 0x2d20e8
Vector2x Vector2x::operator/(float divisor) const
{
    Vector2x result;
    result.y = (short)ToInt((float)y / divisor);
    result.x = (short)ToInt((float)x / divisor);
    return result;
}

// 0x2d2034
bool Vector2x::operator==(const Vector2x &other) const
{
    return x == other.x && y == other.y;
}

// 0x2d2060
bool Vector2x::operator!=(const Vector2x &other) const
{
    return x != other.x || y != other.y;
}

} }
