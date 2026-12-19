// CPU uzerinde z-buffer'li ucgen cizici. Tek kare tamponu, isteğe bagli supersampling.
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

#include "mesh.h"

namespace motor {

// Odak uzakligi 35 mm tam kare esdegeridir (36 mm yatay sensor).
struct Camera {
    Vec3 position;
    Vec3 target;
    float focalMm = 35.0f;
};

struct Atmosphere {
    Color zenith;         // gokyuzu tepesi
    Color horizon;        // ufuk; sis rengi de bu
    Vec3 sunDirection;    // isiga dogru birim vektor
    float ambient = 0.5f;
    float diffuse = 0.5f;
    float fogStart = 50.0f;   // m
    float fogEnd = 400.0f;    // m
    float fogMax = 0.6f;      // en uzakta ufuk rengine karisma orani
    Vec3 fillDirection;       // ikinci, zayif dolgu isigi (ic mekanda koseler okunsun)
    float fill = 0.0f;
};

class Renderer {
public:
    Renderer(int width, int height, int supersample);

    void beginFrame(const Camera& camera, const Atmosphere& atmosphere);
    void draw(const Mesh& mesh);
    // Supersample tamponunu cikis boyutuna indirir; RGB24 satir satir.
    const std::vector<std::uint8_t>& resolve();

private:
    struct View {
        Vec3 position, right, up, forward;
        double focalPx = 1.0, centerX = 0.0, centerY = 0.0;
    };
    struct ScreenVertex {
        double x, y, invDepth;
    };

    void paintSky();
    void drawTriangle(const Triangle& tri);
    Color shade(const Triangle& tri) const;
    int clipToFrustum(Vec3* poly, int count) const;
    ScreenVertex project(Vec3 viewPoint) const;
    void rasterize(const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c,
                   Color color);
    void writePixel(std::size_t index, Color color, float invDepth);

    int outWidth_, outHeight_, supersample_, width_, height_;
    View view_;
    Atmosphere atmosphere_;
    std::vector<std::uint8_t> color_;
    std::vector<float> depth_;  // 1/derinlik; 0 = sonsuz uzak
    std::vector<std::uint8_t> output_;
};

}  // namespace motor
