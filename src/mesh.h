// Duz renkli ucgen listesi ve ilkel sekiller (kutu, silindir).
#pragma once

#include <vector>

#include "math3d.h"

namespace motor {

struct Color {
    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
};

// Normal disa bakar; arka yuz ayiklamasi sarma yonune degil normale gore yapilir.
struct Triangle {
    Vec3 v[3];
    Vec3 normal;
    Color color;
};

using Mesh = std::vector<Triangle>;

void addQuad(Mesh& mesh, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 normal, Color color);

// Merkezi donusumun orijininde, yari boyutlari half olan kutu.
void addBox(Mesh& mesh, const Transform& center, Vec3 half, Color color);

// Eksene hizali kutu: alt kose lo, ust kose hi.
void addBoxMinMax(Mesh& mesh, Vec3 lo, Vec3 hi, Color color);

// Ekseni yerel y olan kapali silindir.
void addCylinder(Mesh& mesh, const Transform& center, float radius, float halfHeight,
                 Color color, int segments = 16);

}  // namespace motor
