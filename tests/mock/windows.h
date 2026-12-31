// Minimal synthetic Win32 interface for mock tests ONLY, not a Windows SDK.
#pragma once
#include <cstdint>
#include <cwchar>
#define VK_CONTROL 17
#define VK_RBUTTON 2
#define VK_SHIFT 16
#define VK_MENU 18
#define VK_F1 112
#define VK_SPACE 32
#define VK_TAB 9
#define VK_HOME 36
#define VK_END 35
#define VK_PRIOR 33
#define VK_NEXT 34
#define VK_INSERT 45
#define VK_DELETE 46
#define VK_UP 38
#define VK_DOWN 40
#define VK_LEFT 37
#define VK_RIGHT 39
#define WINAPI
using HMODULE=void*;
using LPCWSTR=const wchar_t*;
using DWORD=uint32_t;
using UINT=unsigned int;
constexpr DWORD GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS=4,GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT=2;
constexpr DWORD LOAD_LIBRARY_SEARCH_SYSTEM32=0x800,ERROR_SUCCESS=0;
using FARPROC=void(*)();
inline int GetModuleHandleExW(DWORD,LPCWSTR,HMODULE* out){*out=reinterpret_cast<void*>(1);return 1;}
inline DWORD GetModuleFileNameW(HMODULE,wchar_t* out,DWORD n) {
    constexpr auto path=L"./CarryAll.asi";
    auto sz=static_cast<DWORD>(std::wcslen(path));
    if(n<=sz)return n;
    std::wmemcpy(out,path,sz+1);return sz;
}
inline UINT GetSystemDirectoryW(wchar_t* out,UINT n){
    constexpr auto path=L"/tmp";
    auto sz=static_cast<UINT>(std::wcslen(path));
    if(n<=sz)return sz+1;
    std::wmemcpy(out,path,sz+1);return sz;
}
inline HMODULE LoadLibraryExW(LPCWSTR,void*,DWORD){return nullptr;}
// A pretend VISE Menu for settings_menu tests. Not loaded by default.
inline HMODULE mock_menu_module=nullptr;
inline FARPROC mock_menu_export=nullptr;
// The same for VISE's game UI table (two_guns.cpp).
inline HMODULE mock_core_module=nullptr;
inline FARPROC mock_core_export=nullptr;
inline HMODULE GetModuleHandleW(LPCWSTR name){return std::wcscmp(name,L"vise-menu.asi")==0?mock_menu_module:std::wcscmp(name,L"vise_core.dll")==0?mock_core_module:nullptr;}
inline FARPROC GetProcAddress(HMODULE module,const char*){return module&&module==mock_menu_module?mock_menu_export:module&&module==mock_core_module?mock_core_export:nullptr;}
inline int FreeLibrary(HMODULE){return 1;}
inline bool mock_keys[256]{};
inline short GetAsyncKeyState(int key){return key>=0&&key<256&&mock_keys[key]?static_cast<short>(0x8000):0;}
struct SYSTEMTIME {unsigned short wYear{},wMonth{},wDayOfWeek{},wDay{},wHour{},wMinute{},wSecond{},wMilliseconds{};};
inline void GetLocalTime(SYSTEMTIME* out){*out={2026,12,0,27,13,14,15,123};}

