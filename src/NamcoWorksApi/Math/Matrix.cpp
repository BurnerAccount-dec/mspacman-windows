#include "NamcoWorksApi/Math/Matrix.h"
#include "NamcoWorksApi/Math/Quaternion.h"
#include <cmath>
#include <cstring>

// The game's arm64 build fuses some multiply-adds; std::fma gives the same single rounding here.

namespace NamcoWorksApi { namespace Math {

Matrix Matrix::IDENTITY;

// 0x2cef34
Matrix::Matrix()
{
    SetIdentityValues();
}

// 0x2ce590: the values, then the other matrix's flag
Matrix::Matrix(const Matrix &other)
{
    Set(other.m);
    m_bIdentity = other.m_bIdentity;
}

// 0x2ce58c
Matrix::Matrix(float *values)
{
    Set(values);
}

// 0x2cde78: the game writes every converted value to the first element, so only the last one is kept and the rest
// of the matrix (and the flag) is left unset
Matrix::Matrix(const double *values)
{
    for (int i = 0; i < 16; i++)
        m[0] = (float)values[i];
}

// 0x2ce38c: result = a * b (rows of a times columns of b); a or b being the identity gives the other one's values
void Matrix::Multiply(const Matrix &a, const Matrix &b, Matrix &result)
{
    if (a.m_bIdentity) {
        result.Set(b.m);
        return;
    }
    if (b.m_bIdentity) {
        result.Set(a.m);
        return;
    }
    float values[16];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            float sum = b.m[4 + j] * a.m[i * 4 + 1];
            sum = std::fma(b.m[j], a.m[i * 4], sum);
            sum = std::fma(b.m[8 + j], a.m[i * 4 + 2], sum);
            sum = std::fma(b.m[12 + j], a.m[i * 4 + 3], sum);
            values[i * 4 + j] = sum;
        }
    }
    result.Set(values);
}

// 0x2ceb90: as Multiply, but the identity cases copy the whole matrix with its flag
void Matrix::MultiplyProj(const Matrix &a, const Matrix &b, Matrix &result)
{
    if (a.m_bIdentity) {
        result = b;
        return;
    }
    if (b.m_bIdentity) {
        result = a;
        return;
    }
    const float *av = a.GetValues();
    const float *bv = b.GetValues();
    float values[16];
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < 4; j++) {
            float sum = bv[4 + j] * av[i * 4 + 1];
            sum = std::fma(bv[j], av[i * 4], sum);
            sum = std::fma(bv[8 + j], av[i * 4 + 2], sum);
            sum = std::fma(bv[12 + j], av[i * 4 + 3], sum);
            values[i * 4 + j] = sum;
        }
    }
    result.Set(values);
}

// 0x2d2dd0: the rotation between the two is worked out and applied, but the result is then reset to the identity,
// so only the position is interpolated
void Matrix::Interpolate(Matrix &a, Matrix &b, const float &t, Matrix &result)
{
    Vector3 positionA = a.GetPosition();
    Vector3 positionB = b.GetPosition();
    a.SetPosition(Vector3::ZERO);
    b.SetPosition(Vector3::ZERO);
    Matrix between(a);
    between.Transpose();
    Multiply(b, between, between);
    Vector3 axis(0.0f, 0.0f, 0.0f);
    float angle;
    between.ToAxisAngle(axis, angle);
    Matrix rotation;
    float partAngle = angle * t;
    rotation.FromAxisAngle(axis, partAngle);
    Multiply(rotation, a, result);
    a.SetPosition(positionA);
    b.SetPosition(positionB);
    Vector3 offset = positionB - positionA;
    positionB = positionA + offset * t;
    result.SetIdentityValues();
    result.SetPosition(positionB);
}

// 0x2ce880
float *Matrix::GetValues() const
{
    return (float *)m;
}

// 0x2ce878
bool Matrix::IsIdentity() const
{
    return m_bIdentity;
}

// 0x2cf11c: a whole row of the rotation part with every square under 1e-8
bool Matrix::IsZeroScale() const
{
    for (int row = 0; row < 3; row++) {
        bool zero = true;
        for (int i = 0; i < 3 && zero; i++)
            zero = m[row * 4 + i] * m[row * 4 + i] < 1e-08f;
        if (zero)
            return true;
    }
    return false;
}

// 0x2cf1cc: only the first 15 values are compared
bool Matrix::Compare(const Matrix &other, float tolerance) const
{
    bool same = false;
    for (int i = 0; i < 15; i++) {
        float d = m[i] - other.m[i];
        same = -tolerance < d && d < tolerance;
        if (!same)
            break;
    }
    return same;
}

// 0x2ce340
void Matrix::Set(const float *values)
{
    memcpy(m, values, 64);
    m_bIdentity = memcmp(m, IDENTITY.GetValues(), 64) == 0;
}

// 0x2cde98
void Matrix::SetIdentityValues()
{
    memset(m, 0, 64);
    m[10] = 1.0f;
    m_bIdentity = true;
    m[15] = 1.0f;
    m[5] = 1.0f;
    m[0] = 1.0f;
}

// 0x2cd890
void Matrix::Transpose()
{
    if (m_bIdentity)
        return;
    for (int i = 0; i < 4; i++) {
        for (int j = 0; j < i; j++) {
            float value = m[i + j * 4];
            m[i + j * 4] = m[i * 4 + j];
            m[i * 4 + j] = value;
        }
    }
}

