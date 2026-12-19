// Plandan beyaz maket geometrisi: duvarlar (odalarin kenarlarindan), zemin, tavan, balkon, esyalar.
#pragma once

#include <string>
#include <vector>

#include "mesh.h"
#include "plan.h"

namespace daire {

// Kamera yakinlik kontrolu icin taban izi (dondurulmus dikdortgen).
struct Obstacle {
    std::string label;
    float x, z, halfWidth, halfDepth, rotationDeg;
};

struct Model {
    motor::Mesh shell;      // duvar, zemin, balkon
    motor::Mesh ceiling;    // yalniz ic planlarda cizilir
    motor::Mesh furniture;
    std::vector<Obstacle> obstacles;
};

Model buildModel(const Plan& plan);

// p'nin (x, z) en yakin engele uzakligi (m); icindeyse 0. nearest: o engelin adi.
float clearance(const std::vector<Obstacle>& obstacles, motor::Vec3 p, std::string& nearest);

}  // namespace daire