// One fake HID device for playstation_pad.h: reports wait in a queue, like in Windows.
#include <cstring>
#include <deque>
#include <string>
#include <vector>
using HANDLE=void*;
using LONG=int32_t;
constexpr int TRUE=1,FALSE=0;
inline HANDLE const INVALID_HANDLE_VALUE=reinterpret_cast<HANDLE>(-1);
constexpr DWORD GENERIC_READ=0x80000000,FILE_SHARE_READ=1,FILE_SHARE_WRITE=2,OPEN_EXISTING=3,FILE_FLAG_OVERLAPPED=0x40000000;
constexpr DWORD ERROR_ACCESS_DENIED=5,ERROR_IO_INCOMPLETE=996,ERROR_IO_PENDING=997,ERROR_DEVICE_NOT_CONNECTED=1167;
constexpr DWORD RIM_TYPEKEYBOARD=1,RIM_TYPEHID=2;
constexpr UINT RIDI_DEVICENAME=0x20000007,RIDI_DEVICEINFO=0x2000000b;
struct OVERLAPPED {HANDLE hEvent{};};
struct RAWINPUTDEVICELIST {HANDLE hDevice{};DWORD dwType{};};
struct RID_DEVICE_INFO {DWORD cbSize{},dwType{};struct {DWORD dwVendorId{},dwProductId{},dwVersionNumber{};unsigned short usUsagePage{},usUsage{};} hid;};
struct MockHid {
    bool plugged=false,locked=false;
    DWORD vendor=0x054C,product=0x0CE6,length=64,error=0;
    unsigned short usage=5;
    std::deque<std::vector<uint8_t>> queue;
    void* waiting=nullptr;               // the buffer of a read that is still running
    int open=0,events=0,scans=0;
};
inline MockHid mock_hid;
inline DWORD GetLastError(){return mock_hid.error;}
inline UINT GetRawInputDeviceList(RAWINPUTDEVICELIST* list,UINT* count,UINT){
    if(!list){++mock_hid.scans;*count=2;return 0;}
    list[0]={reinterpret_cast<HANDLE>(1),RIM_TYPEKEYBOARD};
    if(!mock_hid.plugged)return 1;
    list[1]={reinterpret_cast<HANDLE>(2),RIM_TYPEHID};return 2;
}
inline UINT GetRawInputDeviceInfoW(HANDLE device,UINT what,void* out,UINT* size){
    if(device!=reinterpret_cast<HANDLE>(2))return static_cast<UINT>(-1);
    if(what==RIDI_DEVICENAME){std::wcscpy(static_cast<wchar_t*>(out),L"pad");return 4;}
    auto& info=*static_cast<RID_DEVICE_INFO*>(out);
    info.hid.dwVendorId=mock_hid.vendor;info.hid.dwProductId=mock_hid.product;info.hid.usUsagePage=1;info.hid.usUsage=mock_hid.usage;
    return *size;
}
inline HANDLE CreateFileW(LPCWSTR,DWORD,DWORD,void*,DWORD,DWORD,HANDLE){
    if(mock_hid.locked){mock_hid.error=ERROR_ACCESS_DENIED;return INVALID_HANDLE_VALUE;}
    ++mock_hid.open;return reinterpret_cast<HANDLE>(3);
}
inline HANDLE CreateEventW(void*,int,int,LPCWSTR){++mock_hid.events;return reinterpret_cast<HANDLE>(4);}
inline int CloseHandle(HANDLE h){--(h==reinterpret_cast<HANDLE>(4)?mock_hid.events:mock_hid.open);return 1;}
inline int CancelIoEx(HANDLE,OVERLAPPED*){mock_hid.waiting=nullptr;return 1;}
inline int GetOverlappedResult(HANDLE,OVERLAPPED*,DWORD* bytes,int wait){
    if(wait)return 0;
    if(!mock_hid.plugged){mock_hid.error=ERROR_DEVICE_NOT_CONNECTED;return 0;}
    if(mock_hid.queue.empty()){mock_hid.error=ERROR_IO_INCOMPLETE;return 0;}
    std::memcpy(mock_hid.waiting,mock_hid.queue.front().data(),mock_hid.queue.front().size());
    *bytes=static_cast<DWORD>(mock_hid.queue.front().size());mock_hid.queue.pop_front();mock_hid.waiting=nullptr;return 1;
}
inline int ReadFile(HANDLE,void* out,DWORD size,DWORD*,OVERLAPPED*){
    if(!mock_hid.plugged){mock_hid.error=ERROR_DEVICE_NOT_CONNECTED;return 0;}
    if(size!=mock_hid.length)return mock_hid.error=87,0;
    mock_hid.waiting=out;if(!mock_hid.queue.empty())return 1;
    mock_hid.error=ERROR_IO_PENDING;return 0;
}

