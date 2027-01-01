# Empty duffel from the trunk (v0.5.1)

How the setting `EmptyDuffel` works, and what we know about bags. The code is
`src/trunk_duffel.h`. "Observed" means seen in the running game, "community" means
taken from another project, "offline" means only tested with pretend data.

## How it works

1. Find the player's current car. The game keeps a small "card" for each
   character's car, with the car's handle and the GUID of its inventory record.
2. Check that the player is on foot, near the car, and has no bag.
3. Find the trunk record under the car's record. Its item tells the size.
4. Stop if a duffel with nothing inside is there, or if no place is free.
5. Ask the game to add one duffel item in the first free place. `DuffelDesign` says which
   design: `Random` (equal chances), `RandomLessPink` (the weights in `src/duffel_designs.h`)
   or `Specific` (the one in `SpecificDuffel`).
6. Wait until its record shows up. "Accepted" alone only means queued.

When the player comes to the car with a bag (v0.5.1), the empty duffel is removed with
the game's own request to take one item away (`TAKE_AWAY`). Its
record is read again first: right type, nothing inside, in this trunk, no gun bound to
it. It is gone once its record can no longer be read. A bag that was taken out at the
trunk does not count as "coming with a bag", because the trunk menu may still be open.

When the player chooses another `Specific` design, the bag that CarryAll added last is changed the next
time they come to the car without a bag (only with `Always`): it is removed the same way, and
the new one is added. Any other empty duffel stays, whatever its design.

The game's own menu does the rest: it takes the bag out, shows it and stores it.

## Safety

- Internal game functions are called by address. They fit version 1.0.2.1 only. The
  version and the first 12 bytes of each function are checked before every request.
