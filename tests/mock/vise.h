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
struct vise_str_view_t{const char* data;size_t size;};
struct vise_handle_t{uint64_t id;};
struct vise_native_ctx_v1{uint32_t size,arg_count,return_count,flags;uint64_t args[32],returns[16];};
struct vise_plugin_info_v1{uint32_t size;uint16_t abi_major,abi_minor;vise_str_view_t name,version,author;};
struct vise_target_image_info_v1{uint32_t size,coff_timestamp;uint64_t base_address,image_size;vise_str_view_t build;};
struct vise_host_api_v1{
    uint32_t size;uint16_t abi_major,abi_minor;void* ctx;
    void(*log)(void*,int,vise_str_view_t);
    int(*register_tick)(void*,void(*)(void*,double),void*,vise_handle_t*);
    int(*unregister_tick)(void*,vise_handle_t);
    void* query_capability;void* register_ui;void* unregister_ui;
    int(*invoke_native)(void*,uint64_t,vise_native_ctx_v1*);
    void* invoke_interface;
    int(*resolve_native_name)(void*,vise_str_view_t,uint64_t*);
    void* is_menu_open;
    int(*target_image)(void*,vise_target_image_info_v1*);
};
