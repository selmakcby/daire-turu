#include "plan.h"

#include <exception>
#include <stdexcept>
#include <string>
#include <vector>

#include "json.h"

namespace daire {

namespace {

using motor::json::Value;

constexpr float kDefaultDoorHeight = 2.1f;
constexpr float kDefaultSill = 0.9f;
constexpr float kDefaultWindowTop = 2.2f;

float num(const Value& v, const char* key) { return static_cast<float>(v[key].number()); }
float numOr(const Value& v, const char* key, float fallback)
{
    return static_cast<float>(v.numberOr(key, fallback));
}

// Hata mesajina hangi bolum/oge oldugunu ekler.
template <typename Fn>
auto withContext(const std::string& where, Fn fn)
{
    try {
        return fn();
    } catch (const std::exception& e) {
        throw std::runtime_error(where + ": " + e.what());
    }
}

Room readRoom(const Value& v)
{
    return {v["ad"].string(), num(v, "x"), num(v, "z"), num(v, "en"), num(v, "derinlik")};
}

Opening readOpening(const Value& v)
{
    const std::string kind = v["tip"].string();
    if (kind != "kapi" && kind != "pencere") {
        throw std::runtime_error("tip 'kapi' ya da 'pencere' olmali: " + kind);
    }
    const bool door = kind == "kapi";
    return {door,
            num(v, "x"),
            num(v, "z"),
            num(v, "en"),
            door ? 0.0f : numOr(v, "alt", kDefaultSill),
            door ? numOr(v, "yukseklik", kDefaultDoorHeight) : numOr(v, "ust", kDefaultWindowTop)};
}

Furniture readFurniture(const Value& v)
{
    return {v["tip"].string(), num(v, "x"),      num(v, "z"), num(v, "en"),
            num(v, "derinlik"), numOr(v, "yukseklik", -1.0f), numOr(v, "donus", 0.0f)};
}

motor::Vec3 readPoint(const Value& v)
{
    const auto& a = v.array();
    if (a.size() != 2) {
        throw std::runtime_error("yol noktasi [x, z] olmali");
    }
    return {static_cast<float>(a[0].number()), 0.0f, static_cast<float>(a[1].number())};
}

void readOrbit(const Value& v, Shot& shot)
{
    const auto& c = v["merkez"].array();
    if (c.size() != 3) {
        throw std::runtime_error("merkez [x, y, z] olmali");
    }
    shot.center = {static_cast<float>(c[0].number()), static_cast<float>(c[1].number()),
                   static_cast<float>(c[2].number())};
    shot.radius = num(v, "yaricap");
    shot.elevationDeg = num(v, "yukseklik_acisi");
    shot.startDeg = num(v, "baslangic_acisi");
    shot.sweepDeg = num(v, "donus_acisi");
}

void readWalk(const Value& v, Shot& shot)
{
    shot.eyeHeight = numOr(v, "goz_yuksekligi", shot.eyeHeight);
    shot.lookAhead = numOr(v, "ileri_bakis", shot.lookAhead);
    shot.lookDrop = numOr(v, "bakis_egimi", shot.lookDrop);
    for (const Value& p : v["yol"].array()) {
        shot.path.push_back(readPoint(p));
    }
}

Shot readShot(const Value& v)
{
    Shot shot{};
    shot.number = static_cast<int>(num(v, "no"));
    shot.firstFrame = static_cast<int>(num(v, "bas"));
    shot.lastFrame = static_cast<int>(num(v, "son"));
    shot.lensMm = num(v, "lens");
    shot.ceiling = v.boolOr("tavan", false);
    const std::string kind = v["tip"].string();
    if (kind == "yorunge") {
        shot.kind = ShotKind::Orbit;
        readOrbit(v, shot);
    } else if (kind == "yuruyus") {
        shot.kind = ShotKind::Walk;
        readWalk(v, shot);
    } else {
        throw std::runtime_error("plan tipi 'yorunge' ya da 'yuruyus' olmali: " + kind);
    }
    return shot;
}

Balcony readBalcony(const Value& root)
{
    if (!root.has("balkon")) {
        return {};
    }
    const Value& v = root["balkon"];
    return {true, num(v, "x"), num(v, "z"), num(v, "en"), num(v, "derinlik"),
            numOr(v, "korkuluk", 1.0f)};
}

// Kesimler tam karede: planlar 0'dan bosluksuz, cakismasiz dizilmeli.
void validateShots(const std::vector<Shot>& shots)
{
    int expected = 0;
    for (const Shot& s : shots) {
        if (s.firstFrame != expected || s.lastFrame <= s.firstFrame) {
            throw std::runtime_error("plan " + std::to_string(s.number) + " kare araligi hatali");
        }
        expected = s.lastFrame + 1;
    }
    if (shots.empty()) {
        throw std::runtime_error("en az bir kamera plani gerekli");
    }
}

template <typename T, typename Reader>
std::vector<T> readList(const Value& root, const char* key, Reader reader)
{
    std::vector<T> out;
    const auto& items = root[key].array();
    for (std::size_t i = 0; i < items.size(); ++i) {
        const std::string where = std::string(key) + "[" + std::to_string(i) + "]";
        out.push_back(withContext(where, [&] { return reader(items[i]); }));
    }
    return out;
}

}  // namespace

Plan loadPlan(const std::string& path)
{
    const Value root = motor::json::parseFile(path);
    return withContext(path, [&] {
        Plan plan;
        plan.name = root["ad"].string();
        const Value& wall = root["duvar"];
        plan.wallHeight = num(wall, "yukseklik");
        plan.wallThickness = num(wall, "kalinlik");
        const Value& video = root["video"];
        plan.width = static_cast<int>(num(video, "genislik"));
        plan.height = static_cast<int>(num(video, "yukseklik"));
        plan.fps = static_cast<int>(num(video, "fps"));
        plan.rooms = readList<Room>(root, "odalar", readRoom);
        plan.openings = readList<Opening>(root, "acikliklar", readOpening);
        plan.balcony = readBalcony(root);
        plan.furniture = readList<Furniture>(root, "esyalar", readFurniture);
        plan.shots = readList<Shot>(root, "planlar", readShot);
        validateShots(plan.shots);
        return plan;
    });
}

}  // namespace daire
