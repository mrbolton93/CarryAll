# Changelog

Newest first. "Pending" notes in older entries describe the state at that
version; later entries record the results.

## v0.6.1 — Spanish and French, and a bag count

- New first row **Language / Idioma / Langue** on the CarryAll page in VISE Menu, and `Language` in
  `[Gameplay]`: `Auto` (default), `English`, `Spanish` (issue 18) or `French`. `Auto` follows the language of
  the game, and is English if CarryAll does not have that language.
- The page is translated, and STOW in the weapon wheel says GUARDAR or RANGER. The page changes
  after you close the menu once.
- `CarryAll.ini` and the log stay in English. An INI without `Language` works as before.
- STOW no longer overlaps the game's own words when the game is in Spanish or French (issue 20).
  Its place now follows the language of the game.
- The weapon wheel shows how many guns are in the bag, such as BAG (2/3), beside STOW (issue 20). It
  also shows with empty hands, so you can check that a gun is stored. With BAG (3/3) the bag is
  full and STOW is gone. It belongs to `WheelStow`.
- With a controller, STOW no longer shows on the wheel's items page.
- Fixed: no new duffel after yours vanished. Opening a duffel without loot from the weapon wheel makes
  it vanish, also with guns in it, and it still does. But the game kept counting it as worn, so the
  trunk never got a new one. Now, after ten seconds and a few steps, up to two guns come back to you
  and the trunk gets a new duffel. A third gun is in the trunk.
- New setting **Empty duffel design** (`DuffelDesign`): any design, mostly plain ones, or always the one
  in `SpecificDuffel`. The default is any design, as before.

Tested live 2026-12-31 with a controller on Larp More Better: the page and STOW in all three languages, STOW's
place with the game in each of them, the bag count, a random and a chosen design, and the vanished duffel with
one and with three guns. A duffel with loot did not vanish when it was opened. Not confirmed: mostly plain
designs, keyboard and mouse, and whether the game also lets an empty duffel vanish without CarryAll.

## v0.6.0 — guns really in the bag, three per duffel and PlayStation buttons

Guns really in the bag:

- A long gun you own now leaves your body when you stow it, instead of only being hidden. Your
  hands, your walk and the weapon wheel are as if it isn't there, so its slot is free for another gun.
- The same gun comes back, with its attachments and ammo.
- A long gun you found but don't own yet is still only hidden.
- CarryAll forgets what is in the bag when a save is loaded, the character changes or the game
  closes. The guns stay yours and are in the trunk of your car.

More guns per bag:

- A duffel holds three long guns, a parachute one. `LongGunsPerBag` accepts
  1, 2 or 3 and sets the number for a duffel; the default is 3.
- When the bag is full, nothing moves and STOW does not show.
- With two long guns on your body, nothing comes out, because the game lets you carry no more.

PlayStation buttons on STOW (issue 17):

- STOW in the weapon wheel can show PlayStation buttons: the four shapes, L1, R1, L2, R2, Create and Options.
- New setting `ButtonStyle` in `[Controller]`, and **STOW button style** in the settings menu:
  `Auto` (default), `Xbox` or `PlayStation`.
- `Auto` shows PlayStation buttons while a DualSense or DualShock 4 is connected, also when Steam
  Input shows it to the game as an Xbox controller, unless that tool hides the real one.
- When the wheel is opened with the keyboard, STOW still shows your key.

Changed:

- With a long gun in your hands, the button always puts it in the bag. It takes a gun out only
  with empty hands.
- Your own `CarryAll.ini` keeps its `LongGunsPerBag`. If it says 2, a duffel holds two until you set 3.

Known limits:

- The trunk's weapon menu still lists a gun that is in the bag. It is the same gun, not a copy.
- A dropped duffel with three guns returns two. The third is in the trunk.

Technical:

- The gun's inventory record is never created, deleted or edited. It stays in the character's
  weapon locker and only leaves the attach points. See `src/bag_store.h`.
- Every move compares the gun's model, attachments and clip before and after, and logs the result.

