// Yol noktalarindan gecen yumusak egri (Catmull-Rom), yay uzunluguna gore orneklenir:
// at(s) ile sabit hizli kamera yuruyusu yapilir.
#pragma once

#include <vector>

#include "math3d.h"

namespace motor {

class SmoothPath {
public:
    explicit SmoothPath(const std::vector<Vec3>& points);

    float length() const { return cumulative_.back(); }
    // s: bastan uzaklik (m). Uclarin disinda son yon boyunca dogrusal uzar.
    Vec3 at(float s) const;

private:
    std::vector<Vec3> samples_;
    std::vector<float> cumulative_;
};

}  // namespace motor
