# Empty duffel from the trunk (v0.5.0)

How the setting `EmptyDuffel` works, and what we know about bags. The code is
`src/trunk_duffel.h`. "Observed" means seen in the running game, "community" means
taken from another project, "offline" means only tested with pretend data.

## How it works

1. Find the player's current car. The game keeps a small "card" for each
   character's car, with the car's handle and the GUID of its inventory record.
2. Check that the player is on foot, near the car, and has no bag.
3. Find the trunk record under the car's record. Its item tells the size.
4. Stop if a duffel with nothing inside is there, or if no place is free.
5. Ask the game to add one duffel item (`970D49AE`) in the first free place.
6. Wait until its record shows up. "Accepted" alone only means queued.

The game's own menu does the rest: it takes the bag out, shows it and stores it.

## Safety

- Internal game functions are called by address. They fit version 1.0.2.1 only. The
  version and the first 12 bytes of each function are checked before every request.
- One difference is allowed: the runner replaces the start of the lock function with
  a jump (`E9`). The game's own code uses the same function.
- An error, or three failures in a row, turns the feature off until a restart.
- After "error inside the game" in the log: do not save, and close the game.
- Nothing is removed, moved or emptied. The added bag is saved with the game.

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

## Do not repeat

- `INVENTORY::_ADD_INVENTORY_ITEM_TO_PED` (`CB938A84ADA7AA53`) froze the game. The
  community signature is wrong.
- `VISE::_GIVE_ITEM_TO_PED` is accepted for a bag, but gives nothing.

## Not tested yet

- The settings `Button` and `Off`, a full trunk, and trunks with two or four places.
- For v0.5.1: `INVENTORY::_REMOVE_INVENTORY_ITEM_BY_GUID` (`3785B81DE362C478`:
  inventory, GUID). Read from the game's code, never called by us.

## Sources

All MIT, used for addresses, layouts and call order:

- <https://github.com/Maxello1/kerosene-stash-bag>
- <https://github.com/ACDevkit/Kerosene> (`src/wallet.cpp`)
- <https://github.com/jnsdias/smart-trunk> (the car cards)
- <https://github.com/NaveeleaL/VItamins>

Facts only, no code: <https://github.com/NotHGM/save-garage> (trunk sizes) and
<https://github.com/letilav0/vise> (research notes and native names).
