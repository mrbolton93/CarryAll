// Mock of the few HID calls playstation_pad.h uses.
#pragma once
#include "windows.h"
using PHIDP_PREPARSED_DATA=void*;
struct HIDP_CAPS {unsigned short InputReportByteLength{};};
constexpr LONG HIDP_STATUS_SUCCESS=0x110000;
inline int HidD_GetPreparsedData(HANDLE,PHIDP_PREPARSED_DATA* out){*out=reinterpret_cast<void*>(5);return 1;}
inline int HidD_FreePreparsedData(PHIDP_PREPARSED_DATA){return 1;}
inline LONG HidP_GetCaps(PHIDP_PREPARSED_DATA,HIDP_CAPS* caps){caps->InputReportByteLength=static_cast<unsigned short>(mock_hid.length);return HIDP_STATUS_SUCCESS;}
