# VISE API reference

## ABI 1.1 baseline

Header: sdk\VISE-Offline-Luau-0.1.0-windows-x64\include\vise.h.
Use VISE_PLUGIN_ENTRY / VISE_PLUGIN_SHUTDOWN. Verify ABI major/minor and prefix size through resolve_native_name; check pointers. Use register_tick and unregister_tick; execute natives on the gameplay callback. A native call context has size, arg_count, return_count, flags (zero), args[] and returns[].

- Ped handle: two uint64_t argument/return slots (128-bit); zero in both halves is invalid.
- GUID buffer: 16 significant raw bytes, copied without changing DWORD/half-word order. Allocate 32 aligned bytes for lookup calls as in the wardrobe reference.
- Scalar result: verify host status is VISE_OK and at least one return slot exists. Do not confuse successful call or nonzero result with verified gameplay effect.

## VISE Menu page (v0.5.3, tested live)

- `vise-menu.asi` exports `vise_menu_get_ext_v1()`, a size-tagged function table. Layout from
  the SDK sample `sdk/examples/custom_menu_plugin.cpp`. CarryAll needs version 1.2 of the
  table (up to `set_visible`); VISE 1.0.0, 1.0.1 and 1.2.1 have 1.3.
- Limits: 64 options per list, 80 bytes per label, 240 per description, 120 per info text.
- Look up the module again before each use: VISE Menu can load later, or be reloaded.
- `is_menu_open` in the VISE host table (ABI 1.2, optional) covers VISE Menu and other VISE UI.

## Verified in-game

| Native | Signature | Observed |
|---|---|---|
| PLAYER::PLAYER_PED_ID | ->h | 128-bit player handle |
| INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED | h->i32 | Lucia C0000002 (documented); Jason C0000003 (live-tested) |
| WEAPON::GET_CURRENT_PED_WEAPON | h,buf,i32,b->b | current weapon hash via 4-byte out buffer |
| WEAPON::_GET_CURRENT_PED_WEAPON_GUID | h,buf->b | individual GUID, unavailable while unarmed in test |
| WEAPON::_GET_CURRENT_AMMO_TYPE_FROM_GUID | h,buf->u32 | ammo type |
| WEAPON::GET_PED_AMMO_BY_TYPE | h,u32->i32 | ammo count by type |
| WEAPON::GET_AMMO_IN_CLIP_BY_INVENTORY_UID | h,buf,buf->b | loaded ammo out buffer |
| INVENTORY::INVENTORY_GET_INVENTORY_ITEM | i32,buf,buf,b->b | 128-byte output record; current weapon matched GUID and hash |
| INVENTORY::_INVENTORY_GET_INVENTORY_ITEM_CHILD | i32,buf,i32,buf->b | inventory child traversal worked |
| INVENTORY::_REMOVE_INVENTORY_ITEMS_BY_GUID (0x462AB879AFF3BBB1) | i32,buf | takes an owned long gun off the body; its record stays in the weapon locker (v0.6.0, 2026-12-30). The return value is not a yes or no |
| INVENTORY::_REMOVE_INVENTORY_GUID_FOR_MOVE (0xD7510256C5C1AE15) | i32,buf | puts that gun back on the body in under 0.4 s, same ID, attachments and ammo (v0.6.0, 2026-12-30). The return value is not a yes or no |
| INVENTORY::_SET_LONGARM_CARRY_LIMIT | i32,u32->b | native reported success at 6; wheel remained two slots |
| INVENTORY::_RESET_LONGARM_CARRY_LIMIT | i32->b | native reported success |

## Experimental / unresolved

- INVENTORY::_INVENTORY_EQUIP_ITEM_WITH_GUID (i32,buf,b,u32->i32) — wardrobe reference uses false/true for clothing. For a weapon, false returned 0; weapon did not disappear. True returned nonzero but was already held; retrieval unproven.
- _INVENTORY_MOVE_INVENTORY_ITEM, _INVENTORY_SWAP_INVENTORY_ITEM, _INVENTORY_UNEQUIP_ITEM, _IS_WEAPON_A_LONGARM: names/hashes known, signatures and effects not verified. Do not invoke blindly.
- _INVENTORY_GET_ITEM_QUANTITY_WITH_GUID: name exists, signature unverified; do not invoke in this version.
- Bag-specific natives not found by name.

