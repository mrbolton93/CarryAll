// Mock test for src/playstation_pad.h: report layouts, reading, plugging in and out.
#include "../../src/CarryAll.cpp"
#undef NDEBUG
#include <cassert>
#include <iostream>
#include <sstream>

using Report=std::vector<uint8_t>;
constexpr uint32_t DEFAULT_COMBO=PadLT|XINPUT_GAMEPAD_DPAD_DOWN;
static std::string logged;
static Report make(size_t size,uint8_t type,size_t buttons,size_t triggers,uint8_t first,uint8_t second,uint8_t l2,uint8_t r2){
    Report r(size);r[0]=type;r[buttons]=first;r[buttons+1]=second;r[triggers]=l2;r[triggers+1]=r2;return r;
}
static Report usb(uint8_t first,uint8_t second=0,uint8_t l2=0,uint8_t r2=0){return make(64,0x01,8,5,first,second,l2,r2);}
static uint32_t read(uint32_t product,const Report& r){
    uint32_t flags=0xFFFFFFFF;assert(playstation_pad::decode(product,r.data(),r.size(),flags));return flags;
}
static Clock::time_point now{};
static bool pressed(){now+=std::chrono::seconds(3);return controller_pressed(now);}

int main(){
    // Every layout gives the same buttons. 4 = D-pad down, 8 = D-pad not pressed.
    assert(read(0x0CE6,usb(4,0x04,255))==DEFAULT_COMBO);                                // DualSense, USB
    assert(read(0x0DF2,usb(4,0x04,255))==DEFAULT_COMBO);                                // DualSense Edge
    assert(read(0x0CE6,make(78,0x31,9,6,4,0x04,255,0))==DEFAULT_COMBO);                 // DualSense, Bluetooth
    for(size_t size:{10u,78u})assert(read(0x0CE6,make(size,0x01,5,8,4,0x04,255,0))==DEFAULT_COMBO); // short report
    for(uint32_t product:{0x05C4u,0x09CCu}){
        assert(read(product,make(64,0x01,5,8,4,0x04,255,0))==DEFAULT_COMBO);            // DualShock 4, USB
        assert(read(product,make(547,0x11,7,10,4,0x04,255,0))==DEFAULT_COMBO);          // DualShock 4, Bluetooth
    }
    // Each button alone, the D-pad in all directions, and the trigger limit.
    const uint32_t face[]{XINPUT_GAMEPAD_X,XINPUT_GAMEPAD_A,XINPUT_GAMEPAD_B,XINPUT_GAMEPAD_Y};
    for(int i=0;i<4;++i)assert(read(0x0CE6,usb(static_cast<uint8_t>(8|(0x10<<i))))==face[i]);
    const uint32_t other[]{XINPUT_GAMEPAD_LEFT_SHOULDER,XINPUT_GAMEPAD_RIGHT_SHOULDER,0,0,XINPUT_GAMEPAD_BACK,XINPUT_GAMEPAD_START,XINPUT_GAMEPAD_LEFT_THUMB,XINPUT_GAMEPAD_RIGHT_THUMB};
    for(int i=0;i<8;++i)assert(read(0x0CE6,usb(8,static_cast<uint8_t>(1<<i)))==other[i]);
    const uint32_t pad[]{1,1|8,8,2|8,2,2|4,4,1|4,0};
    for(uint8_t i=0;i<9;++i)assert(read(0x0CE6,usb(i))==pad[i]);
    assert(read(0x0CE6,usb(8,0,29,29))==0&&read(0x0CE6,usb(8,0,30,30))==(PadLT|PadRT));
    // Unknown or cut-off reports are refused.
    uint32_t flags{};Report bad(64);bad[0]=0x05;
    assert(!playstation_pad::decode(0x0CE6,bad.data(),bad.size(),flags));
    bad[0]=0x01;assert(!playstation_pad::decode(0x0CE6,bad.data(),9,flags));
    bad[0]=0x31;assert(!playstation_pad::decode(0x09CC,bad.data(),bad.size(),flags)&&!playstation_pad::decode(0x0CE6,bad.data(),10,flags));

    // Through CarryAll's own controller check, without XInput at all.
    local_log_path=fs::path("pad.log");
    assert(!pressed()&&mock_hid.scans==1&&mock_hid.open==0);
    mock_hid.plugged=true;assert(!pressed()&&mock_hid.open==1);
    mock_hid.queue={usb(8),usb(4),usb(4,0x04,255)};assert(pressed());                   // the newest report counts
    assert(pressed());                                                                 // no new report: still held
    mock_hid.queue={usb(4)};assert(!pressed());
    mock_hid.queue={usb(4,0x04,255)};assert(pressed());
    mock_hid.plugged=false;assert(!pressed()&&mock_hid.open==0&&mock_hid.events==0);    // unplugged: nothing stays held
    mock_hid.plugged=true;mock_hid.queue={};assert(!pressed()&&mock_hid.open==1);       // and back
    close_controller();assert(mock_hid.open==0&&mock_hid.events==0&&!mock_hid.waiting); // a running read is stopped
    // Never: another maker, another part of the controller, or one that Windows does not open.
    mock_hid.vendor=0x045E;assert(!pressed()&&mock_hid.open==0);mock_hid.vendor=0x054C;
    mock_hid.usage=1;assert(!pressed()&&mock_hid.open==0);mock_hid.usage=5;
    mock_hid.locked=true;assert(!pressed()&&!pressed()&&mock_hid.open==0);mock_hid.locked=false;
    // An XInput controller comes first, so one press never counts twice.
    const int scans=mock_hid.scans;
    xinput_get_state=[](DWORD slot,XINPUT_STATE* out)->DWORD{*out={};return slot?1167u:ERROR_SUCCESS;};
    mock_hid.queue={usb(4,0x04,255)};assert(!pressed()&&pad_index==0&&mock_hid.scans==scans);
    // STOW's buttons. Auto also notices a controller that Steam Input shows as an Xbox one.
    assert(settings.button_style==ButtonStyle::Auto&&show_playstation_buttons()&&mock_hid.open==0);
    mock_hid.vendor=0x045E;assert(!show_playstation_buttons());mock_hid.vendor=0x054C;
    mock_hid.plugged=false;assert(!show_playstation_buttons());
    assert(apply_value(settings,"CONTROLLER","BUTTONSTYLE","playstation")&&show_playstation_buttons());
    mock_hid.plugged=true;assert(apply_value(settings,"CONTROLLER","BUTTONSTYLE","Xbox")&&!show_playstation_buttons());
    assert(!apply_value(settings,"CONTROLLER","BUTTONSTYLE","Nintendo")&&settings.button_style==ButtonStyle::Xbox);
    settings.controller.timing.enabled=false;pad_index=-1;const int scans_after=mock_hid.scans;assert(!pressed()&&mock_hid.scans==scans_after);
    std::ifstream file(local_log_path);std::stringstream text;text<<file.rdbuf();logged=text.str();
    for(const char* line:{"controller connected: DualSense, reports of 64 bytes","first report read","controller disconnected","did not open it (error 5)"})
        assert(logged.find(line)!=std::string::npos);
    std::cout<<"PASS PlayStation controller test\n";
}
