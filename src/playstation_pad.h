// DualSense (PS5) and DualShock 4 (PS4) controllers, without extra software.
// XInput only knows Xbox controllers. A PlayStation controller is an ordinary USB or
// Bluetooth input device (HID): Windows hands us its raw report, a small byte array with
// every button in a fixed place. This file finds the controller, reads the newest report
// and turns it into the button flags CarryAll already uses for XInput.
// It only reads. Rumble, lights and the game's own input are not touched.
//
// Report layouts as documented by SDL (zlib) and VISE Menu (MIT); no code from them.
#pragma once

namespace playstation_pad {
constexpr uint32_t SONY = 0x054C;
bool dualsense(uint32_t product) { return product == 0x0CE6 || product == 0x0DF2; } // normal, Edge
bool dualshock(uint32_t product) { return product == 0x05C4 || product == 0x09CC; }

// Turns one report into XInput-style flags. False if it is not a report we know.
bool decode(uint32_t product, const uint8_t* report, size_t size, uint32_t& flags) {
    if (size < 10) return false;
    size_t buttons = 0, triggers = 0; // where they are in the report
    // DualSense over USB: 64 bytes. Bluetooth starts with a short report, which Windows
    // may pad to 78 bytes; it has the same order as the older DualShock 4.
    const bool short_report = dualshock(product) || size == 10 || size == 78;
    if (report[0] == 0x01 && short_report) { buttons = 5; triggers = 8; }
    else if (report[0] == 0x01) { buttons = 8; triggers = 5; }
    else if (report[0] == 0x31 && dualsense(product)) { buttons = 9; triggers = 6; }
    else if (report[0] == 0x11 && dualshock(product)) { buttons = 7; triggers = 10; }
    else return false;
    if (size < buttons + 2 || size < triggers + 2) return false;

    // The D-pad is one number, clockwise from 0 = up to 7 = up and left. 8 = not pressed.
    constexpr uint32_t up = XINPUT_GAMEPAD_DPAD_UP, down = XINPUT_GAMEPAD_DPAD_DOWN,
                       left = XINPUT_GAMEPAD_DPAD_LEFT, right = XINPUT_GAMEPAD_DPAD_RIGHT;
    constexpr uint32_t DPAD[8]{up, up | right, right, down | right, down, down | left, left, up | left};
    // One bit per button: the upper half of the first byte, then the second byte.
    constexpr uint32_t FIRST[4]{XINPUT_GAMEPAD_X /* square */, XINPUT_GAMEPAD_A /* cross */,
                                XINPUT_GAMEPAD_B /* circle */, XINPUT_GAMEPAD_Y /* triangle */};
    constexpr uint32_t SECOND[8]{XINPUT_GAMEPAD_LEFT_SHOULDER, XINPUT_GAMEPAD_RIGHT_SHOULDER, 0, 0, // L2, R2: see below
                                 XINPUT_GAMEPAD_BACK, XINPUT_GAMEPAD_START, XINPUT_GAMEPAD_LEFT_THUMB, XINPUT_GAMEPAD_RIGHT_THUMB};
    const uint8_t first = report[buttons], second = report[buttons + 1];
    flags = (first & 0x0F) < 8 ? DPAD[first & 0x0F] : 0;
    for (int bit = 0; bit < 4; ++bit) if (first & (0x10 << bit)) flags |= FIRST[bit];
    for (int bit = 0; bit < 8; ++bit) if (second & (1 << bit)) flags |= SECOND[bit];
    // How far a trigger is pulled, 0 to 255. The same limit as for an Xbox controller.
    if (report[triggers] >= XINPUT_GAMEPAD_TRIGGER_THRESHOLD) flags |= PadLT;
    if (report[triggers + 1] >= XINPUT_GAMEPAD_TRIGGER_THRESHOLD) flags |= PadRT;
    return true;
}

struct State {
    HANDLE device{INVALID_HANDLE_VALUE}, event{};
    OVERLAPPED read{};       // Windows writes here while a read is running, so it must stay in place
    bool reading{};
    uint32_t product{}, flags{};
    DWORD size{};            // length of one report
    std::array<uint8_t, 1024> report{};
    bool understood{}, said_unknown{}, said_locked{};
    Clock::time_point next_scan{};
} state;

void close() {
    if (state.device != INVALID_HANDLE_VALUE) {
        if (state.reading) { // stop the running read before its memory goes away
            DWORD bytes{};
            CancelIoEx(state.device, &state.read);
            GetOverlappedResult(state.device, &state.read, &bytes, TRUE);
        }
        CloseHandle(state.device);
    }
    if (state.event) CloseHandle(state.event);
    state = {};
}

bool open(const wchar_t* path, uint32_t product) {
    const HANDLE device = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr,
                                      OPEN_EXISTING, FILE_FLAG_OVERLAPPED, nullptr);
    if (device == INVALID_HANDLE_VALUE) {
        if (!state.said_locked) log(("[CarryAll] PlayStation controller found, but Windows did not open it (error " +
                                     std::to_string(GetLastError()) + ")").c_str());
        state.said_locked = true;
        return false;
    }
    PHIDP_PREPARSED_DATA data{};
    HIDP_CAPS caps{};
    const bool known = HidD_GetPreparsedData(device, &data) && HidP_GetCaps(data, &caps) == HIDP_STATUS_SUCCESS;
    if (data) HidD_FreePreparsedData(data);
    const HANDLE event = known && caps.InputReportByteLength >= 10 && caps.InputReportByteLength <= state.report.size()
        ? CreateEventW(nullptr, TRUE, FALSE, nullptr) : nullptr;
    if (!event) { CloseHandle(device); return false; }
    state = {};
    state.device = device;
    state.event = event;
    state.product = product;
    state.size = caps.InputReportByteLength;
    log(("[CarryAll] PlayStation controller connected: " + std::string(dualsense(product) ? "DualSense" : "DualShock 4") +
         ", reports of " + std::to_string(state.size) + " bytes").c_str());
    return true;
}

