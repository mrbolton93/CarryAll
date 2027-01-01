// CarryAll v0.6.1 - one button puts a long gun in the bag, with read-only inventory diagnostics.
// VISE 1.1 ABI prefix. Two files change the inventory: bag_store.h takes an owned gun off the body and
// puts it back, trunk_duffel.h adds and removes an empty duffel.
#include <windows.h>
#include <hidsdi.h>
#include <Xinput.h>
#include <vise.h>
#include <vise/game_ui.hpp>

#include <algorithm>
#include <cctype>
#include <charconv>
#include <string_view>
#include <vector>
#include <array>
#include <atomic>
#include <cstddef>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <map>
#include <string>
#include <unordered_set>
#include <unordered_map>
#include <mutex>
#include <bit>
#include <cmath>
#include <utility>
#include <random>

namespace {
namespace fs = std::filesystem;

constexpr auto VERSION = "0.6.1";
constexpr uint16_t ABI_MAJOR = 1, ABI_MINOR = 1;
constexpr uint32_t CANDIDATE_HASH = 0x0F8B3AA4u;
constexpr uint32_t SECOND_BAG_HASH = 0x8C703474u;
#include "duffel_designs.h"
// Observed shared root, per-character branch, and stable slots (not instance GUIDs).
constexpr uint32_t INVENTORY_ROOT_HASH = 0x48C58E62u;
constexpr uint32_t INVENTORY_ROOT_SLOT = 0xA1212100u;
constexpr uint32_t CHARACTER_BRANCH_HASH = 0x4F31C2D3u;
constexpr uint32_t LUCIA_INVENTORY = 0xC0000002u, LUCIA_BAG_BRANCH = 0xDEA71BFAu;
constexpr uint32_t JASON_INVENTORY = 0xC0000003u, JASON_BAG_BRANCH = 0xD07C7F8Du;
uint32_t character_branch_slot(uint32_t inventory) {
    if (inventory==LUCIA_INVENTORY) return LUCIA_BAG_BRANCH;
    if (inventory==JASON_INVENTORY) return JASON_BAG_BRANCH;
    return 0; // unknown inventory; never guess character ownership
}
bool bag_item_hash(uint32_t hash) {
    return hash==CANDIDATE_HASH || hash==SECOND_BAG_HASH;
}
constexpr uint32_t BAG_SLOT = 0x2A0DE6F6u; // verified back slot
constexpr uint32_t HAND_BAG_SLOT = 0x42ED18B0u;
constexpr uint32_t BAG_STORAGE_SLOT = 0x23C538BEu;
// Observed vehicle container variants: diagnostics only, never eligibility.
constexpr uint32_t STORAGE_CONTAINER_SMALL = 0x37055C7Cu;
constexpr uint32_t STORAGE_CONTAINER_LARGE = 0xC6986959u;
constexpr uint32_t MAX_CARRIED_BAGS = 2;
constexpr uint32_t BAG_PARENT_HASH = 0xADD53A2Du;
constexpr uint32_t BAG_PARENT_SLOT = 0x5E21B84Fu;
// tool_parachute_backpack in the character's SLOTID_TOOL list. The record always
// exists; its equipped byte is 1 while shown, but can stay 0 after a vehicle exit.
constexpr uint32_t PARACHUTE_HASH = 0x02874CE7u;
constexpr uint32_t TOOL_SLOT = 0xC4DE1C03u;
// The pack on the back is an attached prop. Object models use 64-bit
// MurmurHash3 names: prop_am_player_parachute_ram_bag_01a.
constexpr uint64_t PARACHUTE_MODEL = 0xC5A1B1AAD79B45B7ull;
constexpr uint32_t MAX_RECORDS = 8192;
constexpr uint32_t MAX_PROBES = 32768;
constexpr uint32_t MAX_CHILDREN = 8192;
constexpr uint32_t MAX_DEPTH = 24;
constexpr uint32_t MAX_ASCENTS = 24;
constexpr uint32_t PROBES_PER_TICK = 6;

const vise_host_api_v1* api = nullptr;
vise_handle_t tick{};
bool first_tick = true;
bool previous_scan = false, previous_cancel = false, previous_inspect = false;
bool previous_restore = false, previous_manual = false;

vise_str_view_t view(const char* text) {
    return {text, std::strlen(text)};
}
// Diagnostics are independent of gameplay. A failed log write must never
// stop a stow, throw across the host ABI or flood VISE with warnings.
fs::path config_path();
fs::path local_log_path;
std::mutex local_log_mutex;
bool local_log_warned=false;
constexpr uintmax_t LOG_LIMIT=512*1024;
fs::path log_backup(unsigned index) {
    auto path=local_log_path;
    path+=index==1?L".1":L".2";
    return path;
}
bool append_local_log(const char* message) {
    if (local_log_path.empty()) return false;
    SYSTEMTIME t{};
    GetLocalTime(&t);
    char stamp[64]{};
    std::snprintf(stamp,sizeof(stamp),"%04u-%02u-%02u %02u:%02u:%02u.%03u [INFO] ",
        unsigned(t.wYear),unsigned(t.wMonth),unsigned(t.wDay),unsigned(t.wHour),
        unsigned(t.wMinute),unsigned(t.wSecond),unsigned(t.wMilliseconds));
    std::string line=stamp;
    line+=message;
    line+='\n';
    if (line.size()>LOG_LIMIT) return false;
    std::error_code ec;
    const bool exists=fs::exists(local_log_path,ec);
    if (ec) return false;
    if (exists) {
        const auto size=fs::file_size(local_log_path,ec);
        if (ec) return false;
        if (size>LOG_LIMIT-line.size()) {
            fs::remove(log_backup(2),ec);
            if (ec) return false;
            if (fs::exists(log_backup(1),ec)) {
                if (ec) return false;
                fs::rename(log_backup(1),log_backup(2),ec);
                if (ec) return false;
            } else if (ec) return false;
            fs::rename(local_log_path,log_backup(1),ec);
            if (ec) return false;
        }
    }
    std::ofstream out(local_log_path,std::ios::binary|std::ios::app);
    if (!out) return false;
    out.write(line.data(),static_cast<std::streamsize>(line.size()));
    out.close();
    return !out.fail();
}
void log(const char* message) {
    if (api && api->log) api->log(api->ctx, VISE_LOG_INFO, view(message));
    bool warn=false;
    try {
        std::lock_guard<std::mutex> guard(local_log_mutex);
        if (!append_local_log(message) && !local_log_warned) {
            local_log_warned=true; warn=true;
        }
    } catch (...) {
        // Logging is strictly best effort.
    }
    if (warn && api && api->log)
        api->log(api->ctx,VISE_LOG_INFO,view("[CarryAll] Local log unavailable; VISE logging remains active"));
}
fs::path snapshot_directory() {
    const auto ini=config_path();
    return ini.empty()?fs::path{}:ini.parent_path()/L"CarryAll-snapshots";
}

// INI is loaded once on plugin initialization, from the ASI module directory.
constexpr auto DEFAULT_INI=R"INI(; CarryAll v0.6.1 - change these in game: VISE Menu > Extensions & Custom Menus > CarryAll.
; Or edit the INI beside CarryAll.asi with the game closed.
; Reset everything: delete this file with the game closed. CarryAll writes a new one.
; 0 = Disabled, 1 = Enabled (for Enabled, ParachuteAsBackpack, SlingWithoutBag, DynamicDrawing and ResumeAfterVehicle).
[Gameplay]
; Language: for the CarryAll page in VISE Menu and STOW in the weapon wheel: Auto, English, Spanish or French.
; Auto = the language of the game, or English if CarryAll does not have it.
Language=Auto
; RetrieveMode: 0 = Draw the original weapon, 1 = Restore it to your back.
RetrieveMode=0
; StowAnimation: 0 = Instant (v0.3.2), 1 = Request native animated holster.
StowAnimation=1
; RetrieveAnimation: 0 = Instant, 1 = Request native animated draw (Draw mode only).
RetrieveAnimation=1
; ParachuteAsBackpack: 1 = A visible parachute on your back also allows stowing.
ParachuteAsBackpack=1
; SlingWithoutBag: 1 = With no duffel or parachute, sling the weapon visibly.
SlingWithoutBag=1
; DynamicDrawing: 1 = With empty hands, the button draws a weapon you carry.
; An off-hand long gun is always first. Standing: back long gun, then pistol.
; Crouched or with a duffel in the off hand: pistol, then back long gun.
; 0 = Off, only draw what the button put away.
DynamicDrawing=1
ResumeAfterVehicle=1
; LongGunsPerBag: 1, 2 or 3 in a duffel. A backpack or a parachute always holds one.
; With a long gun in your hands, the button puts it in the bag, if there is room.
; With empty hands, the button takes them out again, last one first.
; The game itself never lets you carry more than two long guns outside the bag.
LongGunsPerBag=3
; WheelStow: 1 = Stow from the weapon wheel, 0 = off. With the wheel open, highlight a long gun,
; press STOW beside DROP, then let the wheel close on that gun. STOW uses your CarryAll
; button or key: with InputMode=0 that is SecondButton, else Button.
WheelStow=1
; EmptyDuffel: how you get an empty duffel, to hide a long gun without loot first.
; Take it out with the game's own trunk menu. Works in your current car, if the
; trunk has a free place, and never adds a second empty one. Come with a bag, and
; the empty one makes room for it. Game 1.0.2.1 only.
; Always = one waits in the trunk when you come to your car without a bag.
; Button = the button below adds one when you stand behind your car without a bag.
; Off    = CarryAll never adds one.
EmptyDuffel=Always
; DuffelDesign: what the empty duffel looks like.
; Random         = any of the 15 designs, all equally often.
; RandomLessPink = plain bags most of the time, pink and loud ones rarely.
; Specific       = always the one named in SpecificDuffel.
DuffelDesign=Random
; SpecificDuffel: Black, Gray, Brown, LightGray, Green, Burgundy, BlueRed, RedBlack,
; BrownPattern, GreenCamo, SwingerClub, Floral, Pink, PinkCheetah, Eris.
SpecificDuffel=Black
; Visibility check interval (50-1000 ms); vehicle persistence uses 50 ms while stowed.
VisibilityCheckMs=250
; Maximum initial holster / draw confirmation wait (1000-15000 ms).
HolsterTimeoutMs=4000
; Maximum wait for entry detection or attachment recovery after exit (1000-15000 ms).
VehicleResumeTimeoutMs=5000

[Keyboard]
Enabled=1
; InputMode: 0 = Two-button combination, 1 = Hold,
;            2 = Double tap, 3 = Single button.
InputMode=0
; Keys: RightMouse, A-Z, 0-9, F1-F24, Ctrl, Shift, Alt, Space, Tab, Home, End,
; PageUp, PageDown, Insert, Delete, Up, Down, Left, Right.
; 2 is the runner's own key for D-pad Down.
; Modifier chords such as Ctrl+Shift+O are also accepted.
Button=RightMouse
; Used only in mode 0. Both buttons must be held at the same time.
SecondButton=2
; Used only in mode 1 (100-3000 ms).
HoldMs=500
; Used only in mode 2 (100-1000 ms).
DoubleTapMs=300

[Controller]
Enabled=1
; InputMode: 0 = Two-button combination, 1 = Hold,
;            2 = Double tap, 3 = Single button.
InputMode=0
; XInput buttons: A, B, X, Y, LB, RB, LT, RT, L3, R3,
; Back (View), Start (Menu), DPadUp, DPadDown, DPadLeft, DPadRight.
; PlayStation: LT = L2, RT = R2, LB = L1, RB = R1, A = Cross, B = Circle,
; X = Square, Y = Triangle, Back = Create/Share, Start = Options.
Button=LT
; Used only in mode 0.
SecondButton=DPadDown
; Used only in mode 1 (100-3000 ms).
HoldMs=500
; Used only in mode 2 (100-1000 ms).
DoubleTapMs=300
; ButtonStyle: which buttons STOW shows in the weapon wheel: Auto, Xbox or PlayStation.
; Auto = PlayStation while a DualSense or DualShock 4 is connected, else Xbox. With the
; keyboard, STOW always shows your key.
ButtonStyle=Auto

[Diagnostics]
; Set optional diagnostics to None to disable. EmergencyRestore stays enabled.
Inspect=Ctrl+Shift+I
Snapshot=Ctrl+Shift+K
CancelSnapshot=Ctrl+Shift+L
EmergencyRestore=Ctrl+Shift+P
ManualStow=Ctrl+Shift+J
)INI";
struct Hotkey {
    int key{};
    bool ctrl{}, shift{}, alt{};
    std::string label;
};
struct InputTiming {
    bool enabled=true;
    int mode=0, hold_ms=500, double_tap_ms=300;
};
struct KeyboardBinding {
    InputTiming timing{};
    // Like the controller's LT + D-pad Down: aim and press 2, the runner's own key for D-pad Down.
    Hotkey primary{VK_RBUTTON,false,false,false,"RightMouse"};
    Hotkey secondary{'2',false,false,false,"2"};
};
constexpr uint32_t PadLT=0x10000u, PadRT=0x20000u;
struct ControllerBinding {
    InputTiming timing{true,0,500,300};
    uint32_t primary=PadLT, secondary=XINPUT_GAMEPAD_DPAD_DOWN;
    std::string primary_label="LT", secondary_label="DPadDown";
};
enum class EmptyDuffel { Off, Always, Button };
enum class DuffelChoice { Random, LessPink, Specific };
enum class Language { Auto, English, Spanish, French };
enum class ButtonStyle { Auto, Xbox, PlayStation }; // which buttons STOW shows
struct Settings {
    KeyboardBinding keyboard{};
    ControllerBinding controller{};
    Hotkey restore{'P',true,true,false,"Ctrl+Shift+P"};
    Hotkey inspect{'I',true,true,false,"Ctrl+Shift+I"};
    Hotkey snapshot{'K',true,true,false,"Ctrl+Shift+K"};
    Hotkey cancel{'L',true,true,false,"Ctrl+Shift+L"};
    Hotkey manual{'J',true,true,false,"Ctrl+Shift+J"};
    bool resume_after_vehicle=true, parachute_backpack=true, sling_without_bag=true, dynamic_drawing=true;
    EmptyDuffel empty_duffel=EmptyDuffel::Always;
    DuffelChoice duffel_choice=DuffelChoice::Random;
    uint32_t specific_duffel=SECOND_BAG_HASH; // an item type from DUFFEL_DESIGNS, used with Specific
    ButtonStyle button_style=ButtonStyle::Auto;
    Language language=Language::Auto;
    int retrieve_mode=0, stow_animation=1, retrieve_animation=1;
    int long_guns_per_bag=3;
    bool wheel_stow=true;
    int visibility_check_ms=250, holster_timeout_ms=4000, vehicle_resume_timeout_ms=5000;
};
Settings settings;
const char* choice_name(DuffelChoice choice) { // as in the INI
    return choice==DuffelChoice::Specific?"Specific":choice==DuffelChoice::LessPink?"RandomLessPink":"Random";
}
std::string trim(std::string_view s) {
    const auto first=s.find_first_not_of(" \t\r\n");
    if (first==std::string_view::npos) return {};
    return std::string(s.substr(first,s.find_last_not_of(" \t\r\n")-first+1));
}
std::string upper(std::string s) {
    for (auto& c:s) c=static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    return s;
}
bool parse_int(const std::string& value,int& out,int min_value,int max_value) {
    int n{};
    const auto r=std::from_chars(value.data(),value.data()+value.size(),n);
    if (r.ec!=std::errc{} || r.ptr!=value.data()+value.size() || n<min_value || n>max_value)
        return false;
    out=n; return true;
}
bool parse_hotkey(const std::string& value,Hotkey& out,bool allow_disabled) {
    const auto v=upper(trim(value));
    Hotkey candidate{};
    if (v=="NONE") {
        if (!allow_disabled) return false;
        candidate.label="None"; out=candidate; return true;
    }
    size_t start=0;
    while (start<=v.size()) {
        auto end=v.find('+',start);
        auto token=trim(v.substr(start,end==std::string::npos?end:end-start));
        if (token.empty()) return false;
        if (token=="CTRL" || token=="CONTROL") {
            if (candidate.ctrl) return false;
            candidate.ctrl=true;
        } else if (token=="SHIFT") {
            if (candidate.shift) return false;
            candidate.shift=true;
        } else if (token=="ALT") {
            if (candidate.alt) return false;
            candidate.alt=true;
        } else {
            if (candidate.key) return false;
            if (token.size()==1 && ((token[0]>='A' && token[0]<='Z') ||
                                    (token[0]>='0' && token[0]<='9')))
                candidate.key=token[0];
            else if (token.size()>=2 && token[0]=='F') {
                int n{};
                if (!parse_int(token.substr(1),n,1,24)) return false;
                candidate.key=VK_F1+n-1;
            } else {
                constexpr std::pair<std::string_view,int> names[]={
                    {"SPACE",VK_SPACE},{"TAB",VK_TAB},{"HOME",VK_HOME},{"END",VK_END},
                    {"PAGEUP",VK_PRIOR},{"PAGEDOWN",VK_NEXT},{"INSERT",VK_INSERT},
                    {"DELETE",VK_DELETE},{"UP",VK_UP},{"DOWN",VK_DOWN},
                    {"LEFT",VK_LEFT},{"RIGHT",VK_RIGHT}
                };
                for (const auto& [name,key]:names) if (token==name) candidate.key=key;
                if (!candidate.key) return false;
            }
        }
        if (end==std::string::npos) break;
        start=end+1;
    }
    if (!candidate.key) return false;
    candidate.label=value;
    out=std::move(candidate); return true;
}
bool same_hotkey(const Hotkey& a,const Hotkey& b) {
    return a.key && a.key==b.key && a.ctrl==b.ctrl && a.shift==b.shift && a.alt==b.alt;
}
bool is_down(int vk) { return (GetAsyncKeyState(vk)&0x8000)!=0; }
bool down(const Hotkey& key,bool ctrl,bool shift,bool alt) {
    return key.key && ctrl==key.ctrl && shift==key.shift && alt==key.alt && is_down(key.key);
}
bool parse_bool(const std::string& value,bool& out) {
    const auto b=upper(value);
    if (b=="TRUE" || b=="1" || b=="YES") {out=true;return true;}
    if (b=="FALSE" || b=="0" || b=="NO") {out=false;return true;}
    return false;
}
bool parse_empty_duffel(const std::string& value,EmptyDuffel& out) {
    const auto v=upper(value);
    if (v=="ALWAYS") {out=EmptyDuffel::Always;return true;}
    if (v=="BUTTON") {out=EmptyDuffel::Button;return true;}
    if (v=="OFF") {out=EmptyDuffel::Off;return true;}
    return false;
}
bool parse_button_style(const std::string& value,ButtonStyle& out) {
    const auto v=upper(value);
    if (v=="AUTO") {out=ButtonStyle::Auto;return true;}
    if (v=="XBOX") {out=ButtonStyle::Xbox;return true;}
    if (v=="PLAYSTATION") {out=ButtonStyle::PlayStation;return true;}
    return false;
}
bool parse_language(const std::string& value,Language& out) {
    const auto v=upper(value);
    if (v=="AUTO") {out=Language::Auto;return true;}
    if (v=="ENGLISH") {out=Language::English;return true;}
    if (v=="SPANISH") {out=Language::Spanish;return true;}
    if (v=="FRENCH") {out=Language::French;return true;}
    return false;
}
bool parse_duffel_choice(const std::string& value,DuffelChoice& out) {
    const auto v=upper(value);
    if (v=="RANDOM") {out=DuffelChoice::Random;return true;}
    if (v=="RANDOMLESSPINK") {out=DuffelChoice::LessPink;return true;}
    if (v=="SPECIFIC") {out=DuffelChoice::Specific;return true;}
    return false;
}
// The name in any case, also with spaces ("light gray").
bool parse_specific_duffel(const std::string& value,uint32_t& out) {
    auto v=upper(value);
    v.erase(std::remove(v.begin(),v.end(),' '),v.end());
    for (const DuffelDesign& design:DUFFEL_DESIGNS)
        if (v==upper(design.name)) {out=design.item;return true;}
    return false;
}
bool parse_keyboard_button(const std::string& value,Hotkey& out) {
    const auto b=upper(trim(value));
    if (b=="CTRL" || b=="CONTROL") {out={VK_CONTROL,true,false,false,value};return true;}
    if (b=="SHIFT") {out={VK_SHIFT,false,true,false,value};return true;}
    if (b=="ALT") {out={VK_MENU,false,false,true,value};return true;}
    if (b=="RIGHTMOUSE") {out={VK_RBUTTON,false,false,false,value};return true;}
    return parse_hotkey(value,out,false);
}
bool parse_pad_button(const std::string& value,uint32_t& out,std::string& label) {
    const auto b=upper(trim(value));
    constexpr std::pair<std::string_view,uint32_t> buttons[]={
        {"A",XINPUT_GAMEPAD_A},{"B",XINPUT_GAMEPAD_B},{"X",XINPUT_GAMEPAD_X},{"Y",XINPUT_GAMEPAD_Y},
        {"LB",XINPUT_GAMEPAD_LEFT_SHOULDER},{"RB",XINPUT_GAMEPAD_RIGHT_SHOULDER},{"LT",PadLT},{"RT",PadRT},
        {"L3",XINPUT_GAMEPAD_LEFT_THUMB},{"R3",XINPUT_GAMEPAD_RIGHT_THUMB},
        {"LS",XINPUT_GAMEPAD_LEFT_THUMB},{"RS",XINPUT_GAMEPAD_RIGHT_THUMB},
        {"BACK",XINPUT_GAMEPAD_BACK},{"VIEW",XINPUT_GAMEPAD_BACK},
        {"START",XINPUT_GAMEPAD_START},{"MENU",XINPUT_GAMEPAD_START},
        {"DPADUP",XINPUT_GAMEPAD_DPAD_UP},{"DPADDOWN",XINPUT_GAMEPAD_DPAD_DOWN},
        {"DPADLEFT",XINPUT_GAMEPAD_DPAD_LEFT},{"DPADRIGHT",XINPUT_GAMEPAD_DPAD_RIGHT}
    };
    for (const auto& [name,mask]:buttons) if (b==name) {out=mask;label=value;return true;}
    return false;
}
bool parse_timing(const std::string& key,const std::string& value,InputTiming& timing) {
    if (key=="ENABLED") return parse_bool(value,timing.enabled);
    if (key=="INPUTMODE") return parse_int(value,timing.mode,0,3);
    if (key=="HOLDMS") return parse_int(value,timing.hold_ms,100,3000);
    if (key=="DOUBLETAPMS") return parse_int(value,timing.double_tap_ms,100,1000);
    return true;
}
Hotkey keyboard_chord(const KeyboardBinding& b) {
    auto out=b.primary;
    if (b.timing.mode==0) {
        out.ctrl=out.ctrl||b.secondary.ctrl;
        out.shift=out.shift||b.secondary.shift;
        out.alt=out.alt||b.secondary.alt;
    }
    return out;
}
bool keyboard_pressed(bool ctrl,bool shift,bool alt) {
    const auto& b=settings.keyboard;
    if (!b.timing.enabled) return false;
    // While aiming, Shift (sprint) and Ctrl (crouch) may be held too, as on the controller.
    if (b.timing.mode==0 && b.primary.key==VK_RBUTTON) return is_down(VK_RBUTTON) && is_down(b.secondary.key);
    return down(keyboard_chord(b),ctrl,shift,alt) &&
        (b.timing.mode!=0 || is_down(b.secondary.key));
}

