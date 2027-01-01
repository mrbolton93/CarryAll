# Bag diagnostics

How to report a refused stow, take a snapshot and compare snapshots. What is
known about bags and slots is in API_REFERENCE.md and EMPTY_DUFFEL.md.

## Reporting a refused stow

`CarryAll.log` is next to `CarryAll.asi` and `CarryAll.ini`. It keeps local
timestamps, the CarryAll version, host ABI, input events and the exact reason
for a refusal. It rolls over at 512 KiB and keeps two older files
(`CarryAll.log.1` and `CarryAll.log.2`).

1. Hold the longarm and press your stow input once.
2. Copy the lines from `Stow requested` to `Stow refused`.
3. Include your runner and version, CarryAll version, character, what each
   character is carrying, and where the bag came from.

Do not include saves, unrelated logs or screenshots with personal information.

| Log text | Meaning |
|---|---|
| `bag container empty` | The game reports no bag on the controlled character |
| `back slot empty (hand bag only)` | The bag is in hand; wait until it is on the back |
| `child changed` | The bag record is incomplete |
| `unexpected carried bag slot` | A bag is in a slot CarryAll does not know |

## Taking a snapshot

Only needed when the log does not explain a refusal. Snapshots are read-only
and run only on request.

1. You can take one in any state: with no gun, with a stowed gun or in a vehicle.
   Only a stow that is still in progress has to finish first.
2. Hold the gun only if you want the snapshot to prepare manual stow.
3. Press Ctrl+Shift+K and stay still until `SNAPSHOT END` appears in the log.
   Ctrl+Shift+L cancels.
4. In `CarryAll-snapshots`, find the `.csv`, `.bags.csv` and `.summary.txt` with
   that timestamp. They contain your game inventory, so share them privately.

Snapshots are never deleted automatically. A complete snapshot covers the
records the scanner could reach within its limits; a missing record is not proof
that an item does not exist.

## Comparing snapshots

Change one thing between two snapshots, then compare the full CSV files:

```powershell
# In the project folder:
.\tools\Compare-Snapshots.ps1 -Before 'C:\path\snapshot-A.csv' -After 'C:\path\snapshot-B.csv'
.\tools\Compare-Bags.ps1 -Before 'C:\path\snapshot-A.csv' -After 'C:\path\snapshot-B.csv'
```

`Compare-Snapshots.ps1 -Folder` compares the last two full snapshots in a folder.
`Compare-Bags.ps1` needs the companion files written by v0.3.4 or later. It groups
bag records by hash and slot path, because the game regenerates bag GUIDs on
drop, pickup and handoff.

The bag report is deliberately broader than stow eligibility. Its signals and
placement hints are research aids, not proof of ownership or attachment.
