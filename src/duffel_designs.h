// The 15 duffel designs: their names and how often each comes up (INI settings DuffelDesign
// and SpecificDuffel).
// CarryAll.cpp includes this inside its private namespace, before the settings.
#pragma once

struct DuffelDesign {
    uint32_t item;     // the game's item type, which decides the design
    const char* name;  // in CarryAll.ini
    const char* label; // in VISE Menu
    uint32_t weight;   // chance with RandomLessPink, compared to the others. 0 = never
};
// The weights add up to 100, so each one is also a percentage. Another total works too.
// All 15 were worn in the game. The list of types comes from ACDevkit/Kerosene (MIT).
constexpr DuffelDesign DUFFEL_DESIGNS[]{
    {SECOND_BAG_HASH, "Black",        "Black",                 20},
    {0x352A05E1u,     "Gray",         "Gray",                  16},
    {0x970D49AEu,     "Brown",        "Brown",                 16},
    {0x7B719277u,     "LightGray",    "Light gray",            12},
    {0x48AF2CEBu,     "Green",        "Green",                 12},
    {0x8F43B903u,     "Burgundy",     "Burgundy",              6},
    {0x5E735873u,     "BlueRed",      "Blue and red",          4},
    {0xEAC6F008u,     "RedBlack",     "Red and black",         4},
    {0xCAF9B06Eu,     "BrownPattern", "Brown pattern",         3},
    {0xAE2777E2u,     "GreenCamo",    "Light green camo",      2},
    {CANDIDATE_HASH,  "SwingerClub",  "Swinger Club (blue)",   1},
    {0xBD1414A3u,     "Floral",       "Red and green floral",  1},
    {0x1D37D4E9u,     "Pink",         "Pink",                  1},
    {0xDFFCDA74u,     "PinkCheetah",  "Pink cheetah",          1},
    {0xFAE51158u,     "Eris",         "Eris (pink and red)",   1}};

constexpr uint32_t total_weight() {
    uint32_t total = 0;
    for (const DuffelDesign& design : DUFFEL_DESIGNS) total += design.weight;
    return total;
}
static_assert(total_weight() > 0, "at least one design needs a weight");

// `random`: any source of random numbers, such as std::random_device.
// Random: every design has the same chance.
template<class Random> uint32_t random_duffel(Random& random) {
    return DUFFEL_DESIGNS[std::uniform_int_distribution<size_t>(0, std::size(DUFFEL_DESIGNS) - 1)(random)].item;
}
// RandomLessPink: the weights in the list decide.
template<class Random> uint32_t less_pink_duffel(Random& random) {
    std::vector<uint32_t> weights;
    for (const DuffelDesign& design : DUFFEL_DESIGNS) weights.push_back(design.weight);
    return DUFFEL_DESIGNS[std::discrete_distribution<size_t>(weights.begin(), weights.end())(random)].item;
}
const char* design_name(uint32_t item) {
    for (const DuffelDesign& design : DUFFEL_DESIGNS) if (design.item == item) return design.name;
    return "Unknown";
}
