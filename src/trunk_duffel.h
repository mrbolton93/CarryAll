// The empty duffel in the trunk (INI setting EmptyDuffel).
// A duffel bag is a real item in the game's inventory. This file asks the game to
// put one EMPTY duffel into the trunk of the player's own car. The player then takes
// it out with the game's normal trunk menu, and from there it is an ordinary bag.
// The settings DuffelDesign and SpecificDuffel say which design it gets (duffel_designs.h).
//
// It adds nothing while a bag is worn, while the trunk holds an empty bag already, or
// when the trunk is full: the game accepts one bag too many, but it never appears.
// When the player comes to the car WITH a bag, the empty duffel
// is removed again, so it does not take the place that bag needs.
//
// When the player drops an empty duffel, the game keeps counting it as carried. That
// leftover is removed too, once the bag was seen on the player and then lying loose. The
// bag on the ground goes with it: nobody could pick it up, and its icon would stay.
// Nothing else is ever removed, and never a duffel with something inside.
//
// It calls functions inside the game by address. Those fit one game version (1.0.2.1),
// so the version and the first bytes of every function are compared first; with any
// other version the feature stays off. ask_real_game() and its addresses are adapted
// from two MIT projects: Maxello1/kerosene-stash-bag and ACDevkit/Kerosene
// (wallet.cpp). The removal was read from the game's own code. Finding the car's trunk follows Smart Trunk by Jonas (MIT).
// How all this was found: docs/EMPTY_DUFFEL.md.
//
// CarryAll.cpp includes this inside its private namespace.
#pragma once

