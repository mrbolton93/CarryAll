// Offline tests for two long guns per bag, stowing from the weapon wheel and the wheel probe.
// A small pretend game moves guns between the hand (0), the back (9) and the off hand (10).
// Synthetic only: nothing here shows what the real game does.
#define CARRYALL_TEST_BUILD
#include "CarryAll.cpp"
#include <cassert>
#include <iostream>
#include <sstream>

// ---- The pretend game ----
enum : uint32_t { ROOT=1, LUCIA=2, RIFLE=3, BAGS=4, BAG=5, SHOTGUN=6, PISTOL=7, OTHER_BAG=8, THIRD=9, JASON=10 };
static std::map<uint32_t,Record> records;
static std::map<uint32_t,std::vector<uint32_t>> children;
static std::map<uint32_t,uint32_t> place; // attach point -> gun
static bool visible[21];
static float turn_x=0,turn_y=0,other_stick=0; // the game's own stick controls; y: down is plus
static int stick_calls=0;static bool stick_fails=false;
static bool wheel_down=false,in_vehicle=false,holstering=false,visibility_fails=false,longarm_call=true;
static uint32_t inventory_now=LUCIA_INVENTORY,longarm_calls=0,control_calls=0,draws=0;
static std::map<uint64_t,std::string> names;
static std::string logged;

static void write32(Record& r,size_t offset,uint32_t value){std::memcpy(r.bytes.data()+offset,&value,4);}
static void set_children(uint32_t parent,std::vector<uint32_t> list){
    write32(records[parent],0x38,static_cast<uint32_t>(list.size()));children[parent]=std::move(list);
}
static void add(uint32_t id,uint32_t parent,uint32_t hash,uint32_t slot){
    Record r{};write32(r,0,id);write32(r,0x10,hash);write32(r,0x14,parent);write32(r,0x24,slot);records[id]=r;
    if(parent){auto list=children[parent];list.push_back(id);set_children(parent,list);}
}
static uint32_t point_of(uint32_t gun){for(const auto& [point,id]:place)if(id==gun)return point;return 99;}
// Like the live log of 2026-12-27: the gun from the hand takes the back, or the off hand if the back is taken.
static void put_away(){
    if(!place.count(0))return;
    const auto gun=place[0];place.erase(0);
    if(gun==PISTOL)place[2]=gun;
    else place[place.count(9)?10:9]=gun;
}
static void draw(uint32_t gun){const auto from=point_of(gun);place.erase(from);put_away();place[0]=gun;}
static int draw_sprite(vise_native_ctx_v1* c);
static int resolve(void*,vise_str_view_t v,uint64_t* out){
    const std::string n(v.data,v.size);*out=std::hash<std::string>{}(n)|1;names[*out]=n;return VISE_OK;
}
// A gun that is really taken off the body, and comes back.
static int moves_out=0,moves_in=0;static bool move_fails=false,comes_back=true,gun_is_lost=false,player_gone=false;
static int game_says=-1; // -1: the game does not tell
static int call_native(void*,uint64_t hash,vise_native_ctx_v1* c){
    if(hash==GET_LABEL){ // the game's words: 0 English, 1 French, 2 German, 4 Spanish, 11 Mexican Spanish, 12 Portuguese
        assert(c->arg_count==3&&c->args[2]==64);if(game_says<0)return VISE_ERR_NOT_SUPPORTED;
        const bool greet=c->args[0]==label_hash("interact_greet");assert(greet||c->args[0]==label_hash("interact_open"));
        const std::string w=game_says==0?(greet?"Greet":"Open"):game_says==1?(greet?"Saluer":"Ouvrir"):game_says==2?(greet?"Gr\u00fc\u00dfen":"\u00d6ffnen"):
            game_says==12?(greet?"Cumprimentar":"Abrir"):(greet?"Saludar":"Abrir");
        std::memcpy(reinterpret_cast<void*>(c->args[1]),w.c_str(),w.size()+1);c->return_count=1;c->returns[0]=w.size();return VISE_OK;}
    if(hash==bag_store::OFF_THE_BODY||hash==bag_store::BACK_TO_BODY){
        assert(c->arg_count==2&&c->args[0]==inventory_now&&!in_vehicle);if(move_fails)return VISE_ERR_NOT_SUPPORTED;
        const auto gun=u32(reinterpret_cast<const unsigned char*>(c->args[1]));c->return_count=1;c->returns[0]=1638400;
        const auto at=point_of(gun);
        if(hash==bag_store::OFF_THE_BODY){++moves_out;assert(at==9||at==10);assert(visible[at]);place.erase(at);if(gun_is_lost)records.erase(gun);}
        else{++moves_in;assert(at==99&&!(place.count(9)&&place.count(10)));if(comes_back)place[place.count(9)?10:9]=gun;}
        return VISE_OK;
    }
    if(hash==wheel_hint::SCREEN_SIZE){const int32_t w=2560,h=1440;std::memcpy(reinterpret_cast<void*>(c->args[0]),&w,4);std::memcpy(reinterpret_cast<void*>(c->args[1]),&h,4);return VISE_OK;}
    if(hash==wheel_hint::DRAW_SPRITE)return draw_sprite(c);
    const auto n=hash==0xE2DA35F466854298ULL?std::string("IN_VEHICLE"):hash==0xE5D157829F6B52FEULL?std::string("VEHICLE"):
        hash==0xC2A86DC7ED046A01ULL?std::string("DRAW"):names.at(hash);
    auto* a=c->args;c->return_count=1;c->returns[0]=1;
    const auto id_at=[](uint64_t p){return u32(reinterpret_cast<const unsigned char*>(p));};
    const auto put=[](uint64_t p,const Record& r,size_t size){std::memcpy(reinterpret_cast<void*>(p),r.bytes.data(),size);};
    if(n=="WEAPON::GET_AMMO_IN_CLIP_BY_INVENTORY_UID"){const uint32_t v=30;std::memcpy(reinterpret_cast<void*>(a[2]),&v,4);}
    else if(n=="WEAPON::_GET_CURRENT_AMMO_TYPE_FROM_GUID")c->returns[0]=0x1234;
    else if(n=="WEAPON::GET_PED_AMMO_BY_TYPE")c->returns[0]=120;
    else if(n=="PLAYER::PLAYER_PED_ID"&&player_gone)c->returns[0]=0;
    else if(n=="PLAYER::PLAYER_PED_ID"){c->return_count=2;c->returns[0]=100;c->returns[1]=101;}
    else if(n=="INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED")c->returns[0]=inventory_now;
    else if(n=="WEAPON::_GET_CURRENT_PED_WEAPON_GUID"){if(place.count(0))put(a[2],records.at(place[0]),16);else c->returns[0]=0;}
    else if(n=="INVENTORY::INVENTORY_GET_INVENTORY_ITEM"){const auto id=id_at(a[1]);if(records.count(id))put(a[2],records[id],128);else c->returns[0]=0;}
    else if(n=="INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_CHILD"){
        const auto& list=children[id_at(a[1])];if(a[2]<list.size())put(a[3],records.at(list[a[2]]),128);else c->returns[0]=0;
    }
    else if(n=="WEAPON::GET_PED_WEAPON_GUID_AT_ATTACH_POINT"){const auto at=place.find(static_cast<uint32_t>(a[3]));if(at!=place.end())put(a[2],records.at(at->second),16);else c->returns[0]=0;}
    else if(n=="WEAPON::_GET_DEFAULT_UNARMED_WEAPON_HASH")c->returns[0]=0x5595784f;
    else if(n=="WEAPON::SET_CURRENT_PED_WEAPON")holstering=true;
    else if(n=="WEAPON::_SET_PED_WEAPON_ATTACH_POINT_VISIBILITY"){
        assert(a[2]==9||a[2]==10); // no other point may ever be written
        if(visibility_fails)return VISE_ERR_NOT_SUPPORTED;
        visible[a[2]]=a[3]!=0;
    }
    else if(n=="WEAPON::_IS_WEAPON_A_LONGARM"){
        assert(c->arg_count==1);++longarm_calls;if(!longarm_call)return VISE_ERR_NOT_SUPPORTED;
        c->returns[0]=a[0]!=u32(records[PISTOL].bytes.data()+0x10);
    }
    else if(n=="PAD::IS_CONTROL_PRESSED"){assert(c->arg_count==2&&a[0]==0&&a[1]==0xAC4BD4F1u);++control_calls;c->returns[0]=wheel_down;}
    else if(n=="PAD::GET_CONTROL_NORMAL"){
        assert(c->arg_count==2&&a[0]==0);++stick_calls;if(stick_fails)return VISE_ERR_NOT_SUPPORTED;
        const float v=a[1]==0xC3F35F77u?turn_x:a[1]==0xD234FBFAu?turn_y:other_stick;
        c->returns[0]=0xABCD000000000000ull;std::memcpy(c->returns,&v,4); // only the lower half counts
    }
    else if(n=="WEAPON::GET_CURRENT_PED_WEAPON"){assert(c->arg_count==5);const uint32_t w=place.count(0)?u32(records[place[0]].bytes.data()+0x10):0;std::memcpy(reinterpret_cast<void*>(a[2]),&w,4);}
    else if(n=="WEAPON::GET_SELECTED_PED_WEAPON"){assert(c->arg_count==2);c->returns[0]=0xABCD;}
    else if(n=="ENTITY::DOES_ENTITY_EXIST"){}
    else if(n=="IN_VEHICLE")c->returns[0]=in_vehicle;
    else if(n=="VEHICLE"){c->return_count=2;c->returns[0]=in_vehicle;c->returns[1]=0;}
    else if(n=="PED::IS_PED_GETTING_INTO_A_VEHICLE")c->returns[0]=0;
    else if(n=="DRAW"){
        const auto gun=id_at(a[2]);const auto point=point_of(gun);
        if(point==99){assert(bag_store::state.step==bag_store::Step::Returning);++draws;put_away();place[0]=gun;return VISE_OK;}
        assert(point==9||point==10);assert(visible[point]); // shown before it is drawn
        ++draws;draw(gun);
    }
    else {std::cerr<<"unexpected native "<<n<<"\n";assert(false);}
    return VISE_OK;
}
static void logger(void*,int,vise_str_view_t v){logged.append(v.data,v.size);logged+='\n';}
static int reg(void*,void(*)(void*,double),void*,vise_handle_t*){return VISE_OK;}
static int unreg(void*,vise_handle_t){return VISE_OK;}

