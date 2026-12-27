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

<!-- CarryAll v0.3.4 -->
## v0.3.4 investigation milestone

- [x] Local rolling log, granular refusal diagnostics, portable snapshots,
      broad bag discovery and separate comparison tools (mock tested).
- [ ] Reproduce reported LMB 0.9.1 refusal with v0.3.4.
- [ ] Observe one worn bag, one held bag, two bags, handoff and trunk
      accumulation/retrieval across both controlled characters and loot types.
- [ ] Determine physical placement and ownership from verified game data;
      distinguish bag class or content-dependent hash from instance GUID.
- [ ] Design and approve dynamic bag detection based on live results, then
      validate no-bag, partner, trunk, multiple bags and vehicle transitions.

<!-- CarryAll v0.3.5 -->
## v0.3.5 milestone

- [x] Observe back/hand slots on both characters, LIFO handoff, slot swaps,
      trunk moves with preserved GUIDs, three independent bags in storage.
- [x] Dynamic back-slot selection with two carried records, identity-bound
      stow/manual preparation, conservative validation and discovery report.
- [x] Mock regressions and handoff documentation.
- [ ] Real Windows build and user tests across both characters, two carried
      bags, transfer/removal, swaps, trunk-only and vehicle transitions.
- [ ] Re-test original public LMB report; publish only with owner approval.
- [ ] Separately approve future native storage, backpack, loot capacity,
      wearable exclusivity and partner access features.

<!-- CarryAll v0.3.6 -->
## v0.3.6 milestone

- [x] v0.3.5 live tests: no bag, one and two bags, drop hand/back, partner-only.
- [x] Vehicle entry regression identified from live logs; mock regression added.
- [x] Live test: enter, drive and exit with one bag and with two bags, then
      retrieve and confirm the same ammo and attachments.
