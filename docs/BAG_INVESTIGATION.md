# CarryAll — bag investigation

> **v0.3.5 status:** The v0.3.4 protocol below is retained as the historical
> investigation procedure. Back/hand slots and multi-bag trunk storage have
> now been observed; see HANDOFF.md for findings and the new live test matrix.
> v0.3.5 report also includes placement_hint and observed storage signals.
> The v0.3.4 eligibility description below does not describe the new code.

This diagnostic build does **not** change which bags qualify for stow. The first
public issue reported repeated refusal on Larp More Better 0.9.1. The control
input and inventory ID were detected, but v0.3.3 combined several checks into
one message. The new log reports the precise check that failed, and captures
the observed container and bag child hash, slot, GUID, parent, equipped byte
and child count. It does not assert that a new bag hash is the cause.

## Player support

With the game closed, install the v0.3.4 ASI in the usual VISE plugins directory
(replace the old ASI; keep your INI). Remove any duplicate older CarryAll ASI
from active plugin locations. Start the game and reproduce the issue once.

Look **next to CarryAll.asi and CarryAll.ini** for:

- `CarryAll.log`: local date/time including milliseconds, session/version,
  host ABI, configuration path, controller events, precise refusal and state
  transitions. It appends across launches and rolls at 512 KiB, retaining
  two older generations (`CarryAll.log.1` and `CarryAll.log.2`; up to roughly
  1.5 MiB total). VISE logging remains active. For VISE's .vise-hot loader,
  diagnostics live in the parent plugins directory, just like the INI.
- `CarryAll-snapshots/`: created only on request, not during normal gameplay.
  Snapshot files are not automatically deleted or rotated; remove or archive
  them manually after investigation.

For a refused stow: use the same character, bag and weapon, ensure the weapon
is held, press your configured stow input once, and share the relevant
CarryAll.log segment. Include runner/version, VISE version if known,
CarryAll version, protagonist, bags carried by each character, hand/back
placement, and whether the bag contains loot or was retrieved from a trunk.
Do not include unrelated logs, saves, or screenshots containing personal
information.

If requested, create one snapshot with the same bag state:
1. Restore/cancel any CarryAll stow first.
2. Equip a weapon with an inventory GUID, or sling the weapon at verified back
   point 9 if holding a bag in hand. This fallback is read-only and never
   prepares manual stow. If neither anchor is available, the scan is refused.
3. Press Ctrl+Shift+K (default in the INI). Remain still, with the same
   character, bag state and weapon setup, until `SNAPSHOT END` appears in the
   log. Ctrl+Shift+L cancels.
4. Under CarryAll-snapshots, use the timestamp from the log. Share the matching
   full CSV, .bags.csv and .summary.txt privately or after checking their
   contents. They contain game inventory records and GUIDs, not only bags.

## Investigation matrix (one transition at a time)

Use the same save and protagonist throughout each sequence. Record which bag
you move, and what contents and quantities are shown in the native gear wheel.
Avoid selling, adding loot, switching weapon type, changing outfits, or changing
characters in the middle of a comparison. Start with a disposable test save or
a backup. Each row is a distinct snapshot; note its filename and observation.

| ID | State | Question |
|---|---|---|
| A | Neither character carries a bag; trunk empty if practical | Baseline tree and bag containers |
| B | One loot bag worn on back | Location and identity of worn bag |
| C | Same bag hand-carried, if normal gameplay allows | Does placement change GUID, path or record bytes? |
| D | One worn bag plus a second in hand | Same container, different slots, or separate containers? |
| E | Drop the hand-carried bag | Which record disappears or moves? |
| F | Hand the remaining bag to partner | Which branch follows the handoff? |
| G | Retrieve that bag; wear it | Does identity survive transfer? |
| H | Store it in vehicle trunk | Is it visible in the same reachable inventory? |
| I | Get a new bag from loot while first is in trunk | Is a new bag variant or record created? |
| J | Store second bag in trunk; repeat for a third only if supported by game | Does trunk accumulate bags, combine loot, or replace records? |
| K | Retrieve one specific bag | Which record returns and is its GUID regenerated? |
| L | Repeat B–D on other protagonist | Are placement and owner mappings symmetric? |

