// Esya tipleri: kutu ve silindirlerden, gercekci oranlarda.
// Tipler: koltuk, sehpa, tv_unitesi, yemek_masasi, calisma_masasi, sandalye, tezgah, ada,
// buzdolabi, yatak, gardirop, lavabo, dus, kutu.
#pragma once

#include <string>

#include "mesh.h"
#include "plan.h"

namespace daire {

// Bilinmeyen tipte std::runtime_error atar (where: hata mesajindaki konum).
void addFurniture(motor::Mesh& mesh, const Furniture& f, const std::string& where);

}  // namespace daire
