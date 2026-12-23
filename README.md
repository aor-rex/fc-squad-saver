# FC Squad Saver

On-console squad manager for EA FC 27 on a jailbroken PS4: fetch EA's live
roster (or a local squad file), pick the save slot to overwrite, and let the
app patch + resign it. See `docs/DESIGN.md` for the full design.

## Layout

```
docs/DESIGN.md      design spec (v0.2)
src/                portable C core (no PS4 headers) + CLI
  squadfile.c       DATA container parsing/validation (T3DB discovery, BNRY)
  refpack.c         EA RefPack decoder
  patch.c           rebuild DATA with a new T3DB body
  main.c            squadpatch CLI
tests/run.sh        synthetic + real-save tests, rf cross-check
```

## PC core (M1)

```sh
make            # builds bin/squadpatch
make test       # runs tests/run.sh
```

```
squadpatch verify  <DATA>
squadpatch inspect <DATA>
squadpatch patch --save <DATA> (--db <roster.bin|t3db.bin> | --from-data <DATA>) [--out <path>]
```

`--db` accepts either a raw T3DB body or an EA RefPack roster stream
(e.g. `squads_20261215_598_1_113284575.bin`). The patched DATA keeps the
save's header, zeroes the checksum (the game accepts that) and rebuilds the
BNRY trailer.

## Status

- M0 design: done (`docs/DESIGN.md`)
- M1 PC core + CLI: done, tested against real PSPulse DATA and cross-checked
  with RosterForge's `rf verify`
- M2+ (PS4 Apollo fork, on-console UI): not started
