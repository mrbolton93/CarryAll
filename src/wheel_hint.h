// "STOW" and its button beside the game's own "DROP (B)" while the weapon wheel is open, and left of
// it the number of guns in the bag: "BAG (2/3)". With nothing to stow or no room, only that number.
// The game's own list of wheel options cannot be extended, so this is drawn next to it.
//
// Two ways to draw it:
//  1. As a picture inside the game (wheel_picture.h). The game places it like its own menus,
//     so it also fits when the game does not fill the whole window.
//  2. Simple look: the runner draws a close copy over the window, on its own thread, which
//     only reads the atomic values below. Used when the picture is not possible.
// Positions are for a screen 1080 units high, measured from the right edge.
#pragma once
#include "wheel_picture.h"

namespace wheel_hint {
enum Text : int { None, Count, Offer, Chosen }; // the number shows with each but None
std::atomic<int> text{None};
std::atomic<uint32_t> button{XINPUT_GAMEPAD_DPAD_DOWN};
std::atomic<uint64_t> key{};       // name of the key, up to 8 letters; 0 = show the controller button
std::atomic<bool> playstation{};   // show PlayStation names and shapes instead of Xbox ones
std::atomic<bool> simple{true};    // which of the two looks is on now
std::atomic<int> guns{}, most_guns{}; // in the bag now, and how many it holds; 0 guns = no number
std::atomic<bool> customize{};     // leave room for the game's own CUSTOMIZE (A)
std::atomic<Language> language{};  // which word to show for STOW
vise_handle_t handle{};
bool asked{}, shown{};

// Measured in screenshots of the open wheel, against a STOW drawn at a known place. DROP
// starts 132 units from the right edge and CUSTOMIZE 300, with 20 units between two of them.
constexpr float MIDDLE = 1037.1f, ICON = 30, BESIDE_DROP = 152, BESIDE_CUSTOMIZE = 320, WORD_GAP = 10.5f, EDGE = 1.5f;
// In another language the game's own words are longer and reach further left. Measured in
// screenshots of 2026-12-31, against the same wheel in English.
struct Room { float drop, customize; }; // more room needed than beside DROP and CUSTOMIZE
constexpr Room SPANISH_ROOM{20, 33};    // SOLTAR, PERSONALIZAR
constexpr Room FRENCH_ROOM{21, 48};     // LACHER, PERSONNALISER

// arm: which way a D-pad button points, -1 for the others. See wheel_picture::d_pad.
using wheel_picture::Shape;
struct ButtonName { uint32_t mask; const char* letters; bool round; int arm; Shape shape = Shape::None; };
constexpr ButtonName BUTTONS[]{
    {XINPUT_GAMEPAD_DPAD_UP, "UP", false, 0}, {XINPUT_GAMEPAD_DPAD_RIGHT, "RIGHT", false, 1},
    {XINPUT_GAMEPAD_DPAD_DOWN, "DOWN", false, 2}, {XINPUT_GAMEPAD_DPAD_LEFT, "LEFT", false, 3},
    {XINPUT_GAMEPAD_A, "A", true, -1}, {XINPUT_GAMEPAD_B, "B", true, -1}, {XINPUT_GAMEPAD_X, "X", true, -1}, {XINPUT_GAMEPAD_Y, "Y", true, -1},
    {XINPUT_GAMEPAD_LEFT_SHOULDER, "LB", false, -1}, {XINPUT_GAMEPAD_RIGHT_SHOULDER, "RB", false, -1}, {PadLT, "LT", false, -1}, {PadRT, "RT", false, -1},
    {XINPUT_GAMEPAD_LEFT_THUMB, "L3", true, -1}, {XINPUT_GAMEPAD_RIGHT_THUMB, "R3", true, -1},
    {XINPUT_GAMEPAD_BACK, "VIEW", false, -1}, {XINPUT_GAMEPAD_START, "MENU", false, -1}};
// Only the buttons that differ. The simple look has no shapes and shows the word in a box.
constexpr ButtonName PLAYSTATION[]{
    {XINPUT_GAMEPAD_A, "CROSS", false, -1, Shape::Cross}, {XINPUT_GAMEPAD_B, "CIRCLE", false, -1, Shape::Circle},
    {XINPUT_GAMEPAD_X, "SQUARE", false, -1, Shape::Square}, {XINPUT_GAMEPAD_Y, "TRIANGLE", false, -1, Shape::Triangle},
    {XINPUT_GAMEPAD_LEFT_SHOULDER, "L1", false, -1}, {XINPUT_GAMEPAD_RIGHT_SHOULDER, "R1", false, -1}, {PadLT, "L2", false, -1}, {PadRT, "R2", false, -1},
    {XINPUT_GAMEPAD_BACK, "CREATE", false, -1}, {XINPUT_GAMEPAD_START, "OPTIONS", false, -1}};
const ButtonName& button_name() {
    if (playstation) for (const auto& entry : PLAYSTATION) if (entry.mask == button.load()) return entry;
    for (const auto& entry : BUTTONS) if (entry.mask == button.load()) return entry;
    return BUTTONS[2];
}
// The place follows the language of the game, not of CarryAll: the word beside it is the game's.
// The other languages are not measured and get the most room: a gap looks better than an overlap.
Room room() {
    const GameLanguage game = game_language;
    if (game == GameLanguage::English) return {0, 0};
    if (game == GameLanguage::Spanish) return SPANISH_ROOM;
    if (game != GameLanguage::Unknown) return FRENCH_ROOM;
    const Language ours = language; // the game did not tell: the player probably uses the same one
    return ours == Language::Spanish ? SPANISH_ROOM : ours == Language::French ? FRENCH_ROOM : Room{0, 0};
}
float icon_right() {
    const Room more = room();
    return customize ? BESIDE_CUSTOMIZE + more.drop + more.customize : BESIDE_DROP + more.drop;
}
const char* word() { return tr("STOW", language); }
// "BAG (2/3)", or nothing while the bag holds no gun. How many a bag holds is only known then.
std::string count() {
    return guns ? std::string(tr("BAG", language)) + " (" + std::to_string(guns) + "/" + std::to_string(most_guns) + ")" : "";
}
void count_guns() { guns = static_cast<int>(bag_store::stowed()); most_guns = static_cast<int>(bag_limit()); }
uint64_t pack(const std::string& name) {
    uint64_t out{};
    for (size_t i = 0; i < name.size() && i < 8; ++i)
        out |= static_cast<uint64_t>(static_cast<unsigned char>(upper(name.substr(i, 1))[0])) << (i * 8);
    return out;
}
std::string unpack(uint64_t packed) {
    std::string out;
    for (; packed; packed >>= 8) out += static_cast<char>(packed & 0xFF);
    return out;
}

// ---- Picture inside the game -----------------------------------------------------------

constexpr uint64_t DRAW_SPRITE = 0x9F47B86CD5A28148ull; // GRAPHICS::_DRAW_SCRIPT_SPRITE_WITH_UV
constexpr uint64_t SCREEN_SIZE = 0xB7AE79EB148BBA50ull; // GRAPHICS::GET_ACTUAL_SCREEN_RESOLUTION
constexpr const char* PICTURE_NAME = "carryall_stow";

struct Uploaded { uint64_t key{}; int width{}, height{}, count_width{}; std::string shows; };
Uploaded picture;      // the picture the game has now, and what it shows
bool gave_up{};
vise_gameui_api_v1 ui{}; // VISE's table of game UI calls; size 0 = not loaded yet
std::atomic<int> screen_w{1920}, screen_h{1080}; // the game's picture, without black bars

void say(const std::string& what) { log(("[CarryAll] Wheel text: " + what).c_str()); }

// The game finds a texture by this number, made from its name (Jenkins one-at-a-time hash).
uint32_t name_hash(const char* name) {
    uint32_t h = 0;
    for (; *name; ++name) { h += static_cast<unsigned char>(*name); h += h << 10; h ^= h >> 6; }
    h += h << 3; h ^= h >> 11;
    return h + (h << 15);
}
// Gets VISE's table of game UI calls, once.
bool load_ui() {
    if (ui.size) return true;
    const HMODULE core = GetModuleHandleW(L"vise_core.dll");
    const auto address = core ? GetProcAddress(core, "vise_core_get_gameui_api") : nullptr;
    if (!address) { gave_up = true; say("this runner has no pictures for mods, using the simple look"); return false; }
    int (VISE_CALL* get)(void*, uint32_t) = nullptr;
    static_assert(sizeof(get) == sizeof(address));
    std::memcpy(&get, &address, sizeof(get));
    if (get(&ui, sizeof(ui)) != 1) { ui = {}; say("VISE's game UI is not ready yet"); return false; }
    return true;
}
// The trunk's weapon menu looks like the normal wheel to CarryAll, but has other buttons where
// STOW would be. The game's list of prompts tells them apart: in the logs of 2026-12-29, this one
// was there in every normal wheel with a long gun and never at the trunk, with controller and
// keyboard.
// True as well if the runner cannot tell.
constexpr uint32_t NORMAL_WHEEL_PROMPT = 0x047008EDu;
bool normal_wheel() {
    if (ui.size < offsetof(vise_gameui_api_v1, prompt_stack_snapshot) + sizeof(ui.prompt_stack_snapshot) || !ui.prompt_stack_snapshot) return true;
    vise_gameui_prompt_stack_v1 seen{};
    seen.size = sizeof(seen);
    if (ui.prompt_stack_snapshot(ui.ctx, 250, &seen) != VISE_OK) return true;
    const auto end = seen.hashes + (std::min)(seen.count, 16u);
    return std::find(seen.hashes, end, NORMAL_WHEEL_PROMPT) != end;
}
// Paints the picture and hands it to the game through VISE. Only when the number, the button or
// the screen size has changed. stow: with STOW and its button. False: use the simple look.
bool prepare_picture(bool stow) {
    if (gave_up) return false;
    const uint64_t packed = key.load();
    const auto& pad = button_name();
    const std::string shows = count() + (guns && stow ? " + " : "") + (stow ? std::string(word()) + " " + (packed ? "key " + unpack(packed) : "button " + std::string(pad.letters)) : "") + "@" + std::to_string(screen_w) + "x" + std::to_string(screen_h);
    if (picture.key && picture.shows == shows) return true;
    if (!load_ui()) return false;
    if (ui.size < offsetof(vise_gameui_api_v1, picture_rgba) + sizeof(ui.picture_rgba) || !ui.picture_rgba) {
        gave_up = true; say("this runner is too old for pictures, using the simple look"); return false;
    }
    wheel_picture::Picture made;
    if (!wheel_picture::paint(stow ? word() : "", packed ? unpack(packed) : pad.letters, !packed && pad.round, packed ? -1 : pad.arm, static_cast<float>(screen_h) / 1080, made, packed ? Shape::None : pad.shape, count())) {
        gave_up = true; say("Windows could not paint the picture, using the simple look"); return false;
    }
    uint64_t new_key = 0;
    const auto status = ui.picture_rgba(ui.ctx, PICTURE_NAME, static_cast<uint32_t>(made.width), static_cast<uint32_t>(made.height), made.pixels.data(), made.pixels.size(), &new_key);
    if (status != VISE_OK || !new_key) { say("the game did not take the picture, status " + std::to_string(status)); return false; }
    picture = {new_key, made.width, made.height, made.count_width, shows};
    say("picture ready, " + shows + ", " + std::to_string(made.width) + "x" + std::to_string(made.height));
    return true;
}
// The upper half of the picture is the white STOW, the lower half the gray one.
bool draw_picture() {
    const auto f = [](float value) { uint32_t bits; std::memcpy(&bits, &value, sizeof(bits)); return static_cast<uint64_t>(bits); };
    const float unit = static_cast<float>(screen_h) / 1080, full_w = static_cast<float>(picture.width), h = static_cast<float>(picture.height) / 2;
    // With no STOW now, only the left part of the picture is drawn: the number.
    const float w = text == Count ? static_cast<float>(picture.count_width) : full_w;
    if (w <= 0) return true;
    // Whole dots of the screen, so that the picture stays sharp.
    const float left = std::round(static_cast<float>(screen_w) - icon_right() * unit - w + 2 * unit), top = std::round(MIDDLE * unit - h / 2);
    const float half = text == Chosen ? 0.5f : 0.0f;
    vise_native_ctx_v1 call{};
    // picture, texture, middle x and y, width, height (0 to 1), angle, color, part of the picture
    return invoke_hash(DRAW_SPRITE, {picture.key, name_hash(PICTURE_NAME), f((left + w / 2) / static_cast<float>(screen_w)), f((top + h / 2) / static_cast<float>(screen_h)),
        f(w / static_cast<float>(screen_w)), f(h / static_cast<float>(screen_h)), f(0), 255, 255, 255, 255, f(0), f(half), f(w / full_w), f(half + 0.5f)}, call);
}

// ---- Simple look -----------------------------------------------------------------------

void VISE_CALL draw(void*, const vise_draw_api_v1* d) {
    const int now = text.load();
    if (now == None || !simple.load() || !d || d->size < offsetof(vise_draw_api_v1, measure_text_px) + sizeof(d->measure_text_px)) return;
    // The window can be wider or higher than the game's picture. Then the game puts black bars
    // on both sides, and STOW must stay beside DROP, inside the picture.
    const float shape = static_cast<float>(screen_w) / static_cast<float>(screen_h);
    const float picture_w = (std::min)(d->viewport_width, d->viewport_height * shape), picture_h = picture_w / shape;
    const float right = (d->viewport_width + picture_w) / 2;
    const float u = picture_h / 1080, middle = (d->viewport_height - picture_h) / 2 + MIDDLE * u;
    const auto view_of = [](const std::string& s) { return vise_str_view_t{s.data(), s.size()}; };
    const uint64_t packed = key.load();
    const std::string name = packed ? unpack(packed) : std::string(button_name().letters), label = word(), number = count();
    const float name_size = 19 * u, label_size = 25 * u;
    float nw = 0, nh = 0, lw = 0, lh = 0;
    d->measure_text_px(d->ctx, view_of(name), name_size, VISE_TEXT_WEIGHT_BOLD, &nw, &nh);
    d->measure_text_px(d->ctx, view_of(label), label_size, VISE_TEXT_WEIGHT_BOLD, &lw, &lh);
    float cw = 0, ch = 0;
    if (!number.empty()) d->measure_text_px(d->ctx, view_of(number), label_size, VISE_TEXT_WEIGHT_BOLD, &cw, &ch);
    if (!(nw > 0) || !(nh > 0) || !(lw > 0) || !(lh > 0)) return;
    const float size = ICON * u, width = (std::max)(size, nw + 14 * u), left = right - icon_right() * u - width, top = middle - size / 2;
    const float light = now == Chosen ? 0.4f : 0.98f; // gray once pressed, like DROP
    // One word with a dark edge; `end` is its right side.
    const auto write = [&](const std::string& what, float end, float wide, float high, float bright) {
        const float x = end - wide / 2, y = middle - high / 2, edge = EDGE * u;
        for (const float dx : {-edge, edge}) for (const float dy : {-edge, edge})
            d->draw_text_px(d->ctx, x + dx, y + dy, view_of(what), label_size, VISE_TEXT_WEIGHT_BOLD, 0, 0, 0, 1, VISE_TEXT_ALIGN_CENTER);
        d->draw_text_px(d->ctx, x, y, view_of(what), label_size, VISE_TEXT_WEIGHT_BOLD, bright, bright, bright, 1, VISE_TEXT_ALIGN_CENTER);
    };
    float end = right - icon_right() * u;
    if (now != Count) {
        const float corner = packed || !button_name().round ? 6 * u : size / 2, ring = 2 * u;
        d->draw_rect(d->ctx, left, top, width, size, 0.01f, 0.01f, 0.02f, 1, corner);
        d->draw_rect(d->ctx, left + ring, top + ring, width - 2 * ring, size - 2 * ring, light, light, light, 1, corner - ring);
        d->draw_text_px(d->ctx, left + width / 2, middle - nh / 2, view_of(name), name_size, VISE_TEXT_WEIGHT_BOLD, 0.11f, 0.11f, 0.13f, 1, VISE_TEXT_ALIGN_CENTER);
        end = left - WORD_GAP * u;
        write(label, end, lw, lh, light);
        end -= lw + wheel_picture::BETWEEN * u;
    }
    if (cw > 0) write(number, end, cw, ch, 0.98f);
}

// ---- Used by the wheel code ------------------------------------------------------------

// Asked once, the first time the feature is on. Without it, only the simple look is missing.
void start() {
    if (asked) return;
    asked = true;
    constexpr auto needed = offsetof(vise_host_api_v1, unregister_hud) + sizeof(decltype(vise_host_api_v1::unregister_hud));
    shown = api->size >= needed && api->register_hud && api->unregister_hud &&
        api->register_hud(api->ctx, draw, nullptr, &handle) == VISE_OK;
    say(shown ? "simple look ready" : "this runner cannot draw the simple look");
}
// The wheel just opened. An empty key_name means it was opened with the controller.
void open(bool offer, uint32_t pad_button, const std::string& key_name) {
    button = pad_button;
    read_game_language();
    language = spoken();
    key = pack(key_name);
    int32_t w{}, h{};
    vise_native_ctx_v1 call{};
    if (invoke_hash(SCREEN_SIZE, {ptr(&w), ptr(&h)}, call) && w >= 320 && h >= 200 && w <= 16384 && h <= 16384) { screen_w = w; screen_h = h; }
    text = None; // track_wheel shows it
    if (!offer && !guns) return;
    const bool use_simple = !prepare_picture(offer);
    simple = use_simple;
    say((guns ? count() + " ready, " : std::string()) + (offer ? "STOW ready, " : "no STOW, ") + (use_simple ? "simple look, " : "picture, ") + (key_name.empty() ? "button " + std::string(button_name().letters) : "key " + key_name));
}
// Every gameplay tick: a sprite lasts one frame.
void tick() {
    if (text == None || simple || draw_picture()) return;
    simple = true;
    say("the picture could not be drawn, using the simple look");
}
void stop() {
    text = None;
    if (shown) api->unregister_hud(api->ctx, handle);
    asked = shown = gave_up = false;
    simple = true;
    ui = {};
    picture = {}; // the game keeps the picture itself; the same name replaces it next time
    handle = {};
}
} // namespace wheel_hint
