#include "maket.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>
#include <vector>

#include "esyalar.h"
#include "palet.h"

namespace daire {

namespace {

using motor::Vec3;

constexpr float kEps = 1e-3f;
constexpr float kSlabThickness = 0.1f;     // zemin ve tavan plakasi
constexpr float kRailThickness = 0.06f;    // balkon korkulugu
constexpr float kMinPieceLength = 0.01f;

struct Span {
    float a, b;
};

// Ayni dogru uzerindeki oda kenarlari: x boyunca (z sabit) ya da z boyunca (x sabit).
struct WallLine {
    bool alongX;
    float coord;
    std::vector<Span> spans;
};

// Bir duvar parcasi: dogru boyunca [a, b], yukseklikte [y0, y1].
struct Piece {
    float a, b, y0, y1;
};

void addEdge(std::vector<WallLine>& lines, bool alongX, float coord, Span span)
{
    for (WallLine& line : lines) {
        if (line.alongX == alongX && std::fabs(line.coord - coord) < kEps) {
            line.spans.push_back(span);
            return;
        }
    }
    lines.push_back({alongX, coord, {span}});
}

std::vector<Span> mergeSpans(std::vector<Span> spans)
{
    std::sort(spans.begin(), spans.end(), [](Span l, Span r) { return l.a < r.a; });
    std::vector<Span> merged;
    for (const Span& s : spans) {
        if (!merged.empty() && s.a <= merged.back().b + kEps) {
            merged.back().b = std::max(merged.back().b, s.b);
        } else {
            merged.push_back(s);
        }
    }
    return merged;
}

std::vector<WallLine> collectWallLines(const std::vector<Room>& rooms)
{
    std::vector<WallLine> lines;
    for (const Room& r : rooms) {
        addEdge(lines, true, r.z, {r.x, r.x + r.width});
        addEdge(lines, true, r.z + r.depth, {r.x, r.x + r.width});
        addEdge(lines, false, r.x, {r.z, r.z + r.depth});
        addEdge(lines, false, r.x + r.width, {r.z, r.z + r.depth});
    }
    for (WallLine& line : lines) {
        line.spans = mergeSpans(line.spans);
    }
    return lines;
}

float alongOf(const WallLine& line, float x, float z) { return line.alongX ? x : z; }
float acrossOf(const WallLine& line, float x, float z) { return line.alongX ? z : x; }

bool liesOn(const Opening& o, const WallLine& line, Span span)
{
    const float along = alongOf(line, o.x, o.z);
    return std::fabs(acrossOf(line, o.x, o.z) - line.coord) < kEps && along > span.a &&
           along < span.b;
}

// Bir duvar araligini aciklik yerlerinden keser; ara bolumlere denizlik/lento birakir.
std::vector<Piece> cutSpan(Span span, std::vector<const Opening*> openings, const WallLine& line,
                           float height, float halfThickness)
{
    std::sort(openings.begin(), openings.end(), [&](const Opening* l, const Opening* r) {
        return alongOf(line, l->x, l->z) < alongOf(line, r->x, r->z);
    });
    std::vector<Piece> pieces;
    float cursor = span.a - halfThickness;  // koseler kapansin diye uclar uzatilir
    for (const Opening* o : openings) {
        const float center = alongOf(line, o->x, o->z);
        const float o0 = center - o->width * 0.5f, o1 = center + o->width * 0.5f;
        pieces.push_back({cursor, o0, 0.0f, height});
        if (o->bottom > 0.0f) {
            pieces.push_back({o0, o1, 0.0f, o->bottom});
        }
        if (o->top < height) {
            pieces.push_back({o0, o1, o->top, height});
        }
        cursor = o1;
    }
    pieces.push_back({cursor, span.b + halfThickness, 0.0f, height});
    return pieces;
}

void addPiece(Model& model, const WallLine& line, const Piece& p, float halfThickness)
{
    if (p.b - p.a < kMinPieceLength) {
        return;
    }
    const float mid = 0.5f * (p.a + p.b), half = 0.5f * (p.b - p.a);
    const Vec3 lo = line.alongX ? Vec3{p.a, p.y0, line.coord - halfThickness}
                                : Vec3{line.coord - halfThickness, p.y0, p.a};
    const Vec3 hi = line.alongX ? Vec3{p.b, p.y1, line.coord + halfThickness}
                                : Vec3{line.coord + halfThickness, p.y1, p.b};
    motor::addBoxMinMax(model.shell, lo, hi, palet::kWall);
    if (p.y0 < kEps) {  // tabana inen parca yuruyusu engeller (lento engellemez)
        const float x = line.alongX ? mid : line.coord, z = line.alongX ? line.coord : mid;
        const float hx = line.alongX ? half : halfThickness, hz = line.alongX ? halfThickness : half;
        model.obstacles.push_back({"duvar", x, z, hx, hz, 0.0f});
    }
}

void addWalls(Model& model, const Plan& plan, const std::vector<WallLine>& lines)
{
    const float halfThickness = plan.wallThickness * 0.5f;
    std::vector<bool> used(plan.openings.size(), false);
    for (const WallLine& line : lines) {
        for (const Span& span : line.spans) {
            std::vector<const Opening*> onSpan;
            for (std::size_t i = 0; i < plan.openings.size(); ++i) {
                if (!used[i] && liesOn(plan.openings[i], line, span)) {
                    used[i] = true;
                    onSpan.push_back(&plan.openings[i]);
                }
            }
            for (const Piece& p : cutSpan(span, onSpan, line, plan.wallHeight, halfThickness)) {
                addPiece(model, line, p, halfThickness);
            }
        }
    }
    for (std::size_t i = 0; i < used.size(); ++i) {
        if (!used[i]) {
            throw std::runtime_error("acikliklar[" + std::to_string(i) +
                                     "] hicbir duvar cizgisinin uzerinde degil");
        }
    }
}

void addSlab(motor::Mesh& mesh, float x, float z, float width, float depth, float y0, float pad,
             motor::Color color)
{
    motor::addBoxMinMax(mesh, {x - pad, y0, z - pad}, {x + width + pad, y0 + kSlabThickness, z + depth + pad},
                     color);
}

bool edgeTouchesWall(const std::vector<WallLine>& lines, bool alongX, float coord, Span edge)
{
    for (const WallLine& line : lines) {
        if (line.alongX != alongX || std::fabs(line.coord - coord) > kEps) {
            continue;
        }
        for (const Span& s : line.spans) {
            if (std::min(s.b, edge.b) - std::max(s.a, edge.a) > kEps) {
                return true;
            }
        }
    }
    return false;
}

void addRail(Model& model, bool alongX, float coord, Span edge, float height)
{
    const float h = kRailThickness * 0.5f;
    const Vec3 lo = alongX ? Vec3{edge.a - h, 0, coord - h} : Vec3{coord - h, 0, edge.a - h};
    const Vec3 hi = alongX ? Vec3{edge.b + h, height, coord + h} : Vec3{coord + h, height, edge.b + h};
    motor::addBoxMinMax(model.shell, lo, hi, palet::kWall);
    const Vec3 c = (lo + hi) * 0.5f;
    model.obstacles.push_back({"korkuluk", c.x, c.z, (hi.x - lo.x) * 0.5f, (hi.z - lo.z) * 0.5f, 0});
}

// Balkon: zemin plakasi + binaya degmeyen kenarlarda korkuluk.
void addBalcony(Model& model, const Balcony& b, const std::vector<WallLine>& lines)
{
    if (!b.present) {
        return;
    }
    addSlab(model.shell, b.x, b.z, b.width, b.depth, -kSlabThickness, 0.0f, palet::kFloor);
    const Span alongX{b.x, b.x + b.width}, alongZ{b.z, b.z + b.depth};
    const struct {
        bool alongX;
        float coord;
        Span span;
    } edges[] = {{true, b.z, alongX}, {true, b.z + b.depth, alongX},
                 {false, b.x, alongZ}, {false, b.x + b.width, alongZ}};
    for (const auto& e : edges) {
        if (!edgeTouchesWall(lines, e.alongX, e.coord, e.span)) {
            addRail(model, e.alongX, e.coord, e.span, b.railing);
        }
    }
}

}  // namespace

Model buildModel(const Plan& plan)
{
    Model model;
    const std::vector<WallLine> lines = collectWallLines(plan.rooms);
    addWalls(model, plan, lines);
    const float pad = plan.wallThickness * 0.5f;
    for (const Room& r : plan.rooms) {
        addSlab(model.shell, r.x, r.z, r.width, r.depth, -kSlabThickness, pad, palet::kFloor);
        addSlab(model.ceiling, r.x, r.z, r.width, r.depth, plan.wallHeight, pad, palet::kCeiling);
    }
    addBalcony(model, plan.balcony, lines);
    for (std::size_t i = 0; i < plan.furniture.size(); ++i) {
        const Furniture& f = plan.furniture[i];
        addFurniture(model.furniture, f, "esyalar[" + std::to_string(i) + "]");
        model.obstacles.push_back({f.type, f.x, f.z, f.width * 0.5f, f.depth * 0.5f, f.rotationDeg});
    }
    return model;
}

float clearance(const std::vector<Obstacle>& obstacles, motor::Vec3 p, std::string& nearest)
{
    float best = 1e9f;
    for (const Obstacle& o : obstacles) {
        const Vec3 local = motor::rotY(-o.rotationDeg * motor::kPi / 180.0f) * Vec3{p.x - o.x, 0, p.z - o.z};
        const float qx = std::max(std::fabs(local.x) - o.halfWidth, 0.0f);
        const float qz = std::max(std::fabs(local.z) - o.halfDepth, 0.0f);
        const float d = std::sqrt(qx * qx + qz * qz);
        if (d < best) {
            best = d;
            nearest = o.label;
        }
    }
    return best;
}

}  // namespace daire
