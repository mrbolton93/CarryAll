// Minimal synthetic Win32 interface for mock tests ONLY, not a Windows SDK.
#pragma once
#include <cstdint>
#include <cwchar>
#define VK_CONTROL 17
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
inline FARPROC GetProcAddress(HMODULE,const char*){return nullptr;}
inline int FreeLibrary(HMODULE){return 1;}
inline bool mock_keys[256]{};
inline short GetAsyncKeyState(int key){return key>=0&&key<256&&mock_keys[key]?static_cast<short>(0x8000):0;}
struct SYSTEMTIME {unsigned short wYear{},wMonth{},wDayOfWeek{},wDay{},wHour{},wMinute{},wSecond{},wMilliseconds{};};
inline void GetLocalTime(SYSTEMTIME* out){*out={2026,12,0,27,13,14,15,123};}