// Just enough of GDI for wheel_picture.h: boxes really paint, letters are plain bars.
using HDC=struct MockDc*;using HGDIOBJ=void*;using HBITMAP=void*;using HBRUSH=void*;using HFONT=void*;using COLORREF=uint32_t;
constexpr COLORREF RGB(int r,int g,int b){return static_cast<COLORREF>(r|g<<8|b<<16);}
struct BITMAPINFOHEADER{DWORD biSize{};LONG biWidth{},biHeight{};unsigned short biPlanes{},biBitCount{};};
struct BITMAPINFO{BITMAPINFOHEADER bmiHeader{};};
struct SIZE{LONG cx{},cy{};};struct POINT{LONG x{},y{};};
struct GLYPHMETRICS{UINT gmBlackBoxX{},gmBlackBoxY{};POINT gmptGlyphOrigin{};short gmCellIncX{},gmCellIncY{};};
struct FIXED{unsigned short fract{};short value{};};struct MAT2{FIXED eM11{},eM12{},eM21{},eM22{};};
constexpr int DIB_RGB_COLORS=0,TRANSPARENT=1,TA_LEFT=0,TA_BASELINE=24,NULL_PEN=8,NULL_BRUSH=5,PS_SOLID=0,FW_BOLD=700,DEFAULT_CHARSET=1,OUT_TT_PRECIS=4,CLIP_DEFAULT_PRECIS=0,NONANTIALIASED_QUALITY=3,DEFAULT_PITCH=0,FF_SWISS=32;
constexpr UINT GGO_METRICS=0;constexpr DWORD GDI_ERROR=0xFFFFFFFF;
struct MockObject{int kind{};COLORREF color{};int size{};}; // kind: 1 brush, 2 font
struct MockDc{std::vector<uint32_t> dots;int w{},h{};MockObject brush{},font{};COLORREF ink{};};
inline bool mock_gdi_fails=false;inline int mock_gdi_objects=0;
inline HDC CreateCompatibleDC(HDC){if(mock_gdi_fails)return nullptr;++mock_gdi_objects;return new MockDc;}
inline int DeleteDC(HDC dc){--mock_gdi_objects;delete dc;return 1;}
inline HBITMAP CreateDIBSection(HDC dc,const BITMAPINFO* i,UINT,void** out,HANDLE,DWORD){
    dc->w=i->bmiHeader.biWidth;dc->h=-i->bmiHeader.biHeight;dc->dots.assign(static_cast<size_t>(dc->w)*static_cast<size_t>(dc->h),0);
    *out=dc->dots.data();++mock_gdi_objects;return new MockObject;
}
inline HGDIOBJ SelectObject(HDC dc,HGDIOBJ o){
    static MockObject other;auto* m=static_cast<MockObject*>(o);
    if(m&&m->kind==1)dc->brush=*m;
    if(m&&m->kind==2)dc->font=*m;
    return &other;
}
inline int DeleteObject(HGDIOBJ o){--mock_gdi_objects;delete static_cast<MockObject*>(o);return 1;}
inline HGDIOBJ GetStockObject(int){static MockObject none;return &none;}
inline int SetBkMode(HDC,int){return 1;}inline UINT SetTextAlign(HDC,UINT){return 0;}inline int SetTextCharacterExtra(HDC,int){return 0;}inline int GdiFlush(){return 1;}
inline COLORREF SetTextColor(HDC dc,COLORREF c){dc->ink=c;return 0;}
inline HBRUSH CreateSolidBrush(COLORREF c){++mock_gdi_objects;return new MockObject{1,c,0};}
using HPEN=void*;inline int mock_shapes=0; // shapes are only counted
inline HPEN CreatePen(int,int,COLORREF c){++mock_gdi_objects;return new MockObject{3,c,0};}
inline int Polyline(HDC,const POINT*,int n){mock_shapes+=n;return 1;}
inline int Ellipse(HDC,int,int,int,int){mock_shapes+=100;return 1;}
inline HFONT CreateFontW(int h,int,int,int,int,DWORD,DWORD,DWORD,int,int,int,int,int,LPCWSTR){++mock_gdi_objects;return new MockObject{2,0,-h};}
inline DWORD GetGlyphOutlineW(HDC dc,UINT,UINT,GLYPHMETRICS* g,DWORD,void*,const MAT2*){g->gmBlackBoxY=static_cast<UINT>(dc->font.size*7/10);return 0;}
inline int GetTextExtentPoint32W(HDC dc,LPCWSTR,int n,SIZE* s){s->cx=dc->font.size*n/2;return 1;}
inline void mock_fill(HDC dc,int l,int t,int r,int b,COLORREF c){
    const uint32_t dot=(c&0xFF)<<16|(c&0xFF00)|c>>16;
    for(int y=t<0?0:t;y<b&&y<dc->h;++y)for(int x=l<0?0:l;x<r&&x<dc->w;++x)dc->dots[static_cast<size_t>(y)*static_cast<size_t>(dc->w)+static_cast<size_t>(x)]=dot;
}
inline int RoundRect(HDC dc,int l,int t,int r,int b,int,int){mock_fill(dc,l,t,r-1,b-1,dc->brush.color);return 1;}
inline int TextOutW(HDC dc,int x,int y,LPCWSTR,int n){mock_fill(dc,x,y-dc->font.size*7/10,x+dc->font.size*n/2,y,dc->ink);return 1;}