// Each device has a separate edge/hold/tap state. A release is required
// after connection/startup before it can trigger.
using Clock=std::chrono::steady_clock;
struct Gesture {
    bool ready{}, previous{}, hold_fired{}, tap_pending{};
    Clock::time_point pressed_at{}, tap_at{};
    bool update(bool pressed,const InputTiming& timing,Clock::time_point now) {
        if (!timing.enabled) {*this={};return false;}
        if (!ready) {if (!pressed) ready=true;return false;}
        if (tap_pending && now-tap_at>std::chrono::milliseconds(timing.double_tap_ms))
            tap_pending=false;
        bool fired=false;
        if (pressed && !previous) {
            pressed_at=now;hold_fired=false;
            if (timing.mode==0 || timing.mode==3) fired=true;
            else if (timing.mode==2) {
                if (tap_pending) {fired=true;tap_pending=false;}
                else {tap_pending=true;tap_at=now;}
            }
        }
        if (pressed && timing.mode==1 && !hold_fired &&
            now-pressed_at>=std::chrono::milliseconds(timing.hold_ms)) {
            fired=true;hold_fired=true;
        }
        previous=pressed;
        return fired;
    }
};
Gesture keyboard_gesture, controller_gesture;
using XInputGetStateFn=DWORD (WINAPI*)(DWORD,XINPUT_STATE*);
HMODULE xinput_module=nullptr;
XInputGetStateFn xinput_get_state=nullptr;
int pad_index=-1;
Clock::time_point pad_next_scan{};
#include "playstation_pad.h"
void close_controller() {
    playstation_pad::close();
    xinput_get_state=nullptr;
    if (xinput_module) FreeLibrary(xinput_module);
    xinput_module=nullptr;pad_index=-1;pad_next_scan={};controller_gesture={};
}
void initialize_controller() {
    close_controller();
    if (!settings.controller.timing.enabled) return;
    // VISE already uses an xinput proxy in the game directory; load Microsoft's
    // DLL only from System32, rather than loading a second copy of that proxy.
    std::array<wchar_t,32768> system_dir{};
    const auto length=GetSystemDirectoryW(system_dir.data(),static_cast<UINT>(system_dir.size()));
    if (!length || length>=system_dir.size()) {
        log("[CarryAll] XInput system directory unavailable; keyboard still enabled");return;
    }
    for (const auto* name:{L"xinput1_4.dll",L"xinput9_1_0.dll"}) {
        const auto path=fs::path(std::wstring(system_dir.data(),length))/name;
        auto module=LoadLibraryExW(path.wstring().c_str(),nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
        if (!module) continue;
        auto proc=GetProcAddress(module,"XInputGetState");
        if (proc) {
            static_assert(sizeof(xinput_get_state)==sizeof(proc));
            std::memcpy(&xinput_get_state,&proc,sizeof(proc));
            xinput_module=module;break;
        }
        FreeLibrary(module);
    }
    if (!xinput_get_state) log("[CarryAll] XInput unavailable; keyboard still enabled");
    else log("[CarryAll] XInput initialized; waiting for controller");
}
uint32_t pad_buttons(const XINPUT_GAMEPAD& g) {
    uint32_t flags=g.wButtons;
    if (g.bLeftTrigger>=XINPUT_GAMEPAD_TRIGGER_THRESHOLD) flags|=PadLT;
    if (g.bRightTrigger>=XINPUT_GAMEPAD_TRIGGER_THRESHOLD) flags|=PadRT;
    return flags;
}
bool controller_pressed(Clock::time_point now) {
    if (!settings.controller.timing.enabled) return false;
    XINPUT_STATE state{};
    if (pad_index>=0 && xinput_get_state(static_cast<DWORD>(pad_index),&state)!=ERROR_SUCCESS) {
        pad_index=-1;controller_gesture={};pad_next_scan=now+std::chrono::seconds(1);
        log("[CarryAll] XInput controller disconnected");
    }
    if (xinput_get_state && pad_index<0 && now>=pad_next_scan) {
        pad_next_scan=now+std::chrono::seconds(1);
        for (DWORD i=0;i<4;++i) {
            if (xinput_get_state(i,&state)==ERROR_SUCCESS) {
                pad_index=static_cast<int>(i);controller_gesture={};
                log(("[CarryAll] XInput controller connected: slot "+std::to_string(i)).c_str());
                break;
            }
        }
    }
    uint32_t flags=0;
    if (pad_index>=0) flags=pad_buttons(state.Gamepad);
    // Only without an XInput controller. Steam Input and similar tools show a PlayStation
    // controller as an Xbox one, and then one press must not count twice.
    else if (!playstation_pad::buttons(now,flags)) return false;
    const auto& b=settings.controller;
    return (flags&b.primary)==b.primary &&
           (b.timing.mode!=0 || (flags&b.secondary)==b.secondary);
}
bool hot_loaded=false; // VISE runs a watched plugin from its .vise-hot copy
fs::path config_path() {
    HMODULE module=nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&settings),&module)) return {};
    std::vector<wchar_t> buffer(32768);
    const auto n=GetModuleFileNameW(module,buffer.data(),static_cast<DWORD>(buffer.size()));
    if (!n || n>=buffer.size()) return {};
    auto dir=fs::path(std::wstring(buffer.data(),n)).parent_path();
    hot_loaded=dir.filename()==L".vise-hot";
    if (hot_loaded) dir=dir.parent_path();
    return dir/L"CarryAll.ini";
}
// Sets one value. Used for each INI line and by the settings menu, so both accept
// the same values. Section and key are upper case. False = not a valid value.
bool apply_value(Settings& s,const std::string& sec,const std::string& key,const std::string& value) {
    if (sec=="KEYBOARD") {
        auto& b=s.keyboard;
        if (key=="BUTTON") return parse_keyboard_button(value,b.primary);
        if (key=="SECONDBUTTON") return parse_keyboard_button(value,b.secondary);
        return parse_timing(key,value,b.timing);
    }
    if (sec=="CONTROLLER") {
        auto& b=s.controller;
        if (key=="BUTTON") return parse_pad_button(value,b.primary,b.primary_label);
        if (key=="SECONDBUTTON") return parse_pad_button(value,b.secondary,b.secondary_label);
        if (key=="BUTTONSTYLE") return parse_button_style(value,s.button_style);
        return parse_timing(key,value,b.timing);
    }
    if (key=="LANGUAGE") return parse_language(value,s.language);
    if (key=="RETRIEVEMODE") return parse_int(value,s.retrieve_mode,0,1);
    if (key=="STOWANIMATION") return parse_int(value,s.stow_animation,0,1);
    if (key=="RETRIEVEANIMATION") return parse_int(value,s.retrieve_animation,0,1);
    if (key=="RESUMEAFTERVEHICLE") return parse_bool(value,s.resume_after_vehicle);
    if (key=="PARACHUTEASBACKPACK") return parse_bool(value,s.parachute_backpack);
    if (key=="SLINGWITHOUTBAG") return parse_bool(value,s.sling_without_bag);
    if (key=="DYNAMICDRAWING") return parse_bool(value,s.dynamic_drawing);
    if (key=="LONGGUNSPERBAG") return parse_int(value,s.long_guns_per_bag,1,3);
    if (key=="WHEELSTOW") return parse_bool(value,s.wheel_stow);
    if (key=="EMPTYDUFFEL") return parse_empty_duffel(value,s.empty_duffel);
    if (key=="DUFFELDESIGN") return parse_duffel_choice(value,s.duffel_choice);
    if (key=="SPECIFICDUFFEL") return parse_specific_duffel(value,s.specific_duffel);
    if (key=="VISIBILITYCHECKMS") return parse_int(value,s.visibility_check_ms,50,1000);
    if (key=="HOLSTERTIMEOUTMS") return parse_int(value,s.holster_timeout_ms,1000,15000);
    if (key=="VEHICLERESUMETIMEOUTMS") return parse_int(value,s.vehicle_resume_timeout_ms,1000,15000);
    return true; // unknown keys are ignored
}
// Combinations that cannot work. Also shared by the INI and the settings menu.
bool same_keyboard_buttons(const Settings& s) {
    return s.keyboard.timing.mode==0 && s.keyboard.primary.key==s.keyboard.secondary.key;
}
bool same_controller_buttons(const Settings& s) {
    return s.controller.timing.mode==0 && s.controller.primary==s.controller.secondary;
}
bool shortcuts_clash(const Settings& s) {
    const Hotkey* bindings[]={&s.restore,&s.inspect,&s.snapshot,&s.cancel,&s.manual};
    for (size_t i=0;i<std::size(bindings);++i) {
        for (size_t j=i+1;j<std::size(bindings);++j)
            if (same_hotkey(*bindings[i],*bindings[j])) return true;
        if (!s.keyboard.timing.enabled) continue;
        auto active=keyboard_chord(s.keyboard);
        if (same_hotkey(*bindings[i],active)) return true;
        if (s.keyboard.timing.mode==0) {
            active.key=s.keyboard.secondary.key;
            if (same_hotkey(*bindings[i],active)) return true;
        }
    }
    return false;
}
void read_settings(std::istream& input) {
    std::string line,section;
    // Legacy deployed INIs remain usable. Explicit new sections take precedence.
    std::vector<std::array<std::string,3>> entries;
    bool first=true, new_keyboard=false, new_diagnostics=false;
    while (std::getline(input,line)) {
        if (first && line.compare(0,3,"\xEF\xBB\xBF")==0) line.erase(0,3);
        first=false;
        auto comment=line.find_first_of(";#");
        if (comment!=std::string::npos) line.erase(comment);
        line=trim(line);
        if (line.empty()) continue;
        if (line.front()=='[' && line.back()==']') {
            section=upper(trim(std::string_view(line).substr(1,line.size()-2)));
            if (section=="KEYBOARD") new_keyboard=true;
            if (section=="DIAGNOSTICS") new_diagnostics=true;
            continue;
        }
        auto eq=line.find('=');
        if (eq==std::string::npos) continue;
        entries.push_back({section,upper(trim(std::string_view(line).substr(0,eq))),
            trim(std::string_view(line).substr(eq+1))});
    }
    bool legacy=false;
    for (const auto& entry:entries) {
        const auto& sec=entry[0];const auto& key=entry[1];const auto& value=entry[2];
        bool valid=true;
        if (sec=="KEYBOARD" || sec=="CONTROLLER" || sec=="GAMEPLAY") valid=apply_value(settings,sec,key,value);
        else if (sec=="DIAGNOSTICS" || sec=="KEYBINDS") {
            if (sec=="KEYBINDS") {
                legacy=true;
                if (key=="STOW" && !new_keyboard) {
                    Hotkey old{};
                    valid=parse_hotkey(value,old,true);
                    if (valid) {
                        settings.keyboard.timing.enabled=old.key!=0;
                        settings.keyboard.timing.mode=3;
                        if (old.key) settings.keyboard.primary=old;
                    }
                }
                if (new_diagnostics) continue;
            }
            Hotkey* binding=nullptr;
            if (key=="EMERGENCYRESTORE" || key=="RESTORE") binding=&settings.restore;
            else if (key=="INSPECT") binding=&settings.inspect;
            else if (key=="SNAPSHOT") binding=&settings.snapshot;
            else if (key=="CANCELSNAPSHOT") binding=&settings.cancel;
            else if (key=="MANUALSTOW") binding=&settings.manual;
            if (binding) valid=parse_hotkey(value,*binding,binding!=&settings.restore);
        }
        if (!valid) log(("[CarryAll] Invalid INI setting "+sec+"."+key+"; keeping previous/default value").c_str());
    }
    Settings defaults;
    if (same_keyboard_buttons(settings)) {
        settings.keyboard=defaults.keyboard;
        log("[CarryAll] Keyboard combination needs two different keys; using default");
    }
    if (same_controller_buttons(settings)) {
        settings.controller=defaults.controller;
        log("[CarryAll] Controller combination needs two different buttons; using default");
    }
    if (shortcuts_clash(settings)) {
        settings.keyboard=defaults.keyboard;
        settings.restore=defaults.restore;settings.inspect=defaults.inspect;
        settings.snapshot=defaults.snapshot;settings.cancel=defaults.cancel;settings.manual=defaults.manual;
        log("[CarryAll] Conflicting keyboard bindings; using default keyboard/diagnostic bindings");
    }
    if (legacy && !new_keyboard) log("[CarryAll] Legacy INI loaded; new toggle modes use defaults until configured");
}
void load_settings() {
    settings=Settings{};
    try {
        const auto path=config_path();
        if (path.empty()) {log("[CarryAll] INI path unavailable; using defaults");return;}
        if (!fs::exists(path)) {
            std::ofstream out(path);
            out<<DEFAULT_INI;
            out.close();
            if (!out) {log("[CarryAll] INI creation failed; using defaults");return;}
        }
        std::ifstream input(path);
        if (!input) {log("[CarryAll] INI open failed; using defaults");return;}
        read_settings(input);
        if (input.bad()) {settings=Settings{};log("[CarryAll] INI read failed; using defaults");return;}
        const auto utf8=path.u8string();
        const std::string name(utf8.begin(),utf8.end());
        log(("[CarryAll] Configuration loaded: "+name).c_str());
    } catch (...) {
        settings=Settings{};
        log("[CarryAll] INI load failed; using defaults");
    }
}
std::string mode_label(int mode) {
    switch (mode) {
        case 0:return "combination";
        case 1:return "hold";
        case 2:return "double tap";
        default:return "single press";
    }
}
void log_bindings() {
    const auto& k=settings.keyboard;
    const auto& c=settings.controller;
    log(("[CarryAll] "+settings.snapshot.label+" snapshot | "+settings.cancel.label+
         " cancel snapshot | "+settings.inspect.label+" inspect").c_str());
    log(("[CarryAll] Keyboard toggle: "+(k.timing.enabled?
        k.primary.label+(k.timing.mode==0?" + "+k.secondary.label:"")+" ("+mode_label(k.timing.mode)+")":
        std::string("disabled"))+" | emergency restore: "+settings.restore.label+
        " | manual fallback: "+settings.manual.label).c_str());
    log(("[CarryAll] Controller toggle: "+(c.timing.enabled?
        c.primary_label+(c.timing.mode==0?" + "+c.secondary_label:"")+" ("+mode_label(c.timing.mode)+")":
        std::string("disabled"))+" | RetrieveMode="+std::to_string(settings.retrieve_mode)+
        " | StowAnimation="+std::to_string(settings.stow_animation)+
        " | RetrieveAnimation="+std::to_string(settings.retrieve_animation)+
        " | ParachuteAsBackpack="+std::to_string(settings.parachute_backpack?1:0)+
        " | SlingWithoutBag="+std::to_string(settings.sling_without_bag?1:0)+
        " | DynamicDrawing="+std::to_string(settings.dynamic_drawing?1:0)+
        " | LongGunsPerBag="+std::to_string(settings.long_guns_per_bag)+
        " | WheelStow="+std::to_string(settings.wheel_stow?1:0)+
        " | EmptyDuffel="+(settings.empty_duffel==EmptyDuffel::Always?"Always":
            settings.empty_duffel==EmptyDuffel::Button?"Button":"Off")+
        " | DuffelDesign="+choice_name(settings.duffel_choice)+
        " | SpecificDuffel="+design_name(settings.specific_duffel)).c_str());
}

