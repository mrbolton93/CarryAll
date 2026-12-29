// Offline tests for the empty duffel in the trunk (src/trunk_duffel.h).
// A pretend game answers the request and holds pretend memory. Synthetic only:
// nothing here shows what the real game does, and the code that calls the real
// game is not run here.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wreturn-type" // only a real main may omit return
#define main carryall_regression_main // reuse the mock helpers, skip that main
#include "test.cpp"
#undef main
#pragma GCC diagnostic pop

using namespace trunk_duffel;

static constexpr uint64_t BASE=0x140000000ull;
static unsigned requests=0;static uint32_t asked_trunk=0,asked_place=0;
static Answer answer=Answer::Accepted;static bool bag_comes=true;
static uint32_t game_version=GAME_VERSION,next_bag=60;
// Where the player stands, as each car sees it. Car handles are 500 and 501.
static std::map<uint64_t,Position> stands;static bool car_exists=true;

static Answer pretend_game(uint64_t base,uint32_t inventory,const Guid& parent,uint32_t item,uint32_t slot){
    assert(base==BASE&&inventory==mock_inventory&&item==BAG_ITEM);
    ++requests;asked_trunk=u32(parent.bytes.data());asked_place=slot;
    if(answer==Answer::Accepted&&bag_comes)add(next_bag++,asked_trunk,BAG_ITEM,slot);
    return answer;
}
// ---- The game's memory ----
static std::map<uint64_t,std::vector<unsigned char>> memory;
static uint32_t changed_function=0;static unsigned char changed_first_byte=0;
static bool pretend_memory(uint64_t address,void* out,size_t size){
    for(const Function& f:ALL)if(BASE+f.address==address){
        assert(size==12);std::memcpy(out,f.first_bytes,12);
        if(f.address==changed_function)*static_cast<unsigned char*>(out)=changed_first_byte;
        return true;
    }
    for(const auto& [start,bytes]:memory)if(address>=start&&address+size<=start+bytes.size()){
        std::memcpy(out,bytes.data()+(address-start),size);return true;
    }
    return false;
}
template<class T> static void poke(uint64_t start,size_t offset,T value){
    auto& bytes=memory[start];if(bytes.size()<offset+sizeof(T))bytes.resize(offset+sizeof(T));
    std::memcpy(bytes.data()+offset,&value,sizeof(T));
}
static void put_card(uint32_t index,uint64_t at,uint64_t car,uint32_t record){
    poke<uint32_t>(0x60000,0x28+index*0x18,0x1234+index);poke<uint32_t>(0x60000,0x28+index*0x18+8,0x80001234+index);
    poke<uint64_t>(0x60000,0x28+index*0x18+0x10,at);
    poke<uint32_t>(at,0xB8,0x80000000);poke<uint32_t>(at,0xBC,0);poke<uint32_t>(at,0xC0,record);poke<uint32_t>(at,0xC4,0);
    poke<uint64_t>(at,0xF8,car);poke<uint64_t>(at,0x100,0);
}
static void fill_memory(){
    memory.clear();
    poke<uint64_t>(BASE+CARDS,0,0x20000);poke<uint64_t>(0x20000,0x28,0x30000);poke<uint64_t>(0x30000,0x58,0x40000);
    poke<uint64_t>(0x40000,0x18,0x50000);poke<uint64_t>(0x50000,0x10,0x60000);
    poke<uint32_t>(0x60000,8,2);poke<uint32_t>(0x60000,12,4); // two cards, room for four
    poke<uint64_t>(0x60000,0x28+4*0x18,0);
    put_card(0,0x70000,500,42);put_card(1,0x80000,501,48);
}
static int target_image(void*,vise_target_image_info_v1* out){
    assert(out->size==sizeof(*out));
    out->base_address=BASE;out->image_size=GAME_SIZE;out->coff_timestamp=game_version;return VISE_OK;
}
// A real car GUID starts with 80000000 00000000. The mock names records by their first
// four bytes, so a car GUID is turned into the mock's short form (kept at byte 8) here.
static Guid short_guid(uint64_t pointer){
    Guid g{};std::memcpy(g.bytes.data(),reinterpret_cast<void*>(pointer),16);
    if(u32(g.bytes.data())==0x80000000){const uint32_t id=u32(g.bytes.data()+8);g={};std::memcpy(g.bytes.data(),&id,4);}
    return g;
}
static int invoke_duffel(void* ctx,uint64_t hash,vise_native_ctx_v1* c){
    if(hash==0xD3651963B68394E5ull){ // the player's position as the car sees it
        assert(c->arg_count==4&&c->args[2]==0x55&&c->args[3]==0x66&&stands.count(c->args[0]));
        const Position p=stands[c->args[0]];
        c->return_count=2;c->returns[0]=static_cast<uint64_t>(std::bit_cast<uint32_t>(p.ahead))<<32|std::bit_cast<uint32_t>(p.right);
        c->returns[1]=0xDEAD00000000ull|std::bit_cast<uint32_t>(p.up);return VISE_OK;
    }
    const auto name=names.find(hash);
    if(name!=names.end()&&name->second=="ENTITY::DOES_ENTITY_EXIST"){c->return_count=1;c->returns[0]=car_exists;return VISE_OK;}
    if(hash==0xE7A37576779202C1ull){const Guid parent=short_guid(c->args[1]);c->args[1]=ptr(parent.bytes.data());return invoke_native(ctx,hash,c);}
    return invoke_native(ctx,hash,c);
}
static bool logged(const char* text){return fs::exists(local_log_path)&&read_text(local_log_path).find(text)!=std::string::npos;}
static void looks(int n){while(n--){trunk_duffel::state.next_look={};on_tick(nullptr,0);}}
static void set_bags(uint32_t trunk,std::vector<uint32_t> bags){children[trunk]=bags;write32(records[trunk],0x38,static_cast<uint32_t>(bags.size()));}
static constexpr Position BEHIND{0.2f,-3.0f,0.1f},BESIDE{2.5f,0.0f,0.0f},FAR{3.0f,-9.0f,0.0f};
static void fresh(EmptyDuffel mode=EmptyDuffel::Always){ // as if the game had just started, with no bag on, behind car 500
    trunk_duffel::state={};settings=Settings{};settings.empty_duffel=mode;drop();quick={};hidden={};slung={};draw_check={};
    requests=asked_trunk=asked_place=0;answer=Answer::Accepted;bag_comes=true;game_version=GAME_VERSION;
    mock_inventory=LUCIA_INVENTORY;in_vehicle=predicate=false;ask_game=pretend_game;read_memory=pretend_memory;changed_function=0;
    fill_memory();stands={{500,BEHIND},{501,FAR}};car_exists=true;holstered=true;
    set_bags(44,{45,46});set_bags(49,{});write32(records[44],0x10,TRUNK_SIZES[3].item);
    fs::remove(local_log_path);
}

