# CarryAll — complete project handoff
**Prepared 2026-12-30 | source milestone v0.5.3 | live tests passed, limits in the changelog**

Start with the root CLAUDE.md (persistent project rules). This is the
maintainer's handoff for Claude Code, not a request to start a redesign. The
local source, logs, and fresh observations take precedence when older notes
describe pending tests that were later passed. Do not infer permission from
access to a directory. Published versions are on the
[Releases page](https://github.com/mrbolton93/CarryAll/releases).

## 1. Project purpose and maintainer preferences

CarryAll is an original C++ ASI mod for the maintainer's GTA VI PC workflow
through America's Launcher / Larp More Better. The goal is a useful, believable
native bag/gear experience, not a cheat menu or a recreation of protected game
assets. The maintainer is a computer science student, new to game modding.
Prioritize a small working implementation; polish later. Ask approval before
large changes or feature expansion. Keep gameplay and developer docs distinct,
keep commands short and numbered, tell the maintainer before using anything from another
project (code, addresses, layouts, tools; asked 2026-12-29), and do not request enormous logs if a small
filtered excerpt will do.

Original roadmap:
1. Extend the base game's duffel/stash bags to support longarm storage.
2. Add smaller backpacks (parachute gear slot/model is only a hypothesis).
3. Make backpacks function as firearm storage and lower-capacity loot bags.
4. Prevent overlapping worn bag models; allow separate hand bag when supported.
5. Allow backpack handoff and partner weapon access.
6. Polish and integrate naturally with the gear wheel (Q on keyboard switches
   weapon wheel to gear, with bag slot at bottom and parachute bottom left).

**Current working implementation is virtual visibility stow**, not true
inventory transfer. It uses the original weapon GUID, requests the normal
holster animation, waits for the proven back attachment, and requests
visibility off. Retrieval restores visibility and optionally invokes a native
draw request on the same GUID. The user saw the weapon visibility alert icon
disappear; police response is situational, not independently modified. The
weapon stays in its original inventory and is accessible from the wheel.
Native storage, actual backpack assets, independent loot capacity, and partner
weapon access are NOT implemented.

## 2. Workspace layout and ownership

| Path | Use |
|---|---|
| C:\Games\Mods\CarryAll | Primary development workspace, SDK/reference, source, builds, releases, test snapshots/updates/backups. |
| C:\Games\Mods\CarryAll-repo | Separate source-only Git working copy, public-facing README/branding/license. |
| https://github.com/mrbolton93/CarryAll | Public GitHub repo, MIT license selected by maintainer. Remote state not verified for this handoff; inspect before syncing. |
| %LOCALAPPDATA%\larp-more-better | Runtime (expands to the user's Windows LocalAppData path); read only. |
| C:\Games\Launchers\Americas Launcher | Read-only launcher reference. |
| C:\Games\Grand Theft Auto VI | Read-only game assets/executable reference, specifically game_scarlett_master.exe. |

Only the two mod roots are writable by default. All other locations and
third-party SDK/reference dependencies are read only, even when the agent can
see their contents. The user intentionally deploys manually by copying a
versioned ASI, and keeps previous builds; do not install into runtime or patch
game/launcher files without explicit approval. Do not change ACLs or global
settings. Keep private diagnostics and personal paths out of new public posts.

Project files (versions can differ between local dev and repository):
- src/CarryAll.cpp — single C++20 translation unit with VISE C ABI entry,
  input, stow/retrieve state machine, logging, diagnostics.
- CMakeLists.txt, build.ps1 — Windows x64 Release build, versioned release.
- CarryAll.ini — default template; installed INI may be customized, preserve it.
- tests/mock/{test.cpp,windows.h,Xinput.h,vise.h}, tests/run-mock.sh — synthetic
  regression tests only (no actual game SDK).
- tools/Compare-Snapshots.ps1 — structural diff by GUID; compatible with
  historical full CSVs; -Folder or explicit absolute filenames.
- tools/Compare-Bags.ps1 — ancestry-path counts and byte offsets of surviving
  bag-related records and ancestors; requires v0.3.4+ companion reports.
- docs/{API_REFERENCE,DEVELOPMENT,CHANGELOG,ROADMAP,BAG_INVESTIGATION,HANDOFF}.md
  — earlier dev tree may keep some docs at root. Update relevant notes, not
  duplicate history or overwrite customized README.
- CLAUDE.md and AGENTS.md — persistent agent/project rules.
- README.md, CarryAll.jpg (or updated branding/assets), LICENSE — preserve
  user's customized repo content. MIT applies to user's mod code, not
  third-party SDK, game or launcher files.

## 3. Build, test, deploy, version

Observed setup: Windows x64; Visual Studio 2026 Community at
C:\Program Files\Microsoft Visual Studio\18\Community, MSVC 19.52 and
CMake 4.3.1-msvc1. Git and VS Code installed. Developer PowerShell can be
initialized if needed:

```powershell
Set-Location C:\Games\Mods\CarryAll
$vs = 'C:\Program Files\Microsoft Visual Studio\18\Community'
& "$vs\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
.\build.ps1
```

SDK archive used: VISE Developer SDK release v1.0.1, extracted under
`sdk\VISE-Offline-Luau-0.1.0-windows-x64` (directory name is not SDK release
version). Developer SDK header defines ABI 1.10; previous runtime bundle
manifest recorded VISE 1.0.0, target_build 1.0.2.1, ABI 1.1 and ViceHook
ABI 0.30.0; v0.3.4 latest observed actual host log is ABI **1.10**. These
identifiers are different. Do not claim the game itself is officially a
particular retail PC build based on the manifest. Check current manifest,
logs and SDK. Plugin advertises ABI 1.1 and explicitly checks the supported
prefix through resolve_native_name; no newer slots needed.

Build script uses CMake with Visual Studio x64, source project version and
C++20; CMake can locate SDK via -DCARRYALL_SDK_DIR. Output is
`build\Release\CarryAll.asi`, copied to
`releases\v<version>\CarryAll.asi`. Release includes default/config copy if not
already present. Do not overwrite active player config. Keep old releases.
Build.ps1 does not auto-install into the game. For source-only repository tree
use the separately acquired SDK or -SdkDir pointing to the SDK root.

Optional host test (not a game test):
```powershell
$sdk = "$PWD\sdk\VISE-Offline-Luau-0.1.0-windows-x64"
$plugin = (Resolve-Path ".\releases\v<version>\CarryAll.asi").Path
& "$sdk\bin\vise-sdk-host.exe" "$plugin"
Write-Host "Exit code: $LASTEXITCODE"
```
Host expects a trusted absolute plugin path, does not support --help as a
normal switch. Earlier v0.2.0 loaded successfully with init/tick/shutdown.
Do not assume mock/offline host success proves game behavior. For Linux/Git
Bash regression: bash tests/run-mock.sh (g++ C++20 or CXX=clang++ when available).
It uses temp directory and synthetic API/Windows/XInput headers only.
Do not ship mock headers in a Windows build or as SDK.

Deployment (see CLAUDE.md; `.\build.ps1 -Install` for minor changes): replace ONLY old
CarryAll.asi in `%LOCALAPPDATA%\larp-more-better\bin\plugins`; keep existing
CarryAll.ini. Do not load two versions/legacy CarryAll Luau simultaneously.
Retain previous ASI for rollback. Restore an active stow
before unloading where practical; shutdown must not invoke game natives off
the gameplay thread, and restarting the game resets transient visibility.
Launch game manually and monitor local log. Compare correct release
initialization version (not old log lines).

Version update: align source VERSION/initial log/default INI comment,
CMake project VERSION, build.ps1 release version, default INI comment and
changelog. Check git diff and versioned release file. The user did not want
the old output line "Game installation untouched"; do not bring it back.
For GitHub release, archive ASI + unmodified public INI (not SDK or local
config), user reviews, stages and approves publish. No automated push, release,
or issue closure.

## 4. Development history

| Version | Change / outcome |
|---|---|
| 0.1.0 | Luau plugin test loaded via VISE; player initially unavailable but callback later worked. |
| 0.2.0 | Native ASI route chosen. Newer SDK strict ABI 1.10 initially rejected live prefix; size-checked ABI 1.1 corrected it; offline test exit 0 and game loaded. Renamed all references to CarryAll. |
| 0.2.1 | Read player/inventory/selected weapon/GUID/ammo; original weapon GUID and attachments preserved. |
| 0.2.2 | Experiment set longarm capacity 6/reset success, weapon wheel still 2 longarm slots; not a storage solution. F10 graphics, F11 achievements reserved. |
| 0.2.3 | Tried clothing-like GUID unequip/re-equip. Unequip returned 0 and weapon never disappeared. Re-equip result not proof. Removed experiment. |
| 0.2.4 | Initial inventory snapshots capped 500 and misleading candidates. Limited snapshots not disappearance evidence. |
| 0.2.5 | Complete bounded read-only tree scanner and CSV comparisons. Tracked carried/drop/pickup; DF585731 hypothesis disproven. |
| 0.2.6 | Verified point 9 visibility hide/restore of holstered original weapon; alert icon disappeared, normal draw/wheel and drop restored. No direct inventory movement. |
| 0.3.0 | One-key virtual stow with shallow owned-bag search and automatic holster; manual fallback retained. |
| 0.3.1 | INI and vehicle persistence. Vehicle entry/exit initially lost bag identity before detection. |
| 0.3.2 | Deliberate keyboard/controller toggle, independent input modes and retrieval Draw/Back, improved transition recovery; maintainer reported all tests passed. LT+DPadDown chosen over a wheel-interfering combination. |
| 0.3.3 | Native animated sling/unsling request, 50ms vehicle persistence correction; exit better than entry; user later reported retrieval mode/ownership tests passed. Fixed MSVC max macro conflict. Shared root branch ownership patch fixed partner-only false positives and one bag each false refusal (two known hashes). |
| 0.3.4 | First public issue LMB 0.9.1 refused stow; standalone rolling CarryAll.log, precise refusal reasons, portable full snapshots/report, read-only back anchor, comparison tools. Windows/live confirmed startup v0.3.4 ABI1.10 and complete scans. Actual two-bag refusal reproduced, not proven explanation of original reporter issue. |
| 0.3.5 | Unique back slot selection independent of secondary bag, identity-bound manual/quick stow, explicit placement swaps restore, expanded read-only diagnostic report. Live tests passed except vehicles; see 0.3.6. |
| 0.3.6 | v0.3.5 live tests passed except vehicles: entry moves the worn bag to the hand slot, which cleared the stow. Keep the original bag's stow through confirmed vehicle transitions. Mock, Windows build and live tests passed for both characters. |
| 0.3.7 | Live test reproduced refusal of an unlisted bag type (970D49AE). Removed the hash allowlist; owner, container and back slot decide. Mock, Windows build and live tests passed. |
| 0.4.0 | Visible parachute accepted as a second carrier (tool slot record, equipped byte 1), duffel first. The first live test failed after leaving a vehicle; the fix passed live. Also sling without a bag and dynamic drawing, passed live. |
| 0.5.0 | Empty duffel in the trunk of the current car (`EmptyDuffel` = Always, Button, Off). Adding one by test key and the setting `Always` passed live (six and ten places); `Button`, `Off` and a full trunk offline only. Snapshots work without a gun. |
| 0.5.1 | The empty duffel leaves the trunk when the player comes with a bag, a dropped empty one is removed from the inventory and the ground, 15 random designs. Passed live with `Always` in a six-bag trunk, the final build on VISE 1.2.1. An extra place in a full trunk failed live and was removed. |
| 0.5.3 | Two long guns per bag, STOW in the weapon wheel (`src/wheel_hint.h`, `src/wheel_picture.h`), settings page in VISE Menu (`src/settings_menu.h`), PlayStation controllers (`src/playstation_pad.h`, issue 12), native game builds (issue 13), extra presses during a stow ignored. The first three passed live with a controller and with keyboard and mouse. The maintainer has no PlayStation controller. |

Earlier notes occasionally say "not verified" for behavior tested later;
check latest observations. Do not claim old untested versions are current.
Only Larp More Better is confirmed tested by maintainer. America's Launcher
runners tried historically (Darner, Larpcity, Vodka, LMB), but the other runners
are not validated for CarryAll. Runner version, VISE bundle version, host ABI
and game target build are different fields; collect them separately.

Vice Mods VI packaging: user encountered vm6-testhost.exe missing
(set VICEMODS_TESTHOST_PATH or place expected host beside app). Headless
test once passed, text later not persistent and package picker build failed.
Reported sequence was frame 3 / press F5 / frame 2 / overlay /
render_svg preview.svg / assert no-faults. This is old workflow context,
not a validated current packaging configuration. Do not download unverified
executables or modify the launcher to solve it. No final VM6 publish
confirmation in the supplied history.

## 5. Controls and config

The owner plays predominantly with a GameSir G7 Pro (XInput).
- Keyboard toggle right mouse + 2 by default since v0.5.3 (F12 before). 2 is D-pad Down in the runner's
  Modern PC layout. F10 and F11 belong to the runner.
- Controller toggle LT + DPadDown by default.
- For both Keyboard and Controller: InputMode=0 two-button combination,
  1 hold, 2 double tap, 3 single button. Deliberate gesture and release
  edges, no repeat firing or reconnect-held trigger. HoldMs default 500,
  DoubleTapMs 300. Preserve configurable modes and INI comments.
- RetrieveMode=0 draw original weapon (default); 1 restore visible to back.
- StowAnimation=1 and RetrieveAnimation=1 request native transition,
  0 requests instant force selection.
- ResumeAfterVehicle=1; VisibilityCheckMs=250 default; while stowed with
  vehicle persistence enabled, checks at 50ms; HolsterTimeoutMs=4000,
  VehicleResumeTimeoutMs=5000. Bounded settings.
- Ctrl+Shift+I inspect, Ctrl+Shift+K snapshot, Ctrl+Shift+L cancel scan,
  Ctrl+Shift+P emergency restore/cancel, Ctrl+Shift+J manual stow of prepared
  original item after snapshot and holster. Optional diagnostics can be None.
  Emergency restore remains enabled.
- Since v0.5.3 the VISE Menu page changes `settings` on the gameplay tick and rewrites single INI values.
- INI loaded once on init beside ASI; .vise-hot is mapped to parent directory.
  Legacy keybind syntax read for compatibility. Do not force user defaults.

## 6. Current architecture and invariants

Source has bounded functions and distinct state structures:
- Host entry (VISE_PLUGIN_ENTRY/SHUTDOWN), ABI size and pointer checks;
  register/unregister gameplay tick. No game native invocation during shutdown.
- Settings and edge/gesture logic, dynamic XInput DLL from Windows System32,
  callback dispatch; no poll thread calling game natives.
- Read-only inventory functions (get_player_inventory, get_weapon_guid,
  read_item, read_child) plus GUID helpers.
- Quick search: start_quick -> ascend held weapon ancestry to shared root ->
  shallow traversal of root + controlled branch only -> request_holster ->
  wait for same unique original point 9 and hands clear -> hide_prepared_weapon.
  Read-only discovery limits (1024 quick probes, 6 child reads per callback in
  enumeration; final direct bag/owner checks are additional bounded calls).
- Prepared stores controlled ID, original weapon GUID, bag container GUID and
  exact back bag GUID in v0.3.5. All write paths revalidate original instance.
  Full snapshot may prepare manual mode only for complete root traversal,
  current weapon anchor, unique verified owned branch/container/back bag.
  Fallback back anchor is diagnostic only.
- Hidden stores the same ped handle, inventory, weapon GUID, verified point,
  container/back bag GUID, override status and suspended intent. Distinguish
  override from intention. Toggle restores before native draw request; draw
  confirmation requires original GUID in hand. Back mode no auto draw.
- Maintain visibility: known wrong owner, replacement back GUID, confirmed
  original bag moved to hand, player change or weapon drawn cancel; clear
  uncertain override. Vehicle resume may re-enable only verified original
  item/back bag/unique point. Existing bounded ChildChanged grace (750ms,
  one extension on confirmed entry, only already-applied original override)
  preserves previous entry behavior for a temporary back hash change; it
  must not conceal an unverified new item or a confirmed hand-slot transfer
  on foot. v0.3.6 exception: in a confirmed vehicle transition the game itself
  moves the original bag to the hand slot; keep the stow only for that same GUID
  with no back bag, then allow a bounded wait after exit for its return.
  Empty/invalid layout/failed reads/attachment mismatch release override;
  existing bounded suspension can resume only same verified original on
  recovery. Do not equate a transient missing read with confirmed deletion.
- Visibility mutation is point 9 only after GUID match/unique probe. No native
  inventory writes, global wanted level/AI modification, or physical bag creation.

v0.3.7 selection: exactly one back-slot item with any nonzero item hash, under a positively identified controlled owner and expected container. Can
also have a distinct hand-slot record; enumerate no more than two; GUIDs
nonzero/distinct, consistent parent, no duplicate/unknown slots. A hand-only
record never qualifies, whatever its hash. Bag types differ by source, so never
reintroduce a hash allowlist.
v0.4.0 parachute: only if no back duffel verifies. Exactly one controlled-branch
record 02874CE7 / C4DE1C03 with equipped byte 1, or the pack's exact prop
model attached to the player; the stow is bound to that GUID. The prop
check was confirmed live after a vehicle exit. The weapon attach point lookup was tried and ruled out.
Per-tick revalidation chooses by slot, not enumeration order. A replacement
bag does not automatically inherit stow. No new native signature or settings.
The developer documentation should not claim true firearm storage.

## 7. Inventory discoveries — latest measured data

| Meaning | Value |
|---|---|
| Root hash / slot | 48C58E62 / A1212100, zero parent |
| Character branch hash | 4F31C2D3 |
| Jason controlled inventory / branch slot | C0000003 / D07C7F8D |
| Lucia controlled inventory / branch slot | C0000002 / DEA71BFA |
| Character bag container hash / slot | ADD53A2D / 5E21B84F |
| Back-worn bag slot | 2A0DE6F6 |
| Hand-carried bag slot | 42ED18B0 |
| Observed loot bag item hashes | 0F8B3AA4, 8C703474 (both can occupy either carried slot), 970D49AE (back slot); not exhaustive |
| Parachute item hash / slot | 02874CE7 / C4DE1C03, visible when byte 0x28 is 1 |
| Observed 2-slot vehicle storage hash | 37055C7C |
| Observed 10-slot vehicle storage hash | C6986959 |
| Observed vehicle container slot | 23C538BE |
| Observed stored bag child slots | 334BDC73, 0082F6E2, 4161789E |
| Loot content slot | E2F17C38 |

Both protagonists share the root. Physical assignment correlates with slots,
not item hash or the equipped byte. Game fills back then hand; handing off
prioritizes hand then back and receiver fills back first. On 11:48:45 both
bags with Jason; first handoff 11:49:35 left original back with Jason and
receiver Lucia back; second at 11:50:19 left Jason empty and both with Lucia.
Bag and content GUIDs regenerated on handoff, hashes and quantities
preserved. Trunk retrieval preserved bag and contents GUID in samples. Between
11:51:23 and 11:58:53 Lucia's two bag slot assignments swapped while GUIDs
and parent were unchanged (precise trigger unknown). This requires per-stow
back-slot identity validation; do not infer age/order from GUID or index.

Observed storage sequence 11:58:53, 11:59:19, 11:59:45, 12:06:49, 12:07:09:
carried 2/1/0/1/0, trunk 0/1/2/2/3. Record counts 2197,2197,2197,2199,2199.
Third bag reused hash 0F8B3AA4 and had one loot record. Three independent
bag instances persisted in 10-slot vehicle; no merging. New slot definitions
are not globally unique or exhaustive. Capacity 2/10 was reported in game;
no trusted capacity field from raw records. Other container hashes share the
same slot; scope storage hints to known observed pairs and never use them for
stow eligibility. Do not assume unlimited bags in any one vehicle.

Loot record offsets: 0x00 GUID (16 significant bytes); 0x10 hash u32;
0x14 parent GUID (16 bytes); 0x24 slot u32; 0x28 apparent equipped byte
(both carried bags read zero, unreliable for physical placement); 0x30 observed
quantity u32; 0x38 children u32. 128-byte output, GUID buffers allocate 32 aligned
bytes. Quantity correlation sample: 0E75D177 4, 2344AD8C 4, 961EDE90 7,
ED5FEE9F 5, F0C21B48 6 (bag A 26 total); E60D02F5 4 (bag B);
BEFB879F 10 (new bag C). Don't infer exact loot labels from equal counts.

Weapon handoff: 11:51:23 snapshot added 25-record weapon subtree under Lucia
with same weapon hash, changed GUID, Jason original still tracked; no bag
record changed. User confirmed Lucia does not own Jason's weapon permanently,
cannot recover from storage if dropped, and has independent build. Treat
ownership vs current possession vs storage separately. No conclusion of
functional duplicate. Future partner access must follow verified native
handoff; GUID may regenerate. Do not implement cloning/removal as workaround.

## 8. VISE API caution and key calls

See docs/API_REFERENCE.md and local SDK headers/profile JSON. Historical
community signature sources: SDK docs, VISE developer portal,
https://letilav0.github.io/VISE/, community native DB, local copied VISE
Luau reference and wardrobe_shop/weapon helper examples. Re-check signatures
against current matched build before adding calls. Do not copy proprietary
game files or external SDK code into repository.

- PLAYER::PLAYER_PED_ID: returns 128-bit ped handle (two u64 cells).
- INVENTORY::_INVENTORY_GET_INVENTORY_ID_FROM_PED: ped two cells -> i32.
- WEAPON::_GET_CURRENT_PED_WEAPON_GUID: ped, aligned GUID buffer -> bool.
- INVENTORY::INVENTORY_GET_INVENTORY_ITEM: inv i32, GUID ptr, record ptr, false
  -> bool; _INVENTORY_GET_INVENTORY_ITEM_CHILD: inv, parent GUID ptr, index,
  record ptr -> bool. Use returned statuses and original identity.
- WEAPON::GET_PED_WEAPON_GUID_AT_ATTACH_POINT 0xA71ADD9A96D61DDE:
  ped two cells, GUID out ptr, attach point integer, bool. Read hand points
  0/1, probe 2..20 for unique target on point 9. Other points not verified.
- WEAPON::_SET_PED_WEAPON_ATTACH_POINT_VISIBILITY 0xA3F368F3981DE533:
  ped two cells, point, bool; only invoke for verified original attach point.
- WEAPON::_GET_DEFAULT_UNARMED_WEAPON_HASH, SET_CURRENT_PED_WEAPON
  0xAB6883F352096D4D: switch to unarmed; selection args as implemented in
  source, force false for animated, true instant. No direct item transfer.
- SET_CURRENT_PED_WEAPON_BY_GUID 0xC2A86DC7ED046A01:
  ped two cells, original GUID pointer, force, 0,0,0,4 (8 cells), then
  verify original draw. Do not pass raw item hash in place of GUID ptr.
- Vehicle native hashes 0xE2DA35F466854298 (five cells), 0xE5D157829F6B52FE
  (ped two cells, includeEntering, returns two cells), optional
  PED::IS_PED_GETTING_INTO_A_VEHICLE by name (ped two cells). Probe state
  is not perfect; preserve bounded state machine.
- _INVENTORY_MOVE_INVENTORY_ITEM / SWAP / UNEQUIP signatures unresolved; VM
  managed object validation evidence. Do NOT pass raw GUID/pointers as guessed
  request objects. Capacity native tried without functional wheel increase.
- Ammo native GUID/buffer caution: SDK explicitly says SET_AMMO_IN_CLIP
  expects GUID pointer, not u32 hash. No ammo mutation needed.

## 9. Diagnostics and troubleshooting

All runtime diagnostics beside ASI/INI (actual .vise-hot file maps to parent):
```powershell
$plugins = "$env:LOCALAPPDATA\larp-more-better\bin\plugins"
Get-Content "$plugins\CarryAll.log" -Tail 25
# Live monitoring, Ctrl+C stops reading:
Get-Content "$plugins\CarryAll.log" -Tail 15 -Wait
explorer.exe "$plugins\CarryAll-snapshots"
```
CarryAll.log timestamps local ms; appends sessions, cap 512KiB current + .1
and .2 backups, no per-record spam by default; host VISE log mirrored. Local
failure nonfatal. Snapshot on request Ctrl+Shift+K; current weapon or verified
back point 9 read-only fallback, then root ascent and bounded BFS; remain still
until SNAPSHOT END. Complete means reachable tree scanned within limits, not
atomic or proof of entire game inventory. Caps 8192 records / 32768 probes /
8192 children per record / depth 24 / ascents 24, 6 child probes per callback.
Writes full snapshot-*.csv (including raw_hex), .bags.csv (broad discovery,
ancestry, branch_hint and v0.3.5 placement_hint), .summary.txt (coverage),
partial if cancelled. New report includes known storage hashes/slots and their
descendants as hints, not proofs of physical storage. CSV candidate is used
to mean any record in the back slot (v0.3.7), not confirmed ownership.
Snapshot folders not auto-rotated, archive/delete manually only with approval.
Compare snapshots using matching root and inventory to avoid false conclusions.
GUID recreation is not proof of item deletion. All data is private by default.

First public issue LMB 0.9.1 repeated "Stow requested; inventory=C0000003 owner
slot=D07C7F8D" and compound refusal. v0.3.4 requester reproduced exact
"multiple bag children or containers; back/hand ownership unresolved" on
Lucia with two bags. That was a different message from the report. On v0.3.6 the
maintainer reproduced a refusal with bags of unlisted hash 970D49AE, which in
v0.3.3 gives exactly the reported message; v0.3.7 fixes it. This is the likely
cause, not confirmed by the reporter.

## 10. Next work

1. v0.3.7 was published on 2026-12-27 and issue 1 was closed. The maintainer
   told the reporter; watch for their confirmation.
2. Not yet covered live: hand-only refusal beyond a few seconds, a slot swap
   while stowed, trunk-only bags on v0.3.7, and other runners.
3. The trigger for Lucia's earlier slot swap is still unknown.
4. v0.4.0 passed live as both characters: parachute on foot and through a vehicle,
   hiding the pack while stowed, the sling without a bag, and dynamic drawing. In
   play, both characters put parachutes on and take them off together, so the case
   of only the partner wearing one is covered by mock tests alone.
5. Only a completed search that finds no bag may sling; every failed check still
   refuses. The slung record is separate from `hidden` and never grants stow.
6. If the stance looks wrong, read the "Dynamic drawing; height=" log lines.
7. v0.5.0 adds an empty duffel to the trunk (`src/trunk_duffel.h`). v0.5.1
   also removes it when the player comes with a bag; tested live. Read EMPTY_DUFFEL.md before changing it.
8. The weapon wheel (v0.5.3): the game never says which gun is highlighted, so CarryAll follows
   the right stick. A prompt hash tells the normal wheel from the trunk's menu. Both come from
   live logs, not from the game's code. Build with `-DCARRYALL_TEST_BUILD=ON` to log them.
   Opened with Tab or without an XInput pad, it reads the game's own stick controls instead
   (`game_wheel_place`, see API_REFERENCE.md). Confirmed live with the mouse on 2026-12-29.
   The player assigns guns to the left and bottom slot. Attach point and inventory slot hash do
   not tell which, so `slot_guns` learns it from the gun drawn after the wheel closes. Confirmed
   live on 2026-12-29 with the guns in both orders. Choosing the gun that is already in the
   hands teaches after one second, also when the wheel is open again; confirmed live the same
   day. The log says "Wheel choice" and "Wheel slot learned".
9. Settings menu (v0.5.3): VISE Menu may call `changed()` on its own
   thread, so it only fills a queue. VISE Menu draws the page in the player's own theme;
   its function table has no colors or pictures, so CarryAll's colors are not used there.
10. Later features are listed in ROADMAP.md and each needs separate approval. Do
   not jump to hooking, memory writes or invented signatures. Keep the original
   weapon identity and reversible behavior.

## 11. Handoff setup for Claude Code

Open Claude Code from C:\Games\Mods\CarryAll so root CLAUDE.md applies.
The other mod tree can be added as an additional working directory if desired.
For external reference locations use read-only operations with specific
permissions, not broad working-directory grants; do not grant auto/bypass
permissions for read-only paths. CLAUDE.md is persistent guidance, not enforced
filesystem security. Use Windows ACLs / isolated account or a sandbox for hard
read-only guarantees if desired, configured by the user, not by an agent.
Keep root CLAUDE.md and docs/HANDOFF.md current in both mod trees.