bool invoke(const char* name, std::initializer_list<uint64_t> args,
            vise_native_ctx_v1& call) {
    call = {};
    call.size = sizeof(call);
    if (!api || !api->invoke_native || args.size() > VISE_NATIVE_MAX_ARGS)
        return false;
    uint64_t hash = 0;
    if (api->resolve_native_name(api->ctx, view(name), &hash) != VISE_OK || !hash)
        return false;
    for (uint64_t arg : args) call.args[call.arg_count++] = arg;
    return api->invoke_native(api->ctx, hash, &call) == VISE_OK;
}
bool invoke_hash(uint64_t hash,std::initializer_list<uint64_t> args,vise_native_ctx_v1& call) {
    call={};
    call.size=sizeof(call);
    if (!api || !api->invoke_native || args.size()>VISE_NATIVE_MAX_ARGS) return false;
    for (uint64_t arg:args) call.args[call.arg_count++]=arg;
    return api->invoke_native(api->ctx,hash,&call)==VISE_OK;
}
bool scalar(const char* name, std::initializer_list<uint64_t> args,
            uint64_t& result) {
    vise_native_ctx_v1 call{};
    result = 0;
    if (!invoke(name, args, call) || call.return_count < 1) return false;
    result = call.returns[0];
    return true;
}
template<class T> uint64_t ptr(T* p) {
    return static_cast<uint64_t>(reinterpret_cast<uintptr_t>(p));
}

struct alignas(16) Guid {
    std::array<unsigned char, 32> bytes{};
};
struct alignas(16) Record {
    std::array<unsigned char, 128> bytes{};
};
uint32_t u32(const unsigned char* p) {
    uint32_t out = 0;
    std::memcpy(&out, p, sizeof(out));
    return out;
}
Guid guid_at(const Record& r, size_t offset) {
    Guid out{};
    std::memcpy(out.bytes.data(), r.bytes.data() + offset, 16);
    return out;
}
bool zero_guid(const Guid& guid) {
    for (size_t i = 0; i < 16; ++i) if (guid.bytes[i]) return false;
    return true;
}
std::string guid_text(const Guid& guid) {
    char out[40]{};
    const auto* p = guid.bytes.data();
    std::snprintf(out, sizeof(out), "%08X-%08X-%08X-%08X",
                  u32(p), u32(p+4), u32(p+8), u32(p+12));
    return out;
}
std::string hex32(uint32_t value) {
    char out[9]{};
    std::snprintf(out, sizeof(out), "%08X", value);
    return out;
}
std::string raw_hex(const Record& r) {
    static constexpr char HEX[] = "0123456789ABCDEF";
    std::string out;
    out.reserve(r.bytes.size()*2);
    for (unsigned char b : r.bytes) {
        out.push_back(HEX[b >> 4]); out.push_back(HEX[b & 15]);
    }
    return out;
}

bool get_player_inventory(uint64_t& lo, uint64_t& hi, uint32_t& id) {
    vise_native_ctx_v1 c{};
    uint64_t result{};
    if (!invoke("PLAYER::PLAYER_PED_ID", {}, c) || c.return_count < 2)
        return false;
    lo = c.returns[0]; hi = c.returns[1];
    if (!lo && !hi) return false;
    if (!scalar("INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED",
                {lo, hi}, result)) return false;
    id = static_cast<uint32_t>(result);
    return id && id != 0xFFFFFFFFu;
}
bool get_weapon_guid(uint64_t lo, uint64_t hi, Guid& guid) {
    uint64_t result{};
    guid = {};
    return scalar("WEAPON::_GET_CURRENT_PED_WEAPON_GUID",
                  {lo, hi, ptr(guid.bytes.data())}, result) &&
           result && !zero_guid(guid);
}
bool read_item(uint32_t id, const Guid& guid, Record& rec) {
    uint64_t result{};
    rec = {};
    return scalar("INVENTORY::INVENTORY_GET_INVENTORY_ITEM",
                  {id, ptr(guid.bytes.data()), ptr(rec.bytes.data()), 0}, result)
           && result != 0;
}
bool read_child(uint32_t id, const Guid& parent, uint32_t index, Record& rec) {
    uint64_t result{};
    rec = {};
    return scalar("INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_CHILD",
                  {id, ptr(parent.bytes.data()), index, ptr(rec.bytes.data())},
                  result) && result != 0;
}

void inspect_player() {
    uint64_t lo{}, hi{}, result{};
    uint32_t inventory{};
    char message[256]{};
    if (!get_player_inventory(lo, hi, inventory)) {
        log("[CarryAll] Player inventory unavailable"); return;
    }
    std::snprintf(message, sizeof(message), "[CarryAll] Inventory: 0x%08X", inventory);
    log(message);
    uint32_t weapon{};
    if (!scalar("WEAPON::GET_CURRENT_PED_WEAPON", {lo,hi,ptr(&weapon),0,0}, result)
        || !result) {
        log("[CarryAll] Current weapon unavailable"); return;
    }
    std::snprintf(message,sizeof(message),"[CarryAll] Weapon: 0x%08X",weapon);
    log(message);
    Guid guid{};
    if (!get_weapon_guid(lo, hi, guid)) {
        log("[CarryAll] Weapon GUID unavailable"); return;
    }
    const std::string key = guid_text(guid);
    std::snprintf(message,sizeof(message),"[CarryAll] Weapon GUID: %s",key.c_str());
    log(message);
    if (scalar("WEAPON::_GET_CURRENT_AMMO_TYPE_FROM_GUID",
               {lo,hi,ptr(guid.bytes.data())},result)) {
        uint32_t ammo=static_cast<uint32_t>(result);
        std::snprintf(message,sizeof(message),"[CarryAll] Ammo type: 0x%08X",ammo);
        log(message);
        if (ammo && scalar("WEAPON::GET_PED_AMMO_BY_TYPE",{lo,hi,ammo},result)) {
            std::snprintf(message,sizeof(message),"[CarryAll] Ammo by type: %d",
                          static_cast<int32_t>(result));
            log(message);
        }
    }
    int32_t loaded{};
    if (scalar("WEAPON::GET_AMMO_IN_CLIP_BY_INVENTORY_UID",
               {lo,hi,ptr(&loaded),ptr(guid.bytes.data())},result) && result) {
        std::snprintf(message,sizeof(message),"[CarryAll] Loaded ammo: %d",loaded);
        log(message);
    }
}

// Each discovered GUID is written once. Queue entries persist across ticks.
struct Pending {
    Guid guid{};
    uint32_t depth{}, next{}, count{};
};
enum class Phase { Idle, Ascend, Enumerate };
struct DiagnosticRow {
    Record record{};
    std::string parent;
    uint32_t depth{};
};
struct Scan {
    Phase phase = Phase::Idle;
    uint32_t inventory{}, ascents{}, records{}, probes{}, failed{}, duplicates{},
             zero_guids{}, candidates{}, depth_caps{}, child_caps{};
    bool limited = false, manual_allowed = false;
    Record root{};
    Guid root_guid{}, anchor_weapon{}, bag_parent{}, bag_guid{};
    uint32_t bag_matches{}, owned_containers{}, owned_branches{};
    std::string root_stop, root_key, root_hash, anchor_source;
    std::unordered_set<std::string> ancestors, seen;
    std::deque<Pending> queue;
    fs::path partial, final, summary, bag_report;
    std::vector<DiagnosticRow> diagnostic_rows;
    std::ofstream csv;
};
Scan scan;

struct Prepared {
    uint32_t inventory{};
    Guid weapon{}, bag_parent{};
    bool ready{};
    Guid bag{}; // bind manual and quick preparation to the selected back instance
};
Prepared prepared;
struct Hidden {
    bool active{};
    uint64_t lo{}, hi{};
    uint32_t inventory{}, point{};
    Guid weapon{}, parent{}, bag{};
    bool override_applied{}, cancel_requested{}, suspended{}, vehicle_seen{};
    std::chrono::steady_clock::time_point resume_deadline{};
    int last_bag_status=-1;
    Clock::time_point child_gap_until{};
    bool child_gap_extended{};
};
Hidden hidden;
std::chrono::steady_clock::time_point last_check;

bool same_guid(const Guid& a, const Guid& b) {
    return std::memcmp(a.bytes.data(), b.bytes.data(),16)==0;
}

// Bag records may be regenerated and back/hand slots can swap. Verify the
// persistent owner/container and select its unique back-slot child each time.
enum class BagStatus { Present, ParentReadFailed, ParentChanged, WrongOwner, OwnerUnverified, Empty,
                       Ambiguous, ChildReadFailed, ChildChanged, BackMissing, UnexpectedSlot, InvalidChild, ParachuteHidden };
// Ownership is checked even for cached parents, manual stow and vehicle resume.
// The observed GUIDs are session-specific. Use structural hashes and the
// current inventory ID, then positively verify the ancestry with read-only calls.
enum class BagOwner { Owned, Other, Unverified };
BagOwner bag_owner(uint32_t inventory,const Record& container) {
    const auto expected=character_branch_slot(inventory);
    if (!expected) return BagOwner::Unverified;
    const Guid owner=guid_at(container,0x14);
    Record branch{},root{};
    if (zero_guid(owner) || !read_item(inventory,owner,branch) ||
        !same_guid(guid_at(branch,0),owner) ||
        u32(branch.bytes.data()+0x10)!=CHARACTER_BRANCH_HASH) return BagOwner::Unverified;
    const auto slot=u32(branch.bytes.data()+0x24);
    if (slot!=expected) return (slot==LUCIA_BAG_BRANCH || slot==JASON_BAG_BRANCH)?
        BagOwner::Other:BagOwner::Unverified;
    const Guid root_guid=guid_at(branch,0x14);
    const bool valid_root=!zero_guid(root_guid) && read_item(inventory,root_guid,root) &&
        same_guid(guid_at(root,0),root_guid) && zero_guid(guid_at(root,0x14)) &&
        u32(root.bytes.data()+0x10)==INVENTORY_ROOT_HASH &&
        u32(root.bytes.data()+0x24)==INVENTORY_ROOT_SLOT;
    return valid_root?BagOwner::Owned:BagOwner::Unverified;
}
struct BagObservation {
    Record container{};
    std::array<Record,MAX_CARRIED_BAGS> children{};
    uint32_t observed_count{};
    bool container_read{};
    Guid hand{};
};
std::string describe_record(const Record& rec) {
    return "guid="+guid_text(guid_at(rec,0))+
        " parent="+guid_text(guid_at(rec,0x14))+
        " hash=0x"+hex32(u32(rec.bytes.data()+0x10))+
        " slot=0x"+hex32(u32(rec.bytes.data()+0x24))+
        " equipped="+std::to_string(rec.bytes[0x28])+
        " children="+std::to_string(u32(rec.bytes.data()+0x38));
}
BagStatus bag_status(uint32_t inventory,const Guid& parent,Guid& bag,
                     BagObservation* observation=nullptr) {
    bag={};
    Record container{},child{};
    if (!read_item(inventory,parent,container)) return BagStatus::ParentReadFailed;
    if (observation) { observation->container=container; observation->container_read=true; }
    if (!same_guid(guid_at(container,0),parent) ||
        u32(container.bytes.data()+0x10)!=BAG_PARENT_HASH ||
        u32(container.bytes.data()+0x24)!=BAG_PARENT_SLOT) return BagStatus::ParentChanged;
    const auto owner=bag_owner(inventory,container);
    if (owner==BagOwner::Other) return BagStatus::WrongOwner;
    if (owner!=BagOwner::Owned) return BagStatus::OwnerUnverified;
    const auto count=u32(container.bytes.data()+0x38);
    if (!count) return BagStatus::Empty;
    if (count>MAX_CARRIED_BAGS) return BagStatus::Ambiguous;
    Guid hand{}, seen_back{};
    bool back_valid=false;
    // No child ordering assumptions. Only a positively verified back slot
    // enables stow; the hand record cannot select or replace that bag.
    for (uint32_t i=0;i<count;++i) {
        if (!read_child(inventory,parent,i,child)) return BagStatus::ChildReadFailed;
        if (observation) observation->children[observation->observed_count++]=child;
        const auto id=guid_at(child,0);
        if (zero_guid(id) || !same_guid(guid_at(child,0x14),parent))
            return BagStatus::InvalidChild;
        if (same_guid(id,seen_back) || same_guid(id,hand)) return BagStatus::Ambiguous;
        const auto slot=u32(child.bytes.data()+0x24);
        if (slot==BAG_SLOT) {
            if (!zero_guid(seen_back)) return BagStatus::Ambiguous;
            seen_back=id;
            // Bag types differ by source, so the item hash is not an allowlist.
            // Owner, container and slot identify the worn bag; zero = incomplete.
            back_valid=u32(child.bytes.data()+0x10)!=0;
        } else if (slot==HAND_BAG_SLOT) {
            if (!zero_guid(hand)) return BagStatus::Ambiguous;
            hand=id;
            if (observation) observation->hand=hand;
        } else {
            return BagStatus::UnexpectedSlot;
        }
    }
    if (zero_guid(seen_back)) return BagStatus::BackMissing;
    // Report the observed back identity even if its record is incomplete.
    // Existing vehicle transition grace may retain only the original override.
    bag=seen_back;
    return back_valid?BagStatus::Present:BagStatus::ChildChanged;
}
bool is_parachute(const Record& rec) {
    return u32(rec.bytes.data()+0x10)==PARACHUTE_HASH &&
           u32(rec.bytes.data()+0x24)==TOOL_SLOT;
}
// A parachute has no container: its record sits directly on the character
// branch, so a parachute stow uses the item's own GUID as both parent and bag.
bool parachute_shown(uint32_t inventory,const Record& record);
BagStatus parachute_status(uint32_t inventory,const Guid& pack,Guid& bag) {
    bag={};
    Record record{};
    if (!read_item(inventory,pack,record)) return BagStatus::ParentReadFailed;
    if (!same_guid(guid_at(record,0),pack) || !is_parachute(record))
        return BagStatus::ParentChanged;
    const auto owner=bag_owner(inventory,record);
    if (owner==BagOwner::Other) return BagStatus::WrongOwner;
    if (owner!=BagOwner::Owned) return BagStatus::OwnerUnverified;
    if (!parachute_shown(inventory,record)) return BagStatus::ParachuteHidden;
    bag=pack;
    return BagStatus::Present;
}
// Checks whichever carrier a stow was bound to: a duffel container or a parachute.
BagStatus carrier_status(uint32_t inventory,const Guid& parent,Guid& bag,
                         BagObservation* observation=nullptr) {
    Record record{};
    if (settings.parachute_backpack && read_item(inventory,parent,record) && is_parachute(record))
        return parachute_status(inventory,parent,bag);
    return bag_status(inventory,parent,bag,observation);
}
bool carried_bag(uint32_t inventory,const Guid& parent,Guid& bag) {
    return carrier_status(inventory,parent,bag)==BagStatus::Present;
}
const char* bag_status_text(BagStatus status) {
    switch (status) {
        case BagStatus::Present:return "present";
        case BagStatus::ParentReadFailed:return "parent read failed";
        case BagStatus::ParentChanged:return "parent changed";
        case BagStatus::WrongOwner:return "bag belongs to other character";
        case BagStatus::OwnerUnverified:return "bag owner unverified";
        case BagStatus::Empty:return "parent empty";
        case BagStatus::Ambiguous:return "ambiguous children";
        case BagStatus::ChildReadFailed:return "child read failed";
        case BagStatus::ChildChanged:return "child changed";
        case BagStatus::BackMissing:return "back slot empty (hand bag only)";
        case BagStatus::UnexpectedSlot:return "unexpected carried bag slot";
        case BagStatus::InvalidChild:return "invalid child identity or parent";
        case BagStatus::ParachuteHidden:return "parachute not visible";
        default:return "unknown bag status";
    }
}

