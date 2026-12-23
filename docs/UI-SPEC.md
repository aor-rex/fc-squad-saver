# UI Spec: FC Squad Saver (custom UI)

Status: draft · 2026-12-23

This is a **full replacement** of Apollo's shelf/jar interface, not a reskin.
Apollo's plumbing (save mount, SFO, HTTP, fonts, controller input) stays;
its menu/draw layer is removed.

## Visual language

- **Background:** dark vertical gradient (#0b1020 → #121a2e) with faint pitch
  lines and a soft vignette; optional EA FC-style blurred art panel.
- **Cards:** rounded rectangles (12 px radius), 1 px border (#2a3350), subtle
  shadow; focused card lifts 4 px and gets a 2 px accent border + glow.
- **Accent:** electric green (#00d97e) for primary actions, EA blue (#1e88e5)
  for official, amber (#f2a93b) for community/fan-made, red (#e05c6a) errors.
- **Type:** the bundled Adonais font; sizes 22 (title), 17 (list), 14 (meta).
- **Motion:** 120–180 ms fades/slides only (software renderer friendly).
- **Input hints:** bottom footer, `✕ Select · ○ Back · △ Details · L1/R1 Tab`.

## Screens

### 1. Home

```
┌──────────────────────────────────────────────────────────────┐
│  FC SQUAD SAVER                                  192.168.…  │
│                                                              │
│  ┌─────────┐  ┌─────────┐  ┌─────────┐                       │
│  │  FC 27  │  │  FC 26  │  │  FC 25  │   game cards           │
│  │  v1.07  │  │  v1.05  │  │  …      │                        │
│  └─────────┘  └─────────┘  └─────────┘                       │
│                                                              │
│  [ Backups ]   [ Settings ]                                  │
└──────────────────────────────────────────────────────────────┘
```

- One card per **installed** EA game detected from appmeta (`TITLE`,
  `VERSION`), with cover art when known, title ID in the meta line.
- Empty state: "No EA FC games found on this console".
- Focus starts on the first card.

### 2. Sources (per game)

```
┌──────────────────────────────────────────────────────────────┐
│  ← FC 27 · v1.07                                   2 sources │
│                                                              │
│  ▸ EA update        db 598 · 2026-12-15     ● official       │
│  ▸ PSPulse          db 598 · 2026-12-10     ● verified       │
│  ▸ BlackArch        db 597 · 2026-10-01     ● fan-made       │
│                                                              │
│  Compatibility: ✓ matches your save (db 598)                 │
└──────────────────────────────────────────────────────────────┘
```

- Row fields: name, `dbMajor`/game version, date, badge
  (`official` / `verified` / `fan-made`), size on the details line.
- `△ Details`: URL, SHA-256, author, notes.
- EA rows hidden when the manifest is unreachable; community rows hidden
  when the list is empty.
- If the selected source is incompatible: amber warning + "Install anyway".

### 3. Save picker (mandatory)

```
┌──────────────────────────────────────────────────────────────┐
│  ← Choose save to overwrite                                  │
│                                                              │
│  ▸ Squads20261001202634     10 MB   Oct 1   [current]        │
│  ▸ Squads20260915180012      9 MB   Sep 15                    │
│                                                              │
│  Free space: 12.4 GB                                         │
│  ! A backup is created automatically before writing.          │
└──────────────────────────────────────────────────────────────┘
```

- Only saves for the selected game (by title IDs).
- Confirm dialog: "Overwrite <slot>? A backup keeps the old squads."

### 4. Apply (progress)

```
┌──────────────────────────────────────────────────────────────┐
│  Installing PSPulse 2026-12-10 → Squads20261001202634         │
│                                                              │
│  ✓ downloading roster                         100%           │
│  ✓ verifying database                            ok          │
│  ✓ backing up save                   /data/SquadManager/…    │
│  ▸ patching DATA                              ███████░ 72%   │
│    resigning                                                 │
│                                                              │
│  Speed 18.2 MB/s · 42 MB left · Cancel with ○                 │
└──────────────────────────────────────────────────────────────┘
```

- Stages: download → verify → backup → mount → patch → resign → verify.
- Cancelling before `mount` is always safe; after `mount` only at stage
  boundaries.

### 5. Done / Error modal

- Success: "Squads installed in <slot>" + hint "FC 27 → Customise →
  Profile → Load Squads", buttons `OK` / `Restore backup`.
- Error: red header with stage + code and plain-language hint; buttons
  `Restore backup` / `Close`.

### 6. Backups

```
┌──────────────────────────────────────────────────────────────┐
│  ← Backups                                           10 used  │
│  ▸ 2026-12-23 14:02  FC 27  Squads…2634   10 MB               │
│  ▸ 2026-12-22 20:11  FC 27  Squads…2634   10 MB               │
└──────────────────────────────────────────────────────────────┘
```

- `✕ Restore`, `△ Details`, `□ Delete` (never the newest backup).
- Auto-prune keeps the last 10 per game.

### 7. Settings

- List server URL, EA fetch on/off, auto-prune count, theme accent,
  "About" with version + credits (Apollo, OpenOrbis, EA disclaimer).

## Widgets

| Widget | Use |
|---|---|
| `card` | game tiles, source tiles (focusable) |
| `row` | list entries with badge + meta |
| `badge` | official / verified / fan-made / incompatible |
| `stageBar` | apply progress stages |
| `modal` | confirm / done / error |
| `toast` | non-blocking "Backup created", "Copied 2 files" |

## Implementation notes

- All drawing through SDL_Renderer primitives + the existing TTF font
  renderer (`ttf_render.c`). No new shader stack.
- Focus engine is a simple 2-D matrix per screen: `up/down` rows,
  `left/right` within a row.
- Keep a `screen_stack` with per-screen state structs; no globals beyond the
  app state struct.
- Text clipping/ellipsis helper for long titles.
- Screens are pure draw+input functions fed by an app state; so they can be
  unit-tested with fake state on PC where possible.
