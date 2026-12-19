// Kucuk 3B matematik: vektor, 3x3 donus matrisi, donusum.
// Dunya: x = dogu, y = yukari, z = guney. Birim: metre.
#pragma once

#include <cmath>

namespace motor {

constexpr float kPi = 3.14159265358979f;

struct Vec3 {
    float x = 0.0f;
    float y = 0.0f;
    float z = 0.0f;
};

inline Vec3 operator+(Vec3 a, Vec3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline Vec3 operator-(Vec3 a, Vec3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline Vec3 operator*(Vec3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(Vec3 a, Vec3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline Vec3 cross(Vec3 a, Vec3 b)
{
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
inline float length(Vec3 a) { return std::sqrt(dot(a, a)); }
inline Vec3 normalize(Vec3 a)
{
    const float len = length(a);
    return len > 0.0f ? a * (1.0f / len) : a;
}
inline Vec3 lerp(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }
inline float lerp(float a, float b, float t) { return a + (b - a) * t; }
inline float clamp01(float t) { return t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t); }
inline float smoothstep01(float t)
{
    const float c = clamp01(t);
    return c * c * (3.0f - 2.0f * c);
}

// Satir oncelikli 3x3 donus matrisi.
struct Mat3 {
    float m[3][3];
};

inline Mat3 identity() { return {{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}}; }

inline Vec3 operator*(const Mat3& a, Vec3 v)
{
    return {a.m[0][0] * v.x + a.m[0][1] * v.y + a.m[0][2] * v.z,
            a.m[1][0] * v.x + a.m[1][1] * v.y + a.m[1][2] * v.z,
            a.m[2][0] * v.x + a.m[2][1] * v.y + a.m[2][2] * v.z};
}

inline Mat3 operator*(const Mat3& a, const Mat3& b)
{
    Mat3 r{};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            r.m[i][j] = a.m[i][0] * b.m[0][j] + a.m[i][1] * b.m[1][j] + a.m[i][2] * b.m[2][j];
        }
    }
    return r;
}

// Pozitif aci: +x'i -z'ye (kuzeye) ceviren yon.
inline Mat3 rotY(float r)
{
    const float c = std::cos(r), s = std::sin(r);
    return {{{c, 0, s}, {0, 1, 0}, {-s, 0, c}}};
}

// Once donus, sonra oteleme.
struct Transform {
    Mat3 rot = identity();
    Vec3 pos;

    Vec3 apply(Vec3 p) const { return rot * p + pos; }
};

inline Transform translate(Vec3 p) { return {identity(), p}; }

// child, parent'in yerel uzayinda tanimli.
inline Transform compose(const Transform& parent, const Transform& child)
{
    return {parent.rot * child.rot, parent.apply(child.pos)};
}

}  // namespace motor
