#include "renderer.h"

#include <algorithm>
#include <cmath>

namespace motor {

namespace {

constexpr float kSensorWidthMm = 36.0f;   // 35 mm tam kare
constexpr float kNearPlane = 0.05f;       // m
constexpr double kGuardBandPx = 4096.0;   // ekran disi kirpma payi
constexpr double kMinArea = 1e-9;
constexpr float kSkyBlendElevation = 0.45f;  // ufuktan tepeye gecis (sin aci)
constexpr float kParallelLimit = 0.999f;     // tam asagi/yukari bakis esigi
constexpr int kMaxClipVertices = 16;

struct Plane {
    float a, b, c, e;  // a*x + b*y + c*d + e >= 0 icerisi
    float distance(Vec3 p) const { return a * p.x + b * p.y + c * p.z + e; }
};

std::uint8_t toByte(float v)
{
    return static_cast<std::uint8_t>(std::lround(clamp01(v) * 255.0f));
}

Color mix(Color a, Color b, float t)
{
    return {lerp(a.r, b.r, t), lerp(a.g, b.g, t), lerp(a.b, b.b, t)};
}

double edge(double ax, double ay, double bx, double by, double px, double py)
{
    return (bx - ax) * (py - ay) - (by - ay) * (px - ax);
}

int clipAgainst(const Plane& plane, const Vec3* in, int count, Vec3* out)
{
    int written = 0;
    for (int i = 0; i < count; ++i) {
        const Vec3 a = in[i];
        const Vec3 b = in[(i + 1) % count];
        const float da = plane.distance(a);
        const float db = plane.distance(b);
        if (da >= 0.0f) {
            out[written++] = a;
        }
        if ((da >= 0.0f) != (db >= 0.0f)) {
            out[written++] = lerp(a, b, da / (da - db));
        }
    }
    return written;
}

}  // namespace

Renderer::Renderer(int width, int height, int supersample)
    : outWidth_(width),
      outHeight_(height),
      supersample_(supersample),
      width_(width * supersample),
      height_(height * supersample),
      color_(static_cast<std::size_t>(width_) * height_ * 3),
      depth_(static_cast<std::size_t>(width_) * height_),
      output_(static_cast<std::size_t>(width) * height * 3)
{
}

void Renderer::beginFrame(const Camera& camera, const Atmosphere& atmosphere)
{
    const Vec3 forward = normalize(camera.target - camera.position);
    const bool vertical = std::fabs(forward.y) > kParallelLimit;
    // Tam dikey bakista ekranin ustu kuzey/guney olur; +x yine ekranin sagi kalir.
    const Vec3 upHint = vertical ? Vec3{0, 0, forward.y < 0.0f ? -1.0f : 1.0f} : Vec3{0, 1, 0};
    const Vec3 right = normalize(cross(forward, upHint));
    view_.position = camera.position;
    view_.forward = forward;
    view_.right = right;
    view_.up = cross(right, forward);
    view_.focalPx = width_ * camera.focalMm / kSensorWidthMm;
    view_.centerX = width_ * 0.5;
    view_.centerY = height_ * 0.5;
    atmosphere_ = atmosphere;
    std::fill(depth_.begin(), depth_.end(), 0.0f);
    paintSky();
}

void Renderer::paintSky()
{
    const double f = view_.focalPx;
    for (int y = 0; y < height_; ++y) {
        const double dy = view_.centerY - (y + 0.5);
        for (int x = 0; x < width_; ++x) {
            const double dx = (x + 0.5) - view_.centerX;
            const double dirY = view_.forward.y * f + view_.right.y * dx + view_.up.y * dy;
            const double elevation = dirY / std::sqrt(f * f + dx * dx + dy * dy);
            const float t = smoothstep01(static_cast<float>(elevation) / kSkyBlendElevation);
            const Color sky = mix(atmosphere_.horizon, atmosphere_.zenith, t);
            const std::size_t i = (static_cast<std::size_t>(y) * width_ + x) * 3;
            color_[i] = toByte(sky.r);
            color_[i + 1] = toByte(sky.g);
            color_[i + 2] = toByte(sky.b);
        }
    }
}

void Renderer::draw(const Mesh& mesh)
{
    for (const Triangle& tri : mesh) {
        drawTriangle(tri);
    }
}

Color Renderer::shade(const Triangle& tri) const
{
    const float light = std::max(0.0f, dot(tri.normal, atmosphere_.sunDirection));
    const float fillLight = std::max(0.0f, dot(tri.normal, atmosphere_.fillDirection));
    const float k = atmosphere_.ambient + atmosphere_.diffuse * light + atmosphere_.fill * fillLight;
    return {tri.color.r * k, tri.color.g * k, tri.color.b * k};
}

void Renderer::drawTriangle(const Triangle& tri)
{
    if (dot(tri.normal, tri.v[0] - view_.position) >= 0.0f) {
        return;  // arka yuz
    }
    Vec3 poly[kMaxClipVertices];
    for (int i = 0; i < 3; ++i) {
        const Vec3 rel = tri.v[i] - view_.position;
        poly[i] = {dot(rel, view_.right), dot(rel, view_.up), dot(rel, view_.forward)};
    }
    const int count = clipToFrustum(poly, 3);
    if (count < 3) {
        return;
    }
    const Color color = shade(tri);
    const ScreenVertex first = project(poly[0]);
    for (int i = 1; i + 1 < count; ++i) {
        rasterize(first, project(poly[i]), project(poly[i + 1]), color);
    }
}

// Yakin duzlem + koruma bantli dort yan duzlem (Sutherland-Hodgman).
int Renderer::clipToFrustum(Vec3* poly, int count) const
{
    const float f = static_cast<float>(view_.focalPx);
    const float gx = static_cast<float>(view_.centerX + kGuardBandPx);
    const float gy = static_cast<float>(view_.centerY + kGuardBandPx);
    const Plane planes[] = {
        {0, 0, 1, -kNearPlane}, {-f, 0, gx, 0}, {f, 0, gx, 0}, {0, -f, gy, 0}, {0, f, gy, 0},
    };
    Vec3 scratch[kMaxClipVertices];
    for (const Plane& plane : planes) {
        count = clipAgainst(plane, poly, count, scratch);
        std::copy(scratch, scratch + count, poly);
        if (count < 3) {
            return 0;
        }
    }
    return count;
}

Renderer::ScreenVertex Renderer::project(Vec3 p) const
{
    const double inv = 1.0 / p.z;
    return {view_.centerX + p.x * inv * view_.focalPx, view_.centerY - p.y * inv * view_.focalPx,
            inv};
}

void Renderer::rasterize(const ScreenVertex& a, const ScreenVertex& b, const ScreenVertex& c,
                         Color color)
{
    const double area = edge(a.x, a.y, b.x, b.y, c.x, c.y);
    if (std::fabs(area) < kMinArea) {
        return;
    }
    const int minX = std::max(0, static_cast<int>(std::floor(std::min({a.x, b.x, c.x}))));
    const int maxX = std::min(width_ - 1, static_cast<int>(std::ceil(std::max({a.x, b.x, c.x}))));
    const int minY = std::max(0, static_cast<int>(std::floor(std::min({a.y, b.y, c.y}))));
    const int maxY = std::min(height_ - 1, static_cast<int>(std::ceil(std::max({a.y, b.y, c.y}))));
    const double inv = 1.0 / area;
    // Agirlik merkezi koordinatlari x'e gore dogrusal: satir basinda hesapla, adimla.
    const double stepA = -(c.y - b.y) * inv, stepB = -(a.y - c.y) * inv, stepC = -(b.y - a.y) * inv;
    for (int y = minY; y <= maxY; ++y) {
        const double py = y + 0.5, px = minX + 0.5;
        double wa = edge(b.x, b.y, c.x, c.y, px, py) * inv;
        double wb = edge(c.x, c.y, a.x, a.y, px, py) * inv;
        double wc = edge(a.x, a.y, b.x, b.y, px, py) * inv;
        const std::size_t row = static_cast<std::size_t>(y) * width_;
        for (int x = minX; x <= maxX; ++x, wa += stepA, wb += stepB, wc += stepC) {
            if (wa < 0.0 || wb < 0.0 || wc < 0.0) {
                continue;
            }
            const float invDepth = static_cast<float>(wa * a.invDepth + wb * b.invDepth + wc * c.invDepth);
            const std::size_t index = row + x;
            if (invDepth > depth_[index]) {
                writePixel(index, color, invDepth);
            }
        }
    }
}

void Renderer::writePixel(std::size_t index, Color color, float invDepth)
{
    depth_[index] = invDepth;
    const float distance = 1.0f / invDepth;
    const float span = atmosphere_.fogEnd - atmosphere_.fogStart;
    const float fog = atmosphere_.fogMax * clamp01((distance - atmosphere_.fogStart) / span);
    const Color fogged = mix(color, atmosphere_.horizon, fog);
    color_[index * 3] = toByte(fogged.r);
    color_[index * 3 + 1] = toByte(fogged.g);
    color_[index * 3 + 2] = toByte(fogged.b);
}

const std::vector<std::uint8_t>& Renderer::resolve()
{
    const int samples = supersample_ * supersample_;
    for (int y = 0; y < outHeight_; ++y) {
        for (int x = 0; x < outWidth_; ++x) {
            int sum[3] = {0, 0, 0};
            for (int sy = 0; sy < supersample_; ++sy) {
                const std::size_t row = static_cast<std::size_t>(y * supersample_ + sy) * width_;
                for (int sx = 0; sx < supersample_; ++sx) {
                    const std::size_t i = (row + x * supersample_ + sx) * 3;
                    sum[0] += color_[i];
                    sum[1] += color_[i + 1];
                    sum[2] += color_[i + 2];
                }
            }
            const std::size_t o = (static_cast<std::size_t>(y) * outWidth_ + x) * 3;
            for (int ch = 0; ch < 3; ++ch) {
                output_[o + ch] = static_cast<std::uint8_t>((sum[ch] + samples / 2) / samples);
            }
        }
    }
    return output_;
}

}  // namespace motor
