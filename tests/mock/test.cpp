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
static void child_changes(){write32(records[5],0x10,0xABCDEF12);}
static void child_returns(){write32(records[5],0x10,CANDIDATE_HASH);}
static int resolve(void*,vise_str_view_t v,uint64_t* out){
    std::string n(v.data,v.size);
    if(!hashes.count(n)){auto h=hashes.size()+1;hashes[n]=h;names[h]=n;}
    *out=hashes[n];return VISE_OK;
}
static int invoke_native(void*,uint64_t hash,vise_native_ctx_v1* c){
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
        if((!holstered&&a[3]==0)||(holstered&&((a[3]==9&&point_available)||(a[3]==10&&duplicate_point))))putguid(a[2],3);else c->returns[0]=0;
    }else if(n=="WEAPON::_GET_DEFAULT_UNARMED_WEAPON_HASH")c->returns[0]=0x5595784f;
    else if(n=="WEAPON::SET_CURRENT_PED_WEAPON"){
        assert(a[2]==0x5595784f && c->arg_count==8 && a[3]==(settings.stow_animation==0?1u:0u));
        ++holster_calls;if(a[3])holstered=true; // only forced call is immediate
    }else if(n=="WEAPON::_SET_PED_WEAPON_ATTACH_POINT_VISIBILITY"){
        assert(a[2]==9);if(a[3]&&restore_failure)return VISE_ERR_NOT_SUPPORTED;
        visible=a[3]!=0;if(visible)++restore_calls;else ++hide_calls;
    }else if(n=="ENTITY::DOES_ENTITY_EXIST"){}
    else if(n=="PED::IS_PED_IN_ANY_VEHICLE"){assert(c->arg_count==5);c->returns[0]=predicate;}
    else if(n=="PED::IS_PED_GETTING_INTO_A_VEHICLE"){assert(c->arg_count==2);if(!entry_probe_available)return VISE_ERR_NOT_SUPPORTED;c->returns[0]=entering;}
    else if(n=="PED::GET_VEHICLE_PED_IS_IN"){assert(c->arg_count==3&&a[2]==1);c->return_count=2;c->returns[0]=in_vehicle?0x1212:0;c->returns[1]=0;}
    else if(n=="WEAPON::SET_CURRENT_PED_WEAPON_BY_GUID"){
        assert(c->arg_count==8&&recid(a[2])==3&&a[3]==(settings.retrieve_animation==0?1u:0u)&&a[7]==4);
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
    holstered=true;prepared={mock_inventory,guid_at(records[3],0),guid_at(records[4],0),true};
    hide_prepared_weapon();assert(!hidden.active&&visible);
    prepared={mock_inventory,guid_at(records[3],0),guid_at(records[6],0),true};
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
    // Multiple bags in the controlled container remain ambiguous, while
    // extra bags in the partner's branch never block the current one.
    add(611,6,CANDIDATE_HASH,BAG_SLOT);attempt_refused();
    mock_inventory=LUCIA_INVENTORY;run_quick();assert(restore_visibility());
    children[6].clear();write32(records[6],0x38,0);mock_inventory=JASON_INVENTORY;attempt_refused();
    mock_inventory=0xc0000004;attempt_refused();mock_inventory=LUCIA_INVENTORY;
    drop();attempt_refused(); // neither protagonist has a bag
    pickup();
    // Confirm the full diagnostic traversal keeps both records but only
    // prepares the current character's manual fallback candidate.
    children[6]={610};write32(records[6],0x38,1);holstered=false;
    start_scan();for(int i=0;i<2000&&scan.phase!=Phase::Idle;++i)advance_scan();
    assert(scan.phase==Phase::Idle&&prepared.ready&&same_guid(prepared.bag_parent,guid_at(records[4],0)));
    // Controller reconnect requires release; holding the chord does not toggle.
    pad_connected=false;on_tick(nullptr,0);assert(pad_index==-1);
    pad_connected=true;pad_next_scan={};mock_pad.Gamepad.bLeftTrigger=100;mock_pad.Gamepad.wButtons=XINPUT_GAMEPAD_DPAD_DOWN;
    on_tick(nullptr,0);assert(pad_index==0&&quick.phase==QuickPhase::Idle);
    vise_plugin_shutdown(&host);
    std::cout<<"PASS: ownership for both characters and bag variants, partner-only/both-bags, manual path, handoff, unknown/ambiguous owner, animated/instant draw, entry/exit, input and identity guards\n";
}
