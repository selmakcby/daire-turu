#include "esyalar.h"

#include <algorithm>
#include <initializer_list>
#include <stdexcept>

#include "palet.h"

namespace daire {

namespace {

using motor::Color;
using motor::Vec3;

// Olculer (m).
constexpr float kSeatHeight = 0.45f;
constexpr float kSofaBackDepth = 0.20f;
constexpr float kSofaArmWidth = 0.18f;
constexpr float kSofaArmHeight = 0.62f;
constexpr float kTopThickness = 0.04f;
constexpr float kLeg = 0.06f;
constexpr float kChairLeg = 0.04f;
constexpr float kChairBack = 0.04f;
constexpr float kTvMaxWidth = 1.25f;
constexpr float kTvHeight = 0.70f;
constexpr float kTvGap = 0.05f;
constexpr float kPanel = 0.05f;
constexpr float kBedFrameHeight = 0.30f;
constexpr float kHeadboardHeight = 1.00f;
constexpr float kHeadboardDepth = 0.08f;
constexpr float kPillowDepth = 0.35f;
constexpr float kPillowHeight = 0.12f;
constexpr float kDoubleBedWidth = 1.3f;
constexpr float kMirrorBottom = 1.10f;
constexpr float kMirrorTop = 1.80f;
constexpr float kShowerTray = 0.08f;
constexpr float kCountertopOverhang = 0.02f;

// Esyanin yerel uzayi: x [-w/2, w/2], z [-d/2, d/2], on yuz +z, taban y = 0.
class Local {
public:
    Local(motor::Mesh& mesh, const motor::Transform& base) : mesh_(mesh), base_(base) {}