// Windows keeps a list of all input devices, so this is quick even without a controller.
// True if it found one. only_look: do not open it.
bool scan(bool only_look = false) {
    UINT count{};
    if (GetRawInputDeviceList(nullptr, &count, sizeof(RAWINPUTDEVICELIST)) != 0 || !count || count > 256) return false;
    std::vector<RAWINPUTDEVICELIST> list(count);
    const UINT found = GetRawInputDeviceList(list.data(), &count, sizeof(RAWINPUTDEVICELIST));
    if (found == static_cast<UINT>(-1)) return false;
    for (UINT i = 0; i < found; ++i) {
        if (list[i].dwType != RIM_TYPEHID) continue;
        RID_DEVICE_INFO info{};
        info.cbSize = sizeof(info);
        UINT size = sizeof(info);
        if (GetRawInputDeviceInfoW(list[i].hDevice, RIDI_DEVICEINFO, &info, &size) == static_cast<UINT>(-1)) continue;
        const uint32_t product = info.hid.dwProductId;
        // Page 1, usage 5: the gamepad part. A controller also has audio and other parts.
        if (info.hid.dwVendorId != SONY || info.hid.usUsagePage != 1 || info.hid.usUsage != 5 ||
            !(dualsense(product) || dualshock(product))) continue;
        if (only_look) return true;
        std::array<wchar_t, 512> path{};
        size = static_cast<UINT>(path.size() - 1);
        const UINT length = GetRawInputDeviceInfoW(list[i].hDevice, RIDI_DEVICENAME, path.data(), &size);
        if (length == static_cast<UINT>(-1) || !length) continue;
        if (open(path.data(), product)) return true;
    }
    return false;
}
// Also true if another tool shows this controller to the game as an Xbox one.
bool connected() { return state.device != INVALID_HANDLE_VALUE || scan(true); }

// The buttons held right now. False without a controller.
bool buttons(Clock::time_point now, uint32_t& flags) {
    if (state.device == INVALID_HANDLE_VALUE) {
        if (now < state.next_scan) return false;
        state.next_scan = now + std::chrono::seconds(2);
        scan();
        if (state.device == INVALID_HANDLE_VALUE) return false;
    }
    // The controller sends hundreds of reports a second and Windows queues them. Read until
    // the queue is empty; the newest one counts. Nothing here waits.
    for (int i = 0; i < 64; ++i) {
        DWORD bytes{};
        bool done;
        if (state.reading) done = GetOverlappedResult(state.device, &state.read, &bytes, FALSE);
        else {
            state.read = {};
            state.read.hEvent = state.event;
            done = ReadFile(state.device, state.report.data(), state.size, nullptr, &state.read) &&
                   GetOverlappedResult(state.device, &state.read, &bytes, FALSE);
        }
        if (!done) {
            const DWORD error = GetLastError();
            state.reading = error == ERROR_IO_PENDING || error == ERROR_IO_INCOMPLETE;
            if (state.reading) break; // nothing new yet
            close();
            state.next_scan = now + std::chrono::seconds(2);
            log("[CarryAll] PlayStation controller disconnected");
            return false;
        }
        state.reading = false;
        uint32_t held{};
        if (decode(state.product, state.report.data(), bytes, held)) {
            state.flags = held;
            if (!state.understood) log("[CarryAll] PlayStation controller works: first report read");
            state.understood = true;
        } else if (!state.said_unknown) {
            state.said_unknown = true;
            log(("[CarryAll] PlayStation controller sent an unknown report: type " + std::to_string(state.report[0]) +
                 ", " + std::to_string(bytes) + " bytes").c_str());
        }
    }
    flags = state.flags;
    return true;
}
} // namespace playstation_pad