// Community-documented signature: ped[2 slots], output GUID pointer,
// small integer and bool. The integer's exact attach-point semantics are
// not established on this runner. Require a UNIQUE match before any write.
enum class Probe { Unavailable, Empty, Found };
Probe weapon_at(uint64_t lo,uint64_t hi,uint32_t point,Guid& guid) {
    guid={};
    uint64_t result{};
    if (!scalar("WEAPON::GET_PED_WEAPON_GUID_AT_ATTACH_POINT",
        {lo,hi,ptr(guid.bytes.data()),point,0},result)) return Probe::Unavailable;
    return (static_cast<uint8_t>(result)!=0 && !zero_guid(guid))
        ? Probe::Found : Probe::Empty;
}
// Live v0.4.0: leaving a vehicle clears the equipped byte although the pack stays
// on the back. The second source is the pack prop itself: the exact model, near
// and attached to this character. Read-only; any failed step means "not shown".
bool attached_to(uint64_t object_lo,uint64_t object_hi,uint64_t lo,uint64_t hi) {
    uint64_t result{};
    return scalar("ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY",{object_lo,object_hi,lo,hi},result) &&
        static_cast<uint8_t>(result)!=0;
}
enum PackProp { PackNotFound=0, PackNotAttached=1, PackAttached=2 };
int parachute_prop(uint64_t lo,uint64_t hi) {
    // Until these calls are proven live, name each one before its first use, so
    // that the last log line identifies the call if the game stops there.
    static bool traced[5]{};
    const auto trace=[](int step,const char* call) {
        if (traced[step]) return;
        traced[step]=true;
        log((std::string("[CarryAll] Parachute check: first call to ")+call).c_str());
    };
    trace(0,"GET_ENTITY_COORDS");
    vise_native_ctx_v1 position{},found{};
    if (!invoke("ENTITY::GET_ENTITY_COORDS",{lo,hi,1},position) || position.return_count<2)
        return PackNotFound;
    const float radius=2.0f;
    uint32_t radius_bits{};
    std::memcpy(&radius_bits,&radius,sizeof(radius_bits));
    int best=PackNotFound;
    for (uint64_t mission:{1ULL,0ULL}) {
        trace(1,"GET_CLOSEST_OBJECT_OF_TYPE");
        if (!invoke("OBJECT::GET_CLOSEST_OBJECT_OF_TYPE",{position.returns[0],position.returns[1],
            radius_bits,PARACHUTE_MODEL,0,mission},found) || found.return_count<2) continue;
        const uint64_t object_lo=found.returns[0],object_hi=found.returns[1];
        uint64_t result{};
        if (!object_lo && !object_hi) continue;
        trace(2,"DOES_ENTITY_EXIST");
        if (!scalar("ENTITY::DOES_ENTITY_EXIST",{object_lo,object_hi},result) || !static_cast<uint8_t>(result)) continue;
        trace(3,"GET_ENTITY_MODEL");
        if (!scalar("ENTITY::GET_ENTITY_MODEL",{object_lo,object_hi},result) || result!=PARACHUTE_MODEL) continue;
        trace(4,"IS_ENTITY_ATTACHED_TO_ENTITY");
        const int state=attached_to(object_lo,object_hi,lo,hi)?PackAttached:PackNotAttached;
        best=(std::max)(best,state);
    }
    return best;
}
int last_pack_flag=-1,last_pack_prop=-1;
bool parachute_shown(uint32_t inventory,const Record& record) {
    const int flag=record.bytes[0x28];
    int prop=last_pack_prop;
    // The prop is needed while the byte is not 1; otherwise only log changes.
    if (flag!=1 || flag!=last_pack_flag) {
        prop=PackNotFound;
        uint64_t lo{},hi{};uint32_t id{};
        if (get_player_inventory(lo,hi,id) && id==inventory) prop=parachute_prop(lo,hi);
    }
    if (flag!=last_pack_flag || prop!=last_pack_prop) {
        log(("[CarryAll] Parachute probe: flag="+std::to_string(flag)+" prop="+std::to_string(prop)+
            " (0 not found, 1 not attached, 2 worn)").c_str());
        last_pack_flag=flag;last_pack_prop=prop;
    }
    return flag==1 || prop==PackAttached;
}
bool set_visible(uint64_t lo,uint64_t hi,uint32_t point,bool visible) {
    vise_native_ctx_v1 c{};
    return invoke("WEAPON::_SET_PED_WEAPON_ATTACH_POINT_VISIBILITY",
        {lo,hi,point,visible?1ULL:0ULL},c);
}
// Stow intent and the currently applied visibility override are separate.
// Restore requests never leave a state that can conceal the weapon again.
bool clear_visibility_override() {
    if (!hidden.override_applied) return true;
    uint64_t result{};
    if (!scalar("ENTITY::DOES_ENTITY_EXIST",{hidden.lo,hidden.hi},result)) return false;
    if (static_cast<uint8_t>(result)!=0 &&
        !set_visible(hidden.lo,hidden.hi,hidden.point,true)) return false;
    hidden.override_applied=false;
    return true;
}
// The second stowed long gun (LongGunsPerBag=2). It has no bag checks of its own:
// it follows the first one in `hidden`, and is shown whenever that one is shown.
struct SecondGun {
    bool active{}, override_applied{}, release{};
    uint64_t lo{},hi{};
    uint32_t point{};
    Guid weapon{};
    Clock::time_point checked{}, missing_since{};
};
SecondGun second;
bool show_second() {
    if (!second.override_applied) return true;
    // After the two guns swap places, this point can belong to the first one.
    const bool first_owns_it=hidden.active && hidden.override_applied && hidden.point==second.point;
    uint64_t exists{};
    if (!first_owns_it) {
        if (!scalar("ENTITY::DOES_ENTITY_EXIST",{second.lo,second.hi},exists)) return false;
        if (static_cast<uint8_t>(exists)!=0 && !set_visible(second.lo,second.hi,second.point,true)) return false;
    }
    second.override_applied=false;
    return true;
}
bool release_second() {
    if (!second.active) return true;
    second.release=true; // a failed call is retried by maintain_second, never hidden again
    if (!show_second()) return false;
    second={};
    log("[CarryAll] Second long gun is visible again");
    return true;
}
bool restore_visibility() {
    release_second();
    if (!hidden.active) {
        log("[CarryAll] No stow is active"); return true;
    }
    const bool first=!hidden.cancel_requested;
    hidden.cancel_requested=true;
    if (!clear_visibility_override()) {
        if (first) log("[CarryAll] Restore deferred; will retry without re-hiding");
        return false;
    }
    hidden={};
    log("[CarryAll] Visibility restore requested; stow cleared");
    return true;
}
enum class Hands { Unavailable, Clear, TargetHeld };
Hands hands_state(uint64_t lo,uint64_t hi,const Guid& target) {
    bool unavailable=false;
    for (uint32_t ap=0;ap<2;++ap) {
        Guid g{};
        const auto r=weapon_at(lo,hi,ap,g);
        if (r==Probe::Found && same_guid(g,target)) return Hands::TargetHeld;
        if (r==Probe::Unavailable) unavailable=true;
    }
    return unavailable?Hands::Unavailable:Hands::Clear;
}
bool verify_not_in_hands(uint64_t lo,uint64_t hi,const Guid& target) {
    return hands_state(lo,hi,target)==Hands::Clear;
}
// Where a long gun sits when it is not in use: 9 = on the back, 10 = carried in the
// off hand. Returns 0 if the gun is anywhere else, in two places, held or unreadable.
constexpr uint32_t BACK_LONG_GUN=9, OFF_HAND_LONG_GUN=10;
uint32_t long_gun_point(uint64_t lo,uint64_t hi,const Guid& weapon) {
    if (!verify_not_in_hands(lo,hi,weapon)) return 0;
    uint32_t found=0;
    for (uint32_t ap=2;ap<=20;++ap) {
        Guid g{};
        const auto result=weapon_at(lo,hi,ap,g);
        if (result==Probe::Unavailable) return 0;
        if (result!=Probe::Found || !same_guid(g,weapon)) continue;
        if (found) return 0;
        found=ap;
    }
    return found==BACK_LONG_GUN || found==OFF_HAND_LONG_GUN?found:0;
}
// Read-only. Name from the VISE SDK, signature (weapon hash -> bool) from gta6.gg. Not
// proven live yet, so it is only used by LongGunsPerBag=2 and WheelStow=1.
bool is_long_gun(uint32_t inventory,const Guid& weapon) {
    static bool traced=false;
    Record item{};
    uint64_t result{};
    if (!read_item(inventory,weapon,item) || !same_guid(guid_at(item,0),weapon)) return false;
    if (!traced) {traced=true;log("[CarryAll] Long gun check: first call to _IS_WEAPON_A_LONGARM");}
    return scalar("WEAPON::_IS_WEAPON_A_LONGARM",{u32(item.bytes.data()+0x10)},result) &&
        static_cast<uint8_t>(result)!=0;
}
enum class VehicleState { Unknown, OnFoot, Transition };
int last_vehicle_predicate=-2,last_vehicle_handle=-2,last_vehicle_entering=-2;
VehicleState vehicle_state(uint64_t lo,uint64_t hi) {
    // Independent predicates for build 1.0.2.1. The original extended
    // predicate covers entry/exit; the second returns a 128-bit vehicle handle.
    vise_native_ctx_v1 call{};
    int predicate=-1,handle=-1,entering=-1;
    if (invoke_hash(0xE2DA35F466854298ULL,{lo,hi,1,1,1},call) && call.return_count>=1)
        predicate=static_cast<uint8_t>(call.returns[0])?1:0;
    if (invoke_hash(0xE5D157829F6B52FEULL,{lo,hi,1},call) && call.return_count>=2)
        handle=(call.returns[0] || call.returns[1])?1:0;
    // Optional direct entry probe, h->b. The existing predicates remain fallbacks.
    uint64_t entry{};
    if (scalar("PED::IS_PED_GETTING_INTO_A_VEHICLE",{lo,hi},entry))
        entering=static_cast<uint8_t>(entry)?1:0;
    if (predicate!=last_vehicle_predicate || handle!=last_vehicle_handle || entering!=last_vehicle_entering) {
        log(("[CarryAll] Vehicle probe: predicate="+std::to_string(predicate)+
            " vehicleHandle="+std::to_string(handle)+" entering="+std::to_string(entering)+" (-1 unavailable)").c_str());
        last_vehicle_predicate=predicate;last_vehicle_handle=handle;last_vehicle_entering=entering;
    }
    if (predicate==1 || handle==1 || entering==1) return VehicleState::Transition;
    if (predicate==0 || handle==0) return VehicleState::OnFoot;
    return VehicleState::Unknown;
}
void hide_prepared_weapon() {
    if (hidden.active) { log("[CarryAll] Visibility override already active"); return; }
    if (!prepared.ready || scan.phase!=Phase::Idle) {
        log(("[CarryAll] Manual mode: first take a complete snapshot with "+settings.snapshot.label).c_str());
        return;
    }
    uint64_t lo{},hi{};
    uint32_t inventory{};
    Guid bag{};
    Record weapon{};
    if (!get_player_inventory(lo,hi,inventory) ||
        inventory!=prepared.inventory ||
        !carried_bag(inventory,prepared.bag_parent,bag) ||
        !same_guid(bag,prepared.bag) ||
        !read_item(inventory,prepared.weapon,weapon) ||
        !same_guid(guid_at(weapon,0),prepared.weapon)) {
        log("[CarryAll] Bag or original weapon no longer verified; rescan"); return;
    }
    if (!verify_not_in_hands(lo,hi,prepared.weapon)) {
        log("[CarryAll] Holster target first, or attach-point read unavailable"); return;
    }
    uint32_t match=0, count=0;
    for (uint32_t ap=2;ap<=20;++ap) {
        Guid g{};
        auto r=weapon_at(lo,hi,ap,g);
        if (r==Probe::Unavailable) {
            log("[CarryAll] Attach-point probe unavailable; no change made"); return;
        }
        if (r==Probe::Found && same_guid(g,prepared.weapon)) {
            match=ap; ++count;
        }
    }
    char msg[160]{};
    std::snprintf(msg,sizeof(msg),
        "[CarryAll] Attach-point target matches=%u point=%u",count,match);
    log(msg);
    if (count!=1 || (match!=BACK_LONG_GUN &&
        !(settings.long_guns_per_bag>1 && match==OFF_HAND_LONG_GUN))) {
        log("[CarryAll] Target is not uniquely on verified back point 9; no visibility change made"); return;
    }
    if (!set_visible(lo,hi,match,false)) {
        log("[CarryAll] Visibility native failed"); return;
    }
    hidden={true,lo,hi,inventory,match,prepared.weapon,prepared.bag_parent,bag,true};
    last_check=std::chrono::steady_clock::now();
    last_vehicle_predicate=last_vehicle_handle=last_vehicle_entering=-2;
    log(("[CarryAll] Visibility hide requested; bag="+guid_text(bag)+
         " | toggle retrieves; "+settings.restore.label+" is emergency restore").c_str());
}
// Reacquiring an override requires the exact original item and unique
// verified attachment, just like the initial stow. Existing valid overrides
// can be maintained without a full body-point scan on every tick.
bool unique_original_attachment(uint64_t lo,uint64_t hi,uint32_t inventory,
                                uint32_t point,const Guid& weapon) {
    Record record{};
    if (!read_item(inventory,weapon,record) || !same_guid(guid_at(record,0),weapon))
        return false;
    for (uint32_t ap=2;ap<=20;++ap) {
        if (ap==point) continue;
        Guid g{};
        const auto r=weapon_at(lo,hi,ap,g);
        if (r==Probe::Unavailable || (r==Probe::Found && same_guid(g,weapon))) return false;
    }
    return true;
}
bool maintain_verified_override(uint64_t lo,uint64_t hi,uint32_t inventory) {
    if (!hidden.override_applied &&
        !unique_original_attachment(lo,hi,inventory,hidden.point,hidden.weapon)) return false;
    if (!set_visible(lo,hi,hidden.point,false)) {
        restore_visibility();return false;
    }
    hidden.override_applied=true;
    return true;
}
// With two long guns, drawing or holstering one can move the other between the back and
// the off hand. Follow the same gun, by its GUID, to its new place.
void follow_first_gun(uint64_t lo,uint64_t hi) {
    Guid g{};
    if (weapon_at(lo,hi,hidden.point,g)==Probe::Found && same_guid(g,hidden.weapon)) return;
    const auto point=long_gun_point(lo,hi,hidden.weapon);
    if (!point) return; // the normal checks decide
    const bool applied=hidden.override_applied;
    if (!clear_visibility_override()) return;
    log(("[CarryAll] First long gun moved from point "+std::to_string(hidden.point)+" to "+std::to_string(point)).c_str());
    hidden.point=point;
    if (!applied) return;
    if (set_visible(lo,hi,point,false)) hidden.override_applied=true;
    else restore_visibility();
}
// The first gun was drawn while a second one is stowed: the second becomes the first.
bool promote_second() {
    if (!second.active || second.release || !clear_visibility_override()) return false;
    hidden.weapon=second.weapon;
    hidden.point=second.point;
    hidden.override_applied=second.override_applied;
    second={};
    log("[CarryAll] First long gun drawn; the other one stays stowed");
    return true;
}
size_t bag_limit(); // bag_store.h
void maintain_second() {
    if (!second.active) return;
    // The menu can set LongGunsPerBag to 1 while two are stowed: show the second one again.
    if (second.release || bag_limit()<2 || !hidden.active || hidden.cancel_requested) {release_second();return;}
    if (second.checked==last_check) return; // same rhythm as maintain_visibility
    second.checked=last_check;
    const auto hands=hands_state(second.lo,second.hi,second.weapon);
    if (hands==Hands::TargetHeld) {
        log("[CarryAll] Second long gun drawn");
        release_second();return;
    }
    // The first gun is shown because the bag is not confirmed right now, so show this too.
    if (!hidden.override_applied) {show_second();return;}
    Guid g{};
    uint32_t point=0;
    if (hands==Hands::Clear)
        point=weapon_at(second.lo,second.hi,second.point,g)==Probe::Found && same_guid(g,second.weapon)?
            second.point:long_gun_point(second.lo,second.hi,second.weapon);
    if (point!=second.point) {
        if (!show_second()) return; // never leave a point hidden that another gun can use
        if (point) {
            log(("[CarryAll] Second long gun moved from point "+std::to_string(second.point)+
                " to "+std::to_string(point)).c_str());
            second.point=point;
        }
    }
    if (!point) {
        if (second.missing_since==Clock::time_point{}) second.missing_since=last_check;
        else if (!hidden.suspended && last_check-second.missing_since>=
                 std::chrono::milliseconds(settings.vehicle_resume_timeout_ms)) {
            log("[CarryAll] Second long gun is no longer carried; stow cleared");
            second={};
        }
        return;
    }
    second.missing_since={};
    if (set_visible(second.lo,second.hi,point,false)) second.override_applied=true;
    else release_second();
}
void hide_second(uint64_t lo,uint64_t hi,const Guid& weapon) {
    const auto point=long_gun_point(lo,hi,weapon);
    if (!hidden.active || !hidden.override_applied || second.active || !point) {
        log("[CarryAll] Second long gun not stowed: first stow or gun position changed");return;
    }
    if (!set_visible(lo,hi,point,false)) {log("[CarryAll] Visibility native failed");return;}
    second={true,true,false,lo,hi,point,weapon,{},{}};
    log(("[CarryAll] Second long gun hidden at point "+std::to_string(point)+"; first at point "+
        std::to_string(hidden.point)).c_str());
}
void maintain_visibility() {
    if (!hidden.active) return;
    const auto now=std::chrono::steady_clock::now();
    // Look for entry BEFORE suspension; previous 250ms polling could miss
    // the start of the animation. Only poll this fast while a stow is active.
    const int check_ms=(hidden.suspended || settings.resume_after_vehicle)?50:settings.visibility_check_ms;
    if (now-last_check<std::chrono::milliseconds(check_ms)) return;
    last_check=now;
    if (hidden.cancel_requested) {restore_visibility();return;}
    uint64_t lo{},hi{};
    uint32_t id{};
    if (!get_player_inventory(lo,hi,id) || lo!=hidden.lo || hi!=hidden.hi || id!=hidden.inventory) {
        log("[CarryAll] Character/inventory changed; clearing stow");
        restore_visibility();return;
    }
    Guid bag{},point{};
    BagObservation observed{};
    const auto status=carrier_status(id,hidden.parent,bag,&observed);
    const bool bag_ok=status==BagStatus::Present;
    const auto hands=hands_state(lo,hi,hidden.weapon);
    const auto vehicle=settings.resume_after_vehicle?vehicle_state(lo,hi):VehicleState::OnFoot;
    if (static_cast<int>(status)!=hidden.last_bag_status) {
        hidden.last_bag_status=static_cast<int>(status);
        // v0.3.2 live logs: child changed immediately before entering a
        // vehicle; parent empty when the bag was actually removed.
        hidden.child_gap_until=status==BagStatus::ChildChanged?
            now+std::chrono::milliseconds(750):Clock::time_point{};
        hidden.child_gap_extended=false;
        log(("[CarryAll] Bag state: "+std::string(bag_status_text(status))+
             (bag_ok?" guid="+guid_text(bag):"")+
             (!zero_guid(observed.hand)?" hand="+guid_text(observed.hand):"")+
             " parent="+guid_text(hidden.parent)).c_str());
    }
    if (status==BagStatus::WrongOwner) {
        log("[CarryAll] Bag belongs to other character; clearing stow");
        restore_visibility();return;
    }
    if (hands==Hands::TargetHeld) {
        if (promote_second()) return;
        log("[CarryAll] Weapon drawn; clearing stow");
        restore_visibility();return;
    }
    // v0.3.5 live logs: entering a vehicle moves the worn bag to the hand slot.
    // That is not a removal while the ORIGINAL bag is the only one carried and
    // a vehicle transition is confirmed (or its bounded exit wait is running).
    const bool vehicle_carry=settings.resume_after_vehicle &&
        ((status==BagStatus::BackMissing && same_guid(observed.hand,hidden.bag)) ||
         // The game also takes the pack off for the ride and shows it after exit.
         (status==BagStatus::ParachuteHidden && (hidden.vehicle_seen || vehicle==VehicleState::Transition))) &&
        (vehicle==VehicleState::Transition || (hidden.suspended && hidden.vehicle_seen));
    if (!vehicle_carry && (status==BagStatus::BackMissing ||
        (!zero_guid(observed.hand) && same_guid(observed.hand,hidden.bag)))) {
        log("[CarryAll] Original bag left back slot; clearing stow");
        restore_visibility();return;
    }
    if (!zero_guid(bag) && !same_guid(bag,hidden.bag)) {
        log(("[CarryAll] Bag GUID changed: "+guid_text(hidden.bag)+" -> "+guid_text(bag)+
             "; clearing stow").c_str());
        restore_visibility();return;
    }
    if (settings.long_guns_per_bag>1 && hands==Hands::Clear) {
        follow_first_gun(lo,hi);
        if (!hidden.active) return;
    }
    const auto point_status=weapon_at(lo,hi,hidden.point,point);
    const bool matches=point_status==Probe::Found && same_guid(point,hidden.weapon);
    const bool safe_point=matches && hands==Hands::Clear;
    // The engine may reset rendering during entry even though the same original
    // GUID is still attached. A short, bounded continuation of an existing stow
    // is allowed only for the observed ChildChanged state, not an empty parent,
    // failed read, replacement bag, or missing/ambiguous weapon attachment.
    // Once entry is confirmed, extend the window ONCE to cover the animation.
    if (settings.resume_after_vehicle && vehicle==VehicleState::Transition &&
        status==BagStatus::ChildChanged && safe_point && hidden.override_applied &&
        !hidden.child_gap_extended && now<hidden.child_gap_until) {
        hidden.child_gap_extended=true;
        hidden.child_gap_until=(std::max)(hidden.child_gap_until,
            now+std::chrono::milliseconds(settings.vehicle_resume_timeout_ms));
        log("[CarryAll] Vehicle entry confirmed; extending bounded child transition");
    }
    const bool child_gap=settings.resume_after_vehicle && status==BagStatus::ChildChanged &&
        safe_point && hidden.override_applied && now<hidden.child_gap_until;
    // Reapply, rather than merely remembering the previous override, while the
    // original GUID is still the unique verified attachment. Never acquire a
    // fresh override for an unverified bag or hide a different weapon.
    const auto maintain_child_gap=[&]() {
        if (!child_gap || !unique_original_attachment(lo,hi,id,hidden.point,hidden.weapon)) {
            clear_visibility_override();return;
        }
        if (!set_visible(lo,hi,hidden.point,false)) restore_visibility();
    };

    if (vehicle==VehicleState::Transition) {
        if (!hidden.vehicle_seen) {
            log("[CarryAll] Vehicle transition; preserving stow intent");
            hidden.vehicle_seen=true;
        }
        hidden.suspended=true;
        hidden.resume_deadline={}; // no timeout during a confirmed drive
        if ((bag_ok || vehicle_carry) && safe_point) {
            if (!maintain_verified_override(lo,hi,id) && hidden.active)
                clear_visibility_override();
        } else {
            maintain_child_gap();
        }
        return;
    }
    if (!hidden.suspended && settings.resume_after_vehicle &&
        (!bag_ok || point_status!=Probe::Found)) {
        hidden.suspended=true;
        hidden.resume_deadline=now+std::chrono::milliseconds(settings.vehicle_resume_timeout_ms);
        log(child_gap?"[CarryAll] Bag child transitioning; retaining original visibility override briefly":
            bag_ok?"[CarryAll] Attachment temporarily unavailable; waiting for original weapon":
                   "[CarryAll] Bag temporarily unavailable; restoring visibility while checking vehicle/bag state");
        maintain_child_gap();
        return;
    }
    if (hidden.suspended) {
        if (hidden.resume_deadline==Clock::time_point{}) {
            hidden.resume_deadline=now+std::chrono::milliseconds(settings.vehicle_resume_timeout_ms);
            log("[CarryAll] Vehicle exit detected; waiting to resume stow");
        }
        if (now>=hidden.resume_deadline) {
            log("[CarryAll] Bag/attachment recovery timed out; clearing stow");
            restore_visibility();return;
        }
        // Do not briefly restore a verified, still-holstered weapon just before
        // re-hiding it. Keep stow intent but release any uncertain override.
        if (vehicle_carry && safe_point && hidden.override_applied) {
            // Just exited: the bag returns to the back within a few seconds.
            // Keep only the existing override, until resume_deadline at most.
            maintain_verified_override(lo,hi,id);
            return;
        }
        if (!bag_ok || !safe_point || (hidden.vehicle_seen && vehicle!=VehicleState::OnFoot)) {
            maintain_child_gap();
            return;
        }
        if (!unique_original_attachment(lo,hi,id,hidden.point,hidden.weapon)) {
            clear_visibility_override();return;
        }
        if (!set_visible(lo,hi,hidden.point,false)) {
            restore_visibility();return;
        }
        hidden.override_applied=true;
        hidden.suspended=false;
        hidden.vehicle_seen=false;
        hidden.resume_deadline={};
        hidden.child_gap_until={};
        hidden.child_gap_extended=false;
        log("[CarryAll] Stow resumed; original bag and weapon verified");
        return;
    }
    if (!bag_ok || hands!=Hands::Clear || !matches) {
        log("[CarryAll] Bag/weapon state changed; clearing stow");
        restore_visibility();return;
    }
    if (!set_visible(lo,hi,hidden.point,false)) restore_visibility();
}

