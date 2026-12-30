// Long guns that CarryAll really took off the body. The game no longer carries them, so the
// hands, the walk and the weapon wheel are as if they were not there.
//
// The gun's inventory record is never created, deleted or edited: it stays in the character's
// weapon locker, also while the gun is carried. CarryAll only remembers which bag it belongs to,
// and only until a save is loaded, the character changes or the game closes. After that the gun
// is an owned gun like any other, waiting in the trunk.
//
// Calls and their order: Gun Locker (MIT), src/model.luau. Measured in our own live tests of
// 2026-12-30: the same gun came back with its attachments and ammo, each time in under 0.4 s.
// The return values of the two calls are not a yes or no, so only the effect counts.
#pragma once

size_t bag_limit();

namespace bag_store {
constexpr uint32_t LOCKER_HASH=0x7A2BBA25u, LOCKER_SLOT=0x5FF915FBu, OWNED_GUN_SLOT=0x7A78C04Du;
constexpr uint64_t OFF_THE_BODY=0x462AB879AFF3BBB1ULL; // INVENTORY::_REMOVE_INVENTORY_ITEMS_BY_GUID
constexpr uint64_t BACK_TO_BODY=0xD7510256C5C1AE15ULL; // INVENTORY::_REMOVE_INVENTORY_GUID_FOR_MOVE
constexpr uint32_t LAST_POINT=17, MAX_PARTS=32;
constexpr size_t BODY_LONG_GUNS=2; // the game never lets a character carry more
constexpr auto LOOK_EVERY=std::chrono::milliseconds(250);
constexpr auto MOVE_LIMIT=std::chrono::seconds(3);
constexpr auto ON_ITS_OWN=std::chrono::milliseconds(800);  // time to come back without being drawn
constexpr auto NO_BAG=std::chrono::milliseconds(1000);     // a bag read can fail for a moment
constexpr auto NO_PLAYER=std::chrono::milliseconds(1000);

void say(const std::string& text) {log(("[CarryAll] Bag: "+text).c_str());}
std::string tail(const Guid& g) {return hex32(u32(g.bytes.data()+12));}

// Everything about a gun that must be the same before and after a move.
struct Look {
    bool ok{};
    uint32_t hash{}, slot{}, parts{}, sum{};
    int32_t clip{-1}, reserve{-1};
    Guid parent{};
    std::string text() const {
        return "gun "+hex32(hash)+" parts "+std::to_string(parts)+"/"+hex32(sum)+
            " clip "+std::to_string(clip)+" reserve "+std::to_string(reserve);
    }
    // Reserve ammo is left out: it belongs to the character and changes with every shot from a like gun.
    bool same(const Look& o) const {
        return ok && o.ok && hash==o.hash && slot==o.slot && parts==o.parts && sum==o.sum && clip==o.clip &&
            same_guid(parent,o.parent);
    }
};
Look look(uint64_t lo,uint64_t hi,uint32_t id,const Guid& gun) {
    Look out{};
    Record record{};
    if (!read_item(id,gun,record) || !same_guid(guid_at(record,0),gun)) return out;
    out.hash=u32(record.bytes.data()+0x10);out.slot=u32(record.bytes.data()+0x24);
    out.parent=guid_at(record,0x14);
    const uint32_t count=u32(record.bytes.data()+0x38);
    for (uint32_t i=0;i<count && i<MAX_PARTS;++i) {
        Record part{};
        if (!read_child(id,gun,i,part)) return out; // incomplete, so ok stays false
        ++out.parts;
        out.sum+=u32(part.bytes.data()+0x10)*31u+u32(part.bytes.data()+0x24); // the order does not matter
    }
    uint64_t result{};
    if (scalar("WEAPON::GET_AMMO_IN_CLIP_BY_INVENTORY_UID",{lo,hi,ptr(&out.clip),ptr(gun.bytes.data())},result) && !result) out.clip=-1;
    if (scalar("WEAPON::_GET_CURRENT_AMMO_TYPE_FROM_GUID",{lo,hi,ptr(gun.bytes.data())},result) && result) {
        const uint32_t type=static_cast<uint32_t>(result);
        if (scalar("WEAPON::GET_PED_AMMO_BY_TYPE",{lo,hi,type},result)) out.reserve=static_cast<int32_t>(result);
    }
    out.ok=true;
    return out;
}
constexpr int NOWHERE=-1, UNREADABLE=-2;
int point_of_gun(uint64_t lo,uint64_t hi,const Guid& gun) {
    for (uint32_t point=0;point<=LAST_POINT;++point) {
        Guid g{};
        const auto found=weapon_at(lo,hi,point,g);
        if (found==Probe::Unavailable) return UNREADABLE;
        if (found==Probe::Found && same_guid(g,gun)) return static_cast<int>(point);
    }
    return NOWHERE;
}

enum class Step { Idle, Leaving, Returning, Drawing };
struct Stored { Guid gun{}; Look before{}; };
struct State {
    uint64_t lo{}, hi{};
    uint32_t inventory{};
    Guid parent{}, bag{};
    std::vector<Stored> guns; // the last one in is the first one out
    Step step{Step::Idle};    // what is happening to guns.back()
    bool draw{};              // draw it once it is back
    bool give_back{};         // the bag is gone: put all of them back on the body
    bool drove{};
    Clock::time_point started{}, next{}, no_bag{}, no_player{};
};
State state;

bool any() {return !state.guns.empty();}
bool busy() {return state.step!=Step::Idle || state.give_back;}
size_t stowed() {return state.guns.size()+(hidden.active?1:0)+(second.active?1:0);} // hidden ones count too
bool room() {return stowed()<bag_limit();}
bool in_bag(const Guid& bag) {return any() && same_guid(bag,state.bag);}
bool same_bag(const Guid& parent,const Guid& bag) {return !any() || (same_guid(parent,state.parent) && same_guid(bag,state.bag));}

// Forgetting changes nothing in the game.
void forget(const std::string& why) {
    if (any()) say(why+"; "+std::to_string(state.guns.size())+" gun(s) forgotten, look in the trunk");
    state={};
}
bool move_gun(uint64_t code,uint32_t inventory,const Guid& gun) {
    Guid id=gun;
    vise_native_ctx_v1 call{};
    return invoke_hash(code,{inventory,ptr(id.bytes.data())},call);
}
// Only an owned gun that sits in the weapon locker. A found gun is not safe there: another one
// of the same model may take its place. Those are hidden, as before.
bool can_take(uint64_t lo,uint64_t hi,uint32_t id,const Guid& gun,Look& now) {
    Record record{}, locker{};
    if (!read_item(id,gun,record) || u32(record.bytes.data()+0x24)!=OWNED_GUN_SLOT ||
        !read_item(id,guid_at(record,0x14),locker) || u32(locker.bytes.data()+0x10)!=LOCKER_HASH ||
        u32(locker.bytes.data()+0x24)!=LOCKER_SLOT || !long_gun_point(lo,hi,gun) || !is_long_gun(id,gun)) return false;
    now=look(lo,hi,id,gun);
    return now.ok;
}
// The bag was checked just before, by the normal stow. False: nothing was changed, hide it instead.
bool take(uint64_t lo,uint64_t hi,uint32_t id,const Guid& gun,const Guid& parent,const Guid& bag) {
    Look now{};
    if (busy() || !room() || !same_bag(parent,bag) || !can_take(lo,hi,id,gun,now)) return false;
    if (!move_gun(OFF_THE_BODY,id,gun)) {say("the game's call is unavailable");return false;}
    state.lo=lo;state.hi=hi;state.inventory=id;state.parent=parent;state.bag=bag;
    state.guns.push_back({gun,now});
    state.step=Step::Leaving;state.started=Clock::now();
    say("putting in "+tail(gun)+", "+now.text()+", "+std::to_string(stowed())+" of "+std::to_string(bag_limit())+
        " in the "+bag_kind_text(kind_of_bag(id,bag)));
    return true;
}
size_t long_guns_on_body(uint64_t lo,uint64_t hi,uint32_t id) {
    std::vector<Guid> seen;
    for (const uint32_t point:{0u,1u,BACK_LONG_GUN,OFF_HAND_LONG_GUN}) {
        Guid gun{};
        if (weapon_at(lo,hi,point,gun)!=Probe::Found || !is_long_gun(id,gun)) continue;
        if (std::none_of(seen.begin(),seen.end(),[&](const Guid& g) {return same_guid(g,gun);})) seen.push_back(gun);
    }
    return seen.size();
}
void put_back(bool draw) {
    if (!move_gun(BACK_TO_BODY,state.inventory,state.guns.back().gun)) {
        say("the game's call is unavailable");
        if (state.give_back) forget("the guns could not be returned");
        return;
    }
    state.draw=draw;state.step=Step::Returning;state.started=Clock::now();
    say("taking out "+tail(state.guns.back().gun));
}
// The stow button with no long gun in the hands. False: no free place on the body, nothing changed.
bool retrieve() {
    uint64_t lo{},hi{};uint32_t id{};
    if (!any() || busy() || !get_player_inventory(lo,hi,id) || lo!=state.lo || hi!=state.hi || id!=state.inventory) return false;
    if (vehicle_state(lo,hi)!=VehicleState::OnFoot) {say("not taken out: not on foot");return true;}
    if (long_guns_on_body(lo,hi,id)>=BODY_LONG_GUNS) {say("not taken out: two long guns are already carried");return false;}
    put_back(settings.retrieve_mode==0);
    return true;
}
void compare(uint64_t lo,uint64_t hi,const char* when) {
    const auto& gun=state.guns.back();
    const auto now=look(lo,hi,state.inventory,gun.gun);
    if (!now.ok) say(std::string(when)+": the game no longer has "+tail(gun.gun)+". DO NOT SAVE");
    else say(std::string(when)+": "+tail(gun.gun)+(now.same(gun.before)?" SAME, ":" DIFFERENT, ")+now.text());
}
void advance_move(uint64_t lo,uint64_t hi,Clock::time_point now) {
    const Guid gun=state.guns.back().gun;
    const int point=point_of_gun(lo,hi,gun);
    const auto passed=now-state.started;
    if (state.step==Step::Leaving) {
        if (point==NOWHERE) {compare(lo,hi,"in");state.step=Step::Idle;}
        else if (passed>MOVE_LIMIT) {
            say("the gun did not leave the body, point "+std::to_string(point));
            state.step=Step::Idle;
            if (point>=0) state.guns.pop_back();
        }
        return;
    }
    if (point>=0) {
        compare(lo,hi,"out");
        const bool draw=state.draw && point>1; // 0 and 1 are the hands
        state.step=Step::Idle;state.draw=false;
        state.guns.pop_back();
        if (draw) request_draw(lo,hi,state.inventory,gun);
    } else if (state.step==Step::Returning && passed>ON_ITS_OWN) {
        // Never needed in our tests. Gun Locker always draws the gun at this point.
        vise_native_ctx_v1 call{};
        Guid id=gun;
        const bool sent=invoke_hash(0xC2A86DC7ED046A01ULL,{lo,hi,ptr(id.bytes.data()),1,0,0,0,0},call);
        say(sent?"not back yet, drawing it":"not back yet, and the draw call is unavailable");
        state.step=Step::Drawing;state.started=now;
    } else if (state.step==Step::Drawing && passed>MOVE_LIMIT) {
        say("the gun did not come back. Look in the trunk");
        state.step=Step::Idle;state.draw=false;
        state.guns.pop_back();
    }
}
// Is the bag still there? The same rules as for a hidden gun. While the player is in a vehicle
// the game moves the bag, so that counts for nothing.
void watch_bag(uint64_t lo,uint64_t hi,Clock::time_point now) {
    Guid bag{};
    const bool here=carrier_status(state.inventory,state.parent,bag)==BagStatus::Present && same_guid(bag,state.bag);
    const auto vehicle=vehicle_state(lo,hi);
    if (settings.resume_after_vehicle && vehicle!=VehicleState::OnFoot) {
        state.no_bag={};
        if (vehicle==VehicleState::Transition) state.drove=true;
        return;
    }
    if (here) {state.no_bag={};state.drove=false;return;}
    if (state.no_bag==Clock::time_point{}) {state.no_bag=now;return;}
    const auto wait=state.drove?std::chrono::milliseconds(settings.vehicle_resume_timeout_ms):NO_BAG;
    if (now-state.no_bag<wait || vehicle!=VehicleState::OnFoot) return;
    say("the bag is gone, returning the guns");
    state.give_back=true;
}
void tick() {
    if (!any()) {state={};return;}
    const auto now=Clock::now();
    uint64_t lo{},hi{};uint32_t id{};
    if (!get_player_inventory(lo,hi,id)) {
        if (state.no_player==Clock::time_point{}) state.no_player=now;
        else if (now-state.no_player>=NO_PLAYER) forget("no player (a save is loading)");
        return;
    }
    state.no_player={};
    if (lo!=state.lo || hi!=state.hi || id!=state.inventory) {forget("another character or a loaded save");return;}
    if (state.step!=Step::Idle) {advance_move(lo,hi,now);return;}
    if (now<state.next) return;
    state.next=now+LOOK_EVERY;
    // Taken from the trunk or a locker, or an older save was loaded: then it is not in the bag.
    std::erase_if(state.guns,[&](const Stored& s) {
        const int point=point_of_gun(lo,hi,s.gun);
        Record record{};
        const bool gone=!read_item(id,s.gun,record);
        if (point>=0) say(tail(s.gun)+" is on the body again");
        else if (gone) say(tail(s.gun)+" is no longer owned");
        return point>=0 || gone;
    });
    if (!any()) return;
    if (!state.give_back) watch_bag(lo,hi,now);
    const bool too_many=stowed()>bag_limit(); // the menu can lower LongGunsPerBag
    if ((!state.give_back && !too_many) || vehicle_state(lo,hi)!=VehicleState::OnFoot) return;
    if (long_guns_on_body(lo,hi,id)<BODY_LONG_GUNS) put_back(false);
    else if (state.give_back) forget("no free place on the body");
}
} // namespace bag_store

// For the bag that holds guns now. With nothing stowed, any bag has room for one.
size_t bag_limit() {
    if (!bag_store::any() && !hidden.active) return 1;
    const bool stored=bag_store::any();
    return static_cast<size_t>(guns_that_fit(kind_of_bag(stored?bag_store::state.inventory:hidden.inventory,
        stored?bag_store::state.bag:hidden.bag)));
}
