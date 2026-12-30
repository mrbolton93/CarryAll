# CarryAll — persistent project instructions

These instructions apply to every new session/thread in either CarryAll project
root. They govern the scope of the work, not just the current ticket. Read
`docs/HANDOFF.md` at the beginning of a new session, then inspect the actual
source, Git status, and relevant local documentation before modifying anything.
Treat the source and fresh test results as authoritative over older notes.

## Scope and filesystem boundaries

The project is **CarryAll**, an original game mod. Work on the mod only.
The maintainer explicitly authorizes visibility into the following locations;
visibility is not permission to modify them.

| Location | Permission and purpose |
|---|---|
| `C:\Games\Mods\CarryAll` | Primary writable development/build workspace. Source, tests, docs, settings templates, development tools, backups, builds and releases. |
| `C:\Games\Mods\CarryAll-repo` | Separate writable GitHub staging tree. Check status/diff; preserve maintainer's README, images, license and unrelated edits. Synchronize only agreed changes; do not publish without explicit approval. |
| `https://github.com/mrbolton93/CarryAll` | Public repository. Read issues, source, releases, and history when relevant; no remote write, comment, commit/push, release, issue closure, or destructive Git action without specific approval. |
| `%LOCALAPPDATA%\larp-more-better` | **Read-only runtime/reference**, including bin, plugins, scripts, SDK-related metadata, manifests, logs and snapshots. Do not install, remove, replace, rename, edit or disable any file here, including the deployed ASI or INI, unless specifically authorized for that single action. One standing exception: see Deployment below. |
| `C:\Games\Launchers\Americas Launcher` | **Read-only launcher/reference.** No installation, updates, configuration edits, executable changes or launcher maintenance. |
| `C:\Games\Grand Theft Auto VI` | **Read-only game/reference.** Never patch, replace, rename, delete, inject into, or write to any game file or executable, specifically `game_scarlett_master.exe`, unless the maintainer explicitly approves the precise proposed operation. |

The runtime path expands to the actual Windows user's LocalAppData folder.
SDK and copied third-party reference folders inside the editable project are also
**read-only research dependencies**: do not edit their original contents. Read
only task-relevant files. No unrelated filesystem searches, account access,
credential collection, saves, game assets, or personal information.

All generated artifacts, temporary scripts, diagnostics collected by development
tools, backups, and build outputs must stay under the authorized mod roots
(except normal tool-managed temporary/cache files). Do not follow junctions,
symlinks, or relative paths to write outside the roots. Do not use shell commands,
subagents, plugins, hooks, scripts, redirection, installer changes, or indirect
workarounds to evade these boundaries. Do not grant yourself broader permissions.
If the required action is outside scope, stop, explain why, list the exact path,
the proposed changes and consequences, and wait for explicit approval.
Authorization for one action is not blanket permission.