int main(){
    add(1,0,INVENTORY_ROOT_HASH,INVENTORY_ROOT_SLOT);
    add(2,1,CHARACTER_BRANCH_HASH,LUCIA_BAG_BRANCH);add(3,2,0x298d4e30,0x7a78c04d);
    add(4,2,BAG_PARENT_HASH,BAG_PARENT_SLOT);add(5,4,BAG_ITEM,BAG_SLOT);
    add(9,1,CHARACTER_BRANCH_HASH,JASON_BAG_BRANCH);add(6,9,BAG_PARENT_HASH,BAG_PARENT_SLOT);
    // Two cars: 42 with a ten-bag trunk holding two bags with loot, 48 with an empty two-bag trunk.
    add(40,1,0x87C367A9,0x54952067);add(41,40,0x9D966C16,0x55A21112);add(42,41,0xCDA6A1A1,0x1142580E);
    add(44,42,TRUNK_SIZES[3].item,TRUNK_SLOT);add(45,44,BAG_ITEM,TRUNK_PLACES[0]);add(46,44,CANDIDATE_HASH,TRUNK_PLACES[1]);
    write32(records[45],0x38,1);write32(records[46],0x38,1);
    add(48,41,0xD5F56270,0x080B25D3);add(49,48,TRUNK_SIZES[0].item,TRUNK_SLOT);
    vise_host_api_v1 host{};host.size=sizeof(host);host.abi_major=1;host.abi_minor=2;
    host.log=logger;host.register_tick=reg;host.unregister_tick=unreg;host.invoke_native=invoke_duffel;
    host.resolve_native_name=resolve;host.target_image=target_image;
    vise_plugin_info_v1 info{};assert(vise_plugin_init(&host,&info)==VISE_OK);

    // The setting: default, the three words in any case, and a bad word keeps the default.
    assert(Settings{}.empty_duffel==EmptyDuffel::Always);
    for(auto [text,mode]:{std::pair{"off",EmptyDuffel::Off},{"BUTTON",EmptyDuffel::Button},{"Always",EmptyDuffel::Always},{"2",EmptyDuffel::Always}}){
        settings=Settings{};std::istringstream in(std::string("[Gameplay]\nEmptyDuffel=")+text+"\n");read_settings(in);assert(settings.empty_duffel==mode);
    }

    // Always: added after two equal looks, into the first free place, exactly once.
    fresh();looks(1);assert(requests==0);looks(1);assert(requests==1&&asked_trunk==44&&asked_place==TRUNK_PLACES[2]);
    looks(5);assert(requests==1&&logged("one is in the trunk now")&&logged("the trunk has an empty bag"));
    // The player takes it out: none is added while it is worn. Without a bag, there is a new one.
    set_bags(44,{45,46});pickup();looks(5);assert(requests==1);
    drop();looks(3);assert(requests==2);
    // Also beside the car. The closest car counts, with its own trunk size.
    fresh();stands[500]=BESIDE;looks(2);assert(requests==1&&asked_trunk==44);
    fresh();stands={{500,BESIDE},{501,Position{0,-2.0f,0}}};looks(2);assert(requests==1&&asked_trunk==49&&asked_place==TRUNK_PLACES[0]);
    // Two characters' cards may name the same car.
    fresh();put_card(1,0x80000,500,42);looks(4);assert(requests==1);
    // Never: far away, another floor, in a vehicle, unknown character, no such car, setting Off.
    fresh();stands[500]=FAR;looks(4);assert(requests==0);
    fresh();stands[500]={0,-3,4};looks(4);assert(requests==0);
    fresh();in_vehicle=predicate=true;looks(4);assert(requests==0);
    fresh();mock_inventory=0xC0000009;looks(4);assert(requests==0);
    fresh();car_exists=false;looks(4);assert(requests==0);
    fresh(EmptyDuffel::Off);looks(4);assert(requests==0&&!fs::exists(local_log_path));
    // Never with a bag, also one that is only in the hand.
    fresh();pickup();looks(4);assert(requests==0);
    fresh();pickup();write32(records[5],0x24,HAND_BAG_SLOT);looks(4);assert(requests==0);write32(records[5],0x24,BAG_SLOT);
    // An empty bag of any kind is enough, for example one that a save load moved there.
    fresh();write32(records[46],0x38,0);looks(4);assert(requests==0);write32(records[46],0x38,1);
    // Something else with nothing inside takes a place, but is not an empty bag.
    fresh();write32(records[46],0x38,0);write32(records[46],0x10,0xE3248CD4);looks(2);assert(requests==1&&asked_place==TRUNK_PLACES[2]);
    write32(records[46],0x38,1);write32(records[46],0x10,CANDIDATE_HASH);
    // Never past the trunk's size, for each size. An unknown trunk or an unreadable place: nothing.
    for(const TrunkSize& kind:TRUNK_SIZES){
        fresh();write32(records[44],0x10,kind.item);std::vector<uint32_t> bags;
        for(uint32_t i=0;i<kind.bags;++i){Record r=records[45];write32(r,0,200+i);write32(r,0x24,TRUNK_PLACES[i]);records[200+i]=r;bags.push_back(200+i);}
        set_bags(44,bags);looks(4);assert(requests==0&&logged("the trunk is full"));
        bags.pop_back();set_bags(44,bags);looks(2);assert(requests==1&&asked_place==TRUNK_PLACES[kind.bags-1]);
    }
    fresh();write32(records[44],0x10,0x123);looks(4);assert(requests==0&&logged("no trunk that CarryAll knows"));
    fresh();write32(records[44],0x38,3);looks(4);assert(requests==0&&logged("could not be read"));
    // Broken or missing cards: nothing, and no crash.
    fresh();memory.erase(0x40000);looks(4);assert(requests==0&&logged("no current car"));
    fresh();poke<uint32_t>(0x60000,12,65);looks(4);assert(requests==0);
    fresh();poke<uint32_t>(0x70000,0xB8,7);looks(4);assert(requests==0);
    fresh();poke<uint32_t>(0x60000,0x28+8,0x999);looks(4);assert(requests==0);
    fresh();poke<uint64_t>(0x60000,0x28+0x10,8);looks(4);assert(requests==0);
    // Another game version, changed game code, or an old VISE: off. The runner's jump in LOCK is fine.
    fresh();game_version=1;looks(4);assert(requests==0&&trunk_duffel::state.off&&logged("not game version"));
    fresh();changed_function=FILL.address;changed_first_byte=0xE9;looks(4);assert(requests==0&&trunk_duffel::state.off&&logged("DIFFERS"));
    fresh();changed_function=LOCK.address;changed_first_byte=0xE9;looks(2);assert(requests==1);
    fresh();host.abi_minor=1;looks(4);assert(requests==0&&trunk_duffel::state.off);host.abi_minor=2;
    // Three refusals, or three requests without a bag, or three bags that vanish at once: off.
    fresh();answer=Answer::Refused;looks(20);assert(requests==3&&trunk_duffel::state.off);
    fresh();bag_comes=false;for(int i=0;i<30;++i){looks(1);trunk_duffel::state.asked_at-=ANSWER_TIME;}assert(requests==3&&trunk_duffel::state.off);
    fresh();for(int i=0;i<30;++i){looks(1);if(!zero_guid(trunk_duffel::state.bag)){records.erase(next_bag-1);set_bags(44,{45,46});}}
    assert(requests==3&&trunk_duffel::state.off&&logged("disappeared"));
    // An error inside the game: off at once.
    fresh();answer=Answer::Error;looks(10);assert(requests==1&&trunk_duffel::state.off&&logged("Do not save"));
    // Button: nothing by itself. One press behind the car adds one; the next press is a normal one.
    fresh(EmptyDuffel::Button);looks(5);assert(requests==0);
    assert(button()&&requests==1);assert(!button());looks(1);assert(!button()&&requests==1&&logged("one is in the trunk now"));
    fresh(EmptyDuffel::Button);stands[500]=BESIDE;assert(!button()&&requests==0);
    fresh(EmptyDuffel::Button);pickup();assert(!button()&&requests==0);
    fresh(EmptyDuffel::Always);assert(!button()&&requests==0);
    // Through CarryAll's real button path: the press is used up, so no weapon is drawn.
    fresh(EmptyDuffel::Button);{const auto draws=draw_calls;toggle_stow();assert(requests==1&&draw_calls==draws&&quick.phase==QuickPhase::Idle);}
    vise_plugin_shutdown(&host);
    std::cout<<"PASS trunk duffel test\n";
}
