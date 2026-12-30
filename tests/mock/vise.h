// Synthetic mock API, limited to what this test uses. Not the VISE SDK.
#pragma once
#include <cstddef>
#include <cstdint>
#define VISE_CALL
#define VISE_PLUGIN_ENTRY extern "C" int vise_plugin_init
#define VISE_PLUGIN_SHUTDOWN extern "C" void vise_plugin_shutdown
#define VISE_NATIVE_MAX_ARGS 32
enum {VISE_OK,VISE_ERR_INVALID_ARG,VISE_ERR_ABI_MISMATCH,VISE_ERR_NOT_SUPPORTED,VISE_ERR_ALREADY_REGISTERED};
enum {VISE_LOG_INFO};
using vise_status_t=int;
struct vise_str_view_t{const char* data;size_t size;};
struct vise_handle_t{uint64_t id;};
struct vise_native_ctx_v1{uint32_t size,arg_count,return_count,flags;uint64_t args[32],returns[16];};
struct vise_plugin_info_v1{uint32_t size;uint16_t abi_major,abi_minor;vise_str_view_t name,version,author;};
struct vise_target_image_info_v1{uint32_t size,coff_timestamp;uint64_t base_address,image_size;vise_str_view_t build;};
enum {VISE_TEXT_ALIGN_LEFT,VISE_TEXT_ALIGN_CENTER};
enum {VISE_TEXT_WEIGHT_REGULAR,VISE_TEXT_WEIGHT_SEMIBOLD,VISE_TEXT_WEIGHT_BOLD};
struct vise_draw_api_v1{
    uint32_t size;void* ctx;float viewport_width,viewport_height;
    void(*draw_rect)(void*,float,float,float,float,float,float,float,float,float);
    void(*draw_text_px)(void*,float,float,vise_str_view_t,float,int32_t,float,float,float,float,int32_t);
    void(*measure_text_px)(void*,vise_str_view_t,float,int32_t,float*,float*);
};
using vise_hud_fn=void(*)(void*,const vise_draw_api_v1*);
struct vise_host_api_v1{
    uint32_t size;uint16_t abi_major,abi_minor;void* ctx;
    void(*log)(void*,int,vise_str_view_t);
    int(*register_tick)(void*,void(*)(void*,double),void*,vise_handle_t*);
    int(*unregister_tick)(void*,vise_handle_t);
    void* query_capability;void* register_ui;void* unregister_ui;
    int(*invoke_native)(void*,uint64_t,vise_native_ctx_v1*);
    void* invoke_interface;
    int(*resolve_native_name)(void*,vise_str_view_t,uint64_t*);
    int(*is_menu_open)(void*,int32_t*);
    int(*target_image)(void*,vise_target_image_info_v1*);
    int(*register_hud)(void*,vise_hud_fn,void*,vise_handle_t*);
    int(*unregister_hud)(void*,vise_handle_t);
};