Tested live: storing and drawing guns, the bag limits, loading a save with a gun in the bag, and the
STOW button styles, on Larp More Better with a controller, game version 1.0.2.1.
Not tested: this version with the keyboard, including the key on STOW; `Auto` with a real DualSense or
DualShock 4; dropping a duffel with three guns; changing character with guns in the bag; other runners.

## v0.5.3 — two long guns, weapon wheel, settings menu and PlayStation controllers

Two long guns (player request):

- One bag hides both long guns. Hold the second one and press the button again. With empty
  hands, the button takes them out again, last one first.

Stow from the weapon wheel (player request):

- STOW appears beside the game's own DROP while a long gun is highlighted.
  Press it and close the wheel on that gun. Pressing again cancels.
- STOW uses your CarryAll button: D-pad Down on a controller, 2 on the keyboard.
- It stays out of the trunk's weapon menu, which has a Stow Longarms button of its own.
- It follows the highlighted gun with a controller, and with the mouse or a PlayStation
  controller through the game's own stick controls. Either long gun can be in either slot.
- Until you have chosen a long gun in the wheel once, CarryAll does not know which one is in
  which slot. So after loading or a trunk visit, there can be a wide gap between STOW and DROP,
  or STOW on a slot whose gun is already stowed. Choosing one long gun fixes both.

Both are on, also after an update, because an older `CarryAll.ini` doesn't have them yet. Turn
them off with `LongGunsPerBag=1` and `WheelStow=0`, or in the settings menu.

New keyboard default:

- Hold right mouse and press 2, instead of F12. It matches LT + D-pad Down: 2 is the runner's
  own key for D-pad Down in its Modern PC layout. In the classic and Vodka presets, 2 can also
  pick a melee weapon; choose another key in the settings menu there.
- Your own `CarryAll.ini` keeps its old key. To change it, choose Reset to default in the
  settings menu, or set `InputMode=0`, `Button=RightMouse` and `SecondButton=2`.

Settings menu:

- All gameplay, keyboard and controller settings are now in VISE Menu, under
  Extensions & Custom Menus > CarryAll. No text editor needed.
- Changes work at once and are saved in `CarryAll.ini` a second later. Only the changed
  values are replaced; comments, order and other lines stay.
- Two equal buttons, or a key that another CarryAll shortcut uses, are not accepted. The top
  row says why, and the old button keeps working.
- Changed behavior: the CarryAll button does nothing while a VISE menu is open, and must
  be released once after it closes. Emergency restore still works.
- The INI still works alone. Only there: the `[Diagnostics]` shortcuts, F13 to F24 and new
  key combinations.

PlayStation controllers (issue 12):

- DualSense, DualSense Edge and DualShock 4 work without Steam Input or other tools, over USB
  and Bluetooth. The default is L2 + D-pad Down. The INI keeps its Xbox names: LT = L2,
  A = Cross and so on; the list is in the file.
- Only used while no Xbox-type controller is found, so nothing changes for those.

Fixes:

- Pressing the button again while the gun is being put away no longer cancels the stow.
  Ctrl+Shift+P still stops it.
- The empty duffel no longer turns itself off on native builds of game version 1.0.2.1 that are
  larger in memory, such as Tequila's (issue 13). The version and the code of every function it
  calls are still checked.

Tested live: two guns, wheel stowing and the settings menu on Larp More Better with an Xbox-type
controller and with keyboard and mouse; the native build fix on Tequila 0.8.3-rc2; a DualSense
over USB on Vodka 0.9, by the reporter of issue 12. Not confirmed: Bluetooth, DualShock 4, STOW
in the wheel with a PlayStation controller, and STOW on a screen wider than 16:9.

## v0.5.1 — the empty duffel makes room

- When you come to your car with a bag, CarryAll takes its empty duffel back out of
  the trunk, so your bag gets that place. Store your bag, and a new empty one appears.
- The empty duffel comes in all 15 designs of the game, picked at random each time.
- It only removes a duffel with nothing inside. A bag you
  take out while standing at the car changes nothing until you walk away and return.
- Fix for a v0.5.0 bug: after dropping an empty duffel, the game kept counting it as
  carried, so it could not be picked up and no other bag could be taken. CarryAll
  now removes that leftover after three seconds. The one on the ground
  disappears too, together with its icon.
