// Daire plani veri modeli: plan.json'dan okunur. Butun olculer metre, acilar derece.
// Kat plani: x = dogu (saga), z = guney (asagi); y = yukari. Oda koseleri kuzeybati kosesidir.
#pragma once

#include <string>
#include <vector>

#include "math3d.h"

namespace daire {

struct Room {
    std::string name;
    float x, z, width, depth;  // width x boyunca, depth z boyunca
};

// Duvar uzerindeki aciklik. (x, z) duvar cizgisi uzerinde, acikligin ortasi.
struct Opening {
    bool isDoor;
    float x, z, width;
    float bottom, top;  // kapi: 0..yukseklik; pencere: denizlik..ust
};

struct Balcony {
    bool present = false;
    float x = 0, z = 0, width = 0, depth = 0, railing = 1.0f;
};

// Esya: (x, z) taban izinin ortasi. width yerel x, depth yerel z boyunca.
// rotationDeg: 0 = on yuzu +z (guney), 90 = +x (dogu), 180 = -z (kuzey), 270 = -x (bati).
struct Furniture {
    std::string type;
    float x, z, width, depth, height;  // height < 0: tipin varsayilani
    float rotationDeg;
};

enum class ShotKind { Orbit, Walk };

struct Shot {
    int number, firstFrame, lastFrame;
    float lensMm;
    bool ceiling;
    ShotKind kind;
    // yorunge
    motor::Vec3 center;
    float radius = 0, elevationDeg = 0, startDeg = 0, sweepDeg = 0;
    // yuruyus
    float eyeHeight = 1.5f, lookAhead = 1.2f, lookDrop = 0.1f;
    std::vector<motor::Vec3> path;  // y = 0; goz yuksekligi ayrica
};

struct Plan {
    std::string name;
    float wallHeight, wallThickness;
    int width, height, fps;
    std::vector<Room> rooms;
    std::vector<Opening> openings;
    Balcony balcony;
    std::vector<Furniture> furniture;
    std::vector<Shot> shots;
};

// Hata durumunda std::runtime_error atar (hangi alan, hangi oge).
Plan loadPlan(const std::string& path);

}  // namespace daire
