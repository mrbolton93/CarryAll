// Paints STOW (or its word in another language) and its button into a picture for the game, with Windows' own font
// Bahnschrift, which looks close to the game's lettering.
//
// Everything is painted SHARP times too large in plain colors. KEY marks "nothing here".
// Shrinking it then mixes neighboring dots, which gives smooth edges and the transparency.
#pragma once

namespace wheel_picture {
constexpr int SHARP = 4;
constexpr COLORREF KEY = RGB(255, 0, 255), DARK = RGB(2, 2, 4), WHITE = RGB(249, 249, 249), ARM = RGB(95, 95, 102), INK = RGB(22, 22, 26);
constexpr COLORREF PRESSED = RGB(103, 103, 103), PRESSED_ARM = RGB(48, 48, 52); // the game's DROP turns this gray once pressed
// Sizes in units of a screen 1080 high, measured on the game's own DROP (B).
constexpr float HEIGHT = 34, DISC = 27.7f, RIM = 1.2f, CAPITALS = 18.7f, GAP = 12.4f, EDGE = 1.3f, SPACING = 0.6f;
constexpr float BETWEEN = 20; // between the count and STOW, as between two of the game's own words

// pixels: red, green, blue, alpha. count_width: how much of the left side is the count, 0 without one.
struct Picture { int width{}, height{}, count_width{}; std::vector<uint8_t> pixels; };

// Everything Windows lends us for painting, given back at the end.
struct Canvas {
    HDC dc{};
    HBITMAP bitmap{};
    HGDIOBJ before{};
    uint32_t* dots{};
    int width, height;
    Canvas(int w, int h) : width(w), height(h) {
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(info.bmiHeader);
        info.bmiHeader.biWidth = w;
        info.bmiHeader.biHeight = -h; // minus: the top row comes first
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        dc = CreateCompatibleDC(nullptr);
        if (!dc) return;
        void* memory = nullptr;
        bitmap = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &memory, nullptr, 0);
        if (!bitmap) return;
        before = SelectObject(dc, bitmap);
        dots = static_cast<uint32_t*>(memory);
        SetBkMode(dc, TRANSPARENT);
        SetTextAlign(dc, TA_LEFT | TA_BASELINE);
        SelectObject(dc, GetStockObject(NULL_PEN));
    }
    ~Canvas() {
        if (before) SelectObject(dc, before);
        if (bitmap) DeleteObject(bitmap);
        if (dc) DeleteDC(dc);
    }
    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;
};

int whole(float value) { return static_cast<int>(value + (value < 0 ? -0.5f : 0.5f)); }

// A box with round corners. A corner radius of half its size makes a disc.
void box(HDC dc, float x, float y, float w, float h, float corner, COLORREF color) {
    const HBRUSH brush = CreateSolidBrush(color);
    const HGDIOBJ old = SelectObject(dc, brush);
    RoundRect(dc, whole(x), whole(y), whole(x + w) + 1, whole(y + h) + 1, whole(corner * 2), whole(corner * 2));
    SelectObject(dc, old);
    DeleteObject(brush);
}

