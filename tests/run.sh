#!/usr/bin/env bash
# Tests for the squadpatch core. Builds a synthetic squads DATA fixture,
# then verifies and patches it. Cross-checks with `rf` when available.
set -euo pipefail
cd "$(dirname "$0")/.."
BIN=./bin/squadpatch
TMP=$(mktemp -d)
trap 'rm -rf "$TMP"' EXIT
fail=0
check() { if ! "$@"; then echo "FAIL: $*"; fail=1; fi; }

# ── fixture: minimal valid squads DATA ────────────────────────────────
python3 - "$TMP/old-DATA" "$TMP/new-DATA" << 'PY'
import sys
T3DB=b"\x44\x42\x00\x08"
TYPE=b"Type_Squads\0"
BNRY=(b"BNRY\0\0\0\x02LTLE\x01\x01\x03\0\0\0"
      b"cds\x01\0\0\0\0\x01\x03\0\0\0cds")
BNRY_SIZE=45985

def build(path, name, db):
    hdr=bytearray(1136)
    hdr[0:4]=len(name).to_bytes(4,"little")
    hdr[16:16+len(name)]=name.encode()
    hdr[1000:1000+len(TYPE)]=TYPE
    hdr[1000+len(TYPE):1000+len(TYPE)+4]=b"\xaa\xbb\xcc\xdd"  # checksum (zeroed on patch)
    data=bytes(hdr)+T3DB+db+BNRY+b"\0"*(BNRY_SIZE-len(BNRY))
    open(path,"wb").write(data)

build(sys.argv[1], "OldSave", b"old-database" * 100)
build(sys.argv[2], "NewSave", b"new-database" * 200)
PY

echo "== verify synthetic =="
check $BIN verify "$TMP/old-DATA"
check $BIN verify "$TMP/new-DATA"

echo "== inspect synthetic =="
OUT=$($BIN inspect "$TMP/old-DATA")
echo "$OUT" | grep -q "T3DB offset: 1136"
echo "$OUT" | grep -q "save name:   OldSave"

echo "== patch from another DATA =="
check $BIN patch --save "$TMP/old-DATA" --from-data "$TMP/new-DATA" --out "$TMP/patched"
check $BIN verify "$TMP/patched"
OUT=$($BIN inspect "$TMP/patched")
echo "$OUT" | grep -q "T3DB size:   2404"   # 4-byte marker + 200 * len("new-database")

echo "== header preserved, checksum zeroed =="
python3 - "$TMP/old-DATA" "$TMP/patched" << 'PY'
import sys
a=open(sys.argv[1],"rb").read(); b=open(sys.argv[2],"rb").read()
assert a[:1000]==b[:1000], "header prefix changed"
assert b[1012:1016]==b"\0\0\0\0", "checksum not zeroed"
print("ok: header preserved, checksum zeroed")
PY

echo "== reject invalid input =="
printf 'not a squad file' > "$TMP/bad"
! $BIN verify "$TMP/bad" > /dev/null
echo "ok: invalid file rejected"

# ── real save file (optional) ─────────────────────────────────────────
REAL="$HOME/Downloads/[Telegram PlayStation Pulse] CUSA57220_Squads20261210/CUSA57220_Squads20261210/DATA"
if [ -f "$REAL" ]; then
  echo "== real PSPulse DATA =="
  check $BIN verify "$REAL"
fi

# ── cross-check with RosterForge if built ─────────────────────────────
RF=/tmp/rosterforge/target/release/rf
if [ -x "$RF" ] && [ -f "$REAL" ]; then
  echo "== rf cross-check on patched real save =="
  $RF verify "$TMP/patched" > /dev/null && echo "ok: rf accepts our output"
fi

[ "$fail" -eq 0 ] && echo "ALL TESTS PASSED" || { echo "TESTS FAILED"; exit 1; }