// 0x2cd934: expanded by products of pairs, in the game's order
float Matrix::Determinant()
{
    if (m_bIdentity)
        return 1.0f;
    float m2m7 = m[2] * m[7], m3m6 = m[3] * m[6], m3m5 = m[3] * m[5], m3m4 = m[3] * m[4], m2m4 = m[2] * m[4];
    float m1m7 = m[1] * m[7], m2m5 = m[2] * m[5], m1m6 = m[1] * m[6], m0m7 = m[0] * m[7], m0m6 = m[0] * m[6];
    float m0m5 = m[0] * m[5], m1m4 = m[1] * m[4];
    float d = -(m2m7 * m[9] * m[12]);
    d = std::fma(m3m6 * m[9], m[12], d);
    d = std::fma(-(m3m5 * m[10]), m[12], d);
    d = std::fma(m1m7 * m[10], m[12], d);
    d = std::fma(m2m5 * m[11], m[12], d);
    d = std::fma(-(m1m6 * m[11]), m[12], d);
    d = std::fma(-(m3m6 * m[8]), m[13], d);
    d = std::fma(m2m7 * m[8], m[13], d);
    d = std::fma(m3m4 * m[10], m[13], d);
    d = std::fma(-(m0m7 * m[10]), m[13], d);
    d = std::fma(-(m2m4 * m[11]), m[13], d);
    d = std::fma(m0m6 * m[11], m[13], d);
    d = std::fma(m3m5 * m[8], m[14], d);
    d = std::fma(-(m1m7 * m[8]), m[14], d);
    d = std::fma(-(m3m4 * m[9]), m[14], d);
    d = std::fma(m0m7 * m[9], m[14], d);
    d = std::fma(m1m4 * m[11], m[14], d);
    d = std::fma(-(m0m5 * m[11]), m[14], d);
    d = std::fma(-(m2m5 * m[8]), m[15], d);
    d = std::fma(m1m6 * m[8], m[15], d);
    d = std::fma(m2m4 * m[9], m[15], d);
    d = std::fma(-(m0m6 * m[9]), m[15], d);
    d = std::fma(-(m1m4 * m[10]), m[15], d);
    d = std::fma(m0m5 * m[10], m[15], d);
    return d;
}

