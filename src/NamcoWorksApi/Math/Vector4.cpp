#include "NamcoWorksApi/Math/Vector4.h"
#include "NamcoWorksApi/Math/Utils.h"
#include <cmath>

namespace NamcoWorksApi { namespace Math {

// 0x2d50c0
Vector4::Vector4() : x(0.0f), y(0.0f), z(0.0f), w(1.0f)
{
}

// 0x2d50dc
Vector4::Vector4(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_)
{
}

// 0x2d50f0
Vector4::Vector4(const Vector3 &v) : x(v.x), y(v.y), z(v.z), w(1.0f)
{
}

// 0x2d54b4
Vector4::Vector4(const Vector4 &other) : x(other.x), y(other.y), z(other.z), w(other.w)
{
}

// 0x2d591c
float Vector4::Length() const
{
    return Utils::Sqrt(std::fma(w, w, std::fma(z, z, std::fma(x, x, y * y))));
}

// 0x2d5940
Vector4 Vector4::Normal() const
{
    return *this / Length();
}

// 0x2d5978: no check for a zero length
void Vector4::Normalise()
{
    *this /= Length();
}

// 0x2d5998: divides by w (w becomes 1)
void Vector4::UnScale()
{
    *this /= w;
}

// 0x2d55a4
Vector4 &Vector4::operator=(const Vector4 &other)
{
    if (this != &other) {
        x = other.x;
        y = other.y;
        z = other.z;
        w = other.w;
    }
    return *this;
}

// 0x2d5628
Vector4 &Vector4::operator+=(const Vector4 &other)
{
    x = x + other.x;
    y = y + other.y;
    z = z + other.z;
    w = w + other.w;
    return *this;
}

// 0x2d56c4
Vector4 &Vector4::operator-=(const Vector4 &other)
{
    x = x - other.x;
    y = y - other.y;
    z = z - other.z;
    w = w - other.w;
    return *this;
}

// 0x2d5820
Vector4 &Vector4::operator*=(float factor)
{
    x = x * factor;
    y = y * factor;
    z = z * factor;
    w = w * factor;
    return *this;
}

// 0x2d58a0
Vector4 &Vector4::operator/=(float divisor)
{
    x = x / divisor;
    y = y / divisor;
    z = z / divisor;
    w = w / divisor;
    return *this;
}

// 0x2d55d0
Vector4 Vector4::operator+(const Vector4 &other) const
{
    return Vector4(other.x + x, other.y + y, other.z + z, other.w + w);
}

// 0x2d566c
Vector4 Vector4::operator-(const Vector4 &other) const
{
    return Vector4(x - other.x, y - other.y, z - other.z, w - other.w);
}

// 0x2d58d4
Vector4 Vector4::operator-() const
{
    return Vector4(-x, -y, -z, -w);
}

// 0x2d5708: the dot product of all four
float Vector4::operator*(const Vector4 &other) const
{
    return std::fma(w, other.w, std::fma(z, other.z, std::fma(x, other.x, y * other.y)));
}

// 0x2d573c
Vector4 Vector4::operator*(float factor) const
{
    return Vector4(factor * x, factor * y, factor * z, factor * w);
}

// 0x2d5854
Vector4 Vector4::operator/(float divisor) const
{
    return Vector4(x / divisor, y / divisor, z / divisor, w / divisor);
}

// 0x2d5788
bool Vector4::operator==(const Vector4 &other) const
{
    return x == other.x && y == other.y && z == other.z && w == other.w;
}

// 0x2d57d4
bool Vector4::operator!=(const Vector4 &other) const
{
    return x != other.x || y != other.y || z != other.z || w != other.w;
}

} }