struct DrawCheck {
    bool active{};
    uint64_t lo{},hi{};
    uint32_t inventory{};
    Guid weapon{};
    Clock::time_point deadline{},next{};
};
DrawCheck draw_check;
// The last weapon put on the back without a bag. It stays visible and is never
// hidden; this only remembers which weapon the next press should draw.
struct Slung {
    bool active{};
    uint64_t lo{},hi{};
    uint32_t inventory{};
    Guid weapon{};
};
Slung slung;
void advance_draw() {
    if (!draw_check.active) return;
    const auto now=Clock::now();
    if (now<draw_check.next) return;
    draw_check.next=now+std::chrono::milliseconds(150);
    uint64_t lo{},hi{};uint32_t id{};
    if (!get_player_inventory(lo,hi,id) || lo!=draw_check.lo ||
        hi!=draw_check.hi || id!=draw_check.inventory) {
        draw_check={};log("[CarryAll] Draw check cancelled: character changed");return;
    }
    if (hands_state(lo,hi,draw_check.weapon)==Hands::TargetHeld) {
        draw_check={};log("[CarryAll] Retrieval verified: original weapon drawn");return;
    }
    if (now>=draw_check.deadline) {
        draw_check={};log("[CarryAll] Draw not confirmed; weapon visible, use weapon wheel");
    }
}
void request_draw(uint64_t lo,uint64_t hi,uint32_t id,Guid weapon) {
    // Community-documented native 0xC2A86DC7ED046A01, eight slots.
    // Non-forced selection requests the engine's normal unsling/draw behavior.
    // The BOOL's effect on this GUID variant still needs a live animation test.
    // Use the original GUID, not a weapon hash or newly granted item.
    vise_native_ctx_v1 call{};
    if (!invoke_hash(0xC2A86DC7ED046A01ULL,
        {lo,hi,ptr(weapon.bytes.data()),settings.retrieve_animation==0?1ULL:0ULL,0,0,0,4},call)) {
        log("[CarryAll] Draw request unavailable; weapon visible, use weapon wheel");return;
    }
    const auto now=Clock::now();
    draw_check={true,lo,hi,id,weapon,
        now+std::chrono::milliseconds(settings.holster_timeout_ms),now};
    log(settings.retrieve_animation==1?
        "[CarryAll] Animated draw requested for original weapon GUID":
        "[CarryAll] Instant draw requested for original weapon GUID");
}
#include "bag_limits.h"
#include "bag_store.h"
void retrieve_weapon() {
    // Never equip if a restore is still pending or the original weapon/bag
    // cannot be proven. A second press while stowed releases the intent.
    const auto original=hidden;
    uint64_t lo{},hi{};uint32_t id{};
    Guid bag{},point{};
    Record record{};
    const bool can_draw=settings.retrieve_mode==0 && !original.cancel_requested &&
        get_player_inventory(lo,hi,id) && lo==original.lo && hi==original.hi &&
        id==original.inventory && carried_bag(id,original.parent,bag) &&
        same_guid(bag,original.bag) &&
        read_item(id,original.weapon,record) && same_guid(guid_at(record,0),original.weapon) &&
        weapon_at(lo,hi,original.point,point)==Probe::Found && same_guid(point,original.weapon) &&
        hands_state(lo,hi,original.weapon)==Hands::Clear;
    // Clear state BEFORE asking the game to draw, so it cannot re-hide.
    if (!restore_visibility()) return;
    if (settings.retrieve_mode==1) {
        log("[CarryAll] Back mode: restored visibility without auto-draw");return;
    }
    if (!can_draw) {
        log("[CarryAll] Automatic draw refused: original bag/weapon not verified; use weapon wheel");return;
    }
    request_draw(lo,hi,id,original.weapon);
}

// Quick search follows only the controlled character's verified depth-1
// branch, then its depth-2 bag container. Partner bags are not counted.
enum class QuickPhase { Idle, Ascend, Enumerate, WaitHolster };
struct Quick {
    QuickPhase phase=QuickPhase::Idle;
    uint64_t lo{}, hi{};
    uint32_t inventory{}, ascents{}, probes{}, matches{}, owner_branches{}, parachutes{};
    Guid target{}, parent{}, bag{}, parachute{};
    Record root{};
    std::unordered_set<std::string> seen, ancestors;
    std::deque<Pending> queue;
    std::chrono::steady_clock::time_point next{}, deadline{}, stable_since{}, started{};
    bool finding_container{}; // dynamic drawing: only locate the bag container
    bool second{};            // a first long gun is already stowed in this bag
};
Quick quick;
Clock::time_point toggle_released{}; // when the stow button was last let go
constexpr uint32_t MAX_QUICK_PROBES=1024;
constexpr uint32_t PROVEN_BACK_POINT=9;

void stop_quick(const char* reason) {
    quick={};
    if (reason) log(reason);
}
bool quick_same_player() {
    uint64_t lo{},hi{};
    uint32_t inventory{};
    return get_player_inventory(lo,hi,inventory) &&
        lo==quick.lo && hi==quick.hi && inventory==quick.inventory;
}
bool target_held(uint64_t lo,uint64_t hi,const Guid& target) {
    bool match=false;
    for (uint32_t ap=0;ap<2;++ap) {
        Guid g{};
        auto result=weapon_at(lo,hi,ap,g);
        if (result==Probe::Unavailable) return false;
        if (result==Probe::Found && same_guid(g,target)) match=true;
    }
    return match;
}
void start_quick(bool as_second=false) {
    if (hidden.active && !as_second) { log(("[CarryAll] Already stowed; draw normally or use "+settings.restore.label).c_str()); return; }
    if (quick.phase!=QuickPhase::Idle || scan.phase!=Phase::Idle) {
        log("[CarryAll] Another operation is running"); return;
    }
    if (!bag_store::room()) {log("[CarryAll] Stow refused: the bag has no room for another long gun");return;}
    uint64_t lo{},hi{};
    uint32_t id{};
    Guid target{};
    Record item{};
    if (!get_player_inventory(lo,hi,id)) {
        log("[CarryAll] Stow refused: player inventory unavailable"); return;
    }
    if (!get_weapon_guid(lo,hi,target)) {
        log("[CarryAll] Stow refused: held weapon GUID unavailable; equip the longarm in your hands first"); return;
    }
    if (!read_item(id,target,item) || !same_guid(guid_at(item,0),target)) {
        log("[CarryAll] Stow refused: held weapon inventory record unavailable or inconsistent"); return;
    }
    if (!target_held(lo,hi,target)) {
        log("[CarryAll] Stow refused: target not in hands or attachment probe unavailable"); return;
    }
    if (!character_branch_slot(id)) {
        log(("[CarryAll] Stow refused: unsupported character inventory 0x"+hex32(id)).c_str());return;
    }
    prepared={};
    quick={};
    slung={};
    last_pack_flag=last_pack_prop=-1; // log the probe for every stow request
    quick.phase=QuickPhase::Ascend;
    quick.started=Clock::now();
    quick.second=as_second;
    quick.inventory=id; quick.lo=lo; quick.hi=hi;
    quick.target=target; quick.root=item;
    quick.ancestors.insert(guid_text(target));
    log(("[CarryAll] Stow requested; inventory=0x"+hex32(id)+
         " owner slot=0x"+hex32(character_branch_slot(id))).c_str());
}
// A real weapon in the hands. Fists may also report an item, so exclude them.
bool weapon_in_hands(uint64_t lo,uint64_t hi,uint32_t id) {
    Guid held{};
    Record item{};
    uint64_t unarmed{};
    return get_weapon_guid(lo,hi,held) && target_held(lo,hi,held) &&
        read_item(id,held,item) && same_guid(guid_at(item,0),held) &&
        scalar("WEAPON::_GET_DEFAULT_UNARMED_WEAPON_HASH",{lo,hi},unarmed) &&
        u32(item.bytes.data()+0x10)!=static_cast<uint32_t>(unarmed);
}
// Second press after a sling: draw the same weapon if it is still on this
// character's body. Returns false when a normal stow or sling should run.
bool draw_slung_weapon() {
    if (!slung.active) return false;
    const auto original=slung;
    uint64_t lo{},hi{};uint32_t id{};
    if (!get_player_inventory(lo,hi,id) || lo!=original.lo || hi!=original.hi ||
        id!=original.inventory || weapon_in_hands(lo,hi,id)) {
        slung={};return false;
    }
    if (vehicle_state(lo,hi)!=VehicleState::OnFoot) {
        log("[CarryAll] Slung weapon not drawn: not on foot");return true; // keep it for later
    }
    slung={};
    Record record{};
    uint32_t matches=0,point=0;
    for (uint32_t ap=2;ap<=20;++ap) {
        Guid g{};
        const auto result=weapon_at(lo,hi,ap,g);
        if (result==Probe::Unavailable) {matches=0;break;}
        if (result==Probe::Found && same_guid(g,original.weapon)) {++matches;point=ap;}
    }
    if (matches!=1 || hands_state(lo,hi,original.weapon)!=Hands::Clear ||
        !read_item(id,original.weapon,record) || !same_guid(guid_at(record,0),original.weapon)) {
        log("[CarryAll] Slung weapon no longer verified on the body");return false;
    }
    log(("[CarryAll] Slung weapon found at point "+std::to_string(point)).c_str());
    request_draw(lo,hi,id,original.weapon);
    return true;
}
// The bag container found by the last search. Its GUID lasts for the session;
// bag_status() verifies the record and its owner again on every use.
struct BagContainer { uint32_t inventory{}; Guid guid{}; };
BagContainer bag_container;

// Height of the head above the feet in metres, or a negative number if unknown.
// Read-only. The bone names and call formats come from VISE's body_rig.luau.
float bone_height(uint64_t lo,uint64_t hi,uint32_t bone_hash,bool& ok) {
    uint64_t index{};
    vise_native_ctx_v1 position{};
    if (!scalar("ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME",{lo,hi,bone_hash},index) ||
        static_cast<int32_t>(index)<0 ||
        !invoke("ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE",{lo,hi,static_cast<uint32_t>(index)},position) ||
        position.return_count<2) {ok=false;return 0;}
    // A vector uses two cells: x and y share the first, z is the low half of the second.
    const auto bits=static_cast<uint32_t>(position.returns[1]);
    float z{};
    std::memcpy(&z,&bits,sizeof(z));
    return z;
}
float body_height(uint64_t lo,uint64_t hi) {
    static bool traced=false;
    if (!traced) {traced=true;log("[CarryAll] Crouch check: first call to the bone position natives");}
    bool ok=true;
    const float head=bone_height(lo,hi,0x34C53E77u,ok); // SKEL_Head
    const float left=bone_height(lo,hi,0x3EC3BB37u,ok); // SKEL_L_Foot
    const float right=bone_height(lo,hi,0xAFCE3373u,ok); // SKEL_R_Foot
    // Averaging the feet keeps a raised foot or a step from changing the result much.
    const float height=head-(left+right)/2;
    return ok && height>0 && height<3?height:-1.0f;
}
// Measured live, crouched / standing: Jason 0.92 to 0.95 / 1.58 to 1.59 m, Lucia
// 0.79 to 0.85 / 1.38 m. The limit is about halfway between Jason crouched and Lucia
// standing. No working crouch flag is known (IS_PED_DUCKING is reported to return 0).
constexpr float CROUCH_HEIGHT=1.15f;

