# Roadmap

## Working now (v0.6.1)

- [x] One button really puts a long gun in the bag and takes the same one out again, with
      its ammo and attachments.
- [x] Keyboard and controller input modes, INI settings.
- [x] Any bag type worn on the back, with a second bag allowed in hand.
- [x] Separate bag ownership for Jason and Lucia.
- [x] Stow kept through vehicle entry, driving and exit.
- [x] A visible parachute works as a backpack for stowing.
- [x] Sling the weapon visibly with the same button when no bag is worn.
- [x] Dynamic drawing: picks a carried weapon by stance and off hand.
- [x] An empty duffel in the trunk of the current car, with the setting
      `EmptyDuffel`. See EMPTY_DUFFEL.md.
- [x] Settings page in VISE Menu. Tested live 2026-12-29.
- [x] Three long guns per duffel, one per parachute.
- [x] STOW in the weapon wheel, with keyboard, Xbox or PlayStation buttons.
- [x] A count in the weapon wheel of the guns in the bag.
- [x] English, Spanish and French.
- [x] A setting for the empty duffel's design.
- [x] DualSense and DualShock 4 read directly.
- [x] Local rolling log, exact refusal reasons and on-demand snapshots.

## Next

- [x] Publish v0.4.0.
- [ ] Confirm with the reporter of issue 1 that the new version works.
- [ ] Issue 20: find out from the reporter's log why one long gun was not stowed.
- [ ] Keep an empty duffel from vanishing when it is opened from the weapon wheel.
- [ ] DualSense over Bluetooth and DualShock 4: wait for a player's report (issue 12).
- [ ] Weapon wheel: confirm in the game that STOW follows a PlayStation controller and shows its buttons by itself.
- [ ] Test on runners other than Larp More Better.

## Planned

- [x] v0.5.1: CarryAll also removes its own empty duffel, in the trunk and after a drop.
      Tested live 2026-12-28.
- [ ] An empty duffel in a full trunk. One extra place was tried live 2026-12-29 in a six-bag
      trunk and removed again: the game accepts the request, but no bag appears.
- [x] v0.5.1: the empty duffel comes in all 15 designs at random. Seen live 2026-12-29.
- [ ] Empty duffel at the top of the trunk menu. The menu seems sorted by value;
      no safe way to change that is known.
- [ ] A stowed gun takes space in the bag, and a stored bag keeps its gun.
- [ ] The bag remembers its guns after a save is loaded.
- [ ] The trunk's weapon menu no longer lists a gun that is in the bag.

## Ideas, in suggested order

- [ ] On-screen message when a stow is refused.
- [ ] Optional auto-stow when a long gun is put away with a bag worn. Off by
      default.

## Later, each needing separate approval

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