// 0x2cdaa4: the adjugate over the determinant; a determinant of 0 leaves the adjugate
void Matrix::Invert()
{
    if (m_bIdentity)
        return;
    float a[16];
    for (int i = 0; i < 16; i++)
        a[i] = m[i];
    float det = Determinant();
    float m6m11 = a[6] * a[11], m7m10 = a[7] * a[10], m5m11 = a[5] * a[11], m7m9 = a[7] * a[9], m6m9 = a[6] * a[9];
    float m5m10 = a[5] * a[10], m3m9 = a[3] * a[9], m1m11 = a[1] * a[11], m3m6 = a[3] * a[6], m3m5 = a[3] * a[5];
    float m1m7 = a[1] * a[7], m1m6 = a[1] * a[6], m2m11 = a[2] * a[11], m2m9 = a[2] * a[9], m2m5 = a[2] * a[5];
    float m3m10 = a[3] * a[10], m1m10 = a[1] * a[10], m7m8 = a[7] * a[8], m2m7 = a[2] * a[7], m4m11 = a[4] * a[11];
    float m6m8 = a[6] * a[8], m0m7 = a[0] * a[7], m0m6 = a[0] * a[6], m4m10 = a[4] * a[10], m3m8 = a[3] * a[8];
    float m3m4 = a[3] * a[4], m0m11 = a[0] * a[11], m2m8 = a[2] * a[8], m2m4 = a[2] * a[4], m0m10 = a[0] * a[10];
    float m5m8 = a[5] * a[8], m0m5 = a[0] * a[5], m4m9 = a[4] * a[9], m1m4 = a[1] * a[4], m0m9 = a[0] * a[9];
    float m1m8 = a[1] * a[8];
    float r;
    r = std::fma(m6m11, a[13], -(m7m10 * a[13]));
    r = std::fma(m7m9, a[14], r);
    r = std::fma(-m5m11, a[14], r);
    r = std::fma(-m6m9, a[15], r);
    m[0] = std::fma(m5m10, a[15], r);
    r = std::fma(m3m10, a[13], -(m2m11 * a[13]));
    r = std::fma(-m3m9, a[14], r);
    r = std::fma(m1m11, a[14], r);
    r = std::fma(m2m9, a[15], r);
    m[1] = std::fma(-m1m10, a[15], r);
    r = std::fma(m2m7, a[13], -(m3m6 * a[13]));
    r = std::fma(m3m5, a[14], r);
    r = std::fma(-m1m7, a[14], r);
    r = std::fma(-m2m5, a[15], r);
    m[2] = std::fma(m1m6, a[15], r);
    r = std::fma(m3m6, a[9], -(m2m7 * a[9]));
    r = std::fma(-m3m5, a[10], r);
    r = std::fma(m1m7, a[10], r);
    r = std::fma(m2m5, a[11], r);
    m[3] = std::fma(-m1m6, a[11], r);
    r = std::fma(m7m10, a[12], -(m6m11 * a[12]));
    r = std::fma(-m7m8, a[14], r);
    r = std::fma(m4m11, a[14], r);
    r = std::fma(m6m8, a[15], r);
    m[4] = std::fma(-m4m10, a[15], r);
    r = std::fma(m2m11, a[12], -(m3m10 * a[12]));
    r = std::fma(m3m8, a[14], r);
    r = std::fma(-m0m11, a[14], r);
    r = std::fma(-m2m8, a[15], r);
    m[5] = std::fma(m0m10, a[15], r);
    r = std::fma(m3m6, a[12], -(m2m7 * a[12]));
    r = std::fma(-m3m4, a[14], r);
    r = std::fma(m0m7, a[14], r);
    r = std::fma(m2m4, a[15], r);
    m[6] = std::fma(-m0m6, a[15], r);
    r = std::fma(m2m7, a[8], -(m3m6 * a[8]));
    r = std::fma(m3m4, a[10], r);
    r = std::fma(-m0m7, a[10], r);
    r = std::fma(-m2m4, a[11], r);
    m[7] = std::fma(m0m6, a[11], r);
    r = std::fma(m5m11, a[12], -(m7m9 * a[12]));
    r = std::fma(m7m8, a[13], r);
    r = std::fma(-m4m11, a[13], r);
    r = std::fma(-m5m8, a[15], r);
    m[8] = std::fma(m4m9, a[15], r);
    r = std::fma(m3m5, a[8], -(m1m7 * a[8]));
    r = std::fma(-m3m4, a[9], r);
    r = std::fma(m0m7, a[9], r);
    r = std::fma(m1m4, a[11], r);
    m[11] = std::fma(-m0m5, a[11], r);
    float m1m6m12 = m1m6 * a[12];
    r = std::fma(m3m9, a[12], -(m1m11 * a[12]));
    r = std::fma(-m3m8, a[13], r);
    r = std::fma(m0m11, a[13], r);
    r = std::fma(m1m8, a[15], r);
    m[9] = std::fma(-m0m9, a[15], r);
    r = std::fma(m1m7, a[12], -(m3m5 * a[12]));
    r = std::fma(m3m4, a[13], r);
    r = std::fma(-m0m7, a[13], r);
    r = std::fma(-m1m4, a[15], r);
    m[10] = std::fma(m0m5, a[15], r);
    r = std::fma(m6m9, a[12], -(m5m10 * a[12]));
    r = std::fma(-m6m8, a[13], r);
    r = std::fma(m4m10, a[13], r);
    r = std::fma(m5m8, a[14], r);
    m[12] = std::fma(-m4m9, a[14], r);
    r = std::fma(m1m10, a[12], -(m2m9 * a[12]));
    r = std::fma(m2m8, a[13], r);
    r = std::fma(-m0m10, a[13], r);
    r = std::fma(-m1m8, a[14], r);
    m[13] = std::fma(m0m9, a[14], r);
    r = std::fma(m2m5, a[12], -m1m6m12);
    r = std::fma(-m2m4, a[13], r);
    r = std::fma(m0m6, a[13], r);
    r = std::fma(m1m4, a[14], r);
    m[14] = std::fma(-m0m5, a[14], r);
    r = std::fma(m1m6, a[8], -(m2m5 * a[8]));
    r = std::fma(m2m4, a[9], r);
    r = std::fma(-m0m6, a[9], r);
    r = std::fma(-m1m4, a[10], r);
    m[15] = std::fma(m0m5, a[10], r);
    if (det == 0.0f)
        return;
    for (int i = 0; i < 16; i++)
        m[i] = m[i] / det;
}

// 0x2ce728
Matrix Matrix::Inverse()
{
    if (m_bIdentity)
        return Matrix(*this);
    Matrix inverse(*this);
    inverse.Invert();
    return Matrix(inverse);
}

// 0x2cdfbc: also sets the last value to 1
void Matrix::SetPosition(float x, float y, float z)
{
    m[12] = x;
    m_bIdentity = false;
    m[13] = y;
    m[14] = z;
    m[15] = 1.0f;
}

// 0x2cdfd8
void Matrix::SetPosition(const Vector3 &position)
{
    SetPosition(position.x, position.y, position.z);
}

// 0x2cdfe8
Vector3 Matrix::GetPosition() const
{
    return Vector3(m[12], m[13], m[14]);
}

// 0x2ce008
void Matrix::GetPositionInPlace(Vector3 &position) const
{
    position.x = m[12];
    position.y = m[13];
    position.z = m[14];
}

// 0x2cef38: on the identity this becomes a translation; otherwise translation * this
void Matrix::Translate(float x, float y, float z)
{
    if (m_bIdentity) {
        Set(IDENTITY.GetValues());
        SetPosition(x, y, z);
        return;
    }
    Matrix translation;
    translation.SetPosition(x, y, z);
    Multiply(translation, *this, *this);
}

// 0x2cefcc
void Matrix::Translate(const Vector3 &offset)
{
    Translate(offset.x, offset.y, offset.z);
}

// 0x2cefdc
void Matrix::MoveForward(const float &distance)
{
    Translate(0.0f, 0.0f, distance);
}

// 0x2ceef8
void Matrix::ApplyPosition(Vector3 &v) const
{
    if (m_bIdentity)
        return;
    v.x = v.x + m[12];
    v.y = v.y + m[13];
    v.z = v.z + m[14];
}

// 0x2cf0a0: scale * this, so it multiplies the scaling already there
void Matrix::SetScaling(float x, float y, float z)
{
    Matrix scale;
    scale.m_bIdentity = false;
    m_bIdentity = false;
    scale.m[0] = x;
    scale.m[5] = y;
    scale.m[10] = z;
    Multiply(scale, *this, *this);
}

