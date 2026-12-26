#include "NamcoWorksApi/Math/Transform.h"

namespace NamcoWorksApi { namespace Math {

// 0x2d264c
Transform::Transform()
{
    m_Angles = Vector3(0.0f, 0.0f, 0.0f);
    SetIdentityValues();
    m_Angles = Vector3::ZERO;
    m_bAnglesSet = true;
}

// 0x2d26a4
Transform::Transform(const Transform &other) : Matrix(other)
{
    m_Angles = Vector3(0.0f, 0.0f, 0.0f);
    m_Angles = other.m_Angles;
    m_bAnglesSet = other.m_bAnglesSet;
}

// 0x2d0bf4
Matrix &Transform::GetTotalMatrix()
{
    return *this;
}

// 0x2d0bf8
void Transform::SetTotalMatrix(const Matrix &matrix)
{
    Set(matrix.GetValues());
    m_bAnglesSet = false;
}

// 0x2d0c28: this * rotation about X (0), Y (1) or Z (2); another axis multiplies by the identity
void Transform::Rotate(float angle, int axis)
{
    Matrix rotation;
    if (axis == 0)
        rotation.RotateX(angle);
    else if (axis == 1)
        rotation.RotateY(angle);
    else if (axis == 2)
        rotation.RotateZ(angle);
    Multiply(*this, rotation, *this);
    m_bAnglesSet = false;
}

// 0x2d0f70: as Rotate, about the transform's own position
void Transform::RotateSelf(float angle, int axis)
{
    Matrix rotation;
    if (axis == 0)
        rotation.RotateX(angle);
    else if (axis == 1)
        rotation.RotateY(angle);
    else if (axis == 2)
        rotation.RotateZ(angle);
    Vector3 position = Matrix::GetPosition();
    SetPosition(0.0f, 0.0f, 0.0f);
    Multiply(*this, rotation, *this);
    SetPosition(position);
    m_bAnglesSet = false;
}

// 0x2d0cac: this * scale (the scale matrix's own SetScaling multiplies into its identity)
void Transform::Scale(float x, float y, float z)
{
    Matrix scale;
    scale.SetScaling(x, y, z);
    Multiply(*this, scale, *this);
}

// 0x2d0d08
void Transform::Scale(float scaling)
{
    Scale(scaling, scaling, scaling);
}

// 0x2d0d64
void Transform::Translate(float x, float y, float z)
{
    Matrix::Translate(x, y, z);
}

// 0x2d0d54
void Transform::Translate(const Vector3 &offset)
{
    Matrix::Translate(offset.x, offset.y, offset.z);
}

// 0x2d0f4c
void Transform::SetPosition(float x, float y, float z)
{
    Matrix::SetPosition(x, y, z);
}

// 0x2d0f60
void Transform::SetPosition(const Vector3 &position)
{
    SetPosition(position.x, position.y, position.z);
}

// 0x2d0f50
void Transform::SetPositioni(int x, int y, int z)
{
    Matrix::SetPosition((float)x, (float)y, (float)z);
}

// 0x2d0d68
Quaternion Transform::GetRotation()
{
    Quaternion rotation;
    rotation.FromMatrix(*this);
    return rotation;
}

// 0x2d0d14: the scaling is lost
void Transform::SetRotation(const Quaternion &rotation)
{
    Matrix matrix = rotation.ToMatrix();
    Matrix::SetRotation(matrix);
    m_bAnglesSet = false;
}

// 0x2d3c4c: keeps the scaling (applied again with Transform::SetScaling) unless it was 1; the angles flag is kept
void Transform::SetRotation(const Matrix &rotation)
{
    Vector3 scaling = GetScaling();
    Matrix::SetRotation(rotation);
    if (scaling != Vector3::UNIT)
        SetScaling(scaling);
}

// 0x2d0dc0: always worked out again from the matrix
void Transform::GetAngles(float &x, float &y, float &z)
{
    Matrix::GetAngles(m_Angles.x, m_Angles.y, m_Angles.z);
    x = m_Angles.x;
    y = m_Angles.y;
    z = m_Angles.z;
}

// 0x2d0e1c
Vector3 Transform::GetAngles()
{
    float x, y, z;
    GetAngles(x, y, z);
    return Vector3(x, y, z);
}

// 0x2d0e64
float Transform::GetAngleX()
{
    float x, y, z;
    GetAngles(x, y, z);
    return x;
}

// 0x2d0e8c
float Transform::GetAngleY()
{
    float x, y, z;
    GetAngles(x, y, z);
    return y;
}

// 0x2d0eb4
float Transform::GetAngleZ()
{
    float x, y, z;
    GetAngles(x, y, z);
    return z;
}

// 0x2d3a28: Matrix::SetScaling then multiplies the old scaling back in
void Transform::SetAngles(const float &x, const float &y, const float &z)
{
    Vector3 scaling = GetScaling();
    m_Angles.x = x;
    m_Angles.y = y;
    m_Angles.z = z;
    Matrix::SetAngles(x, y, z);
    m_bAnglesSet = true;
    Matrix::SetScaling(scaling);
}

// 0x2d3b48: the only angle setter that takes the scaling out first
void Transform::SetAngleX(const float &x)
{
    m_Angles.x = x;
    Vector3 scaling = GetScaling();
    RemoveScaling();
    Matrix::SetAngles(x, m_Angles.y, m_Angles.z);
    m_bAnglesSet = true;
    Matrix::SetScaling(scaling);
}

// 0x2d0edc: the stored X and Z are used, whatever the matrix holds now
void Transform::SetAngleY(const float &y)
{
    m_Angles.y = y;
    Matrix::SetAngles(m_Angles.x, y, m_Angles.z);
    m_bAnglesSet = true;
}

// 0x2d0f14
void Transform::SetAngleZ(const float &z)
{
    m_Angles.z = z;
    Matrix::SetAngles(m_Angles.x, m_Angles.y, z);
    m_bAnglesSet = true;
}

// 0x2d38c4
Vector3 Transform::GetScaling()
{
    return Matrix::GetScaling();
}

// 0x2d3bb0: takes any scaling out first, then multiplies the new one in
void Transform::SetScaling(float x, float y, float z)
{
    Vector3 scaling = GetScaling();
    if (scaling != Vector3::UNIT)
        RemoveScaling();
    Matrix::SetScaling(x, y, z);
}

// 0x2d3c30
void Transform::SetScaling(const Vector3 &scaling)
{
    SetScaling(scaling.x, scaling.y, scaling.z);
}

// 0x2d3c40
void Transform::SetScaling(float scaling)
{
    SetScaling(scaling, scaling, scaling);
}

// 0x2d3aa0: divides the columns by the row lengths (the scaling is measured on rows)
void Transform::RemoveScaling()
{
    Vector3 scaling = GetScaling();
    float sx = 1.0f / scaling.x;
    float sy = 1.0f / scaling.y;
    float sz = 1.0f / scaling.z;
    m[0] = m[0] * sx;
    m[4] = m[4] * sx;
    m[8] = m[8] * sx;
    m[1] = m[1] * sy;
    m[5] = m[5] * sy;
    m[9] = m[9] * sy;
    m[2] = m[2] * sz;
    m[6] = m[6] * sz;
    m[10] = m[10] * sz;
}

// 0x2d38e4
Vector3 Transform::GetDirection()
{
    Vector3 scaling = GetScaling();
    Vector3 direction = Matrix::GetDirection();
    return Vector3(direction.x / scaling.x, direction.y / scaling.y, direction.z / scaling.z);
}

// 0x2d3950
Vector3 Transform::GetUp()
{
    Vector3 scaling = GetScaling();
    Vector3 up = Matrix::GetUp();
    return Vector3(up.x / scaling.x, up.y / scaling.y, up.z / scaling.z);
}

// 0x2d39bc
Vector3 Transform::GetRight()
{
    Vector3 scaling = GetScaling();
    Vector3 right = Matrix::GetRight();
    return Vector3(right.x / scaling.x, right.y / scaling.y, right.z / scaling.z);
}

// 0x2d436c
void Transform::SetDirection(const Vector3 &direction)
{
    Vector3 scaling = GetScaling();
    Matrix::SetDirection(direction);
    if (scaling != Vector3::UNIT)
        SetScaling(scaling);
    m_bAnglesSet = false;
}

// 0x2d43d0
void Transform::SetDirection(const Vector3 &direction, const Vector3 &up)
{
    Vector3 scaling = GetScaling();
    Matrix::SetDirection(direction, up);
    if (scaling != Vector3::UNIT)
        SetScaling(scaling);
    m_bAnglesSet = false;
}

// 0x2d1024: only the matrix is copied
Transform &Transform::operator=(const Transform &other)
{
    SetTotalMatrix(other);
    return *this;
}

// 0x2d10fc
Transform &Transform::operator=(const Matrix &other)
{
    SetTotalMatrix(other);
    return *this;
}

} }
