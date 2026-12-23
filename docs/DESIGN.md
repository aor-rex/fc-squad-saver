# Design: FC Squad Saver

Status: v0.2 · 2026-12-23 · M1 core implemented (see ../src)

## 1. Goal

A homebrew PS4 app that lets a user, entirely on the console:

1. Open the app (GoldHEN required).
2. See a list of squad data they can install:
   - **EA's live roster** (always current), and
   - **curated squad saves** from a JSON list server (ready-made packs, team fixes).
3. Pick which of their FC 27 save slots to overwrite (with an automatic backup).
4. Let the app patch the chosen save and resign it.
5. Open EA FC 27 → Load Squads.

Non-goals (v1): online play, trophies, editing game assets (logos/kit
textures/chants), career-mode saves, other games.

## 2. Background: what already exists

| Building block | What it gives us |
|---|---|
| **Apollo Save Tool PS4** (GPL-3.0, C, SDL2) | Save mounting/decrypt/import/export (`orbis_SaveMount`), `param.sfo` update, resign, online DB downloader, TV UI framework, OpenOrbis build |
| **RosterForge** (BSD-3, Rust) | Documented `DATA` layout, EA roster manifest parsing, RefPack decode, T3DB patching, checksum handling |
| **EA content manifest** | `https://eafc27.content.easports.com/.../rosterupdate.xml` lists `squads_<date>_<dbMajor>_...bin` per platform |
| **PSPulse squad packs** | Curated DATA/INDEX/NAME sets (source list for the JSON server) |
| **FC Editor / RDBM 27** | PC reference for T3DB table semantics (team names, teamkits) |

## 3. Feasibility risks (must be addressed by the design)

1. **Save integrity:** a bad patch corrupts the save. Mitigation: backup, validate on PC with `rf verify`, atomic write, restore path.
2. **Roster-only vs identity edits:** EA roster patching updates players/teams; renaming `Lombardia FC` → `Inter` and fixing kits touches T3DB tables that can crash the game if malformed (FC Editor FAQ). v1 ships roster patching only; identity edits are v2 behind an "advanced" flag.
3. **EA roster compatibility:** the save's T3DB schema version must match the roster's `dbMajor`. Mitigation: compare and refuse mismatches.
4. **PS4 TLS:** the console's HTTP stack is old. Mitigation: ship Mozilla CA bundle (as FPKGi+ does), prefer plain HTTP list server, keep EA fetch optional.
5. **Firmware:** Apollo's save-mount path needs a supported jailbreak FW. Reuse Apollo's detection.
6. **Legal:** the app hosts nothing; users supply lists; only open-source code is bundled. Same disclaimer pattern as FPKGi+.

## 4. Architecture

```
┌──────────────────────────── PS4 app (OpenOrbis, C, SDL2) ──────────────────────────┐
│  UI (screens)          Core (portable C)                   Platform layer           │
│  ┌─────────────┐  ┌──────────────────────────────┐  ┌─────────────────────────┐ │
│  │ Home/Sources│  │ squadfile.c  (T3DB parse/hash)│  │ save.c  orbis_SaveMount  │ │
│  │ SavePicker  │──│ roster.c     (manifest/refpack)│──│ net.c   HTTP(S) GET       │ │
│  │ Apply       │  │ patcher.c    (validate+rebuild)│  │ pkg.c   read/write        │ │
│  │ Settings    │  │ checksum.c                    │  │ ui.c    SDL2 drawing     │ │
│  └─────────────┘  └──────────────────────────────┘  └─────────────────────────┘ │
└────────────────────────────────────────────────────────────────────────────────────┘
             │ https (EA manifest)                 │ http/https (list server)
             ▼                                     ▼
   EA FC 27 content CDN                 curated squads JSON + DATA/INDEX/NAME
```

- **Core is portable C** (no PS4 headers) so it builds and unit-tests on Linux
  against the real squad files on the PC.
- **Platform layer** is PS4-only and mirrors Apollo's code (GPL, same licence).
- Optional **PC companion** (a separate Tauri app) can preview the same core
  logic via a small CLI, and push saves over FTP.

## 5. Data formats

### 5.1 Apollo-exported FC 27 save (input)

```
DATA   squad payload (see 5.2)
INDEX  Apollo metadata
NAME   save title text (e.g. "Squads20261001202634")
sce_sys/  must be preserved untouched
```

### 5.2 DATA layout (from RosterForge Technical Reference, verified)

