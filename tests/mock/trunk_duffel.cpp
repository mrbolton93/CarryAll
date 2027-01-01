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
static constexpr uint32_t BROWN=0x970D49AEu,PINK=0x1D37D4E9u;

static constexpr uint64_t BASE=0x140000000ull;
static unsigned requests=0;static uint32_t asked_item=0;static uint32_t asked_trunk=0,asked_place=0;
static Answer answer=Answer::Accepted;static bool bag_comes=true;
static uint32_t game_version=GAME_VERSION,next_bag=60;
static uint64_t game_size=GAME_SIZE;
// Where the player stands, as each car sees it. Car handles are 500 and 501.
static std::map<uint64_t,Position> stands;static bool car_exists=true;
static float player_x=100; // where the player stands on the map

static Answer pretend_game(uint64_t base,uint32_t inventory,const Guid& parent,uint32_t item,uint32_t slot){
    assert(base==BASE&&inventory==mock_inventory&&is_duffel(item));asked_item=item;
    ++requests;asked_trunk=u32(parent.bytes.data());asked_place=slot;
    if(answer==Answer::Accepted&&bag_comes)add(next_bag++,asked_trunk,item,slot);
    return answer;
}
static Removal pretend_removal(uint64_t base,uint32_t inventory,const Guid& bag,ItemLook& look);
// ---- The game's memory ----
static std::map<uint64_t,std::vector<unsigned char>> memory;
static uint32_t changed_function=0;static unsigned char changed_first_byte=0;
static unsigned removals=0;static uint32_t removed=0;static Removal remove_answer=Removal::Accepted;static bool bag_goes=true;
static uint64_t closest_duffel=0;static bool duffel_exists=true,duffel_attached=true,attach_call=true,delete_works=true;static unsigned deletions=0,mission_calls=0;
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
    poke<uint32_t>(BASE+NO_REQUEST,0,0);
    put_card(0,0x70000,500,42);put_card(1,0x80000,501,48);
}
static Removal pretend_removal(uint64_t base,uint32_t inventory,const Guid& bag,ItemLook& look){
    assert(base==BASE&&inventory==mock_inventory);++removals;removed=u32(bag.bytes.data());look.found=true;
    if(remove_answer==Removal::Accepted&&bag_goes){
        for(uint32_t from:{44u,4u}){auto& list=children[from];list.erase(std::remove(list.begin(),list.end(),removed),list.end());write32(records[from],0x38,static_cast<uint32_t>(list.size()));}
        records.erase(removed);
    }
    return remove_answer;
}
static int target_image(void*,vise_target_image_info_v1* out){
    assert(out->size==sizeof(*out));
    out->base_address=BASE;out->image_size=game_size;out->coff_timestamp=game_version;return VISE_OK;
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
        assert(c->arg_count==4&&c->args[2]==std::bit_cast<uint32_t>(player_x)&&c->args[3]==0x66&&stands.count(c->args[0]));
        const Position p=stands[c->args[0]];
        c->return_count=2;c->returns[0]=static_cast<uint64_t>(std::bit_cast<uint32_t>(p.ahead))<<32|std::bit_cast<uint32_t>(p.right);
        c->returns[1]=0xDEAD00000000ull|std::bit_cast<uint32_t>(p.up);return VISE_OK;
    }
    const auto name=names.find(hash);
    if(name!=names.end()&&name->second=="ENTITY::GET_ENTITY_COORDS"&&c->args[0]==100){c->return_count=2;c->returns[0]=std::bit_cast<uint32_t>(player_x);c->returns[1]=0x66;return VISE_OK;}
    if(name!=names.end()&&name->second=="ENTITY::DOES_ENTITY_EXIST"){c->return_count=1;c->returns[0]=c->args[0]==800?duffel_exists:c->args[0]==801||car_exists;return VISE_OK;}
    if(name!=names.end()&&name->second=="ENTITY::SET_ENTITY_AS_MISSION_ENTITY"){assert(c->arg_count==4&&c->args[0]==800&&c->args[2]==1&&c->args[3]==1);++mission_calls;return VISE_OK;}
    if(name!=names.end()&&name->second=="ENTITY::DELETE_ENTITY"){auto* object=reinterpret_cast<uint64_t*>(c->args[0]);assert(c->arg_count==1&&object[0]==800&&!duffel_attached&&mission_calls==deletions+1&&!records.count(310));++deletions;object[0]=object[1]=0;if(delete_works)duffel_exists=false;return VISE_OK;}
    // The carried duffel's object is 800. Another duffel on the ground is 801.
    if(name!=names.end()&&name->second=="OBJECT::GET_CLOSEST_OBJECT_OF_TYPE"){
        assert(c->arg_count==6&&c->args[2]==0x40000000&&c->args[3]==DUFFEL_MODEL);c->return_count=2;c->returns[0]=c->args[5]==0?closest_duffel:0;c->returns[1]=0;return VISE_OK;
    }
    if(name!=names.end()&&name->second=="ENTITY::GET_ENTITY_MODEL"){c->return_count=1;c->returns[0]=DUFFEL_MODEL;return VISE_OK;}
    if(name!=names.end()&&name->second=="ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY"){
        assert(c->arg_count==4&&c->args[2]==100&&c->args[3]==101);if(!attach_call)return VISE_ERR_NOT_SUPPORTED;
        c->return_count=1;c->returns[0]=c->args[0]==800&&duffel_attached;return VISE_OK;
    }
    if(hash==0xE7A37576779202C1ull){const Guid parent=short_guid(c->args[1]);c->args[1]=ptr(parent.bytes.data());return invoke_native(ctx,hash,c);}
    return invoke_native(ctx,hash,c);
}
static bool logged(const char* text){return fs::exists(local_log_path)&&read_text(local_log_path).find(text)!=std::string::npos;}
static void looks(int n){while(n--){trunk_duffel::state.next_look={};on_tick(nullptr,0);}}
static void set_bags(uint32_t trunk,std::vector<uint32_t> bags){children[trunk]=bags;write32(records[trunk],0x38,static_cast<uint32_t>(bags.size()));}
static constexpr Position BEHIND{0.2f,-3.0f,0.1f},BESIDE{2.5f,0.0f,0.0f},FAR{3.0f,-9.0f,0.0f};
static void fresh(EmptyDuffel mode=EmptyDuffel::Always){ // as if the game had just started, with no bag on, behind car 500
    trunk_duffel::state={};settings=Settings{};settings.empty_duffel=mode;drop();quick={};hidden={};slung={};draw_check={};
    requests=asked_trunk=asked_place=0;removals=removed=0;remove_answer=Removal::Accepted;ask_removal=pretend_removal;bag_goes=true;answer=Answer::Accepted;bag_comes=true;game_version=GAME_VERSION;game_size=GAME_SIZE;
    mock_inventory=LUCIA_INVENTORY;in_vehicle=predicate=false;ask_game=pretend_game;read_memory=pretend_memory;changed_function=0;
    fill_memory();stands={{500,BEHIND},{501,FAR}};car_exists=true;holstered=true;
    set_bags(44,{45,46});set_bags(49,{});write32(records[44],0x10,TRUNK_SIZES[3].item);
    closest_duffel=0;duffel_exists=duffel_attached=attach_call=delete_works=true;deletions=mission_calls=0;fs::remove(local_log_path);
}

