// Daire turu: plan.json'dan beyaz maket kurar, kamera planlarini H.264 MP4 olarak cizer.
// Kullanim: daire-turu [--plan plan.json] [--shot N] [--out dosya.mp4]
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <optional>
#include <string>
#include <vector>

#include "maket.h"
#include "palet.h"
#include "plan.h"
#include "renderer.h"
#include "smooth_path.h"
#include "video_pipe.h"

namespace {

using motor::Vec3;

constexpr int kSupersample = 3;           // kenar yumusatma: piksel basina 3x3 ornek
constexpr float kMinClearance = 0.5f;     // yuruyuste duvar/esyaya en az uzaklik (m)
constexpr float kDegPerRad = 180.0f / motor::kPi;

// Yumusak, yonlu golgeleme. Duvar yuzleri: dogu 0,86 / bati 0,80 / guney 0,72 / kuzey 0,68,
// ust yuzler 0,92. Bir kosede bulusan x ve z yuzleri en az 0,08 farkla ayrilir.
const motor::Atmosphere kLight{daire::palet::kBackground, daire::palet::kBackground,
                               motor::normalize({0.595f, 0.793f, 0.132f}),
                               /*ambient*/ 0.68f, /*diffuse*/ 0.30f,
                               /*fog yok*/ 1.0f, 2.0f, 0.0f,
                               {-1.0f, 0.0f, 0.0f}, /*fill*/ 0.12f};

struct Options {
    std::string plan = "plan.json";
    std::string out = "daire-maket.mp4";
    int shot = 0;  // 0 = hepsi
};

std::optional<Options> parseOptions(int argc, char** argv)
{
    Options o;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        const bool hasValue = i + 1 < argc;
        if (arg == "--plan" && hasValue) {
            o.plan = argv[++i];
        } else if (arg == "--out" && hasValue) {
            o.out = argv[++i];
        } else if (arg == "--shot" && hasValue) {
            o.shot = std::atoi(argv[++i]);
        } else {
            return std::nullopt;
        }
    }
    return o;
}

// Bir planin kamerasini her karede verir: yorunge ya da sabit hizli yuruyus.
class ShotCamera {
public:
    explicit ShotCamera(const daire::Shot& shot) : shot_(shot)
    {
        if (shot.kind == daire::ShotKind::Walk) {
            path_.emplace(shot.path);
        }
    }

    motor::Camera at(int local) const
    {
        const float t = static_cast<float>(local) / (shot_.lastFrame - shot_.firstFrame);
        return shot_.kind == daire::ShotKind::Orbit ? orbit(t) : walk(t);
    }

    float pathLength() const { return path_ ? path_->length() : 0.0f; }

private:
    motor::Camera orbit(float t) const
    {
        const float azimuth = (shot_.startDeg + shot_.sweepDeg * t) / kDegPerRad;
        const float elevation = shot_.elevationDeg / kDegPerRad;
        const float ground = shot_.radius * std::cos(elevation);
        const Vec3 offset{ground * std::cos(azimuth), shot_.radius * std::sin(elevation),
                          ground * std::sin(azimuth)};
        return {shot_.center + offset, shot_.center, shot_.lensMm};
    }

    // Sabit hiz: yay uzunlugu zamanla dogrusal. Bakis yolun ileri_bakis metre ilerisine.
    motor::Camera walk(float t) const
    {
        const float s = t * path_->length();
        const Vec3 eye{0, shot_.eyeHeight, 0};
        const Vec3 ahead = path_->at(s + shot_.lookAhead) + eye - Vec3{0, shot_.lookDrop, 0};
        return {path_->at(s) + eye, ahead, shot_.lensMm};
    }

    const daire::Shot& shot_;
    std::optional<motor::SmoothPath> path_;
};

float yawOf(const motor::Camera& c)
{
    const Vec3 d = c.target - c.position;
    return std::atan2(d.z, d.x) * kDegPerRad;
}

// Yuruyus denetimi: en yakin engel ve en hizli donus (derece/sn). Uyari varsa false.
bool reportWalk(const daire::Shot& shot, const ShotCamera& cam, const daire::Model& model, int fps)
{
    float minClear = 1e9f, maxTurn = 0.0f;
    std::string nearest;
    const int frames = shot.lastFrame - shot.firstFrame;
    for (int f = 0; f <= frames; ++f) {
        std::string label;
        const motor::Camera c = cam.at(f);
        const float d = daire::clearance(model.obstacles, c.position, label);
        if (d < minClear) {
            minClear = d;
            nearest = label;
        }
        if (f > 0) {
            float turn = std::fabs(yawOf(c) - yawOf(cam.at(f - 1)));
            turn = std::min(turn, 360.0f - turn);
            maxTurn = std::max(maxTurn, turn * fps);
        }
    }
    const float speed = cam.pathLength() * fps / frames;
    std::fprintf(stderr, "  yol %.2f m, hiz %.2f m/sn, en yakin engel %.2f m (%s), en hizli donus %.0f derece/sn\n",
                 cam.pathLength(), speed, minClear, nearest.c_str(), maxTurn);
    if (minClear < kMinClearance) {
        std::fprintf(stderr, "  UYARI: kamera %.2f m'den fazla yaklasiyor\n", kMinClearance);
        return false;
    }
    return true;
}

bool renderShot(const daire::Plan& plan, const daire::Shot& shot, const daire::Model& model,
                motor::Renderer& renderer, motor::VideoPipe& video)
{
    std::fprintf(stderr, "plan %d: kare %d-%d\n", shot.number, shot.firstFrame, shot.lastFrame);
    const ShotCamera cam(shot);
    if (shot.kind == daire::ShotKind::Walk) {
        reportWalk(shot, cam, model, plan.fps);
    }
    for (int f = shot.firstFrame; f <= shot.lastFrame; ++f) {
        renderer.beginFrame(cam.at(f - shot.firstFrame), kLight);
        renderer.draw(model.shell);
        renderer.draw(model.furniture);
        if (shot.ceiling) {
            renderer.draw(model.ceiling);
        }
        if (!video.write(renderer.resolve())) {
            std::fprintf(stderr, "ffmpeg borusuna yazilamadi (kare %d)\n", f);
            return false;
        }
    }
    return true;
}

int run(const Options& options)
{
    const daire::Plan plan = daire::loadPlan(options.plan);
    const daire::Model model = daire::buildModel(plan);
    const int shotCount = static_cast<int>(plan.shots.size());
    if (options.shot < 0 || options.shot > shotCount) {
        std::fprintf(stderr, "--shot 1-%d araliginda olmali\n", shotCount);
        return 2;
    }
    motor::VideoPipe video(options.out, plan.width, plan.height, plan.fps);
    if (!video.isOpen()) {
        std::fprintf(stderr, "ffmpeg baslatilamadi\n");
        return 1;
    }
    motor::Renderer renderer(plan.width, plan.height, kSupersample);
    for (const daire::Shot& shot : plan.shots) {
        const bool selected = options.shot == 0 || options.shot == shot.number;
        if (selected && !renderShot(plan, shot, model, renderer, video)) {
            return 1;
        }
    }
    return video.close() == 0 ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv)
{
    const std::optional<Options> options = parseOptions(argc, argv);
    if (!options) {
        std::fprintf(stderr, "kullanim: %s [--plan plan.json] [--shot N] [--out dosya.mp4]\n", argv[0]);
        return 2;
    }
    try {
        return run(*options);
    } catch (const std::exception& e) {
        std::fprintf(stderr, "hata: %s\n", e.what());
        return 1;
    }
}
