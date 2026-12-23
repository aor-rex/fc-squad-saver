# Feature Draft (v2 ideas)

Status: draft · 2026-12-23 · not scheduled

## 1. Support older EA FC games

Goal: pick a game (FC 27, FC 26, FC 25 …) and manage its squads too.

- Each game has its own save title IDs on PS4 (e.g. FC 27 = `CUSA57220`) and
  its own T3DB schema version. Build a per-game adapter table:
  `{ name, saveTitleIds[], dataFormat, rosterManifest, editorUrl }`.
- Core already takes any DATA that passes the layout rules; the adapter only
  supplies discovery (which savedata dirs belong to the game) and the
  roster source.
- RosterForge already documents `--game fc26`; older games need their own
  manifest/format checks.
- Risk: schema drift between games; verify each game's DATA with
  `squadpatch verify` before offering it.
- Milestone: M6.

### What exists per game (researched 2026-12-23)

| Game | PS4 title IDs seen | Squad source available | Notes |
|---|---|---|---|
| FC 27 | `CUSA57220` | EA manifest (live, db 598) + PSPulse packs | current target |
| FC 26 | (detect via appmeta) | **EA manifest live** (`eafc26.content...`, db 502, verified today); RosterForge supports `--game fc26` | best candidate for the second supported game |
| FC 25 | `CUSA46399` (EUR), `CUSA46398` (US) | Community packs (BlackArch/PSPulse), Apollo save DB | squad files reportedly CUSA-independent |
| FC 24 | `CUSA40325` | Apollo save DB + community packs | |
| FIFA 23 | `CUSA31875` | Apollo save DB (Settings + Squads) + community packs | oldest; format checks needed |

Older games' EA manifests may be offline; community squad files and the
Apollo save DB remain. Each game needs its own save title IDs, a format
verify pass, and a roster/local-file source decision.

### Refined source picker (per game)

When a game is detected on the PS4, the app shows a single list of squad
sources for *that* game, each with a provenance label:

```
EA FC 26 · v1.05 (CUSA...)
  ▸ EA update        db 502 · 2026-12-23        [official]
  ▸ PSPulse          db 502 · 2026-12-10        [community · verified]
  ▸ Xplains          db 501 · 2026-10-11        [community · fan-made]
```

Every row carries: `kind` (ea | community), `author`, `date`, `dbMajor`
(or game version), `size`, source URL and a verified SHA-256 when known.

- **EA rows** come from the live manifest (only where EA still serves the
  game: FC 27/26 verified; FC 25/24 to be checked; FIFA 23 dead since
  2025-10-30).
- **Community rows** come from the list server / Apollo save DB / local
  local folder, with the author's name and the file's date so the user can judge
  freshness.
- **Compatibility badge:** compare the entry's `dbMajor` with the save's
  schema (and the installed game version from `param.sfo`) and show
  `match` / `older` / `unknown` before the user picks one.
- Selection order: **game → source (EA/community) → target save slot →
  apply**. The save picker stays mandatory.

Extended list-server item schema:

```json
{
  "game": "fc26",
  "kind": "community",
  "author": "PSPulse",
  "date": "2026-12-10",
  "dbMajor": 502,
  "title": "PSPulse 2026-12-10",
  "files": { "DATA": "https://…", "INDEX": "https://…", "NAME": "https://…" },
  "sha256": { "DATA": "…" }
}
```

## 2. In-app update

Goal: "Update available" → download the new PKG → install without a PC.

- Pattern proven by FPKGi+ / SSPI: the app checks a GitHub release (JSON),
  downloads the PKG to `/data/pkg`, then asks the system package installer
  to install it (GoldHEN BGFT / `sceBgftServiceInt`), then restarts.
- Needs: a release JSON on our GitHub repo, semver compare, progress UI,
  and a failure path (keep current version).
- Risk: self-replacement while running; FPKGi+ solves it with a background
  service. Start simple: download + install + tell the user to relaunch.
- Milestone: M7.

## 3. EA icon / branding

Goal: recognisable icon.

- We can draw an "EA FC"-inspired icon (colours/shape), but using EA's actual
  logo/wordmark is a trademark issue for a public release.
- Proposal: original icon (football + save disk + squad grid), maybe an
  optional user-supplied icon. Keep "not affiliated with EA" in the app.
- Milestone: with M2 polish.

## 4. Detect installed EA games + versions, choose update

Goal: on launch show "FC 27 v1.07 (CUSA57220) found" and let the user pick
which game/patch to manage.

- Read `/user/appmeta/<TITLEID>/param.sfo` over the save-data APIs
  (TITLE, VERSION, ATTRIBUTE/APP_TYPE) to detect installed games and versions.
- Map title IDs to game names with a small built-in table (extendable).
- "Which update to download" = the squad/roster source picker filtered by the
  detected game + version compatibility (`dbMajor` check already designed).
- Milestone: M6.

## 5. EA FC-style background

Goal: the app looks like it belongs in the FC universe.

- SDL2 background art (original design: pitch lines, gradient, glass cards),
  drawn behind the jar/menu UI. Apollo already supports a custom background
  (`background_uri`), so this can be a bundled asset first, custom rendering
  later.
- Milestone: M2 polish.

## 6. Completion toast/modal

Goal: clear feedback.

- Toast: "Squads installed in <slot> · 42.3 MB · 1m 12s".
- Error modal with the exact stage + code and a "Restore backup" button.
- Apollo already has `show_message()` dialogs to build on.
- Milestone: M3.

## 7. Changelog + release notes on first open

Goal: after an update, show "What's new" once.

- Store `last_seen_version` in `settings.ini`; on launch compare with the
  app version; if newer, show a dismissible modal with the changelog
  (bundled CHANGELOG.md rendered as plain text, or a small JSON).
- Milestone: M7 with in-app update.

## Priority proposal

1. M3 core install flow (EA roster + local file + save picker + backup)
2. M2 polish: background, icon, completion modal
3. M6 multi-game support + installed-game detection
4. M7 in-app update + changelog modal
