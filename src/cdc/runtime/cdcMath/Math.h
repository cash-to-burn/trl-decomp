#pragma once

#ifndef CDC_MATH_H
#define CDC_MATH_H

#include <cstdint>
#include <cmath>
#include <cfloat>

namespace cdc {

struct Vector3;

struct alignas(16) Vector {
    union {
        struct { float x, y, z, w; };
        float m[4];
    };

    // 0x0045f5f0 (PDB: 0x00460da0 / ?Len4@Vector@cdc@@QBEMXZ)
    inline float Len4() const
    {
        return std::sqrt(x * x + y * y + z * z + w * w);
    }

    // 0x00427650
    inline float Len3Squared() const
    {
        return x * x + y * y + z * z;
    }

    // 0x00427610 (PDB: 0x00428400 / ?Len2@Vector@cdc@@QBEMXZ)
    inline float Len2() const
    {
        return std::sqrt(x * x + y * y);
    }

    // 0x004125e0 (PDB: 0x004119b0)
    inline float Len3() const
    {
        return std::sqrt(Len3Squared());
    }

    // 0x005dec00 (PDB: 0x005e1630 / ?UnitVec2@Vector@cdc@@QBE?AVVector3@2@XZ)
    inline Vector3 UnitVec2() const;

    // 0x005deba0 (PDB: 0x005e15d0 / ?Normalize3@Vector@cdc@@QAEXXZ)
    inline void Normalize3()
    {
        const float lenSq = Len3Squared();
        if (lenSq > 0.0f) {
            const float invLen = 1.0f / std::sqrt(lenSq);
            x *= invLen;
            y *= invLen;
            z *= invLen;
        }
    }

    // 0x005dec50 (PDB: 0x005e1680 / ?UnitVec3@Vector@cdc@@QBE?AVVector3@2@XZ)
    inline Vector3 UnitVec3() const;

    inline Vector& operator+=(const Vector& rhs)
    {
        x += rhs.x;
        y += rhs.y;
        z += rhs.z;
        w += rhs.w;
        return *this;
    }

    // 0x0041af40 (PDB: 0x00419f10 / ??XVector@cdc@@QAEAAV01@M@Z)
    inline Vector& operator*=(float s)
    {
        x *= s;
        y *= s;
        z *= s;
        w *= s;
        return *this;
    }

    // 0x005dce50 (PDB: 0x005df880 / ?IsZero2@Vector@cdc@@QBE_NXZ)
    inline bool IsZero2() const
    {
        return x < 0.0001f && x > -0.0001f && y < 0.0001f && y > -0.0001f;
    }

    // 0x005dcea0 (PDB: 0x005df8d0)
    inline bool IsZero3() const
    {
        return x == 0.0f && y == 0.0f && z == 0.0f;
    }

