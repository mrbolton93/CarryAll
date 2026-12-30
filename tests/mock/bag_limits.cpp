// Offline tests for how many long guns fit in each bag type, and for changing bags.
// Uses the pretend game from two_guns.cpp. Synthetic only: no proof of what the real game does.
#define main two_guns_main
#include "two_guns.cpp"
#undef main

enum : uint32_t { PACK=20, SMALL=21, UNKNOWN=22 };
static bool pack_prop=false; // the parachute model, seen on the back

// The few extra game functions these tests need; the rest goes to the pretend game.
static int call_more(void* user,uint64_t hash,vise_native_ctx_v1* c){
    auto* a=c->args;c->return_count=1;c->returns[0]=0;
    if(hash==0xE7A37576779202C1ULL){ // find a child by item and slot
        const uint32_t parent=u32(reinterpret_cast<const unsigned char*>(a[1]));
        for(const uint32_t id:children[parent?parent:uint32_t{ROOT}])
            if(u32(records[id].bytes.data()+0x10)==a[2]&&u32(records[id].bytes.data()+0x24)==a[3]){
                std::memcpy(reinterpret_cast<void*>(a[4]),records[id].bytes.data(),16);c->returns[0]=1;}
        return VISE_OK;
    }
    const auto known=names.find(hash);const std::string n=known==names.end()?"":known->second;
    if(n=="ENTITY::GET_ENTITY_COORDS"){c->return_count=2;return VISE_OK;}
    if(n=="OBJECT::GET_CLOSEST_OBJECT_OF_TYPE"){c->return_count=2;c->returns[0]=pack_prop&&a[5]==0?700:0;c->returns[1]=0;return VISE_OK;}
    if(n=="ENTITY::GET_ENTITY_MODEL"){c->returns[0]=PARACHUTE_MODEL;return VISE_OK;}
    if(n=="ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY"){c->returns[0]=pack_prop;return VISE_OK;}
    if(n=="ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME"){c->returns[0]=0xFFFFFFFFu;return VISE_OK;} // height unknown
    return call_native(user,hash,c);
}
static void wear(std::vector<uint32_t> bags,bool parachute=false){
    set_children(BAGS,std::move(bags));records[PACK].bytes[0x28]=parachute;pack_prop=parachute;
}
static void start(std::vector<uint32_t> bags,bool parachute=false){
    reset({{0,RIFLE}});settings.long_guns_per_bag=3;wear(std::move(bags),parachute);
}
static bool in_bag(uint32_t gun){return std::any_of(bag_store::state.guns.begin(),bag_store::state.guns.end(),[&](const auto& s){return u32(s.gun.bytes.data())==gun;});}
static void only_one_fits(const char* kind){
    press();run();assert(in_bag(RIFLE)&&said((std::string("1 of 1 in the ")+kind).c_str()));
    place[0]=SHOTGUN;assert(!can_offer_wheel_stow());press();run();
    assert(place[0]==SHOTGUN&&in_bag(RIFLE)&&bag_store::state.guns.size()==1&&said("the bag is full"));
    put_away();press();run();assert(place[0]==RIFLE&&!bag_store::any());
}
static void three_fit(){
    for(uint32_t gun:{RIFLE,SHOTGUN,THIRD}){place[0]=gun;press();run();assert(in_bag(gun));}
    assert(bag_store::state.guns.size()==3);
}

int two_guns_main(); // not run here; run-mock.sh runs it by itself
int main(){
    (void)two_guns_main;
    add(ROOT,0,INVENTORY_ROOT_HASH,INVENTORY_ROOT_SLOT);
    add(LUCIA,ROOT,CHARACTER_BRANCH_HASH,LUCIA_BAG_BRANCH);add(JASON,ROOT,CHARACTER_BRANCH_HASH,JASON_BAG_BRANCH);
    add(RIFLE,LUCIA,0x298D4E30,0x7A78C04D);add(BAGS,LUCIA,BAG_PARENT_HASH,BAG_PARENT_SLOT);add(BAG,BAGS,CANDIDATE_HASH,BAG_SLOT);
    add(SHOTGUN,LUCIA,0xCF339C0D,0x7A78C04D);add(PISTOL,LUCIA,0x9FCAD864,0x7A78C04D);add(THIRD,LUCIA,0xB371B958,0x7A78C04D);
    add(PACK,LUCIA,PARACHUTE_HASH,TOOL_SLOT);
    for(const auto& [id,hash]:std::vector<std::pair<uint32_t,uint32_t>>{{SMALL,0x2EE67FFCu},{UNKNOWN,0x11223344u},{OTHER_BAG,SECOND_BAG_HASH}}){
        add(id,0,hash,BAG_SLOT);write32(records[id],0x14,BAGS);}
    vise_host_api_v1 host{};host.size=sizeof(host);host.abi_major=1;host.abi_minor=1;
    host.log=logger;host.register_tick=reg;host.unregister_tick=unreg;host.invoke_native=call_more;host.resolve_native_name=resolve;
    host.register_hud=add_hud;host.unregister_hud=remove_hud;
    vise_plugin_info_v1 info{};
    {std::ofstream ini("CarryAll.ini");ini<<"[Gameplay]\nEmptyDuffel=Off\n[Keyboard]\nInputMode=3\nButton=F12\nSecondButton=Shift\n[Controller]\nEnabled=0\n";}
    assert(vise_plugin_init(&host,&info)==VISE_OK);
    settings.wheel_stow=true;on_tick(nullptr,0);
    enum : uint32_t { LOCKER=40 };
    add(LOCKER,LUCIA,bag_store::LOCKER_HASH,bag_store::LOCKER_SLOT);
    for(uint32_t gun:{RIFLE,SHOTGUN,PISTOL,THIRD}){write32(records[gun],0x14,LOCKER);std::erase(children[LUCIA],gun);}
    set_children(LUCIA,children[LUCIA]);set_children(LOCKER,{RIFLE,SHOTGUN,PISTOL,THIRD});

    start({BAG});three_fit();assert(said("3 of 3 in the duffel"));
    start({UNKNOWN});three_fit();assert(said("unknown bag"));
    start({SMALL});only_one_fits("backpack");
    start({},true);only_one_fits("parachute");
    start({BAG},true);three_fit(); // both worn: the duffel is used
    // One gun in the parachute, then a duffel as well: no mix-up, nothing moves.
    start({},true);press();run();assert(in_bag(RIFLE));wear({BAG},true);place[0]=SHOTGUN;press();run();
    assert(place[0]==SHOTGUN&&in_bag(RIFLE)&&bag_store::state.guns.size()==1);
    // Duffel with three guns swapped for a parachute: the guns come back while the body has room, the rest stay owned.
    start({BAG});three_fit();place.clear();wear({},true);run(80);
    assert(point_of(THIRD)!=99&&point_of(SHOTGUN)!=99&&point_of(RIFLE)==99&&said("look in the trunk")&&!bag_store::any());
    vise_plugin_shutdown(&host);
    std::cout<<"PASS: three long guns in a duffel, one in a backpack or parachute\n";
}
