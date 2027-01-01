// The CarryAll page inside VISE Menu: the settings from CarryAll.ini, without a text editor.
// Included by CarryAll.cpp inside its namespace, after the settings and controls.
//
// VISE Menu draws the page and handles keyboard, mouse and controller. This file gives it a
// list of rows. When the player changes a row:
//   1. VISE Menu calls changed(), possibly on its own thread. That only puts the change in a queue.
//   2. tick() takes it out, checks it with the same code as the INI, and uses it at once.
//   3. A second later the changed lines are saved in CarryAll.ini. Comments stay as they are.
// Without VISE Menu nothing here runs and the INI works as before.
//
// To add a setting: read it in apply_value() (CarryAll.cpp), then add one line to rows() below,
// and its texts to languages.h. tr() translates while the page is made.

namespace settings_menu {

// ---- VISE Menu's table of functions ----
// Layout from the VISE SDK sample custom_menu_plugin.cpp, version 1.2 of the table. The order
// must stay the same. VISE Menu only ever adds functions at the end.
using Handle = uint64_t;
using ActionFn = void (VISE_CALL*)(void*);
using ValueFn = void (VISE_CALL*)(void*, int32_t);
using FloatFn = void (VISE_CALL*)(void*, float);
struct Table {
    uint32_t size;
    uint16_t abi_major, abi_minor;
    vise_status_t (VISE_CALL* register_submenu)(const char* page, const char* title, const char* help, Handle*);
    vise_status_t (VISE_CALL* unregister_submenu)(Handle);
    vise_status_t (VISE_CALL* register_action)(const char* page, const char* label, const char* help, ActionFn, void*, Handle*);
    vise_status_t (VISE_CALL* register_toggle)(const char* page, const char* label, const char* help, int32_t on, ValueFn, void*, Handle*);
    vise_status_t (VISE_CALL* unregister_item)(Handle);
    vise_status_t (VISE_CALL* set_toggle_state)(Handle, int32_t);
    int32_t (VISE_CALL* is_menu_open)(void);
    vise_status_t (VISE_CALL* register_int)(const char* page, const char* label, const char* help,
        int32_t value, int32_t min, int32_t max, int32_t step, ValueFn, void*, Handle*);
    vise_status_t (VISE_CALL* register_float)(const char* page, const char* label, const char* help,
        float value, float min, float max, float step, FloatFn, void*, Handle*);
    vise_status_t (VISE_CALL* register_list)(const char* page, const char* label, const char* help,
        const char* const* options, uint32_t count, int32_t index, ValueFn, void*, Handle*);
    vise_status_t (VISE_CALL* register_header)(const char* page, const char* label, Handle*);
    vise_status_t (VISE_CALL* set_int)(Handle, int32_t);
    vise_status_t (VISE_CALL* set_float)(Handle, float);
    vise_status_t (VISE_CALL* set_list_index)(Handle, int32_t);
    vise_status_t (VISE_CALL* register_info)(const char* page, const char* label, const char* text, Handle*);
    vise_status_t (VISE_CALL* set_info_text)(Handle, const char*);
    vise_status_t (VISE_CALL* set_label)(Handle, const char*);
    vise_status_t (VISE_CALL* set_description)(Handle, const char*);
    vise_status_t (VISE_CALL* set_visible)(Handle, int32_t);
};
using GetTable = const Table* (VISE_CALL*)(void);
constexpr auto PAGE = "carryall";
constexpr auto RESET_CONFIRM = std::chrono::seconds(5); // time for the second press
constexpr size_t MAX_OPTIONS = 64; // VISE Menu's limit for one list

// ---- The rows ----
enum class Kind { Header, Toggle, Number, List, Reset };
struct Option { std::string label, value; }; // what the player sees, what the INI gets
struct Row {
    Kind kind = Kind::Header;
    const char* section = "";
    const char* key = "";
    const char* label = "";
    const char* help = "";
    std::string (*read)(const Settings&) = nullptr;         // the current value, as INI text
    std::vector<Option> options{};                          // List only
    int min = 0, max = 0, step = 1;                         // Number only
    bool (*shown)(const Settings&) = nullptr;               // nullptr = always
    Handle handle = 0;
};

std::string on_off(bool on) { return on ? "1" : "0"; }
std::vector<Option> plain(std::initializer_list<const char*> names) {
    std::vector<Option> out;
    for (const char* name : names) out.push_back({name, name});
    return out;
}
// Tab (the weapon wheel) and F13 to F24 are left out to stay within MAX_OPTIONS, with one free
// for a key from the INI. They still work there.
std::vector<Option> keyboard_keys() {
    std::vector<Option> out{{"Right mouse", "RightMouse"}};
    for (int i = 1; i <= 12; ++i) out.push_back({"F" + std::to_string(i), "F" + std::to_string(i)});
    for (char c = 'A'; c <= 'Z'; ++c) out.push_back({std::string(1, c), std::string(1, c)});
    for (char c = '0'; c <= '9'; ++c) out.push_back({std::string(1, c), std::string(1, c)});
    for (auto& option : plain({"Ctrl", "Shift", "Alt", "Space", "Home", "End", "PageUp", "PageDown",
                               "Insert", "Delete", "Up", "Down", "Left", "Right"})) out.push_back(option);
    return out;
}
std::vector<Option> controller_buttons() {
    auto out = plain({"A", "B", "X", "Y", "LB", "RB", "LT", "RT", "L3", "R3"});
    for (const auto& option : std::initializer_list<Option>{{"View (Back)", "Back"}, {"Menu (Start)", "Start"},
         {"D-pad Up", "DPadUp"}, {"D-pad Down", "DPadDown"}, {"D-pad Left", "DPadLeft"}, {"D-pad Right", "DPadRight"}})
        out.push_back(option);
    return out;
}
std::vector<Option> press_types() {
    return {{"Single press", "3"}, {"Double tap", "2"}, {"Hold", "1"}, {"Two buttons together", "0"}};
}
std::vector<Option> duffel_designs() {
    std::vector<Option> out;
    for (const DuffelDesign& design : DUFFEL_DESIGNS) out.push_back({design.label, design.name});
    return out;
}
// The INI accepts several spellings ("f12", "LS"). Find the one that the list uses.
std::string keyboard_name(const Hotkey& now) {
    static const auto keys = keyboard_keys();
    Hotkey key{};
    for (const auto& option : keys) if (parse_keyboard_button(option.value, key) && same_hotkey(key, now)) return option.value;
    return now.label;
}
std::string controller_name(uint32_t now) {
    static const auto buttons = controller_buttons();
    uint32_t button = 0;
    std::string label;
    for (const auto& option : buttons) if (parse_pad_button(option.value, button, label) && button == now) return option.value;
    return {};
}

Row header(const char* label) { Row r; r.label = label; return r; }
Row reset_row(const char* label, const char* help) { Row r; r.kind = Kind::Reset; r.label = label; r.help = help; return r; }
Row toggle(const char* section, const char* key, const char* label, const char* help, std::string (*read)(const Settings&)) {
    Row r; r.kind = Kind::Toggle; r.section = section; r.key = key; r.label = label; r.help = help; r.read = read; return r;
}
Row list(const char* section, const char* key, const char* label, const char* help, std::vector<Option> options,
         std::string (*read)(const Settings&), bool (*shown)(const Settings&) = nullptr) {
    Row r = toggle(section, key, label, help, read);
    r.kind = Kind::List; r.options = std::move(options); r.shown = shown; return r;
}
Row number(const char* section, const char* key, const char* label, const char* help, int min, int max, int step,
           std::string (*read)(const Settings&), bool (*shown)(const Settings&) = nullptr) {
    Row r = toggle(section, key, label, help, read);
    r.kind = Kind::Number; r.min = min; r.max = max; r.step = step; r.shown = shown; return r;
}

using S = const Settings&;
// Every label must be different: VISE Menu also uses it as the name of the row.
std::vector<Row> rows() {
    return {
        list("Gameplay", "Language", "Language / Idioma / Langue", "The language of this page and of STOW in the weapon wheel. Automatic: the language of the game.",
            {{"Automatic", "Auto"}, {"English", "English"}, {"Español", "Spanish"}, {"Français", "French"}},
            [](S s) { return std::string(s.language == Language::Spanish ? "Spanish" : s.language == Language::French ? "French" :
                                         s.language == Language::English ? "English" : "Auto"); }),

        header("HIDING A GUN"),
        toggle("Gameplay", "ParachuteAsBackpack", "Parachute counts as a bag",
            "A parachute that is visible on your back can hide a gun too.",
            [](S s) { return on_off(s.parachute_backpack); }),
        toggle("Gameplay", "SlingWithoutBag", "Sling without a bag",
            "No bag? The button puts the gun on your back in plain sight.",
            [](S s) { return on_off(s.sling_without_bag); }),
        list("Gameplay", "LongGunsPerBag", "Long guns per bag",
            "In a duffel. A backpack or a parachute always holds one.",
            plain({"1", "2", "3"}), [](S s) { return std::to_string(s.long_guns_per_bag); }),
        toggle("Gameplay", "WheelStow", "Stow from the weapon wheel",
            "In the open wheel, highlight a long gun, press STOW (your CarryAll button), then close the wheel on that gun.",
            [](S s) { return on_off(s.wheel_stow); }),
        toggle("Gameplay", "ResumeAfterVehicle", "Keep hidden in vehicles",
            "The gun stays hidden when you get in, drive and get out.",
            [](S s) { return on_off(s.resume_after_vehicle); }),
        list("Gameplay", "EmptyDuffel", "Empty duffel in your trunk",
            "Always: one waits in the trunk. With the button: press it behind your car. Off: never.",
            {{"Always", "Always"}, {"With the button", "Button"}, {"Off", "Off"}},
            [](S s) { return std::string(s.empty_duffel == EmptyDuffel::Always ? "Always" :
                                         s.empty_duffel == EmptyDuffel::Button ? "Button" : "Off"); }),
        list("Gameplay", "DuffelDesign", "Empty duffel design",
            "Which design the empty duffel gets. Less Pink: mostly plain bags. Specific: pick it in the next row.",
            {{"Random", "Random"}, {"Random (Less Pink)", "RandomLessPink"}, {"Specific", "Specific"}},
            [](S s) { return std::string(choice_name(s.duffel_choice)); },
            [](S s) { return s.empty_duffel != EmptyDuffel::Off; }),
        list("Gameplay", "SpecificDuffel", "Specific duffel",
            "If one already waits in your trunk, walk away and come back without a bag to change it.",
            duffel_designs(), [](S s) { return std::string(design_name(s.specific_duffel)); },
            [](S s) { return s.empty_duffel != EmptyDuffel::Off && s.duffel_choice == DuffelChoice::Specific; }),
        toggle("Gameplay", "StowAnimation", "Animate hiding",
            "On: put the gun away with an animation. Off: instantly.",
            [](S s) { return std::to_string(s.stow_animation); }),

        header("DRAWING A GUN"),
        list("Gameplay", "RetrieveMode", "Taking out a hidden gun",
            "Draw it into your hands, or only make it visible on your back.",
            {{"Into your hands", "0"}, {"Onto your back", "1"}},
            [](S s) { return std::to_string(s.retrieve_mode); }),
        toggle("Gameplay", "DynamicDrawing", "Draw with empty hands",
            "With nothing hidden, the button draws a gun you carry that suits the situation.",
            [](S s) { return on_off(s.dynamic_drawing); }),
        toggle("Gameplay", "RetrieveAnimation", "Animate drawing",
            "On: draw the gun with an animation. Off: instantly.",
            [](S s) { return std::to_string(s.retrieve_animation); }),

        header("KEYBOARD"),
        toggle("Keyboard", "Enabled", "Use the keyboard", "Turn the CarryAll key on or off.",
            [](S s) { return on_off(s.keyboard.timing.enabled); }),
        list("Keyboard", "InputMode", "Key press type", "How you press the key to hide or draw.", press_types(),
            [](S s) { return std::to_string(s.keyboard.timing.mode); },
            [](S s) { return s.keyboard.timing.enabled; }),
        list("Keyboard", "Button", "Key",
            "Hides, slings or draws the gun. F4, F6, F10, F11 and Insert are often used by VISE Menu or other mods.",
            keyboard_keys(), [](S s) { return keyboard_name(s.keyboard.primary); },
            [](S s) { return s.keyboard.timing.enabled; }),
        list("Keyboard", "SecondButton", "Second key", "Hold both keys at the same time.",
            keyboard_keys(), [](S s) { return keyboard_name(s.keyboard.secondary); },
            [](S s) { return s.keyboard.timing.enabled && s.keyboard.timing.mode == 0; }),
        number("Keyboard", "HoldMs", "Key hold time (ms)", "How long to hold the key. 1000 is one second.", 100, 3000, 50,
            [](S s) { return std::to_string(s.keyboard.timing.hold_ms); },
            [](S s) { return s.keyboard.timing.enabled && s.keyboard.timing.mode == 1; }),
        number("Keyboard", "DoubleTapMs", "Key double tap time (ms)", "Longest pause between the two taps.", 100, 1000, 50,
            [](S s) { return std::to_string(s.keyboard.timing.double_tap_ms); },
            [](S s) { return s.keyboard.timing.enabled && s.keyboard.timing.mode == 2; }),

        header("CONTROLLER"),
        toggle("Controller", "Enabled", "Use the controller", "Turn the CarryAll controller button on or off.",
            [](S s) { return on_off(s.controller.timing.enabled); }),
        list("Controller", "InputMode", "Button press type", "How you press the button to hide or draw.", press_types(),
            [](S s) { return std::to_string(s.controller.timing.mode); },
            [](S s) { return s.controller.timing.enabled; }),
        list("Controller", "Button", "Button", "Hides, slings or draws the gun. PlayStation: LT is L2, LB is L1, A is Cross, B is Circle, X is Square, Y is Triangle.",
            controller_buttons(), [](S s) { return controller_name(s.controller.primary); },
            [](S s) { return s.controller.timing.enabled; }),
        list("Controller", "SecondButton", "Second button", "Hold both buttons at the same time.",
            controller_buttons(), [](S s) { return controller_name(s.controller.secondary); },
            [](S s) { return s.controller.timing.enabled && s.controller.timing.mode == 0; }),
        number("Controller", "HoldMs", "Button hold time (ms)", "How long to hold the button. 1000 is one second.", 100, 3000, 50,
            [](S s) { return std::to_string(s.controller.timing.hold_ms); },
            [](S s) { return s.controller.timing.enabled && s.controller.timing.mode == 1; }),
        number("Controller", "DoubleTapMs", "Button double tap time (ms)", "Longest pause between the two taps.", 100, 1000, 50,
            [](S s) { return std::to_string(s.controller.timing.double_tap_ms); },
            [](S s) { return s.controller.timing.enabled && s.controller.timing.mode == 2; }),

        list("Controller", "ButtonStyle", "STOW button style",
            "The buttons that STOW shows in the weapon wheel. Automatic: PlayStation while a DualSense or DualShock 4 is connected.",
            {{"Automatic", "Auto"}, {"Xbox", "Xbox"}, {"PlayStation", "PlayStation"}},
            [](S s) { return std::string(s.button_style == ButtonStyle::Auto ? "Auto" : s.button_style == ButtonStyle::Xbox ? "Xbox" : "PlayStation"); },
            [](S s) { return s.controller.timing.enabled; }),

        header("ADVANCED"),
        number("Gameplay", "VisibilityCheckMs", "Check hidden gun every (ms)",
            "Default 250. Lower notices a dropped bag sooner. Only used with Keep hidden in vehicles off.", 50, 1000, 50,
            [](S s) { return std::to_string(s.visibility_check_ms); }),
        number("Gameplay", "HolsterTimeoutMs", "Wait for animations (ms)",
            "Default 4000. How long CarryAll waits for the gun to be put away or drawn.", 1000, 15000, 500,
            [](S s) { return std::to_string(s.holster_timeout_ms); }),
        number("Gameplay", "VehicleResumeTimeoutMs", "Wait after a vehicle (ms)",
            "Default 5000. How long CarryAll waits for your bag to return to your back.", 1000, 15000, 500,
            [](S s) { return std::to_string(s.vehicle_resume_timeout_ms); }),

        header("RESET"),
        reset_row("Reset to default", "Puts every setting on this page back to its default, except the language. Press twice to confirm."),
    };
}

// ---- Saving ----
// Replaces one value in the text of an INI and leaves everything else alone, such as
// comments, order and unknown lines. False if the section has no such line.
bool replace_value(std::string& text, const std::string& section, const std::string& key, const std::string& value) {
    bool found = false;
    std::string current;
    for (size_t start = 0; start < text.size();) {
        size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(start, end - start);
        if (!start && line.compare(0, 3, "\xEF\xBB\xBF") == 0) line.replace(0, 3, "   "); // UTF-8 mark
        const std::string code = line.substr(0, line.find_first_of(";#"));
        const std::string clean = trim(code);
        const size_t equals = code.find('=');
        if (!clean.empty() && clean.front() == '[' && clean.back() == ']') {
            current = upper(trim(std::string_view(clean).substr(1, clean.size() - 2)));
        } else if (equals != std::string::npos && current == upper(section) &&
                   upper(trim(std::string_view(code).substr(0, equals))) == upper(key)) {
            size_t from = equals + 1, to = code.size();
            while (from < to && (code[from] == ' ' || code[from] == '\t')) ++from;
            while (to > from && std::isspace(static_cast<unsigned char>(code[to - 1]))) --to;
            text.replace(start + from, to - from, value);
            end = end + value.size() - (to - from);
            found = true; // go on: with a repeated line, the last one counts
        }
        start = end + 1;
    }
    return found;
}
// Adds a line after the last line of the section. False if there is no such section.
bool add_to_section(std::string& text, const std::string& section, const std::string& line, const std::string& eol) {
    bool inside = false;
    size_t place = std::string::npos;
    for (size_t start = 0; start < text.size();) {
        size_t end = text.find('\n', start);
        if (end == std::string::npos) end = text.size();
        std::string line_text = text.substr(start, end - start);
        if (!start && line_text.compare(0, 3, "\xEF\xBB\xBF") == 0) line_text.erase(0, 3);
        const std::string clean = trim(line_text.substr(0, line_text.find_first_of(";#")));
        if (!clean.empty() && clean.front() == '[' && clean.back() == ']') {
            if (inside) break;
            inside = upper(trim(std::string_view(clean).substr(1, clean.size() - 2))) == upper(section);
        }
        if (inside && !trim(line_text).empty()) place = (std::min)(end + 1, text.size());
        start = end + 1;
    }
    if (place == std::string::npos) return false;
    std::string insert = line + eol;
    if (place && text[place - 1] != '\n') insert = eol + line; // last line had no line break
    text.insert(place, insert);
    return true;
}

// ---- State ----
struct Change { size_t row; int32_t value; };
std::mutex queue_mutex; // changed() may run on VISE Menu's thread
std::vector<Change> queue;
struct State {
    std::vector<Row> rows;
    const Table* table = nullptr;
    HMODULE module = nullptr;
    Handle page = 0, status = 0;
    bool stopped = false;                       // this VISE Menu cannot show the page
    bool was_open = false;
    Language shown_in = Language::English;      // the language of the page as it is now
    std::string status_text;
    std::map<size_t, std::string> refused;      // row -> value that does not fit the other settings
    std::map<size_t, std::string> before;       // row -> value when the menu opened, for rows changed since
    std::map<size_t, std::string> unsaved;      // row -> value in use but not yet in the INI
    Clock::time_point next_try{}, save_at{}, settle_at{};
    Clock::time_point reset_until{};            // set after the first press on Reset to default
};
State state;

void reset() {
    state = {};
    std::lock_guard<std::mutex> guard(queue_mutex);
    queue.clear();
}

// Asks the VISE host, not VISE Menu itself, so it is safe at any time.
bool is_open() {
    constexpr auto needed = offsetof(vise_host_api_v1, is_menu_open) + sizeof(decltype(vise_host_api_v1::is_menu_open));
    int32_t open = 0;
    return api && api->abi_minor >= 2 && api->size >= needed && api->is_menu_open &&
        api->is_menu_open(api->ctx, &open) == VISE_OK && open != 0;
}
// VISE Menu can be unloaded while the game runs. Its functions must not be used after that.
bool attached() {
    if (state.table && GetModuleHandleW(L"vise-menu.asi") == state.module) return true;
    state.table = nullptr;
    state.page = state.status = 0;
    for (Row& row : state.rows) row.handle = 0;
    return false;
}

// Called by VISE Menu. No game functions and no settings here, only the queue.
void VISE_CALL changed(void* user, int32_t value) {
    try {
        std::lock_guard<std::mutex> guard(queue_mutex);
        queue.push_back({reinterpret_cast<size_t>(user), value});
    } catch (...) {}
}

// The same for a row that is only pressed and has no value.
void VISE_CALL pressed(void* user) { changed(user, 1); }

int option_index(const Row& row, const std::string& value) {
    for (size_t i = 0; i < row.options.size(); ++i) if (row.options[i].value == value) return static_cast<int>(i);
    return 0;
}
int number_of(const std::string& value) {
    int n = 0;
    std::from_chars(value.data(), value.data() + value.size(), n);
    return n;
}
// The settings as the page shows them: in use, plus what the player chose but does not fit yet.
Settings chosen() {
    Settings out = settings;
    for (const auto& [index, value] : state.refused)
        apply_value(out, upper(state.rows[index].section), upper(state.rows[index].key), value);
    return out;
}
void set_status(const std::string& text) {
    if (text == state.status_text || !attached()) return;
    state.status_text = text;
    state.table->set_info_text(state.status, text.c_str());
}
void update_visible_rows() {
    if (!attached()) return;
    const Settings now = chosen();
    for (const Row& row : state.rows) if (row.shown) state.table->set_visible(row.handle, row.shown(now) ? 1 : 0);
}
// Makes every row show the value that is really in use.
void show_real_values() {
    state.refused.clear();
    if (!attached()) return;
    for (const Row& row : state.rows) {
        if (!row.read) continue;
        const std::string value = row.read(settings);
        if (row.kind == Kind::Toggle) state.table->set_toggle_state(row.handle, value == "1");
        else if (row.kind == Kind::Number) state.table->set_int(row.handle, number_of(value));
        else state.table->set_list_index(row.handle, option_index(row, value));
    }
    update_visible_rows();
}

bool attach() {
    const HMODULE module = GetModuleHandleW(L"vise-menu.asi");
    if (!module) return false; // not installed, or not loaded yet
    GetTable get = nullptr;
    const auto address = GetProcAddress(module, "vise_menu_get_ext_v1");
    static_assert(sizeof(get) == sizeof(address));
    std::memcpy(&get, &address, sizeof(get));
    const Table* table = get ? get() : nullptr;
    if (!table) return false;
    if (table->abi_major != 1 || table->size < sizeof(Table)) {
        state.stopped = true;
        log("[CarryAll] Settings menu: this VISE Menu is too old, update VISE or use CarryAll.ini");
        return false;
    }
    state.rows = rows();
    state.refused.clear();
    bool ok = table->register_submenu(PAGE, "CarryAll",
        tr("Hide your rifle in your bag. Buttons and options, saved as you change them."), &state.page) == VISE_OK;
    state.shown_in = spoken();
    state.status_text = tr("Changes are saved for you");
    ok = ok && table->register_info(PAGE, tr("Settings"), state.status_text.c_str(), &state.status) == VISE_OK;
    for (size_t i = 0; ok && i < state.rows.size(); ++i) {
        Row& row = state.rows[i];
        void* const user = reinterpret_cast<void*>(i);
        if (row.kind == Kind::Header) {
            ok = table->register_header(PAGE, tr(row.label), &row.handle) == VISE_OK;
            continue;
        }
        if (row.kind == Kind::Reset) {
            ok = table->register_action(PAGE, tr(row.label), tr(row.help), pressed, user, &row.handle) == VISE_OK;
            continue;
        }
        const std::string value = row.read(settings);
        if (row.kind == Kind::Toggle) {
            ok = table->register_toggle(PAGE, tr(row.label), tr(row.help), value == "1", changed, user, &row.handle) == VISE_OK;
        } else if (row.kind == Kind::Number) {
            ok = table->register_int(PAGE, tr(row.label), tr(row.help), number_of(value), row.min, row.max, row.step,
                changed, user, &row.handle) == VISE_OK;
        } else {
            // A key that is only possible in the INI, such as Ctrl+Shift+O, gets its own first option.
            const bool listed = std::any_of(row.options.begin(), row.options.end(),
                [&](const Option& option) { return option.value == value; });
            if (!listed) row.options.insert(row.options.begin(), {value + tr(" (from the INI)"), value});
            std::vector<const char*> labels;
            for (const Option& option : row.options) labels.push_back(tr(option.label.c_str()));
            ok = labels.size() <= MAX_OPTIONS && table->register_list(PAGE, tr(row.label), tr(row.help), labels.data(),
                static_cast<uint32_t>(labels.size()), option_index(row, value), changed, user, &row.handle) == VISE_OK;
        }
    }
    if (!ok) {
        if (state.page) table->unregister_submenu(state.page);
        state.page = 0;
        state.stopped = true;
        log("[CarryAll] Settings menu: VISE Menu refused the page, use CarryAll.ini");
        return false;
    }
    state.table = table;
    state.module = module;
    update_visible_rows();
    log("[CarryAll] Settings menu: ready in VISE Menu > Extensions & Custom Menus > CarryAll");
    return true;
}

void start_using(const Settings& next) {
    const bool controller = next.controller.timing.enabled, had_controller = settings.controller.timing.enabled;
    settings = next;
    if (controller != had_controller) { if (controller) initialize_controller(); else close_controller(); }
    // The new button must be released once before it does anything.
    keyboard_gesture = {};
    controller_gesture = {};
}

// Changes the label of the reset row between the question and the normal text.
void ask_reset(bool ask, Clock::time_point now) {
    state.reset_until = ask ? now + RESET_CONFIRM : Clock::time_point{};
    if (!attached()) return;
    for (const Row& row : state.rows)
        if (row.kind == Kind::Reset) state.table->set_label(row.handle, tr(ask ? "Press again to reset everything" : row.label));
}
// Every setting on the page back to its default. The [Diagnostics] shortcuts are not on the
// page and stay, and so does the language. If one of them uses the default key, the keyboard settings stay too.
void reset_to_default() {
    const Settings defaults;
    Settings next = settings;
    for (const Row& row : state.rows)
        if (row.read) apply_value(next, upper(row.section), upper(row.key), row.read(defaults));
    next.language = settings.language;
    const bool keep_keyboard = shortcuts_clash(next);
    if (keep_keyboard) next.keyboard = settings.keyboard;
    start_using(next);
    for (size_t i = 0; i < state.rows.size(); ++i)
        if (state.rows[i].read) state.unsaved[i] = state.rows[i].read(settings);
    state.before.clear();
    show_real_values(); // also forgets choices that did not fit
    set_status(tr(keep_keyboard ? "Reset, but not the keyboard: another CarryAll shortcut uses the default key"
                             : "Everything is back to default"));
    log(keep_keyboard ? "[CarryAll] Settings menu: reset to default, keyboard kept (shortcut clash)"
                      : "[CarryAll] Settings menu: reset to default");
}

// Uses one value if it fits the other settings. Otherwise nothing changes and `why` says why.
bool use(size_t index, const std::string& value, const char*& why) {
    const Row& row = state.rows[index];
    Settings next = settings;
    if (!apply_value(next, upper(row.section), upper(row.key), value)) { why = "this value is not possible"; return false; }
    if (same_keyboard_buttons(next)) { why = "choose two different keys"; return false; }
    if (same_controller_buttons(next)) { why = "choose two different buttons"; return false; }
    if (shortcuts_clash(next)) { why = "another CarryAll shortcut uses this key"; return false; }
    start_using(next);
    state.unsaved[index] = value;
    log(("[CarryAll] Settings menu: " + std::string(row.section) + "." + row.key + "=" + value).c_str());
    return true;
}

bool save() {
    if (state.unsaved.empty()) return true;
    const auto path = config_path();
    if (path.empty()) return false;
    std::string text;
    if (fs::exists(path)) {
        // Read it again now, so that an edit made while the game runs is not lost.
        std::ifstream in(path, std::ios::binary);
        text.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        if (!in || in.bad()) return false;
    } else {
        for (const char* c = DEFAULT_INI; *c; ++c) { if (*c == '\n') text += '\r'; text += *c; }
    }
    const std::string eol = text.empty() || text.find("\r\n") != std::string::npos ? "\r\n" : "\n";
    for (const auto& [index, value] : state.unsaved) {
        const Row& row = state.rows[index];
        const std::string line = std::string(row.key) + "=" + value;
        if (replace_value(text, row.section, row.key, value) || add_to_section(text, row.section, line, eol)) continue;
        // No such section, for example in an INI from an old version. Write all of it: once
        // [Keyboard] exists, the old [Keybinds] button is no longer read.
        if (!text.empty() && text.back() != '\n') text += eol;
        text += eol + "[" + row.section + "]" + eol;
        for (const Row& other : state.rows)
            if (other.read && std::strcmp(other.section, row.section) == 0) text += std::string(other.key) + "=" + other.read(settings) + eol;
    }
    // Write a new file first, so that a crash or a full disk cannot damage the INI.
    auto temporary = path;
    temporary += L".tmp";
    std::ofstream out(temporary, std::ios::binary | std::ios::trunc);
    out.write(text.data(), static_cast<std::streamsize>(text.size()));
    out.close();
    std::error_code error;
    if (!out.fail()) fs::rename(temporary, path, error);
    if (out.fail() || error) {
        std::error_code ignored;
        fs::remove(temporary, ignored);
        return false;
    }
    state.unsaved.clear();
    return true;
}

void take_changes(Clock::time_point now) {
    std::vector<Change> changes;
    {
        std::lock_guard<std::mutex> guard(queue_mutex);
        changes.swap(queue);
    }
    if (changes.empty()) return;
    const char* why = nullptr;
    bool was_reset = false;
    for (const Change& change : changes) {
        if (change.row >= state.rows.size()) continue;
        const Row& row = state.rows[change.row];
        if (row.kind == Kind::Reset) {
            const bool sure = now < state.reset_until;
            ask_reset(!sure, now);
            if (sure) { reset_to_default(); was_reset = true; }
            continue;
        }
        was_reset = false;
        if (state.reset_until != Clock::time_point{}) ask_reset(false, now); // the player went on
        std::string value;
        if (row.kind == Kind::Toggle) value = on_off(change.value != 0);
        else if (row.kind == Kind::Number) value = std::to_string(change.value);
        else if (change.value >= 0 && static_cast<size_t>(change.value) < row.options.size())
            value = row.options[static_cast<size_t>(change.value)].value;
        else continue;
        state.refused.erase(change.row);
        state.before.try_emplace(change.row, row.read(settings)); // keeps the first one
        if (!use(change.row, value, why)) state.refused[change.row] = value;
        // An earlier choice may fit now, for example after changing the second button.
        for (bool again = true; again;) {
            again = false;
            for (auto it = state.refused.begin(); it != state.refused.end(); ++it)
                if (use(it->first, it->second, why)) { state.refused.erase(it); again = true; break; }
        }
    }
    update_visible_rows();
    state.settle_at = now + std::chrono::seconds(1);
    if (!state.unsaved.empty()) state.save_at = state.settle_at;
    if (was_reset) return;
    if (!state.refused.empty()) set_status(std::string(tr("Not used yet: ")) + tr(why ? why : "check the buttons"));
    else set_status(tr(spoken() == state.shown_in ? "Changes are saved for you" : "Close this menu once to change its language"));
}

void tick(bool open, Clock::time_point now) {
    take_changes(now);
    if (!state.unsaved.empty() && state.save_at != Clock::time_point{} && now >= state.save_at) {
        state.save_at = {}; // after a failure, try again with the next change
        bool saved = false;
        try { saved = save(); } catch (...) {}
        log(saved ? "[CarryAll] Settings menu: saved in CarryAll.ini"
                  : "[CarryAll] Settings menu: CarryAll.ini could not be written; changes last until the game closes");
        if (!saved) set_status(tr("Could not save CarryAll.ini. Changes last until you close the game"));
    }
    if (state.reset_until != Clock::time_point{} && (now >= state.reset_until || (!open && state.was_open)))
        ask_reset(false, now);
    if (!open && (state.was_open || now >= state.settle_at)) {
        // Menu closed with a choice that does not fit: go back to the value from before. What is
        // in use now may only be the last option that the player scrolled past.
        if (!state.refused.empty()) {
            const char* why = nullptr;
            for (const auto& [index, value] : state.refused)
                if (use(index, state.before[index], why)) state.save_at = now + std::chrono::seconds(1);
            show_real_values();
            set_status(tr("Changes are saved for you"));
        }
        state.before.clear();
        // Another language: make the page again. Only while the menu is closed, because VISE Menu
        // cannot change the options of a list, and the player may be on this page.
        if (spoken() != state.shown_in && attached()) {
            state.table->unregister_submenu(state.page);
            state.table = nullptr;
            state.page = state.status = 0;
            state.next_try = now;
        }
    }
    state.was_open = open;
    if (state.stopped || now < state.next_try) return;
    state.next_try = now + std::chrono::seconds(1);
    read_game_language();
    // VISE Menu may load after CarryAll, or be reloaded and forget the page.
    if (attached() && state.table->set_info_text(state.status, state.status_text.c_str()) == VISE_OK) return;
    state.table = nullptr;
    attach();
}

void shutdown() {
    if (attached()) state.table->unregister_submenu(state.page);
    state.table = nullptr;
    try { take_changes(Clock::now()); save(); } catch (...) {}
    reset();
}

} // namespace settings_menu
