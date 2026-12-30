// Test build only. Writes to the log what the game reports while the weapon wheel is open,
// to find out whether any call follows the highlighted gun. Every call here only reads.
// Signatures: VISE SDK names, parameter lists from gta6.gg.
#pragma once

namespace wheel_probe {
std::string last_text, last_carried, last_prompts;
bool last_open{};
uint32_t last_buttons{};
int last_right{-1}, last_left{-1};
Clock::time_point next{};

// Weapon type from GET_CURRENT_PED_WEAPON(ped, out hash, int, bool), or "-".
std::string current(uint64_t lo,uint64_t hi,uint64_t p2,uint64_t p3) {
    uint32_t weapon{};
    uint64_t result{};
    return scalar("WEAPON::GET_CURRENT_PED_WEAPON",{lo,hi,ptr(&weapon),p2,p3},result) &&
        static_cast<uint8_t>(result)!=0?hex32(weapon):"-";
}
void tick() {
    const auto now=Clock::now();
    if (now<next) return;
    next=now+std::chrono::milliseconds(100);
    uint64_t lo{},hi{};uint32_t id{};
    if (!get_player_inventory(lo,hi,id)) return;
    const bool open=wheel_input.open;
    if (open!=last_open) {
        log(open?("[CarryAll] WHEEL PROBE: open, opened with "+hex32(wheel_input.opener)+(wheel_input.tab?" Tab":"")).c_str():
            "[CarryAll] WHEEL PROBE: closed");
        last_open=open;
        last_text.clear(); // log the answers again for the new state
    }
    if (open && wheel_input.down!=last_buttons) {
        last_buttons=wheel_input.down;
        log(("[CarryAll] WHEEL PROBE: buttons "+hex32(last_buttons)).c_str());
    }
    // Where both sticks point, to check which one chooses and which place holds which gun.
    if (open) {
        const auto& s=wheel_input.sticks;
        const int right=wheel_place(s.sThumbRX,s.sThumbRY), left=wheel_place(s.sThumbLX,s.sThumbLY);
        if (right!=last_right || left!=last_left) {
            last_right=right;last_left=left;
            log(("[CarryAll] WHEEL PROBE: right stick "+std::to_string(right)+", left stick "+std::to_string(left)+
                (wheel_input.on_long?", STOW on":", STOW off")+(wheel_hint::customize?", beside CUSTOMIZE":", beside DROP")).c_str());
        }
    }
    // Which prompts the game shows, to check how the trunk's weapon menu is told apart.
    const auto& ui=wheel_hint::ui;
    if (open && ui.size>=offsetof(vise_gameui_api_v1,prompt_stack_snapshot)+sizeof(ui.prompt_stack_snapshot) && ui.prompt_stack_snapshot) {
        vise_gameui_prompt_stack_v1 seen{};
        seen.size=sizeof(seen);
        const auto status=ui.prompt_stack_snapshot(ui.ctx,250,&seen);
        std::vector<uint32_t> hashes(seen.hashes,seen.hashes+(status==VISE_OK?(std::min)(seen.count,16u):0u));
        std::sort(hashes.begin(),hashes.end());
        std::string prompts=" status "+std::to_string(status);
        for (const auto hash:hashes) prompts+=" "+hex32(hash);
        if (prompts!=last_prompts) {log(("[CarryAll] WHEEL PROBE: prompts"+prompts).c_str());last_prompts=prompts;}
    }
    // Where every weapon is, as point=type:last part of its GUID. The last part tells two
    // guns of the same type apart.
    std::string carried;
    Record item{};
    for (uint32_t point=0;point<=17;++point) {
        Guid g{};
        if (weapon_at(lo,hi,point,g)!=Probe::Found) continue;
        carried+=" "+std::to_string(point)+"="+
            (read_item(id,g,item)?hex32(u32(item.bytes.data()+0x10)):std::string("?"))+":"+hex32(u32(g.bytes.data()+12));
    }
    if (carried!=last_carried) {
        log(("[CarryAll] WHEEL PROBE: carried"+carried).c_str());
        last_carried=carried;
    }
    // Four candidates for "the highlighted gun". Compare them with what is on the screen.
    uint64_t selected{};
    const bool ok=scalar("WEAPON::GET_SELECTED_PED_WEAPON",{lo,hi},selected);
    Guid guid{};
    const std::string text="selected="+(ok?hex32(static_cast<uint32_t>(selected)):std::string("-"))+
        " current(0,0)="+current(lo,hi,0,0)+" current(0,1)="+current(lo,hi,0,1)+
        " current(1,0)="+current(lo,hi,1,0)+
        " guid="+(get_weapon_guid(lo,hi,guid)?hex32(u32(guid.bytes.data()+12)):std::string("-"));
    if (text!=last_text) {
        log((std::string("[CarryAll] WHEEL PROBE: ")+(open?"open ":"closed ")+text).c_str());
        last_text=text;
    }
}
} // namespace wheel_probe
