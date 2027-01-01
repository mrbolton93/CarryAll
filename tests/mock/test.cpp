#include "CarryAll.cpp"
#include <cassert>
#include <map>
#include <vector>
#include <iostream>
#include <sstream>
static std::map<uint32_t,Record> records;
static std::map<uint32_t,std::vector<uint32_t>> children;
static std::map<std::string,uint64_t> hashes;
static std::map<uint64_t,std::string> names;
static bool holstered=false,visible=true,in_vehicle=false,point_available=true;
static bool predicate=false,entering=false,entry_probe_available=true,duplicate_point=false;
static bool restore_failure=false,draw_success=true,pad_connected=true;
// Worn parachute prop: present near the player and attached to the player.
static bool prop_near=false,prop_attached=true;
static uint64_t prop_model=PARACHUTE_MODEL;
static float head_height=1.38f; // above the feet; negative = bone missing
static uint32_t offhand=0,pistol=0,second_pistol=0,expected_draw=3;
static uint32_t mock_inventory=LUCIA_INVENTORY;
static unsigned holster_calls=0,draw_calls=0,hide_calls=0,restore_calls=0,child_reads=0;
static XINPUT_STATE mock_pad{};
static DWORD WINAPI get_pad(DWORD slot,XINPUT_STATE* output){
    if(slot!=0||!pad_connected)return 1167;
    *output=mock_pad;return ERROR_SUCCESS;
}
static void write32(Record& r,size_t offset,uint32_t value){std::memcpy(r.bytes.data()+offset,&value,4);}
static void add(uint32_t id,uint32_t parent,uint32_t hash,uint32_t slot){
    Record r{};write32(r,0,id);write32(r,0x10,hash);write32(r,0x14,parent);write32(r,0x24,slot);
    records[id]=r;
    if(parent){children[parent].push_back(id);write32(records[parent],0x38,static_cast<uint32_t>(children[parent].size()));}
}
static void drop(){children[4].clear();write32(records[4],0x38,0);}
static void pickup(){children[4]={5};write32(records[4],0x38,1);}
// Incomplete record: any nonzero item hash is a valid bag type.
static void child_changes(){write32(records[5],0x10,0);}
static void child_returns(){write32(records[5],0x10,CANDIDATE_HASH);}
static int resolve(void*,vise_str_view_t v,uint64_t* out){
    std::string n(v.data,v.size);
    if(!hashes.count(n)){auto h=hashes.size()+1;hashes[n]=h;names[h]=n;}
    *out=hashes[n];return VISE_OK;
}
static int game_says=0; // which language the pretend game speaks
static int invoke_native(void*,uint64_t hash,vise_native_ctx_v1* c){
    if(hash==GET_LABEL){ // the game's words: 0 English, 1 French, 2 German, 4 Spanish, 11 Mexican Spanish, 12 Portuguese
        assert(c->arg_count==3&&c->args[2]==64);if(game_says<0)return VISE_ERR_NOT_SUPPORTED;
        const bool greet=c->args[0]==label_hash("interact_greet");assert(greet||c->args[0]==label_hash("interact_open"));
        const std::string w=game_says==0?(greet?"Greet":"Open"):game_says==1?(greet?"Saluer":"Ouvrir"):game_says==2?(greet?"Gr\u00fc\u00dfen":"\u00d6ffnen"):
            game_says==12?(greet?"Cumprimentar":"Abrir"):(greet?"Saludar":"Abrir");
        std::memcpy(reinterpret_cast<void*>(c->args[1]),w.c_str(),w.size()+1);c->return_count=1;c->returns[0]=w.size();return VISE_OK;}
    if(hash==0xE7A37576779202C1ULL){ // INVENTORY_GET_GUID_FROM_ITEMID(inventory, parent, item, slot, out)
        assert(c->arg_count==5);
        const uint32_t parent=u32(reinterpret_cast<const unsigned char*>(c->args[1]));
        c->return_count=1;c->returns[0]=0;
        for(const auto& [id,r]:records){
            // The mock's root record has no parent, so a zero parent means "anywhere".
            if((parent&&u32(r.bytes.data()+0x14)!=parent)||u32(r.bytes.data()+0x10)!=c->args[2]||
               u32(r.bytes.data()+0x24)!=c->args[3])continue;
            std::memcpy(reinterpret_cast<void*>(c->args[4]),r.bytes.data(),16);c->returns[0]=1;break;
        }
        return VISE_OK;
    }
    auto n=hash==0xE2DA35F466854298ULL?std::string("PED::IS_PED_IN_ANY_VEHICLE"):
        hash==0xE5D157829F6B52FEULL?std::string("PED::GET_VEHICLE_PED_IS_IN"):
        hash==0xC2A86DC7ED046A01ULL?std::string("WEAPON::SET_CURRENT_PED_WEAPON_BY_GUID"):names.at(hash);
    c->return_count=1;c->returns[0]=1;auto* a=c->args;
    auto putguid=[&](uint64_t p,uint32_t id){std::memcpy(reinterpret_cast<void*>(p),records.at(id).bytes.data(),16);};
    auto recid=[](uint64_t p){return u32(reinterpret_cast<const unsigned char*>(p));};
    if(n=="PLAYER::PLAYER_PED_ID"){c->return_count=2;c->returns[0]=100;c->returns[1]=101;}
    else if(n=="INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED")c->returns[0]=mock_inventory;
    else if(n=="WEAPON::_GET_CURRENT_PED_WEAPON_GUID"){if(holstered)c->returns[0]=0;else putguid(a[2],3);}
    else if(n=="INVENTORY::INVENTORY_GET_INVENTORY_ITEM"){
        auto id=recid(a[1]);if(records.count(id))std::memcpy(reinterpret_cast<void*>(a[2]),records.at(id).bytes.data(),128);else c->returns[0]=0;
    }else if(n=="INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_CHILD"){
        ++child_reads;auto& list=children[recid(a[1])];
        if(a[2]>=list.size())c->returns[0]=0;else std::memcpy(reinterpret_cast<void*>(a[3]),records.at(list[a[2]]).bytes.data(),128);
    }else if(n=="WEAPON::GET_PED_WEAPON_GUID_AT_ATTACH_POINT"){
        if(a[3]==10&&offhand)putguid(a[2],offhand);
        else if(a[3]==2&&pistol)putguid(a[2],pistol);
        else if(a[3]==3&&second_pistol)putguid(a[2],second_pistol);
        else if((!holstered&&a[3]==0)||(holstered&&((a[3]==9&&point_available)||(a[3]==10&&duplicate_point))))putguid(a[2],3);else c->returns[0]=0;
    }else if(n=="WEAPON::_GET_DEFAULT_UNARMED_WEAPON_HASH")c->returns[0]=0x5595784f;
    else if(n=="WEAPON::SET_CURRENT_PED_WEAPON"){
        assert(a[2]==0x5595784f && c->arg_count==8 && a[3]==(settings.stow_animation==0?1u:0u));
        ++holster_calls;if(a[3])holstered=true; // only forced call is immediate
    }else if(n=="WEAPON::_SET_PED_WEAPON_ATTACH_POINT_VISIBILITY"){
        if(a[2]==10){assert(a[3]!=0);return VISE_OK;} // the second gun's place is only shown here, see two_guns.cpp
        assert(a[2]==9);if(a[3]&&restore_failure)return VISE_ERR_NOT_SUPPORTED;
        visible=a[3]!=0;if(visible)++restore_calls;else ++hide_calls;
    }else if(n=="ENTITY::DOES_ENTITY_EXIST"){}
    else if(n=="ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME"){
        assert(c->arg_count==3);c->returns[0]=head_height<0?0xFFFFFFFFu:a[2]==0x34C53E77u?1:a[2]==0x3EC3BB37u?2:a[2]==0xAFCE3373u?3:99;
    }else if(n=="ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE"){
        assert(c->arg_count==3&&a[2]>=1&&a[2]<=3);const float z=a[2]==1?50+head_height:a[2]==2?49.9f:50.1f;uint32_t bits{};
        std::memcpy(&bits,&z,4);c->return_count=2;c->returns[0]=0x77;c->returns[1]=0xDEAD00000000ull|bits;
    }
    else if(n=="ENTITY::GET_ENTITY_COORDS"){assert(c->arg_count==3&&a[2]==1);c->return_count=2;c->returns[0]=0x55;c->returns[1]=0x66;}
    else if(n=="OBJECT::GET_CLOSEST_OBJECT_OF_TYPE"){
        assert(c->arg_count==6&&a[0]==0x55&&a[1]==0x66&&a[2]==0x40000000&&a[3]==PARACHUTE_MODEL&&a[4]==0);
        c->return_count=2;c->returns[0]=prop_near&&a[5]==0?700:0;c->returns[1]=0;
    }else if(n=="ENTITY::GET_ENTITY_MODEL"){assert(c->arg_count==2);c->returns[0]=a[0]==700?prop_model:0x99;}
    else if(n=="ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY"){assert(c->arg_count==4&&a[2]==100&&a[3]==101);c->returns[0]=a[0]==700&&prop_attached;}
    // Live v0.4.0: the VISE object list crashed the game; IS_ENTITY_VISIBLE has no known signature.
    else if(n=="ENTITY::IS_ENTITY_VISIBLE"||n.rfind("VISE::_POOL",0)==0){assert(!"unsafe native");}
    else if(n=="PED::IS_PED_IN_ANY_VEHICLE"){assert(c->arg_count==5);c->returns[0]=predicate;}
    else if(n=="PED::IS_PED_GETTING_INTO_A_VEHICLE"){assert(c->arg_count==2);if(!entry_probe_available)return VISE_ERR_NOT_SUPPORTED;c->returns[0]=entering;}
    else if(n=="PED::GET_VEHICLE_PED_IS_IN"){assert(c->arg_count==3&&a[2]==1);c->return_count=2;c->returns[0]=in_vehicle?0x1212:0;c->returns[1]=0;}
    else if(n=="WEAPON::SET_CURRENT_PED_WEAPON_BY_GUID"){
        assert(c->arg_count==8&&recid(a[2])==expected_draw&&a[3]==(settings.retrieve_animation==0?1u:0u)&&a[7]==4);
        assert(visible&&!hidden.active);++draw_calls;if(draw_success&&a[3])holstered=false;
    }else{std::cerr<<"unexpected native "<<n<<"\n";return VISE_ERR_INVALID_ARG;}
    return VISE_OK;
}
static void logger(void*,int,vise_str_view_t v){std::cout<<std::string(v.data,v.size)<<"\n";}
static int reg(void*,void(*)(void*,double),void*,vise_handle_t*){return VISE_OK;}
static int unreg(void*,vise_handle_t){return VISE_OK;}
static void check(){last_check=Clock::now()-std::chrono::seconds(2);maintain_visibility();}
static void run_quick(){
    holstered=false;start_quick();
    for(int i=0;i<100&&quick.phase!=QuickPhase::Idle;++i){
        if(quick.phase==QuickPhase::WaitHolster){
            quick.next={};
            if(settings.stow_animation==1){
                holstered=true;
                if(quick.stable_since!=Clock::time_point{})quick.stable_since=Clock::now()-std::chrono::milliseconds(300);
            }
        }
        advance_quick();
    }
    assert(quick.phase==QuickPhase::Idle&&hidden.active&&!visible);
}
static std::string read_text(const fs::path& path) {
    std::ifstream in(path,std::ios::binary);
    assert(in);
    return {std::istreambuf_iterator<char>(in),std::istreambuf_iterator<char>()};
}
static void rolling_log_tests() {
    assert(fs::exists(local_log_path));
    assert(read_text(local_log_path).find("2026-12-27 13:14:15.123 [INFO] [CarryAll] Session start")!=std::string::npos);
    for (unsigned i=0;i<3;++i) {
        fs::resize_file(local_log_path,LOG_LIMIT);
        const auto msg="[CarryAll] Rotation test "+std::to_string(i);
        log(msg.c_str());
        assert(fs::file_size(local_log_path)<LOG_LIMIT);
        assert(fs::file_size(log_backup(1))==LOG_LIMIT);
        assert(read_text(local_log_path).find(msg)!=std::string::npos);
    }
    assert(fs::file_size(log_backup(2))==LOG_LIMIT);
    assert(read_text(log_backup(1)).find("Rotation test 1")!=std::string::npos);
    assert(read_text(log_backup(2)).find("Rotation test 0")!=std::string::npos);
    assert(!fs::exists(fs::path("CarryAll.log.3")));
    // Failure does not alter state or suppress the host logger.
    const auto saved=local_log_path;
    local_log_path=fs::path("blocked-log");
    fs::create_directory(local_log_path);
    log("[CarryAll] Failure test");
    assert(local_log_warned);
    local_log_path=saved;
}
static void gesture_tests(){
    const auto t=Clock::now();InputTiming timing;
    auto ms=[&](int n){return t+std::chrono::milliseconds(n);};
    for(int mode:{0,3}){
        timing.mode=mode;Gesture g{};
        assert(!g.update(true,timing,ms(0)));assert(!g.update(false,timing,ms(1)));
        assert(g.update(true,timing,ms(2)));assert(!g.update(true,timing,ms(1000)));
        assert(!g.update(false,timing,ms(1001)));assert(g.update(true,timing,ms(1002)));
    }
    {Gesture g{};timing.mode=1;timing.hold_ms=500;
        assert(!g.update(false,timing,ms(0)));assert(!g.update(true,timing,ms(1)));
        assert(!g.update(true,timing,ms(500)));assert(g.update(true,timing,ms(501)));
        assert(!g.update(true,timing,ms(1000)));assert(!g.update(false,timing,ms(1001)));}
    {Gesture g{};timing.mode=2;timing.double_tap_ms=300;
        assert(!g.update(false,timing,ms(0)));assert(!g.update(true,timing,ms(1)));
        assert(!g.update(false,timing,ms(10)));assert(g.update(true,timing,ms(200)));
        assert(!g.update(false,timing,ms(201)));assert(!g.update(true,timing,ms(500)));
        assert(!g.update(false,timing,ms(501)));assert(!g.update(true,timing,ms(900)));}
}
int main(){
    add(1,0,INVENTORY_ROOT_HASH,INVENTORY_ROOT_SLOT);
    add(2,1,CHARACTER_BRANCH_HASH,LUCIA_BAG_BRANCH);add(3,2,0x298d4e30,0x7a78c04d);
    add(4,2,BAG_PARENT_HASH,BAG_PARENT_SLOT);add(5,4,CANDIDATE_HASH,BAG_SLOT);
    add(9,1,CHARACTER_BRANCH_HASH,JASON_BAG_BRANCH);add(6,9,BAG_PARENT_HASH,BAG_PARENT_SLOT);
    add(7,2,0xabc,0);
    for(uint32_t i=10;i<610;++i)add(i,7,0xabc,0);
    vise_host_api_v1 host{};host.size=sizeof(host);host.abi_major=1;host.abi_minor=1;
    host.log=logger;host.register_tick=reg;host.unregister_tick=unreg;host.invoke_native=invoke_native;host.resolve_native_name=resolve;
    vise_plugin_info_v1 info{};assert(vise_plugin_init(&host,&info)==VISE_OK);
    assert(fs::exists(config_path()));
    rolling_log_tests();
    assert(settings.stow_animation==1&&settings.retrieve_animation==1&&settings.controller.primary==PadLT&&settings.controller.secondary==XINPUT_GAMEPAD_DPAD_DOWN);
    gesture_tests();
    {
        std::istringstream input("[Gameplay]\nStowAnimation=0\nRetrieveAnimation=0\nRetrieveMode=1\n[Controller]\nButton=RB\nInputMode=2\nDoubleTapMs=250\n");
        read_settings(input);assert(settings.stow_animation==0&&settings.retrieve_animation==0&&settings.retrieve_mode==1&&settings.controller.timing.mode==2&&settings.controller.primary==XINPUT_GAMEPAD_RIGHT_SHOULDER);
        settings=Settings{};
        std::istringstream legacy("[Keybinds]\nStow=Alt+F8\n");
        read_settings(legacy);assert(settings.keyboard.primary.key==VK_F1+7&&settings.keyboard.primary.alt);
    }
    settings=Settings{};
    settings.long_guns_per_bag=1;settings.wheel_stow=false; // one gun here; two_guns.cpp tests both
    assert(settings.sling_without_bag);settings.sling_without_bag=false; // tested separately below
    // Non-forced holster waits for original back point and settling period.
    start_quick();for(int i=0;i<100&&quick.phase!=QuickPhase::WaitHolster;++i)advance_quick();
    assert(quick.phase==QuickPhase::WaitHolster&&!holstered&&visible);
    quick.next={};advance_quick();assert(!hidden.active&&visible);
    holstered=true;quick.next={};advance_quick();assert(!hidden.active&&visible&&quick.stable_since!=Clock::time_point{});
    quick.next={};quick.stable_since=Clock::now()-std::chrono::milliseconds(300);advance_quick();
    assert(hidden.active&&!visible&&child_reads<30);
    // Animated unsling restores visibility before the native selection; the
    // engine completes the asynchronous selection later (mocked here).
    toggle_stow();advance_draw();assert(!hidden.active&&visible&&holstered&&draw_calls==1&&draw_check.active);
    holstered=false;draw_check.next={};advance_draw();assert(!draw_check.active);
    // Timeout never creates another weapon or forces a different selection.
    run_quick();toggle_stow();assert(draw_check.active&&visible&&holstered);
    draw_check.next={};draw_check.deadline=Clock::now()-std::chrono::seconds(1);advance_draw();
    assert(!draw_check.active&&visible&&holstered&&draw_calls==2);
    settings.stow_animation=0;settings.retrieve_animation=0;run_quick();
    toggle_stow();advance_draw();assert(!hidden.active&&visible&&!holstered&&draw_calls==3&&!draw_check.active);
    // Back-only never draws, regardless of the animation setting.
    settings.retrieve_mode=1;settings.retrieve_animation=1;run_quick();
    toggle_stow();assert(!hidden.active&&holstered&&visible&&draw_calls==3);
    settings.retrieve_mode=0;
    // Controller default LT+DPadDown, actual dispatcher. Trigger alone is insufficient.
    holstered=false;xinput_get_state=get_pad;on_tick(nullptr,0);assert(pad_index==0);
    mock_pad.Gamepad.bLeftTrigger=100;on_tick(nullptr,0);assert(quick.phase==QuickPhase::Idle);
    mock_pad.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;on_tick(nullptr,0);
    for(int i=0;i<100&&quick.phase!=QuickPhase::Idle;++i)on_tick(nullptr,0);
    assert(hidden.active&&!visible);on_tick(nullptr,0);assert(hidden.active);
    mock_pad={};on_tick(nullptr,0);
    // Issue 12: impatient second and third presses, during the bag search and during the
    // holster animation, must not stop the stow. Emergency restore still does.
    {
        const auto press=[]{
            mock_pad={};on_tick(nullptr,0);
            mock_pad.Gamepad.bLeftTrigger=100;mock_pad.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;on_tick(nullptr,0);
        };
        assert(restore_visibility());holstered=false;settings.stow_animation=1;
        const auto holsters=holster_calls,draws=draw_calls;
        press();assert(quick.phase==QuickPhase::Ascend);
        press();assert(quick.phase!=QuickPhase::Idle&&holster_calls==holsters);
        for(int i=0;i<100&&quick.phase!=QuickPhase::WaitHolster;++i)on_tick(nullptr,0);
        assert(quick.phase==QuickPhase::WaitHolster&&holster_calls==holsters+1);
        press();assert(quick.phase==QuickPhase::WaitHolster&&holster_calls==holsters+1);
        assert(read_text(local_log_path).find("Press ignored: still stowing")!=std::string::npos);
        holstered=true;quick.next={};on_tick(nullptr,0);
        quick.next={};quick.stable_since=Clock::now()-std::chrono::milliseconds(300);on_tick(nullptr,0);
        assert(quick.phase==QuickPhase::Idle&&hidden.active&&!visible&&draw_calls==draws);
        // After the stow, the next press retrieves as before.
        press();assert(!hidden.active&&visible);draw_check={};
        // A stow that cannot finish still ends by itself, and then a press works again.
        holstered=false;press();
        for(int i=0;i<100&&quick.phase!=QuickPhase::WaitHolster;++i)on_tick(nullptr,0);
        quick.next={};quick.deadline=Clock::now()-std::chrono::seconds(1);on_tick(nullptr,0);
        assert(quick.phase==QuickPhase::Idle&&!hidden.active&&visible);
        press();assert(quick.phase==QuickPhase::Ascend);quick={};
        settings.stow_animation=0;run_quick();mock_pad={};on_tick(nullptr,0);
    }
    // Reproduce an engine visibility reset BEFORE vehicle entry is confirmed.
    // A short child gap may reassert only the existing original override.
    auto r=restore_calls,h=hide_calls;child_changes();visible=true;last_check=Clock::now()-std::chrono::milliseconds(60);maintain_visibility();
    assert(hidden.suspended&&hidden.override_applied&&!visible&&restore_calls==r&&hide_calls==h+1);
    // Direct entering predicate goes true before either old probe.
    entering=true;visible=true;check();assert(hidden.vehicle_seen&&hidden.child_gap_extended&&!visible&&restore_calls==r);
    auto extended=hidden.child_gap_until;visible=true;check();assert(!visible&&hidden.child_gap_until==extended);
    entering=false;in_vehicle=true;visible=true;check();assert(!visible&&hidden.child_gap_until==extended);
    child_returns();visible=true;check();assert(!visible&&hidden.active&&restore_calls==r);
    in_vehicle=false;check();assert(!hidden.suspended&&!visible&&restore_calls==r);
    // Real drop/trunk: immediately restore, never reacquire on empty parent.
    drop();check();assert(hidden.suspended&&visible&&!hidden.override_applied);
    hidden.resume_deadline=Clock::now()-std::chrono::seconds(1);check();assert(!hidden.active&&visible);
    pickup();run_quick();
    // Never retain an override if attachment no longer identifies original weapon.
    child_changes();point_available=false;check();assert(visible&&!hidden.override_applied);
    in_vehicle=true;check();assert(visible);
    child_returns();point_available=true;check();assert(!visible);
    in_vehicle=false;check();assert(!visible&&!hidden.suspended);
    assert(restore_visibility());run_quick();
    // Vehicle gap cannot be extended indefinitely and an empty parent on
    // entry immediately releases the override, even during a transition.
    entering=true;child_changes();check();assert(hidden.child_gap_extended&&!visible);
    hidden.child_gap_until=Clock::now()-std::chrono::seconds(1);visible=true;h=hide_calls;check();assert(visible&&!hidden.override_applied&&hide_calls==h);
    child_returns();check();assert(!visible&&hidden.override_applied);
    child_changes();check();assert(!visible);drop();check();assert(visible&&!hidden.override_applied);
    entering=false;pickup();child_returns();check();assert(!visible&&!hidden.suspended);
    // Duplicate attachment must never sustain an override in an uncertain gap.
    child_changes();duplicate_point=true;h=hide_calls;check();assert(visible&&!hidden.override_applied&&hide_calls==h);
    duplicate_point=false;child_returns();check();assert(!visible);
    // Optional entry native missing: old vehicle probes still work.
    entry_probe_available=false;in_vehicle=true;check();assert(hidden.vehicle_seen&&!visible);
    in_vehicle=false;check();assert(!hidden.suspended&&!visible);entry_probe_available=true;
    // Child gap on foot expires even if no car detection.
    child_changes();check();assert(!visible);
    hidden.child_gap_until=Clock::now()-std::chrono::seconds(1);check();assert(visible&&!hidden.override_applied);
    child_returns();check();assert(!visible);
    restore_failure=true;assert(!restore_visibility()&&hidden.cancel_requested);
    h=hide_calls;check();assert(hide_calls==h);restore_failure=false;check();assert(!hidden.active&&visible);
    // Changed GUID never triggers a re-hide.
    run_quick();drop();check();add(8,4,CANDIDATE_HASH,BAG_SLOT);check();assert(!hidden.active&&visible);
    // Real regression: both protagonists have their own branch in a shared
    // root. Each must be able to stow with their own bag, never the other's.
    add(610,6,SECOND_BAG_HASH,BAG_SLOT); // Jason's observed second variant
    auto attempt_refused=[&](){
        holstered=false;auto before=holster_calls, hides=hide_calls;start_quick();
        for(int i=0;i<100&&quick.phase!=QuickPhase::Idle;++i)advance_quick();
        assert(quick.phase==QuickPhase::Idle&&!hidden.active&&visible&&holster_calls==before&&hide_calls==hides);
    };
    run_quick();assert(same_guid(hidden.parent,guid_at(records[4],0)));
    // Handoff/removal while already hidden: partner's valid bag cannot take
    // over the original player's stow or keep the weapon concealed.
    drop();check();assert(visible&&!hidden.override_applied);
    hidden.resume_deadline=Clock::now()-std::chrono::seconds(1);check();assert(!hidden.active&&visible);
    attempt_refused(); // Lucia has none; Jason only
    mock_inventory=JASON_INVENTORY;
    run_quick();assert(same_guid(hidden.parent,guid_at(records[6],0)));assert(restore_visibility());
    pickup();run_quick();assert(same_guid(hidden.parent,guid_at(records[6],0)));assert(restore_visibility());
    // Manual path must not bypass the owner or choose the other character.
    holstered=true;prepared={mock_inventory,guid_at(records[3],0),guid_at(records[4],0),true,guid_at(records[5],0)};
    hide_prepared_weapon();assert(!hidden.active&&visible);
    prepared={mock_inventory,guid_at(records[3],0),guid_at(records[6],0),true,guid_at(records[610],0)};
    hide_prepared_weapon();assert(hidden.active&&!visible);assert(restore_visibility());
    // A formerly verified, cached parent transferred under the other branch
    // must restore immediately, including on a confirmed vehicle transition.
    run_quick();write32(records[6],0x14,2);entering=true;check();
    assert(!hidden.active&&visible);entering=false;write32(records[6],0x14,9);
    // Unverified owner data releases visibility but can only resume after
    // the same original bag and the correct ancestry return.
    run_quick();auto owner_record=records[9];records.erase(9);in_vehicle=true;check();
    assert(hidden.active&&hidden.suspended&&visible&&!hidden.override_applied);
    records[9]=owner_record;check();assert(!visible);in_vehicle=false;check();assert(!hidden.suspended);
    assert(restore_visibility());
    // Duplicate back slots stay ambiguous. Extra bags in the partner branch
    // never block a valid current back bag.
    add(611,6,CANDIDATE_HASH,BAG_SLOT);attempt_refused();
    mock_inventory=LUCIA_INVENTORY;run_quick();assert(restore_visibility());
    children[6].clear();write32(records[6],0x38,0);mock_inventory=JASON_INVENTORY;attempt_refused();
    mock_inventory=0xc0000004;attempt_refused();mock_inventory=LUCIA_INVENTORY;
    drop();attempt_refused(); // neither protagonist has a bag
    pickup();
    // Live v0.3.6 regression: bags from other sources use item hash 970D49AE.
    // The verified owner, container and back slot decide, not the item hash.
    for (uint32_t type:{0x970D49AEu,0xABCDEF12u}) {
        write32(records[5],0x10,type);run_quick();
        assert(same_guid(hidden.bag,guid_at(records[5],0)));
        in_vehicle=true;check();assert(hidden.active&&!visible);
        in_vehicle=false;check();assert(hidden.active&&!hidden.suspended&&!visible);
        // The same bag type in hand only must still be refused.
        assert(restore_visibility());
        write32(records[5],0x24,HAND_BAG_SLOT);attempt_refused();
        write32(records[5],0x24,BAG_SLOT);
        // Under the other character's branch it must still be refused.
        write32(records[4],0x14,9);attempt_refused();write32(records[4],0x14,2);
        // A complete snapshot can prepare manual stow for it as well.
        holstered=false;start_scan();
        for(int i=0;i<2000&&scan.phase!=Phase::Idle;++i)advance_scan();
        assert(prepared.ready&&same_guid(prepared.bag,guid_at(records[5],0)));
        prepared={};
    }
    // An incomplete record, or a bag outside the known slots, is rejected.
    child_changes();attempt_refused();
    assert(read_text(local_log_path).find("bag validation: child changed")!=std::string::npos);
    child_returns();
    write32(records[5],0x24,0xDEADBEEF);attempt_refused();
    write32(records[5],0x24,BAG_SLOT);
    start_quick();holstered=true;
    for(int i=0;i<100&&quick.phase!=QuickPhase::Idle;++i)advance_quick();
    assert(!hidden.active&&visible&&read_text(local_log_path).find("held weapon GUID unavailable")!=std::string::npos);
    // Actual observed hand slot: both protagonists may have two bags.
    // Both list orders must select by slot, not the first record.
    add(620,4,SECOND_BAG_HASH,HAND_BAG_SLOT);
    children[4]={620,5};run_quick();
    assert(same_guid(hidden.bag,guid_at(records[5],0)));
    // Adding/removing the secondary item (including during entry/exit)
    // must not release the original back bag's stow.
    pickup();r=restore_calls;check();assert(hidden.active&&!visible&&restore_calls==r);
    children[4]={5,620};write32(records[4],0x38,2);
    entering=true;check();assert(hidden.active&&!visible&&restore_calls==r);
    entering=false;in_vehicle=true;pickup();check();
    assert(hidden.active&&!visible&&restore_calls==r);
    in_vehicle=false;check();assert(hidden.active&&!visible);
    // Live v0.3.5 regression: on vehicle entry the game moves the worn bag to
    // the hand slot (same GUID) about 0.5 s after the entering predicate.
    r=restore_calls;entering=true;check();
    write32(records[5],0x24,HAND_BAG_SLOT);visible=true;check();
    assert(hidden.active&&!visible&&restore_calls==r);
    entering=false;in_vehicle=true;visible=true;check();
    assert(hidden.active&&!visible&&restore_calls==r);
    // On exit the bag may stay in hand briefly before returning to the back.
    in_vehicle=false;visible=true;check();
    assert(hidden.active&&hidden.suspended&&!visible&&restore_calls==r);
    write32(records[5],0x24,BAG_SLOT);check();
    assert(hidden.active&&!hidden.suspended&&!visible&&restore_calls==r);
    // If it never returns to the back, the bounded wait ends the stow.
    entering=true;check();write32(records[5],0x24,HAND_BAG_SLOT);check();
    entering=false;check();assert(hidden.active&&!visible);
    hidden.resume_deadline=Clock::now()-std::chrono::seconds(1);check();
    assert(!hidden.active&&visible);
    write32(records[5],0x24,BAG_SLOT);
    // Uncertain weapon attachment still releases the override in a vehicle.
    run_quick();entering=true;check();write32(records[5],0x24,HAND_BAG_SLOT);
    point_available=false;check();assert(hidden.active&&visible&&!hidden.override_applied);
    point_available=true;check();assert(!visible);
    // A different bag in hand, with no back bag, is not the original.
    children[4]={620};write32(records[4],0x38,1);check();assert(!hidden.active&&visible);
    entering=false;write32(records[5],0x24,BAG_SLOT);pickup();
    // With no vehicle involved, moving the bag to the hand still ends the stow.
    run_quick();write32(records[5],0x24,HAND_BAG_SLOT);check();
    assert(!hidden.active&&visible);write32(records[5],0x24,BAG_SLOT);
    // Vehicle persistence disabled: no exception.
    settings.resume_after_vehicle=false;run_quick();entering=true;
    write32(records[5],0x24,HAND_BAG_SLOT);check();assert(!hidden.active&&visible);
    write32(records[5],0x24,BAG_SLOT);entering=false;settings.resume_after_vehicle=true;
    run_quick();
    // A replacement back bag must not inherit an existing stow, even if the
    // original GUID is still present in the hand slot during vehicle entry.
    children[4]={5,620};write32(records[4],0x38,2);
    write32(records[5],0x24,HAND_BAG_SLOT);write32(records[620],0x24,BAG_SLOT);
    entering=true;check();assert(!hidden.active&&visible);
    entering=false;
    // Now explicit new stow binds to the new back bag regardless of order.
    run_quick();assert(same_guid(hidden.bag,guid_at(records[620],0)));
    children[4]={5};write32(records[4],0x38,1);check();
    assert(!hidden.active&&visible); // hand-only: restore, never resume
    attempt_refused();
    // Restoring the back slot (same original) requires a fresh deliberate input.
    write32(records[5],0x24,BAG_SLOT);write32(records[620],0x24,HAND_BAG_SLOT);
    pickup();check();assert(!hidden.active&&visible);
    // Known bag elsewhere, and a valid hand-only bag, must not qualify.
    children[4]={620};write32(records[4],0x38,1);attempt_refused();pickup();
    // Two independent known slots but same identity is inconsistent.
    children[4]={5,5};write32(records[4],0x38,2);attempt_refused();pickup();
    children[4]={5,620};write32(records[4],0x38,2);
    write32(records[620],0x14,6);attempt_refused();write32(records[620],0x14,4);
    // More than two, duplicate hand slots, unknown second slot and failed
    // child reads all fail closed before holster.
    add(621,4,CANDIDATE_HASH,HAND_BAG_SLOT);attempt_refused();
    children[4]={620,621};write32(records[4],0x38,2);attempt_refused();
    children[4]={5,620};write32(records[620],0x24,0xF0000000);attempt_refused();
    write32(records[620],0x24,HAND_BAG_SLOT);
    children[4]={5};write32(records[4],0x38,2);attempt_refused();pickup();
    // Manual preparation binds an exact back instance, not just the parent.
    holstered=true;
    prepared={mock_inventory,guid_at(records[3],0),guid_at(records[4],0),true,guid_at(records[5],0)};
    children[4]={5,620};write32(records[4],0x38,2);
    write32(records[5],0x24,HAND_BAG_SLOT);write32(records[620],0x24,BAG_SLOT);
    hide_prepared_weapon();assert(!hidden.active&&visible);
    write32(records[5],0x24,BAG_SLOT);write32(records[620],0x24,HAND_BAG_SLOT);
    pickup();
    // Jason two bags with both Lucia bags present: ownership and slot checks.
    children[4]={620,5};write32(records[4],0x38,2);
    children[6]={610};write32(records[6],0x38,1);
    add(622,6,CANDIDATE_HASH,HAND_BAG_SLOT);
    mock_inventory=JASON_INVENTORY;run_quick();
    assert(same_guid(hidden.bag,guid_at(records[610],0)));
    toggle_stow();advance_draw();assert(!hidden.active&&visible);
    mock_inventory=LUCIA_INVENTORY;
    // Confirm hand can be unknown hash without becoming a back candidate;
    // a known back is still independently verified.
    write32(records[620],0x10,0x12345678);run_quick();assert(restore_visibility());
    write32(records[620],0x10,SECOND_BAG_HASH);
    // Storage slots are report hints only, independent of a character bag.
    add(623,7,STORAGE_CONTAINER_LARGE,BAG_STORAGE_SLOT);
    add(624,623,CANDIDATE_HASH,0x4161789E);
    add(625,624,0x65432100,0xE2F17C38);
    // Unknown-hash and unknown-slot descendants, plus known bags elsewhere.
    add(612,7,BAG_PARENT_HASH,0x12345678);
    add(613,612,0xABCDEF55,BAG_SLOT);
    add(614,612,0xABCDEF66,0x87654321);
    add(615,7,CANDIDATE_HASH,0x11111111);
    // Confirm the full diagnostic traversal keeps both records but only
    // prepares the current character's manual fallback candidate.
    children[6]={610};write32(records[6],0x38,1);holstered=false;
    start_scan();for(int i=0;i<2000&&scan.phase!=Phase::Idle;++i)advance_scan();
    assert(scan.phase==Phase::Idle&&prepared.ready&&same_guid(prepared.bag_parent,guid_at(records[4],0))&&same_guid(prepared.bag,guid_at(records[5],0)));
    std::string reports;
    for (const auto& file:fs::directory_iterator(snapshot_directory()))
        if (file.path().filename().string().ends_with(".bags.csv")) reports+=read_text(file.path());
    assert(reports.find("ABCDEF55,2A0DE6F6,0,0,known_bag_slot|container_descendant,controlled_branch")!=std::string::npos);
    assert(reports.find("ABCDEF66,87654321,0,0,container_descendant,controlled_branch")!=std::string::npos);
    assert(reports.find("0F8B3AA4,11111111,0,0,known_bag_hash,controlled_branch")!=std::string::npos);
    assert(reports.find("other_character_branch")!=std::string::npos);
    assert(reports.find("known_hand_slot")!=std::string::npos);
    assert(reports.find(",back_slot")!=std::string::npos);
    assert(reports.find(",hand_slot")!=std::string::npos);
    assert(reports.find("observed_storage_container")!=std::string::npos);
    assert(reports.find("observed_storage_child")!=std::string::npos);
    assert(reports.find("65432100,E2F17C38")!=std::string::npos);
    // Complete snapshot with no carried back bag (but known storage and
    // partner bags) must not prepare manual stow.
    drop();holstered=false;
    start_scan();for(int i=0;i<2000&&scan.phase!=Phase::Idle;++i)advance_scan();
    assert(!prepared.ready);pickup();
    // Duplicate owned containers are ambiguous even if one is empty.
    add(626,2,BAG_PARENT_HASH,BAG_PARENT_SLOT);
    attempt_refused();
    start_scan();for(int i=0;i<2000&&scan.phase!=Phase::Idle;++i)advance_scan();
    assert(!prepared.ready);
    children[2].pop_back();write32(records[2],0x38,static_cast<uint32_t>(children[2].size()));
    // Diagnostic fallback can inspect with the weapon slung, but cannot
    // prepare a new manual stow.
    holstered=true;
    start_scan();for(int i=0;i<2000&&scan.phase!=Phase::Idle;++i)advance_scan();
    assert(scan.phase==Phase::Idle&&!prepared.ready);
    assert(read_text(local_log_path).find("Bag report:")!=std::string::npos);
    // No weapon in the hands or on the back: the snapshot still covers everything.
    const auto snapshots=[] {
        size_t files=0,most=0;
        for(const auto& file:fs::directory_iterator(snapshot_directory())){
            const auto name=file.path().filename().string();
            if(name.ends_with(".csv")&&!name.ends_with(".bags.csv")&&!name.ends_with(".partial.csv")){
                ++files;const auto text=read_text(file.path());most=std::max(most,static_cast<size_t>(std::count(text.begin(),text.end(),'\n')));
            }
        }
        return std::pair{files,most};
    };
    const auto before=snapshots();
    point_available=false;start_scan();assert(scan.phase!=Phase::Idle&&scan.anchor_source=="character_branch_read_only");
    for(int i=0;i<2000&&scan.phase!=Phase::Idle;++i)advance_scan();
    assert(scan.phase==Phase::Idle&&!prepared.ready&&snapshots().first==before.first+1&&snapshots().second==before.second);
    point_available=true;
    // An unknown character is refused rather than guessed.
    const auto known=mock_inventory;mock_inventory=0xC0000009;start_scan();assert(scan.phase==Phase::Idle);mock_inventory=known;
    // With a gun stowed, the snapshot runs and the stow stays as it was.
    holstered=false;run_quick();assert(hidden.active&&!visible);
    start_scan();assert(scan.phase!=Phase::Idle);for(int i=0;i<2000&&scan.phase!=Phase::Idle;++i)on_tick(nullptr,0);
    assert(scan.phase==Phase::Idle&&hidden.active&&!visible&&!prepared.ready);assert(restore_visibility()&&visible);
    holstered=false;
    // v0.4.0: a visible parachute is a second carrier, bound to its own record.
    // The record always exists; only equipped==1 means the pack is on show.
    const auto pack_shown=[](uint32_t id,unsigned char on){records[id].bytes[0x28]=on;};
    add(630,2,PARACHUTE_HASH,TOOL_SLOT);add(631,9,PARACHUTE_HASH,TOOL_SLOT);
    drop();attempt_refused(); // no bag, pack owned but not visible
    pack_shown(631,1);attempt_refused(); // only the partner's pack is visible
    pack_shown(631,0);pack_shown(630,1);run_quick();
    assert(same_guid(hidden.bag,guid_at(records[630],0))&&same_guid(hidden.parent,hidden.bag));
    toggle_stow();advance_draw();assert(!hidden.active&&visible); // retrieve
    assert(draw_check.active);holstered=false;draw_check.next={};advance_draw();assert(!draw_check.active);
    // Hiding or removing the pack shows the weapon at once, then ends the stow.
    run_quick();pack_shown(630,0);check();assert(visible&&!hidden.override_applied);
    hidden.resume_deadline=Clock::now()-std::chrono::seconds(1);check();assert(!hidden.active&&visible);
    // Vehicle entry and exit with the pack still visible keep the stow.
    pack_shown(630,1);run_quick();r=restore_calls;in_vehicle=true;check();assert(!visible);
    in_vehicle=false;check();assert(hidden.active&&!hidden.suspended&&!visible&&restore_calls==r);
    // Live v0.4.0: the game clears the flag during vehicle exit and never sets it
    // again, while the pack prop returns to the back. No flicker, stow resumes.
    r=restore_calls;in_vehicle=true;check();pack_shown(630,0);check();assert(hidden.active&&!visible);
    in_vehicle=false;check();assert(hidden.active&&hidden.suspended&&!visible); // waiting for the prop
    prop_near=true;check();assert(hidden.active&&!hidden.suspended&&!visible&&restore_calls==r);
    // Hiding the pack afterwards removes the prop: show the weapon and refuse.
    prop_near=false;check();assert(visible);assert(restore_visibility());attempt_refused();
    // A fresh stow works from the prop alone, but only the worn, visible, exact one.
    prop_near=true;run_quick();assert(same_guid(hidden.bag,guid_at(records[630],0)));assert(restore_visibility());
    prop_attached=false;attempt_refused();prop_attached=true;
    prop_model=0x1234;attempt_refused();prop_model=PARACHUTE_MODEL;
    assert(read_text(local_log_path).find("Parachute probe: flag=0 prop=2")!=std::string::npos);
    // If the prop never returns after the exit, the bounded wait ends the stow.
    prop_near=false;pack_shown(630,1);run_quick();in_vehicle=true;check();pack_shown(630,0);check();
    in_vehicle=false;check();assert(!visible);
    hidden.resume_deadline=Clock::now()-std::chrono::seconds(1);check();assert(!hidden.active&&visible);
    pack_shown(630,1);run_quick();
    // The pack moving to the partner, or its record vanishing, releases the weapon.
    write32(records[630],0x14,9);check();assert(!hidden.active&&visible);write32(records[630],0x14,2);
    run_quick();{auto pack=records[630];records.erase(630);check();assert(visible);records[630]=pack;}
    assert(restore_visibility());
    // A duffel on the back always wins, and losing it does not switch carriers.
    pickup();run_quick();assert(same_guid(hidden.bag,guid_at(records[5],0)));
    drop();check();assert(visible&&!hidden.override_applied);assert(restore_visibility());
    // Hand-only duffel: the visible pack qualifies on its own evidence.
    pickup();write32(records[5],0x24,HAND_BAG_SLOT);run_quick();
    assert(same_guid(hidden.bag,guid_at(records[630],0)));assert(restore_visibility());
    // A duffel picked up during a parachute stow does not disturb it.
    drop();write32(records[5],0x24,BAG_SLOT);run_quick();pickup();check();
    assert(hidden.active&&!visible);assert(restore_visibility());drop();
    // Same hash outside the tool slot, an unknown flag and duplicates are refused.
    write32(records[630],0x24,0x12345678);attempt_refused();write32(records[630],0x24,TOOL_SLOT);
    pack_shown(630,2);attempt_refused(); // unknown flag, nothing attached
    pack_shown(630,1);
    add(632,2,PARACHUTE_HASH,TOOL_SLOT);pack_shown(632,1);attempt_refused();pack_shown(632,0);
    run_quick();assert(restore_visibility()); // a hidden second record is ignored
    // Each character uses their own pack.
    mock_inventory=JASON_INVENTORY;children[6].clear();write32(records[6],0x38,0);attempt_refused();
    pack_shown(631,1);run_quick();assert(same_guid(hidden.bag,guid_at(records[631],0)));
    assert(restore_visibility());mock_inventory=LUCIA_INVENTORY;
    // Sling: no bag at all, so the weapon goes on the back and stays visible.
    assert(settings.dynamic_drawing);settings.dynamic_drawing=false; // tested separately below
    settings.sling_without_bag=true;drop();pack_shown(630,0);pack_shown(631,0);
    auto sling=[&](){
        holstered=false;toggle_stow();
        for(int i=0;i<100&&quick.phase!=QuickPhase::Idle;++i)advance_quick();
    };
    auto hc=holster_calls,dc=draw_calls;h=hide_calls;r=restore_calls;
    sling();assert(slung.active&&!hidden.active&&visible&&holster_calls==hc+1);
    holstered=true;check();assert(visible&&!hidden.active);
    toggle_stow();assert(!slung.active&&draw_check.active&&draw_calls==dc+1&&hide_calls==h&&restore_calls==r);
    holstered=false;draw_check.next={};advance_draw();assert(!draw_check.active);
    // Weapon taken out normally: the next press slings again instead of drawing.
    sling();assert(slung.active);sling();assert(slung.active&&holster_calls==hc+3&&draw_calls==dc+1);
    // Gone from the body, ambiguous, or another character: never drawn.
    holstered=true;point_available=false;toggle_stow();assert(!slung.active&&draw_calls==dc+1);point_available=true;
    sling();holstered=true;duplicate_point=true;toggle_stow();assert(!slung.active&&draw_calls==dc+1);duplicate_point=false;
    sling();holstered=true;mock_inventory=JASON_INVENTORY;toggle_stow();assert(!slung.active&&draw_calls==dc+1);
    quick={};mock_inventory=LUCIA_INVENTORY;
    // In a vehicle: no new sling, and an earlier one is kept until on foot.
    in_vehicle=true;attempt_refused();in_vehicle=false;
    sling();holstered=true;in_vehicle=true;toggle_stow();assert(slung.active&&draw_calls==dc+1);
    in_vehicle=false;toggle_stow();assert(!slung.active&&draw_calls==dc+2);draw_check={};
    // A bag that exists but is only in hand, or is unreadable, is still refused.
    pickup();write32(records[5],0x24,HAND_BAG_SLOT);attempt_refused();write32(records[5],0x24,BAG_SLOT);
    child_changes();attempt_refused();child_returns();
    // With a bag or parachute the weapon is stowed as before.
    run_quick();assert(!slung.active);assert(restore_visibility());
    drop();pack_shown(630,1);run_quick();assert(!slung.active);assert(restore_visibility());pack_shown(630,0);
    {std::istringstream off("[Gameplay]\nSlingWithoutBag=0\n");read_settings(off);}
    assert(!settings.sling_without_bag);attempt_refused();pack_shown(630,1);
    // Empty hands: the off hand first, then by stance and a duffel in the hand.
    settings.dynamic_drawing=true;settings.sling_without_bag=true;pack_shown(630,0);
    add(640,2,0x298d4e30,0x7a78c04d);add(641,2,0x9fcad864,0x7a78c04d);add(642,2,0x63701876,0x7a78c04d);
    offhand=640;pistol=641;second_pistol=642;holstered=true;
    auto press_draws=[&](uint32_t weapon){
        const auto draws=draw_calls,holsters=holster_calls;expected_draw=weapon?weapon:3;draw_check={};toggle_stow();
        for(int i=0;i<200&&quick.phase!=QuickPhase::Idle;++i)on_tick(nullptr,0);
        assert(quick.phase==QuickPhase::Idle&&draw_calls==draws+(weapon?1u:0u)&&holster_calls==holsters&&visible&&!hidden.active);
        quick={};draw_check={};expected_draw=3;
    };
    pad_connected=false;on_tick(nullptr,0);
    // The first press finds the bag container over several ticks; later ones do not.
    bag_container={};press_draws(640);assert(same_guid(bag_container.guid,guid_at(records[4],0)));
    {const auto draws=draw_calls;expected_draw=640;toggle_stow();assert(draw_calls==draws+1);draw_check={};}
    head_height=0.95f;press_draws(640);offhand=0;          // crouched
    press_draws(641);head_height=1.38f;press_draws(3);      // crouched, standing
    head_height=-1;press_draws(3);head_height=1.38f;        // unknown stance = standing
    assert(read_text(local_log_path).find("crouched=0 duffelInHand=0 carried (point=type): 2=9FCAD864 3=63701876 9=298D4E30")!=std::string::npos);
    // Duffel in the off hand: pistol first while standing. On the back: no change.
    pickup();press_draws(3);write32(records[5],0x24,HAND_BAG_SLOT);press_draws(641);
    pistol=0;press_draws(3);pistol=641;write32(records[5],0x24,BAG_SLOT);drop();
    // Another character's container is never used; a failed search still draws.
    bag_container={JASON_INVENTORY,guid_at(records[6],0)};press_draws(3);
    assert(bag_container.inventory==LUCIA_INVENTORY);
    bag_container={};write32(records[1],0x10,0x1);press_draws(3);write32(records[1],0x10,INVENTORY_ROOT_HASH);
    // Fallbacks, vehicle and the setting.
    point_available=false;press_draws(641);pistol=0;press_draws(642);second_pistol=0;press_draws(0);
    pistol=641;in_vehicle=true;press_draws(0);in_vehicle=false;point_available=true;
    settings.dynamic_drawing=false;press_draws(0);
    sling();assert(slung.active);holstered=true;press_draws(3);
    {std::istringstream on("[Gameplay]\nDynamicDrawing=1\n");read_settings(on);}assert(settings.dynamic_drawing);
    offhand=640;sling();assert(slung.active);holstered=true;press_draws(640);assert(!slung.active);
    pad_connected=true;pad_next_scan={};mock_pad={};on_tick(nullptr,0);
    // With a pack, a stowed weapon is still retrieved first.
    pack_shown(630,1);offhand=640;pistol=641;run_quick();toggle_stow();assert(!hidden.active&&draw_check.active);draw_check={};offhand=pistol=0;
    settings.sling_without_bag=false;
    // A hot-loaded copy releases a weapon hidden by the build it replaced.
    visible=false;hot_loaded=true;first_tick=true;on_tick(nullptr,0);assert(visible);
    visible=false;hot_loaded=false;first_tick=true;on_tick(nullptr,0);assert(!visible);visible=true;
    // INI switch, and the snapshot report marks the pack.
    {std::istringstream off("[Gameplay]\nParachuteAsBackpack=0\n");read_settings(off);}
    assert(!settings.parachute_backpack);attempt_refused();settings.parachute_backpack=true;
    holstered=false;start_scan();for(int i=0;i<2000&&scan.phase!=Phase::Idle;++i)advance_scan();
    assert(!prepared.ready);reports.clear();
    for (const auto& file:fs::directory_iterator(snapshot_directory()))
        if (file.path().filename().string().ends_with(".bags.csv")) reports+=read_text(file.path());
    assert(reports.find("parachute_visible,controlled_branch")!=std::string::npos);
    assert(reports.find("parachute_not_visible,controlled_branch")!=std::string::npos);
    pickup();
    // Controller reconnect requires release; holding the chord does not toggle.
    pad_connected=false;on_tick(nullptr,0);assert(pad_index==-1);
    pad_connected=true;pad_next_scan={};mock_pad.Gamepad.bLeftTrigger=100;mock_pad.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;
    on_tick(nullptr,0);assert(pad_index==0&&quick.phase==QuickPhase::Idle);
    vise_plugin_shutdown(&host);
    std::cout<<"PASS: ownership for both characters and bag variants, partner-only/both-bags, manual path, handoff, unknown/ambiguous owner, animated/instant draw, entry/exit, input and identity guards, timestamped log rotation, refusal diagnostics, portable bag discovery, back-anchor scan, two-slot selection, any back bag type, vehicle hand-slot carry, hand removal, slot swap, storage and manual identity guards, parachute backpack, visible sling, dynamic drawing\n";
}