namespace trunk_duffel {

// An empty duffel of any design may be removed, even if the game itself put it there.
bool is_duffel(uint32_t item) {
    return std::any_of(std::begin(DUFFEL_DESIGNS), std::end(DUFFEL_DESIGNS), [&](const DuffelDesign& d) { return d.item == item; });
}
constexpr uint32_t GAME_VERSION = 0x6AF783D4u;     // build time stored in the 1.0.2.1 executable
constexpr uint64_t GAME_SIZE = 0x0B06D000u;        // its size in memory; native builds add to the end
constexpr uint32_t TRUNK_SLOT = 0x23C538BEu;       // a vehicle's trunk
constexpr std::array<uint32_t, 10> TRUNK_PLACES{   // hashes of "slotid_trunk_slot_0" to "_9"
    0x4161789Eu, 0x334BDC73u, 0x56FC23D3u, 0x487186BEu, 0x7A26EA28u,
    0x69D54985u, 0x0082F6E2u, 0xF2B8DB4Eu, 0xA4F5BFC9u, 0xB566E0ABu};
struct TrunkSize { uint32_t item, bags; };         // hashes of "vehicle_trunk_storage_2" and so on
constexpr TrunkSize TRUNK_SIZES[]{{0x37055C7Cu, 2}, {0x53511513u, 4}, {0xD9F82267u, 6}, {0xC6986959u, 10}};

constexpr auto LOOK_EVERY = std::chrono::milliseconds(500);
constexpr auto ANSWER_TIME = std::chrono::seconds(10); // how long an accepted bag may take to appear
constexpr auto SHORT_LIFE = std::chrono::seconds(60);  // a bag gone sooner than this counts as a failure
constexpr auto SHOW_GUN_TIME = std::chrono::seconds(1); // how long the bag that hides a gun must lie loose
constexpr auto MISSING_TIME = std::chrono::seconds(10); // how long its object must be gone to count as lost
constexpr float WALKED_AWAY = 3.0f, JUMPED = 10.0f;     // meters: since it was lost; between two looks
constexpr auto LOOSE_TIME = std::chrono::seconds(3);   // how long a bag must lie loose to count as dropped
// The duffel as an object in the world: MurmurHash3 of "prop_am_con_bag_player_duffle_01a",
// a name from the object list of ACDevkit/Kerosene (MIT).
constexpr uint64_t DUFFEL_MODEL = 0xCC8B2EC5037E818Dull;
constexpr unsigned MOST_FAILURES = 3;                  // then off until the game restarts

enum class Answer { Accepted, Refused, Error };
// "Put one `item` into `slot` of the record `parent`."
using AskGame = Answer (*)(uint64_t base, uint32_t inventory, const Guid& parent, uint32_t item, uint32_t slot);

// What the game's own object for an item says. For the log, and to know if removing is allowed.
struct ItemLook { uint32_t flags = 0, kind = 0, owner = 0, table = 0; const char* missing = "no inventory"; bool found = false; };
// "Take one of this item away." NotAllowed: the game would drop the request later, so none is sent.
enum class Removal { Accepted, Refused, NotAllowed, NotFound, Error };
using AskRemoval = Removal (*)(uint64_t base, uint32_t inventory, const Guid& bag, ItemLook& look);
constexpr uint32_t DROPPED = 0x8C646009u;              // hash of "dropped", the reason the game gives
constexpr uint32_t CANNOT_REMOVE = 0x9u;               // either of these type flags blocks a removal

void say(const std::string& text) { log(("[CarryAll] Empty duffel: " + text).c_str()); }

struct Function { uint32_t address; unsigned char first_bytes[12]; };
constexpr Function FIND_INVENTORY{0x00B44D50, {0x56,0x57,0x53,0x48,0x83,0xEC,0x20,0x48,0x8D,0xB1,0x00,0x78}};
constexpr Function CONSTRUCT{0x05A76220, {0x41,0x57,0x41,0x56,0x41,0x54,0x56,0x57,0x53,0x48,0x81,0xEC}};
constexpr Function FILL{0x03EA46A0, {0x56,0x57,0x53,0x48,0x83,0xEC,0x50,0x8B,0x01,0x48,0x8D,0x5C}};
constexpr Function CHECK_REASON{0x03EA4B70, {0x48,0x83,0xEC,0x28,0x89,0xCA,0xB1,0x01,0xE8,0xA3,0x13,0x01}};
constexpr Function PREPARE_THREAD{0x055DB994, {0x45,0x33,0xC0,0x33,0xC9,0x41,0x8D,0x50,0x02,0xE9,0x52,0x1B}};
constexpr Function SUBMIT{0x0583D700, {0xE9,0xAB,0x3A,0x2D,0xFC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC,0xCC}};
constexpr Function SUBMIT_BODY{0x01B111B0, {0x41,0x56,0x56,0x57,0x53,0x48,0x81,0xEC,0x18,0x02,0x00,0x00}};
constexpr Function DESTROY{0x00BFE920, {0x41,0x57,0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x20,0x48}};
constexpr Function LOCK{0x00004B40, {0x41,0x57,0x41,0x56,0x56,0x57,0x55,0x53,0x48,0x83,0xEC,0x28}};
constexpr Function UNLOCK{0x04D9DAB0, {0x48,0x8B,0x01,0xFF,0x49,0x10,0x75,0x2A,0x49,0xB8,0x00,0x00}};
constexpr Function FIND_ITEM{0x05416470, {0x48,0x83,0x3A,0x00,0x74,0x18,0x48,0x83,0x7A,0x08,0x00,0x49}};
constexpr Function TAKE_AWAY{0x0114A4C0, {0x41,0x56,0x56,0x57,0x53,0x48,0x83,0xEC,0x58,0x48,0x89,0xCF}};
constexpr Function ALL[]{FIND_ITEM,TAKE_AWAY,FIND_INVENTORY,CONSTRUCT,FILL,CHECK_REASON,PREPARE_THREAD,SUBMIT,SUBMIT_BODY,DESTROY,LOCK,UNLOCK};
constexpr uint32_t MANAGER = 0x0A922BD8, NO_REQUEST = 0x0AB3CD80, MUTEX = 0x0AAD44E0; // data, not functions
// Copies `size` bytes out of the game. False if that memory cannot be read.
using ReadMemory = bool (*)(uint64_t address, void* out, size_t size);

#ifdef _MSC_VER
bool read_real_memory(uint64_t address, void* out, size_t size) {
    __try {
        std::memcpy(out, reinterpret_cast<const void*>(address), size);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
ReadMemory read_memory = read_real_memory;

// What the game's own "add item" request looks like in memory.
struct Request {
    uint32_t reason = 0xE4DF46D5u; // "default"
    uint32_t reserved[6]{};
    uint32_t item = 0;
    int32_t quantity = 1;
    uint32_t parent[4]{};
    uint32_t slot = 0;
    uint32_t flags = 0;
    uint32_t options = 0;
    uint64_t extra = 0;
};
static_assert(offsetof(Request, quantity) == 0x20 && offsetof(Request, parent) == 0x24 &&
              offsetof(Request, slot) == 0x34 && offsetof(Request, extra) == 0x40 && sizeof(Request) == 0x48);

template<class F> F at(uint64_t base, const Function& f) { return reinterpret_cast<F>(base + f.address); }

// __try catches a bad memory access instead of crashing. It cannot undo what the
// game had already done, so an Error answer means: do not save, restart the game.
Answer ask_real_game(uint64_t base, uint32_t inventory, const Guid& parent, uint32_t item, uint32_t slot) {
    __try {
        void* const mutex = reinterpret_cast<void*>(base + MUTEX);
        at<void (*)(void*)>(base, LOCK)(mutex);
        __try {
            void* const manager = *reinterpret_cast<void* const*>(base + MANAGER);
            void* const found = manager ? at<void* (*)(void*, int32_t)>(base, FIND_INVENTORY)(manager, static_cast<int32_t>(inventory)) : nullptr;
            if (!found) return Answer::Refused;
            Request request;
            request.item = item;
            request.slot = slot;
            std::memcpy(request.parent, parent.bytes.data(), 16);
            if (!at<bool (*)(uint32_t)>(base, CHECK_REASON)(request.reason)) return Answer::Refused;
            alignas(16) unsigned char change[0x200]{};
            at<void (*)(void*)>(base, CONSTRUCT)(change);
            __try {
                at<void (*)(const Request*, void*)>(base, FILL)(&request, change);
                at<void (*)()>(base, PREPARE_THREAD)();
                const uint32_t none = *reinterpret_cast<const uint32_t*>(base + NO_REQUEST);
                uint32_t id = none;
                at<void (*)(void*, uint32_t*, const void*, bool)>(base, SUBMIT)(found, &id, change, false);
                return id == none ? Answer::Refused : Answer::Accepted;
            } __finally {
                at<void (*)(void*)>(base, DESTROY)(change);
            }
        } __finally {
            at<void (*)(void*)>(base, UNLOCK)(mutex);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return Answer::Error;
    }
}
AskGame ask_game = ask_real_game;

// The game's code for its own dropped items works like this: find the item, then ask to
// take one away. "Accepted" means queued. Only the record disappearing proves it worked.
Removal ask_real_removal(uint64_t base, uint32_t inventory, const Guid& bag, ItemLook& look) {
    __try {
        void* const mutex = reinterpret_cast<void*>(base + MUTEX);
        at<void (*)(void*)>(base, LOCK)(mutex);
        __try {
            void* const manager = *reinterpret_cast<void* const*>(base + MANAGER);
            char* const found = manager ? static_cast<char*>(at<void* (*)(void*, int32_t)>(base, FIND_INVENTORY)(manager, static_cast<int32_t>(inventory))) : nullptr;
            char* const list = found ? *reinterpret_cast<char**>(found + 0x10) : nullptr;
            if (!list) return Removal::NotFound;
            // Inside the game a GUID has the two halves of each 64-bit part swapped.
            uint32_t given[4]{};
            std::memcpy(given, bag.bytes.data(), 16);
            alignas(16) const uint32_t guid[4]{given[1], given[0], given[3], given[2]};
            look.missing = "item not found";
            char* const item = static_cast<char*>(at<void* (*)(void*, const void*)>(base, FIND_ITEM)(list, guid));
            if (!item) return Removal::NotFound;
            look.missing = "another item found";
            if (std::memcmp(item + 0x20, guid, 16) != 0) return Removal::NotFound;
            look.missing = "item without a type";
            const char* const type = *reinterpret_cast<char**>(item + 0x38);
            if (!type) return Removal::NotFound;
            look.flags = *reinterpret_cast<const uint32_t*>(type + 0x18);
            look.kind = *reinterpret_cast<const uint32_t*>(item + 0x40);
            look.owner = *reinterpret_cast<const uint32_t*>(item + 0x58);
            look.table = static_cast<uint32_t>(*reinterpret_cast<const uint64_t*>(item) - base); // tells the kind of object
            look.found = true;
            if (look.flags & CANNOT_REMOVE) return Removal::NotAllowed;
            const uint32_t none = *reinterpret_cast<const uint32_t*>(base + NO_REQUEST);
            uint32_t id = none;
            at<void (*)(void*, uint32_t*, const void*, int64_t, uint32_t)>(base, TAKE_AWAY)(found, &id, guid, 1, DROPPED);
            return id == none ? Removal::Refused : Removal::Accepted;
        } __finally {
            at<void (*)(void*)>(base, UNLOCK)(mutex);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return Removal::Error;
    }
}
AskRemoval ask_removal = ask_real_removal;
#else
// The offline test puts a pretend game here.
ReadMemory read_memory = nullptr;
AskGame ask_game = nullptr;
AskRemoval ask_removal = nullptr;
#endif

struct State {
    bool started{}, off{};                 // off: until the game restarts
    uint64_t base{};                       // where the game is loaded
    std::string last_reason;
    Guid seen_trunk{};                     // the previous look saw a free place in this trunk
    Guid near_trunk{};                     // the trunk the player is close to
    bool came_with_bag{};                  // and whether a bag was worn on the way there
    bool may_swap{};                       // just came without a bag: the design may be changed
    Clock::time_point next_look{};
    // The last request.
    bool waiting{};                        // accepted, but the bag is not there yet
    bool removing{}, never_remove{};       // asked, but the bag is still there; a removal failed
    Guid removed{};                        // the last bag that was removed
    uint32_t inventory{}, place{}, item{}; // item: the design that was asked for
    Guid trunk{}, bag{};
    Clock::time_point asked_at{};
    unsigned failures{};
    // The one empty duffel the player carries, and its object in the world.
    Guid carried{};
    uint64_t object_lo{}, object_hi{};     // 0: not seen on the player yet
    int carried_state{-1};                 // last logged Carried value
    bool loose{};
    Clock::time_point loose_since{};
    bool missing{};                        // its object is gone, but the item is still carried
    Clock::time_point missing_since{};
    float lost_x{}, lost_y{}, last_x{}, last_y{}; // where the player stood then, and at the last look
    uint32_t bags_seen{};                  // for the log: bags in the trunk at the last look
    uint64_t litter_lo{}, litter_hi{};     // the dropped one on the ground, until it is deleted
    int delete_looks{};                    // 0: not asked yet, else looks since then
} state;

// Why nothing is added right now, logged only when the reason changes.
void reason(const std::string& text) {
    if (text != state.last_reason) say(text);
    state.last_reason = text;
}
void failed(const std::string& text) {
    say(text);
    if (++state.failures < MOST_FAILURES) return;
    state.off = true;
    say("off until the game restarts, after " + std::to_string(MOST_FAILURES) + " failures");
}

// Address of the loaded game, or 0 if it is not the version we know.
// Native builds keep the version but can be larger: Tequila's adds its own parts after
// the game's (0x0B073000), so the game's functions and data stay where they were.
// code_ok() still compares every function before each request.
uint64_t known_game() {
    constexpr auto needed = offsetof(vise_host_api_v1, target_image) + sizeof(decltype(vise_host_api_v1::target_image));
    if (api->abi_minor < 2 || api->size < needed || !api->target_image) {
        say("stopped: this VISE version cannot tell where the game is loaded");
        return 0;
    }
    vise_target_image_info_v1 image{};
    image.size = sizeof(image);
    if (api->target_image(api->ctx, &image) != VISE_OK || !image.base_address) {
        say("stopped: VISE did not recognise the game");
        return 0;
    }
    if (image.coff_timestamp != GAME_VERSION || image.image_size < GAME_SIZE) {
        say("stopped: not game version 1.0.2.1 (0x" + hex32(image.coff_timestamp) + ", size 0x" + hex32(static_cast<uint32_t>(image.image_size)) + ")");
        return 0;
    }
    if (image.image_size != GAME_SIZE) say("native build, size 0x" + hex32(static_cast<uint32_t>(image.image_size)));
    return image.base_address;
}

// Do the ten functions in memory start with the bytes we expect? Read-only.
// One difference is fine: the runner puts a 5-byte jump (E9) at the start of LOCK
// and does the locking itself. The game's own code calls LOCK the same way, so we
// may too. This stopped the first live round, on 2026-12-28.
bool code_ok(uint64_t base) {
    bool good = true;
    for (const Function& f : ALL) {
        unsigned char now[12]{};
        if (!read_memory || !read_memory(base + f.address, now, sizeof(now))) return say("code check: could not read the game"), false;
        if (std::memcmp(now, f.first_bytes, sizeof(now)) == 0) continue;
        const bool runner_jump = f.address == LOCK.address && now[0] == 0xE9;
        std::string text = "code check: 0x" + hex32(f.address) + (runner_jump ? " has the runner's jump:" : " DIFFERS:");
        for (unsigned char b : now) { char hex[4]{}; std::snprintf(hex, sizeof(hex), " %02X", b); text += hex; }
        say(text);
        if (!runner_jump) good = false;
    }
    if (!good) say("code check: failed, nothing will be added");
    return good;
}

// ---- Which car is this, and where is its trunk? ----
// The game keeps one "card" in memory for each character's current car. A card holds
// the car's handle in the world and the GUID of its inventory record. Only read here.
constexpr uint64_t CARDS = 0x098C17E0, CARDS_PATH[]{0x28, 0x58, 0x18, 0x10}; // follow five pointers
constexpr uint32_t TABLE_FIRST = 0x28, TABLE_ENTRY = 0x18, ENTRY_CARD = 0x10, TABLE_MOST = 64;
constexpr size_t CARD_GUID = 0xB8, CARD_HANDLE = 0xF8, CARD_SIZE = CARD_HANDLE + 16;
struct Car { uint64_t lo{}, hi{}; Guid record{}; };

bool read_game(uint64_t address, void* out, size_t size) {
    return address >= 0x10000 && address < (1ull << 47) && read_memory && read_memory(address, out, size);
}
uint64_t u64(const unsigned char* bytes) { uint64_t value{}; std::memcpy(&value, bytes, 8); return value; }

std::vector<Car> current_cars() {
    std::vector<Car> cars;
    uint64_t table{};
    if (!read_game(state.base + CARDS, &table, 8)) return cars;
    for (uint64_t step : CARDS_PATH)
        if (!read_game(table + step, &table, 8)) return cars; // also while a save is loading
    unsigned char head[16]{};
    if (!read_game(table, head, sizeof(head))) return cars;
    const uint32_t entries = (std::max)(u32(head + 8), u32(head + 12));
    if (!entries || entries > TABLE_MOST) return cars;
    for (uint32_t i = 0; i < entries; ++i) {
        unsigned char entry[TABLE_ENTRY]{}, card[CARD_SIZE]{};
        if (!read_game(table + TABLE_FIRST + i * TABLE_ENTRY, entry, sizeof(entry))) return {};
        // A used entry has the same key twice, apart from the top bit.
        const uint32_t key = u32(entry) & 0x7FFFFFFF;
        if (!key || key != (u32(entry + 8) & 0x7FFFFFFF)) continue;
        if (!read_game(u64(entry + ENTRY_CARD), card, sizeof(card))) continue;
        Car car{u64(card + CARD_HANDLE), u64(card + CARD_HANDLE + 8), {}};
        std::memcpy(car.record.bytes.data(), card + CARD_GUID, 16);
        if (u32(card + CARD_GUID) != 0x80000000u || u32(card + CARD_GUID + 4) || (!car.lo && !car.hi)) continue;
        cars.push_back(car);
    }
    return cars;
}

// The player's position as the car sees it: metres to its right, ahead and up.
struct Position { float right{}, ahead{}, up{}; };
bool position_at(const Car& car, uint64_t lo, uint64_t hi, Position& out) {
    vise_native_ctx_v1 call{}, at{};
    uint64_t exists{};
    if (!scalar("ENTITY::DOES_ENTITY_EXIST", {car.lo, car.hi}, exists) || !(exists & 0xFF)) return false;
    if (!invoke("ENTITY::GET_ENTITY_COORDS", {lo, hi, 1}, at) || at.return_count < 2) return false;
    // A vector fills two cells: x and y share the first, z is the low half of the second.
    if (!invoke_hash(0xD3651963B68394E5ULL /* ENTITY::GET_OFFSET_FROM_ENTITY_GIVEN_WORLD_COORDS */,
                     {car.lo, car.hi, at.returns[0], at.returns[1]}, call) || call.return_count < 2) return false;
    out = {std::bit_cast<float>(static_cast<uint32_t>(call.returns[0])),
           std::bit_cast<float>(static_cast<uint32_t>(call.returns[0] >> 32)),
           std::bit_cast<float>(static_cast<uint32_t>(call.returns[1]))};
    return std::isfinite(out.right) && std::isfinite(out.ahead) && std::isfinite(out.up);
}
float distance(const Position& p) { return std::sqrt(p.right * p.right + p.ahead * p.ahead); }
bool nearby(const Position& p) { return distance(p) < 8.0f && std::fabs(p.up) < 3.0f; }
bool behind(const Position& p) {
    return std::fabs(p.right) < 1.6f && p.ahead < -1.5f && p.ahead > -4.5f && std::fabs(p.up) < 2.0f;
}

// The trunk is one of the records under the car's own record.
bool find_trunk(uint32_t inventory, const Car& car, Guid& trunk, uint32_t& size) {
    for (const TrunkSize& kind : TRUNK_SIZES)
        if (child_guid(inventory, car.record, kind.item, TRUNK_SLOT, trunk)) { size = kind.bags; return true; }
    return false;
}

// ---- Adding the duffel ----
enum class Room { Free, HasEmptyBag, Full, Unreadable };
// `place`: the first free place. `ours`: an empty duffel, if any.
Room look_in_trunk(uint32_t inventory, const Guid& trunk, uint32_t size, uint32_t& place, Guid& ours) {
    Record record{};
    if (!read_item(inventory, trunk, record) || !same_guid(guid_at(record, 0), trunk)) return Room::Unreadable;
    const uint32_t bags = u32(record.bytes.data() + 0x38);
    state.bags_seen = bags;
    if (bags > TRUNK_PLACES.size()) return Room::Full;
    std::vector<uint32_t> used;
    bool empty_bag = false;
    for (uint32_t i = 0; i < bags; ++i) {
        // Every bag must be readable, or a place could look free when it is not.
        if (!read_child(inventory, trunk, i, record)) return Room::Unreadable;
        used.push_back(u32(record.bytes.data() + 0x24));
        // Only the known duffels: a trunk can hold other records with nothing inside.
        const uint32_t item = u32(record.bytes.data() + 0x10);
        if (!is_duffel(item) || u32(record.bytes.data() + 0x38) != 0) continue;
        empty_bag = true;
        ours = guid_at(record, 0);
    }
    if (empty_bag) return Room::HasEmptyBag;
    if (bags >= size) return Room::Full;
    for (uint32_t i = 0; i < size; ++i)
        if (std::find(used.begin(), used.end(), TRUNK_PLACES[i]) == used.end()) { place = TRUNK_PLACES[i]; return Room::Free; }
    return Room::Full;
}

bool add(uint32_t inventory, const Guid& trunk, uint32_t place, Clock::time_point now) {
    // Did the last one vanish soon after it came? Then do not keep adding forever.
    Record record{};
    if (!zero_guid(state.bag)) {
        const bool there = read_item(state.inventory, state.bag, record) && same_guid(guid_at(record, 0), state.bag);
        const bool short_life = !there && now - state.asked_at < SHORT_LIFE;
        state.bag = {};
        if (short_life) failed("the last one disappeared soon after it came");
        else state.failures = 0;
        if (state.off) return false;
    }
    if (!ask_game || !code_ok(state.base)) { state.off = true; return false; }
    state.inventory = inventory;
    state.trunk = trunk;
    state.place = place;
    state.asked_at = now;
    std::random_device random;
    state.item = settings.duffel_choice == DuffelChoice::Specific ? settings.specific_duffel :
        settings.duffel_choice == DuffelChoice::LessPink ? less_pink_duffel(random) : random_duffel(random);
    say(std::string("design ") + design_name(state.item) + " (" + choice_name(settings.duffel_choice) + ")");
    const Answer answer = ask_game(state.base, inventory, trunk, state.item, place);
    if (answer == Answer::Error) {
        state.off = true;
        return say("error inside the game. Do not save. Close the game."), false;
    }
    if (answer == Answer::Refused) return failed("the game refused to add one"), false;
    state.waiting = true;
    return true;
}

// "Accepted" only means the game queued it. The record in the trunk is the proof.
void wait_for_bag(Clock::time_point now) {
    Record record{};
    uint32_t bags = 0;
    if (read_item(state.inventory, state.trunk, record)) bags = (std::min)(u32(record.bytes.data() + 0x38), 16u);
    for (uint32_t i = 0; i < bags; ++i) {
        if (!read_child(state.inventory, state.trunk, i, record) || u32(record.bytes.data() + 0x24) != state.place) continue;
        state.waiting = false;
        state.bag = guid_at(record, 0);
        return say("one is in the trunk now: " + describe_record(record));
    }
    if (now - state.asked_at < ANSWER_TIME) return;
    state.waiting = false;
    failed("the game accepted the request, but no bag appeared");
}

// ---- Removing it again ----
void remove_failed(const std::string& text) {
    state.litter_lo = state.litter_hi = 0; // the item stays, so its object stays too
    state.removing = false;
    state.never_remove = true;
    say(text + "; none will be removed until the game restarts");
}
// `parent`: the trunk the bag lies in, or the record that holds the player's carried bags.
void remove(uint32_t inventory, const Guid& parent, const Guid& bag, const std::string& why, Clock::time_point now) {
    // Read this one bag again right before the call. Anything unexpected: leave it alone.
    Record record{};
    if (!read_item(inventory, bag, record) || !same_guid(guid_at(record, 0), bag) || !same_guid(guid_at(record, 0x14), parent) ||
        !is_duffel(u32(record.bytes.data() + 0x10)) || u32(record.bytes.data() + 0x38) != 0) return;
    if (bag_store::in_bag(bag) || (hidden.active && same_guid(hidden.bag, bag))) return; // never the bag that hides a gun
    // Back within seconds: it was not really removed. (Loading a save takes longer.)
    if (same_guid(state.removed, bag) && now - state.asked_at < std::chrono::seconds(10)) return remove_failed("the removed one is back");
    if (!ask_removal || !code_ok(state.base)) { state.off = true; return; }
    say(why);
    ItemLook look{};
    const Removal answer = ask_removal(state.base, inventory, bag, look);
    if (look.found) say("the game's data for it: flags=" + hex32(look.flags) + " kind=" + hex32(look.kind) + " owner=" + hex32(look.owner) + " table=" + hex32(look.table) + " inventory=" + hex32(inventory));
    if (answer == Removal::Error) {
        state.off = true; // the game may be damaged now, so no adding either
        return remove_failed("error inside the game while removing it. Do not save. Close the game");
    }
    if (answer == Removal::NotFound) return remove_failed(std::string("CarryAll could not find it in the game's data (") + look.missing + "), so nothing was asked");
    if (answer == Removal::NotAllowed) return remove_failed("the game does not allow removing this type");
    if (answer == Removal::Refused) return remove_failed("the game refused to remove it");
    state.removing = true;
    state.inventory = inventory;
    state.bag = bag;
    state.asked_at = now;
}
bool is_duffel_object(uint64_t lo, uint64_t hi) {
    uint64_t result{};
    return (lo || hi) && scalar("ENTITY::DOES_ENTITY_EXIST", {lo, hi}, result) && static_cast<uint8_t>(result) &&
        scalar("ENTITY::GET_ENTITY_MODEL", {lo, hi}, result) && result == DUFFEL_MODEL;
}
// Deletes the dropped duffel's object from the world: asked once, then checked for two
// seconds. The game only deletes objects that belong to the running script, so it is
// claimed first. Both calls follow delete_entity_safe() in the VISE SDK (MIT).
void clean_ground() {
    const uint64_t lo = state.litter_lo, hi = state.litter_hi;
    if (!lo && !hi) return;
    const bool there = is_duffel_object(lo, hi);
    if (there && state.delete_looks > 0 && ++state.delete_looks <= 4) return;
    if (state.delete_looks > 0 || !there) {
        say(there ? "the dropped one is still on the ground" : "the dropped one is gone from the ground");
        state.litter_lo = state.litter_hi = 0;
        state.delete_looks = 0;
        return;
    }
    uint64_t player_lo{}, player_hi{}, attached{};
    uint32_t inventory{};
    // Never one that somebody wears again. An unclear answer counts as worn.
    if (!get_player_inventory(player_lo, player_hi, inventory) ||
        !scalar("ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY", {lo, hi, player_lo, player_hi}, attached) || static_cast<uint8_t>(attached)) {
        state.litter_lo = state.litter_hi = 0;
        return;
    }
    vise_native_ctx_v1 call{};
    alignas(16) uint64_t object[2]{lo, hi}; // the game sets this copy to zero, deleted or not
    if (!invoke("ENTITY::SET_ENTITY_AS_MISSION_ENTITY", {lo, hi, 1, 1}, call) ||
        !invoke("ENTITY::DELETE_ENTITY", {ptr(object)}, call)) say("could not ask to delete the dropped one");
    state.delete_looks = 1;
}
void wait_for_removal(Clock::time_point now) {
    Record record{};
    if (!read_item(state.inventory, state.bag, record) || !same_guid(guid_at(record, 0), state.bag)) {
        state.removing = false;
        state.removed = state.bag;
        state.bag = {}; // removed on purpose, so it does not count as one that vanished
        return say("the empty one is removed");
    }
    if (now - state.asked_at >= ANSWER_TIME) remove_failed("the game accepted the removal, but the bag is still there");
}

// ---- A dropped empty duffel ----
// The numbers are for the log only.
enum Carried { NoObjectNear = 0, OnlyLooseNear = 1, OnPlayer = 2, Dropped = 3, ObjectGone = 4 };
Carried carried_object(uint64_t lo, uint64_t hi) {
    if (state.object_lo || state.object_hi) {
        if (!is_duffel_object(state.object_lo, state.object_hi)) return ObjectGone;
        uint64_t result{};
        // Only a clear "no" counts as dropped. A failed call does not.
        if (!scalar("ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY", {state.object_lo, state.object_hi, lo, hi}, result)) return OnPlayer;
        return static_cast<uint8_t>(result) ? OnPlayer : Dropped;
    }
    vise_native_ctx_v1 position{};
    if (!invoke("ENTITY::GET_ENTITY_COORDS", {lo, hi, 1}, position) || position.return_count < 2) return NoObjectNear;
    Carried best = NoObjectNear;
    for (uint64_t mission : {1ULL, 0ULL}) {
        vise_native_ctx_v1 found{};
        if (!invoke("OBJECT::GET_CLOSEST_OBJECT_OF_TYPE", {position.returns[0], position.returns[1],
                std::bit_cast<uint32_t>(2.0f), DUFFEL_MODEL, 0, mission}, found) || found.return_count < 2 ||
            !is_duffel_object(found.returns[0], found.returns[1])) continue;
        best = OnlyLooseNear;
        if (!attached_to(found.returns[0], found.returns[1], lo, hi)) continue;
        state.object_lo = found.returns[0];
        state.object_hi = found.returns[1];
        return OnPlayer;
    }
    return best;
}
// Opening an empty duffel from the weapon wheel can make the game throw away its object, but
// the inventory still lists the bag as worn: nothing to see, and no new bag can be carried.
// True once the object has been gone for a while and the player walked away from that place,
// so neither the bag's own screen nor a loading game can be the reason.
bool lost(Carried object, uint64_t lo, uint64_t hi, Clock::time_point now) {
    vise_native_ctx_v1 place{};
    if ((object != NoObjectNear && object != ObjectGone) ||
        (state.base && current_cars().empty()) || // no cars: a save is still loading
        !invoke("ENTITY::GET_ENTITY_COORDS", {lo, hi, 1}, place) || place.return_count < 2) { state.missing = false; return false; }
    const float x = std::bit_cast<float>(static_cast<uint32_t>(place.returns[0]));
    const float y = std::bit_cast<float>(static_cast<uint32_t>(place.returns[0] >> 32));
    const auto apart = [&](float from_x, float from_y) { return std::hypot(x - from_x, y - from_y); };
    if (!state.missing || apart(state.last_x, state.last_y) > JUMPED) {
        state.missing = true;
        state.missing_since = now;
        state.lost_x = x; state.lost_y = y;
    }
    state.last_x = x; state.last_y = y;
    return now - state.missing_since >= MISSING_TIME && apart(state.lost_x, state.lost_y) >= WALKED_AWAY;
}
// The game forgets a bag with loot when it is dropped, but keeps an empty one in the
// player's inventory. Then no other bag can be carried. This removes that leftover.
// The hidden guns would also stay hidden, because the inventory still lists their bag as
// worn. So they are shown first. That part also runs when nothing may be removed.
void check_dropped(Clock::time_point now, bool may_remove) {
    uint64_t lo{}, hi{};
    uint32_t inventory{};
    Guid branch{}, holder{}, worn{};
    BagObservation seen{};
    const bool readable = get_player_inventory(lo, hi, inventory) && vehicle_state(lo, hi) == VehicleState::OnFoot &&
        character_branch(inventory, branch) && child_guid(inventory, branch, BAG_PARENT_HASH, BAG_PARENT_SLOT, holder);
    const BagStatus status = readable ? bag_status(inventory, holder, worn, &seen) : BagStatus::Empty;
    const Record& bag = seen.children[0];
    // Exactly one bag: with two, it is not clear which object belongs to which item.
    if ((status != BagStatus::Present && status != BagStatus::BackMissing) || seen.observed_count != 1 ||
        !is_duffel(u32(bag.bytes.data() + 0x10)) || u32(bag.bytes.data() + 0x38) != 0) {
        state.loose = state.missing = false;
        if (readable) { state.carried = {}; state.object_lo = state.object_hi = 0; state.carried_state = -1; }
        return;
    }
    const Guid id = guid_at(bag, 0);
    if (!same_guid(id, state.carried)) {
        state.carried = id;
        state.object_lo = state.object_hi = 0;
        state.carried_state = -1;
        state.loose = state.missing = false;
    }
    const Carried object = carried_object(lo, hi);
    if (object != state.carried_state) {
        state.carried_state = object;
        say("carried empty one, object=" + std::to_string(object) + " (0 none near, 1 only a loose one near, 2 on you, 3 dropped, 4 gone), " +
            (status == BagStatus::Present ? "on the back" : "in the hand") + (bag_store::in_bag(id) ? ", holds guns" : ""));
    }
    if (object == ObjectGone) state.object_lo = state.object_hi = 0; // may be a new object now: search again
    const bool disappeared = lost(object, lo, hi, now);
    if (object != Dropped) state.loose = false;
    else if (!state.loose) { state.loose = true; state.loose_since = now; }
    if (!disappeared && !state.loose) return;
    const std::string what = disappeared ? "the bag you wear disappeared" : "you dropped the bag";
    const bool show = disappeared || now - state.loose_since >= SHOW_GUN_TIME;
    if (bag_store::in_bag(id) && show) {
        if (!bag_store::state.give_back) say(what + " that holds your guns, returning them");
        bag_store::state.give_back = true;
        return; // the bag may only be removed once the guns are out of it
    }
    if (hidden.active && same_guid(hidden.bag, id) && show) {
        if (!hidden.cancel_requested) say(what + " that hides your guns, showing them");
        if (!restore_visibility()) return; // retried on the next look
    }
    if (!may_remove || state.never_remove || (!disappeared && now - state.loose_since < LOOSE_TIME)) return;
    state.loose = state.missing = false;
    remove(inventory, holder, id, disappeared ? "the empty one you wear disappeared, so it no longer counts as carried" :
        "you dropped the empty one, so it no longer counts as carried", now);
    if (state.removing) { state.litter_lo = state.object_lo; state.litter_hi = state.object_hi; state.delete_looks = 0; } // deleted once the item is gone
}

// One look around. `pressed`: the player pressed CarryAll's button (setting Button).
// True if a duffel was requested.
bool look(bool pressed, Clock::time_point now) {
    const Guid previous = state.seen_trunk;
    const bool may_swap = state.may_swap; // true for one look only
    state.seen_trunk = {};
    state.may_swap = false;
    uint64_t lo{}, hi{};
    uint32_t inventory{};
    Guid branch{}, holder{}, worn{}, trunk{};
    if (!get_player_inventory(lo, hi, inventory)) return false;
    if (vehicle_state(lo, hi) != VehicleState::OnFoot) { state.near_trunk = {}; return false; }
    if (!character_branch(inventory, branch) ||
        !child_guid(inventory, branch, BAG_PARENT_HASH, BAG_PARENT_SLOT, holder)) return false;
    // A bag on the back or only in the hand, or no bag at all. Anything else: do nothing.
    const BagStatus status = bag_status(inventory, holder, worn);
    const bool has_bag = status == BagStatus::Present || status == BagStatus::BackMissing;
    if (!has_bag && status != BagStatus::Empty) return false;
    const std::vector<Car> cars = current_cars();
    if (cars.empty()) return reason("the game lists no current car"), false;
    Car car{};
    float closest = 0;
    for (const Car& c : cars) {
        Position p{};
        if (!position_at(c, lo, hi, p) || !(pressed ? behind(p) : nearby(p))) continue;
        if ((car.lo || car.hi) && distance(p) >= closest) continue;
        car = c;
        closest = distance(p);
    }
    if (!car.lo && !car.hi) {
        if (!pressed) state.near_trunk = {};
        return false;
    }
    uint32_t size = 0, place = 0;
    Guid ours{};
    if (!find_trunk(inventory, car, trunk, size)) return reason("this car has no trunk that CarryAll knows"), false;
    const Room room = look_in_trunk(inventory, trunk, size, place, ours);
    if (!pressed) {
        const bool just_came = !same_guid(state.near_trunk, trunk);
        state.near_trunk = trunk;
        state.may_swap = just_came && !has_bag;
        // A bag taken out of the trunk right here does not count: the game's trunk menu may
        // be open, and a bag must not disappear from under it.
        if (just_came) state.came_with_bag = has_bag;
        else if (!has_bag) state.came_with_bag = false;
        if (has_bag) {
            if (!just_came && state.came_with_bag && !zero_guid(ours) && !state.never_remove) remove(inventory, trunk, ours, "taking the empty one out of the trunk, to leave its place for your bag", now);
            return false;
        }
        if (settings.empty_duffel != EmptyDuffel::Always) return false;
        // Another design was chosen since CarryAll added this one: take it out, and the next
        // looks add the right one. Only on arrival, when no trunk menu can be open, and only
        // the bag that CarryAll added last since the game started.
        const bool swap = may_swap && settings.duffel_choice == DuffelChoice::Specific &&
            settings.specific_duffel != state.item && !zero_guid(ours) && same_guid(ours, state.bag);
        if (swap && !state.never_remove) return remove(inventory, trunk, ours, "you chose another design, changing the empty one", now), false;
    }
    if (has_bag) return false;
    switch (room) {
        case Room::HasEmptyBag: return reason("the trunk has an empty bag"), false;
        case Room::Full: return reason("the trunk is full (" + std::to_string(size) + " bags), none added"), false;
        case Room::Unreadable: return reason("the trunk could not be read, none added"), false;
        case Room::Free: break;
    }
    state.seen_trunk = trunk;
    // Without a button press, wait for two equal looks, so a loading game can settle.
    if (!pressed && !same_guid(previous, trunk)) return false;
    reason("adding one to the trunk (" + std::to_string(state.bags_seen) + " of " + std::to_string(size) + " places used)");
    return add(inventory, trunk, place, now);
}

bool ready() {
    if (!state.started) {
        state.started = true;
        state.base = known_game();
        if (!state.base || !code_ok(state.base)) state.off = true;
        else say("ready");
    }
    return !state.off && !state.waiting && !state.removing;
}

// CarryAll's own button. True means the press was used here.
bool button() {
    return settings.empty_duffel == EmptyDuffel::Button && ready() && look(true, Clock::now());
}

void tick() {
    const auto now = Clock::now();
    if (now < state.next_look) return;
    state.next_look = now + LOOK_EVERY;
    if (state.waiting) return wait_for_bag(now);
    if (state.removing) return wait_for_removal(now);
    clean_ground();
    // Off can be chosen in the menu at any moment. Work already started is finished above.
    // If nothing may be changed in the game, only watch the bag that hides a gun.
    const bool can_change = settings.empty_duffel != EmptyDuffel::Off && ready();
    if (!can_change && !hidden.active && !bag_store::any()) return;
    if (quick.phase != QuickPhase::Idle || scan.phase != Phase::Idle || draw_check.active) return;
    check_dropped(now, can_change);
    if (can_change && !state.removing && !state.off) look(false, now);
}

} // namespace trunk_duffel