// 0x2cf100
void Matrix::SetScaling(const Vector3 &scaling)
{
    SetScaling(scaling.x, scaling.y, scaling.z);
}

// 0x2cf110
void Matrix::SetScaling(float scaling)
{
    SetScaling(scaling, scaling, scaling);
}

// 0x2d37b8: the lengths of the first three rows
Vector3 Matrix::GetScaling() const
{
    if (m_bIdentity)
        return Vector3::UNIT;
    Vector3 row(m);
    float sx = row.Length();
    row = Vector3(m + 4);
    float sy = row.Length();
    row = Vector3(m + 8);
    float sz = row.Length();
    return Vector3(sx, sy, sz);
}

// 0x2d372c
void Matrix::GetScalingInPlace(Vector3 &scaling) const
{
    if (m_bIdentity) {
        scaling = Vector3::UNIT;
        return;
    }
    Vector3 row(m);
    scaling.x = row.Length();
    row = Vector3(m + 4);
    scaling.y = row.Length();
    row = Vector3(m + 8);
    scaling.z = row.Length();
}

// 0x2ce1a8: an angle under 1e-5 keeps the identity; only the rotation part is written
void Matrix::RotateX(float angle)
{
    if (m_bIdentity && std::fabs(angle) < 1e-05f)
        return;
    m[0] = 1.0f;
    m[8] = 0.0f;
    m[2] = 0.0f;
    m[4] = 0.0f;
    m[1] = 0.0f;
    float c = cosf(angle);
    m[5] = c;
    float s = sinf(angle);
    m_bIdentity = false;
    m[9] = s;
    m[10] = c;
    m[6] = -s;
}

// 0x2ce230
void Matrix::RotateY(float angle)
{
    if (m_bIdentity && std::fabs(angle) < 1e-05f)
        return;
    float c = cosf(angle);
    m[0] = c;
    m[1] = 0.0f;
    float s = sinf(angle);
    m_bIdentity = false;
    m[2] = s;
    m[5] = 1.0f;
    m[4] = 0.0f;
    m[6] = 0.0f;
    m[9] = 0.0f;
    m[8] = -s;
    m[10] = c;
}

// 0x2ce2bc
void Matrix::RotateZ(float angle)
{
    if (m_bIdentity && std::fabs(angle) < 1e-05f)
        return;
    float c = cosf(angle);
    m[0] = c;
    float s = sinf(angle);
    m_bIdentity = false;
    m[4] = s;
    m[5] = c;
    m[1] = -s;
    m[10] = 1.0f;
    m[2] = 0.0f;
    m[6] = 0.0f;
    m[8] = 0.0f;
    m[9] = 0.0f;
}

// 0x2d019c: the whole matrix becomes the rotation
void Matrix::RotateAxis(Vector3 &axis, float angle)
{
    float half = angle * 0.5f;
    float c = cosf(half);
    float s = sinf(half);
    Quaternion rotation(s * axis.x, s * axis.y, s * axis.z, c);
    *this = rotation.ToMatrix();
}

// 0x2cf280: from a cosine and sine; the whole matrix is written
void Matrix::RotateAxisEx(const Vector3 &axis, float c, float s)
{
    float t = 1.0f - c;
    float ax = axis.x, ay = axis.y, az = axis.z;
    float sx = s * ax, sy = s * ay, sz = s * az;
    float tx = t * ax, ty = t * ay, tz = t * az;
    m[0] = std::fma(tx, ax, c);
    m[4] = std::fma(tx, ay, -sz);
    m[1] = std::fma(tx, ay, sz);
    m[8] = std::fma(tx, az, sy);
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[2] = std::fma(tx, az, -sy);
    m[5] = std::fma(ty, axis.y, c);
    m[9] = std::fma(ty, az, -sx);
    m[6] = std::fma(ty, az, sx);
    m_bIdentity = false;
    m[14] = 0.0f;
    m[10] = std::fma(tz, axis.z, c);
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[11] = 0.0f;
    m[15] = 1.0f;
}

// 0x2cf324
void Matrix::RotateAxisEx(Vector3 &axis, float angle)
{
    float c = cosf(angle);
    float s = sinf(angle);
    RotateAxisEx((const Vector3 &)axis, c, s);
}

// 0x2cdec8: starts from the identity and leaves the identity flag set
void Matrix::FromAxisAngle(Vector3 &axis, const float &angle)
{
    SetIdentityValues();
    float a = angle;
    float c = cosf(a);
    float s = sinf(a);
    float t = 1.0f - c;
    m[0] = std::fma(axis.x * axis.x, t, c);
    m[5] = std::fma(axis.y * axis.y, t, c);
    m[10] = std::fma(axis.z * axis.z, t, c);
    float xy = axis.x * axis.y;
    float sz = s * axis.z;
    m[4] = std::fma(xy, t, sz);
    m[1] = std::fma(xy, t, -sz);
    float xz = axis.x * axis.z;
    float sy = s * axis.y;
    m[8] = std::fma(xz, t, -sy);
    m[2] = std::fma(xz, t, sy);
    float sx = s * axis.x;
    float yz = axis.y * axis.z;
    m[9] = std::fma(yz, t, sx);
    m[6] = std::fma(yz, t, -sx);
}