## Inventory record layout

Source: local reference/lib/wardrobe_shop.luau (equip_granted_guid_live); v0.2.3/v0.2.4 game tests.

| Offset | Meaning or hypothesis |
|---|---|
| 0x00 | GUID (first 16 bytes) |
| 0x10 | item hash (u32) |
| 0x14 | parent GUID (16 bytes) |
| 0x24 | slot hash (u32) |
| 0x28 | apparent equipped byte; not valid as general weapon-equipped state |
| 0x38 | child count (u32); used for traversal |
| 0x30 | observed u32 item quantity; five loot records matched gameplay counts |
| other | unknown; retain raw bytes |

Do not infer additional semantics from unverified offsets.

## Bag discoveries (v0.2.5 in-game)

- ADD53A2D / slot 5E21B84F: persistent bag parent. Two instances existed, one with the carried bag.
- 0F8B3AA4 / slot 2A0DE6F6: bag record, absent when dropped and reissued with new GUID when picked up.
- Loot records all in E2F17C38. Observed quantity at offset 0x30: 961EDE90=7, F0C21B48=6, ED5FEE9F=5, 2344AD8C=4, 0E75D177=4. Quantity correlation identifies jewelry, precious jewelry, ecstasy; two 4-count items are ambiguous.
- DF585731 did not track bag presence; previous suspicion disproven.

