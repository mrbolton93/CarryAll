# Documentation standard

How CarryAll's documents are organized and written, so that every version reads the
same no matter who writes it. It applies to people and to coding agents, from the next
version on. Older changelog entries and release notes stay as they were published.

`CLAUDE.md` holds the project rules. If the two ever disagree, `CLAUDE.md` wins.

**Short version:**

1. Find the document in the [map](#1-which-document-gets-what). Each fact has one home; other documents link to it.
2. Copy the matching [template](#5-templates). Keep its headings and their order.
3. Use the [standard words](#3-words-and-style) and the [test labels](#4-what-was-tested).
4. Go through the [release checklist](#6-release-checklist) before publishing.

## 1. Which document gets what

### In the repository

| Document | Reader | Holds | Update when |
|---|---|---|---|
| `README.md` | Players | What the mod does now, install, controls, settings, limits, help | Something a player sees, presses or installs changes |
| `CarryAll.ini` comments | Players | What each setting does and its allowed values | A setting changes. Update the copy inside `src/CarryAll.cpp` too |
| `docs/CHANGELOG.md` | Players and developers | What changed in each version, and how it was tested | Every version, also one that is never published |
| `docs/ROADMAP.md` | Everyone | What works, what is next, what was ruled out | A feature is finished, planned or dropped |
| `docs/BAG_INVESTIGATION.md` | Players reporting a problem | Reporting a refused stow, taking and comparing snapshots | The log text or the snapshot tools change |
| `docs/DEVELOPMENT.md` | Developers | Build, package and deploy steps | A tool, path or command changes |
| `docs/API_REFERENCE.md` | Developers | VISE functions: signature, what was observed, what is unproven | A game or VISE function is learned, used or disproven |
| `docs/<FEATURE>.md` | Developers | One feature that needed its own research, such as `EMPTY_DUFFEL.md` | That feature changes |
| `docs/HANDOFF.md` | The next developer or agent | Current state, design rules, bag and slot data (section 7), next work | Every version |
| `THIRD_PARTY_NOTICES.md` | Everyone | Whose code, addresses or facts are used, and their license | Anything from another project is added or removed |
| `media/README.md` | Maintainer | How to name and add images | That way of working changes |
| `CLAUDE.md`, `AGENTS.md` | Agents | Permissions and working rules | The maintainer changes a rule |

### Outside the repository

These are written for each release and kept together in a `vX.Y.Z/release/` folder.

| Text | File name | Reader |
|---|---|---|
| GitHub release | `RELEASE_NOTES.md` | Players deciding whether to update |
| Changelog field on mod sites | `MOD_SITE_CHANGELOG.txt` | The same, as plain text |
| Description on mod sites | `MOD_SITE_DESCRIPTION.md` | Players who have never seen the mod |
| Video title and description | `YOUTUBE.md` | Viewers. Only when there is a video |

### When a fact could go in two places

- **A test result** goes in the changelog. The README names only the runners and versions that were tested.
- **An attempt that failed** goes in the roadmap under "Tried and ruled out" in one or two lines. The details go in the feature document or API reference.
- **Build commands** go in `DEVELOPMENT.md`. Other documents link there.
- **Which version is published** is on the [Releases page](https://github.com/mrbolton93/CarryAll/releases). Don't write it in a document, because it is wrong one release later.
- **A new document** is only for a feature with research that doesn't fit the API reference. Otherwise add a section to an existing one, and link every new document from the README, `DEVELOPMENT.md` or `CLAUDE.md`.

Never put these in any public document: private ideas, personal paths or names, raw logs,
snapshots, saves, or files from the game, launcher or SDK.

## 2. Two kinds of text

**For players** (README, INI, release notes, mod sites, video): say what they can do and
what they will see. No hashes, function names, offsets or test method. "Your gun stays
hidden while you drive", not "the stow persists through vehicle transitions".

**For developers** (everything else in `docs/`): be exact. Give the hash, function, limit
and date. Say what was observed and what is a guess.

The changelog serves both: the player's part comes first in each entry, the technical part after.

## 3. Words and style

| Write | Not | Note |
|---|---|---|
| long gun | longarm, rifle, primary | "Longarm" only in function names and the game's own menu text. "Rifle" is fine in a banner or video title |
| hide or stow | holster, store, conceal | "Hide" explains it to players. **STOW** in capitals is the wheel button |
| draw | retrieve, unsling | |
| sling | | Only for putting the gun on the back in plain sight, without a bag |
| duffel | duffle, loot bag | "Bag" when a parachute or any bag also counts |
| trunk | storage, boot | |
| runner | | The program that runs the game, such as Larp More Better or Tequila |
| right mouse + 2 | RMB+2 | |
| LT + D-pad Down | LT+DPadDown | `DPadDown` only as an INI value. For PlayStation: L2 + D-pad Down |

- Write short sentences and "you". Use American spelling and sentence-case headings.
- Put setting names, values and file names in backticks: `WheelStow=0`, `CarryAll.ini`.
- Put a button the reader must press in bold: **D-pad Down**.
- Write menu paths as **Extensions & Custom Menus** > **CarryAll**.
- Write versions as `v0.5.3`, dates as `2026-12-30`, and issues as "issue 12".
- Lead with the result. Give the reason after it, only if it helps the reader.
- Describe the present in every document except the changelog and the history table in the handoff. Replace an outdated sentence; don't add a correction under it.
- Don't promise dates, and don't call planned work a feature.

## 4. What was tested

Use these labels with these meanings. Never use a stronger one than the evidence allows.

| Label | Meaning |
|---|---|
| **Tested live** | The maintainer saw it work in the running game. Name the runner and version, and the input device if it matters |
| **Confirmed by a player** | Someone else reported that it works. Give the issue number and their setup |
| **Tested offline** | Only the simulated tests passed. This says nothing about the game |
| **Community** | Taken from another project, not checked here |
| **Not tested** | Nobody has tried it |

A test result belongs to the version it was run on. If the code behind it changes, test
again or say which version was tested. In text for players, leave out offline tests and
say "not confirmed yet".

## 5. Templates

Text in `<angle brackets>` is for you to replace. Leave out a section only where the
template says so.

### Changelog entry

Goes at the top of `docs/CHANGELOG.md`.

```markdown
## v<X.Y.Z> — <what changed, in a few plain words>

<Feature name> (<player request, or issue number, if any>):

- <What the player can now do.>
- <The setting, its default, and how to turn it off.>
- <A limit the player will notice.>

Changed:

- <Old behavior, and what happens now.>

Fixes:

- <What went wrong for the player, and what happens now (issue N).>

Technical:

- <Cause, function or data a developer needs. Link to the document with the details.>

Tested live: <what, on which runner and version, with which input>.
Confirmed by a player: <what, setup, issue N>.
Not tested: <what>.
```

Leave out groups that are empty, but always keep "Tested live" and "Not tested". Write
"nothing" if that is the truth. A default that changes always gets a line under "Changed",
with what happens to players who keep their old INI.

### GitHub release

Title: `CarryAll v<X.Y.Z>`. Tag: `v<X.Y.Z>`. Aim for 250 to 450 words.

```markdown
<One or two sentences: the best thing about this version, for a player.>

## What's new since v<last published version>

- **<Feature>.** <What you can do and how.>
- **Fixed: <problem>.** <What happens now.>

## Updating from an older version

1. Close the game.
2. Download `CarryAll-v<X.Y.Z>-windows-x64.zip` below and extract it.
3. Replace `CarryAll.asi` in your VISE `plugins` folder. Keep your existing `CarryAll.ini`; it still works.

<Which new features are on with an old INI, and how to turn each one off.>

## New installation

Copy `CarryAll.asi` and `CarryAll.ini` into your VISE `plugins` folder, then start the game.

**Default controls:** <keyboard>, or <controller> (PlayStation: <buttons>).

## Good to know

- <A limit or surprise in this version.>

## Compatibility

Requires VISE. Tested on <runner and version> with <input>. Not confirmed yet: <list>. Single-player only. See the [README](https://github.com/mrbolton93/CarryAll#readme) for settings and current limits.

Licensed under the MIT License.
```

- "Since" names the last version that was **published**. v0.5.2 never was, so v0.5.3 says "since v0.5.1".
- Order the list by what matters most to players: new features, changed defaults, fixes.
- If an old INI does not work, say so in step 3 and give the steps to move settings over.
- Leave out "Good to know" only if there is nothing to say.

### Mod site changelog

Plain text, because these fields often don't show Markdown. Aim for under 200 words.

```text
CarryAll v<X.Y.Z>

- <Feature>: <what you can do.>
- Fixed: <problem, and what happens now.>

Good to know: <the one or two limits that matter most.>

Updating: replace only CarryAll.asi. Your old CarryAll.ini still works. <How to turn off anything that is on by default.>
Tested on <runner and version>. <What is not confirmed yet.>
```

### Mod site description

Build it from the current README, not from the last description, so that nothing old stays in:

1. The README's tagline and introduction.
2. "What it does", "Controls", "Install", "How to play", "Settings" and "Good to know", in that order.
3. The AI disclosure in one line, then the license and third-party credits.

Change every relative link and image, such as `../../releases/latest`, to a full
`https://github.com/mrbolton93/CarryAll/...` address. Relative links only work on GitHub.

### Video text

```markdown
## Title

GTA 6 Mod: <what the viewer sees> | CarryAll

## Description

<What the mod does, in two sentences.>

Download (free): https://github.com/mrbolton93/CarryAll/releases

- <Feature shown in the video>

Default controls: <keyboard>, or <controller>.
Requires VISE: https://github.com/letilav0/VISE
Single-player only. Tested on <runner>.

#GTA6 #GTA6Mods #GTAVI
```

### README

Keep these sections in this order. Aim for under 1,600 words.

1. Banner, tagline, one-paragraph introduction, link row
2. What it does
3. Controls
4. Install (requirements, steps, folder picture, update, uninstall)
5. How to play, with one `###` section for each feature that needs explaining
6. Settings (in the game first, then the INI table with defaults in bold)
7. Good to know
8. Something not working?
9. More (links to `docs/`)
10. AI disclosure
11. License

A new feature gets one line in "What it does", a `###` section only if one line can't
explain it, and a row in the settings table if it has a setting. If the README grows past
the limit, shorten something else. The maintainer's banner, images, links, AI disclosure
and license text stay unless the maintainer changes them.

### Roadmap

Keep these sections in this order: "Working now (v`<X.Y.Z>`)", "Next", "Planned",
"Ideas, in suggested order", "Later, each needing separate approval", "Tried and ruled out". Move an item to "Working now" when it is finished, rather than
ticking it where it stands. One item is one or two lines:

```markdown
- [ ] <What the player will be able to do.> <What it is waiting for.>
```

### Feature document

File name: `docs/<FEATURE_NAME>.md`, in capitals with underscores.

```markdown
# <Feature> (v<X.Y.Z>)

<The setting, the source file, and what the labels mean.>

## How it works
<Numbered steps, in the order the code does them.>

## Safety
<What is checked first, and what happens on an error.>

## Data
<Tables of names, hashes and meaning, each marked observed or community.>

## What we observed
<Findings, each with a date and the version.>

## Do not repeat
<What was tried, and how it failed.>

## Not tested yet

## Sources
```

### API reference entry

Add a row to "Verified in-game" or a bullet to "Experimental / unresolved". Move it when
its status changes; don't list it in both.

```markdown
| <NAMESPACE::FUNCTION> | <arguments -> result> | <what was observed, version and date> |
```

If more than a row is needed, add a section titled `## <Subject> (v<X.Y.Z>)`.

### Handoff

Keep the eleven numbered sections and their numbers, because other documents refer to
them. For each version:

- **Header:** the date, the source version, and the test status in a few words.
- **Section 4, history:** add one row with the change and its outcome. If an older row still says "pending" and the result is known, fix that row.
- **Section 5, controls:** the current defaults only.
- **Sections 6 to 8, design and data:** correct the text where it is wrong. Don't add a "since v0.5.3" note under an old sentence.
- **Section 10, next work:** remove what is done.

Write `v<version>` in example paths and commands, so that they don't go out of date.

## 6. Release checklist

Work in this order, because each text is made from the one before it.

1. **Version number.** Update `src/CarryAll.cpp` (four places: first comment, `VERSION`, `DEFAULT_INI` and the start-up log line), `CMakeLists.txt`, `build.ps1` and `CarryAll.ini`.
2. **Changelog** entry, with the test results.
3. **README and INI comments**, if a player will notice the change.
4. **Developer documents:** API reference, feature document and third-party notices if they changed. In `DEVELOPMENT.md`, the version in the output path and the ZIP command.
5. **Roadmap and handoff.**
6. **Release notes**, made from the changelog entry, then the **mod site** texts made from the release notes and README.
7. **Checks** below.
8. The maintainer reviews everything and publishes.

### Checks

Run this in the repository folder, with the old and new version filled in:

```powershell
$old = "0.5.3"; $new = "0.5.4"
git grep -nF $old    # what still names the old version
git grep -nF $new    # what names the new one
```

`git grep` searches only the files Git tracks, and `-F` takes the dots literally. In the
first list, only history may remain: older changelog entries, the handoff's history table,
and notes about when something was added. The second list must show every place from steps 1 and 4,
the new changelog entry, the roadmap heading and the handoff header.

Then read through once and confirm:

- [ ] Controls and defaults are the same in the README, INI, release notes and mod site texts.
- [ ] Every new setting is in the INI, the INI copy in `src/CarryAll.cpp`, the README table and the changelog.
- [ ] Every claim that something works has a "Tested live" or "Confirmed by a player" result behind it.
- [ ] Nothing says "pending" or "not tested" if the result is now known.
- [ ] Links and images open, and the ZIP name in the release notes matches the attached file.
- [ ] `git status --short` and `git diff` show only the changes you meant to make.