// A font whose capital letters are exactly `capitals` dots high.
HFONT make_font(HDC dc, float capitals) {
    const auto create = [](int size) {
        return CreateFontW(-size, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
            NONANTIALIASED_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Bahnschrift Condensed");
    };
    const HFONT trial = create(1000);
    if (!trial) return nullptr;
    const HGDIOBJ old = SelectObject(dc, trial);
    GLYPHMETRICS shape{};
    MAT2 same{};
    same.eM11.value = same.eM22.value = 1;
    const DWORD answer = GetGlyphOutlineW(dc, L'H', GGO_METRICS, &shape, 0, nullptr, &same);
    SelectObject(dc, old);
    DeleteObject(trial);
    if (answer == GDI_ERROR || !shape.gmBlackBoxY) return nullptr;
    return create(whole(capitals * 1000 / static_cast<float>(shape.gmBlackBoxY)));
}
float text_width(HDC dc, const std::wstring& text) {
    SIZE size{};
    GetTextExtentPoint32W(dc, text.c_str(), static_cast<int>(text.size()), &size);
    return static_cast<float>(size.cx);
}
void write(HDC dc, float x, float baseline, const std::wstring& text, COLORREF color) {
    SetTextColor(dc, color);
    TextOutW(dc, whole(x), whole(baseline), text.c_str(), static_cast<int>(text.size()));
}

// arm: 0 up, 1 right, 2 down, 3 left. The arm to press is `light`, the others are `dark`.
void d_pad(HDC dc, float x, float y, float size, float rim, int arm, COLORREF light, COLORREF dark) {
    const float thick = size * 0.36f, side = (size - thick) / 2, corner = size * 0.08f;
    const auto cross = [&](float grow, COLORREF color) {
        box(dc, x + side - grow, y - grow, thick + 2 * grow, size + 2 * grow, corner + grow, color);
        box(dc, x - grow, y + side - grow, size + 2 * grow, thick + 2 * grow, corner + grow, color);
    };
    cross(rim, DARK);
    cross(0, dark);
    const float length = side + thick * 0.08f, start = size - length;
    if (arm == 0) box(dc, x + side, y, thick, length, corner, light);
    if (arm == 1) box(dc, x + start, y + side, length, thick, corner, light);
    if (arm == 2) box(dc, x + side, y + start, thick, length, corner, light);
    if (arm == 3) box(dc, x, y + side, length, thick, corner, light);
}

// The shapes on a PlayStation controller's buttons, as outlines inside a disc of `size`.
enum class Shape { None, Cross, Circle, Square, Triangle };
void draw_shape(HDC dc, float x, float y, float size, Shape shape, COLORREF color) {
    const HPEN pen = CreatePen(PS_SOLID, whole(size * 0.095f), color); // wide pens have round ends
    const HGDIOBJ old_pen = SelectObject(dc, pen), old_brush = SelectObject(dc, GetStockObject(NULL_BRUSH));
    const float mx = x + size / 2, my = y + size / 2;
    const auto at = [&](float dx, float dy) { return POINT{whole(mx + dx * size), whole(my + dy * size)}; };
    const auto line = [&](std::initializer_list<POINT> points) { Polyline(dc, points.begin(), static_cast<int>(points.size())); };
    constexpr float R = 0.21f; // from the middle to an edge, as a part of the disc
    if (shape == Shape::Cross) { line({at(-R, -R), at(R, R)}); line({at(-R, R), at(R, -R)}); }
    if (shape == Shape::Square) line({at(-R, -R), at(R, -R), at(R, R), at(-R, R), at(-R, -R)});
    if (shape == Shape::Triangle) line({at(0, -0.28f), at(0.26f, 0.17f), at(-0.26f, 0.17f), at(0, -0.28f)});
    if (shape == Shape::Circle) { const POINT a = at(-0.24f, -0.24f), b = at(0.24f, 0.24f); Ellipse(dc, a.x, a.y, b.x + 1, b.y + 1); }
    SelectObject(dc, old_brush);
    SelectObject(dc, old_pen);
    DeleteObject(pen);
}

// Two rows: white, and below it gray for "pressed", like the game's DROP.
// arm: a D-pad direction, or -1 to show `name`, in a disc if `round`, else in a box like a key.
// shape: a PlayStation shape in a disc, instead of `name`.
// count: "BAG (2/3)", painted left of the word and white in both rows. Empty: no count.
// With an empty word there is only the count.
// `scale` is how many dots of the screen one unit has. False: Windows could not do it.
bool paint(const std::string& word_shown, const std::string& name, bool round, int arm, float scale, Picture& out, Shape shape = Shape::None, const std::string& count_shown = "") {
    round = round || shape != Shape::None;
    const float s = scale * SHARP;
    const std::wstring stow(word_shown.begin(), word_shown.end()), label(name.begin(), name.end()), count(count_shown.begin(), count_shown.end());
    const int row = whole(HEIGHT * scale);
    Canvas canvas(whole(420 * scale) * SHARP, row * 2 * SHARP);
    if (!canvas.dots) return false;
    const HDC dc = canvas.dc;
    const HFONT big = make_font(dc, CAPITALS * s), small_font = make_font(dc, (round ? 14.0f : 12.5f) * s);
    bool good = big && small_font;
    float right = 0, count_end = 0;
    if (good) {
        const HGDIOBJ old = SelectObject(dc, big);
        SetTextCharacterExtra(dc, whole(SPACING * s));
        const float word = stow.empty() ? 0 : text_width(dc, stow), counted = count.empty() ? 0 : text_width(dc, count);
        SelectObject(dc, small_font);
        SetTextCharacterExtra(dc, 0);
        const float letters = arm < 0 && shape == Shape::None ? text_width(dc, label) : 0;
        const float disc = DISC * s, rim = RIM * s, icon = round || arm >= 0 ? disc : (std::max)(disc, letters + 14 * s);
        const float margin = (EDGE + 1) * s;
        if (counted > 0) count_end = margin + counted + margin;
        const float left = counted > 0 ? margin + counted + BETWEEN * s : margin, icon_x = left + word + GAP * s;
        right = word > 0 ? icon_x + icon + rim + s : count_end;
        good = right > 0 && right <= static_cast<float>(canvas.width);
        for (int i = 0; i < canvas.width * canvas.height; ++i) canvas.dots[i] = 0xFF00FF; // KEY
        for (int state = 0; good && state < 2; ++state) {
            const float middle = (static_cast<float>(state * row) + static_cast<float>(row) / 2) * SHARP, top = middle - disc / 2;
            SelectObject(dc, big);
            SetTextCharacterExtra(dc, whole(SPACING * s));
            const float baseline = middle + CAPITALS * s / 2, edge = EDGE * s;
            const auto outlined = [&](float x, const std::wstring& text, COLORREF color) {
                for (const float dx : {-edge, 0.0f, edge}) for (const float dy : {-edge, 0.0f, edge}) write(dc, x + dx, baseline + dy, text, DARK);
                write(dc, x, baseline, text, color);
            };
            const COLORREF light = state ? PRESSED : WHITE;
            if (counted > 0) outlined(margin, count, WHITE);
            if (word <= 0) continue;
            outlined(left, stow, light);
            if (arm >= 0) { d_pad(dc, icon_x, top, disc, rim, arm, light, state ? PRESSED_ARM : ARM); continue; }
            const float corner = round ? disc / 2 : 5 * s;
            box(dc, icon_x - rim, top - rim, icon + 2 * rim, disc + 2 * rim, corner + rim, DARK);
            box(dc, icon_x, top, icon, disc, corner, light);
            if (shape != Shape::None) { draw_shape(dc, icon_x, top, disc, shape, INK); continue; }
            SelectObject(dc, small_font);
            SetTextCharacterExtra(dc, 0);
            write(dc, icon_x + (icon - letters) / 2, middle + (round ? 14.0f : 12.5f) * s / 2, label, INK);
        }
        GdiFlush(); // wait until Windows has finished painting
        SelectObject(dc, old);
    }
    if (big) DeleteObject(big);
    if (small_font) DeleteObject(small_font);
    if (!good) return false;

    out.width = whole(right) / SHARP + 1;
    out.height = row * 2;
    out.width = (std::min)(out.width, canvas.width / SHARP);
    out.count_width = (std::min)(whole(count_end) / SHARP, out.width);
    out.pixels.assign(static_cast<size_t>(out.width) * static_cast<size_t>(out.height) * 4, 0);
    for (int y = 0; y < out.height; ++y) for (int x = 0; x < out.width; ++x) {
        uint32_t red = 0, green = 0, blue = 0, count = 0;
        for (int i = 0; i < SHARP * SHARP; ++i) {
            const uint32_t dot = canvas.dots[(y * SHARP + i / SHARP) * canvas.width + x * SHARP + i % SHARP] & 0xFFFFFF;
            if (dot == 0xFF00FF) continue;
            red += dot >> 16; green += dot >> 8 & 0xFF; blue += dot & 0xFF; ++count;
        }
        if (!count) continue;
        auto* pixel = &out.pixels[(static_cast<size_t>(y) * static_cast<size_t>(out.width) + static_cast<size_t>(x)) * 4];
        pixel[0] = static_cast<uint8_t>(red / count);
        pixel[1] = static_cast<uint8_t>(green / count);
        pixel[2] = static_cast<uint8_t>(blue / count);
        pixel[3] = static_cast<uint8_t>(count * 255 / (SHARP * SHARP));
    }
    return true;
}
} // namespace wheel_picture