    void box(Vec3 lo, Vec3 hi, Color c) const
    {
        const Vec3 half = (hi - lo) * 0.5f;
        motor::addBox(mesh_, motor::compose(base_, motor::translate(lo + half)), half, c);
    }
    void disc(Vec3 center, float radius, float halfHeight, Color c) const
    {
        motor::addCylinder(mesh_, motor::compose(base_, motor::translate(center)), radius, halfHeight, c, 24);
    }

private:
    motor::Mesh& mesh_;
    const motor::Transform& base_;
};

void legs(const Local& l, float w, float d, float top, float size, Color c)
{
    const float x = w * 0.5f - size, z = d * 0.5f - size;
    for (const float sx : {-1.0f, 1.0f}) {
        for (const float sz : {-1.0f, 1.0f}) {
            l.box({sx * x - size * 0.5f, 0, sz * z - size * 0.5f},
                  {sx * x + size * 0.5f, top, sz * z + size * 0.5f}, c);
        }
    }
}

void sofa(const Local& l, float w, float d, float h)
{
    const float x = w * 0.5f, z = d * 0.5f;
    l.box({-x + kSofaArmWidth, 0, -z + kSofaBackDepth}, {x - kSofaArmWidth, kSeatHeight, z}, palet::kSoft);
    l.box({-x, 0, -z}, {x, h, -z + kSofaBackDepth}, palet::kSoft);
    l.box({-x, 0, -z}, {-x + kSofaArmWidth, kSofaArmHeight, z}, palet::kSoft);
    l.box({x - kSofaArmWidth, 0, -z}, {x, kSofaArmHeight, z}, palet::kSoft);
}

void lowTable(const Local& l, float w, float d, float h)
{
    l.box({-w * 0.5f, h - kTopThickness, -d * 0.5f}, {w * 0.5f, h, d * 0.5f}, palet::kTop);
    legs(l, w, d, h - kTopThickness, kLeg, palet::kCabinet);
}

void tvUnit(const Local& l, float w, float d, float h)
{
    l.box({-w * 0.5f, 0, -d * 0.5f}, {w * 0.5f, h, d * 0.5f}, palet::kCabinet);
    const float tv = std::min(w * 0.85f, kTvMaxWidth) * 0.5f;
    const float z = -d * 0.5f + 0.12f;
    l.box({-tv, h + kTvGap, z}, {tv, h + kTvGap + kTvHeight, z + kPanel}, palet::kAccent);
    l.box({-0.1f, h, z}, {0.1f, h + kTvGap, z + kPanel}, palet::kAccent);
}

void chair(const Local& l, float w, float d, float h)
{
    const float x = w * 0.5f, z = d * 0.5f, seat = kSeatHeight - kTopThickness;
    l.box({-x, seat, -z}, {x, kSeatHeight, z}, palet::kTop);
    legs(l, w, d, seat, kChairLeg, palet::kCabinet);
    l.box({-x, kSeatHeight, -z}, {x, h, -z + kChairBack}, palet::kCabinet);
}

void counter(const Local& l, float w, float d, float h)
{
    const float x = w * 0.5f, z = d * 0.5f;
    l.box({-x, 0, -z}, {x, h - kTopThickness, z - kCountertopOverhang}, palet::kCabinet);
    l.box({-x, h - kTopThickness, -z}, {x, h, z}, palet::kTop);
}

void solid(const Local& l, float w, float d, float h)
{
    l.box({-w * 0.5f, 0, -d * 0.5f}, {w * 0.5f, h, d * 0.5f}, palet::kCabinet);
}

void bed(const Local& l, float w, float d, float h)
{
    const float x = w * 0.5f, z = d * 0.5f;
    l.box({-x, 0, -z}, {x, kBedFrameHeight, z}, palet::kCabinet);
    l.box({-x + 0.02f, kBedFrameHeight, -z + kHeadboardDepth}, {x - 0.02f, h, z - 0.02f}, palet::kSoft);
    l.box({-x, 0, -z}, {x, kHeadboardHeight, -z + kHeadboardDepth}, palet::kCabinet);
    const int pillows = w >= kDoubleBedWidth ? 2 : 1;
    const float slot = (w - 0.2f) / pillows;
    const float pz = -z + kHeadboardDepth + 0.05f;
    for (int i = 0; i < pillows; ++i) {
        const float cx = -x + 0.1f + slot * (i + 0.5f), half = slot * 0.5f - 0.06f;
        l.box({cx - half, h, pz}, {cx + half, h + kPillowHeight, pz + kPillowDepth}, palet::kTop);
    }
}

void basin(const Local& l, float w, float d, float h)
{
    counter(l, w, d, h);
    l.disc({0, h + 0.01f, 0.03f}, std::min(w, d) * 0.28f, 0.012f, palet::kAccent);
    l.box({-w * 0.4f, kMirrorBottom, -d * 0.5f}, {w * 0.4f, kMirrorTop, -d * 0.5f + 0.02f},
          palet::kAccent);
}

void shower(const Local& l, float w, float d, float h)
{
    const float x = w * 0.5f, z = d * 0.5f;
    l.box({-x, 0, -z}, {x, kShowerTray, z}, palet::kTop);
    l.box({-x, kShowerTray, z - 0.02f}, {0.1f * x, h, z}, palet::kCabinet);  // cam bolme
}

struct Kind {
    const char* name;
    float defaultHeight;
    void (*build)(const Local&, float, float, float);
};

const Kind kKinds[] = {
    {"koltuk", 0.85f, sofa},         {"sehpa", 0.40f, lowTable},
    {"tv_unitesi", 0.50f, tvUnit},   {"yemek_masasi", 0.75f, lowTable},
    {"calisma_masasi", 0.75f, lowTable}, {"sandalye", 0.90f, chair},
    {"tezgah", 0.90f, counter},      {"ada", 0.90f, counter},
    {"buzdolabi", 1.90f, solid},     {"yatak", 0.55f, bed},
    {"gardirop", 2.20f, solid},      {"lavabo", 0.85f, basin},
    {"dus", 2.00f, shower},          {"kutu", 0.80f, solid},
};

}  // namespace

void addFurniture(motor::Mesh& mesh, const Furniture& f, const std::string& where)
{
    for (const Kind& k : kKinds) {
        if (f.type == k.name) {
            const motor::Transform base{motor::rotY(f.rotationDeg * motor::kPi / 180.0f), {f.x, 0, f.z}};
            k.build(Local(mesh, base), f.width, f.depth, f.height > 0 ? f.height : k.defaultHeight);
            return;
        }
    }
    throw std::runtime_error(where + ": bilinmeyen esya tipi '" + f.type + "'");
}

}  // namespace daire
