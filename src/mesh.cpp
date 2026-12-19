#include "mesh.h"

#include <cmath>
#include <vector>

namespace motor {

namespace {

// Kose indeksi bitleri: bit0 = +x, bit1 = +y, bit2 = +z.
constexpr int kBoxFaces[6][4] = {
    {0, 2, 6, 4}, {1, 5, 7, 3},  // -x, +x
    {0, 4, 5, 1}, {2, 3, 7, 6},  // -y, +y
    {0, 1, 3, 2}, {4, 6, 7, 5},  // -z, +z
};
constexpr Vec3 kBoxNormals[6] = {{-1, 0, 0}, {1, 0, 0}, {0, -1, 0},
                                 {0, 1, 0},  {0, 0, -1}, {0, 0, 1}};

Vec3 boxCorner(Vec3 half, int index)
{
    return {(index & 1) ? half.x : -half.x, (index & 2) ? half.y : -half.y,
            (index & 4) ? half.z : -half.z};
}

void addTriangle(Mesh& mesh, Vec3 a, Vec3 b, Vec3 c, Vec3 normal, Color color)
{
    mesh.push_back({{a, b, c}, normal, color});
}

}  // namespace

void addQuad(Mesh& mesh, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 normal, Color color)
{
    addTriangle(mesh, a, b, c, normal, color);
    addTriangle(mesh, a, c, d, normal, color);
}

void addBox(Mesh& mesh, const Transform& center, Vec3 half, Color color)
{
    Vec3 corners[8];
    for (int i = 0; i < 8; ++i) {
        corners[i] = center.apply(boxCorner(half, i));
    }
    for (int f = 0; f < 6; ++f) {
        const int* q = kBoxFaces[f];
        addQuad(mesh, corners[q[0]], corners[q[1]], corners[q[2]], corners[q[3]],
                center.rot * kBoxNormals[f], color);
    }
}

void addBoxMinMax(Mesh& mesh, Vec3 lo, Vec3 hi, Color color)
{
    const Vec3 half = (hi - lo) * 0.5f;
    addBox(mesh, translate(lo + half), half, color);
}

void addCylinder(Mesh& mesh, const Transform& center, float radius, float halfHeight,
                 Color color, int segments)
{
    const Vec3 top = center.apply({0, halfHeight, 0});
    const Vec3 bottom = center.apply({0, -halfHeight, 0});
    const Vec3 up = center.rot * Vec3{0, 1, 0};
    for (int i = 0; i < segments; ++i) {
        const float a0 = 2.0f * kPi * i / segments;
        const float a1 = 2.0f * kPi * (i + 1) / segments;
        const float mid = 0.5f * (a0 + a1);
        const Vec3 r0{radius * std::cos(a0), 0, radius * std::sin(a0)};
        const Vec3 r1{radius * std::cos(a1), 0, radius * std::sin(a1)};
        const Vec3 t0 = center.apply(r0 + Vec3{0, halfHeight, 0});
        const Vec3 t1 = center.apply(r1 + Vec3{0, halfHeight, 0});
        const Vec3 b0 = center.apply(r0 - Vec3{0, halfHeight, 0});
        const Vec3 b1 = center.apply(r1 - Vec3{0, halfHeight, 0});
        addQuad(mesh, b0, t0, t1, b1, center.rot * Vec3{std::cos(mid), 0, std::sin(mid)}, color);
        addTriangle(mesh, top, t1, t0, up, color);
        addTriangle(mesh, bottom, b0, b1, up * -1.0f, color);
    }
}

}  // namespace motor