**Deployment (maintainer's standing permission, 2026-12-27):** for minor changes,
copy the built `CarryAll.asi` into `%LOCALAPPDATA%\larp-more-better\bin\plugins`
yourself, for example with `.\build.ps1 -Install`, and say that you did. Ask first
for major changes; v0.3.7 to v0.4.0 does not count as major. This covers that one
file only. Do not overwrite the deployed CarryAll.ini or change any other runtime
file, and do not launch the game or stop processes. Keep a versioned copy under
`releases`. Never run the game executable as an offline test host.

## Work process

- The maintainer is learning C++ / modding; keep changes understandable and minimal.
  Number actionable steps, use paste-ready PowerShell, request short filtered
  logs first. Prefer functional behavior over polish.
- The maintainer is a student who knows C, Python 3 and some assembly, but no C++.
  After the main point of a reply about code, show the major relevant snippets and
  explain what each is, what it does and why it is there. Compare to C or Python.
- For significant changes, outline the proposed scope and obtain approval BEFORE
  rewriting architecture, changing controls/defaults, expanding features, or
  changing previously working gameplay. Do not make unrelated changes while
  debugging. A request to fix a specific bug authorizes only that bug's fix.
- Check both project copies before editing; identify which is primary and whether
  there are local changes. Develop in CarryAll first, test, then sync reviewed
  files to CarryAll-repo only as requested. Never overwrite divergent user work.
  Never force-push, reset, clean, rebase or discard work without approval.
- Preserve the original weapon item/attachments/ammo and the native game
  interaction. Current behavior is virtual stow (visibility), not native bag
  firearm storage. No capacity hacks, item spawning/removal, global police
  changes, memory patching or undocumented mutation signatures. Any requested
  new write mechanism requires separate evidence, a narrow plan, approval and
  recovery procedure.
- Preserve case-sensitive project name `CarryAll`, ASI filename/API info/log tag.
  Maintain x64 C++20, VISE ABI 1.1 prefix compatibility, safe native calls on
  gameplay callback only. Validate host table size, status, return counts,
  handles/GUIDs, and actual effects. No native calls from shutdown or UI threads.
- Trust measured live observations over guessed signatures. Use the SDK and
  copied local reference scripts read-only; distinguish confirmed facts,
  community signatures, hypotheses, and mock-only results. Keep instance GUIDs
  session-specific; never hardcode GUIDs from a user's snapshot.
- Preserve the user's INI preferences, all four keyboard/controller modes,
  LT+DPadDown default, retrieval mode, animation and vehicle behavior unless
  explicitly asked to change them. F10/F11 belong to other mods.
- Prefer bounded read-only inspection; record reason for any refused operation.
  Never hide if verification is incomplete. A back bag must be positively
  associated with controlled owner/slot and the original selected instance,
  not merely a bag hash anywhere in the shared tree. Hand-only, other-character,
  trunk-only, duplicate or unknown placement must not grant stow eligibility.
- Run regression tests for changed logic. Use the real SDK and x64 MSVC for
  Windows build; mock results are synthetic and never proof of live behavior.
  Report tests, failures, assumptions, and Windows/runner validation separately.
  Reproduce issues in a disposable/backup save; no automatic inventory mutation.
- Version coherently in source, CMake, build.ps1, default INI. Update
  changelog, API notes, roadmap, and HANDOFF status after a material verified
  milestone. Preserve historical observations and classify new evidence.
- Before writing or changing any document, release note or mod site text, read
  `docs/DOCUMENTATION.md` and follow its map, templates and release checklist.
- Player README is a gameplay-facing guide with requirements and installation
  separate from developer build instructions. Preserve user-created branding,
  screenshot links/assets and MIT license. Only claim runner versions that have
  actually been tested; report other runners as unverified.
- Keep SDK, proprietary game/launcher files, downloaded references, saves,
  logs, screenshots unrelated to approved assets, raw inventory CSVs, binaries,
  builds, releases, backups, updates, personal config and local agent settings
  out of Git. Review `git status --short` and `git diff` before staging; never
  blindly stage everything. Do not upload private diagnostics to GitHub.

## Session start checklist

1. Read `docs/HANDOFF.md`, `docs/API_REFERENCE.md`, applicable changelog and
   instructions. Locate them in the project root if an older tree uses that
   layout.
2. Read actual `src/CarryAll.cpp`, `CarryAll.ini`, and `build.ps1`. Check versions
   in both mod roots; use `git status --short` in the repo. Do not assume the
   public repository or installed ASI already includes the latest local patch.
3. Ask the user what they want to do next if scope is unclear. Continue from
   current milestone rather than rewriting working features.
4. Build/test only within the primary mod root. Give the user exact next steps,
   and request approval before external writes, deployment, publishing, or
   larger changes.

## Permissions are a safeguard, not authorization

These instructions are project policy, not an OS security boundary. Keep
Claude Code in a permission-prompting mode; never use bypass/skip-permissions or
accept-all commands to evade this policy. Do not add read-only locations as
broad writable working directories. Read absolute paths only as needed; ask
the user for access if blocked. For a truly enforceable read-only boundary,
the user must use suitable Windows filesystem permissions / isolated accounts
or a sandbox independently of these instructions. Do not alter system ACLs or
Claude global permission settings yourself. See official Claude Code docs:
https://code.claude.com/docs/en/how-claude-code-works
https://code.claude.com/docs/en/cli-reference