static uint32_t pad=0; // controller buttons, held on a pretend XInput controller
static int16_t stick_x=0,stick_y=0; // its right stick, which chooses in the wheel
static DWORD pad_state(DWORD,XINPUT_STATE* out){
    *out={};out->Gamepad.wButtons=static_cast<uint16_t>(pad);out->Gamepad.sThumbRX=stick_x;out->Gamepad.sThumbRY=stick_y;if(pad&PadLT)out->Gamepad.bLeftTrigger=255;return ERROR_SUCCESS;
}
static vise_hud_fn hud=nullptr;
static int add_hud(void*,vise_hud_fn fn,void*,vise_handle_t*){assert(!hud);hud=fn;return VISE_OK;}
static int remove_hud(void*,vise_handle_t){assert(hud);hud=nullptr;return VISE_OK;}
static std::string drawn;
// The simple look on the screen right now: button, label, and * once chosen.
static float view_w=1920, view_h=1080; // the window; the game's picture is 16:9 inside it
static std::string on_screen(){
    vise_draw_api_v1 d{};d.size=sizeof(d);d.viewport_width=view_w;d.viewport_height=view_h;
    d.measure_text_px=[](void*,vise_str_view_t t,float,int32_t,float* w,float* h){*w=12.0f*static_cast<float>(t.size);*h=24;};
    // Left of DROP, which starts at x 1788, and at the height of its button.
    d.draw_rect=[](void*,float x,float y,float w,float h,float,float,float,float,float){
        const float u=(std::min)(view_w/1920,view_h/1080), px=(x-(view_w-1920*u)/2)/u, py=(y-(view_h-1080*u)/2)/u;
        assert(px>1200&&px+w/u<1772-(wheel_hint::customize?168:0)&&py>1020&&py+h/u<1054);};
    d.draw_text_px=[](void*,float x,float,vise_str_view_t t,float,int32_t,float red,float,float,float,int32_t){
        const float u=(std::min)(view_w/1920,view_h/1080), px=(x-(view_w-1920*u)/2)/u;
        assert(px>1200&&px<1770);const std::string word(t.data,t.size);
        if(word.find('(')!=std::string::npos){if(red>0){assert(red>0.9f);drawn=word+(drawn.empty()?"":" "+drawn);}} // the number, always white
        else if(word!="STOW"&&word!="GUARDAR"&&word!="RANGER")drawn=word;else if(red>0)drawn=drawn.substr(0,drawn.find(' '))+" "+word+(red<0.5f?"*":"");
    };
    drawn.clear();assert(hud);hud(nullptr,&d);return drawn;
}
// Pictures given to the pretend game, and where it was asked to draw them.
static int uploads=0,upload_answer=VISE_OK,get_result=1;static uint32_t picture_w=0,picture_h=0;static std::vector<uint8_t> dots;
static int upload(void*,const char* name,uint32_t w,uint32_t h,const uint8_t* p,size_t n,uint64_t* out){
    assert(std::string(name)=="carryall_stow"&&n==size_t{w}*h*4&&h%2==0);++uploads;
    if(upload_answer!=VISE_OK)return upload_answer;
    picture_w=w;picture_h=h;dots.assign(p,p+n);*out=77;return VISE_OK;
}
static bool at_trunk=false;static int prompt_answer=VISE_OK;
static int prompts(void*,uint32_t,vise_gameui_prompt_stack_v1* out){
    assert(out->size==sizeof(*out));if(prompt_answer!=VISE_OK)return prompt_answer;
    out->count=2;out->hashes[0]=0xD7EED789u;out->hashes[1]=at_trunk?0x626B1B0Du:wheel_hint::NORMAL_WHEEL_PROMPT;return VISE_OK;
}
static uint32_t table_size=sizeof(vise_gameui_api_v1);
static int get_table(void* out,uint32_t size){
    assert(size==sizeof(vise_gameui_api_v1));if(get_result!=1)return get_result;
    vise_gameui_api_v1 t{};t.size=table_size;t.picture_rgba=upload;t.prompt_stack_snapshot=prompts;std::memcpy(out,&t,size);return 1;
}
static int sprites=0;static float sprite_v=-1,sprite_w=0;static bool sprite_fails=false;
static float number(uint64_t bits);
static int draw_sprite(vise_native_ctx_v1* c){
    assert(c->arg_count==15&&c->args[0]==77&&c->args[1]==wheel_hint::name_hash("carryall_stow"));
    if(sprite_fails)return VISE_ERR_NOT_SUPPORTED;
    const auto* a=c->args;const float x=number(a[2])*2560,y=number(a[3])*1440,w=number(a[4])*2560,h=number(a[5])*1440;
    // One dot of the picture on one dot of the screen, left of DROP and level with it.
    sprite_w=w;assert(std::abs(w-static_cast<float>(wheel_hint::text==wheel_hint::Count?wheel_hint::picture.count_width:wheel_hint::picture.width))<0.01f&&std::abs(number(a[13])*static_cast<float>(picture_w)-w)<0.01f&&std::abs(h-static_cast<float>(picture_h)/2)<0.01f);
    const float left=x-w/2,top=y-h/2;
    assert(std::abs(left-std::round(left))<0.01f&&std::abs(top-std::round(top))<0.01f&&left+w<=2560-(wheel_hint::customize?300:132)*4.0f/3&&left+w>=2560-(wheel_hint::customize?325:157)*4.0f/3&&std::abs(y-1037.1f*4/3)<=1);
    sprite_v=number(a[12]);assert(number(a[14])-sprite_v==0.5f);++sprites;return VISE_OK;
}
static float number(uint64_t bits){const auto low=static_cast<uint32_t>(bits);float out;std::memcpy(&out,&low,4);return out;}

// ---- Helpers ----
// Let `ms` pass for every running timer, without really waiting.
static void later(int ms){
    const auto back=[ms](Clock::time_point& t){if(t!=Clock::time_point{})t-=std::chrono::milliseconds(ms);};
    for(auto* t:{&last_check,&second.checked,&second.missing_since,&hidden.resume_deadline,&hidden.child_gap_until,
        &quick.next,&quick.deadline,&quick.stable_since,&draw_check.next,&draw_check.deadline,
        &wheel.held_since,&wheel.deadline,&wheel_input.opened,&slot_choice.closed,&wheel_probe::next,&bag_store::state.started,&bag_store::state.next,&bag_store::state.no_bag,&bag_store::state.no_player})back(*t);
    for(auto& t:wheel_input.since)back(t);
}
static void run(int ticks=20){
    trunk_duffel::state.next_look=Clock::now()+std::chrono::hours(1); // has its own test, and uses the real clock
    for(int i=0;i<ticks;++i){later(100);on_tick(nullptr,0);if(holstering&&quick.phase!=QuickPhase::Ascend){holstering=false;put_away();}}
}
static void press(){
    mock_keys[VK_F1+11]=true;on_tick(nullptr,0);mock_keys[VK_F1+11]=false;on_tick(nullptr,0);
}
static bool hides(uint32_t gun){
    const auto point=point_of(gun);
    return (point==9||point==10)&&!visible[point];
}
// An empty place or a visible gun must never stay hidden for the next gun.
static void nothing_left_hidden(){assert(visible[9]&&visible[10]);assert(!hidden.active&&!second.active);}
static bool said(const char* text){return logged.find(text)!=std::string::npos;}
static void reset(std::map<uint32_t,uint32_t> guns){
    slot_guns.clear();slot_choice={};bag_store::state={};hidden={};second={};quick={};slung={};draw_check={};wheel={};wheel_input={};prepared={};pad=0;stick_x=stick_y=0;
    holstering=wheel_down=in_vehicle=visibility_fails=false;longarm_call=true;inventory_now=LUCIA_INVENTORY;
    place=std::move(guns);for(auto& v:visible)v=true;
    set_children(BAGS,{BAG});write32(records[BAG],0x24,BAG_SLOT);
    settings.long_guns_per_bag=2;settings.wheel_stow=true;settings.retrieve_mode=0;logged.clear();
}
// Rifle first, then the shotgun taken out and stowed as well.
static void stow_both(){
    reset({{0,RIFLE},{10,SHOTGUN},{2,PISTOL}});
    place={{0,RIFLE},{2,PISTOL}};press();run();assert(hides(RIFLE)&&!second.active&&point_of(RIFLE)==9);
    place[0]=SHOTGUN;press();run();
    assert(hides(RIFLE)&&hides(SHOTGUN)&&second.active&&point_of(SHOTGUN)==10);
}

