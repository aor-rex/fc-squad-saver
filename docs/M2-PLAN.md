# M2 Plan: FC Squad Saver on PS4 (Apollo fork)

Status: planned · 2026-12-23

## 1. Goal

A bootable PS4 homebrew app "FC Squad Saver" that:

- lists FC 27 saves on the HDD (save picker is mandatory),
- installs squad data from EA's live roster **or** a local squad file,
- backs up before writing, patches, resigns, verifies,
- can restore a backup.

Built as a fork of **Apollo Save Tool PS4** (GPL-3.0, C, SDL2, OpenOrbis),
reusing its save-mount, SFO and resign code, plus our portable C core from
`src/` (squadfile, refpack, patch).

## 2. Base and build

| Item | Plan |
|---|---|
| Base | `bucanero/apollo-ps4` (fork into our repo, keep GPL-3.0 + credits) |
| Toolchain | OpenOrbis PS4 Toolchain (`OO_PS4_TOOLCHAIN`) |
| Build | Apollo's `make`, producing a fake-signed PKG |
| Title ID | `FCSQ00001` (placeholder, unique homebrew ID) |
| Install | GoldHEN Package Installer (HDD) via FTP |
| Dev/test | PS4 at `192.168.100.17` (GoldHEN, FTP 2121) |

## 3. Code layout (inside the fork)

```
fc-squad-saver/
  core/            <- our portable C (squadfile.c, refpack.c, patch.c)
  source/
    menuSquad.c    <- new Apollo menu + screens
    squad_install.c<- orchestration: fetch/read, backup, mount, patch, resign, verify
    squad_backup.c <- backup/restore helpers
    squad_net.c    <- EA manifest fetch + list-server fetch (curl)
    squad_list.c   <- local squad-file discovery (/data/SquadSaver/...)
```

Apollo integration points:
- `menuMain.c` / `menu_actions.c`: add **FC Squad Saver** entry.
- `saves.c` (`orbis_SaveMount`) for RW mount of the chosen slot.
- `sfo.c` for `param.sfo` update after replacing files.
- `network.c` / curl usage for HTTPS.
- `sqlite.c`/`mxml.c` already in Apollo deps for list + manifest parsing.

### Concrete symbols found in the Apollo tree (verified)

- `include/menu.h`: `enum menu_screen_ids { MENU_MAIN_SCREEN, … MENU_DCVMC_SAVES, TOTAL_MENU_IDS }`
  → add `MENU_SQUAD_SAVER`, `MENU_SQUAD_SAVE_LIST`, `MENU_SQUAD_SOURCE`, `MENU_SQUAD_BACKUPS`
  before `TOTAL_MENU_IDS`.
- `source/menu_main.c`: the giant `switch (menu_id)` for screen draw/input
  (`case MENU_HDD_SAVES:` at lines ~225/272/339/628/644/649/1160) → add our cases
  alongside.
- `include/saves.h`: `int orbis_SaveMount(const save_entry_t *save, uint32_t mode, char* mountPath)`
  → use `ORBIS_SAVE_DATA_MOUNT_MODE_RDWR` for the chosen slot.
- `source/http.c`: `int http_download(const char* url, const char* filename, const char* local_dst, int show_progress)`
  → use for roster XML/bin and list-server JSON; needs `http_init()`/`http_end()`.
- Save metadata: `save_entry_t` from `saves.h` (title_id, dir_name, blocks, path, flags).
- Patches/zip helpers exist (`zip_util.c`) for packaged content.

### UI shape (important for effort estimate)

The main screen is a **shelf of “jars” (icons)**, not a text list:

- `source/draw.c` → `drawJars()` draws each icon with `drawJar(texture_index, x, y, label, alpha)`:
  Trophies, USB Saves, HDD Saves, Online DB/FTP, User Tools, Settings, About.
- `source/menu_main.c` → selecting a jar calls `SetMenu(menu_sel + 1);` (line ~679), i.e.
  **jar order is positional and must match the `menu_screen_ids` enum order**.
- Navigation: `move_selection_fwd/back(game_count, 1)` clamp `menu_sel` to the number of jars.

Consequences for the fork:
1. Add a new jar texture + coordinates (`jar_*_png_x/y`) and a `drawJar()` line.
2. Insert the matching `MENU_SQUAD_SAVER` in the enum at the **same position** as the jar
   (easiest: append the jar after About and insert the enum right after `MENU_CREDITS`).
3. Add the new `case MENU_SQUAD_SAVER:` branches in `menu_main.c` (draw + input).
4. Screens after the main menu (save picker, sources, backups) are ordinary list menus
   modelled on the existing HDD-saves list (`save_list`, `menu_sel`, `list_get_item`).