- Native builds of 1.0.2.1 can be larger in memory, because the launcher adds its own
  parts after the game's. Tequila's is `0x0B073000` instead of `0x0B06D000`, according to
  [gtavimap-native #52](https://github.com/sizzlins/gtavimap-native/pull/52). A larger
  size is accepted, a smaller one is not. Tested live on
  Tequila 0.8.3-rc2 (issue #13): added, taken out, one stow and one draw.
- One difference is allowed: the runner replaces the start of the lock function with
  a jump (`E9`). The game's own code uses the same function.
- An error, or three failures in a row, turns the feature off until a restart.
- After "error inside the game" in the log: do not save, and close the game.
- One failed removal stops removing until a restart.
- No other bag is removed, moved or emptied. The added bag is saved with the game.

## Items and places

Names use the 32-bit joaat hash of the lower-case name.

| Name | Hash | What it is |
|---|---|---|
| `slotid_bag_slot_0`, `_1` | `2A0DE6F6`, `42ED18B0` | Bag on the back, in the hand |
| `character_bag_container` | `ADD53A2D` | Holds a character's bags |
| `slotid_vehicle_storage` | `54952067` | Parent of all stored vehicles |
| `slotid_trunk` | `23C538BE` | A vehicle's trunk |
| `slotid_trunk_slot_0` to `_9` | see `TRUNK_PLACES` | Places in a trunk; 0 to 6 observed |
| `vehicle_trunk_storage_2`, `4`, `6`, `10` | see `TRUNK_SIZES` | Trunk sizes (community; 10 observed) |

Path of a trunk: root > `87C367A9:54952067` > group > vehicle > trunk > bags.

| Bag type | Color (observed) |
|---|---|
| `970D49AE` | Brown with black straps |
| `0F8B3AA4` | Blue with red straps |
| `8C703474` | Black |
| `1D37D4E9` | Pink |
| `352A05E1` | Gray |
| `48AF2CEB` | Green |
| `5E735873` | Blue and red |
| `7B719277` | Light gray |
| `8F43B903` | Burgundy |
| `AE2777E2` | Light green camo |
| `BD1414A3` | Red and green floral |
| `CAF9B06E` | Brown pattern |
| `DFFCDA74` | Pink and purple cheetah |
| `EAC6F008` | Red and black |
| `FAE51158` | Pink and red, "Eris" |

All 15 were taken out of a trunk in the game on 2026-12-29. The list of item types comes from
Kerosene (`tools/re/wardrobe_audit/flags.json`).

## What we observed

- An empty duffel added to the trunk is visible with its strap once the player takes
  it out with the menu. A long gun can be stowed against it, and loot goes into it.
- It can be stored and taken out again, still empty, with the same GUID.
- Adding a bag straight to the back does not work: the record is right, but the bag
  is invisible and the menu does not offer to store it.
- The game takes a bag away when all its loot is sold.
- Loading a save moved carried bags to the trunk. GUIDs stayed the same.
- The game fills free places itself and skipped place 10, so a ten-bag trunk most
  likely has no eleventh place. We never add one.
- The menu order looks like highest value first (not proven), so an empty bag is last.

- v0.5.0 live, 2026-12-28 (`Always`): it appears in trunks with six and ten places,
  exactly one at a time, also after storing the last one and after a save and load.

- **Dropping it empty (found 2026-12-28, also in v0.5.0):** the game leaves the record on
  the back or in the hand. The bag on the ground cannot be picked up. With both places
  taken like this, bags from the trunk are shown but their records stay in the trunk.
  A blue bag with loot did lose its record on a drop and got a new GUID on pickup.
- CarryAll removes such a leftover (`check_dropped`): exactly one carried bag, a duffel
  with nothing inside, whose object was attached to the player and then stays loose for
  three seconds. Limit: with two carried bags nothing is removed. Object model
  `CC8B2EC5037E818D`, MurmurHash3 of `prop_am_con_bag_player_duffle_01a` (Kerosene's object list), confirmed live.

- A carried empty duffel can also lose its object while the item stays listed as worn (live,
  2026-12-31, each time its contents were opened from the weapon wheel). It vanishes as soon as
  the button is pressed, also with guns in it, because those are not in the bag's record. One with
  loot inside stays. `lost()` treats it as a leftover after ten seconds on foot and three meters
  from that place. Live 2026-12-31: the gun came back, the item was removed and a new duffel
  appeared. When a save loads, the game itself moves a carried bag to the trunk.
  Not known: whether the game does the same without CarryAll.

- `INVENTORY::_REMOVE_INVENTORY_ITEM_BY_GUID` (`3785B81DE362C478`) refuses empty duffels at
  once, dropped or in the trunk (live, 2026-12-28). It sets the item's owner to 0, which
  the game never allows for some item types.
- New removal, from the game's own code for dropped items: `0114A4C0` (inventory, out id,
  GUID with swapped halves, count 1, reason `dropped`). It only queues a request, which
  fails later if the item type's flags (+18) have bit 0 or 3. So those are read first.
  Live, 2026-12-28: removed an empty duffel in the trunk and a dropped one, each within
  half a second. Both had flags 0.
- Build 6 looked the item up with `00C59A70`, which only returns one class of item; a
  duffel is not in it. The first native uses the same lookup, so that is probably why it
  refused. The plain lookup is `05416470` (list, GUID).

- After the item is gone, the dropped bag's object is deleted from the world
  (`clean_ground`): `SET_ENTITY_AS_MISSION_ENTITY`, then `DELETE_ENTITY` with a
  pointer to the handle, as the VISE SDK does. `_DELETE_ENTITY_DEFERRED` only works for
  background scripts (read in the game's code). Without the delete, its stash bag icon stays on
  the screen. Passed live 2026-12-29: bag and icon were gone one second after the item.

## Do not repeat

- `INVENTORY::_ADD_INVENTORY_ITEM_TO_PED` (`CB938A84ADA7AA53`) froze the game. The
  community signature is wrong.
- An extra place in a full trunk (six bags, place 7): accepted twice, but no bag appeared
  within ten seconds (2026-12-29). An empty duffel counts as one of the trunk's bags.
- `VISE::_GIVE_ITEM_TO_PED` is accepted for a bag, but gives nothing.

## Not tested yet

- The settings `Button` and `Off`, and trunks with two or four places.

## Sources

All MIT, used for adapted code, addresses and layouts:

- <https://github.com/Maxello1/kerosene-stash-bag>
- <https://github.com/ACDevkit/Kerosene> (`src/wallet.cpp`)
- <https://github.com/jnsdias/smart-trunk> (the car cards)
- <https://github.com/NaveeleaL/VItamins>

Facts only, no code: <https://github.com/NotHGM/save-garage> (trunk sizes) and
<https://github.com/letilav0/vise> (research notes and native names).
