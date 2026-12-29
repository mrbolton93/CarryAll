// The empty duffel in the trunk (INI setting EmptyDuffel).
// A duffel bag is a real item in the game's inventory. This file asks the game to
// put one EMPTY duffel into the trunk of the player's own car. The player then takes
// it out with the game's normal trunk menu, and from there it is an ordinary bag.
//
// It only ever adds: no bag is removed, moved or emptied here. It adds nothing while a
// bag is worn, while the trunk holds an empty bag already, or when the trunk is full.
//
// It calls functions inside the game by address. Those fit one game version (1.0.2.1),
// so the version and the first bytes of every function are compared first; with any
// other version the feature stays off. Addresses, bytes, layout and call order come
// from two MIT projects: Maxello1/kerosene-stash-bag and ACDevkit/Kerosene
// (wallet.cpp). Finding the car's trunk follows Smart Trunk by Jonas (MIT).
// How all this was found: docs/EMPTY_DUFFEL.md.
//
// CarryAll.cpp includes this inside its private namespace.
#pragma once

namespace trunk_duffel {

constexpr uint32_t BAG_ITEM = 0x970D49AEu;         // brown stash bag, seen on the back in snapshots
constexpr uint32_t GAME_VERSION = 0x6AF783D4u;     // build time stored in the 1.0.2.1 executable
constexpr uint64_t GAME_SIZE = 0x0B06D000u;
constexpr uint32_t TRUNK_SLOT = 0x23C538BEu;       // a vehicle's trunk
constexpr std::array<uint32_t, 10> TRUNK_PLACES{   // hashes of "slotid_trunk_slot_0" to "_9"
    0x4161789Eu, 0x334BDC73u, 0x56FC23D3u, 0x487186BEu, 0x7A26EA28u,
    0x69D54985u, 0x0082F6E2u, 0xF2B8DB4Eu, 0xA4F5BFC9u, 0xB566E0ABu};
struct TrunkSize { uint32_t item, bags; };         // hashes of "vehicle_trunk_storage_2" and so on
constexpr TrunkSize TRUNK_SIZES[]{{0x37055C7Cu, 2}, {0x53511513u, 4}, {0xD9F82267u, 6}, {0xC6986959u, 10}};

constexpr auto LOOK_EVERY = std::chrono::milliseconds(500);
constexpr auto ANSWER_TIME = std::chrono::seconds(10); // how long an accepted bag may take to appear
constexpr auto SHORT_LIFE = std::chrono::seconds(60);  // a bag gone sooner than this counts as a failure
constexpr unsigned MOST_FAILURES = 3;                  // then off until the game restarts

enum class Answer { Accepted, Refused, Error };
// "Put one `item` into `slot` of the record `parent`."
using AskGame = Answer (*)(uint64_t base, uint32_t inventory, const Guid& parent, uint32_t item, uint32_t slot);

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
constexpr Function ALL[]{FIND_INVENTORY,CONSTRUCT,FILL,CHECK_REASON,PREPARE_THREAD,SUBMIT,SUBMIT_BODY,DESTROY,LOCK,UNLOCK};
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
#else
// The offline test puts a pretend game here.
ReadMemory read_memory = nullptr;
AskGame ask_game = nullptr;
#endif

struct State {
    bool started{}, off{};                 // off: until the game restarts
    uint64_t base{};                       // where the game is loaded
    std::string last_reason;
    Guid seen_trunk{};                     // the trunk of the previous look
    Clock::time_point next_look{};
    // The last request.
    bool waiting{};                        // accepted, but the bag is not there yet
    uint32_t inventory{}, place{};
    Guid trunk{}, bag{};
    Clock::time_point asked_at{};
    unsigned failures{};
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

// Address of the loaded game, or 0 if it is not exactly the version we know.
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
    if (image.coff_timestamp != GAME_VERSION || image.image_size != GAME_SIZE) {
        say("stopped: not game version 1.0.2.1 (0x" + hex32(image.coff_timestamp) + ")");
        return 0;
    }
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
Room look_in_trunk(uint32_t inventory, const Guid& trunk, uint32_t size, uint32_t& place) {
    Record record{};
    if (!read_item(inventory, trunk, record) || !same_guid(guid_at(record, 0), trunk)) return Room::Unreadable;
    const uint32_t bags = u32(record.bytes.data() + 0x38);
    if (bags > TRUNK_PLACES.size()) return Room::Full;
    std::vector<uint32_t> used;
    bool empty_bag = false;
    for (uint32_t i = 0; i < bags; ++i) {
        // Every bag must be readable, or a place could look free when it is not.
        if (!read_child(inventory, trunk, i, record)) return Room::Unreadable;
        used.push_back(u32(record.bytes.data() + 0x24));
        // Only the known duffels: a trunk can hold other records with nothing inside.
        const uint32_t item = u32(record.bytes.data() + 0x10);
        if ((item == BAG_ITEM || bag_item_hash(item)) && u32(record.bytes.data() + 0x38) == 0) empty_bag = true;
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
    const Answer answer = ask_game(state.base, inventory, trunk, BAG_ITEM, place);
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

// One look around. `pressed`: the player pressed CarryAll's button (setting Button).
// True if a duffel was requested.
bool look(bool pressed, Clock::time_point now) {
    const Guid previous = state.seen_trunk;
    state.seen_trunk = {};
    uint64_t lo{}, hi{};
    uint32_t inventory{};
    Guid branch{}, holder{}, worn{}, trunk{};
    if (!get_player_inventory(lo, hi, inventory) || vehicle_state(lo, hi) != VehicleState::OnFoot) return false;
    // Only with no bag at all, neither on the back nor in the hand.
    if (!character_branch(inventory, branch) ||
        !child_guid(inventory, branch, BAG_PARENT_HASH, BAG_PARENT_SLOT, holder) ||
        bag_status(inventory, holder, worn) != BagStatus::Empty) return false;
    Car car{};
    float closest = 0;
    const std::vector<Car> cars = current_cars();
    if (cars.empty()) return reason("the game lists no current car"), false;
    for (const Car& c : cars) {
        Position p{};
        if (!position_at(c, lo, hi, p) || !(pressed ? behind(p) : nearby(p))) continue;
        if ((car.lo || car.hi) && distance(p) >= closest) continue;
        car = c;
        closest = distance(p);
    }
    if (!car.lo && !car.hi) return false;
    uint32_t size = 0, place = 0;
    if (!find_trunk(inventory, car, trunk, size)) return reason("this car has no trunk that CarryAll knows"), false;
    switch (look_in_trunk(inventory, trunk, size, place)) {
        case Room::HasEmptyBag: return reason("the trunk has an empty bag"), false;
        case Room::Full: return reason("the trunk is full (" + std::to_string(size) + " bags), none added"), false;
        case Room::Unreadable: return reason("the trunk could not be read, none added"), false;
        case Room::Free: break;
    }
    state.seen_trunk = trunk;
    // Without a button press, wait for two equal looks, so a loading game can settle.
    if (!pressed && !same_guid(previous, trunk)) return false;
    reason("adding one to the trunk (" + std::to_string(size) + " places)");
    return add(inventory, trunk, place, now);
}

bool ready() {
    if (!state.started) {
        state.started = true;
        state.base = known_game();
        if (!state.base || !code_ok(state.base)) state.off = true;
        else say("ready");
    }
    return !state.off && !state.waiting;
}

// CarryAll's own button. True means the press was used here.
bool button() {
    return settings.empty_duffel == EmptyDuffel::Button && ready() && look(true, Clock::now());
}

void tick() {
    if (settings.empty_duffel == EmptyDuffel::Off) return;
    const auto now = Clock::now();
    if (now < state.next_look) return;
    state.next_look = now + LOOK_EVERY;
    if (state.waiting) return wait_for_bag(now);
    if (!ready() || settings.empty_duffel != EmptyDuffel::Always) return;
    if (quick.phase == QuickPhase::Idle && scan.phase == Phase::Idle && !draw_check.active) look(false, now);
}

} // namespace trunk_duffel