// 0x2d228c: within 0.001 of symmetric is no rotation (axis Z) or a half turn; the axis is not normalised
void Matrix::ToAxisAngle(Vector3 &axis, float &angle)
{
    axis = Vector3::UNIT_Z;
    angle = 0.0f;
    const float epsilon = 0.001f;
    if (std::fabs(m[1] - m[4]) < epsilon && std::fabs(m[2] - m[8]) < epsilon && std::fabs(m[6] - m[9]) < epsilon) {
        if (std::fabs(m[1] + m[4]) < epsilon && std::fabs(m[2] + m[8]) < epsilon && std::fabs(m[6] + m[9]) < epsilon &&
            std::fabs(m[0] + m[5] + m[10] - 3.0f) < epsilon)
            return;
        angle = 3.14159274f;
        float xx = (m[0] + 1.0f) * 0.5f;
        float yy = (m[5] + 1.0f) * 0.5f;
        float zz = (m[10] + 1.0f) * 0.5f;
        float xy = (m[1] + m[4]) * 0.25f;
        float xz = (m[2] + m[8]) * 0.25f;
        if (xx > yy && xx > zz) {
            if (xx < epsilon) {
                axis.x = 0.0f;
                axis.y = 0.7071f;
                axis.z = 0.7071f;
            } else {
                float x = sqrtf(xx);
                axis.x = x;
                axis.y = xy / x;
                axis.z = xz / x;
            }
            return;
        }
        float yz = (m[6] + m[9]) * 0.25f;
        if (yy > zz) {
            if (yy < epsilon) {
                axis.y = 0.0f;
                axis.x = 0.7071f;
                axis.z = 0.7071f;
            } else {
                float y = sqrtf(yy);
                axis.x = xy / y;
                axis.y = y;
                axis.z = yz / y;
            }
        } else {
            if (zz < epsilon) {
                axis.z = 0.0f;
                axis.x = 0.7071f;
                axis.y = 0.7071f;
            } else {
                float z = sqrtf(zz);
                axis.x = xz / z;
                axis.y = yz / z;
                axis.z = z;
            }
        }
        return;
    }
    float dx = m[2] - m[8], dy = m[9] - m[6], dz = m[4] - m[1];
    float s = sqrtf(std::fma(dz, dz, std::fma(dy, dy, dx * dx)));
    if (std::fabs(s) < epsilon)
        s = 1.0f;
    angle = acosf((m[0] + m[5] + m[10] - 1.0f) * 0.5f);
    axis.x = (m[9] - m[6]) / s;
    axis.y = (m[2] - m[8]) / s;
    axis.z = (m[4] - m[1]) / s;
}

// 0x2cefec: X * Y * Z; the position is kept
void Matrix::SetAngles(const float &x, const float &y, const float &z)
{
    Matrix rx;
    rx.RotateX(x);
    Matrix ry;
    ry.RotateY(y);
    Matrix rz;
    rz.RotateZ(z);
    Multiply(rx, ry, rx);
    Multiply(rx, rz, rx);
    SetRotation(rx);
}

// 0x2ce5c0
void Matrix::GetAngles(float &x, float &y, float &z) const
{
    if (m_bIdentity) {
        z = 0.0f;
        y = 0.0f;
        x = 0.0f;
        return;
    }
    z = 0.0f;
    y = 0.0f;
    x = 0.0f;
    Matrix t(*this);
    t.Transpose();
    y = -asinf(t.m[2]);
    float c = cosf(y);
    if (std::fabs(c) > 1e-05f) {
        x = -atan2f(-t.m[6] / c, t.m[10] / c);
        z = atan2f(-t.m[1] / c, t.m[0] / c);
    } else {
        x = 0.0f;
        z = atan2f(t.m[4], t.m[5]);
    }
}

// 0x2ce6b0
float Matrix::GetRotateX()
{
    float x, y, z;
    GetAngles(x, y, z);
    return x;
}

// 0x2ce700
float Matrix::GetRotateY()
{
    float x, y, z;
    GetAngles(x, y, z);
    return y;
}

// 0x2ce6d8
float Matrix::GetRotateZ()
{
    float x, y, z;
    GetAngles(x, y, z);
    return z;
}

// 0x2ce840: the 3x3 rotation part
void Matrix::SetRotation(const Matrix &other)
{
    m_bIdentity = false;
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++)
            m[row * 4 + col] = other.m[row * 4 + col];
    }
}

// 0x2cf20c
void Matrix::SetSystem(const Vector3 &right, const Vector3 &up, const Vector3 &direction)
{
    m[0] = right.x;
    m[1] = right.y;
    m[3] = 0.0f;
    m[2] = right.z;
    m[4] = up.x;
    m[5] = up.y;
    m[7] = 0.0f;
    m[6] = up.z;
    m[8] = direction.x;
    m[9] = direction.y;
    m_bIdentity = false;
    m[11] = 0.0f;
    m[12] = 0.0f;
    m[13] = 0.0f;
    m[14] = 0.0f;
    m[10] = direction.z;
    m[15] = 1.0f;
}

// 0x2d41f8: right = up ^ direction, up = direction ^ right, both normalised; up is turned to point upwards
void Matrix::SetDirection(const Vector3 &direction, const Vector3 &up)
{
    Vector3 right = up;
    right ^= direction;
    right.Normalise();
    Vector3 newUp = direction;
    newUp ^= right;
    newUp.Normalise();
    if (newUp.y < 0.0f)
        newUp *= -1.0f;
    m[0] = right.x;
    m[1] = right.y;
    m[2] = right.z;
    m[4] = newUp.x;
    m[5] = newUp.y;
    m[6] = newUp.z;
    m[8] = direction.x;
    m[9] = direction.y;
    m_bIdentity = false;
    m[10] = direction.z;
}