A trunk that supports unlimited bags is a hypothesis, not a finding. If the
native game merges bags or limits capacity, record that instead. Do not assume
the reachable character tree includes the vehicle's stored inventory; absence
only means the scanner did not observe the record.

Start with B/C/D and H/I/J; there is no need to finish every row before sending
the first results. Collect separate samples with marked bills, jewelry, and
narcotics when convenient to distinguish bag hashes from loot composition.

## Developer comparison tools

Copy the entire requested set of files to your project snapshots folder or use
the absolute paths directly. Existing historical snapshots remain compatible
with Compare-Snapshots.ps1. Pass two finished **full** CSVs for both tools:

```powershell
Set-Location C:\Games\Mods\CarryAll
.\tools\Compare-Snapshots.ps1 -Before 'C:\path\snapshot-A.csv' -After 'C:\path\snapshot-B.csv'
.\tools\Compare-Bags.ps1 -Before 'C:\path\snapshot-A.csv' -After 'C:\path\snapshot-B.csv'
```

Use actual timestamped filenames; A/B are examples. For Compare-Snapshots,
`-Folder` can point to the portable CarryAll-snapshots folder to compare the last
two full snapshots automatically. Compare-Bags requires v0.3.4 companion files.
It groups bag-related records by ancestry hash/slot paths rather than GUIDs, so
regenerated GUIDs do not obscure count changes. It also reports raw byte offsets
that changed on surviving bag-related GUIDs and their ancestors. No meaning is
assigned to unknown offsets. Both tools save nonempty comparison CSVs next to
the later snapshot. Full structural comparison remains important for completely
new bag types using unfamiliar slots and hashes.

## Interpretation and proposed future design

Known observations (from prior live tests):
- Shared root hash 48C58E62, slot A1212100.
- Character branch hash 4F31C2D3; Jason slot D07C7F8D (inventory C0000003),
  Lucia slot DEA71BFA (inventory C0000002).
- Observed bag container hash ADD53A2D, slot 5E21B84F.
- Observed child hashes 0F8B3AA4 and 8C703474, slot 2A0DE6F6.
- Bag instance GUIDs can regenerate on drop/pickup or handoff.

Unresolved: physical hand versus back placement, whether there are different
bag classes or content-dependent hashes, empty bags, bags stored in a trunk,
multiple own bags, and the meaning of the equipped byte. The current observed
owner branch is a useful structural association, not proof of attachment.

The report includes familiar bag hashes anywhere, familiar bag slots with any
hash, familiar container hashes or slots, and all their descendants. Its
branch_hint field is a structural observation, not an assertion of physical
ownership or attachment. Ancestry follows observed traversal edges and records
hash:slot pairs; compare the full CSV's record_parent for consistency. The
report is intentionally broader than the existing stow whitelist.

Next gameplay revision (after live evidence and approval): discover bag
instances dynamically from supported live ownership/attachment context, separate
physical placement from container identity, require a verified back bag for
stow if that is the agreed behavior, bind the stow intent to the correct
specific bag, and invalidate it if bag ownership/placement changes. Do not
simply expand the allowlist or count all bags found globally; do not infer that
a trunk or partner bag can conceal the player's weapon. Never move/delete or
duplicate a weapon during this investigation.

Synthetic tests cover timestamped append, size rotation/retention, local log
failure, both owners and known bag variants, unknown bag/slot refusal, discovery
of unknown items and nonstandard ancestry, read-only back-anchor scan, and the
existing controller/vehicle/visibility behavior. Windows SDK compilation and
actual runner behavior still need live verification.