// Weapon attach points from VISE's published table: 9 = back long gun,
// 10 = second long gun (off hand), 2 = primary pistol, 3 = secondary pistol.
constexpr uint32_t BACK_FIRST[]{10,PROVEN_BACK_POINT,2,3};
constexpr uint32_t PISTOL_FIRST[]{10,2,PROVEN_BACK_POINT,3};
bool draw_from_body(bool searched) {
    if (!settings.dynamic_drawing) return false;
    uint64_t lo{},hi{};uint32_t id{};
    Guid held{};
    if (!get_player_inventory(lo,hi,id) || get_weapon_guid(lo,hi,held)) return false;
    if (vehicle_state(lo,hi)!=VehicleState::OnFoot) return false;
    // Look once at every point, so that the choice and the log always agree.
    std::map<uint32_t,Guid> carried;
    std::string seen;
    Record item{},branch_item{};
    for (uint32_t point=2;point<=17;++point) {
        Guid weapon{};
        if (weapon_at(lo,hi,point,weapon)!=Probe::Found ||
            !read_item(id,weapon,item) || !same_guid(guid_at(item,0),weapon)) continue;
        carried[point]=weapon;
        branch_item=item;
        seen+=" "+std::to_string(point)+"="+hex32(u32(item.bytes.data()+0x10));
    }
    if (carried.empty()) return false;
    // A duffel in the off hand is a child of the bag container in the hand slot.
    const bool known=bag_container.inventory==id && !zero_guid(bag_container.guid);
    BagObservation bags{};
    Guid back{};
    if (known) {
        const auto status=bag_status(id,bag_container.guid,back,&bags);
        if (status==BagStatus::ParentReadFailed || status==BagStatus::ParentChanged) bag_container={};
    } else if (!searched && scan.phase==Phase::Idle) {
        // First use for this character: find the container over the next ticks.
        quick={};
        quick.finding_container=true;
        quick.phase=QuickPhase::Ascend;
        quick.started=Clock::now();
        quick.inventory=id;quick.lo=lo;quick.hi=hi;
        quick.root=branch_item;
        quick.ancestors.insert(guid_text(guid_at(branch_item,0)));
        return true;
    }
    const bool duffel_in_hand=!zero_guid(bags.hand);
    const float height=body_height(lo,hi);
    const bool crouched=height>0 && height<CROUCH_HEIGHT; // unknown counts as standing
    log(("[CarryAll] Dynamic drawing; height="+std::to_string(height)+" crouched="+std::to_string(crouched)+
        " duffelInHand="+std::to_string(duffel_in_hand)+" carried (point=type):"+seen).c_str());
    for (const uint32_t point:crouched || duffel_in_hand?PISTOL_FIRST:BACK_FIRST) {
        const auto match=carried.find(point);
        if (match==carried.end()) continue;
        log(("[CarryAll] Dynamic drawing: drawing weapon at point "+std::to_string(point)).c_str());
        slung={};
        request_draw(lo,hi,id,match->second);
        return true;
    }
    return false;
}
namespace trunk_duffel { bool button(); } // trunk_duffel.h, included below
// Is another long gun in the hands, with room for it next to the first?
bool can_stow_second() {
    uint64_t lo{},hi{};uint32_t id{};
    Guid held{};
    return settings.long_guns_per_bag>1 && hidden.active && hidden.override_applied &&
        !hidden.cancel_requested && !hidden.suspended && !second.active && bag_store::room() &&
        get_player_inventory(lo,hi,id) && lo==hidden.lo && hi==hidden.hi && id==hidden.inventory &&
        get_weapon_guid(lo,hi,held) && !same_guid(held,hidden.weapon) &&
        target_held(lo,hi,held) && is_long_gun(id,held);
}
// A long gun in the hands that is not stowed already.
bool holding_long_gun() {
    uint64_t lo{},hi{};uint32_t id{};
    Guid held{};
    return get_player_inventory(lo,hi,id) && get_weapon_guid(lo,hi,held) && target_held(lo,hi,held) &&
        !(hidden.active && same_guid(held,hidden.weapon)) && !(second.active && same_guid(held,second.weapon)) &&
        is_long_gun(id,held);
}
// Last in, first out. The first gun stays stowed.
void retrieve_second() {
    const auto original=second;
    if (!release_second()) return;
    if (settings.retrieve_mode==1) return;
    uint64_t lo{},hi{};uint32_t id{};
    Guid bag{};
    if (!get_player_inventory(lo,hi,id) || lo!=hidden.lo || hi!=hidden.hi || id!=hidden.inventory ||
        !carried_bag(id,hidden.parent,bag) || !same_guid(bag,hidden.bag) ||
        !long_gun_point(lo,hi,original.weapon)) {
        log("[CarryAll] Automatic draw refused: bag or second long gun not verified; use weapon wheel");return;
    }
    request_draw(lo,hi,id,original.weapon);
}
void toggle_stow() {
    // A stow takes one to two seconds and shows nothing at first, so players press again
    // (issue 12). That used to cancel it. It always ends by itself: the search is limited
    // and the holster has a timeout. The emergency restore key still stops it.
    if (quick.phase!=QuickPhase::Idle) {
        const auto ms=[](Clock::duration d){
            return std::to_string(std::chrono::duration_cast<std::chrono::milliseconds>(d).count())+" ms";
        };
        const auto now=Clock::now();
        // Released for only a few ms would mean a flickering button, not a finger.
        log(("[CarryAll] Press ignored: still "+std::string(quick.finding_container?"drawing":"stowing")+
            ", started "+ms(now-quick.started)+" ago; button was released for "+ms(now-toggle_released)).c_str());
        return;
    }
    if (bag_store::busy()) {log("[CarryAll] Press ignored: a gun is still going into or out of the bag");return;}
    // A long gun in the hands always goes in. It never makes another one come out, also when full.
    const bool adding=bag_store::stowed()!=0 && holding_long_gun();
    if (adding && !bag_store::room()) {log("[CarryAll] Not stowed: the bag is full");return;}
    if (hidden.active) {
        if (settings.long_guns_per_bag>1 && draw_check.active) {
            advance_draw();
            if (draw_check.active) {log("[CarryAll] Draw confirmation pending");return;}
        }
        if (can_stow_second()) {start_quick(true);return;}
        if (adding) {log("[CarryAll] Not stowed: the gun in the bag is not ready for another one");return;}
        if (bag_store::retrieve()) return;
        if (second.active) {retrieve_second();return;}
        retrieve_weapon();return;
    }
    if (draw_check.active) {
        advance_draw();
        if (draw_check.active) {log("[CarryAll] Draw confirmation pending");return;}
    }
    if (bag_store::any()) {
        if (adding) start_quick();
        else bag_store::retrieve(); // moves nothing when there is no free place on the body
        return;
    }
    if (trunk_duffel::button()) return; // only with EmptyDuffel=Button, behind the car
    if (draw_from_body(false) || draw_slung_weapon()) return;
    start_quick();
}
bool queue_shallow(const Record& record,uint32_t depth) {
    const Guid guid=guid_at(record,0);
    if (zero_guid(guid)) return false;
    const auto key=guid_text(guid);
    if (!quick.seen.insert(key).second) return true;
    const auto count=u32(record.bytes.data()+0x38);
    const auto hash=u32(record.bytes.data()+0x10), slot=u32(record.bytes.data()+0x24);
    if (depth==0 && (hash!=INVENTORY_ROOT_HASH || slot!=INVENTORY_ROOT_SLOT)) {
        log(("[CarryAll] Unexpected root: "+describe_record(record)).c_str());
        return false;
    }
    if (depth==1) {
        if (hash!=CHARACTER_BRANCH_HASH || slot!=character_branch_slot(quick.inventory))
            return true; // never enumerate the other character's children
        log(("[CarryAll] Controlled branch: "+describe_record(record)).c_str());
        if (++quick.owner_branches!=1) {
            log("[CarryAll] Stow refused: duplicate controlled-character branches");
            return false;
        }
    }
    if (depth==2) {
        if (hash==BAG_PARENT_HASH || slot==BAG_PARENT_SLOT)
            log(("[CarryAll] Bag container observed: "+describe_record(record)).c_str());
        if (hash==BAG_PARENT_HASH && slot==BAG_PARENT_SLOT) {
            if (!zero_guid(quick.parent) || count>MAX_CARRIED_BAGS) {
                log("[CarryAll] Stow refused: duplicate bag container or more than two carried records");
                return false;
            }
            quick.parent=guid;
            quick.matches=count; // initial count only; live slot validation follows
        }
        if (settings.parachute_backpack && is_parachute(record) &&
            parachute_shown(quick.inventory,record)) {
            ++quick.parachutes;
            quick.parachute=guid;
        }
        return true;
    }
    if (count>MAX_QUICK_PROBES) return false;
    if (count) quick.queue.push_back(Pending{guid,depth,0,count});
    return true;
}
void request_holster() {
    if (!zero_guid(quick.parent)) bag_container={quick.inventory,quick.parent};
    if (quick.finding_container) {quick={};return;} // draw_from_body continues
    Guid current{}, bag{};
    // Same fail-closed checks as v0.3.3; report the exact first refusal.
    if (quick.owner_branches!=1) {
        stop_quick("[CarryAll] Stow refused: controlled-character branch not found"); return;
    }
    // The duffel is checked first; a visible parachute is only the fallback.
    const bool parachute=quick.parachutes==1;
    // The completed search found no bag at all: sling instead of refusing. A bag
    // that exists but fails validation is still refused below.
    const bool sling=settings.sling_without_bag && !quick.second && !bag_store::any() && !parachute && !quick.matches && !quick.parachutes;
    if (!sling && zero_guid(quick.parent) && !parachute) {
        stop_quick("[CarryAll] Stow refused: expected bag container not found"); return;
    }
    if (!sling && !quick.matches && !parachute) {
        stop_quick(settings.parachute_backpack?
            "[CarryAll] Stow refused: controlled-character bag container empty and no visible parachute":
            "[CarryAll] Stow refused: controlled-character bag container empty"); return;
    }
    if (!quick_same_player()) {
        stop_quick("[CarryAll] Stow refused: player/inventory changed or unavailable"); return;
    }
    if (!get_weapon_guid(quick.lo,quick.hi,current)) {
        stop_quick("[CarryAll] Stow refused: held weapon GUID unavailable"); return;
    }
    if (!same_guid(current,quick.target)) {
        stop_quick("[CarryAll] Stow refused: held weapon GUID changed"); return;
    }
    if (!target_held(quick.lo,quick.hi,quick.target)) {
        stop_quick("[CarryAll] Stow refused: target not in hands or attachment probe unavailable"); return;
    }
    if (sling && vehicle_state(quick.lo,quick.hi)!=VehicleState::OnFoot) {
        stop_quick("[CarryAll] Sling refused: not on foot"); return;
    }
    BagObservation observed{};
    auto status=sling?BagStatus::Present:quick.matches?bag_status(quick.inventory,quick.parent,bag,&observed):BagStatus::Empty;
    if (observed.container_read)
        log(("[CarryAll] Verified-path container: "+describe_record(observed.container)).c_str());
    for (uint32_t i=0;i<observed.observed_count;++i)
        log(("[CarryAll] Bag child observed: "+describe_record(observed.children[i])).c_str());
    const bool use_parachute=status!=BagStatus::Present && parachute;
    if (use_parachute) {
        if (quick.matches) log(("[CarryAll] Duffel not usable: "+std::string(bag_status_text(status))+
            "; checking parachute").c_str());
        quick.parent=quick.parachute;
        status=parachute_status(quick.inventory,quick.parachute,bag);
    }
    if (status!=BagStatus::Present) {
        stop_quick(("[CarryAll] Stow refused: bag validation: "+std::string(bag_status_text(status))).c_str());
        return;
    }
    if (quick.second && (!hidden.active || !same_guid(quick.parent,hidden.parent) || !same_guid(bag,hidden.bag))) {
        stop_quick("[CarryAll] Stow refused: this is not the bag that holds the first long gun"); return;
    }
    if (!sling && !bag_store::same_bag(quick.parent,bag)) {
        stop_quick("[CarryAll] Stow refused: this is not the bag that holds the first long gun"); return;
    }
    uint64_t unarmed{};
    if (!scalar("WEAPON::_GET_DEFAULT_UNARMED_WEAPON_HASH",{quick.lo,quick.hi},unarmed) ||
        static_cast<uint32_t>(unarmed)==0) {
        stop_quick("[CarryAll] Unarmed weapon lookup failed; no change made"); return;
    }
    // Signature from the existing weapon example and public VI Emotes code.
    // This switches the current selection, never removes an inventory item.
    vise_native_ctx_v1 call{};
    // Non-forced selection requests the game's normal holster transition.
    // StowAnimation=0 retains the previously tested immediate selection.
    const uint64_t force=settings.stow_animation==0?1ULL:0ULL;
    if (!invoke("WEAPON::SET_CURRENT_PED_WEAPON",
        {quick.lo,quick.hi,static_cast<uint32_t>(unarmed),force,0,0,0,4},call)) {
        stop_quick("[CarryAll] Holster request failed"); return;
    }
    if (sling) {
        slung={true,quick.lo,quick.hi,quick.inventory,quick.target};
        stop_quick("[CarryAll] No bag or parachute; weapon slung visibly. Press again to draw it");
        return;
    }
    quick.bag=bag;
    quick.phase=QuickPhase::WaitHolster;
    auto now=std::chrono::steady_clock::now();
    quick.next=now;
    quick.deadline=now+std::chrono::milliseconds(settings.holster_timeout_ms);
    log((std::string(use_parachute?"[CarryAll] Visible parachute verified; ":
                                   "[CarryAll] Owned back duffel verified; ")+
        (settings.stow_animation==1?"animated":"instant")+" holster requested"+
        " parent="+guid_text(quick.parent)+" back="+guid_text(quick.bag)).c_str());
}
void advance_quick() {
    if (quick.phase==QuickPhase::Idle) return;
    if (quick.phase==QuickPhase::Ascend) {
        const Guid parent=guid_at(quick.root,0x14);
        if (zero_guid(parent)) {
            quick.phase=QuickPhase::Enumerate;
            if (!queue_shallow(quick.root,0))
                stop_quick("[CarryAll] Inventory root not suitable for quick stow");
            return;
        }
        if (quick.ascents++>=MAX_ASCENTS || !quick.ancestors.insert(guid_text(parent)).second) {
            stop_quick("[CarryAll] Inventory ancestry incomplete; no change made"); return;
        }
        Record next{};
        if (!read_item(quick.inventory,parent,next) || !same_guid(guid_at(next,0),parent)) {
            stop_quick("[CarryAll] Inventory parent lookup failed; no change made"); return;
        }
        quick.root=next;
        return;
    }
    if (quick.phase==QuickPhase::Enumerate) {
        uint32_t budget=PROBES_PER_TICK;
        while (budget && !quick.queue.empty()) {
            Pending& front=quick.queue.front();
            if (front.next>=front.count) { quick.queue.pop_front(); continue; }
            if (quick.probes>=MAX_QUICK_PROBES) {
                stop_quick("[CarryAll] Quick search limit reached; no change made"); return;
            }
            const auto parent=front.guid;
            const auto index=front.next++;
            const auto depth=front.depth+1;
            Record child{};
            --budget; ++quick.probes;
            if (!read_child(quick.inventory,parent,index,child)) {
                stop_quick(("[CarryAll] Stow refused: quick child read failed parent="+guid_text(parent)+
                    " index="+std::to_string(index)).c_str()); return;
            }
            if (!same_guid(guid_at(child,0x14),parent)) {
                log(("[CarryAll] Quick child parent mismatch: "+describe_record(child)).c_str());
                stop_quick("[CarryAll] Stow refused: inconsistent inventory ancestry"); return;
            }
            if (!queue_shallow(child,depth)) {
                stop_quick("[CarryAll] Quick search incomplete or ambiguous; no change made"); return;
            }
        }
        if (quick.queue.empty()) request_holster();
        return;
    }

    // Animations can take several ticks. Only write visibility when the exact
    // source GUID is uniquely associated with the verified point 9, not in hand.
    const auto now=std::chrono::steady_clock::now();
    if (now<quick.next) return;
    quick.next=now+std::chrono::milliseconds(150);
    if (now>=quick.deadline) {
        stop_quick("[CarryAll] Holster timed out or target did not reach verified point 9; weapon remains in inventory");
        return;
    }
    Guid bag{}, current{};
    if (!quick_same_player() ||
        !carried_bag(quick.inventory,quick.parent,bag) ||
        !same_guid(bag,quick.bag)) {
        stop_quick("[CarryAll] Bag or character changed during holster; no visibility change made"); return;
    }
    const bool in_place=settings.long_guns_per_bag>1?
        long_gun_point(quick.lo,quick.hi,quick.target)!=0:
        weapon_at(quick.lo,quick.hi,PROVEN_BACK_POINT,current)==Probe::Found &&
        same_guid(current,quick.target) && verify_not_in_hands(quick.lo,quick.hi,quick.target);
    if (!in_place) {
        quick.stable_since={};
        return;
    }
    if (settings.stow_animation==1) {
        // Allow the native sling motion to finish before concealing. Require
        // repeated verification rather than adding a blind fixed animation.
        if (quick.stable_since==Clock::time_point{}) {
            quick.stable_since=now;
            return;
        }
        if (now-quick.stable_since<std::chrono::milliseconds(250)) return;
    }

    if (bag_store::take(quick.lo,quick.hi,quick.inventory,quick.target,quick.parent,quick.bag)) {quick={};return;}
    log("[CarryAll] Not a gun you own, or it could not be checked: hiding it instead");
    if (quick.second) {
        const auto done=quick;
        quick={};
        hide_second(done.lo,done.hi,done.target);
        return;
    }
    prepared={quick.inventory,quick.target,quick.parent,true,quick.bag};
    char msg[128]{};
    std::snprintf(msg,sizeof(msg),"[CarryAll] Quick search complete; child reads=%u",quick.probes);
    log(msg);
    quick={};
    hide_prepared_weapon();
}

// Discovery signals are deliberately broader than gameplay eligibility.
// Use traversal ancestry, not a guessed bag location or an instance GUID.
// Include children of suspected containers and their descendants, even when
// their hashes and slots are unknown. This is a read-only research index.
bool write_bag_report(const char* status, uint32_t& count) {
    std::unordered_map<std::string,size_t> index;
    for (size_t i=0;i<scan.diagnostic_rows.size();++i)
        index.emplace(guid_text(guid_at(scan.diagnostic_rows[i].record,0)),i);
    const auto is_container=[](const Record& r) {
        return u32(r.bytes.data()+0x10)==BAG_PARENT_HASH ||
               u32(r.bytes.data()+0x24)==BAG_PARENT_SLOT;
    };
    const auto is_observed_storage=[](const Record& r) {
        const auto h=u32(r.bytes.data()+0x10);
        return u32(r.bytes.data()+0x24)==BAG_STORAGE_SLOT &&
            (h==STORAGE_CONTAINER_SMALL || h==STORAGE_CONTAINER_LARGE);
    };
    std::ofstream out(scan.bag_report,std::ios::out|std::ios::trunc);
    if (!out) return false;
    out<<"status,inventory,depth,guid,traversal_parent,record_parent,hash,slot,equipped,children,signals,branch_hint,ancestry,placement_hint\n";
    for (const auto& row:scan.diagnostic_rows) {
        const auto& r=row.record;
        const auto hash=u32(r.bytes.data()+0x10),slot=u32(r.bytes.data()+0x24);
        std::string signals;
        auto add_signal=[&](const char* signal) {
            if (!signals.empty()) signals+='|';
            signals+=signal;
        };
        if (bag_item_hash(hash)) add_signal("known_bag_hash");
        if (slot==BAG_SLOT) add_signal("known_bag_slot");
        if (slot==HAND_BAG_SLOT) add_signal("known_hand_slot");
        if (is_parachute(r)) add_signal(r.bytes[0x28]==1?"parachute_visible":"parachute_not_visible");
        if (is_observed_storage(r)) add_signal("observed_storage_container");
        if (hash==BAG_PARENT_HASH) add_signal("known_container_hash");
        if (slot==BAG_PARENT_SLOT) add_signal("known_container_slot");
        bool beneath_container=false, beneath_storage=false;
        std::string ancestry,branch_hint="other_or_unresolved";
        const DiagnosticRow* current=&row;
        for (uint32_t level=0;current && level<=MAX_DEPTH;++level) {
            const auto& rec=current->record;
            const auto h=u32(rec.bytes.data()+0x10), sl=u32(rec.bytes.data()+0x24);
            const std::string part=hex32(h)+":"+hex32(sl);
            ancestry=ancestry.empty()?part:part+"/"+ancestry;
            if (current!=&row && is_container(rec)) beneath_container=true;
            if (current!=&row && is_observed_storage(rec)) beneath_storage=true;
            if (current->depth==1 && h==CHARACTER_BRANCH_HASH) {
                if (sl==character_branch_slot(scan.inventory) && sl!=0) branch_hint="controlled_branch";
                else if (sl==LUCIA_BAG_BRANCH || sl==JASON_BAG_BRANCH) branch_hint="other_character_branch";
            }
            const auto it=index.find(current->parent);
            if (it==index.end()) break;
            current=&scan.diagnostic_rows[it->second];
        }
        if (beneath_container) add_signal("container_descendant");
        if (beneath_storage) add_signal("observed_storage_descendant");
        if (signals.empty()) continue;
        std::string placement="unresolved";
        const auto parent_it=index.find(row.parent);
        if (parent_it!=index.end() &&
            row.parent==guid_text(guid_at(r,0x14))) {
            const auto& parent=scan.diagnostic_rows[parent_it->second].record;
            if (row.depth==3 && branch_hint!="other_or_unresolved" &&
                u32(parent.bytes.data()+0x10)==BAG_PARENT_HASH &&
                u32(parent.bytes.data()+0x24)==BAG_PARENT_SLOT) {
                if (slot==BAG_SLOT) placement="back_slot";
                if (slot==HAND_BAG_SLOT) placement="hand_slot";
            }
            if (is_observed_storage(parent)) placement="observed_storage_child";
        }
        ++count;
        out<<status<<','<<hex32(scan.inventory)<<','<<row.depth<<','<<guid_text(guid_at(r,0))<<','
            <<row.parent<<','<<guid_text(guid_at(r,0x14))<<','<<hex32(hash)<<','<<hex32(slot)<<','
            <<unsigned(r.bytes[0x28])<<','<<u32(r.bytes.data()+0x38)<<','
            <<signals<<','<<branch_hint<<','<<ancestry<<','<<placement<<'\n';
    }
    out.close();
    return !out.fail();
}

void finish_scan(const char* status) {
    if (scan.phase == Phase::Idle) return;
    scan.csv.flush();
    bool output_ok = scan.csv.good();
    scan.csv.close();
    output_ok = output_ok && !scan.csv.fail();
    bool publish = output_ok &&
        (std::strcmp(status,"complete")==0 || std::strcmp(status,"limited")==0);
    std::error_code ec;
    if (publish) {
        fs::rename(scan.partial, scan.final, ec);
        if (ec) { publish = false; status = "file_error"; }
    } else if (!output_ok) status = "file_error";

    uint32_t report_count=0;
    bool report_ok=false;
    if (publish) {
        try { report_ok=write_bag_report(status,report_count); }
        catch (...) { report_ok=false; }
        if (!report_ok) {
            fs::remove(scan.bag_report,ec);
            log("[CarryAll] Bag report failed; full snapshot retained");
        }
    }
    std::ofstream meta(scan.summary, std::ios::out | std::ios::trunc);
    if (meta) {
        meta << "version=" << VERSION << "\nstatus=" << status
             << "\ninventory=" << hex32(scan.inventory)
             << "\nroot_guid=" << scan.root_key << "\nroot_hash=" << scan.root_hash
             << "\nroot_stop=" << scan.root_stop
             << "\nanchor_source=" << scan.anchor_source
             << "\nanchor_guid=" << guid_text(scan.anchor_weapon)
             << "\nrecords=" << scan.records << "\nchild_probes=" << scan.probes
             << "\nfailed_child_reads=" << scan.failed
             << "\nduplicate_guids=" << scan.duplicates
             << "\nzero_guids=" << scan.zero_guids
             << "\ncandidate_matches=" << scan.candidates
             << "\nbag_report=" << (report_ok?scan.bag_report.filename().string():"unavailable")
             << "\nbag_report_rows=" << (report_ok?report_count:0)
             << "\ndepth_caps=" << scan.depth_caps
             << "\nchild_count_caps=" << scan.child_caps
             << "\n";
        meta.flush();
        if (!meta.good()) log("[CarryAll] Snapshot summary write failed");
    } else {
        log("[CarryAll] Snapshot summary open failed");
    }
    char message[512]{};
    const auto filename = (publish ? scan.final : scan.partial).filename().string();
    std::snprintf(message,sizeof(message),
        "[CarryAll] SNAPSHOT END status=%s records=%u probes=%u candidates=%u file=%s",
        status,scan.records,scan.probes,scan.candidates,filename.c_str());
    log(message);
    if (report_ok) log(("[CarryAll] Bag report: "+scan.bag_report.filename().string()+
        " rows="+std::to_string(report_count)).c_str());
    prepared={};
    if (publish && scan.manual_allowed && std::strcmp(status,"complete")==0 && scan.root_stop=="zero_parent" &&
        scan.bag_matches==1 && scan.owned_containers==1 && scan.owned_branches==1 && !zero_guid(scan.bag_parent)) {
        prepared={scan.inventory,scan.anchor_weapon,scan.bag_parent,true,scan.bag_guid};
        log(("[CarryAll] One controlled-character back duffel found; manual fallback: holster selected longarm, then "+settings.manual.label).c_str());
    } else if (publish) {
        log("[CarryAll] Visibility test not prepared (requires current weapon anchor, one verified owned back bag and complete root scan)");
    }
    scan = Scan{};
}