// 0x2d42e4: Y up, or Z up for a direction too close to Y
void Matrix::SetDirection(const Vector3 &direction)
{
    Vector3 up = Vector3::UNIT_Y;
    if (std::fabs(direction * up) > 0.99999f)
        up = Vector3::UNIT_Z;
    SetDirection(direction, up);
}

// 0x2d386c
void Matrix::SetUp(const Vector3 &up)
{
    Vector3 scaling = GetScaling();
    m[4] = up.x;
    m[5] = up.y;
    m[6] = up.z;
    SetScaling(scaling);
}

// 0x2ce780: Z for the identity
Vector3 Matrix::GetDirection() const
{
    if (m_bIdentity)
        return Vector3::UNIT_Z;
    return Vector3(m[8], m[9], m[10]);
}

// 0x2d2544
void Matrix::GetDirectionInPlace(Vector3 &direction) const
{
    if (m_bIdentity) {
        direction = Vector3::UNIT_Z;
        return;
    }
    direction.x = m[8];
    direction.y = m[9];
    direction.z = m[10];
}

// 0x2ce7c8: Z for the identity too
Vector3 Matrix::GetUp()
{
    if (m_bIdentity)
        return Vector3::UNIT_Z;
    return Vector3(m[4], m[5], m[6]);
}

// 0x2ce810: Z for the identity too
Vector3 Matrix::GetRight()
{
    if (m_bIdentity)
        return Vector3::UNIT_Z;
    return Vector3(m[0], m[1], m[2]);
}

// 0x2d443c
bool Matrix::Allign(const Vector3 &from, const Vector3 &to, _tAllignStats *stats)
{
    Vector3 a = from;
    Vector3 b = to;
    a.Normalise();
    b.Normalise();
    return AllignNormalised(a, b, stats);
}

// 0x2d3cb0: false (and nothing changed) for parallel vectors
bool Matrix::AllignNormalised(const Vector3 &from, const Vector3 &to, _tAllignStats *stats)
{
    Vector3 axis = from ^ to;
    float length = axis.Length();
    if ((double)length < 0.001)
        return false;
    axis /= length;
    allignNormalisedWithA(from, to, axis, stats);
    return true;
}

// 0x2d324c: the rotation about the axis by the angle between the two; the opposite turn is taken when it brings
// "from" closer to "to"
void Matrix::allignNormalisedWithA(const Vector3 &from, const Vector3 &to, const Vector3 &axis, _tAllignStats *stats)
{
    float c = from * to;
    if (c < -1.0f)
        c = -1.0f;
    else if (c > 1.0f)
        c = 1.0f;
    float s = sqrtf(std::fma(-c, c, 1.0f));
    float t = 1.0f - c;
    float ax = axis.x, ay = axis.y, az = axis.z;
    float tx = t * ax, ty = t * ay;
    float sx = s * ax, sy = s * ay, sz = s * az;
    float m0 = std::fma(tx, ax, c);
    float m8 = std::fma(tx, az, sy);
    float m4 = std::fma(tx, ay, -sz);
    float m1 = std::fma(tx, ay, sz);
    float m9 = std::fma(ty, az, -sx);
    float m2 = std::fma(tx, az, -sy);
    float m6 = std::fma(ty, az, sx);
    m[0] = m0;
    m[8] = m8;
    m[4] = m4;
    m[1] = m1;
    m[12] = 0.0f;
    m[9] = m9;
    m[13] = 0.0f;
    m[2] = m2;
    m[6] = m6;
    m[5] = std::fma(ty, axis.y, c);
    float tz = t * az;
    m_bIdentity = false;
    m[10] = std::fma(tz, axis.z, c);
    m[14] = 0.0f;
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[11] = 0.0f;
    m[15] = 1.0f;
    Matrix opposite(m);
    opposite.m[4] = m1;
    opposite.m_bIdentity = false;
    opposite.m[8] = m2;
    opposite.m[6] = m9;
    opposite.m[2] = m8;
    opposite.m[1] = m4;
    opposite.m[9] = m6;
    Vector3 turned = *this * from;
    Vector3 turnedOpposite = opposite * from;
    float closeness = turned * to;
    if (closeness < turnedOpposite * to) {
        if (stats != nullptr) {
            stats->m_bInverted = 1;
            stats->m_fCos = c;
            stats->m_fSin = -s;
        }
        *this = opposite;
    } else if (stats != nullptr) {
        stats->m_bInverted = 0;
        stats->m_fCos = c;
        stats->m_fSin = s;
    }
}

// 0x2d3d40: lines up the X and Z axes in two turns; parallel axes give the identity or a half turn
void Matrix::AllignSysNormalisedXZ(const Vector3 &xFrom, const Vector3 &zFrom, const Vector3 &xTo, const Vector3 &zTo)
{
    Matrix first;
    Matrix second;
    if (first.AllignNormalised(zFrom, zTo, nullptr)) {
        Vector3 turned = first * xFrom;
        second.allignNormalisedWithA(turned, xTo, zTo, nullptr);
        Multiply(first, second, *this);
    } else if (first.AllignNormalised(xFrom, xTo, nullptr)) {
        Vector3 turned = first * zFrom;
        second.allignNormalisedWithA(turned, zTo, xTo, nullptr);
        Multiply(first, second, *this);
    } else if (zFrom * zTo > 0.0f) {
        SetIdentityValues();
    } else {
        Vector3 axis = xFrom ^ zFrom;
        RotateAxisEx(axis, -0.999999f, 0.0f);
    }
}