- Works with `Always` and `Button`. Live test on Larp More Better: making room, a dropped
  empty duffel with its icon and all 15 designs passed, also with VISE 1.2.1.
- A full trunk still gets none. One extra place was tried; the game accepts the request
  but no bag appears.
- New `media` folder for release screenshots. Third-party notices are more exact.

## v0.5.0 — an empty duffel from the trunk

- New setting `EmptyDuffel`: `Always` (default) keeps one empty duffel in the
  trunk of your current car, `Button` adds one with the stow button behind the
  car, `Off` never adds one. Take it out with the game's own trunk menu. It is a
  real bag: it hides a long gun, takes loot and can be stored again.
- `Always` also applies after an update with an older INI that has no such line.
  Add `EmptyDuffel=Off` under `[Gameplay]` if you do not want an added bag.
- Never a second empty one, never past the trunk's normal size, and never while
  you wear a bag. CarryAll adds the bag but does not remove it yet.
- Works only with game version 1.0.2.1. With any other version this one feature
  turns itself off and the log says why.
- Live test on Larp More Better: `Always` with a six-place and a ten-place trunk,
  taking the bag out, stowing and drawing, loot, storing it, and saving and
  loading all passed. `Button`, `Off` and a full trunk are only tested offline.
- Inventory snapshots no longer need a gun in the hands or on the back, and also
  work while a gun is stowed. Player request. Tested live.

## v0.4.0 — parachute as a backpack, sling and dynamic drawing

- A visible parachute now allows stowing, using the same button as a duffel. A
  duffel on the back is used first if both are worn. Player request.
- Live snapshots (no pack, visible, hidden) changed one byte: the equipped flag
  of `tool_parachute_backpack`. Detection is read-only and uses that flag,
  because the item record exists even when the pack is not shown.
- Hiding or removing the parachute makes a stowed weapon visible again.
- New `ParachuteAsBackpack` setting, on by default. Existing INIs without it
  use the default. Snapshot bag reports mark the parachute.
- First live test on Larp More Better: stow, retrieve, hidden refusal, hiding
  while stowed, duffel plus parachute, duffel only and the second character
  passed. Opening the parachute uses it up, so the weapon becomes visible and
  stowing is refused until another pack is worn.
- Failed: after leaving a vehicle the weapon was visible and stowing was refused
  until the parachute was hidden and shown again. The game clears the equipped
  flag about 2 s before the exit completes and leaves it off.
- First fix failed live: the game reports no weapon attach point and no parachute
  state for the pack, even while it is shown. Both checks were removed.
- Second fix: when the flag is off, accept the parachute's
  own prop if that exact model is attached to the character. The
  stow is also kept through a confirmed vehicle ride and the bounded exit wait.
  The log records the flag and prop state for each stow request and change.
- Removed a debug listing of nearby objects: calling VISE's object list from the
  plugin crashed the game on the first stow, before the prop check could run.
- Live-tested on Larp More Better: the weapon stayed stowed through a vehicle ride
  and could be stowed again afterwards with the flag still off (flag=0 prop=2). A
  hidden parachute was refused (flag=0 prop=0). No crash in that session.
  Hiding the pack while stowed and the second character passed on the same build.
- With no duffel or parachute, the stow button now slings the held weapon on the
  back, visible, and the next press draws the same weapon. Maintainer request.
  New `SlingWithoutBag` setting, on by default. Live-tested on Larp More Better.
  It uses the existing holster and draw calls and never changes visibility. A bag
  that is only in hand, unreadable or ambiguous is still refused. On foot only.
- Dynamic drawing: with empty hands, the button draws a carried weapon. An off-hand
  long gun is always first. Standing: back long gun, then pistol. Crouched or with a
  duffel in the off hand: pistol, then back long gun. Maintainer request. New
  `DynamicDrawing` setting, on by default; 0 turns it off.
- Crouching is read from the height of the head above the feet, because no working
  crouch flag is known for this build. Measured crouched and standing: Jason 0.92 to
  0.95 m and 1.58 to 1.59 m, Lucia 0.79 to 0.85 m and 1.38 m. The limit is 1.15 m.