    // 0x005dcfa0 (PDB: 0x005df9d0 / ?IsValid@Vector@cdc@@QBE_NXZ)
    inline bool IsValid() const
    {
        return std::isfinite(x) && std::isfinite(y) && std::isfinite(z);
    }
};

struct alignas(16) Vector3 : public Vector {
    static inline Vector3 Make(float _x, float _y, float _z, float _w = 0.0f)
    {
        Vector3 v;
        v.x = _x;
        v.y = _y;
        v.z = _z;
        v.w = _w;
        return v;
    }
};

inline Vector3 Vector::UnitVec2() const
{
    const float invLen = 1.0f / std::sqrt(x * x + y * y);
    return Vector3::Make(x * invLen, y * invLen, z * invLen, w * invLen);
}

inline Vector3 Vector::UnitVec3() const
{
    Vector3 res;
    res.x = x;
    res.y = y;
    res.z = z;
    res.w = 0.0f;
    res.Normalize3();
    return res;
}

// 0x00492690 (PDB: 0x004941a0 / ?Dot2@cdc@@YAMABVVector@1@0@Z)
inline float Dot2(const Vector& a, const Vector& b)
{
    return a.x * b.x + a.y * b.y;
}

// 0x004026b0
inline float Dot3(const Vector& a, const Vector& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

// 0x00423ff0
inline void Cross3(Vector3* out, const Vector3& a, const Vector3& b)
{
    out->x = a.y * b.z - a.z * b.y;
    out->y = a.z * b.x - a.x * b.z;
    out->z = a.x * b.y - a.y * b.x;
    out->w = 0.0f;
}

inline Vector3 operator+(const Vector& a, const Vector& b)
{
    return Vector3::Make(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
}

inline Vector3 operator-(const Vector& a, const Vector& b)
{
    return Vector3::Make(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
}

// 0x00418590 (PDB: 0x00419370 / ??Gcdc@@YA?AVVector3@0@ABV10@@Z)
inline Vector3 operator-(const Vector& v)
{
    return Vector3::Make(-v.x, -v.y, -v.z, -v.w);
}

// 0x00488070 (PDB: 0x00489ab0 / ?CompAbs@cdc@@YA?AVVector3@1@ABV21@@Z)
inline Vector3 CompAbs(const Vector& v)
{
    return Vector3::Make(std::fabs(v.x), std::fabs(v.y), std::fabs(v.z), std::fabs(v.w));
}

// 0x004275c0 (PDB: 0x004283b0 / ?ACos@cdc@@YAMM@Z)
inline float ACos(float x)
{
    if (x < -1.0f) {
        x = -1.0f;
    } else if (x > 1.0f) {
        x = 1.0f;
    }
    return std::acos(x);
}

inline Vector3 operator*(const Vector& v, float s)
{
    return Vector3::Make(v.x * s, v.y * s, v.z * s, v.w * s);
}

// 0x0041a740 (PDB: 0x004196a0 / ??Kcdc@@YA?AVVector3@0@ABV10@M@Z)
inline Vector3 operator/(const Vector& v, float s)
{
    return Vector3::Make(v.x / s, v.y / s, v.z / s, v.w / s);
}

// 0x00426b00 (PDB: 0x004278b0 / ?Dist3@cdc@@YAMABVVector3@1@0@Z)
inline float Dist3(const Vector3& a, const Vector3& b)
{
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

inline Vector3 CompMin(const Vector& a, const Vector& b)
{
    return Vector3::Make(
        a.x < b.x ? a.x : b.x,
        a.y < b.y ? a.y : b.y,
        a.z < b.z ? a.z : b.z,
        a.w < b.w ? a.w : b.w
    );
}

inline Vector3 CompMax(const Vector& a, const Vector& b)
{
    return Vector3::Make(
        a.x > b.x ? a.x : b.x,
        a.y > b.y ? a.y : b.y,
        a.z > b.z ? a.z : b.z,
        a.w > b.w ? a.w : b.w
    );
}

struct Matrix;
struct Quat;

struct alignas(16) Euler : public Vector {
    Euler() = default;
    // 0x005dd2a0 (PDB: 0x005dfcd0 / ??0Euler@cdc@@QAE@ABVMatrix@1@@Z)
    inline Euler(const Matrix& mat);
    // 0x005df1c0 (PDB: 0x005e1bf0 / ??0Euler@cdc@@QAE@ABVQuat@1@@Z)
    inline explicit Euler(const Quat& q);

    // PDB: 0x00419dd0 / ?SetZero@Euler@cdc@@QAEXXZ
    inline void SetZero()
    {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
        w = 0.0f;
    }
};

// Size: 0x10 bytes (TI: 0x1bf9)
struct Color {
    /* 0x00 */ float r;
    /* 0x04 */ float g;
    /* 0x08 */ float b;
    /* 0x0c */ float a;
};

// Size: 0x20 bytes (TI: 0x10d0)
struct alignas(16) RotationLimits {
    /* 0x00 */ Euler m_minRotLimits;
    /* 0x10 */ Euler m_maxRotLimits;
};

struct alignas(16) Quat : public Vector {
    Quat() = default;
    // 0x005de3d0
    inline explicit Quat(const Euler& e);

    static inline Quat Identity()
    {
        Quat q;
        q.x = 0.0f;
        q.y = 0.0f;
        q.z = 0.0f;
        q.w = 1.0f;
        return q;
    }

    // 0x005deaf0 (PDB: 0x005e1520 / ?Normalize@Quat@cdc@@QAEXXZ)
    inline void Normalize()
    {
        const float lenSq = x * x + y * y + z * z + w * w;
        if (lenSq > 0.0f) {
            const float invLen = 1.0f / std::sqrt(lenSq);
            x *= invLen;
            y *= invLen;
            z *= invLen;
            w *= invLen;
        }
    }

    // 0x0041aed0
    inline Quat Inverse() const
    {
        Quat q;
        q.x = -x;
        q.y = -y;
        q.z = -z;
        q.w = w;
        return q;
    }

    // 0x005ded10 (PDB: 0x005e1740 / ?Build@Quat@cdc@@QAEXABVMatrix@2@@Z)
    inline void Build(const Matrix& mat);

    // 0x005df360 (PDB: 0x005e1d90 / ?Build@Quat@cdc@@QAEXABVVector3@2@M@Z)
    inline void Build(const Vector3& axis, float angle)
    {
        const float half = angle * 0.5f;
        const float s = std::sin(half);
        const float c = std::cos(half);
        const float lenSq = axis.x * axis.x + axis.y * axis.y + axis.z * axis.z;
        const float invLen = 1.0f / std::sqrt(lenSq);
        x = axis.x * invLen * s;
        y = axis.y * invLen * s;
        z = axis.z * invLen * s;
        w = c;
    }

    // 0x005defa0 (PDB: 0x005e19d0 / ?Build@Quat@cdc@@QAEXABVVector3@2@0@Z)
    inline void Build(const Vector3& from, const Vector3& to);

    // 0x005de8d0 (PDB: 0x005e1300 / ?Rotate@Quat@cdc@@QBE?AVVector3@2@ABV32@@Z)
    inline Vector3 Rotate(const Vector3& v) const
    {
        // q * (v, 0) * q^-1
        const float qx = x, qy = y, qz = z, qw = w;
        const float tx = 2.0f * (qy * v.z - qz * v.y);
        const float ty = 2.0f * (qz * v.x - qx * v.z);
        const float tz = 2.0f * (qx * v.y - qy * v.x);
        return Vector3::Make(
            v.x + qw * tx + (qy * tz - qz * ty),
            v.y + qw * ty + (qz * tx - qx * tz),
            v.z + qw * tz + (qx * ty - qy * tx),
            0.0f
        );
    }

    // 0x005dcda0 (PDB: 0x005df7d0 / ?ConvertToAxisAngle@Quat@cdc@@QBEXPAVVector3@2@PAM@Z)
    inline void ConvertToAxisAngle(Vector3* axis, float* angle) const
    {
        float c = w;
        if (c < -1.0f) {
            c = -1.0f;
        } else if (c > 1.0f) {
            c = 1.0f;
        }
        const float halfAngle = std::acos(c);
        const float s = std::sin(halfAngle);
        *angle = halfAngle + halfAngle;
        if (s == 0.0f) {
            *axis = Vector3::Make(0.0f, 0.0f, 0.0f);
        } else {
            const float invS = 1.0f / s;
            *axis = Vector3::Make(x * invS, y * invS, z * invS);
        }
    }

    // 0x005dd040 (PDB: 0x005dfa70 / ?IsValid@Quat@cdc@@QBE_NXZ)
    inline bool IsValid() const
    {
        return std::isfinite(x) && std::isfinite(y) && std::isfinite(z) && std::isfinite(w);
    }
};

// 0x005de560 (PDB: 0x005e0f90 / ?QuatMul@cdc@@YA?AVQuat@1@ABV21@0@Z)
inline Quat QuatMul(const Quat& a, const Quat& b)
{
    Quat out;
    out.x = a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y;
    out.y = a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x;
    out.z = a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w;
    out.w = a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z;
    return out;
}

// 0x0041aea0
inline Quat operator*(const Quat& a, const Quat& b)
{
    return QuatMul(a, b);
}

// 0x0041ae50 (PDB: 0x00419e20 / ??9cdc@@YA_NABVQuat@0@0@Z)
inline bool operator!=(const Quat& a, const Quat& b)
{
    return a.x != b.x || a.y != b.y || a.z != b.z || a.w != b.w;
}

// 0x0041aed0 (PDB: 0x00419ea0 / ??Scdc@@YA?AVQuat@0@ABV10@@Z)
inline Quat operator~(const Quat& q)
{
    Quat out;
    out.x = -q.x;
    out.y = -q.y;
    out.z = -q.z;
    out.w = q.w;
    return out;
}

// 0x005de6b0 (PDB: 0x005e10e0 / ?QuatLog@cdc@@YA?AVQuat@1@ABV21@@Z)
inline Quat QuatLog(const Quat& q)
{
    float clampedW = q.w;
    if (clampedW < -1.0f) {
        clampedW = -1.0f;
    } else if (clampedW > 1.0f) {
        clampedW = 1.0f;
    }
    const float theta = std::acos(clampedW);
    const float s = std::sin(theta);
    Quat out;
    if (s != 0.0f) {
        const float scale = (theta + theta) / s;
        out.x = q.x * scale;
        out.y = q.y * scale;
        out.z = q.z * scale;
        out.w = 0.0f;
    } else {
        out.x = 0.0f;
        out.y = 0.0f;
        out.z = 0.0f;
        out.w = 0.0f;
    }
    return out;
}

// 0x005de7c0 (PDB: 0x005e11f0 / ?QuatExp@cdc@@YA?AVQuat@1@ABVVector@1@@Z)
inline Quat QuatExp(const Vector& v)
{
    const float len = v.Len4();
    Quat out;
    if (len != 0.0f) {
        const float half = len * 0.5f;
        const float scale = std::sin(half) / len;
        out.x = v.x * scale;
        out.y = v.y * scale;
        out.z = v.z * scale;
        out.w = std::cos(half);
    } else {
        out.x = 0.0f;
        out.y = 0.0f;
        out.z = 0.0f;
        out.w = 1.0f;
    }
    return out;
}

// 0x005dee30 (PDB: 0x005e1860 / ?Slerp@cdc@@YA?AVQuat@1@ABV21@0M@Z)
inline Quat Slerp(const Quat& from, const Quat& to, float alpha)
{
    float cosOmega = from.x * to.x + from.y * to.y + from.z * to.z + from.w * to.w;
    Quat adj = to;
    if (cosOmega < 0.0f) {
        cosOmega = -cosOmega;
        adj.x = -adj.x;
        adj.y = -adj.y;
        adj.z = -adj.z;
        adj.w = -adj.w;
    }

    float scale0, scale1;
    if (1.0f - cosOmega > 1.0e-4f) {
        const float omega = std::acos(cosOmega);
        const float invSin = 1.0f / std::sin(omega);
        scale0 = std::sin((1.0f - alpha) * omega) * invSin;
        scale1 = std::sin(alpha * omega) * invSin;
    } else {
        scale0 = 1.0f - alpha;
        scale1 = alpha;
    }

    Quat out;
    out.x = from.x * scale0 + adj.x * scale1;
    out.y = from.y * scale0 + adj.y * scale1;
    out.z = from.z * scale0 + adj.z * scale1;
    out.w = from.w * scale0 + adj.w * scale1;
    return out;
}

// 0x004880e0 (PDB: 0x00489b20 / ?Dist2@cdc@@YAMABVVector@1@0@Z)
inline float Dist2(const Vector& a, const Vector& b)
{
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}

struct alignas(16) Matrix {
    Vector col0;
    Vector col1;
    Vector col2;
    Vector col3;

    // 0x00403050
    inline void Identity()
    {
        col0 = Vector3::Make(1.0f, 0.0f, 0.0f, 0.0f);
        col1 = Vector3::Make(0.0f, 1.0f, 0.0f, 0.0f);
        col2 = Vector3::Make(0.0f, 0.0f, 1.0f, 0.0f);
        col3 = Vector3::Make(0.0f, 0.0f, 0.0f, 1.0f);
    }

    // 0x00407d00 (PDB: 0x004084e0 / ?SetTrans@Matrix@cdc@@QAEXABVVector3@2@@Z)
    inline void SetTrans(const Vector3& t)
    {
        col3.x = t.x;
        col3.y = t.y;
        col3.z = t.z;
    }

    // 0x00419540
    inline void SetCol0(const Vector3& c0)
    {
        col0.x = c0.x;
        col0.y = c0.y;
        col0.z = c0.z;
    }

    // 0x00419590
    inline void SetCol1(const Vector3& c1)
    {
        col1.x = c1.x;
        col1.y = c1.y;
        col1.z = c1.z;
    }

    // 0x00419600
    inline void SetCol2(const Vector3& c2)
    {
        col2.x = c2.x;
        col2.y = c2.y;
        col2.z = c2.z;
    }

    // 0x005dd870 (PDB: 0x005e02a0 / ?Scale@Matrix@cdc@@QAEAAV12@ABVVector3@2@@Z)
    inline Matrix& Scale(const Vector3& s)
    {
        col0.x *= s.x;
        col0.y *= s.y;
        col0.z *= s.z;
        col1.x *= s.x;
        col1.y *= s.y;
        col1.z *= s.z;
        col2.x *= s.x;
        col2.y *= s.y;
        col2.z *= s.z;
        return *this;
    }

    // 0x005dd8d0 (PDB: 0x005e0300 / ?RotX@Matrix@cdc@@QAEAAV12@MM@Z)
    inline Matrix& RotX(float sinA, float cosA)
    {
        Vector* cols[4] = { &col0, &col1, &col2, &col3 };
        for (int i = 0; i < 4; ++i) {
            const float y = cols[i]->y;
            const float z = cols[i]->z;
            cols[i]->y = y * cosA - z * sinA;
            cols[i]->z = z * cosA + y * sinA;
        }
        return *this;
    }

    // 0x005dd980 (PDB: 0x005e03b0 / ?RotY@Matrix@cdc@@QAEAAV12@MM@Z)
    inline Matrix& RotY(float sinA, float cosA)
    {
        Vector* cols[4] = { &col0, &col1, &col2, &col3 };
        for (int i = 0; i < 4; ++i) {
            const float x = cols[i]->x;
            const float z = cols[i]->z;
            cols[i]->x = x * cosA + z * sinA;
            cols[i]->z = z * cosA - x * sinA;
        }
        return *this;
    }

    // 0x005dda20 (PDB: 0x005e0450 / ?RotZ@Matrix@cdc@@QAEAAV12@MM@Z)
    inline Matrix& RotZ(float sinA, float cosA)
    {
        Vector* cols[4] = { &col0, &col1, &col2, &col3 };
        for (int i = 0; i < 4; ++i) {
            const float x = cols[i]->x;
            const float y = cols[i]->y;
            cols[i]->x = x * cosA - y * sinA;
            cols[i]->y = y * cosA + x * sinA;
        }
        return *this;
    }

    // 0x00432540 (PDB: 0x00433880 / ?RotX@Matrix@cdc@@QAEAAV12@M@Z)
    inline Matrix& RotX(float angle)
    {
        return RotX(std::sin(angle), std::cos(angle));
    }

    // 0x00432560 (PDB: 0x004338a0 / ?RotY@Matrix@cdc@@QAEAAV12@M@Z)
    inline Matrix& RotY(float angle)
    {
        return RotY(std::sin(angle), std::cos(angle));
    }

    inline Matrix& RotZ(float angle)
    {
        return RotZ(std::sin(angle), std::cos(angle));
    }

    // 0x00477f00 (PDB: 0x00479870 / ?Build@Matrix@cdc@@QAEXABVVector3@2@00@Z)
    void Build(const Vector3& c0, const Vector3& c1, const Vector3& c2);

    // 0x005df210 (PDB: 0x005e1c40 / ?Build@Matrix@cdc@@QAEXABVEuler@2@@Z)
    void Build(const Euler& euler);

    // 0x005decb0 (PDB: 0x005e16e0 / ?Build_XYZOrder@Matrix@cdc@@QAEAAV12@ABVEuler@2@@Z)
    Matrix& Build_XYZOrder(const Euler& euler);

    // 0x0051d560 (PDB: 0x0051f090 / ??XMatrix@cdc@@QAEAAV01@M@Z)
    inline Matrix& operator*=(float s)
    {
        col0 *= s;
        col1 *= s;
        col2 *= s;
        col3 *= s;
        return *this;
    }

    // 0x005de1c0 (PDB: 0x005e0bf0 / ?BuildTranslation@Matrix@cdc@@QAEXABVVector3@2@@Z)
    inline void BuildTranslation(const Vector3& t)
    {
        col0 = Vector3::Make(1.0f, 0.0f, 0.0f, 0.0f);
        col1 = Vector3::Make(0.0f, 1.0f, 0.0f, 0.0f);
        col2 = Vector3::Make(0.0f, 0.0f, 1.0f, 0.0f);
        col3 = Vector3::Make(t.x, t.y, t.z, 1.0f);
    }

    // 0x005de940 (PDB: 0x005e1370 / ?Build@Matrix@cdc@@QAEXABVQuat@2@@Z)
    inline void Build(const Quat& q)
    {
        const float x2 = q.x + q.x;
        const float y2 = q.y + q.y;
        const float z2 = q.z + q.z;
        const float xx = q.x * x2, xy = q.x * y2, xz = q.x * z2;
        const float yy = q.y * y2, yz = q.y * z2, zz = q.z * z2;
        const float wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;

        col0 = Vector3::Make(1.0f - (yy + zz), xy + wz, xz - wy, 0.0f);
        col1 = Vector3::Make(xy - wz, 1.0f - (xx + zz), yz + wx, 0.0f);
        col2 = Vector3::Make(xz + wy, yz - wx, 1.0f - (xx + yy), 0.0f);
        col3 = Vector3::Make(0.0f, 0.0f, 0.0f, 1.0f);
    }

    // 0x005deab0 (PDB: 0x005e14e0 / ?Build@Matrix@cdc@@QAEXABVQuat@2@ABVVector3@2@@Z)
    inline void Build(const Quat& q, const Vector3& t)
    {
        Build(q);
        col3 = Vector3::Make(t.x, t.y, t.z, 1.0f);
    }
};

// 0x005df1c0 (PDB: 0x005e1bf0 / ??0Euler@cdc@@QAE@ABVQuat@1@@Z)
inline Euler::Euler(const Quat& q)
{
    Matrix m;
    m.Build(q);
    *this = Euler(m);
}

inline void Quat::Build(const Matrix& mat)
{
    const float trace = mat.col0.x + mat.col1.y + mat.col2.z;
    if (trace > 0.0f) {
        x = mat.col1.z - mat.col2.y;
        y = mat.col2.x - mat.col0.z;
        z = mat.col0.y - mat.col1.x;
        w = trace + 1.0f;
    } else {
        int i = 0;
        if (mat.col1.y > mat.col0.x) i = 1;
        if (mat.col2.z > (i == 0 ? mat.col0.x : mat.col1.y)) i = 2;
        if (i == 0) {
            x = mat.col0.x + 1.0f - mat.col1.y - mat.col2.z;
            y = mat.col1.x + mat.col0.y;
            z = mat.col2.x + mat.col0.z;
            w = mat.col1.z - mat.col2.y;
        } else if (i == 1) {
            x = mat.col1.x + mat.col0.y;
            y = 1.0f - mat.col0.x + mat.col1.y - mat.col2.z;
            z = mat.col2.y + mat.col1.z;
            w = mat.col2.x - mat.col0.z;
        } else {
            x = mat.col2.x + mat.col0.z;
            y = mat.col2.y + mat.col1.z;
            z = 1.0f - mat.col0.x - mat.col1.y + mat.col2.z;
            w = mat.col0.y - mat.col1.x;
        }
    }
    Normalize();
}

inline void Quat::Build(const Vector3& from, const Vector3& to)
{
    const Vector3 u0 = from.UnitVec3();
    const Vector3 u1 = to.UnitVec3();
    const float dot = Dot3(u0, u1);
    if (dot >= 1.0f) {
        x = 0.0f;
        y = 0.0f;
        z = 0.0f;
        w = 1.0f;
        return;
    }

    Vector3 c;
    Cross3(&c, u0, u1);
    const float cLenSq = Dot3(c, c);
    if (dot < -0.999999f || cLenSq < 1.0e-12f) {
        Vector3 ortho;
        Cross3(&ortho, u0, std::fabs(u0.x) < 0.9f ? Vector3::Make(1.0f, 0.0f, 0.0f) : Vector3::Make(0.0f, 1.0f, 0.0f));
        ortho.Normalize3();
        x = ortho.x;
        y = ortho.y;
        z = ortho.z;
        w = 0.0f;
        return;
    }

    const float s = std::sqrt((1.0f + dot) * 2.0f);
    const float invS = 1.0f / s;
    x = c.x * invS;
    y = c.y * invS;
    z = c.z * invS;
    w = s * 0.5f;
}

// 0x005dd7d0 (PDB: 0x005e0200 / ?Mul3x3@cdc@@YA?AVVector@1@ABVMatrix@1@ABV21@@Z)
inline Vector3 Mul3x3(const Matrix& m, const Vector& v)
{
    return Vector3::Make(
        m.col0.x * v.x + m.col1.x * v.y + m.col2.x * v.z,
        m.col0.y * v.x + m.col1.y * v.y + m.col2.y * v.z,
        m.col0.z * v.x + m.col1.z * v.y + m.col2.z * v.z,
        0.0f
    );
}

// 0x005dd820 (PDB: 0x005e0250 / ?Mul3x4@cdc@@YA?AVVector@1@ABVMatrix@1@ABV21@@Z)
inline Vector3 Mul3x4(const Matrix& m, const Vector& v)
{
    return Vector3::Make(
        m.col0.x * v.x + m.col1.x * v.y + m.col2.x * v.z + m.col3.x,
        m.col0.y * v.x + m.col1.y * v.y + m.col2.y * v.z + m.col3.y,
        m.col0.z * v.x + m.col1.z * v.y + m.col2.z * v.z + m.col3.z,
        1.0f
    );
}

// 0x005dd6d0 (PDB: 0x005e0100 / ?Mul3x3@cdc@@YAXPAVMatrix@1@ABV21@1@Z)
inline void Mul3x3(Matrix* out, const Matrix& a, const Matrix& b)
{
    const Matrix tmpA = a;
    const Matrix tmpB = b;
    out->col0 = Mul3x3(tmpA, tmpB.col0);
    out->col1 = Mul3x3(tmpA, tmpB.col1);
    out->col2 = Mul3x3(tmpA, tmpB.col2);
    out->col3 = tmpB.col3;
}

// 0x005dd4c0 (PDB: 0x005dfef0 / ?Mul4x4@cdc@@YAXPAVMatrix@1@ABV21@1@Z)
inline void Mul4x4(Matrix* out, const Matrix& a, const Matrix& b)
{
    const Matrix tmpA = a;
    const Matrix tmpB = b;
    auto mulCol = [&](const Vector& c) {
        return Vector3::Make(
            tmpA.col0.x * c.x + tmpA.col1.x * c.y + tmpA.col2.x * c.z + tmpA.col3.x * c.w,
            tmpA.col0.y * c.x + tmpA.col1.y * c.y + tmpA.col2.y * c.z + tmpA.col3.y * c.w,
            tmpA.col0.z * c.x + tmpA.col1.z * c.y + tmpA.col2.z * c.z + tmpA.col3.z * c.w,
            tmpA.col0.w * c.x + tmpA.col1.w * c.y + tmpA.col2.w * c.z + tmpA.col3.w * c.w
        );
    };
    out->col0 = mulCol(tmpB.col0);
    out->col1 = mulCol(tmpB.col1);
    out->col2 = mulCol(tmpB.col2);
    out->col3 = mulCol(tmpB.col3);
}

// 0x005ddad0 (PDB: 0x005e0500 / ?OrthonormalInverse3x4@cdc@@YAXPAVMatrix@1@ABV21@@Z)
inline void OrthonormalInverse3x4(Matrix* out, const Matrix& m)
{
    out->col0 = Vector3::Make(m.col0.x, m.col1.x, m.col2.x, 0.0f);
    out->col1 = Vector3::Make(m.col0.y, m.col1.y, m.col2.y, 0.0f);
    out->col2 = Vector3::Make(m.col0.z, m.col1.z, m.col2.z, 0.0f);
    out->col3 = Vector3::Make(
        -(m.col0.x * m.col3.x + m.col0.y * m.col3.y + m.col0.z * m.col3.z),
        -(m.col1.x * m.col3.x + m.col1.y * m.col3.y + m.col1.z * m.col3.z),
        -(m.col2.x * m.col3.x + m.col2.y * m.col3.y + m.col2.z * m.col3.z),
        1.0f
    );
}

// 0x005ddba0 (PDB: 0x005e05d0)
inline void OrthonormalInverse3x3(Matrix* out, const Matrix& m)
{
    Vector3 c0 = Vector3::Make(m.col0.x, m.col1.x, m.col2.x, 0.0f);
    Vector3 c1 = Vector3::Make(m.col0.y, m.col1.y, m.col2.y, 0.0f);
    Vector3 c2 = Vector3::Make(m.col0.z, m.col1.z, m.col2.z, 0.0f);
    out->col0 = c0;
    out->col1 = c1;
    out->col2 = c2;
    out->col3 = Vector3::Make(0.0f, 0.0f, 0.0f, 1.0f);
}

inline Euler::Euler(const Matrix& mat)
{
    const float cy = std::sqrt(mat.col0.x * mat.col0.x + mat.col0.y * mat.col0.y);
    if (cy > 16.0f * FLT_EPSILON) {
        x = std::atan2(mat.col1.z, mat.col2.z);
        y = std::atan2(-mat.col0.z, cy);
        z = std::atan2(mat.col0.y, mat.col0.x);
        w = 0.0f;
    } else {
        x = std::atan2(-mat.col2.y, mat.col1.y);
        y = std::atan2(-mat.col0.z, cy);
        z = 0.0f;
        w = 0.0f;
    }
}

inline Quat::Quat(const Euler& e)
{
    const float cx = std::cos(e.x * 0.5f);
    const float cy = std::cos(e.y * 0.5f);
    const float cz = std::cos(e.z * 0.5f);
    const float sx = std::sin(e.x * 0.5f);
    const float sy = std::sin(e.y * 0.5f);
    const float sz = std::sin(e.z * 0.5f);

    x = cz * cy * sx - sz * sy * cx;
    y = sy * cz * cx + sx * sz * cy;
    z = sz * cy * cx - sy * sx * cz;
    w = cz * cy * cx + sx * sz * sy;
}

// 0x005dd3e0 (PDB: 0x005dfe10 / ?Transpose@cdc@@YAXPAVMatrix@1@ABV21@@Z)
inline void Transpose(Matrix* out, const Matrix& m)
{
    const Matrix tmp = m;
    out->col0 = Vector3::Make(tmp.col0.x, tmp.col1.x, tmp.col2.x, tmp.col3.x);
    out->col1 = Vector3::Make(tmp.col0.y, tmp.col1.y, tmp.col2.y, tmp.col3.y);
    out->col2 = Vector3::Make(tmp.col0.z, tmp.col1.z, tmp.col2.z, tmp.col3.z);
    out->col3 = Vector3::Make(tmp.col0.w, tmp.col1.w, tmp.col2.w, tmp.col3.w);
}

// 0x004125a0
inline Matrix operator*(const Matrix& a, const Matrix& b)
{
    Matrix out;
    Mul4x4(&out, a, b);
    return out;
}

// 0x00406d00 (PDB: 0x004074e0 / ??Dcdc@@YA?AVVector3@0@ABVMatrix@0@ABV10@@Z)
inline Vector3 operator*(const Matrix& m, const Vector3& v)
{
    return Mul3x4(m, v);
}

// 0x004f91b0 (PDB: 0x004fa810 / ?Sign@cdc@@YAMABM@Z)
inline float Sign(const float& v)
{
    return (v < 0.0f) ? -1.0f : 1.0f;
}

// 0x00414190
inline const float& Min(const float& a, const float& b)
{
    return (b < a) ? b : a;
}

// 0x00412640
inline const float& Max(const float& a, const float& b)
{
    return (a < b) ? b : a;
}

inline float Limit360(float angle)
{
    constexpr float kTwoPi = 6.2831854820251465f;
    constexpr float kInvTwoPi = 0.15915493667125702f;
    const float t = angle * kInvTwoPi;
    return (t - static_cast<float>(std::floor(static_cast<double>(t)))) * kTwoPi;
}

// 0x0042b890 (PDB: 0x0042c670 / ?Limit180@cdc@@YAMM@Z)
inline float Limit180(float angle)
{
    constexpr float kPi = 3.1415927410125732f;
    constexpr float kTwoPi = 6.2831854820251465f;
    float wrapped = Limit360(angle);
    if (wrapped > kPi) {
        wrapped -= kTwoPi;
    }
    return wrapped;
}

// 0x005de4f0 (PDB: 0x005e0f20 / ?RotZ@cdc@@YA?AVVector3@1@ABV21@M@Z)
inline Vector3 RotZ(const Vector3& v, float angle)
{
    const float s = std::sin(angle);
    const float c = std::cos(angle);
    return Vector3::Make(
        c * v.x - s * v.y,
        c * v.y + s * v.x,
        v.z,
        v.w
    );
}

} // namespace cdc

struct Vector3f {
    float x;
    float y;
    float z;

    Vector3f() : x(0.0f), y(0.0f), z(0.0f) {}
    Vector3f(float _x, float _y, float _z) : x(_x), y(_y), z(_z) {}
};

struct PlaneConstants {
    short a;
    short b;
    short c;
    short flags;
    int d;
};

struct _CVECTOR {
    union {
        uint32_t c;
        struct {
            uint8_t r;
            uint8_t g;
            uint8_t b;
            uint8_t a;
        };
    };
};

static_assert(sizeof(cdc::Vector) == 0x10, "cdc::Vector size mismatch");
static_assert(sizeof(cdc::Vector3) == 0x10, "cdc::Vector3 size mismatch");
static_assert(sizeof(cdc::Euler) == 0x10, "cdc::Euler size mismatch");
static_assert(sizeof(cdc::Color) == 0x10, "cdc::Color size mismatch");
static_assert(sizeof(cdc::RotationLimits) == 0x20, "cdc::RotationLimits size mismatch");
static_assert(sizeof(cdc::Quat) == 0x10, "cdc::Quat size mismatch");
static_assert(sizeof(cdc::Matrix) == 0x40, "cdc::Matrix size mismatch");
static_assert(sizeof(Vector3f) == 0x0c, "Vector3f size mismatch");
static_assert(sizeof(PlaneConstants) == 0x0c, "PlaneConstants size mismatch");
static_assert(sizeof(_CVECTOR) == 0x04, "_CVECTOR size mismatch");

#endif // CDC_MATH_H
