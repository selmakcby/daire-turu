// Beyaz maket renkleri: duvar beyaz, zemin acik gri, esyalar beyaz/acik gri tonlari.
#pragma once

#include "mesh.h"

namespace daire::palet {

const motor::Color kWall{0.94f, 0.94f, 0.94f};
const motor::Color kCeiling{0.88f, 0.88f, 0.88f};  // tavan alti yalniz ortam isigi alir
const motor::Color kFloor{0.62f, 0.62f, 0.61f};
const motor::Color kBackground{0.95f, 0.95f, 0.95f};  // tum duvar yuzlerinden en az 0,08 acik
const motor::Color kSoft{0.93f, 0.92f, 0.90f};     // koltuk, yatak (dosemeli)
const motor::Color kCabinet{0.84f, 0.84f, 0.83f};  // dolap govdeleri, tezgah, masa ayaklari
const motor::Color kTop{0.96f, 0.96f, 0.95f};      // tabla ve tezgah ustu
const motor::Color kAccent{0.70f, 0.70f, 0.70f};   // TV ekrani, lavabo haznesi

}  // namespace daire::palet