- Live-tested on Larp More Better: standing, crouched, duffel in the off hand, and an
  off-hand long gun while crouched all drew the intended weapon.
  Standing and crouched draws as Lucia passed with a 1.25 m limit, which her standing height
  exceeded by only 0.13 m, so the limit went back to 1.15 m.
- Choosing by ammo percentage was measured but not used: loaded rounds and
  magazine size read correctly for holstered weapons and matched the screen.
- `build.ps1 -Install` copies the built ASI into the runner. A copy hot-loaded by
  VISE makes the back weapon visible once, because a reload forgets a stow.

## v0.3.7 — accept any bag worn on the back

- v0.3.6 live test: two bags from new sources were refused. Both had item hash
  970D49AE in the correct owner, container and back slot; only the two-hash
  allowlist rejected them.
- Removed the item hash allowlist from stow eligibility. The controlled owner,
  bag container and back slot must still be verified. Hand-only, partner,
  trunk, duplicate and incomplete records are still refused.
- This is the likely cause of the first public report: in v0.3.3 an unlisted
  bag produced the same refusal message. Not confirmed by the reporter.
- Mock regression failed before the change and passes after it. Built on
  Windows and live-tested on Larp More Better: stow, retrieve, drive and drop
  with the new bag type, an original bag type, partner-only refusal, and a
  stow with the new type as each character.

## v0.3.6 — vehicle entry fix

- v0.3.5 live tests on Larp More Better passed for no bag, one back bag, two
  bags, dropping the hand bag, dropping the back bag and partner-only bags.
  Hand-only refusal could not be tested reliably: the character moves the bag
  to the back within seconds.
- Fixed a v0.3.5 regression: the weapon reappeared on entering a vehicle and
  stayed visible after exit. Live logs show the worn bag leaving the back slot
  for the hand slot about 0.5 s after the entering predicate. v0.3.5 treated
  that as removing the bag and cleared the stow.
- During a confirmed vehicle transition, keep the stow while the same original
  bag GUID is in the hand slot and no bag is in the back slot. After exit, wait
  up to VehicleResumeTimeoutMs for it to return to the back. On foot, moving
  the bag to the hand still ends the stow.
- The Bag state log line now includes the hand bag GUID.
- Mock regression reproduced the failure before the fix and passes after it.
- Built on Windows and live-tested on Larp More Better as both characters: one
  bag and two bags through entry, driving and exit, retrieval with the same
  ammo and attachments (including a suppressor), and dropping the bag on foot.

## v0.3.5 — back/hand detection revision

- Select one verified back-slot (2A0DE6F6) bag under controlled owner; allow
  separate hand slot (42ED18B0), independently of enumeration order. Known
  back-bag hash allowlist retained. Duplicate GUID/slot, inconsistent parent,
  unexpected placement and >2 records fail closed.
- Revalidate the original back bag in quick, manual, draw and ongoing stow.
  A confirmed move to hand or a different back GUID cancels; secondary bag
  changes alone do not. Existing bounded vehicle recovery/controls retained.
- Bag report adds known hand-slot, observed storage container/descendant and
  placement hints; reports remain read-only and eligibility is separate.
- Added regression coverage and complete maintainer/Claude Code handoff.
- Strict C++20 synthetic tests passed. Later built and live-tested; see v0.3.6
  for the results and the vehicle regression found.

## v0.3.4 — diagnostic build

- Added timestamped CarryAll.log beside the ASI/INI, rotating at 512 KiB with
  two backups. Host logging remains active; failure to write the local log
  does not stop gameplay.
- Report exact stow refusal checks and observed container/child records.
  The v0.3.3 single-owned-bag eligibility rules remain unchanged.
- Portable, on-demand snapshots now save beside the plugin in
  CarryAll-snapshots; added bag-specific research CSV with structural ancestry,
  broad discovery signals and branch hints. Snapshot traversal still has its
  existing record/probe limits. Incomplete ancestry is marked limited.
- Read-only snapshot fallback uses already observed weapon back point 9 when
  the current weapon GUID is unavailable; no manual stow preparation in that case.
