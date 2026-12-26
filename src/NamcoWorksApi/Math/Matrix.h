// NamcoWorksApi::Math::Matrix: 16 floats, the translation in 12..14, and a flag for the identity
#pragma once
#include "NamcoWorksApi/Math/Vector2.h"
#include "NamcoWorksApi/Math/Vector3.h"
#include "NamcoWorksApi/Math/Vector4.h"

namespace NamcoWorksApi { namespace Math {

class Matrix
{
public:
    struct _tAllignStats {
        int m_bInverted;    // 0x0: the opposite rotation was the one that fit
        float m_fCos;       // 0x4
        float m_fSin;       // 0x8
    };

    float m[16];            // 0x00
    bool m_bIdentity;       // 0x40: set by the identity and by Set when the values match it; most callers then skip the maths

    static Matrix IDENTITY;

    Matrix();
    Matrix(const Matrix &other);
    Matrix(float *values);
    Matrix(const double *values);

    static void Multiply(const Matrix &a, const Matrix &b, Matrix &result);
    static void MultiplyProj(const Matrix &a, const Matrix &b, Matrix &result);
    static void Interpolate(Matrix &a, Matrix &b, const float &t, Matrix &result);

    float *GetValues() const;
    bool IsIdentity() const;
    bool IsZeroScale() const;
    bool Compare(const Matrix &other, float tolerance) const;
    void Set(const float *values);
    void SetIdentityValues();
    void Transpose();
    float Determinant();
    void Invert();
    Matrix Inverse();

    void SetPosition(float x, float y, float z);
    void SetPosition(const Vector3 &position);
    Vector3 GetPosition() const;
    void GetPositionInPlace(Vector3 &position) const;
    void Translate(float x, float y, float z);
    void Translate(const Vector3 &offset);
    void MoveForward(const float &distance);
    void ApplyPosition(Vector3 &v) const;

    void SetScaling(float x, float y, float z);
    void SetScaling(const Vector3 &scaling);
    void SetScaling(float scaling);
    Vector3 GetScaling() const;
    void GetScalingInPlace(Vector3 &scaling) const;

    void RotateX(float angle);
    void RotateY(float angle);
    void RotateZ(float angle);
    void RotateAxis(Vector3 &axis, float angle);
    void RotateAxisEx(const Vector3 &axis, float c, float s);
    void RotateAxisEx(Vector3 &axis, float angle);
    void FromAxisAngle(Vector3 &axis, const float &angle);
    void ToAxisAngle(Vector3 &axis, float &angle);
    void SetAngles(const float &x, const float &y, const float &z);
    void GetAngles(float &x, float &y, float &z) const;
    float GetRotateX();
    float GetRotateY();
    float GetRotateZ();
    void SetRotation(const Matrix &other);
    void SetSystem(const Vector3 &right, const Vector3 &up, const Vector3 &direction);
    void SetDirection(const Vector3 &direction, const Vector3 &up);
    void SetDirection(const Vector3 &direction);
    void SetUp(const Vector3 &up);
    Vector3 GetDirection() const;
    void GetDirectionInPlace(Vector3 &direction) const;
    Vector3 GetUp();
    Vector3 GetRight();

    bool Allign(const Vector3 &from, const Vector3 &to, _tAllignStats *stats);
    bool AllignNormalised(const Vector3 &from, const Vector3 &to, _tAllignStats *stats);
    void allignNormalisedWithA(const Vector3 &from, const Vector3 &to, const Vector3 &axis, _tAllignStats *stats);
    void AllignSysNormalisedXZ(const Vector3 &xFrom, const Vector3 &zFrom, const Vector3 &xTo, const Vector3 &zTo);
    void AllignSysNormalisedYZ(const Vector3 &yFrom, const Vector3 &zFrom, const Vector3 &yTo, const Vector3 &zTo);

    void SetFrustum(float left, float right, float bottom, float top, float zNear, float zFar);
    void SetPerspective(float fovY, float aspect, float zNear, float zFar);
    void SetOrtho(float left, float right, float bottom, float top, float zNear, float zFar);
    void MakeProjectionOntoPlane(float *plane, float *light);

    Vector2 multiply(const Vector2 &v) const;
    Vector4 multiply(const Vector3 &v) const;
    Vector2 TransformPoint(const Vector2 &v) const;
    Vector3 TransformPoint(const Vector3 &v) const;
    void TransformPointInPlace(const Vector3 &v, Vector3 &result) const;
    void TransformPoint2f(float *v, float *result);
    Vector3 TransformPointX(const Vector3 &v) const;
    Vector3 TransformPointY(const Vector3 &v) const;
    Vector3 TransformPointZ(const Vector3 &v) const;
    Vector3 TransformNormal(const Vector3 &v) const;
    float ExtractPointZ(const Vector3 &v) const;
    void ApplySysNoMove(Vector3 &v) const;

    Matrix &operator=(const Matrix &other);
    Vector3 operator*(const Vector3 &v) const;
    Vector4 operator*(const Vector4 &v) const;
};

} }
