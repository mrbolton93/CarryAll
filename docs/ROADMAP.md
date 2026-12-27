# Roadmap

1. [x] ASI foundation, ABI 1.1, repeatable x64 build.
2. [x] Native weapon/record inspection.
3. [x] Capacity experiment (native success, functional extra wheel slots unverified).
4. [x] Unequip experiment (failed, not a functional storage mechanism).
5. [x] Native bag identification — v0.2.5 scanner.
   - Keep same protagonist and weapon anchor.
   - Compare bag carried, dropped, picked up; then transfer and trunk transitions.
   - Verify suspected container by tracking GUID, children and contents.
6. [x] v0.2.6 reversible, bag-gated holstered weapon visibility trial.
   - Weapon visibility alert icon, draw and dropped-bag restoration verified on one longarm.
   - v0.3.0 one-key stow and shallow search: mock passed; user observed restoration on trunk stow and unintended restoration on exiting a vehicle with the bag worn.
   - v0.3.1 INI verified (user F12); vehicle transition failed because bag became unavailable before detection.
   - [x] v0.3.2 toggle, drawing/back retrieval, controller and vehicle recovery: user reports all tests passed.
   - [ ] v0.3.3 optional native sling/unsling animation, vehicle entry and owner-specific bag verification: mock passed; live testing pending.
   - [x] Discover per-character inventory branch slots through handoff and both-character snapshots; two observed bag variants.
7. [ ] Extend native duffel storage without deleting/recreating weapons, if native semantics permit; direct move requires VM-managed object.
   - Verify original item identity, ammo, ownership and successful round trip.
   - Separate storage from visual and police behavior; test in game.
8. [ ] Native gear-wheel bag integration.
9. [ ] Backpack: investigate parachute model and lower loot capacity.
10. [ ] Identify the distinct back/hand bag slots for characters carrying two bags; enforce exclusive wearable back slot while allowing a separate hand-carried bag.
11. [ ] Partner handoff and item access; persistence; polish.

Prefer existing bag interactions/animations. Do not modify the native gear wheel simply to increase active weapon slots. Avoid unverified memory offsets, native signatures or invasive hooks.
