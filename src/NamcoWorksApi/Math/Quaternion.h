// NamcoWorksApi::Math::Quaternion
#pragma once
#include "NamcoWorksApi/Math/Vector3.h"

namespace NamcoWorksApi { namespace Math {

class Matrix;

class Quaternion
{
public:
    float x, y, z, w;

    Quaternion();
    Quaternion(float x_, float y_, float z_, float w_);
    Quaternion(float *values);
    Quaternion(const Quaternion &other) : x(other.x), y(other.y), z(other.z), w(other.w) {}
    Quaternion(Matrix &matrix);

    void Identity();
    void Set(const float &x_, const float &y_, const float &z_, const float &w_);
    void Normalise();
    Quaternion GetConjugate() const;
    float DotProduct(const Quaternion &other) const;
    void FromAxisAngle(const Vector3 &axis, float angle);
    void FromEuler(const float &x_, const float &y_, const float &z_);
    void FromMatrix(const Matrix &matrix);
    void GetAxisAngle(Vector3 &axis, float &angle);
    void ToAxisAngle(Vector3 &axis, float &angle);
    void ToEuler(float &x_, float &y_, float &z_) const;
    Matrix ToMatrix() const;
    Quaternion Slerp(Quaternion &from, Quaternion &to, float t);

    Quaternion &operator=(const Quaternion &other);
    Quaternion &operator*=(float factor);
    Quaternion operator*(const Quaternion &other) const;
    Vector3 operator*(const Vector3 &v) const;
    Quaternion operator*(const float &factor) const;
    Quaternion operator+(const Quaternion &other) const;
};

} }