- Added Compare-Bags.ps1 for hash/slot ancestry counts and raw-byte changes
  on surviving bag-related records and ancestors. Compare-Snapshots excludes
  research companion CSVs and accepts -Folder.
- Strict C++20 mock regression suite passed. Later built on Windows and used for
  the live hand/back/trunk investigation behind v0.3.5.

## v0.3.3 — ownership pre-release revision

- Fixed the shared-inventory selection bug: player with partner-only bag could stow, while one bag each incorrectly blocked stow. The quick search now walks only the controlled character's verified branch. All paths (including cached manual stow and ongoing visibility management) verify owner ancestry before accepting a bag.
- Jason inventory C0000003 corresponds to depth-1 slot D07C7F8D in the three live snapshots; Lucia inventory C0000002 corresponds to DEA71BFA based on prior carried-bag snapshots and the handoff. Test both characters in game. Unknown inventory/branch and ambiguous multiple bags in own container fail closed. No hardcoded per-instance GUIDs.
- Recognize observed bag hashes 0F8B3AA4 and 8C703474 only under the verified bag slot/container/owner path. Hand/back selection for two bags on one character remains unresolved.
- Prevent MSVC windows.h max macro collision using `(std::max)(...)`. New initialization log identifies ownership revision.
- Mock tests pass for both owners, both bag variants, no bags, partner-only, one each, handoff, unknown/ambiguous owners, manual/snapshot paths, and previous input/animation/vehicle tests. Live and Windows compilation still pending.

## v0.3.3 — entry/draw pre-release revision

- Live v0.3.3 report: the weapon stays hidden on vehicle exit, but remains visible during entry.
- Poll stow at 50 ms when vehicle persistence is enabled and add an optional dedicated getting-into-vehicle predicate. Reapply only the original already-hidden weapon during the short verified child-change gap; extend that gap once on confirmed entry, bounded by VehicleResumeTimeoutMs. Empty parent, missing/ambiguous attachment, replacement or timeout release the override.
- RetrieveAnimation (1 animated request, 0 instant) is independent of StowAnimation; Back mode is unchanged. Restore visibility first, select by original GUID with non-forced flag in animated mode, and verify the original weapon reaches a hand. No automatic forced retry on animation failure.
- Player-first README with prebuilt installation and separate developer requirements. VISE target profile 1.0.2.1 verified in upstream docs and the local manifest; runtime 1.0.0 observed, SDK 1.0.1 distinct.
- Synthetic regression tests passed; live entry/unsling tests and Windows build remain pending. Same version number retained for this pre-release revision.

## v0.3.3 — approved animation and vehicle flicker refinement