int main(){
    add(1,0,INVENTORY_ROOT_HASH,INVENTORY_ROOT_SLOT);
    add(2,1,CHARACTER_BRANCH_HASH,LUCIA_BAG_BRANCH);add(3,2,0x298d4e30,0x7a78c04d);
    add(4,2,BAG_PARENT_HASH,BAG_PARENT_SLOT);add(5,4,BROWN,BAG_SLOT);
    add(9,1,CHARACTER_BRANCH_HASH,JASON_BAG_BRANCH);add(6,9,BAG_PARENT_HASH,BAG_PARENT_SLOT);
    // Two cars: 42 with a ten-bag trunk holding two bags with loot, 48 with an empty two-bag trunk.
    add(40,1,0x87C367A9,0x54952067);add(41,40,0x9D966C16,0x55A21112);add(42,41,0xCDA6A1A1,0x1142580E);
    add(44,42,TRUNK_SIZES[3].item,TRUNK_SLOT);add(45,44,BROWN,TRUNK_PLACES[0]);add(46,44,CANDIDATE_HASH,TRUNK_PLACES[1]);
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
    // Native builds: Tequila's is larger, with the same version. A smaller one, another version or changed code: off.
    fresh();game_size=0x0B073000;looks(2);assert(requests==1&&asked_trunk==44&&logged("native build"));
    fresh();game_size=GAME_SIZE-0x1000;looks(4);assert(requests==0&&trunk_duffel::state.off&&logged("not game version"));
    fresh();game_size=0x0B073000;game_version=1;looks(4);assert(requests==0&&trunk_duffel::state.off);
    fresh();game_size=0x0B073000;changed_function=FILL.address;changed_first_byte=0xE9;looks(4);assert(requests==0&&trunk_duffel::state.off&&logged("DIFFERS"));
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
    // ---- Removing ----
    const auto with_empty=[](EmptyDuffel mode=EmptyDuffel::Always){ // an empty duffel of ours waits, the player comes with a bag
        fresh(mode);add(300,44,BROWN,TRUNK_PLACES[2]);write32(records[300],0x38,0);pickup();
    };
    // Coming with a bag, after two looks: gone, once. Bags with loot stay. Storing the bag brings a new one.
    with_empty();looks(1);assert(removals==0);looks(1);assert(removals==1&&removed==300&&children[44]==std::vector<uint32_t>({45,46}));
    looks(5);assert(removals==1&&requests==0&&logged("the empty one is removed"));
    drop();looks(3);assert(requests==1&&removals==1&&!trunk_duffel::state.off);
    // A full trunk with one empty duffel in it: its place becomes free for the player's bag.
    with_empty();write32(records[44],0x10,TRUNK_SIZES[1].item);add(301,44,BROWN,TRUNK_PLACES[3]);write32(records[301],0x38,1);
    looks(3);assert(removals==1&&removed==300);
    // A bag taken out of the trunk while standing there: the menu may be open, so nothing goes.
    with_empty();drop();looks(2);pickup();looks(5);assert(removals==0);
    stands[500]=FAR;looks(1);stands[500]=BEHIND;looks(2);assert(removals==1); // walked off and came back
    // Getting out of the car with a bag counts as coming with it. A bag in the hand counts too.
    with_empty();drop();looks(2);pickup();in_vehicle=predicate=true;looks(1);assert(removals==0);in_vehicle=predicate=false;looks(2);assert(removals==1);
    with_empty();write32(records[5],0x24,HAND_BAG_SLOT);looks(2);assert(removals==1);write32(records[5],0x24,BAG_SLOT);
    // Never: with the setting Off, without a bag, or an empty bag of another type. Button removes as well.
    with_empty(EmptyDuffel::Off);looks(5);assert(removals==0);
    with_empty();drop();looks(5);assert(removals==0&&requests==0);
    with_empty();write32(records[300],0x10,0xE3248CD4);looks(5);assert(removals==0); // empty, but not a duffel
    with_empty(EmptyDuffel::Button);looks(2);assert(removals==1);looks(3);drop();looks(5);assert(requests==0);
    // Every design is removed.
    for(const DuffelDesign& d:DUFFEL_DESIGNS){with_empty();write32(records[300],0x10,d.item);looks(2);assert(removals==1);}
    // ---- The design ----
    // The defaults, then both settings in any case. A bad value keeps the default.
    assert(Settings{}.duffel_choice==DuffelChoice::Random&&Settings{}.specific_duffel==SECOND_BAG_HASH);
    const auto read=[](std::string text){settings=Settings{};std::istringstream in("[Gameplay]\n"+text+"\n");read_settings(in);};
    for(auto [text,choice]:{std::pair{"random",DuffelChoice::Random},{"RandomLessPink",DuffelChoice::LessPink},{"SPECIFIC",DuffelChoice::Specific},{"Pink",DuffelChoice::Random},{"",DuffelChoice::Random}}){
        read(std::string("DuffelDesign=")+text);assert(settings.duffel_choice==choice);}
    for(auto [text,item]:{std::pair{"pink",PINK},{"Light Gray",0x7B719277u},{"SWINGERCLUB",CANDIDATE_HASH},{"Random",SECOND_BAG_HASH},{"Purple",SECOND_BAG_HASH},{"",SECOND_BAG_HASH}}){
        read(std::string("SpecificDuffel=")+text);assert(settings.specific_duffel==item);}
    // Every name is listed in the INI, is different, and gives exactly its own design.
    std::unordered_set<uint32_t> types;std::unordered_set<std::string> names_seen;
    for(const DuffelDesign& d:DUFFEL_DESIGNS){
        types.insert(d.item);names_seen.insert(d.name);assert(std::string(DEFAULT_INI).find(std::string(" ")+d.name)!=std::string::npos);
        fresh();std::istringstream in(std::string("[Gameplay]\nDuffelDesign=Specific\nSpecificDuffel=")+d.name+"\n");read_settings(in);
        looks(3);assert(requests==1&&asked_item==d.item&&logged((std::string("design ")+d.name+" (Specific)").c_str()));
    }
    assert(types.size()==15&&names_seen.size()==15);
    // Both random choices give each design its share. Always the same dice here.
    for(const bool less:{false,true}){
        std::mt19937 dice(1);std::map<uint32_t,int> times;constexpr int ROUNDS=100000;
        for(int i=0;i<ROUNDS;++i)++times[less?less_pink_duffel(dice):random_duffel(dice)];
        for(const DuffelDesign& d:DUFFEL_DESIGNS){
            const double wanted=less?double(ROUNDS)*d.weight/total_weight():ROUNDS/15.0;
            assert(std::fabs(times[d.item]-wanted)<=5*std::sqrt(wanted));
        }
        const int pink=times[PINK]+times[0xDFFCDA74u]+times[0xFAE51158u];
        assert(less?pink<ROUNDS*4/100:pink>ROUNDS*19/100);
    }
    // The setting reaches the game: 300 bags each, with 60 pink ones expected for Random and 9 for Less Pink.
    int pinks[2]{};
    for(const bool less:{false,true})for(int i=0;i<300;++i){
        fresh();settings.duffel_choice=less?DuffelChoice::LessPink:DuffelChoice::Random;looks(3);assert(requests==1&&is_duffel(asked_item));
        assert(logged(less?"(RandomLessPink)":"(Random)"));
        pinks[less]+=asked_item==PINK||asked_item==0xDFFCDA74u||asked_item==0xFAE51158u;
    }
    assert(pinks[0]>pinks[1]);
    // Another design chosen while CarryAll's own bag waits: nothing at the car, changed once after coming back.
    const auto come_back=[]{stands[500]=FAR;looks(1);stands[500]=BEHIND;looks(8);};
    const auto pick=[](uint32_t item){settings.duffel_choice=DuffelChoice::Specific;settings.specific_duffel=item;};
    fresh();pick(BROWN);looks(3);assert(requests==1&&asked_item==BROWN);
    pick(PINK);looks(5);assert(requests==1&&removals==0);
    come_back();assert(removals==1&&requests==2&&asked_item==PINK&&children[44].size()==3&&!trunk_duffel::state.off);
    come_back();assert(removals==1&&requests==2);
    settings.duffel_choice=DuffelChoice::Random;come_back();assert(removals==1&&requests==2);     // random keeps what is there
    settings.duffel_choice=DuffelChoice::LessPink;come_back();assert(removals==1&&requests==2);
    // Not changed: with the button, setting Off, a bag that got loot, or one that CarryAll did not add.
    for(const auto mode:{EmptyDuffel::Button,EmptyDuffel::Off}){
        fresh();pick(BROWN);looks(3);pick(PINK);settings.empty_duffel=mode;come_back();assert(removals==0&&requests==1);}
    fresh();pick(BROWN);looks(3);write32(records[next_bag-1],0x38,1);pick(PINK);come_back();assert(removals==0&&requests==2);
    with_empty();drop();pick(PINK);come_back();assert(removals==0&&requests==0);
    // A bag picked up right after arriving, then stored: the trunk menu may be open, so nothing goes.
    fresh();pick(BROWN);looks(3);pick(PINK);
    stands[500]=FAR;looks(1);stands[500]=BEHIND;looks(1);pickup();looks(1);drop();looks(5);assert(removals==0);
    // A refused removal: no loop.
    fresh();pick(BROWN);looks(3);pick(PINK);remove_answer=Removal::Refused;
    for(int i=0;i<3;++i)come_back();
    assert(removals==1&&requests==1&&trunk_duffel::state.never_remove);
    // Never the bag that hides a gun, and never while the car, trunk or character is unclear.
    with_empty();std::memcpy(hidden.bag.bytes.data(),records[300].bytes.data(),16);hidden.active=true;
    trunk_duffel::state.next_look={};trunk_duffel::tick();trunk_duffel::state.next_look={};trunk_duffel::tick();assert(removals==0);hidden={};
    with_empty();stands[500]=FAR;looks(5);assert(removals==0);
    with_empty();game_version=1;looks(5);assert(removals==0);
    // The same bag back at once: stop. Back after a while (an older save was loaded): removed again.
    for(const int seconds:{0,11}){
        with_empty();looks(3);assert(removals==1);add(300,44,BROWN,TRUNK_PLACES[2]);write32(records[300],0x38,0);
        trunk_duffel::state.asked_at-=std::chrono::seconds(seconds);looks(5);assert(removals==(seconds?2u:1u)&&trunk_duffel::state.never_remove==(seconds==0));
    }
    // One failure of any kind: no more removals until a restart, but adding still works.
    for(int kind=0;kind<5;++kind){
        with_empty();if(kind==0)remove_answer=Removal::Error;if(kind==1)remove_answer=Removal::Refused;if(kind==2)bag_goes=false;if(kind==3)remove_answer=Removal::NotAllowed;if(kind==4)remove_answer=Removal::NotFound;
        looks(3);trunk_duffel::state.asked_at-=ANSWER_TIME;looks(5);assert(removals==1&&trunk_duffel::state.never_remove);
        set_bags(44,{45,46});drop();trunk_duffel::state.bag={};looks(3);assert(requests==(kind==0?0u:1u));
    }
    // ---- A dropped empty duffel ----
    // The player walks around with one empty duffel (record 310, object 800), away from any car.
    const auto wait=[]{looks(1);trunk_duffel::state.loose_since-=LOOSE_TIME;looks(1);};
    const auto carry=[](uint32_t slot=BAG_SLOT,uint32_t item=BROWN){
        fresh();stands={{500,FAR},{501,FAR}};add(310,4,item,slot);write32(records[310],0x38,0);set_bags(4,{310});closest_duffel=800;
    };
    // Worn, then loose for three seconds: removed once, and another can be added at the car.
    for(const uint32_t slot:{BAG_SLOT,HAND_BAG_SLOT}){
        carry(slot);looks(3);assert(removals==0&&logged("object=2"));
        duffel_attached=false;looks(3);assert(removals==0&&logged("object=3"));
        wait();assert(removals==1&&removed==310&&children[4].empty());assert(deletions==0);wait();assert(removals==1&&logged("the empty one is removed"));looks(3);assert(deletions==1&&logged("is gone from the ground"));
        stands[500]=BEHIND;looks(3);assert(requests==1&&removals==1&&!trunk_duffel::state.never_remove);
    }
    for(const DuffelDesign& d:DUFFEL_DESIGNS){carry(BAG_SLOT,d.item);looks(2);duffel_attached=false;wait();assert(removals==1);}
    // Loose for a moment only, such as a change from hand to back: stays.
    carry();looks(2);duffel_attached=false;looks(1);duffel_attached=true;looks(1);trunk_duffel::state.loose_since-=LOOSE_TIME;duffel_attached=false;looks(1);assert(removals==0);
    // Never seen on the player, but another duffel lies close: that may be the bag, so it stays.
    const auto missing=[](float walked){trunk_duffel::state.missing_since-=MISSING_TIME;player_x+=walked;looks(1);};
    carry();closest_duffel=801;wait();wait();missing(4);missing(4);assert(removals==0&&logged("object=1"));
    // The game threw the object away after its contents were viewed, but still lists the item as
    // worn (live, 2026-12-31). The leftover is removed, so the trunk gets a new one.
    carry();looks(2);duffel_exists=false;closest_duffel=0;looks(3);assert(removals==0&&logged("object=4")&&logged("object=0"));
    missing(0);missing(2);assert(removals==0); // not walked away: the bag's own screen may be open
    missing(2);assert(removals==1&&removed==310&&logged("disappeared"));
    looks(2);assert(deletions==0);stands[500]=BEHIND;looks(3);assert(requests==1&&removals==1);
    // Walked away too soon, and back again in time: stays.
    carry();looks(2);duffel_exists=false;closest_duffel=0;looks(2);player_x+=4;looks(2);assert(removals==0);
    duffel_exists=true;closest_duffel=800;looks(2);duffel_exists=false;closest_duffel=0;looks(2);player_x+=4;looks(1);assert(removals==0);
    // A save made with such a leftover: the same.
    carry();closest_duffel=0;looks(2);assert(removals==0&&logged("object=0"));missing(4);assert(removals==1);
    // A jump over the map (loading, a mission) starts again. So does a vehicle. No car in the game's list: still loading.
    carry();looks(2);duffel_exists=false;closest_duffel=0;looks(2);missing(50);assert(removals==0);looks(1);assert(removals==0);missing(4);assert(removals==1);
    carry();looks(2);duffel_exists=false;closest_duffel=0;looks(2);in_vehicle=predicate=true;missing(4);in_vehicle=predicate=false;looks(1);assert(removals==0);
    carry();looks(2);duffel_exists=false;closest_duffel=0;poke<uint64_t>(0x60000,8,0);looks(2);missing(4);missing(4);assert(removals==0);
    // With loot inside, or with the setting Off: never removed.
    carry();write32(records[310],0x38,1);closest_duffel=0;looks(2);missing(4);missing(4);assert(removals==0);
    carry();settings.empty_duffel=EmptyDuffel::Off;closest_duffel=0;looks(2);missing(4);assert(removals==0);
    carry();looks(2);duffel_attached=attach_call=false;wait();wait();assert(removals==0);
    // Never with loot inside, of another type, with a second bag, in a vehicle, or with the setting Off.
    carry();looks(2);duffel_attached=false;looks(1);write32(records[310],0x38,1);wait();wait();assert(removals==0);
    carry(BAG_SLOT,0xE3248CD4);looks(2);duffel_attached=false;wait();assert(removals==0);
    carry();looks(2);add(311,4,BROWN,HAND_BAG_SLOT);write32(records[311],0x38,0);set_bags(4,{310,311});duffel_attached=false;wait();wait();assert(removals==0);
    carry();looks(2);duffel_attached=false;in_vehicle=predicate=true;wait();wait();assert(removals==0);in_vehicle=predicate=false;
    carry();settings.empty_duffel=EmptyDuffel::Off;looks(2);duffel_attached=false;wait();assert(removals==0);
    // The bag that hides a gun: loose for a second shows the gun, and only then the bag is removed.
    // With the setting Off or unknown game code, the gun is shown and nothing is removed.
    const auto only=[](int n){while(n--){trunk_duffel::state.next_look={};trunk_duffel::tick();}}; // without the mod's own bag checks
    for(int kind=0;kind<3;++kind){
        carry();if(kind==1)settings.empty_duffel=EmptyDuffel::Off;
        std::memcpy(hidden.bag.bytes.data(),records[310].bytes.data(),16);hidden.active=true;
        only(2);if(kind==2)trunk_duffel::state.off=true;
        only(2);assert(hidden.active);
        duffel_attached=false;only(1);assert(hidden.active&&removals==0);
        duffel_attached=true;only(1);duffel_attached=false;only(1);assert(hidden.active); // back on: the time starts again
        trunk_duffel::state.loose_since-=trunk_duffel::SHOW_GUN_TIME;only(1);assert(!hidden.active&&removals==0);
        trunk_duffel::state.loose_since-=LOOSE_TIME;only(1);assert(removals==(kind==0?1u:0u));
    }
    // Another bag hides the gun: this one says nothing about it.
    carry();only(2);hidden.active=true;duffel_attached=false;only(1);trunk_duffel::state.loose_since-=LOOSE_TIME;only(1);assert(hidden.active);hidden={};
    // The same for the bag that holds a gun: asked for once it is dropped, and never removed before the gun is out.
    with_empty();bag_store::state.guns.resize(1);std::memcpy(bag_store::state.bag.bytes.data(),records[300].bytes.data(),16);only(2);assert(removals==0);bag_store::state={};
    carry();bag_store::state.guns.resize(1);std::memcpy(bag_store::state.bag.bytes.data(),records[310].bytes.data(),16);
    only(2);duffel_attached=false;only(1);assert(!bag_store::state.give_back);
    trunk_duffel::state.loose_since-=LOOSE_TIME;only(2);assert(bag_store::state.give_back&&removals==0);bag_store::state={};only(1);assert(removals==1);
    // The same when its object disappeared: the guns first, then the bag.
    carry();bag_store::state.guns.resize(1);std::memcpy(bag_store::state.bag.bytes.data(),records[310].bytes.data(),16);
    only(2);duffel_exists=false;closest_duffel=0;only(2);assert(!bag_store::state.give_back);
    trunk_duffel::state.missing_since-=MISSING_TIME;player_x+=4;only(2);assert(bag_store::state.give_back&&removals==0);bag_store::state={};only(1);assert(removals==1);
    // With the setting Off the guns still come back, and nothing is removed.
    carry();settings.empty_duffel=EmptyDuffel::Off;bag_store::state.guns.resize(1);std::memcpy(bag_store::state.bag.bytes.data(),records[310].bytes.data(),16);
    only(2);duffel_exists=false;closest_duffel=0;only(2);trunk_duffel::state.missing_since-=MISSING_TIME;player_x+=4;only(1);
    assert(bag_store::state.give_back);bag_store::state={};only(2);assert(removals==0);
    // A refused removal: no more until a restart.
    carry();looks(2);duffel_attached=false;remove_answer=Removal::Refused;wait();wait();wait();assert(removals==1&&trunk_duffel::state.never_remove&&deletions==0);
    // The object stays, is worn again, or cannot be checked: asked once at most, no loop. Trunk removals delete nothing.
    carry();looks(2);duffel_attached=delete_works=false;wait();looks(6);assert(removals==1&&deletions==1&&logged("still on the ground"));
    carry();looks(2);duffel_attached=false;wait();duffel_attached=true;looks(6);assert(removals==1&&deletions==0);
    carry();looks(2);duffel_attached=false;wait();attach_call=false;looks(6);assert(removals==1&&deletions==0);
    carry();looks(2);duffel_attached=false;bag_goes=false;wait();trunk_duffel::state.asked_at-=ANSWER_TIME;looks(6);assert(removals==1&&deletions==0);
    with_empty();looks(6);assert(removals==1&&deletions==0);
    // Changed game code: nothing is called.
    carry();looks(2);changed_function=TAKE_AWAY.address;changed_first_byte=0xE9;duffel_attached=false;wait();assert(removals==0&&trunk_duffel::state.off);
    vise_plugin_shutdown(&host);
    std::cout<<"PASS trunk duffel test\n";
}