// 0x2d4e84
void Matrix::AllignSysNormalisedYZ(const Vector3 &yFrom, const Vector3 &zFrom, const Vector3 &yTo, const Vector3 &zTo)
{
    Vector3 xFrom(0.0f, 0.0f, 0.0f);
    Vector3::_XFromYZ(yFrom, zFrom, xFrom);
    Vector3 xTo(0.0f, 0.0f, 0.0f);
    Vector3::_XFromYZ(yTo, zTo, xTo);
    AllignSysNormalisedXZ(xFrom, zFrom, xTo, zTo);
}

// 0x2ce024: the last value is set to 1 (glFrustum has 0 there)
void Matrix::SetFrustum(float left, float right, float bottom, float top, float zNear, float zFar)
{
    m_bIdentity = false;
    float width = right - left;
    float height = top - bottom;
    float near2 = zNear + zNear;
    float depth = zFar - zNear;
    m[8] = (right + left) / width;
    m[0] = near2 / width;
    m[9] = (top + bottom) / height;
    m[5] = near2 / height;
    m[4] = 0.0f;
    m[12] = 0.0f;
    m[1] = 0.0f;
    m[13] = 0.0f;
    m[2] = 0.0f;
    m[6] = 0.0f;
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[10] = -(zFar + zNear) / depth;
    m[11] = -1.0f;
    m[15] = 1.0f;
    m[14] = zFar * -2.0f * zNear / depth;
}

// 0x2ce0bc
void Matrix::SetPerspective(float fovY, float aspect, float zNear, float zFar)
{
    float top = tanf(fovY * 0.5f) * zNear;
    float left = -(aspect * top);
    SetFrustum(left, -left, -top, top, zNear, zFar);
}

// 0x2ce114
void Matrix::SetOrtho(float left, float right, float bottom, float top, float zNear, float zFar)
{
    m_bIdentity = false;
    float width = right - left;
    float height = top - bottom;
    float depth = zFar - zNear;
    m[0] = 2.0f / width;
    m[12] = -(right + left) / width;
    m[4] = 0.0f;
    m[8] = 0.0f;
    m[1] = 0.0f;
    m[5] = 2.0f / height;
    m[9] = 0.0f;
    m[13] = -(top + bottom) / height;
    m[2] = 0.0f;
    m[6] = 0.0f;
    m[3] = 0.0f;
    m[7] = 0.0f;
    m[11] = 0.0f;
    m[10] = -2.0f / depth;
    m[15] = 1.0f;
    m[14] = -(zFar + zNear) / depth;
}

// 0x2ce884: the shadow matrix for a plane (a, b, c, d) and a light (x, y, z, w), transposed at the end
void Matrix::MakeProjectionOntoPlane(float *plane, float *light)
{
    float *v = GetValues();
    float dot = std::fma(light[3], plane[3], std::fma(light[2], plane[2], std::fma(light[0], plane[0], light[1] * plane[1])));
    for (int row = 0; row < 4; row++) {
        for (int col = 0; col < 4; col++) {
            if (row == col)
                v[col * 4 + row] = std::fma(-plane[row], light[col], dot);
            else
                v[col * 4 + row] = -(plane[row] * light[col]);
        }
    }
    m_bIdentity = false;
    Transpose();
}

// 0x2d1278: x and y divided by w
Vector2 Matrix::multiply(const Vector2 &v) const
{
    if (m_bIdentity)
        return Vector2(v.x, v.y);
    float y = std::fma(m[1], v.x, v.y * m[5]) + m[13];
    float x = std::fma(m[0], v.x, v.y * m[4]) + m[12];
    float w = std::fma(m[3], v.x, v.y * m[7]) + m[15];
    Vector2 point(x, y);
    return point * (1.0f / w);
}

// 0x2d5114: the point with w = 1, w kept
Vector4 Matrix::multiply(const Vector3 &v) const
{
    if (m_bIdentity)
        return Vector4(v);
    float x = std::fma(m[8], v.z, std::fma(m[0], v.x, v.y * m[4])) + m[12];
    float y = std::fma(m[9], v.z, std::fma(m[1], v.x, v.y * m[5])) + m[13];
    float z = std::fma(m[10], v.z, std::fma(m[2], v.x, v.y * m[6])) + m[14];
    float w = std::fma(m[11], v.z, std::fma(m[3], v.x, v.y * m[7])) + m[15];
    return Vector4(x, y, z, w);
}

// 0x2d1314
Vector2 Matrix::TransformPoint(const Vector2 &v) const
{
    if (m_bIdentity)
        return Vector2(v.x, v.y);
    return multiply(v);
}

// 0x2d51dc: divided by w unless w squared is under 1e-5
Vector3 Matrix::TransformPoint(const Vector3 &v) const
{
    if (m_bIdentity)
        return Vector3(v.x, v.y, v.z);
    Vector4 p = multiply(v);
    if (p.w * p.w > 1e-05f)
        return Vector3(p.x / p.w, p.y / p.w, p.z / p.w);
    return Vector3(p.x, p.y, p.z);
}

