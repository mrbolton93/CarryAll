# Roadmap

## Working now (v0.3.7)

- [x] One-button virtual stow and retrieve with the original weapon, ammo and
      attachments.
- [x] Keyboard and controller input modes, INI settings.
- [x] Any bag type worn on the back, with a second bag allowed in hand.
- [x] Separate bag ownership for Jason and Lucia.
- [x] Stow kept through vehicle entry, driving and exit.
- [x] Local rolling log, exact refusal reasons and on-demand snapshots.

## Next

- [x] Publish a release newer than v0.3.3 (v0.3.7).
- [ ] Confirm with the reporter of issue 1 that the new version works.
- [ ] Test on runners other than Larp More Better.

## Planned

- [x] v0.4.0: stow with a visible parachute pack worn, as a backpack option
      (player request). Detection should be read-only, with an INI switch.
      Working live, including through vehicles. Not released yet.
- [x] v0.4.0: sling the weapon visibly with the same button when no bag is worn
      (maintainer request). Working live, not released.
- [x] v0.4.0: dynamic drawing, which picks a carried weapon by stance and off hand
      (maintainer request). Working live, not released.
- [ ] v0.5.0: take an empty duffel from the trunk (player request). Needs
      separate approval, because it adds an item. Still to find: whether the
      game keeps an empty bag. Test on a backup save.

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