- v0.3.2 live tests passed: original GUID draw, Back mode, controller toggle and vehicle persistence. Bag child record changed on entry; same bag GUID returned on exit. Trunk/drop emptied the parent.
- Default controller toggle is LT + DPadDown (avoids the observed LB wheel conflict on the user's controller).
- StowAnimation 1 requests the existing native holster transition without the force-in-hand flag, waits for point 9 and at least 250 ms of stable attachment; 0 preserves instant v0.3.2 behavior. Actual sling animation must be verified in-game.
- Preserve an existing original-weapon override through a child-record change for up to 750 ms, never acquire a new override without a verified bag, restore on empty parent or uncertain original attachment. While suspended check every 50 ms and avoid the unnecessary restore/re-hide pair on exit.
- Mock regression tests passed. Added a separate clean GitHub source package, portable build instructions, default INI, docs, .gitignore and synthetic tests; no game/SDK/private data or compiled binaries.

## v0.3.2 — approved toggle, controller, vehicle recovery

- Keyboard and controller independent modes: 0 combination, 1 hold, 2 double tap, 3 single press. Default F12 and LB + DPadDown; configurable INI with comments, legacy v0.3.1 compatibility.
- A single deliberate toggle stows/retrieves. RetrieveMode 0 requests draw of the original GUID and verifies it reaches a hand; mode 1 restores back visibility only. Normal wheel draw and emergency restore remain available.
- Existing stow and diagnostic inventory traversal preserved. No new inventory/bag subsystem, UI, or unrelated changes.
- v0.3.1 logs showed immediate cancellation on missing bag before vehicle recognition. Restore visibility immediately but preserve intent for a bounded grace period; add independent vehicle handle detection and transition-only bag/vehicle logs. Verify identical bag and weapon on resume, cancel on an actual replacement or timeout.
- Mock host: all four input gestures, XInput callback dispatch/reconnection, INI validation/legacy config, draw/back modes, early bag loss before vehicle detection, resume, drop/timeout and restore retry passed. Real Windows/VISE and GameSir input still need testing.

## v0.3.1 — vehicle resume and INI

- User confirmed trunk storage restores visibility, but entering/exiting a vehicle with the duffel worn caused the slung weapon to reappear.
- Separate stow intent from the live visibility override. Suspend on a confirmed vehicle transition; reapply only to the same verified bag and original unique point-9 weapon after exit.
- Clear intent on drawing, bag replacement, player change, or inability to verify the original bag/weapon within the exit timeout. Explicit restore retries without re-hiding.
- Add CarryAll.ini next to the loaded ASI; auto-create if absent. Support six configurable shortcuts, a vehicle resume toggle, and bounded check/holster/resume timings. Existing INI is preserved.
- Mock C++20 tests passed; actual VISE native behavior and Windows build require a live test.

## v0.3.0 — one-key visual stow

- Ctrl+Shift+O now starts shallow bag discovery and an automatic holster request, then checks the exact original GUID on verified point 9 before concealment.
- Preserve the full CSV scanner and move the proven manual hide shortcut to Ctrl+Shift+J. Ctrl+Shift+P cancels or restores.
- Refuse missing or ambiguous bags; restore on bag, weapon or character change.
- No inventory movement, capacity changes, save modification or police AI changes.
- Synthetic C++20 host tests passed; live automatic holstering and shallow search still need testing on Windows.

## v0.2.6 — experimental visual stow (game-tested)

- User confirmed weapon and alert icon disappear; original ammo/attachments preserved; wheel draw works; dropping the bag restores visibility. Point 9 verified for this weapon. Police reaction is situational.
- Actual bag hash 0F8B3AA4 confirmed from v0.2.5 complete snapshots; default comparison candidate updated.
- Gate visibility on one native bag, verified original weapon GUID, and unique matching body point.
- Request restore on bag/character/weapon changes; manual restore shortcut. No inventory or police mutation.
- Omit obsolete NoTypeInformation Export-Csv switch.
- Mock validation passed; Windows build and playtest pending.

## v0.2.5 — diagnostic source update, pending real build and playtest
- Complete replacement source; removed obsolete experimental inventory mutations.
- Breadth-first, GUID-deduplicated traversal with a per-tick child-read budget.
- External CSV/raw record export and coverage summaries.
- Comparison utility and automatically displayed suspected container subtree.
- Cancellation retains partial file; no game deployment automation.
- Documentation consolidated; prior files backed up by updater.
- Synthetic host test passed; actual game not yet tested.

## v0.2.4
- Read-only depth-first inventory scanner verified in gameplay.
- Both comparisons hit 500-record cutoff, so added/removed observations were incomplete.
- DF585731, slot E99F1E83, three children, candidate only.
- Duplicate source insertion caused build error and was corrected; avoid textual append patches.

## v0.2.3
- Attempted GUID-based unequip/re-equip using clothing-native signature.
- Item lookup matched weapon hash and GUID.
- Unequip returned zero; weapon stayed visible and on wheel.
- Re-equip result nonzero did not prove restoration because weapon was never removed.
- Failure left prototype storage occupied; removed obsolete implementation in v0.2.5.

## v0.2.2
- Set/reset longarm capacity native returned success.
- Wheel still had only two longarm slots; ability to carry a third not proven.
- F10 graphics and F11 achievements conflict; bindings removed.

## v0.2.1
- In-game weapon, 128-bit ped handle, inventory, GUID and ammo inspection successful.

## v0.2.0
- Native ASI foundation, tested offline and in-game.
- Renamed Carryall to CarryAll; revalidation of naming-only change skipped.

## v0.1.0
- Luau proof of concept loaded; ASI became the development path.