// 0x2d531c
void Matrix::TransformPointInPlace(const Vector3 &v, Vector3 &result) const
{
    if (m_bIdentity) {
        result.x = v.x;
        result.y = v.y;
        result.z = v.z;
        return;
    }
    Vector4 p = multiply(v);
    if (p.w * p.w > 1e-05f) {
        result.x = p.x / p.w;
        result.y = p.y / p.w;
        result.z = p.z / p.w;
    } else {
        result.x = p.x;
        result.y = p.y;
        result.z = p.z;
    }
}

// 0x2cead8
void Matrix::TransformPoint2f(float *v, float *result)
{
    if (m_bIdentity) {
        result[0] = v[0];
        result[1] = v[1];
        return;
    }
    float w = std::fma(m[3], v[0], v[1] * m[7]) + m[15];
    result[0] = (std::fma(m[0], v[0], v[1] * m[4]) + m[12]) / w;
    result[1] = (std::fma(m[1], v[0], v[1] * m[5]) + m[13]) / w;
}

// 0x2d3510: only x is transformed; all three are divided by w
Vector3 Matrix::TransformPointX(const Vector3 &v) const
{
    Vector3 result(v.x, v.y, v.z);
    result.x = std::fma(m[8], v.z, std::fma(m[0], v.x, v.y * m[4])) + m[12];
    result /= std::fma(m[11], v.z, std::fma(m[3], v.x, v.y * m[7])) + m[15];
    return result;
}

// 0x2d35ac
Vector3 Matrix::TransformPointY(const Vector3 &v) const
{
    Vector3 result(v.x, v.y, v.z);
    result.y = std::fma(m[9], v.z, std::fma(m[1], v.x, v.y * m[5])) + m[13];
    result /= std::fma(m[11], v.z, std::fma(m[3], v.x, v.y * m[7])) + m[15];
    return result;
}

// 0x2d3648
Vector3 Matrix::TransformPointZ(const Vector3 &v) const
{
    Vector3 result(v.x, v.y, v.z);
    result.z = std::fma(m[10], v.z, std::fma(m[2], v.x, v.y * m[6])) + m[14];
    result /= std::fma(m[11], v.z, std::fma(m[3], v.x, v.y * m[7])) + m[15];
    return result;
}

// 0x2d53ac: the point less the translation, normalised
Vector3 Matrix::TransformNormal(const Vector3 &v) const
{
    if (m_bIdentity)
        return Vector3(v.x, v.y, v.z);
    Vector3 point(0.0f, 0.0f, 0.0f);
    TransformPointInPlace(v, point);
    Vector4 origin(m[12], m[13], m[14], m[15]);
    if (origin.w * origin.w > 1e-05f) {
        point.x = point.x - origin.x / origin.w;
        point.y = point.y - origin.y / origin.w;
        point.z = point.z - origin.z / origin.w;
    } else {
        point.x = point.x - origin.x;
        point.y = point.y - origin.y;
        point.z = point.z - origin.z;
    }
    point.Normalise();
    return point;
}

// 0x2cd8e0
float Matrix::ExtractPointZ(const Vector3 &v) const
{
    float z = std::fma(m[10], v.z, std::fma(m[2], v.x, v.y * m[6])) + m[14];
    float w = std::fma(m[11], v.z, std::fma(m[3], v.x, v.y * m[7])) + m[15];
    return z / w;
}

// 0x2d30e0: rotated (no translation) and divided by the last value
void Matrix::ApplySysNoMove(Vector3 &v) const
{
    if (m_bIdentity)
        return;
    float y = std::fma(m[9], v.z, std::fma(m[1], v.x, v.y * m[5]));
    float z = std::fma(m[10], v.z, std::fma(m[2], v.x, v.y * m[6]));
    float x = std::fma(m[8], v.z, std::fma(m[0], v.x, v.y * m[4]));
    Vector3 rotated(x, y, z);
    v = rotated / m[15];
}

// 0x2ceb50
Matrix &Matrix::operator=(const Matrix &other)
{
    if (this != &other) {
        memcpy(m, other.m, 64);
        m_bIdentity = other.m_bIdentity;
    }
    return *this;
}

// 0x2d3188: divided by the last value only, not by the point's w
Vector3 Matrix::operator*(const Vector3 &v) const
{
    if (m_bIdentity)
        return Vector3(v.x, v.y, v.z);
    float y = std::fma(m[9], v.z, std::fma(m[1], v.x, v.y * m[5])) + m[13];
    float z = std::fma(m[10], v.z, std::fma(m[2], v.x, v.y * m[6])) + m[14];
    float x = std::fma(m[8], v.z, std::fma(m[0], v.x, v.y * m[4])) + m[12];
    Vector3 point(x, y, z);
    return point / m[15];
}

// 0x2d54d8
Vector4 Matrix::operator*(const Vector4 &v) const
{
    if (m_bIdentity)
        return Vector4(v);
    float x = std::fma(m[12], v.w, std::fma(m[8], v.z, std::fma(m[0], v.x, v.y * m[4])));
    float y = std::fma(m[13], v.w, std::fma(m[9], v.z, std::fma(m[1], v.x, v.y * m[5])));
    float z = std::fma(m[14], v.w, std::fma(m[10], v.z, std::fma(m[2], v.x, v.y * m[6])));
    float w = std::fma(m[15], v.w, std::fma(m[11], v.z, std::fma(m[3], v.x, v.y * m[7])));
    return Vector4(x, y, z, w);
}

} }
