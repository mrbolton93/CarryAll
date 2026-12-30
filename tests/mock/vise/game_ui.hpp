// Synthetic mock of the few game UI calls CarryAll uses. Not the VISE SDK.
#pragma once
#include <vise.h>
struct vise_gameui_prompt_stack_v1{uint32_t size,count,truncated,reserved,hashes[16];};
struct vise_gameui_api_v1{
    uint32_t size,version;void* ctx;
    int(*picture_rgba)(void*,const char*,uint32_t,uint32_t,const uint8_t*,size_t,uint64_t*);
    int(*prompt_stack_snapshot)(void*,uint32_t,vise_gameui_prompt_stack_v1*);
};
