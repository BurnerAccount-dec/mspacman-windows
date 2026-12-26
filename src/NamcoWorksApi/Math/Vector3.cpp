#include "NamcoWorksApi/Math/Vector3.h"
#include "NamcoWorksApi/Math/Quaternion.h"
#include "NamcoWorksApi/Math/Matrix.h"
#include "NamcoWorksApi/Math/Utils.h"
#include <cmath>
#include <cstring>

// The game's arm64 build fuses some multiply-adds; std::fma gives the same single rounding here.

namespace NamcoWorksApi { namespace Math {

Vector3 Vector3::ZERO(0.0f, 0.0f, 0.0f);
Vector3 Vector3::UNIT(1.0f, 1.0f, 1.0f);
Vector3 Vector3::UNIT_X(1.0f, 0.0f, 0.0f);
Vector3 Vector3::UNIT_Y(0.0f, 1.0f, 0.0f);
Vector3 Vector3::UNIT_Z(0.0f, 0.0f, 1.0f);
Vector3 Vector3::MIN(-65536.0f, -65536.0f, -65536.0f);
Vector3 Vector3::MAX(65536.0f, 65536.0f, 65536.0f);

// 0x2c16ec: a null pointer leaves the vector unset
Vector3::Vector3(const float *values)
{
    if (values == nullptr)
        return;
    x = values[0];
    y = values[1];
    z = values[2];
}

// 0x2d21a8
Vector3 Vector3::Max(const Vector3 &a, const Vector3 &b)
{
    Vector3 result;
    result.x = a.x > b.x ? a.x : b.x;
    result.y = a.y > b.y ? a.y : b.y;
    result.z = a.z > b.z ? a.z : b.z;
    return result;
}

// 0x2d2208
Vector3 Vector3::Min(const Vector3 &a, const Vector3 &b)
{
    Vector3 result;
    result.x = a.x < b.x ? a.x : b.x;
    result.y = a.y < b.y ? a.y : b.y;
    result.z = a.z < b.z ? a.z : b.z;
    return result;
}

// 0x2d4558: a random direction (from the unit cube, so not evenly spread) of the given length
Vector3 Vector3::Rand(float length)
{
    double rx = Math::Rand::Gen();
    double ry = Math::Rand::Gen();
    double rz = Math::Rand::Gen();
    Vector3 random((float)rx, (float)ry, (float)rz);
    Vector3 direction = random - UNIT * 0.5f;
    direction.Normalise();
    return direction * length;
}

// 0x2d4e50
void Vector3::_XFromYZ(const Vector3 &y, const Vector3 &z, Vector3 &x)
{
    x = y ^ z;
}

// 0x2d4e10
void Vector3::_YFromXZ(const Vector3 &x, const Vector3 &z, Vector3 &y)
{
    y = z ^ x;
}

// 0x2d4f94
void Vector3::_ZFromXY(const Vector3 &x, const Vector3 &y, Vector3 &z)
{
    z = x ^ y;
}

// 0x2d4fc8: second = a ^ b normalised, then first = second ^ a; with no second, a scratch vector is used
void Vector3::_CreateYZNormalized(const Vector3 *a, const Vector3 *b, Vector3 *first, Vector3 *second)
{
    if (second == nullptr) {
        Vector3 scratch;
        _CreateYZNormalized(a, b, first, &scratch);
        return;
    }
    _XFromYZ(*a, *b, *second);
    second->Normalise();
    _ZFromXY(*second, *a, *first);
}

// 0x2d4f24: second = b ^ a normalised, then first = first ^ second
void Vector3::_CreateZYNormalized(const Vector3 *a, const Vector3 *b, Vector3 *first, Vector3 *second)
{
    if (second == nullptr) {
        Vector3 scratch;
        _CreateZYNormalized(a, b, first, &scratch);
        return;
    }
    _XFromYZ(*b, *a, *second);
    second->Normalise();
    _YFromXZ(*second, *first, *first);
}

// 0x2d4ad8: the other coordinates over x agree within 0.001
bool Vector3::_verifyParalelVectorsX(const Vector3 &a, const Vector3 &b)
{
    if (!(std::fabs(a.z / a.x - b.z / b.x) < 0.001f))
        return false;
    return std::fabs(a.y / a.x - b.y / b.x) < 0.001f;
}

// 0x2d4b2c
bool Vector3::_verifyParalelVectorsY(const Vector3 &a, const Vector3 &b)
{
    if (!(std::fabs(a.x / a.y - b.x / b.y) < 0.001f))
        return false;
    return std::fabs(a.z / a.y - b.z / b.y) < 0.001f;
}

// 0x2d4b80
bool Vector3::_verifyParalelVectorsZ(const Vector3 &a, const Vector3 &b)
{
    if (!(std::fabs(a.x / a.z - b.x / b.z) < 0.001f))
        return false;
    return std::fabs(a.y / a.z - b.y / b.z) < 0.001f;
}

// 0x2d3710
float Vector3::Length() const
{
    return Utils::Sqrt(std::fma(z, z, std::fma(x, x, y * y)));
}

// 0x2d40ac
float Vector3::LengthSquared() const
{
    return std::fma(z, z, std::fma(x, x, y * y));
}

// 0x2d49e8
float Vector3::Distance(const Vector3 &other) const
{
    float dx = x - other.x, dy = y - other.y, dz = z - other.z;
    return Utils::Sqrt(std::fma(dz, dz, std::fma(dx, dx, dy * dy)));
}

// 0x2d49b4
float Vector3::SquaredDistance(const Vector3 &other) const
{
    float dx = x - other.x, dy = y - other.y, dz = z - other.z;
    return std::fma(dz, dz, std::fma(dx, dx, dy * dy));
}

// 0x2d4a1c
float Vector3::DistanceToLine(const Vector3 &a, const Vector3 &b) const
{
    Vector3 projection = ProjectionToLine(a, b);
    return Distance(projection);
}

// 0x2d4008
Vector3 Vector3::ProjectionToLine(const Vector3 &a, const Vector3 &b) const
{
    Vector3 offset = *this - a;
    Vector3 direction = b - a;
    Vector3 line = b - a;
    direction /= line.Length();
    direction *= direction * offset;
    return a + direction;
}

// 0x2d4d34: the position along a..b, read on the axis where the line moves most
float Vector3::GetTOnLine(const Vector3 &a, const Vector3 &b) const
{
    Vector3 d = b - a;
    float ax = std::fabs(d.x), ay = std::fabs(d.y);
    if (ax < ay) {
        if (!(ay < std::fabs(d.z)))
            return (y - a.y) / d.y;
    } else {
        if (!(ax < std::fabs(d.z)))
            return (x - a.x) / d.x;
    }
    return (z - a.z) / d.z;
}

// 0x2d4c5c: picks the end further from the point on its main axis and checks the point is in line with it
bool Vector3::OnLine(const Vector3 &a, const Vector3 &b) const
{
    Vector3 fromA = *this - a;
    Vector3 fromB = *this - b;
    float ax = std::fabs(fromA.x), ay = std::fabs(fromA.y), az = std::fabs(fromA.z);
    bool nearerA;
    if (ax < ay) {
        if (ay < az)
            nearerA = az < std::fabs(fromB.z);
        else
            nearerA = ay < std::fabs(fromB.y);
    } else {
        if (ax < az)
            nearerA = az < std::fabs(fromB.z);
        else
            nearerA = ax < std::fabs(fromB.x);
    }
    if (nearerA)
        return onLine(b, a, fromB);
    return onLine(a, b, fromA);
}

// 0x2d4bd4: whether b - a points the same way as the direction (the point itself is not used)
bool Vector3::onLine(const Vector3 &a, const Vector3 &b, const Vector3 &direction) const
{
    Vector3 line = b - a;
    float lx = std::fabs(line.x), ly = std::fabs(line.y), lz = std::fabs(line.z);
    if (lx < ly) {
        if (ly < lz)
            return _verifyParalelVectorsZ(line, direction);
        return _verifyParalelVectorsY(line, direction);
    }
    if (lx < lz)
        return _verifyParalelVectorsZ(line, direction);
    return _verifyParalelVectorsX(line, direction);
}

// 0x2d4a8c
float Vector3::GetZAxisAngleWithPoint(const Vector3 &point) const
{
    return atan2f(z - point.z, x - point.x);
}

// 0x2d4dd0
float Vector3::MaxAbsoluteCoord() const
{
    float ax = std::fabs(x), ay = std::fabs(y), az = std::fabs(z);
    if (ax < ay)
        return ay < az ? az : ay;
    return ax < az ? az : ax;
}

// 0x2d416c: no check for a zero length
Vector3 Vector3::Normal() const
{
    return *this * (1.0f / sqrtf(LengthSquared()));
}

// 0x2d41b0: left as it is when its squared length is under 1e-5
void Vector3::Normalise()
{
    float lengthSquared = LengthSquared();
    if (lengthSquared < 1e-05f)
        return;
    *this *= 1.0f / sqrtf(lengthSquared);
}

// 0x2d48c8: one Newton step of the 0x5f3759df inverse square root
void Vector3::NormaliseFast()
{
    float lengthSquared = LengthSquared();
    if (lengthSquared < 1e-05f)
        return;
    int bits;
    memcpy(&bits, &lengthSquared, 4);
    bits = 0x5f3759df - (bits >> 1);
    float guess;
    memcpy(&guess, &bits, 4);
    float half = lengthSquared * 0.5f;
    *this *= guess * std::fma(-(half * guess), guess, 1.5f);
}

// 0x2d4930
Vector3 Vector3::Reflect(const Vector3 &normal) const
{
    Vector3 along = normal * (*this * normal);
    return *this - along * 2.0f;
}

// 0x2d3440
void Vector3::RotateAxis(const Vector3 &axis, float angle)
{
    float half = angle * 0.5f;
    float c = cosf(half);
    float s = sinf(half);
    Quaternion rotation(s * axis.x, s * axis.y, s * axis.z, c);
    Matrix matrix = rotation.ToMatrix();
    *this = matrix * *this;
}

// 0x2d4a54
Vector3 Vector3::Scale(const Vector3 &other) const
{
    return Vector3(x * other.x, y * other.y, z * other.z);
}

// 0x2d49a0
void Vector3::SwapYZ()
{
    float oldY = y;
    y = z;
    z = oldY;
}

// 0x2d4aa8
bool Vector3::TestNaN() const
{
    return x != x || y != y || z != z;
}

// 0x2d4144
void Vector3::UnaryMinus()
{
    x = -x;
    y = -y;
    z = -z;
}

// 0x2d2ad8: (0, z, -y)
void Vector3::XOR_X()
{
    float oldY = y;
    y = z;
    z = -oldY;
    x = 0.0f;
}

// 0x2d2ab8: (-z, 0, x)
void Vector3::XOR_Y()
{
    float oldZ = z;
    z = x;
    x = -oldZ;
    y = 0.0f;
}

// 0x2d2af8: (y, -x, 0)
void Vector3::XOR_Z()
{
    float oldX = x;
    x = y;
    y = -oldX;
    z = 0.0f;
}

// 0x2d2cd8
bool Vector3::Equals(const Vector3 &other) const
{
    return *this == other;
}

// 0x2d5030: the line through a and b in the XY plane as (A, B, C) with A x + B y + C = 0
void Vector3::BuildABCPlaneEqXY(const Vector3 &a, const Vector3 &b, Vector3 *direction)
{
    Vector3 d = b - a;
    if (direction != nullptr)
        *direction = d;
    x = d.y;
    y = -d.x;
    z = std::fma(d.x, a.y, -(d.y * a.x));
}

// 0x2d50a4
float Vector3::ComputeABCPlaneEq(float px, float py)
{
    return std::fma(x, px, py * y) + z;
}

// 0x2d2268
Vector3 &Vector3::operator=(const Vector3 &other)
{
    if (this != &other) {
        x = other.x;
        y = other.y;
        z = other.z;
    }
    return *this;
}

// 0x2d2b50
Vector3 &Vector3::operator+=(const Vector3 &other)
{
    x = x + other.x;
    y = y + other.y;
    z = z + other.z;
    return *this;
}

// 0x2d2bbc
Vector3 &Vector3::operator-=(const Vector3 &other)
{
    x = x - other.x;
    y = y - other.y;
    z = z - other.z;
    return *this;
}

// 0x2d3014
Vector3 &Vector3::operator*=(float factor)
{
    x = x * factor;
    y = y * factor;
    z = z * factor;
    return *this;
}

// 0x2d34e8
Vector3 &Vector3::operator/=(float divisor)
{
    x = x / divisor;
    y = y / divisor;
    z = z / divisor;
    return *this;
}

// 0x2d2a78
Vector3 &Vector3::operator^=(const Vector3 &other)
{
    float cx = std::fma(y, other.z, -(z * other.y));
    float cy = std::fma(z, other.x, -(x * other.z));
    float cz = std::fma(x, other.y, -(y * other.x));
    x = cx;
    y = cy;
    z = cz;
    return *this;
}

// 0x2d2b18
Vector3 Vector3::operator+(const Vector3 &other) const
{
    return Vector3(other.x + x, other.y + y, other.z + z);
}

// 0x2d2b84
Vector3 Vector3::operator-(const Vector3 &other) const
{
    return Vector3(x - other.x, y - other.y, z - other.z);
}

// 0x2d36e4
Vector3 Vector3::operator-() const
{
    return Vector3(-x, -y, -z);
}

// 0x2d2bf0: the dot product
float Vector3::operator*(const Vector3 &other) const
{
    return std::fma(z, other.z, std::fma(x, other.x, y * other.y));
}

// 0x2d2da4
Vector3 Vector3::operator*(float factor) const
{
    return Vector3(x * factor, factor * y, factor * z);
}

// 0x2d30b4
Vector3 Vector3::operator/(float divisor) const
{
    return Vector3(x / divisor, y / divisor, z / divisor);
}

// 0x2d2c58: the cross product
Vector3 Vector3::operator^(const Vector3 &other) const
{
    return Vector3(std::fma(y, other.z, -(z * other.y)), std::fma(z, other.x, -(x * other.z)),
                   std::fma(x, other.y, -(y * other.x)));
}

// 0x2d2c9c
bool Vector3::operator==(const Vector3 &other) const
{
    return x == other.x && y == other.y && z == other.z;
}

// 0x2d2cdc
bool Vector3::operator!=(const Vector3 &other) const
{
    return x != other.x || y != other.y || z != other.z;
}

} }
