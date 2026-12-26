#include "NamcoWorksApi/Math/Quaternion.h"
#include "NamcoWorksApi/Math/Matrix.h"
#include "NamcoWorksApi/Math/Utils.h"
#include <cmath>

// The game's arm64 build fuses some multiply-adds; std::fma gives the same single rounding here.

namespace NamcoWorksApi { namespace Math {

// 0x2cfd48
Quaternion::Quaternion() : x(0.0f), y(0.0f), z(0.0f), w(1.0f)
{
}

// 0x2cfd64
Quaternion::Quaternion(float x_, float y_, float z_, float w_) : x(x_), y(y_), z(z_), w(w_)
{
}

// 0x2cfd78
Quaternion::Quaternion(float *values) : x(values[0]), y(values[1]), z(values[2]), w(values[3])
{
}

// 0x2d0428
Quaternion::Quaternion(Matrix &matrix)
{
    FromMatrix(matrix);
}

// 0x2d042c
void Quaternion::Identity()
{
    x = 0.0f;
    y = 0.0f;
    z = 0.0f;
    w = 1.0f;
}

// 0x2d04b0
void Quaternion::Set(const float &x_, const float &y_, const float &z_, const float &w_)
{
    x = x_;
    y = y_;
    z = z_;
    w = w_;
}

// 0x2cfdc8: divides by the squared length (not the length) when it is not 0 and differs from 1 by more than 1e-5
void Quaternion::Normalise()
{
    float lengthSquared = std::fma(z, z, std::fma(y, y, std::fma(w, w, x * x)));
    if (lengthSquared == 0.0f)
        return;
    if (!(std::fabs(lengthSquared - 1.0f) > 1e-05f))
        return;
    w = w / lengthSquared;
    x = x / lengthSquared;
    y = y / lengthSquared;
    z = z / lengthSquared;
}

// 0x2cfe2c
Quaternion Quaternion::GetConjugate() const
{
    return Quaternion(-x, -y, -z, w);
}

// 0x2d047c
float Quaternion::DotProduct(const Quaternion &other) const
{
    return std::fma(w, other.w, std::fma(z, other.z, std::fma(x, other.x, y * other.y)));
}

// 0x2d3e7c: the identity for an axis of no length
void Quaternion::FromAxisAngle(const Vector3 &axis, float angle)
{
    Vector3 copy = axis;
    if (copy.Length() > 0.0f) {
        float half = angle * 0.5f;
        float s = sinf(half);
        x = copy.x * s;
        y = copy.y * s;
        z = copy.z * s;
        w = cosf(half);
    } else {
        z = 0.0f;
        y = 0.0f;
        x = 0.0f;
        w = 1.0f;
    }
}

// 0x2d3f20: X, then Y, then Z
void Quaternion::FromEuler(const float &x_, const float &y_, const float &z_)
{
    Quaternion qx;
    qx.FromAxisAngle(Vector3::UNIT_X, x_);
    Quaternion qy;
    qy.FromAxisAngle(Vector3::UNIT_Y, y_);
    Quaternion qz;
    qz.FromAxisAngle(Vector3::UNIT_Z, z_);
    Quaternion xy = qx * qy;
    *this = xy * qz;
    Normalise();
}

// 0x2d0238: from the matrix with its scaling set to 1 (SetScaling multiplies, so the scale is not removed)
void Quaternion::FromMatrix(const Matrix &matrix)
{
    Matrix copy(matrix);
    copy.SetScaling(1.0f);
    const float *m = copy.GetValues();
    float trace = m[0] + m[5] + m[10];
    if ((double)trace > 1e-08) {
        float s = 0.5f / Utils::Sqrt(trace + 1.0f);
        w = 0.25f / s;
        x = (m[9] - m[6]) * s;
        y = (m[2] - m[8]) * s;
        z = (m[4] - m[1]) * s;
    } else if (m[0] > m[5] && m[0] > m[10]) {
        float s = Utils::Sqrt(m[0] + 1.0f - m[5] - m[10]);
        s = s + s;
        x = s * 0.25f;
        w = (m[9] - m[6]) / s;
        y = (m[4] + m[1]) / s;
        z = (m[2] + m[8]) / s;
    } else if (m[5] > m[10]) {
        float s = Utils::Sqrt(m[5] + 1.0f - m[0] - m[10]);
        s = s + s;
        w = (m[2] - m[8]) / s;
        y = s * 0.25f;
        x = (m[1] + m[4]) / s;
        z = (m[6] + m[9]) / s;
    } else {
        float s = Utils::Sqrt(m[10] + 1.0f - m[0] - m[5]);
        s = s + s;
        w = (m[4] - m[1]) / s;
        x = (m[2] + m[8]) / s;
        y = (m[6] + m[9]) / s;
        z = s * 0.25f;
    }
}

// 0x2d2f50
void Quaternion::GetAxisAngle(Vector3 &axis, float &angle)
{
    float length = Utils::Sqrt(std::fma(z, z, std::fma(x, x, y * y)));
    Vector3 v(x, y, z);
    axis = v * (1.0f / length);
    float a = acosf(w);
    angle = a + a;
}

// 0x2d44c4
void Quaternion::ToAxisAngle(Vector3 &axis, float &angle)
{
    float cw = w;
    float a = acosf(cw);
    angle = a + a;
    float s = Utils::Sqrt(std::fma(-cw, cw, 1.0f));
    if (std::fabs(s) < 0.0005f)
        s = 1.0f;
    axis.x = x / s;
    axis.y = y / s;
    axis.z = z / s;
    axis.Normalise();
}

// 0x2d0704
void Quaternion::ToEuler(float &x_, float &y_, float &z_) const
{
    float yy = y * y;
    float a = std::fma(y, z, x * w);
    x_ = atan2f(a + a, std::fma(w, w, std::fma(z, z, -std::fma(x, x, yy))));
    y_ = asinf(std::fma(x, z, -(y * w)) * -2.0f);
    float b = std::fma(x, y, z * w);
    z_ = atan2f(b + b, std::fma(w, w, std::fma(-z, z, std::fma(x, x, -yy))));
}

// 0x2d0094
Matrix Quaternion::ToMatrix() const
{
    float y2 = y + y, z2 = z + z, x2 = x + x;
    float yy2 = y * y2, wy2 = w * y2, wz2 = w * z2, yz2 = y * z2, zz2 = z * z2;
    Matrix result;
    float *m = result.GetValues();
    m[15] = 1.0f;
    m[0] = 1.0f - (yy2 + zz2);
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[9] = std::fma(w, x2, yz2);
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[1] = std::fma(x, y2, -wz2);
    m[4] = std::fma(x, y2, wz2);
    m[14] = 0.0f;
    m[2] = std::fma(x, z2, wy2);
    m[8] = std::fma(x, z2, -wy2);
    m[5] = 1.0f - std::fma(x, x2, zz2);
    m[10] = 1.0f - std::fma(x, x2, yy2);
    m[6] = std::fma(-w, x2, yz2);
    result.m_bIdentity = false;
    return result;
}

// 0x2d0548: turns "from" round when the two point away from each other, and changes "to" when they are opposite
Quaternion Quaternion::Slerp(Quaternion &from, Quaternion &to, float t)
{
    float cosom = from.DotProduct(to);
    if (cosom < 0.0f) {
        from *= -1.0f;
        cosom = -cosom;
    }
    float scale0, scale1;
    if (cosom + 1.0f > 0.05f) {
        float rest = 1.0f - t;
        if (1.0f - cosom < 0.05f) {
            scale0 = rest;
            scale1 = t;
        } else {
            float omega = acosf(cosom);
            float inverse = 1.0f / sinf(omega);
            scale0 = sinf(omega * rest) * inverse;
            scale1 = sinf(omega * t) * inverse;
        }
    } else {
        float negY = -from.y;
        float negW = -from.w;
        to.Set(negY, from.x, negW, from.z);
        scale0 = sinf((0.5f - t) * 3.14159274f);
        scale1 = sinf(t * 3.14159274f);
    }
    Quaternion a = from * scale0;
    Quaternion b = to * scale1;
    *this = a + b;
    return *this;
}

// 0x2cfd9c
Quaternion &Quaternion::operator=(const Quaternion &other)
{
    if (this != &other) {
        x = other.x;
        y = other.y;
        z = other.z;
        w = other.w;
    }
    return *this;
}

// 0x2d0448
Quaternion &Quaternion::operator*=(float factor)
{
    x = x * factor;
    y = y * factor;
    z = z * factor;
    w = w * factor;
    return *this;
}

// 0x2cfe90
Quaternion Quaternion::operator*(const Quaternion &o) const
{
    float rx = std::fma(-z, o.y, std::fma(y, o.z, std::fma(w, o.x, x * o.w)));
    float ry = std::fma(-x, o.z, std::fma(z, o.x, std::fma(w, o.y, y * o.w)));
    float rz = std::fma(-y, o.x, std::fma(x, o.y, std::fma(w, o.z, z * o.w)));
    float rw = std::fma(-z, o.z, std::fma(-y, o.y, std::fma(w, o.w, -(x * o.x))));
    return Quaternion(rx, ry, rz, rw);
}

// 0x2cff34: q v q*
Vector3 Quaternion::operator*(const Vector3 &v) const
{
    Quaternion point;
    Quaternion result;
    point.x = v.x;
    point.y = v.y;
    point.z = v.z;
    point.w = 0.0f;
    Quaternion conjugate = GetConjugate();
    result = point * conjugate;
    result = *this * result;
    return Vector3(result.x, result.y, result.z);
}

// 0x2d002c
Quaternion Quaternion::operator*(const float &factor) const
{
    return Quaternion(factor * x, factor * y, factor * z, factor * w);
}

// 0x2d04d4
Quaternion Quaternion::operator+(const Quaternion &other) const
{
    return Quaternion(x + other.x, y + other.y, z + other.z, w + other.w);
}

} }