## 4. UI screens (D-pad only, Apollo SDL2 style)

1. **FC Squad Saver** (home)
   - `Install from EA roster`
   - `Install local squad file`
   - `Backups / Restore`
   - `Settings` (list server URL, EA fetch on/off)
2. **Save picker** (mandatory)
   - Rows: slot name (`Squads20261001202634`), size, modified date
   - Footer: free space, selected slot, "Backup will be created"
3. **Source picker**
   - EA latest (shows date/dbMajor after manifest fetch)
   - Local files found under `/data/SquadSaver/local/` (uploaded by FTP from PC)
4. **Apply** (progress + log)
   - download → decode → validate → backup → mount RW → write DATA/INDEX/NAME → update SFO → unmount → verify hash
5. **Done / error** with "Restore backup" shortcut on failure.
6. **Backups** list (timestamp, slot, size) → Restore.

## 5. Data locations on PS4

```
/data/SquadSaver/
  local/                 local squad files (DATA/INDEX/NAME[/sce_sys never touched])
  roster/                EA manifest cache + downloaded roster bin
  backups/<unix-ts>/<slot>/   DATA, INDEX, NAME, meta.txt
  settings.ini
  logs/squad-saver.log
```

## 6. Safety rules

- Never write without a successful backup + hash check.
- Preserve `sce_sys`; only DATA/INDEX/NAME are replaced (Apollo mount handles SFO).
- Refuse `dbMajor` mismatch unless the user explicitly overrides.
- Atomic-ish: write temp inside the mounted save, verify, then rename.
- Keep the last N backups (default 10), never delete the most recent.

## 7. Sources

- **v1:** EA `rosterupdate.xml` (PS4 entry) → roster bin.
- **v1:** local file set from the local folder.
- **v2:** list server JSON (schema in DESIGN.md 5.4) — optional.

## 8. Testing

1. Build + install on PS4, app opens, save list correct.
2. Backup a save → restore it → in-game load still works (no-op test).
3. Patch with a local squad file → load in FC 27 → verify squads changed.
4. Patch with EA roster → load → verify.
5. Failure cases: PS4 offline, bad file, wrong dbMajor, disk full, RPI/app closed mid-write.
6. Keep the original save backup on PC as a seed if anything bricks.

## 9. Milestones within M2

- M2.1 Fork Apollo, rebrand, add empty "FC Squad Saver" menu + build/install.
- M2.2 Save picker + backups/restore (no patching).
- M2.3 Local squad file install (core linked in).
- M2.4 EA roster fetch + install.
- M2.5 Polish: settings, logs, error screens, list server (v2).

## 10. Open questions

- Apollo's SDL2 menu code reuse: how much is menu-driven vs generic? (Inspect on fork.)
- Does `orbis_SaveMount` RW work on the user's firmware for CUSA57220? (Apollo already imported one successfully.)
- PS4 TLS: Apollo's curl has CA support? If not, ship a CA bundle like FPKGi+.

## 11. GitHub Actions for the PS4 package

Possible (Apollo itself builds its PKG in GitHub Actions: `.github/workflows/build.yml`
in the Apollo repo). The PS4 build needs:

1. **Toolchain:** download the OpenOrbis toolchain release (Apollo CI uses
   `illusion0001/OpenOrbis-PS4-Toolchain@0.0.1.416`).
2. **LLVM/clang + ld.lld** on the runner (Apollo CI installs LLVM 12; modern
   runners have clang/lld).
3. **Dependencies:** ~11 libraries built from source (Apollo CI clones each
   repo and builds it) - 20-40 min on a cold runner, seconds with caching.
4. **Our fork source committed** to this repo (the Apollo tree is currently
   local-only under `vendor/`), or a workflow that clones upstream Apollo and
   applies our patch file.
5. **Packaging tool:** PkgTool needs `DOTNET_SYSTEM_GLOBALIZATION_INVARIANT=1`
   and OpenSSL 1.1 on the runner (Ubuntu 22.04 ships libssl3; install
   libssl1.1 or use an older image).

Recommended split:

- `.github/workflows/core.yml` (added): builds + tests the portable C core on
  every push - fast, no PS4 deps.
- `ps4-pkg.yml` (deferred): **do not add until the app has been tested on the
  PS4.** Once the rebranded build is confirmed working on hardware, add it as a
  manual `workflow_dispatch` + tag trigger with cached toolchain/deps, uploading
  the PKG as an artifact. It also needs the fork source and custom UI committed
  to the repo first.