```
0     4   save name length N (LE u32, 1..=128)
16    N   save name (UTF-8)
...       signature
+0    4   checksum (zeroed before hashing/writing)
...       T3DB database body (marker at offset 1136 in current saves)
...       BNRY trailer
```

### 5.3 EA roster source

```
rosterupdate.xml → squadInfo[platform=ps4]
  dbMajor, dbMajorLoc  (compressed .bin, RefPack)
  dbFUTVer, dbFUTLoc   (optional FUT squads)
```

### 5.4 Curated list server (JSON)

```json
{
  "name": "Squad Manager",
  "updated": "2026-12-23",
  "items": [
    {
      "id": "ea-20261215",
      "title": "EA roster 2026-12-15 (db 598)",
      "dbMajor": 598,
      "kind": "roster",
      "url": "https://…/squads_20261215_598_1.bin"
    },
    {
      "id": "pspulse-20261210",
      "title": "PSPulse 2026-12-10",
      "kind": "save",
      "files": { "DATA": "https://…/DATA", "INDEX": "https://…/INDEX", "NAME": "https://…/NAME" }
    }
  ]
}
```

## 6. User flow

Locked v1 flow: open app -> pick source (EA latest / local squad file) ->
pick the save slot to overwrite -> apply (backup, patch, resign, verify) ->
load squads in FC 27 -> restore backup if needed. The save picker is
mandatory: the user always chooses which save slot is overwritten, and only
that slot is touched.

1. **Launch:** detect user id, firmware, FC 27 saves; show Home.
2. **Sources screen:** "EA latest roster" (fetch manifest) + list server entries.
3. **Pick save:** HDD saves for CUSA57220; each row shows slot name, size,
   modified date. Existing save is backed up to
   `/data/SquadManager/backups/<timestamp>/` before anything.
4. **Apply:** progress screen
   - download roster (if EA) or save files
   - decode RefPack → T3DB
   - check `dbMajor` vs save schema → warn/refuse on mismatch
   - rebuild DATA with checksum
   - mount save RW, replace files, update `param.sfo`, unmount
   - verify by re-reading and hashing
5. **Done:** "Open FC 27 → Customise → Profile → Load Squads".
6. **Restore:** Settings → Restore backup.

## 7. UI screens

- Home (sources + status: IP, FW, saves found)
- Source list (EA / curated list, refresh)
- Save picker (with backup indicator)
- Apply progress (per stage, % and log)
- Backups / Restore
- Settings (list server URL, EA fetch on/off, advanced identity edits off)

D-pad only, big focus states, text from the Apollo SDL2 UI kit.

## 8. Packaging & distribution

- Built with OpenOrbis; fake-signed PKG (`IV0000-…`), install via Package Installer.
- GPL-3.0 (Apollo fork) → source published.
- Title ID `ORDK00001` (placeholder), app name "Squad Manager".

## 9. Testing strategy

1. **PC unit tests (core):**
   - parse real DATA (PSPulse packs), assert T3DB offset 1136 and save name
   - recompute checksum → `rf verify` says valid
   - decode the live EA roster (dbMajor 598), patch, validate
   - corrupted-table fixtures must be rejected, not written
2. **Round-trip test:** export save via Apollo → patch → import → load in FC 27 on the PS4 (manual acceptance).
3. **Failure tests:** truncated DATA, wrong dbMajor, disk full, network down, save locked.
4. **Regression:** keep a corpus of real saves (yours) in a private test folder.

## 10. Milestones

- **M0 (design):** this document.
- **M1 (core library + CLI, PC):** `squadpatch` CLI: `verify`, `inspect`, `patch --save DATA (--db roster.bin|t3db.bin | --from-data DATA) [--out DATA]`. **DONE** — implemented in `src/` (C11: T3DB discovery, validation, RefPack decoder, patcher with checksum zeroing and BNRY rebuild); tests in `tests/run.sh` cross-checked with `rf verify`.
- **M2 (PS4 app skeleton):** Apollo fork boots, lists saves, backups, restores.
- **M3 (integrate):** fetch EA roster, patch, resign on console.
- **M4 (optional list server):** curated squads JSON + UI (no public list exists today).
- **M5 (advanced):** team identity edits (name/teamkits) behind a warning flag.

## 11. Open questions

- Does the FC 27 save T3DB schema match EA's PS4 roster `dbMajor` exactly, or does it need remapping?
- How reliably does `orbis_SaveMount` work on the user's firmware for this save type?
- Should the list server be a static GitHub-hosted JSON (recommended) or a PC backend?
- Distribution: keep identity edits unofficial/optional to avoid rights-holder issues?
