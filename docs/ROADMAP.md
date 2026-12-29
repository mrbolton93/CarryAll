# Roadmap

## Working now (v0.5.0)

- [x] One-button virtual stow and retrieve with the original weapon, ammo and
      attachments.
- [x] Keyboard and controller input modes, INI settings.
- [x] Any bag type worn on the back, with a second bag allowed in hand.
- [x] Separate bag ownership for Jason and Lucia.
- [x] Stow kept through vehicle entry, driving and exit.
- [x] A visible parachute works as a backpack for stowing.
- [x] Sling the weapon visibly with the same button when no bag is worn.
- [x] Dynamic drawing: picks a carried weapon by stance and off hand.
- [x] An empty duffel in the trunk of the current car, with the setting
      `EmptyDuffel`. See EMPTY_DUFFEL.md.
- [x] Local rolling log, exact refusal reasons and on-demand snapshots.

## Next

- [x] Publish v0.4.0.
- [ ] Confirm with the reporter of issue 1 that the new version works.
- [ ] Test on runners other than Larp More Better.

## Planned

- [ ] v0.5.1: CarryAll also removes its own empty duffel, so it does not use up
      a place in the trunk. Needs a test of the game's remove call.
- [ ] An empty duffel with a full trunk (player request). The game itself lets a
      player wear a bag whatever the trunk space, so look there first instead of
      adding a trunk place.
- [ ] Other duffel colors. The empty one is always brown for now.
- [ ] Empty duffel at the top of the trunk menu. The menu seems sorted by value;
      no safe way to change that is known.
- [ ] A stowed gun takes space in the bag, and a stored bag keeps its gun.

## Ideas, in suggested order

- [ ] On-screen message when a stow is refused.
- [ ] Stow both long guns instead of one.
- [ ] Optional auto-stow when a long gun is put away with a bag worn. Off by
      default.

## Later, each needing separate approval

- [ ] Native duffel storage for longarms, if the game's own item moves allow it
      without deleting or recreating the weapon. Direct moves need an object
      managed by the script VM. Verify identity, ammo and a full round trip.
- [ ] Gear wheel integration for the bag.
- [ ] Custom backpack models, or bags with their own loot capacity.
- [ ] Prevent overlapping worn bags.
- [ ] Partner handoff and access to stored weapons.

## Tried and ruled out

- Raising the longarm carry limit: the native reported success, but the weapon
  wheel still had two longarm slots (v0.2.2).
- Unequipping by GUID: the weapon never left the character (v0.2.3).

Prefer existing bag interactions and animations. Avoid unverified memory
offsets, native signatures or invasive hooks. See CHANGELOG.md for history.
