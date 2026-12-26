// NamcoWorksApi::Math::Transform: a matrix that also keeps the angles it was last set to
#pragma once
#include "NamcoWorksApi/Math/Matrix.h"
#include "NamcoWorksApi/Math/Quaternion.h"

namespace NamcoWorksApi { namespace Math {

class Transform : public Matrix
{
public:
    Vector3 m_Angles;       // 0x44: written by SetAngles and GetAngles
    bool m_bAnglesSet;      // 0x50: set by the angle setters, cleared by the other changes

    Transform();
    Transform(const Transform &other);

    Matrix &GetTotalMatrix();
    void SetTotalMatrix(const Matrix &matrix);
    void Rotate(float angle, int axis);
    void RotateSelf(float angle, int axis);
    void Scale(float x, float y, float z);
    void Scale(float scaling);
    void Translate(float x, float y, float z);
    void Translate(const Vector3 &offset);
    void SetPosition(float x, float y, float z);
    void SetPosition(const Vector3 &position);
    void SetPositioni(int x, int y, int z);
    Quaternion GetRotation();
    void SetRotation(const Quaternion &rotation);
    void SetRotation(const Matrix &rotation);
    void GetAngles(float &x, float &y, float &z);
    Vector3 GetAngles();
    float GetAngleX();
    float GetAngleY();
    float GetAngleZ();
    void SetAngles(const float &x, const float &y, const float &z);
    void SetAngleX(const float &x);
    void SetAngleY(const float &y);
    void SetAngleZ(const float &z);
    Vector3 GetScaling();
    void SetScaling(float x, float y, float z);
    void SetScaling(const Vector3 &scaling);
    void SetScaling(float scaling);
    void RemoveScaling();
    Vector3 GetDirection();
    Vector3 GetUp();
    Vector3 GetRight();
    void SetDirection(const Vector3 &direction);
    void SetDirection(const Vector3 &direction, const Vector3 &up);

    Transform &operator=(const Transform &other);
    Transform &operator=(const Matrix &other);
};

} }