## External native research and v0.2.6 test
- VISE developer portal (https://letilav0.github.io/VISE/) documents VM-managed request-object validation for _INVENTORY_MOVE_INVENTORY_ITEM, _INVENTORY_SWAP_INVENTORY_ITEM, and related mutation natives. Do not pass ordinary GUID buffers/raw structs to them.
- https://gta6.gg/natives/0xA71ADD9A96D61DDE/ lists GET_PED_WEAPON_GUID_AT_ATTACH_POINT with ped handle, GUID out pointer, integer and bool. The integer's other semantics are uncertain. In v0.2.6 the target matched exactly one point, 9, and concealment worked. v0.3.0 requires this unique match.
- https://gta6.gg/natives/0xA3F368F3981DE533/ lists _SET_PED_WEAPON_ATTACH_POINT_VISIBILITY as ped, attach point integer, bool. VI Emotes independently uses this call (https://github.com/skicarver522/VI-Emotes/blob/main/scripts/lib/vi_emotes_wpn.luau). Point 9 worked for the tested weapon in v0.2.6; other points are not established.
- v0.3.0 new experimental calls: WEAPON::_GET_DEFAULT_UNARMED_WEAPON_HASH (h->u32) and WEAPON::SET_CURRENT_PED_WEAPON (h,u32,b,i32,b,b,i32 in the existing reference and VI Emotes). Selection change is requested, then verified by the original GUID reaching point 9. Verify automatic holstering in-game; manual fallback uses the proven path.
- No direct inventory transfer, capacity increase or police logic is part of this prototype.

## Vehicle transitions (v0.3.1, live-tested through v0.3.7)

- Native 0xE2DA35F466854298, build 1.0.2.1, community names PED::IS_PED_IN_ANY_VEHICLE / PED::_IS_PED_IN_ANY_VEHICLE_EX. Five argument cells: 128-bit ped, atGetIn, includeLeaving, p3; returns bool. Call with all three flags true. The code invokes the exact hash to avoid a similarly named other native. Community static-analysis references: https://gta6.gg/natives/0xE2DA35F466854298/ and https://hexm.net/gta6-nativedb/ped/_is_ped_in_any_vehicle_ex/. Works on Larp More Better.
- Suspend clears the currently applied visibility override without forgetting the original stow intent. No hide request occurs during an identified vehicle transition. Resume validates the same bag GUID, exact item record and unique proven point 9. Missing/ambiguous attachment does not cause a write to hide another weapon.

## v0.3.2 additions (verified in-game)

- WEAPON::SET_CURRENT_PED_WEAPON_BY_GUID, hash 0xC2A86DC7ED046A01: ped[2], existing GUID pointer, bool, int, bool, bool, int; eight cells, void. Use the same selection flags as the already working hash holster native (1,0,0,0,4), restore visibility first, then verify the original GUID in a hand. Failure leaves normal weapon wheel access. Reference: https://gta6.gg/natives/0xC2A86DC7ED046A01/.
- PED::GET_VEHICLE_PED_IS_IN, hash 0xE5D157829F6B52FE: ped[2], includeEntering=true; returns two vehicle handle words. Use in addition to the v0.3.1 five-cell predicate, not as a replacement. A nonzero handle or true predicate confirms transition. Reference: https://hexm.net/gta6-nativedb/ped/get_vehicle_ped_is_in/.
- PlayStation controllers (`src/playstation_pad.h`): found with GetRawInputDeviceList, opened
  shared and read-only, reports read with overlapped ReadFile. Button byte / trigger byte:
  DualSense USB report 01 = 8 / 5, Bluetooth report 31 = 9 / 6, short report 01 (10 or
  78 bytes) = 5 / 8; DualShock 4 report 01 = 5 / 8, Bluetooth report 11 = 7 / 10. Layouts
  from SDL and VISE Menu, simulated tests only.
- Weapon wheel choice without an XInput pad (`game_wheel_place`): `PAD::GET_CONTROL_NORMAL`,
  0xACD84A9C13C36472, (int control=0, Hash action) -> float, read-only.
  [Community native signature](https://gta6.gg/natives/0xACD84A9C13C36472/). Actions are the hashes of
  INPUT_HUD_QUICK_SELECT_RIGHT_AXIS_X (0xC3F35F77) and _Y (0xD234FBFA); up is minus.
  Reading the game file suggests a limit of 0.6. The log of 2026-12-29 followed the mouse through
  all eight places. PlayStation controllers: simulated tests only.
- Attach points 9 and 10 do not match the wheel's long gun slots: the first gun put on the body
  goes to 9, the next to 10. Both orders were logged on 2026-12-29.
- XInputGetState retrieves controller state for slots 0–3. Dynamically loaded from the Windows system directory, no new import library or game DLL. Reference: https://learn.microsoft.com/en-us/windows/win32/api/xinput/nf-xinput-xinputgetstate.

## v0.3.3 selection and visibility refinement

- Existing WEAPON::SET_CURRENT_PED_WEAPON 0xAB6883F352096D4D has an immediate-selection/force flag in the fourth native cell (after the two ped cells and weapon hash). Animated mode uses false; instant uses the proven true. The community analysis describes the flag as bForceInHand. Reference: https://hexm.net/gta6-nativedb/weapon/set_current_ped_weapon/. This is a request for normal engine behavior, not proof it plays the native sling animation. Wait for the original back GUID and repeated stable alignment.
- v0.3.2 live observation: child changed before vehicle detection, then same GUID returned; empty parent on bag drop/trunk. v0.3.3 short child-gap retention applies only to an already hidden original attachment, not a newly encountered weapon. No new hide writes until the bag is positively verified.

## v0.3.3 entry/draw revision

- VISE's [getting-started guide](https://github.com/letilav0/VISE/blob/main/docs/getting-started.md) documents target `1.0.2.1` and the `plugins/` layout. The local runtime manifest previously supplied by the tester records VISE 1.0.0, ABI 1.1, target_build 1.0.2.1. The separately extracted SDK 1.0.1 headers declare ABI 1.10. These are distinct identifiers. CarryAll advertises ABI 1.1 and checks the size-tagged prefix, not a minimum VISE release version.
- Additional optional vehicle probe: `PED::IS_PED_GETTING_INTO_A_VEHICLE`, 0xA8DDB87144F9D4D4, two ped cells -> bool. [Community native signature](https://gta6.gg/natives/0xA8DDB87144F9D4D4/). Resolved by name; failure does not replace the existing two probes. A false entry predicate alone does not prove the player is on foot.
- At 50 ms while stowed with vehicle persistence on, reassert only an existing override during `ChildChanged`, verifying original item, unique attachment, hands clear, same ped/inventory and previously verified bag parent. Initial 750 ms gap; confirm entry according to the probes and extend it once by configured VehicleResumeTimeoutMs. Never acquire a new override in the absent-bag gap. An empty parent, failed read, different/ambiguous attachment or expiration removes the override. No permanent vehicle-entry immunity or native render hook.
- `SET_CURRENT_PED_WEAPON_BY_GUID` remains the proven eight-cell call; [signature reference](https://gta6.gg/natives/0xC2A86DC7ED046A01/). Its BOOL at native cell 3 is now 0 for RetrieveAnimation=1, 1 for instant. The exact flag semantics in the GUID variant are not confirmed by that reference; treat it as a test of normal engine selection, not as a proven unsling-animation API. The same GUID must appear in hand before confirmation.

## v0.3.3 ownership revision — observed tree

The user controlled Jason (inventory `C0000003`) for three snapshots, with one carried bag, the same bag handed off to Lucia, then one bag per character. The shared inventory root is hash `48C58E62`, slot `A1212100`; both observed depth-1 character branches use hash `4F31C2D3`. Jason's branch slot `D07C7F8D` changed from one to zero to one occupied bag; Lucia's slot `DEA71BFA` changed from zero to one to one. Earlier inventory `C0000002` carried-bag/drop/pickup snapshots also track the Lucia-side parent. This establishes the mapping used by the patch; later live tests confirmed it while controlling each character. The bag container is `ADD53A2D`, slot `5E21B84F`. Two observed bag hashes `0F8B3AA4` and `8C703474` share child slot `2A0DE6F6` in the final both-bags snapshot. The latter is accepted only in the verified carried-bag context, not merely wherever that hash appears. A handoff reissued the bag GUID. No per-session GUIDs are embedded.

Quick stow ascends the weapon's ancestry to the matched zero-parent root, reads its direct children, follows only the matching character branch and requires exactly one occupied, single-child bag container. `bag_status` checks the exact live container, owning branch, root, item hash, slot and GUID; this applies to manual stow, initial holster, draw and maintenance. A known wrong owner cancels stow immediately; unverifiable owner data cannot sustain an override, and normal bounded vehicle recovery can resume only with the original verified bag. Full diagnostic snapshots still traverse both branches, mark both recognized bag variants at the known slot, and prepare manual stow only for a verified owned bag. (v0.3.5 later added two carried bags; v0.3.7 removed the item hash check.)

## v0.3.4 diagnostic coverage

Existing ABI 1.1 prefix, native signatures and all write paths are unchanged.
The portable log mirrors CarryAll's host messages without native calls. The
bag report is produced from the same bounded read-only snapshot records; its
discovery signals are not gameplay eligibility. For hand-carried states with
no current weapon GUID, the snapshot may query the already observed attach
point 9 using GET_PED_WEAPON_GUID_AT_ATTACH_POINT and use that GUID as a
read-only root anchor. Manual fallback is deliberately disabled for scans
using this anchor. See BAG_INVESTIGATION.md for tests and hypotheses.

## v0.3.5 — verified placement, dynamic carried-bag search

Both protagonists use back slot 2A0DE6F6 and hand slot 42ED18B0 beneath
ADD53A2D:5E21B84F. Live sequential handoff snapshots confirm fill-back-first,
hand-first transfer and GUID regeneration. Slot assignments also swapped on
Lucia without changing GUIDs. Two trunk types observed: hash 37055C7C
(two-slot vehicle reported by user) and C6986959 (ten-slot vehicle), both at
23C538BE. Stored children used 334BDC73, 0082F6E2 and 4161789E; three independent
bags persisted in ten-slot vehicle. Slot 23C538BE is not globally exclusive;
storage hints do not grant eligibility. Capacity is not derived from a
verified offset. Bag hash 0F8B3AA4 appeared on two bags with different contents.
All observed trunk moves preserved individual GUIDs.

The bag selector enumerates at most two carried records after verifying
container, owner branch and root. Back slot needed a known bag hash until v0.3.7;
the secondary hand slot is not an eligibility source. Manual preparation binds the
verified back GUID. A confirmed back-to-hand slot move on foot cancels, as does a
different selected back GUID. Existing vehicle transient back-hash grace is
only for the original already-applied override. No new game native signatures
or inventory writes. See HANDOFF.md for complete current findings.

## Vehicle hand-slot carry (v0.3.6)

Confirmed live with v0.3.6 on both characters. With one bag, entry moves the
original bag GUID from the back slot (2A0DE6F6) to the hand slot (42ED18B0)
about 0.4 to 0.6 s after the first vehicle probe turns true. It returns to the
back slot 0.3 to 1.2 s later and stays there while driving. When one entry was
cancelled, the bag returned to the back slot about 3 s after it left, with the
probes already reporting on foot. With two bags, no slot change was logged:
the original stayed on the back and the second bag stayed in hand.

## Bag item hashes are types, not an allowlist (v0.3.7)

Observed back-slot item hashes so far: 0F8B3AA4, 8C703474 and 970D49AE. Assume
there are more. Eligibility uses owner branch, container ADD53A2D / 5E21B84F and
slot 2A0DE6F6; the known hashes remain only as diagnostic report signals. The
snapshot candidate column now means any record in the back slot.

## Parachute record (v0.4.0)

Five complete Jason snapshots on 2026-12-27, long gun carried and no duffel, in
the order no pack, no pack, visible, visible, hidden. Of 2179 records, one byte
changed: offset 0x28 of the record with hash 02874CE7, slot C4DE1C03, read
0, 0, 1, 1, 0. The gun stayed on point 9 with the pack visible.

- C4DE1C03 is `SLOTID_TOOL` (SDK header). 02874CE7 matches the JOAAT of
  `tool_parachute_backpack`; crowbar, slim jim and screwdriver names match other
  records in that slot. The names are hash matches, not read from the game.
- The record is a direct child of each character branch (4F31C2D3) and exists
  whether or not the pack is shown, so only the flag shows a visible pack.
- The item GUID stayed the same across those five snapshots. In an earlier
  session Lucia's GUID changed when the flag turned on.
- Vehicles: the flag stayed 1 while driving, went to 0 about 2 s before the exit
  completed, and was still 0 more than 40 s later. Hiding and showing the pack
  set it again with the same GUID.
- Opening the parachute removes the record (item read fails). A later pack has a
  new GUID.
- Ruled out live: GET_PED_WEAPON_GUID_AT_ATTACH_POINT finds the pack at none of
  points 0 to 20, and PED::GET_PED_PARACHUTE_STATE returns -1, shown or not.
- Community save notes name the prop `prop_am_player_parachute_ram_bag_01a`
  (https://github.com/NotHGM/save-garage/blob/main/docs/outfit-notes.md). Object
  models use 64-bit MurmurHash3 names, here C5A1B1AAD79B45B7. Confirmed live:
  attached while worn, also after a vehicle exit (flag=0 prop=2), and not found
  once the pack was hidden (flag=0 prop=0).
- Calls used, all read-only: ENTITY::GET_ENTITY_COORDS (h,b->v3),
  OBJECT::GET_CLOSEST_OBJECT_OF_TYPE (v3,f32,u64,u64,b->h),
  ENTITY::GET_ENTITY_MODEL (h->u64), ENTITY::IS_ENTITY_ATTACHED_TO_ENTITY
  (h,h->b); these signatures come from VISE's body_prop.luau.
- Confirmed live, not used by the mod: WEAPON::_GET_MAX_AMMO_IN_CLIP_BY_GUID
  0x8110F5FB7875F2D7 (i32 inventory id, buf GUID -> i32), signature from the
  local reference caller test_custom_weapon_mod.luau. It matched the on-screen full
  magazine for three holstered guns, including a pistol with 17 instead of 15.
  GET_MAX_AMMO_IN_CLIP (h,u32->i32) returned the same values.
- Attach points, confirmed live and in VISE's published table: 2 = primary pistol,
  3 = secondary pistol, 9 = back long gun, 10 = off-hand long gun. Valid: 0 to 17.
- Crouch height, confirmed live: ENTITY::GET_ENTITY_BONE_INDEX_BY_NAME
  (h,u32->i32) and ENTITY::GET_WORLD_POSITION_OF_ENTITY_BONE (h,i32->v3), both from
  VISE's body_rig.luau. PED::IS_PED_DUCKING is publicly reported to return 0.
- Do not call VISE::_POOL_SNAPSHOT or _POOL_SNAPSHOT_AT from CarryAll: a live
  stow crashed inside that VISE call. ENTITY::IS_ENTITY_VISIBLE is also not used,
  because no local script confirms its signature.
- Never call INVENTORY::_ADD_INVENTORY_ITEM_TO_PED (CB938A84ADA7AA53). Its community
  signature is wrong. It faulted live on 2026-12-28 and the game froze, although VISE
  caught the fault. See EMPTY_DUFFEL.md.
