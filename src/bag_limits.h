// How many long guns fit in the bag that is worn: a duffel holds the most (LongGunsPerBag),
// a backpack or a parachute holds one. The types come from the bag-limits work of 2026-12-30.
#pragma once

namespace trunk_duffel { bool is_duffel(uint32_t item); } // trunk_duffel.h: the 15 known duffels

enum class BagKind { Duffel, Backpack, Parachute, Unknown };
// Small bags that can lie in the game's own bag slot, by item hash.
constexpr uint32_t SMALL_BAGS[]{
    0x2EE67FFCu, // container_carriable_player_backpack: a name from the community, never seen live
};
constexpr int GUNS_PER_SMALL_BAG=1;

BagKind kind_of_bag(uint32_t inventory,const Guid& bag) {
    Record record{};
    if (!read_item(inventory,bag,record)) return BagKind::Unknown;
    if (is_parachute(record)) return BagKind::Parachute;
    const uint32_t item=u32(record.bytes.data()+0x10);
    for (const uint32_t small:SMALL_BAGS) if (item==small) return BagKind::Backpack;
    return trunk_duffel::is_duffel(item)?BagKind::Duffel:BagKind::Unknown;
}
const char* bag_kind_text(BagKind kind) {
    switch (kind) {
        case BagKind::Duffel: return "duffel";
        case BagKind::Backpack: return "backpack";
        case BagKind::Parachute: return "parachute";
        default: return "unknown bag, treated as a duffel";
    }
}
// An unknown bag counts as a duffel, so a type nobody has listed yet works as before.
int guns_that_fit(BagKind kind) {
    const bool small=kind==BagKind::Backpack || kind==BagKind::Parachute;
    return small?GUNS_PER_SMALL_BAG:settings.long_guns_per_bag;
}