bool enqueue(const Record& rec, const std::string& traversal_parent, uint32_t depth) {
    Guid guid=guid_at(rec,0);
    if (zero_guid(guid)) { ++scan.zero_guids; scan.limited=true; return true; }
    const std::string key=guid_text(guid);
    if (scan.seen.contains(key)) { ++scan.duplicates; return true; }
    if (scan.records >= MAX_RECORDS) { scan.limited=true; return false; }
    scan.seen.insert(key);
    uint32_t hash=u32(rec.bytes.data()+0x10);
    uint32_t count=u32(rec.bytes.data()+0x38);
    ++scan.records;
    scan.diagnostic_rows.push_back({rec,traversal_parent,depth});
    // Keep full diagnostic traversal of both characters; only prepare a
    // manual stow for a bag in the controlled character's verified branch.
    const auto slot=u32(rec.bytes.data()+0x24);
    if (depth==1 && hash==CHARACTER_BRANCH_HASH && slot==character_branch_slot(scan.inventory) &&
        traversal_parent==scan.root_key)
        ++scan.owned_branches;
    if (depth==2 && hash==BAG_PARENT_HASH && slot==BAG_PARENT_SLOT &&
        bag_owner(scan.inventory,rec)==BagOwner::Owned)
        ++scan.owned_containers;
    const bool candidate=slot==BAG_SLOT; // any bag type; verified below
    if (candidate) {
        ++scan.candidates;
        const Guid parent=guid_at(rec,0x14);
        Guid verified{};
        if (!zero_guid(parent) && guid_text(parent)==traversal_parent &&
            carried_bag(scan.inventory,parent,verified) && same_guid(verified,guid)) {
            ++scan.bag_matches;
            scan.bag_parent=parent;
            scan.bag_guid=verified;
        }
    }
    scan.csv << hex32(scan.inventory) << ',' << depth << ',' << key << ','
             << traversal_parent << ',' << guid_text(guid_at(rec,0x14)) << ','
             << hex32(hash) << ',' << hex32(u32(rec.bytes.data()+0x24)) << ','
             << static_cast<unsigned>(rec.bytes[0x28]) << ',' << count << ','
             << (candidate ? 1 : 0) << ',' << raw_hex(rec) << '\n';
    if (!scan.csv.good()) return false;
    if (!count) return true;
    if (depth >= MAX_DEPTH) {
        ++scan.depth_caps; scan.limited=true; return true;
    }
    if (count > MAX_CHILDREN) {
        ++scan.child_caps; scan.limited=true; count=MAX_CHILDREN;
    }
    scan.queue.push_back(Pending{guid,depth,0,count});
    return true;
}

void begin_enumeration(const char* reason) {
    scan.root_stop=reason;
    if (scan.root_stop!="zero_parent") scan.limited=true;
    scan.root_key=guid_text(guid_at(scan.root,0));
    scan.root_hash=hex32(u32(scan.root.bytes.data()+0x10));
    scan.phase=Phase::Enumerate;
    if (!enqueue(scan.root,"",0)) {
        finish_scan(scan.csv.good()?"limited":"file_error");
    }
}

// Finds the direct child of `parent` with this item and slot. A zero parent means
// the top of the inventory. INVENTORY::INVENTORY_GET_GUID_FROM_ITEMID, read-only.
bool child_guid(uint32_t inventory,const Guid& parent,uint32_t item,uint32_t slot,Guid& out) {
    vise_native_ctx_v1 call{};
    out={};
    return invoke_hash(0xE7A37576779202C1ULL,
        {inventory,ptr(parent.bytes.data()),item,slot,ptr(out.bytes.data())},call) &&
        call.return_count>=1 && (call.returns[0]&0xFF) && !zero_guid(out);
}
// The record that everything this character carries hangs under.
bool character_branch(uint32_t inventory,Guid& out) {
    const uint32_t slot=character_branch_slot(inventory);
    return slot && child_guid(inventory,Guid{},CHARACTER_BRANCH_HASH,slot,out);
}

void start_scan() {
    if (scan.phase != Phase::Idle) { log("[CarryAll] Snapshot already running"); return; }
    if (quick.phase!=QuickPhase::Idle) { log("[CarryAll] Scan: wait for the current stow to finish"); return; }
    prepared={};
    uint64_t lo{},hi{};
    uint32_t id{};
    Guid guid{};
    Record item{};
    if (!get_player_inventory(lo,hi,id)) {
        log("[CarryAll] Scan: player inventory unavailable"); return;
    }
    // The scan climbs from one record to the top, then reads everything below.
    // A held weapon can also prepare manual stow. Without one, start at the
    // character's own record, so a snapshot works in any state.
    const auto readable=[&] { return read_item(id,guid,item) && same_guid(guid_at(item,0),guid); };
    const bool current_anchor=!hidden.active && get_weapon_guid(lo,hi,guid) && readable();
    if (!current_anchor && !(character_branch(id,guid) && readable())) {
        log("[CarryAll] Scan: no readable inventory record for this character"); return;
    }

    fs::path directory=snapshot_directory();
    if (directory.empty()) { log("[CarryAll] Cannot locate plugin snapshot directory"); return; }
    std::error_code ec;
    fs::create_directories(directory,ec);
    if (ec) { log("[CarryAll] Cannot create external snapshots directory"); return; }

    SYSTEMTIME t{};
    GetLocalTime(&t);
    char stamp[64]{};
    std::snprintf(stamp,sizeof(stamp),"snapshot-%04u%02u%02u-%02u%02u%02u-%03u",
        static_cast<unsigned>(t.wYear),static_cast<unsigned>(t.wMonth),
        static_cast<unsigned>(t.wDay),static_cast<unsigned>(t.wHour),
        static_cast<unsigned>(t.wMinute),static_cast<unsigned>(t.wSecond),
        static_cast<unsigned>(t.wMilliseconds));
    std::string base=stamp;
    for (unsigned i=1; fs::exists(directory/(base+".csv")) ||
                        fs::exists(directory/(base+".partial.csv")) ||
                        fs::exists(directory/(base+".summary.txt")) ||
                        fs::exists(directory/(base+".bags.csv")); ++i)
        base=std::string(stamp)+"-"+std::to_string(i);
    scan = Scan{};
    scan.partial=directory/(base+".partial.csv");
    scan.final=directory/(base+".csv");
    scan.summary=directory/(base+".summary.txt");
    scan.bag_report=directory/(base+".bags.csv");
    scan.csv.open(scan.partial,std::ios::out|std::ios::trunc);
    if (!scan.csv) {
        log("[CarryAll] Cannot open external snapshot file"); scan=Scan{}; return;
    }
    scan.csv << "inventory,depth,guid,traversal_parent,record_parent,hash,slot,equipped,children,candidate,raw_hex\n";
    if (!scan.csv.good()) {
        log("[CarryAll] Snapshot header write failed"); scan=Scan{}; return;
    }
    scan.inventory=id;
    scan.anchor_weapon=guid_at(item,0);
    scan.manual_allowed=current_anchor;
    scan.anchor_source=current_anchor?"current_weapon":"character_branch_read_only";
    scan.root=item;
    scan.root_guid=guid_at(item,0);
    scan.ancestors.insert(guid_text(scan.root_guid));
    scan.phase=Phase::Ascend;
    log("[CarryAll] SNAPSHOT BEGIN -- keep the character and bag state unchanged until SNAPSHOT END");
}

void advance_scan() {
    if (scan.phase == Phase::Idle) return;
    if (scan.phase == Phase::Ascend) {
        const Guid parent=guid_at(scan.root,0x14);
        if (zero_guid(parent)) { begin_enumeration("zero_parent"); return; }
        if (scan.ancestors.contains(guid_text(parent))) {
            begin_enumeration("repeated_parent"); return;
        }
        if (scan.ascents >= MAX_ASCENTS) {
            scan.limited=true; begin_enumeration("ascent_cap"); return;
        }
        Record next{};
        ++scan.ascents;
        if (!read_item(scan.inventory,parent,next) || zero_guid(guid_at(next,0))) {
            begin_enumeration("parent_unavailable"); return;
        }
        const Guid found=guid_at(next,0);
        const auto key=guid_text(found);
        if (scan.ancestors.contains(key)) {
            begin_enumeration("repeated_record"); return;
        }
        scan.ancestors.insert(key);
        scan.root=next; scan.root_guid=found;
        return;
    }
    // At most six child reads in this tick. Each read resolves and invokes one native.
    uint32_t budget=PROBES_PER_TICK;
    while (budget && !scan.queue.empty()) {
        Pending& front=scan.queue.front();
        if (front.next >= front.count) { scan.queue.pop_front(); continue; }
        if (scan.records>=MAX_RECORDS || scan.probes>=MAX_PROBES) {
            scan.limited=true; finish_scan("limited"); return;
        }
        const Guid parent=front.guid;
        const uint32_t depth=front.depth+1;
        const uint32_t index=front.next++;
        --budget; ++scan.probes;
        Record child{};
        if (!read_child(scan.inventory,parent,index,child)) {
            ++scan.failed; scan.limited=true; continue;
        }
        if (!same_guid(guid_at(child,0x14),parent)) scan.limited=true;
        if (!enqueue(child,guid_text(parent),depth)) {
            finish_scan(scan.csv.good()?"limited":"file_error"); return;
        }
    }
    if (scan.queue.empty()) finish_scan(scan.limited?"limited":"complete");
}

// Shutdown cannot call natives, so a developer hot reload during a stow would
// leave the weapon invisible with no saved state. Release that point once.
void release_after_hot_reload() {
    uint64_t lo{},hi{};uint32_t id{};
    if (get_player_inventory(lo,hi,id) && set_visible(lo,hi,PROVEN_BACK_POINT,true))
        log("[CarryAll] Hot-loaded build; back weapon visibility restored");
    if (lo && settings.long_guns_per_bag>1) set_visible(lo,hi,OFF_HAND_LONG_GUN,true);
}

// Stow from the weapon wheel. No known native tells which gun is highlighted, so a press
// with the wheel open is only remembered: when the wheel closes, the game itself puts the
// chosen gun in the hands, and then the normal stow runs.
#include "languages.h"
#include "wheel_hint.h"
struct WheelStow {
    bool armed{}, closed{};
    uint64_t lo{},hi{};
    uint32_t inventory{};
    Guid held{};
    Clock::time_point held_since{}, deadline{};
};
WheelStow wheel;
constexpr uint32_t WHEEL_ACTION=0xAC4BD4F1u; // the game's "wheel menu" control, named by VISE's ui_kit_game.luau
constexpr auto WHEEL_SETTLE=std::chrono::milliseconds(400);
constexpr auto WHEEL_OPENER=std::chrono::milliseconds(300);
bool wheel_action() {
    uint64_t result{};
    return scalar("PAD::IS_CONTROL_PRESSED",{0,WHEEL_ACTION},result) && static_cast<uint8_t>(result)!=0;
}
uint32_t held_buttons(XINPUT_GAMEPAD& sticks) {
    XINPUT_STATE state{};
    uint32_t flags=0;
    if (pad_index<0) return settings.controller.timing.enabled && playstation_pad::buttons(Clock::now(),flags)?flags:0;
    if (!xinput_get_state ||
        xinput_get_state(static_cast<DWORD>(pad_index),&state)!=ERROR_SUCCESS) return 0;
    sticks=state.Gamepad;
    return pad_buttons(state.Gamepad);
}
// The wheel has eight places: 0 is the top, then clockwise. In a screenshot of 2026-12-29 the
// two for long guns are 4 (bottom) and 6 (left). -1: the stick is near its middle.
int wheel_place(float right,float up,float least=16000.0f) {
    if (right*right+up*up<least*least) return -1;
    const float turn=std::atan2(right,up)/6.2831853f; // 0 = up, 0.25 = right, -0.25 = left
    return static_cast<int>(std::floor(turn*8+0.5f)+8)%8;
}
// Live log 2026-12-29: the game reports its wheel control for only 0.1 s, although the wheel
// stays open. So remember which button was just pressed at that moment. The wheel counts as
// open for as long as that button is held. On the keyboard, only Tab is recognised.
// Steam Input can show a PlayStation controller as an Xbox one. So Auto asks whether a
// PlayStation controller is connected, not which of the two CarryAll reads.
bool show_playstation_buttons() {
    if (settings.button_style==ButtonStyle::Auto) return playstation_pad::connected();
    return settings.button_style==ButtonStyle::PlayStation;
}
struct WheelInput {
    bool open{}, action{}, tab{}, key{};
    uint32_t down{}, opener{};
    std::array<Clock::time_point,18> since{}; // when each button went down
    XINPUT_GAMEPAD sticks{};
    int place{-1};           // where the right stick last pointed; the choice stays there
    bool offer{}, on_long{}, button{}; // a gun can be stowed; one is highlighted; STOW has a button
    bool items{};            // the page with items instead of the one with weapons
    bool here{true};         // STOW belongs on the screen now
    int moved{};             // ticks in which the game's stick was not in the middle, for the log
    bool normal{};           // the normal wheel, not the trunk's menu
    std::array<float,3> most{}; // furthest each pair in GAME_STICKS moved, for the log
    Clock::time_point opened{};
};
WheelInput wheel_input;
bool wheel_button();
// With the mouse or a PlayStation pad there is no XInput stick to read, but the game's own
// controls still say where the choice points: the runner turns the mouse into stick movement.
// This only reads. The numbers are the controls' names as hashes, like WHEEL_ACTION. The game's
// wheel uses the first pair. The others are never used to choose, only logged if that one is silent.
struct GameStick { uint32_t x, y; };
constexpr std::array<GameStick,3> GAME_STICKS{{
    {0xC3F35F77u,0xD234FBFAu},   // INPUT_HUD_QUICK_SELECT_RIGHT_AXIS_X and _Y
    {0x390948DCu,0xBA60039Fu},   // INPUT_RADIAL_MENU_NAV_LR and _UD
    {0xA987235Fu,0xD2047988u}}}; // INPUT_LOOK_LR and _UD