int main(){
    add(ROOT,0,INVENTORY_ROOT_HASH,INVENTORY_ROOT_SLOT);
    add(LUCIA,ROOT,CHARACTER_BRANCH_HASH,LUCIA_BAG_BRANCH);add(JASON,ROOT,CHARACTER_BRANCH_HASH,JASON_BAG_BRANCH);
    add(RIFLE,LUCIA,0x298D4E30,0x7A78C04D);add(BAGS,LUCIA,BAG_PARENT_HASH,BAG_PARENT_SLOT);add(BAG,BAGS,CANDIDATE_HASH,BAG_SLOT);
    add(SHOTGUN,LUCIA,0xCF339C0D,0x7A78C04D);add(PISTOL,LUCIA,0x9FCAD864,0x7A78C04D);add(THIRD,LUCIA,0xB371B958,0x7A78C04D);
    add(OTHER_BAG,0,CANDIDATE_HASH,BAG_SLOT);write32(records[OTHER_BAG],0x14,BAGS);
    vise_host_api_v1 host{};host.size=sizeof(host);host.abi_major=1;host.abi_minor=1;
    host.log=logger;host.register_tick=reg;host.unregister_tick=unreg;host.invoke_native=call_native;host.resolve_native_name=resolve;
    host.register_hud=add_hud;host.unregister_hud=remove_hud;
    vise_plugin_info_v1 info{};
    // An INI from before v0.5.3 does not have the new keys, so their defaults apply. Its own key stays.
    {std::ofstream ini("CarryAll.ini");ini<<"[Gameplay]\nEmptyDuffel=Off\nDynamicDrawing=1\n[Keyboard]\nInputMode=3\nButton=F12\nSecondButton=Shift\n[Controller]\nEnabled=0\n";}
    assert(vise_plugin_init(&host,&info)==VISE_OK);
    assert(settings.long_guns_per_bag==3&&settings.wheel_stow&&wheel_pad_button()==0&&wheel_key()==VK_F1+11&&said("TEST BUILD"));
    {std::istringstream ini("[Gameplay]\nLongGunsPerBag=4\nWheelStow=0\n");read_settings(ini);
     assert(settings.long_guns_per_bag==3&&!settings.wheel_stow&&said("Invalid INI setting GAMEPLAY.LONGGUNSPERBAG"));}
    {std::istringstream ini("[Gameplay]\nLongGunsPerBag=1\n");read_settings(ini);assert(settings.long_guns_per_bag==1);}
    {std::istringstream ini(DEFAULT_INI);
     const auto old=settings;settings=Settings{};read_settings(ini);
     assert(settings.long_guns_per_bag==3&&settings.wheel_stow&&settings.keyboard.timing.mode==0&&settings.keyboard.primary.key==VK_RBUTTON&&wheel_key()=='2');
     settings.keyboard.secondary={VK_SHIFT,false,true,false,"Shift"};assert(wheel_key()==VK_RBUTTON); // Shift is only held
     settings=old;}
    settings.empty_duffel=EmptyDuffel::Off;settings.controller.timing.enabled=false;on_tick(nullptr,0);

    // Limit 1: a press with another gun in the hands moves nothing. With empty hands the stowed one comes out.
    reset({{0,RIFLE}});settings.long_guns_per_bag=1;settings.wheel_stow=false;longarm_calls=0;
    press();run();assert(hides(RIFLE));
    place[0]=SHOTGUN;press();run();assert(place[0]==SHOTGUN&&hides(RIFLE)&&!second.active&&said("the bag is full"));
    put_away();press();run();assert(place[0]==RIFLE);nothing_left_hidden();
    // Limit 1: a gun that ends up in the off hand is not hidden, as before.
    reset({{0,RIFLE},{9,SHOTGUN}});settings.long_guns_per_bag=1;press();run(60);
    assert(point_of(RIFLE)==10&&said("did not reach verified point 9"));nothing_left_hidden();

    // Limit 2: both hidden, taken out last in, first out.
    stow_both();
    run(50);assert(hides(RIFLE)&&hides(SHOTGUN));
    press();run();assert(place[0]==SHOTGUN&&hides(RIFLE)&&!second.active&&visible[10]&&hidden.active);
    press();run();assert(hides(SHOTGUN)&&hides(RIFLE)); // and back in
    press();run();put_away();run();
    assert(!hides(SHOTGUN)&&hides(RIFLE));               // put away by the game itself: stays visible
    press();run();assert(place[0]==RIFLE);nothing_left_hidden();
    // The first long gun may also be the one in the off hand while another is on the back.
    reset({{0,RIFLE},{9,SHOTGUN}});press();run();assert(point_of(RIFLE)==10&&hides(RIFLE)&&visible[9]);
    press();run();assert(place[0]==RIFLE);nothing_left_hidden();

    // First gun drawn from the wheel: the second stays hidden and takes over.
    stow_both();draw(RIFLE);run();
    assert(hides(SHOTGUN)&&hidden.active&&!second.active&&visible[9]&&said("the other one stays stowed"));
    place.erase(10);place[9]=SHOTGUN;run(); // the game moves it to the free back place
    assert(hides(SHOTGUN)&&visible[10]&&hidden.point==9);
    press();run();assert(hides(SHOTGUN)&&hides(RIFLE)); // room for the rifle again
    // Second gun drawn from the wheel: the first stays hidden.
    stow_both();draw(SHOTGUN);run();assert(hides(RIFLE)&&!second.active&&visible[10]&&hidden.active);
    // The two swap places: both stay hidden, by identity.
    stow_both();std::swap(place[9],place[10]);run(1); // within one tick, so nothing flickers
    assert(hides(RIFLE)&&hides(SHOTGUN)&&hidden.point==10&&second.point==9);
    press();run();assert(place[0]==SHOTGUN&&hides(RIFLE)&&visible[9]);

    // Bag gone, handed over, moved to the hand or replaced: both visible, nothing resumes.
    stow_both();set_children(BAGS,{});run(2);assert(visible[9]&&visible[10]);run(80);nothing_left_hidden();
    stow_both();write32(records[BAG],0x24,HAND_BAG_SLOT);run(2);nothing_left_hidden();
    stow_both();set_children(BAGS,{OTHER_BAG});run(2);nothing_left_hidden();
    // Another bag on the back never takes a second gun into the first one's stow.
    reset({{0,RIFLE}});press();run();place[0]=SHOTGUN;press();set_children(BAGS,{OTHER_BAG});run(40);assert(!second.active&&visible[10]);
    // Character change and emergency restore.
    stow_both();inventory_now=JASON_INVENTORY;run(2);nothing_left_hidden();
    stow_both();mock_keys['P']=mock_keys[VK_CONTROL]=mock_keys[VK_SHIFT]=true;on_tick(nullptr,0);
    mock_keys['P']=mock_keys[VK_CONTROL]=mock_keys[VK_SHIFT]=false;run(2);nothing_left_hidden();
    // A failed restore is retried and never hides again.
    stow_both();visibility_fails=true;restore_visibility();run(3);assert(hidden.active&&second.active&&!visible[9]&&!visible[10]);
    visibility_fails=false;run(3);nothing_left_hidden();
    // Vehicle: both stay hidden, also if the second gun is out of sight for the ride.
    stow_both();in_vehicle=true;run(5);assert(hides(RIFLE)&&hides(SHOTGUN));
    place.erase(10);run(100);assert(visible[10]&&second.active);
    place[10]=SHOTGUN;in_vehicle=false;run(5);assert(hides(RIFLE)&&hides(SHOTGUN));
    // Second gun dropped on foot: its place is visible at once and the record ends.
    stow_both();place.erase(10);run(1);run(1);assert(visible[10]);place[10]=THIRD;run(80);
    assert(!second.active&&visible[10]&&hides(RIFLE));
    // A pistol in the hands never counts as a second long gun, nor does a failed check.
    reset({{0,RIFLE}});press();run();place[0]=PISTOL;press();run();assert(place[0]==RIFLE);nothing_left_hidden();
    reset({{0,RIFLE}});press();run();longarm_call=false;place[0]=SHOTGUN;press();run();assert(place[0]==RIFLE&&!second.active);
    // Back mode: shows the second one without drawing it.
    stow_both();settings.retrieve_mode=1;draws=0;press();run();assert(!hides(SHOTGUN)&&hides(RIFLE)&&draws==0&&!place.count(0));
    // Limit lowered in the menu while both are stowed: only the first one stays hidden.
    stow_both();settings.long_guns_per_bag=1;run(2);assert(!second.active&&visible[10]&&hides(RIFLE));
    // A hot-loaded build shows both places.
    reset({});visible[9]=visible[10]=false;hot_loaded=first_tick=true;on_tick(nullptr,0);hot_loaded=false;assert(visible[9]&&visible[10]);

    // Wheel: press while it is open, choose, release. The chosen gun is stowed.
    reset({{0,RIFLE},{9,SHOTGUN}});wheel_down=true;press();run(10);assert(wheel.armed&&quick.phase==QuickPhase::Idle&&place[0]==RIFLE);
    wheel_down=false;run(2);draw(SHOTGUN);run(); // the swap takes a moment: the old gun must not be stowed
    assert(!wheel.armed&&hides(SHOTGUN)&&!hides(RIFLE));
    // Second gun from the wheel, and a stowed gun chosen in the wheel is simply drawn.
    reset({{0,RIFLE}});press();run();place[0]=PISTOL;place[10]=SHOTGUN;wheel_down=true;run(1);turn_y=1;run(1);turn_y=0;press();wheel_down=false;draw(SHOTGUN);run();
    assert(hides(RIFLE)&&hides(SHOTGUN));
    wheel_down=true;press();wheel_down=false;draw(RIFLE);run(40);assert(!wheel.armed&&place[0]==RIFLE&&hides(SHOTGUN));
    // Limit 1 with a gun already stowed: no STOW.
    reset({{0,RIFLE}});settings.long_guns_per_bag=1;press();run();place[0]=SHOTGUN;wheel_down=true;press();wheel_down=false;run();
    assert(place[0]==SHOTGUN&&hides(RIFLE)&&!said("Wheel stow"));
    // Pistol or empty hands chosen, character change, second press: nothing is stowed.
    reset({{0,PISTOL}});wheel_down=true;press();wheel_down=false;run();assert(place[0]==PISTOL&&!said("Wheel stow"));
    reset({{9,RIFLE}});wheel_down=true;run(1);turn_x=-1;run(1);turn_x=0;press();wheel_down=false;run(60);assert(!wheel.armed&&said("no long gun came"));nothing_left_hidden();
    reset({{0,RIFLE}});wheel_down=true;press();inventory_now=JASON_INVENTORY;wheel_down=false;run();assert(!wheel.armed&&place[0]==RIFLE);
    reset({{0,RIFLE}});wheel_down=true;press();press();wheel_down=false;run();assert(place[0]==RIFLE&&said("Wheel stow cancelled"));
    // Impatient presses after the wheel closed, and during the stow itself, stop nothing (issue 12).
    reset({{0,RIFLE}});wheel_down=true;press();wheel_down=false;run(1);assert(wheel.armed&&!wheel_input.open);
    press();assert(wheel.armed&&said("Press ignored: still waiting for the gun from the wheel"));
    for (int i=0;i<200&&quick.phase==QuickPhase::Idle;++i) run(1);
    assert(quick.phase!=QuickPhase::Idle);press();assert(quick.phase!=QuickPhase::Idle||hidden.active);run();assert(hides(RIFLE));
    // The same for the second gun.
    reset({{0,RIFLE},{9,SHOTGUN}});press();run();assert(hides(RIFLE));draw(SHOTGUN);press();press();run();assert(hides(RIFLE)&&hides(SHOTGUN));
    // Off: the button works as before with the wheel open.
    reset({{0,RIFLE}});settings.wheel_stow=false;wheel_down=true;press();run();assert(hides(RIFLE));

    // Like the live log of 2026-12-29: the game reports its wheel control for one tick only,
    // and the wheel stays open for as long as the button that opened it is held.
    xinput_get_state=pad_state;pad_index=0;
    constexpr uint32_t LB=XINPUT_GAMEPAD_LEFT_SHOULDER,RB=XINPUT_GAMEPAD_RIGHT_SHOULDER,A=XINPUT_GAMEPAD_A,DOWN=XINPUT_GAMEPAD_DPAD_DOWN,X=XINPUT_GAMEPAD_X,Y=XINPUT_GAMEPAD_Y;
    const auto point=[](int x,int y){stick_x=static_cast<int16_t>(x*32000);stick_y=static_cast<int16_t>(y*32000);run(2);stick_x=stick_y=0;run(2);};
    const auto buttons=[&](int mode,uint32_t first,uint32_t second){
        settings.controller.timing.enabled=true;settings.controller.timing.mode=mode;settings.controller.primary=first;settings.controller.secondary=second;
    };
    buttons(0,PadLT,A); // one letter is easier to read here; the default is tested below
    const auto open_wheel=[&](uint32_t before,uint32_t opener){
        pad=before;run(10);pad=before|opener;run(1);wheel_down=true;run(1);wheel_down=false;run(20);
    };
    reset({{0,RIFLE},{9,SHOTGUN}});open_wheel(0,LB);
    assert(wheel_input.open&&!wheel.armed&&on_screen()=="A STOW");
    pad=LB|X;run(8);assert(!wheel.armed);                               // the healing item's button
    // In Spanish it says GUARDAR, a little further left, and works the same.
    pad=0;run(5);settings.language=Language::Spanish;reset({{0,RIFLE},{9,SHOTGUN}});open_wheel(0,LB);
    assert(on_screen()=="A GUARDAR"&&wheel_hint::icon_right()>wheel_hint::BESIDE_DROP);pad=LB|A;run(1);assert(wheel.armed&&on_screen()=="A GUARDAR*");
    pad=0;run(5);settings.language=Language::French;reset({{0,RIFLE},{9,SHOTGUN}});open_wheel(0,LB);assert(on_screen()=="A RANGER"&&wheel_hint::icon_right()>wheel_hint::BESIDE_DROP);
    pad=0;run(5);settings.language=Language::English;reset({{0,RIFLE},{9,SHOTGUN}});open_wheel(0,LB);assert(on_screen()=="A STOW");
    // The place follows the game's language, whatever CarryAll's is. An unknown one gets the most room.
    for(const auto& [number,place]:std::map<int,float>{{0,152.f},{4,172.f},{11,172.f},{1,173.f},{2,173.f},{12,173.f},{-1,152.f}}){
        pad=0;run(5);game_language=GameLanguage::Unknown;game_says=number;open_wheel(0,LB);assert(on_screen()=="A STOW"&&wheel_hint::icon_right()==place);
    }
    // Auto: the word follows the game too, and is English if CarryAll does not have that language.
    settings.language=Language::Auto;
    for(const auto& [number,word]:std::map<int,std::string>{{0,"A STOW"},{1,"A RANGER"},{2,"A STOW"},{12,"A STOW"},{4,"A GUARDAR"},{11,"A GUARDAR"}}){
        pad=0;run(5);game_says=number;open_wheel(0,LB);assert(on_screen()==word);
    }
    pad=0;run(5);settings.language=Language::Spanish;game_says=0;open_wheel(0,LB);assert(on_screen()=="A GUARDAR"&&wheel_hint::icon_right()==152.f);
    pad=0;run(5);settings.language=Language::English;game_says=-1;game_language=GameLanguage::Unknown;reset({{0,RIFLE},{9,SHOTGUN}});open_wheel(0,LB);
    pad=LB|A;run(1);assert(wheel.armed&&on_screen()=="A STOW*");
    run(20);assert(wheel.armed&&place[0]==RIFLE);                       // still held: counts once
    pad=0;run(2);assert(!wheel_input.open&&on_screen().empty());draw(SHOTGUN);run();
    assert(hides(SHOTGUN)&&!hides(RIFLE)&&!wheel.armed);
    // Both guns, one after the other. A second press cancels.
    reset({{0,RIFLE},{9,SHOTGUN}});open_wheel(0,LB);pad=LB|A;run(1);pad=0;run();assert(hides(RIFLE));
    open_wheel(0,LB);point(-1,0);pad=LB|A;run(1);pad=0;draw(SHOTGUN);run();assert(hides(RIFLE)&&hides(SHOTGUN));
    open_wheel(0,LB);assert(on_screen()=="BAG (2/2)"); // nothing left to stow
    reset({{0,RIFLE}});open_wheel(0,LB);pad=LB|A;run(1);pad=LB;run(3);pad=LB|A;run(1);assert(!wheel.armed&&on_screen()=="A STOW");pad=0;run();assert(place[0]==RIFLE);
    // Another button opens the wheel, and one held since earlier is not the opener.
    reset({{0,RIFLE}});open_wheel(Y,RB);assert(wheel_input.opener==RB);pad=RB;run(3);assert(wheel_input.open);pad=0;run(1);assert(!wheel_input.open);
    // Without the wheel, A does nothing here. The same if A itself opens it, or was down before.
    reset({{0,RIFLE}});pad=A;run(20);assert(!wheel.armed&&place[0]==RIFLE);
    reset({{0,RIFLE}});open_wheel(0,A);run(20);assert(!wheel.armed);
    reset({{0,RIFLE}});open_wheel(A,LB);run(5);assert(wheel_input.open&&!wheel.armed);
    // The normal button follows its own settings. No text without a visible long gun, or in a vehicle.
    buttons(3,PadLT,A);reset({{0,RIFLE}});open_wheel(0,LB);assert(on_screen()=="LT STOW");pad=LB|A;run(1);assert(!wheel.armed);pad=LB|PadLT;run(1);assert(wheel.armed);
    buttons(1,PadLT,A);reset({{0,RIFLE}});open_wheel(0,LB);pad=LB|PadLT;run(15);assert(wheel.armed); // a hold: counts at once, and once
    buttons(0,A,LB);reset({{0,RIFLE}});open_wheel(0,LB);assert(on_screen().empty());                  // the button that holds the wheel open
    settings.controller.timing.enabled=false;reset({{0,RIFLE}});open_wheel(0,LB);assert(on_screen().empty());
    buttons(0,PadLT,A);
    reset({{0,PISTOL}});open_wheel(0,LB);assert(wheel_input.open&&on_screen().empty());
    reset({{0,RIFLE}});in_vehicle=true;open_wheel(0,LB);assert(on_screen().empty());
    // Keyboard: Tab opens it and the normal key is shown. The next wheel, with the controller, shows A.
    const auto tab_wheel=[&]{mock_keys[VK_TAB]=true;wheel_down=true;run(1);wheel_down=false;run(10);assert(wheel_input.open);};
    const auto close_tab=[&]{mock_keys[VK_TAB]=false;turn_x=turn_y=other_stick=0;run(2);};
    const auto mouse=[&](float x,float y){turn_x=x;turn_y=y;run(1);turn_x=turn_y=0;run(2);}; // moves, then rests
    // With Tab, STOW follows the game's own stick: only long guns get it, and only one with mods leaves
    // room for CUSTOMIZE. A pistol's mods don't count.
    write32(records[PISTOL],0x38,3);write32(records[SHOTGUN],0x38,4);
    reset({{0,PISTOL},{9,RIFLE},{10,SHOTGUN}});logged.clear();tab_wheel();assert(on_screen().empty()); // the pistol in the hands
    press();assert(!wheel.armed);
    // Not known yet which gun is where: STOW on both slots, with room for CUSTOMIZE.
    mouse(-1,0);assert(on_screen()=="F12 STOW"&&wheel_hint::customize&&said("place 6")&&said("long gun"));
    mouse(0,1);assert(on_screen()=="F12 STOW"&&wheel_hint::customize&&said("place 4"));
    mouse(0,-1);assert(on_screen().empty());mouse(1,0);assert(on_screen().empty());mouse(-0.8f,-0.8f);assert(on_screen().empty());
    mouse(-0.5f,0);assert(on_screen().empty());           // too small a move for the game's wheel
    mouse(NAN,NAN);mouse(-1e9f,0);assert(on_screen().empty()); // not a stick value
    press();assert(!wheel.armed);mouse(-1,0);assert(on_screen()=="F12 STOW");press();assert(wheel.armed);close_tab();
    write32(records[PISTOL],0x38,0);write32(records[SHOTGUN],0x38,0);
    {// Either gun can be in either slot, whatever its point on the body. Learned from what the game
     // puts in the hands; the other slot must then hold the other gun.
        write32(records[SHOTGUN],0x38,4);
        const auto choose=[&](float x,float y,uint32_t gun){tab_wheel();mouse(x,y);close_tab();if(gun)draw(gun);run(10);};
        for (const bool swapped:{false,true}) for (const bool shotgun_left:{false,true}) {
            const uint32_t left=shotgun_left?SHOTGUN:RIFLE,bottom=shotgun_left?RIFLE:SHOTGUN;
            reset({{0,PISTOL},{9,swapped?SHOTGUN:RIFLE},{10,swapped?RIFLE:SHOTGUN}});logged.clear();
            choose(-1,0,left);assert(said("Wheel slot learned: left"));
            tab_wheel();mouse(-1,0);assert(on_screen()=="F12 STOW"&&wheel_hint::customize==shotgun_left);
            mouse(0,1);assert(on_screen()=="F12 STOW"&&wheel_hint::customize!=shotgun_left);mouse(-1,0);close_tab();
            // The left one is stowed: STOW only at the bottom, as in the live test of 2026-12-29.
            run(80);assert(place[0]==left);press();run();assert(hides(left));
            tab_wheel();mouse(-1,0);assert(on_screen()=="BAG (1/2)");mouse(0,1);assert(on_screen()=="BAG (1/2) F12 STOW"&&wheel_hint::customize!=shotgun_left);
            press();close_tab();draw(bottom);run();assert(hides(left)&&hides(bottom));
        }
        // Learned from a wheel stow of the gun that was already in the hands.
        reset({{0,RIFLE},{9,SHOTGUN}});logged.clear();tab_wheel();mouse(0,1);press();close_tab();run();
        assert(said("Wheel slot learned: bottom")&&hides(RIFLE));
        tab_wheel();mouse(0,1);assert(on_screen()=="BAG (1/2)");mouse(-1,0);assert(on_screen()=="BAG (1/2) F12 STOW"&&wheel_hint::customize);close_tab();
        // The gun already in the hands is chosen and the wheel opened again at once (live, 2026-12-29).
        // It is learned while the wheel is open, and the text moves without a new choice.
        reset({{0,RIFLE},{9,SHOTGUN}});tab_wheel();mouse(-1,0);close_tab();assert(slot_guns.empty());
        mock_keys[VK_TAB]=true;wheel_down=true;run(1);wheel_down=false;mouse(-1,0);
        assert(on_screen()=="F12 STOW"&&wheel_hint::customize&&slot_guns.empty());run(10);
        assert(!slot_guns.empty()&&on_screen()=="F12 STOW"&&!wheel_hint::customize);
        mouse(0,1);assert(wheel_hint::customize);close_tab();
        // Another gun still counts when the game is slower than the new wheel.
        reset({{0,RIFLE},{9,SHOTGUN}});tab_wheel();mouse(-1,0);close_tab();
        mock_keys[VK_TAB]=true;wheel_down=true;run(1);wheel_down=false;draw(SHOTGUN);mouse(-1,0);
        assert(wheel_hint::customize);mouse(0,1);assert(!wheel_hint::customize);close_tab();
        // Wrong after a change that CarryAll did not see: the next choice corrects it.
        reset({{0,PISTOL},{9,RIFLE},{10,SHOTGUN}});choose(-1,0,RIFLE);choose(-1,0,SHOTGUN);
        tab_wheel();mouse(-1,0);assert(wheel_hint::customize);mouse(0,1);assert(on_screen()=="F12 STOW"&&!wheel_hint::customize);close_tab();
        // One gun: its slot is learned and the other one is empty. An empty slot teaches nothing.
        reset({{9,RIFLE}});choose(0,1,RIFLE);tab_wheel();mouse(0,1);assert(on_screen()=="F12 STOW");mouse(-1,0);assert(on_screen().empty());close_tab();
        reset({{0,RIFLE}});choose(-1,0,0);run(100);assert(slot_guns.empty());
        // The normal button ends the wait: what it does was not a choice in the wheel.
        reset({{0,RIFLE},{9,SHOTGUN}});tab_wheel();mouse(-1,0);close_tab();press();run(100);assert(hides(RIFLE)&&slot_guns.empty());
        write32(records[SHOTGUN],0x38,0);
    }
    // No direction: the gun in the hands counts, and the log says what the controls gave.
    reset({{0,PISTOL},{9,RIFLE}});logged.clear();tab_wheel();other_stick=0.7f;run(2);assert(on_screen().empty());close_tab();
    assert(said("no direction seen, moved in 0 ticks")&&said("radial=0.99"));
    stick_fails=true;reset({{0,PISTOL},{9,RIFLE}});tab_wheel();mouse(-1,0);assert(on_screen().empty());close_tab();
    reset({{0,RIFLE}});tab_wheel();mouse(1,0);assert(on_screen()=="F12 STOW");close_tab();stick_fails=false;
    // A controller's own stick is used when the controller opened the wheel.
    stick_calls=0;reset({{0,RIFLE}});open_wheel(0,LB);run(2);assert(stick_calls==0&&on_screen()=="A STOW");pad=0;run(2);
    reset({{0,RIFLE}});tab_wheel();assert(on_screen()=="F12 STOW");
    {// The default keys: aim and press 2, or press 2 in the open wheel. 2 alone does nothing.
        const auto old=settings.keyboard;settings.keyboard=KeyboardBinding{};mock_keys[VK_TAB]=false;run(2);
        const auto two=[]{mock_keys['2']=true;on_tick(nullptr,0);mock_keys['2']=false;on_tick(nullptr,0);};
        reset({{0,RIFLE}});run(2);two();run();assert(!hides(RIFLE));
        mock_keys[VK_RBUTTON]=true;mock_keys[VK_SHIFT]=true;run(2);two();mock_keys[VK_RBUTTON]=mock_keys[VK_SHIFT]=false;run();assert(hides(RIFLE)); // also while sprinting
        reset({{0,RIFLE}});tab_wheel();assert(on_screen()=="2 STOW");two();assert(wheel.armed&&on_screen()=="2 STOW*");
        mock_keys[VK_TAB]=false;run();assert(hides(RIFLE));
        settings.keyboard=old;reset({{0,RIFLE}});run(2);tab_wheel();
    }
    // Black bars at the sides (3440x1440) and above and below (1920x1200): still beside DROP.
    view_w=3440;view_h=1440;assert(on_screen()=="F12 STOW");view_w=1920;view_h=1200;assert(on_screen()=="F12 STOW");view_h=1080;
    press();assert(wheel.armed);
    mock_keys[VK_TAB]=false;run();assert(hides(RIFLE));
    pad=0;run(1);reset({{0,RIFLE}});open_wheel(0,LB);assert(on_screen()=="A STOW");
    // PlayStation buttons, simple look and picture. Opened with the keyboard, STOW still shows the key.
    {
        const auto old=settings.controller;settings.button_style=ButtonStyle::PlayStation;
        const std::pair<uint32_t,const char*> names[]{{XINPUT_GAMEPAD_A,"CROSS STOW"},{XINPUT_GAMEPAD_B,"CIRCLE STOW"},{XINPUT_GAMEPAD_X,"SQUARE STOW"},
            {XINPUT_GAMEPAD_Y,"TRIANGLE STOW"},{XINPUT_GAMEPAD_RIGHT_SHOULDER,"R1 STOW"},{PadLT,"L2 STOW"},{PadRT,"R2 STOW"},{XINPUT_GAMEPAD_START,"OPTIONS STOW"},
            {XINPUT_GAMEPAD_BACK,"CREATE STOW"},{XINPUT_GAMEPAD_LEFT_THUMB,"L3 STOW"},{XINPUT_GAMEPAD_DPAD_DOWN,"DOWN STOW"}};
        for(const auto& [mask,text]:names){
            settings.controller.timing.mode=3;settings.controller.primary=mask;pad=0;run(2);reset({{0,RIFLE}});run(2);open_wheel(0,LB);assert(on_screen()==text);
            wheel_picture::Picture made;const auto& b=wheel_hint::button_name();const int objects=mock_gdi_objects,shapes=mock_shapes;
            assert(wheel_picture::paint(wheel_hint::word(),b.letters,b.round,b.arm,1.0f,made,b.shape)&&mock_gdi_objects==objects&&(mock_shapes>shapes)==(b.shape!=wheel_hint::Shape::None));
        }
        pad=0;run(2);reset({{0,RIFLE}});tab_wheel();assert(on_screen()=="F12 STOW");mock_keys[VK_TAB]=false;run(2);
        settings.controller=old;settings.button_style=ButtonStyle::Xbox;pad=0;run(1);reset({{0,RIFLE}});open_wheel(0,LB);assert(on_screen()=="A STOW");
        settings.button_style=ButtonStyle::Auto;
    }
    // STOW follows the highlighted place: left and bottom are for long guns.
    assert(wheel_place(0,32767)==0&&wheel_place(32767,0)==2&&wheel_place(0,-32768)==4&&wheel_place(-32768,0)==6&&wheel_place(-23000,23000)==7&&wheel_place(9000,9000)==-1);
    pad=0;run(2);reset({{0,PISTOL},{9,RIFLE},{10,SHOTGUN}});open_wheel(0,LB);assert(on_screen().empty()); // the pistol in the hands is highlighted
    pad=LB|A;run(1);pad=LB;assert(!wheel.armed); // no STOW, no stow
    point(-1,0);assert(on_screen()=="A STOW");point(-1,1);assert(on_screen().empty());point(0,-1);assert(on_screen()=="A STOW");
    pad=LB|A;run(1);pad=LB;assert(on_screen()=="A STOW*");point(1,0);assert(on_screen().empty()&&wheel.armed);pad=0;run();
    assert(said("not a long gun")&&!wheel.armed);
    // A stow that still waits for a gun ends when the wheel is opened again.
    // A stowed gun gets no STOW, and one with mods leaves room for CUSTOMIZE.
    const auto left_is=[](uint32_t gun){slot_guns[inventory_now][0]=guid_at(records.at(gun),0);};
    reset({{0,PISTOL},{9,RIFLE},{10,SHOTGUN}});write32(records[SHOTGUN],0x38,4);left_is(RIFLE);open_wheel(0,LB);
    point(-1,0);assert(on_screen()=="A STOW"&&!wheel_hint::customize);point(0,-1);assert(on_screen()=="A STOW"&&wheel_hint::customize);
    pad=0;run(2);
    // The same with the controller when the gun from the back is in the bottom slot.
    reset({{0,PISTOL},{9,RIFLE},{10,SHOTGUN}});open_wheel(0,LB);point(0,-1);pad=0;run(2);draw(RIFLE);run(5);assert(said("Wheel slot learned: bottom"));
    open_wheel(0,LB);point(-1,0);assert(on_screen()=="A STOW"&&wheel_hint::customize);point(0,-1);assert(on_screen()=="A STOW"&&!wheel_hint::customize);
    pad=0;run(2);write32(records[SHOTGUN],0x38,0);
    reset({{0,RIFLE},{9,SHOTGUN}});press();run();assert(hides(RIFLE)&&point_of(RIFLE)==10);left_is(SHOTGUN);open_wheel(0,LB);
    point(0,-1);assert(on_screen()=="BAG (1/2)");point(-1,0);assert(on_screen()=="BAG (1/2) A STOW");pad=0;run(2);
    reset({{0,PISTOL},{9,RIFLE}});left_is(RIFLE);open_wheel(0,LB);point(0,-1);assert(on_screen().empty());pad=0;run(2); // nothing at the bottom
    reset({{9,RIFLE}});open_wheel(0,LB);point(-1,0);pad=LB|A;run(1);pad=0;run(2);assert(wheel.armed&&wheel.closed);
    open_wheel(0,LB);assert(!wheel.armed&&said("the wheel was opened again"));pad=0;run(2);
    // RB opens the items page: nothing there, its bag has the place of a long gun, and a press does nothing.
    // The next RB goes back, and a new wheel always starts with the weapons.
    reset({{0,PISTOL},{9,RIFLE}});open_wheel(0,LB);pad=LB|RB;run(1);pad=LB;run(1);point(0,-1);
    assert(on_screen().empty());pad=LB|A;run(1);pad=LB;run(1);assert(!wheel.armed);
    pad=0;run(2);assert(slot_choice.place<0);open_wheel(0,LB);point(-1,0);assert(on_screen()=="A STOW");
    pad=LB|RB;run(3);assert(on_screen().empty()&&said("the items are open"));pad=LB;run(1);pad=LB|RB;run(1);pad=LB;run(1);assert(on_screen()=="A STOW");pad=0;run(2);
    // Default button, alone and as part of LT + D-pad Down: one press counts once.
    buttons(0,PadLT,DOWN);
    reset({{0,RIFLE}});run(3);open_wheel(0,LB);assert(on_screen()=="DOWN STOW");pad=LB|DOWN;run(1);assert(wheel.armed);pad=0;run();assert(hides(RIFLE));
    reset({{0,RIFLE}});run(3);open_wheel(0,LB);pad=LB|PadLT;run(1);pad=LB|PadLT|DOWN;run(3);assert(wheel.armed);pad=0;run();assert(hides(RIFLE));
    buttons(0,PadLT,A);
    // The picture inside the game. Until it is possible, the simple look is used.
    assert(said("Controller toggle")&&uploads==0&&sprites==0&&mock_gdi_objects==0);
    int core{};mock_core_module=&core;mock_core_export=reinterpret_cast<FARPROC>(get_table);
    const auto restart=[&]{pad=0;run(1);wheel_hint::stop();reset({{0,RIFLE}});run(2);};
    get_result=0;restart();open_wheel(0,LB);assert(on_screen()=="A STOW"&&said("not ready yet")&&!wheel_hint::gave_up);get_result=1;
    upload_answer=VISE_ERR_NOT_SUPPORTED;restart();open_wheel(0,LB);assert(on_screen()=="A STOW"&&said("did not take the picture"));upload_answer=VISE_OK;
    mock_gdi_fails=true;restart();open_wheel(0,LB);assert(on_screen()=="A STOW"&&wheel_hint::gave_up&&said("could not paint"));mock_gdi_fails=false;
    restart();uploads=0;logged.clear();open_wheel(0,LB);
    assert(on_screen().empty()&&sprites>0&&sprite_v==0&&uploads==1&&said("STOW ready, picture, button A")&&mock_gdi_objects==0);
    // Upper half white, lower half gray, corners see-through.
    const auto has=[&](int half,int red,int green,int blue){
        for(size_t i=dots.size()/2*static_cast<size_t>(half);i<dots.size()/2*static_cast<size_t>(half+1);i+=4)if(dots[i]==red&&dots[i+1]==green&&dots[i+2]==blue&&dots[i+3]==255)return true;
        return false;
    };
    assert(has(0,249,249,249)&&!has(1,249,249,249)&&has(1,103,103,103)&&dots[3]==0);
    pad=LB|A;run(2);assert(wheel.armed&&sprite_v==0.5f);pad=0;run();assert(hides(RIFLE));sprites=0;run(3);assert(sprites==0);
    reset({{0,RIFLE}});sprites=0;open_wheel(0,LB);assert(on_screen().empty()&&sprites>0&&uploads==1);pad=0;run(2);
    // With a gun in the bag the picture has the number too. Off the long gun only that part is drawn.
    {
        const float only_stow=sprite_w;reset({{0,RIFLE},{9,SHOTGUN}});press();run();assert(hides(RIFLE));left_is(SHOTGUN);sprites=0;open_wheel(0,LB);point(-1,0);
        const float both_parts=sprite_w;assert(uploads==2&&sprites>0&&both_parts>only_stow&&wheel_hint::text==wheel_hint::Offer);
        point(0,-1);assert(uploads==2&&wheel_hint::text==wheel_hint::Count&&sprite_w>0&&sprite_w+only_stow<=both_parts+20*4.0f/3+2);
        pad=0;run(2);at_trunk=true;sprites=0;open_wheel(0,LB);assert(wheel_input.open&&sprites==0);at_trunk=false; // not in the trunk's menu
        pad=0;run(2);reset({{0,RIFLE}});open_wheel(0,LB);assert(uploads==3&&sprite_w==only_stow);pad=0;run(2);uploads=1;
    }
    // The trunk's weapon menu: no STOW and no stow. If the runner cannot tell, STOW stays.
    at_trunk=true;reset({{0,RIFLE}});run(3);sprites=0;logged.clear();open_wheel(0,LB);pad=LB|A;run(2);
    assert(wheel_input.open&&sprites==0&&on_screen().empty()&&!wheel.armed&&said("not the normal wheel"));pad=0;run();assert(place[0]==RIFLE&&!hides(RIFLE));
    reset({{0,RIFLE}});run(3);sprites=0;tab_wheel();press();assert(sprites==0&&!wheel.armed);mock_keys[VK_TAB]=false;run();assert(place[0]==RIFLE&&!hides(RIFLE));
    // The guns can change slots there, so what was learned is forgotten.
    at_trunk=false;reset({{0,PISTOL},{9,RIFLE},{10,SHOTGUN}});tab_wheel();mouse(-1,0);close_tab();draw(RIFLE);run(80);assert(!slot_guns.empty());
    at_trunk=true;tab_wheel();run(20);mouse(-1,0);close_tab();run(80);assert(slot_guns.empty()&&said("Wheel slots forgotten"));
    prompt_answer=VISE_ERR_NOT_SUPPORTED;reset({{0,RIFLE}});run(3);sprites=0;open_wheel(0,LB);assert(sprites>0);pad=0;run(2);prompt_answer=VISE_OK;at_trunk=false;
    reset({{0,RIFLE}});sprites=0;tab_wheel();assert(sprites>0&&uploads==4&&said("picture, key F12"));mock_keys[VK_TAB]=false;run(2);
    reset({{0,RIFLE}});tab_wheel();mock_keys[VK_TAB]=false;run(2);
    buttons(0,PadLT,DOWN);sprite_fails=true;reset({{0,RIFLE}});open_wheel(0,LB);assert(on_screen()=="DOWN STOW"&&uploads==5&&said("could not be drawn"));sprite_fails=false;pad=0;run(2);
    buttons(0,PadLT,A);table_size=16;restart();open_wheel(0,LB);assert(wheel_hint::gave_up&&said("too old for pictures"));
    mock_core_module=nullptr;restart();open_wheel(0,LB);assert(wheel_hint::gave_up&&said("no pictures for mods")&&on_screen()=="A STOW");pad=0;run(2);
    // Switched off while open.
    reset({{0,RIFLE}});open_wheel(0,LB);settings.wheel_stow=false;run(1);assert(!wheel_input.open&&on_screen().empty());
    // LongGunsPerBag lowered to 1 while two are stowed: the second becomes visible.
    stow_both();settings.long_guns_per_bag=1;run(3);assert(hides(RIFLE)&&!second.active&&visible[10]);
    xinput_get_state=nullptr;pad_index=-1;

    // The probe logs the candidates and every gun's place, once per change.
    reset({{0,RIFLE},{9,SHOTGUN}});wheel_probe::last_text.clear();wheel_probe::last_carried.clear();wheel_probe::last_open=false;
    wheel_down=true;run(10);wheel_down=false;run(2);
    assert(said("WHEEL PROBE: open selected=0000ABCD current(0,0)=298D4E30"));
    assert(said("carried 0=298D4E30:00000000 9=CF339C0D:00000000")&&said("WHEEL PROBE: closed"));
    size_t lines=0;for(size_t at=0;(at=logged.find("selected=",at))!=std::string::npos;++at)++lines;assert(lines==2);

    // ---- Guns that are really put in the bag ----
    // Everything above ran with guns that are not in the weapon locker: those are hidden, as before.
    assert(moves_out==0&&moves_in==0);
    enum : uint32_t { LOCKER=40, SCOPE=41 };
    add(LOCKER,LUCIA,bag_store::LOCKER_HASH,bag_store::LOCKER_SLOT);
    for(uint32_t gun:{RIFLE,SHOTGUN,PISTOL,THIRD}){write32(records[gun],0x14,LOCKER);std::erase(children[LUCIA],gun);}
    set_children(LUCIA,children[LUCIA]);set_children(LOCKER,{RIFLE,SHOTGUN,PISTOL,THIRD});
    add(SCOPE,SHOTGUN,0xAAAA0001,0xBBBB0001);
    const auto fresh=[&](std::map<uint32_t,uint32_t> guns){reset(std::move(guns));moves_out=moves_in=draws=0;};
    const auto in_bag=[&](uint32_t gun){return point_of(gun)==99&&std::any_of(bag_store::state.guns.begin(),bag_store::state.guns.end(),[&](const auto& s){return u32(s.gun.bytes.data())==gun;});};
    const auto clean=[&]{assert(!bag_store::any());nothing_left_hidden();};
    // The chosen gun goes in, not the one in the off hand, and comes back into the hands.
    fresh({{0,SHOTGUN},{10,RIFLE}});press();run();
    assert(in_bag(SHOTGUN)&&point_of(RIFLE)==10&&moves_out==1&&said("in: ")&&said("SAME")&&!hidden.active&&visible[9]&&visible[10]);
    run(100);assert(in_bag(SHOTGUN)&&moves_in==0);
    press();run();assert(place[0]==SHOTGUN&&moves_in==1&&draws==1&&!said("DIFFERENT")&&!said("DO NOT SAVE"));clean();
    // Both, last in, first out.
    const auto both=[&]{fresh({{0,RIFLE},{9,SHOTGUN}});press();run();draw(SHOTGUN);press();run();assert(in_bag(RIFLE)&&in_bag(SHOTGUN));};
    both();press();run();assert(place[0]==SHOTGUN&&in_bag(RIFLE));
    press();run();assert(in_bag(SHOTGUN)&&in_bag(RIFLE)); // and back in
    press();run();put_away();run();press();run();assert(place[0]==RIFLE&&point_of(SHOTGUN)!=99);clean();
    // The bag is full: nothing moves while a third gun is in the hands. Put away, one comes out.
    both();place[0]=THIRD;press();run();assert(place[0]==THIRD&&in_bag(SHOTGUN)&&in_bag(RIFLE)&&moves_in==0&&said("the bag is full"));
    put_away();press();run();assert(place[0]==SHOTGUN&&in_bag(RIFLE)&&point_of(THIRD)!=99);
    both();place[10]=THIRD;place[9]=RIFLE+100;add(RIFLE+100,LOCKER,0xB371B958,0x7A78C04D);press();run();
    assert(in_bag(RIFLE)&&in_bag(SHOTGUN)&&!place.count(0)&&point_of(THIRD)==10&&moves_in==0&&draws==0&&said("two long guns are already carried"));
    // Three fit in a duffel. Another gun in the slot of a stowed one goes in too, and the last one comes out first.
    both();settings.long_guns_per_bag=3;place[0]=THIRD;press();run();assert(in_bag(RIFLE)&&in_bag(SHOTGUN)&&in_bag(THIRD)&&moves_out==3&&said("3 of 3 in the duffel"));
    place[0]=RIFLE+100;press();run();assert(place[0]==RIFLE+100&&bag_store::state.guns.size()==3&&moves_in==0&&said("the bag is full"));
    place.clear();press();run();assert(place[0]==THIRD);put_away();press();run();assert(place[0]==SHOTGUN&&in_bag(RIFLE));
    place.clear();press();run();assert(place[0]==RIFLE);clean();
    // A press right after another one does nothing (a bounced key).
    fresh({{0,RIFLE}});press();press();run();assert(in_bag(RIFLE)&&moves_out==1&&moves_in==0);
    comes_back=false;press();press();assert(said("still going into or out of the bag"));run();comes_back=true;assert(place[0]==RIFLE&&moves_out==1);
    // To the back without drawing.
    fresh({{0,RIFLE}});settings.retrieve_mode=1;press();run();press();run();assert(point_of(RIFLE)==9&&draws==0);clean();
    // From the wheel, and no STOW once the bag is full.
    fresh({{0,RIFLE},{9,SHOTGUN}});wheel_down=true;press();wheel_down=false;run(2);draw(SHOTGUN);run();assert(in_bag(SHOTGUN)&&point_of(RIFLE)!=99);
    both();place[0]=THIRD;assert(!can_offer_wheel_stow());
    // The wheel shows how many guns are in the bag (issue 20), here in the simple look.
    const auto wheel_word=[&](float down){wheel_down=true;run(1);turn_y=down;run(2);turn_y=0;wheel_hint::simple=true;return on_screen();};
    const auto close_wheel=[&]{wheel_down=false;run(40);};
    settings.keyboard.timing.enabled=true;
    // Nothing in the bag: STOW as before, and no number. One gun: the number too.
    fresh({{0,RIFLE}});assert(wheel_word(1).find("STOW")!=std::string::npos&&on_screen().find('(')==std::string::npos);close_wheel();
    press();run();assert(in_bag(RIFLE));place[0]=SHOTGUN;std::string seen=wheel_word(1);assert(seen.rfind("BAG (1/2) ",0)==0&&seen.find("STOW")!=std::string::npos);close_wheel();
    // Empty hands: the player sees that the gun is stored. Also on a pistol's place, with room for CUSTOMIZE.
    fresh({{0,RIFLE}});press();run();assert(place.empty()&&wheel_word(0)=="BAG (1/2)"&&!wheel_hint::customize);assert(wheel_word(-1)=="BAG (1/2)"&&wheel_hint::customize);close_wheel();
    // Full: only the number, and a press does nothing.
    both();place[0]=THIRD;assert(wheel_word(1)=="BAG (2/2)"&&!wheel.armed);press();assert(!wheel.armed&&!wheel_input.offer&&place[0]==THIRD);close_wheel();
    settings.language=Language::Spanish;assert(wheel_word(1)=="BOLSA (2/2)");close_wheel();
    settings.language=Language::French;assert(wheel_word(1)=="SAC (2/2)");close_wheel();settings.language=Language::English;
    // Taken back from the trunk: there is room again, so STOW is back. This was the player's video.
    place[0]=SHOTGUN;run(10);assert(wheel_word(1).rfind("BAG (1/2) ",0)==0&&on_screen().find("STOW")!=std::string::npos);close_wheel();
    // Bag dropped, in the hand, or another one: the guns come back, not drawn. A short gap changes nothing.
    both();set_children(BAGS,{});run(3);set_children(BAGS,{BAG});run(30);assert(in_bag(RIFLE)&&in_bag(SHOTGUN));
    both();set_children(BAGS,{});run(60);assert(point_of(RIFLE)!=99&&point_of(SHOTGUN)!=99&&moves_in==2&&draws==0);clean();
    both();write32(records[BAG],0x24,HAND_BAG_SLOT);run(60);clean();assert(moves_in==2);
    both();set_children(BAGS,{OTHER_BAG});run(60);clean();assert(moves_in==2);
    // No place on the body: they stay in the locker.
    both();place[0]=THIRD;place[9]=RIFLE+100;set_children(BAGS,{});run(60);assert(moves_in==0&&said("look in the trunk"));clean();
    // The second gun never goes into another bag.
    fresh({{0,RIFLE}});press();run();place[0]=SHOTGUN;set_children(BAGS,{OTHER_BAG});press();run(3);assert(moves_out==1);run(60);clean();
    // Vehicle: nothing moves during the ride, also with the bag in the hand slot.
    both();in_vehicle=true;write32(records[BAG],0x24,HAND_BAG_SLOT);run(200);press();run();assert(in_bag(RIFLE)&&moves_in==0);
    in_vehicle=false;run(20);assert(in_bag(RIFLE));write32(records[BAG],0x24,BAG_SLOT);run(100);assert(in_bag(RIFLE)&&in_bag(SHOTGUN)&&moves_in==0);
    // Loading a save or another character: forgotten, nothing is moved.
    both();player_gone=true;run(20);player_gone=false;run(5);assert(moves_in==0&&said("a save is loading"));clean();
    both();player_gone=true;run(3);player_gone=false;run(5);assert(in_bag(RIFLE));
    both();inventory_now=JASON_INVENTORY;run(2);inventory_now=LUCIA_INVENTORY;run(5);assert(moves_in==0);clean();
    // Taken from the trunk meanwhile, or sold.
    both();place[9]=SHOTGUN;run(10);assert(in_bag(RIFLE)&&bag_store::state.guns.size()==1&&said("on the body again"));
    {const auto copy=records[RIFLE];records.erase(RIFLE);run(10);clean();assert(said("no longer owned"));records[RIFLE]=copy;}
    // Emergency key, a lower limit, and a call that fails.
    both();mock_keys['P']=mock_keys[VK_CONTROL]=mock_keys[VK_SHIFT]=true;on_tick(nullptr,0);
    mock_keys['P']=mock_keys[VK_CONTROL]=mock_keys[VK_SHIFT]=false;run(60);clean();assert(moves_in==2);
    both();settings.long_guns_per_bag=1;run(40);assert(in_bag(RIFLE)&&point_of(SHOTGUN)!=99&&bag_store::state.guns.size()==1);
    fresh({{0,RIFLE}});move_fails=true;press();run();assert(hides(RIFLE)&&!bag_store::any());move_fails=false; // hidden instead
    both();move_fails=true;press();run();assert(in_bag(SHOTGUN));move_fails=false;press();run();assert(place[0]==SHOTGUN);
    // It has to be drawn to come back, and the loss of a gun is reported.
    fresh({{0,RIFLE}});press();run();comes_back=false;press();run();assert(place[0]==RIFLE&&draws==1);comes_back=true;clean();
    {const auto copy=records[RIFLE];fresh({{0,RIFLE}});gun_is_lost=true;press();run();assert(said("DO NOT SAVE"));clean();gun_is_lost=false;records[RIFLE]=copy;}
    // A found gun is hidden, also next to one that was put in.
    write32(records[RIFLE],0x24,0x1D2757A5);fresh({{0,RIFLE},{9,SHOTGUN}});press();run();assert(hides(RIFLE)&&moves_out==0);
    draw(SHOTGUN);press();run();assert(in_bag(SHOTGUN)&&hides(RIFLE));press();run();assert(place[0]==SHOTGUN&&hides(RIFLE)&&!bag_store::any());
    put_away();run();press();run();assert(place[0]==RIFLE);clean();
    std::cout<<"PASS: guns really in the bag\n";
    vise_plugin_shutdown(&host);assert(!hud);
    std::cout<<"PASS: two long guns per bag, weapon wheel stow, wheel probe\n";
    return 0; // bag_limits.cpp includes this file under another name
}
