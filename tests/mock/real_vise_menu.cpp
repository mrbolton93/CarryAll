// Optional: runs settings_menu.cpp against VISE Menu's own list of rows instead of the
// pretend one. Needs a copy of the VISE source; see docs/DEVELOPMENT.md. No VISE code is
// stored here. It checks the function table and the rows, not how the menu looks.
#include "plugin_menu_registry.hpp"
#include <cstdlib>
#include <iostream>
using namespace vise_menu;
static PluginMenuRegistry& menu(){return global_plugin_menu_registry();}
static ExtItemSnapshot row(const std::string& label){
    for(const auto& item:menu().snapshot_items("carryall"))if(item.label==label)return item;
    std::cerr<<"no row "<<label<<"\n";std::abort();
}
extern "C" const void* real_menu_table(){return global_plugin_menu_ext_v1();}
extern "C" bool real_menu_press(const char* label,int value){
    const auto item=row(label); // the same calls as Trainer::make_extension_row
    if(item.kind==ExtItemKind::Toggle)return menu().invoke_toggle(item.handle,value!=0);
    if(item.kind==ExtItemKind::List)(void)menu().set_list_index(item.handle,value);
    else (void)menu().set_int(item.handle,value);
    return menu().notify_int(item.handle,value);
}
extern "C" int real_menu_value(const char* label){const auto item=row(label);return item.kind==ExtItemKind::Toggle?item.toggle_state:item.int_value;}
extern "C" bool real_menu_visible(const char* label){
    for(const auto& item:menu().snapshot_items("carryall"))if(item.label==label)return true;
    return false;
}
extern "C" const char* real_menu_text(const char* label){static std::string text;text=row(label).info_text;return text.c_str();}
extern "C" int real_menu_rows(){for(const auto& page:menu().snapshot_submenus())if(page.page_id=="carryall")return static_cast<int>(page.item_count);return 0;}
extern "C" int real_menu_option(const char* label,const char* option){
    const auto item=row(label);
    for(size_t i=0;i<item.options.size();++i)if(item.options[i]==option)return static_cast<int>(i);
    return -1;
}
extern "C" void real_menu_forget(){for(const auto& page:menu().snapshot_submenus())(void)menu().unregister_submenu(page.handle);}