constexpr float GAME_STICK_LEAST=0.6f; // the game's own limit: below it, the wheel keeps its choice
float game_control(uint32_t control) {
    uint64_t bits{};
    if (!scalar("PAD::GET_CONTROL_NORMAL",{0,control},bits)) return 0;
    const auto low=static_cast<uint32_t>(bits); // the answer is a float in the lower half
    float value{};
    std::memcpy(&value,&low,sizeof(value));
    return std::isfinite(value) && std::fabs(value)<=1.5f?value:0;
}
// The place the game's stick points at, or -1. right and up get the values, for the log.
int game_wheel_place(float& right,float& up) {
    auto& w=wheel_input;
    const auto read=[&](size_t i) {
        right=game_control(GAME_STICKS[i].x);
        up=-game_control(GAME_STICKS[i].y); // the game counts down as plus
        w.most[i]=(std::max)(w.most[i],std::sqrt(right*right+up*up));
    };
    if (w.most[0]==0) for (size_t i=1;i<GAME_STICKS.size();++i) read(i);
    read(0);
    if (right!=0 || up!=0) ++w.moved;
    return wheel_place(right,up,GAME_STICK_LEAST);
}
// STOW uses the normal CarryAll buttons. With "two buttons together", the second one is enough
// here: on the controller the first is LT, and the wheel already has a hand on LB.
uint32_t wheel_pad_button() {
    const auto& c=settings.controller;
    return !c.timing.enabled?0:c.timing.mode==0?c.secondary:c.primary;
}
// The same for the keyboard: 2 of "right mouse + 2". With Shift or another key that is only held
// as the second one, it is the first.
const Hotkey& wheel_hotkey() {
    const auto& k=settings.keyboard;
    const int second_key=k.secondary.key;
    const bool only_held=second_key==VK_CONTROL || second_key==VK_SHIFT || second_key==VK_MENU || second_key==VK_RBUTTON;
    return k.timing.mode==0 && !only_held?k.secondary:k.primary;
}
int wheel_key() { return settings.keyboard.timing.enabled?wheel_hotkey().key:0; }
// The wheel opens with the weapons, and RB switches between them and the items. No known call
// tells which page is open, and the game's prompts stay the same. In the logs of 2026-12-29 it was
// RB and then DROP on the bag, wheel after wheel, so the page is not remembered. The keyboard's
// key is not known, so there both pages count as the weapons, as before.
constexpr uint32_t OTHER_PAGE=XINPUT_GAMEPAD_RIGHT_SHOULDER;
// A long gun that is in the hands or still visible, with the player on foot. Whether the bag has
// room for it is a separate question.
bool gun_for_the_bag() {
    uint64_t lo{},hi{};uint32_t id{};
    if (!get_player_inventory(lo,hi,id) || vehicle_state(lo,hi)!=VehicleState::OnFoot) return false;
    Guid gun{};
    for (const uint32_t point:{0u,1u,BACK_LONG_GUN,OFF_HAND_LONG_GUN}) {
        if (weapon_at(lo,hi,point,gun)!=Probe::Found ||
            (hidden.active && same_guid(gun,hidden.weapon)) || (second.active && same_guid(gun,second.weapon))) continue;
        if (is_long_gun(id,gun)) return true;
    }
    return false;
}
bool can_offer_wheel_stow() { return bag_store::room() && gun_for_the_bag(); }
// The wheel offers "CUSTOMIZE (A)" left of DROP for a gun with a mod on it. In 70 snapshots, the
// carbine with mods had four children (its main part and three mods); the Hawk & Little, which
// is not offered it, had one. So far a pattern, not a rule from the game.
bool has_mods(const Record& gun) { return u32(gun.bytes.data()+0x38)>1; }
// The wheel has two slots for long guns, left and bottom. The player decides at a trunk or a
// locker which gun goes where, and no known call tells. The place on the body does not tell
// either: on 2026-12-29 the gun at point 9 was in the left slot once and in the bottom one
// another time. So CarryAll learns it: the gun that comes into the hands after the wheel closes
// was in the highlighted slot, and a second long gun must be in the other one.
constexpr int LEFT_SLOT=6, BOTTOM_SLOT=4; // as places of the wheel
std::map<uint32_t,std::array<Guid,2>> slot_guns; // per character: the left gun, the bottom gun
struct SlotChoice {          // the wheel closed on a long gun slot; waiting for the gun
    int place{-1};
    uint32_t inventory{};
    Guid before{};           // what was in the hands
    Clock::time_point closed{};
};
SlotChoice slot_choice;
// A change of guns showed within 0.8 s in the logs. The same gun after a second was the choice.
constexpr auto SAME_GUN=std::chrono::seconds(1), SLOT_WAIT=std::chrono::seconds(3);
constexpr auto TRUNK_MENU=std::chrono::milliseconds(500); // so long without the normal wheel's prompt
std::vector<Guid> carried_long_guns(uint64_t lo,uint64_t hi,uint32_t id) {
    std::vector<Guid> guns;
    for (const uint32_t point:{0u,1u,BACK_LONG_GUN,OFF_HAND_LONG_GUN}) {
        Guid gun{};
        if (weapon_at(lo,hi,point,gun)!=Probe::Found || !is_long_gun(id,gun)) continue;
        if (std::none_of(guns.begin(),guns.end(),[&](const Guid& g) {return same_guid(g,gun);})) guns.push_back(gun);
    }
    return guns;
}
// The gun in this slot. False: not known yet. True with an empty GUID: the slot is empty.
bool gun_in_slot(int place,uint32_t id,const std::vector<Guid>& guns,Guid& gun) {
    const auto found=slot_guns.find(id);
    if (found==slot_guns.end()) return false;
    auto known=found->second;
    for (auto& k:known) // a gun that is no longer carried does not count
        if (std::none_of(guns.begin(),guns.end(),[&](const Guid& g) {return same_guid(g,k);})) k={};
    gun=known[place==LEFT_SLOT?0:1];
    if (!zero_guid(gun)) return true;
    const Guid& other=known[place==LEFT_SLOT?1:0];
    if (zero_guid(other)) return false;
    for (const Guid& g:guns) if (!same_guid(g,other)) gun=g;
    return true;
}
void learn_slot(const Guid& gun) {
    auto& known=slot_guns[slot_choice.inventory];
    const size_t slot=slot_choice.place==LEFT_SLOT?0:1;
    if (!same_guid(known[slot],gun)) {
        known[slot]=gun;
        if (same_guid(known[1-slot],gun)) known[1-slot]={};
        log(("[CarryAll] Wheel slot learned: "+std::string(slot==0?"left":"bottom")+" gun ends in "+hex32(u32(gun.bytes.data()+12))).c_str());
    }
    slot_choice={};
}
// After the wheel has closed: which gun did the game put in the hands? This goes on if the wheel
// is opened again meanwhile. True when a slot was learned.
bool watch_slot_choice(Clock::time_point now) {
    if (slot_choice.place<0) return false;
    uint64_t lo{},hi{};uint32_t id{};
    if (quick.phase!=QuickPhase::Idle || !get_player_inventory(lo,hi,id) || id!=slot_choice.inventory) {slot_choice={};return false;}
    Guid held{};
    const bool gun=get_weapon_guid(lo,hi,held) && target_held(lo,hi,held) && is_long_gun(id,held);
    if (gun && !same_guid(held,slot_choice.before)) {learn_slot(held);return true;}
    // The same gun as before: it was highlighted, or the slot was empty. With two guns, no slot is.
    if (gun && now-slot_choice.closed>=SAME_GUN && carried_long_guns(lo,hi,id).size()==2) {learn_slot(held);return true;}
    if (now-slot_choice.closed>=SLOT_WAIT) slot_choice={};
    return false;
}
bool is_stowed(const Guid& gun) {
    return (hidden.active && same_guid(gun,hidden.weapon)) || (second.active && same_guid(gun,second.weapon));
}
// Which gun is highlighted, and so whether STOW belongs there. place -1: the one in the hands.
void look_at_place(int place) {
    auto& w=wheel_input;
    uint64_t lo{},hi{};uint32_t id{};
    w.on_long=false;
    wheel_hint::customize=place!=-1; // not known what the game shows here: leave the most room
    if ((place!=-1 && place!=BOTTOM_SLOT && place!=LEFT_SLOT) || !get_player_inventory(lo,hi,id)) return;
    std::vector<Guid> guns;
    if (place==-1) {
        Guid held{};
        if (get_weapon_guid(lo,hi,held)) {
            if (is_long_gun(id,held)) guns.push_back(held);
            else {wheel_hint::customize=true;return;}
        }
    }
    else {
        guns=carried_long_guns(lo,hi,id);
        Guid gun{};
        if (gun_in_slot(place,id,guns,gun)) {
            guns.clear();
            if (!zero_guid(gun)) guns.push_back(gun);
        }
        // Not known yet: both guns count, so STOW is never missing on a gun that can be stowed.
    }
    wheel_hint::customize=false;
    for (const Guid& gun:guns) {
        Record item{};
        if (is_stowed(gun)) continue;
        w.on_long=true;
        if (read_item(id,gun,item) && has_mods(item)) wheel_hint::customize=true;
    }
}
void track_wheel(Clock::time_point now) {
    auto& w=wheel_input;
    if (!settings.wheel_stow) {w={};wheel_hint::text=wheel_hint::None;return;}
    wheel_hint::start();
    w.sticks={};
    const auto buttons=held_buttons(w.sticks);
    const auto pressed=buttons & ~w.down;
    for (size_t bit=0;bit<w.since.size();++bit)
        if (pressed & (1u<<bit)) w.since[bit]=now;
    w.down=buttons;
    const bool key=wheel_key() && is_down(wheel_key()), key_pressed=key && !w.key;
    w.key=key;
    const bool action=wheel_action();
    const bool was_open=w.open;
    if (action && !w.action && !w.open) {
        w.open=true;w.opened=now;w.opener=0;w.tab=is_down(VK_TAB);
        for (size_t bit=0;bit<w.since.size();++bit)
            if ((buttons & (1u<<bit)) && now-w.since[bit]<=WHEEL_OPENER) w.opener|=1u<<bit;
        // The wheel stays open only while the button that opened it is held, so that button
        // also tells whether to show a key or a controller button.
        const auto button=wheel_pad_button();
        w.offer=can_offer_wheel_stow();
        w.items=false;
        w.button=w.tab?wheel_key()!=0:button!=0 && !(button&w.opener);
        w.place=-1;w.here=true;w.moved=0;w.most={};w.normal=false;
        look_at_place(-1); // until the stick moves, the wheel highlights what is in the hands
        wheel_hint::playstation=!w.tab && show_playstation_buttons();
        wheel_hint::count_guns();
        wheel_hint::open(w.offer && w.button,button,w.tab?wheel_hotkey().label:std::string());
        // A new wheel is a new choice: a stow that still waits for a gun ends here.
        if (wheel.armed && wheel.closed) {wheel={};log("[CarryAll] Wheel stow cancelled: the wheel was opened again");}
    }
    w.action=action;
    if (w.open) w.open=action || (w.opener && (buttons&w.opener)==w.opener) || (w.tab && is_down(VK_TAB));
    const bool ask_game=w.tab || pad_index<0; // no XInput stick to read
    if (!w.open) {
        // Tells an unread choice (all 0) apart from movement that was too small.
        if (was_open && ask_game && w.offer && w.place<0) {
            char msg[160];
            std::snprintf(msg,sizeof(msg),"[CarryAll] Wheel choice: no direction seen, moved in %d ticks, most wheel=%.2f radial=%.2f look=%.2f",
                w.moved,w.most[0],w.most[1],w.most[2]);
            log(msg);
        }
        if (was_open && w.normal && !w.items && (w.place==LEFT_SLOT || w.place==BOTTOM_SLOT)) {
            uint64_t lo{},hi{};
            SlotChoice choice{};
            if (get_player_inventory(lo,hi,choice.inventory)) {
                choice.place=w.place;choice.closed=now;
                if (!get_weapon_guid(lo,hi,choice.before)) choice.before={};
                slot_choice=choice;
            }
        }
        w.opener=0;w.tab=false;wheel_hint::text=wheel_hint::None;
        watch_slot_choice(now);
    }
    else {
        // One press, like the game's own DROP, whatever kind of press the normal button needs.
        const bool pad=(pressed&wheel_pad_button()&~w.opener)!=0;
        const bool board=key_pressed && !(w.tab && wheel_key()==VK_TAB);
        if (was_open && (pressed&OTHER_PAGE&~w.opener) && wheel_pad_button()!=OTHER_PAGE) w.items=!w.items;
        float right=w.sticks.sThumbRX, up=w.sticks.sThumbRY;
        const int place=ask_game?game_wheel_place(right,up):wheel_place(right,up);
        if (place>=0 && place!=w.place && !w.items) {
            w.place=place;look_at_place(place);
            if (ask_game) {
                char msg[128];
                std::snprintf(msg,sizeof(msg),"[CarryAll] Wheel choice: place %d, right=%.2f up=%.2f, %s",
                    place,right,up,w.on_long?"long gun":"no long gun");
                log(msg);
            }
        }
        // A press counts only where STOW belongs. On a pistol or in the trunk's weapon menu, the
        // button does nothing.
        w.normal=wheel_hint::normal_wheel();
        // At the trunk the player can move guns between the slots, so what was learned may be old.
        uint64_t lo{},hi{};uint32_t id{};
        const bool trunk=!w.normal && now-w.opened>TRUNK_MENU;
        if (trunk) slot_choice={};
        else if (watch_slot_choice(now)) look_at_place(w.place);
        if (trunk && !slot_guns.empty() && get_player_inventory(lo,hi,id) &&
            vehicle_state(lo,hi)==VehicleState::OnFoot && slot_guns.erase(id))
            log("[CarryAll] Wheel slots forgotten: the guns can be moved in this menu");
        const bool weapons=w.normal && !w.items, here=w.offer && w.on_long && weapons;
        if (here!=w.here) {w.here=here;if (!here && w.offer && w.on_long) log(w.items?"[CarryAll] Wheel text: STOW hidden, the items are open":"[CarryAll] Wheel text: STOW hidden, this is not the normal wheel");}
        if (((was_open && pad) || board) && here) wheel_button();
        wheel_hint::text=!weapons?wheel_hint::None:!here || !w.button?wheel_hint::Count:wheel.armed?wheel_hint::Chosen:wheel_hint::Offer;
    }
    wheel_hint::tick();
}
// Handles the button press if it belongs to the wheel.
bool wheel_button() {
    if (!settings.wheel_stow) return false;
    if (wheel.armed) {
        // With the wheel closed the stow is on its way: ignore an impatient press, as in
        // toggle_stow. It ends by itself at wheel.deadline.
        if (!wheel_input.open) {log("[CarryAll] Press ignored: still waiting for the gun from the wheel");return true;}
        wheel={};log("[CarryAll] Wheel stow cancelled");return true;
    }
    if (quick.phase!=QuickPhase::Idle || !wheel_input.open) return false;
    WheelStow request{};
    if (!get_player_inventory(request.lo,request.hi,request.inventory)) return false;
    request.armed=true;
    wheel=request;
    log("[CarryAll] Wheel stow: waiting for the wheel to close");
    return true;
}
void advance_wheel() {
    if (!wheel.armed) return;
    const auto stop=[](const char* reason) {wheel={};log(reason);};
    const auto now=Clock::now();
    if (!wheel.closed) {
        if (wheel_input.open) return;
        wheel.closed=true;
        wheel.held_since=now;
        wheel.deadline=now+std::chrono::milliseconds(settings.holster_timeout_ms);
    }
    uint64_t lo{},hi{};uint32_t id{};
    if (!get_player_inventory(lo,hi,id) || lo!=wheel.lo || hi!=wheel.hi || id!=wheel.inventory) {
        stop("[CarryAll] Wheel stow cancelled: character changed");return;
    }
    if (now>=wheel.deadline) {stop("[CarryAll] Wheel stow: no long gun came into the hands");return;}
    // The game may still be swapping guns. Wait until one stays in the hands for a moment.
    Guid held{};
    if (!get_weapon_guid(lo,hi,held) || !target_held(lo,hi,held)) held={};
    if (!same_guid(held,wheel.held)) {wheel.held=held;wheel.held_since=now;return;}
    if (zero_guid(held) || now-wheel.held_since<WHEEL_SETTLE) return;
    // Picking a stowed gun draws it. Its old stow ends within the next checks.
    if ((hidden.active && same_guid(held,hidden.weapon)) || (second.active && same_guid(held,second.weapon))) return;
    if (!is_long_gun(id,held)) {stop("[CarryAll] Wheel stow: the chosen weapon is not a long gun");return;}
    // The stow takes the gun away again, so learn its slot now.
    if (slot_choice.place>=0 && (!same_guid(held,slot_choice.before) || carried_long_guns(lo,hi,id).size()==2)) learn_slot(held);
    const bool as_second=hidden.active;
    if (!bag_store::room() || bag_store::busy() || (as_second && !can_stow_second())) {stop("[CarryAll] Wheel stow refused: no room for another long gun");return;}
    wheel={};
    start_quick(as_second);
}

#include "trunk_duffel.h"
#include "settings_menu.h"
#ifdef CARRYALL_TEST_BUILD
#include "wheel_probe.h"
#endif

void VISE_CALL on_tick(void*, double) {
    if (first_tick) {
        first_tick=false;
        log("[CarryAll] Gameplay callback active");
        log_bindings();
        if (hot_loaded) release_after_hot_reload();
    }
    const bool ctrl=is_down(VK_CONTROL), shift=is_down(VK_SHIFT), alt=is_down(VK_MENU);
    const bool k=down(settings.snapshot,ctrl,shift,alt);
    const bool l=down(settings.cancel,ctrl,shift,alt);
    const bool i=down(settings.inspect,ctrl,shift,alt);
    const bool p=down(settings.restore,ctrl,shift,alt);
    const bool j=down(settings.manual,ctrl,shift,alt);
    try {
        const auto now=Clock::now();
        // Before the buttons below, so that they know whether the wheel is open.
        // controller_pressed() finds the controller, so a new one counts from the next tick.
        track_wheel(now);
        const bool key_pressed=keyboard_pressed(ctrl,shift,alt);
        const bool key_toggle=keyboard_gesture.update(key_pressed,settings.keyboard.timing,now);
        const bool pad_pressed=controller_pressed(now);
        const bool pad_toggle=controller_gesture.update(pad_pressed,settings.controller.timing,now);
        static bool toggle_held=false;
        if (toggle_held && !key_pressed && !pad_pressed) toggle_released=now;
        toggle_held=key_pressed || pad_pressed;
        // An open VISE menu owns the buttons: moving through it must not stow or draw.
        // An empty gesture also waits for a release after the menu closes.
        const bool menu_open=settings_menu::is_open();
        if (menu_open) {keyboard_gesture={};controller_gesture={};}
        if (p && !previous_restore) {
            draw_check={};wheel={};
            if (quick.phase!=QuickPhase::Idle)
                stop_quick("[CarryAll] Stow cancelled; weapon remains in inventory");
            else {restore_visibility();bag_store::state.give_back=bag_store::any();}
        }
        else if (!menu_open && (key_toggle || pad_toggle)) {
            log(key_toggle?"[CarryAll] Keyboard toggle":"[CarryAll] Controller toggle");
            // With the wheel open, track_wheel has already counted this press.
            if (!wheel_input.open && !wheel_button()) {slot_choice={};toggle_stow();}
        }
        else if (j && !previous_manual && quick.phase==QuickPhase::Idle)
            hide_prepared_weapon();
        else if (l && !previous_cancel && scan.phase!=Phase::Idle)
            finish_scan("cancelled");
        else if (k && !previous_scan)
            start_scan();
        else if (i && !previous_inspect && scan.phase==Phase::Idle)
            inspect_player();
        else if (quick.phase!=QuickPhase::Idle) {
            const bool drawing=quick.finding_container;
            advance_quick();
            // Found or not, finish the press that started the container search.
            if (drawing && quick.phase==QuickPhase::Idle) draw_from_body(true);
        }
        else
            advance_scan();
        maintain_visibility();
        maintain_second();
        bag_store::tick();
        advance_draw();
        advance_wheel();
#ifdef CARRYALL_TEST_BUILD
        wheel_probe::tick();
#endif
        trunk_duffel::tick();
        settings_menu::tick(menu_open,now);
    } catch (...) {
        log("[CarryAll] Snapshot/inspection failed; partial file retained");
        scan=Scan{};
        quick={};
        draw_check={};
        wheel={};wheel_input={};
    }
    previous_scan=k; previous_cancel=l; previous_inspect=i;
    previous_restore=p; previous_manual=j;
}
} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    constexpr auto required_size=offsetof(vise_host_api_v1,resolve_native_name)
        +sizeof(decltype(vise_host_api_v1::resolve_native_name));
    if (!host || !info) return VISE_ERR_INVALID_ARG;
    if (host->abi_major!=ABI_MAJOR || host->abi_minor<ABI_MINOR ||
        host->size<required_size) return VISE_ERR_ABI_MISMATCH;
    if (!host->log || !host->register_tick || !host->unregister_tick ||
        !host->invoke_native || !host->resolve_native_name)
        return VISE_ERR_NOT_SUPPORTED;
    if (api) return VISE_ERR_ALREADY_REGISTERED;
    info->size=sizeof(*info);
    info->abi_major=ABI_MAJOR; info->abi_minor=ABI_MINOR;
    info->name=view("CarryAll"); info->version=view(VERSION);
    info->author=view("CarryAll Development");
    api=host; first_tick=true;
    previous_scan=previous_cancel=previous_inspect=false;
    previous_restore=previous_manual=false;
    prepared={}; hidden={}; quick={}; draw_check={}; second={}; wheel={}; wheel_input={}; bag_store::state={};
    trunk_duffel::state={};
    settings_menu::reset();
    keyboard_gesture={};controller_gesture={};
    last_vehicle_predicate=last_vehicle_handle=last_vehicle_entering=-2;
    try {
        const auto ini=config_path();
        local_log_path=ini.empty()?fs::path{}:ini.parent_path()/L"CarryAll.log";
        local_log_warned=false;
    } catch (...) { local_log_path.clear(); }
    log(("[CarryAll] Session start; version="+std::string(VERSION)+
         " host ABI="+std::to_string(host->abi_major)+"."+std::to_string(host->abi_minor)).c_str());
    load_settings();
#ifdef CARRYALL_TEST_BUILD
    log("[CarryAll] TEST BUILD: wheel probe, real stow 2");
#endif
    try {initialize_controller();}
    catch (...) {close_controller();log("[CarryAll] XInput initialization failed; keyboard still available");}
    const auto status=api->register_tick(api->ctx,on_tick,nullptr,&tick);
    if (status!=VISE_OK) { close_controller();api=nullptr;return status; }
    log("[CarryAll] ASI v0.6.1 initialized (back bag or visible parachute); built " __DATE__ " " __TIME__);
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    if (!api || api!=host) return;
    // Shutdown may not run on the active script thread. Do not invoke natives here.
    if (hidden.active)
        log("[CarryAll] Shutdown with visibility active; restore before unloading or restart game");
    if (bag_store::any()) log("[CarryAll] Shutdown with guns in the bag; they are in the trunk");
    api->unregister_tick(api->ctx,tick);
    settings_menu::shutdown();
    wheel_hint::stop();
    close_controller();
    try {
        if (scan.phase!=Phase::Idle) finish_scan("shutdown");
    } catch (...) {
        scan=Scan{};
    }
    log("[CarryAll] ASI shutdown");
    api=nullptr;
}
