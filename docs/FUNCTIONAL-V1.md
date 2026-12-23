# Functional v1 (in the fork)

Status: implemented, builds, **not yet tested on PS4 hardware**.

## What it does

The agreed flow, inside FC Squad Saver:

```
Main menu ──L1──▶ Squad Saver · Source
                     ├─ EA latest roster
                     └─ Local roster file
                          │ X
                          ▼
                  Squad Saver · Save
                     list of EA FC saves on the HDD
                          │ X
                          ▼
                  install into the selected save
```

- Save picker is mandatory: only the selected save is touched.
- Backup first: `DATA` is copied to `/data/SquadManager/backups/<epoch>/`
  before writing.
- Roster source:
  - **EA latest roster** - fetches EA's PS4 manifest, downloads the roster,
    decodes it (RefPack) and patches the save.
  - **Local roster file** - uses `/data/SquadManager/local/roster.bin`
    (drop a roster there over FTP when the console cannot reach EA).
- On success: "Squads installed!" with the in-game path
  (Customise → Profile → Load Squads).

## How to test on the PS4

1. Install the PKG (Package Installer → HDD).
2. Launch **FC Squad Saver**.
3. Put a roster in the local folder if needed:
   `curl -T squads_20261215_598_1_113284575.bin ftp://192.168.100.17:2121/data/SquadManager/local/roster.bin`
4. Press **L1** on the main menu.
5. Pick **Local roster file** → pick the FC 27 save → X.
6. Open FC 27 → Customise → Profile → Load Squads.

If something fails, the message shows the stage; the backup can be restored
from `/data/SquadManager/backups/`.

## Known limits

- Entry is L1 for now (custom UI comes later).
- EA direct fetch may fail TLS on the console (no CA bundle); the local folder is the
  reliable path.
- Only `CUSA57220` (FC 27) is recognised by the save filter.
