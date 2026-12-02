#!/usr/bin/env bash
set -euo pipefail

RUN_AFTER=0
ARGS=()

for arg in "$@"; do
  if [ "$arg" = "--run" ]; then
    RUN_AFTER=1
  else
    ARGS+=("$arg")
  fi
done

if [ "${#ARGS[@]}" -lt 2 ]; then
  echo "Usage: $0 <serial_device> <file.bas> [char_delay_sec] [line_delay_sec] [--run]"
  echo "Example: $0 /dev/rfcomm0 star_dodger.bas --run"
  exit 1
fi

DEV="${ARGS[0]}"
FILE="${ARGS[1]}"
CHAR_DELAY="${ARGS[2]:-0.03}"
LINE_DELAY="${ARGS[3]:-0.03}"

if [ ! -e "$DEV" ]; then
  echo "Error: Serial device $DEV not found. Run: sudo rfcomm bind 0 00:25:03:D0:2D:0F 1"
  exit 1
fi

if [ ! -f "$FILE" ]; then
  echo "Error: File $FILE not found."
  exit 1
fi

stty -F "$DEV" 9600 raw -echo

python3 - "$DEV" "$FILE" "$CHAR_DELAY" "$LINE_DELAY" "$RUN_AFTER" << 'PYEOF'
import sys, time

dev = sys.argv[1]
path = sys.argv[2]
char_delay = float(sys.argv[3])
line_delay = float(sys.argv[4])
run_after = int(sys.argv[5]) == 1

with open(path, "r", encoding="ascii", errors="ignore") as f:
    lines = [l.rstrip("\r\n") for l in f if l.strip()]

total = len(lines)
start = time.time()

with open(dev, "wb", buffering=0) as out:
    # 1. Stop any running program (Ctrl+Break = 0x03) & clear RAM (NEW = 0x0E)
    print("Stopping running program and clearing BASIC memory (NEW)...")
    out.write(b"\x03")
    time.sleep(0.25)
    out.write(b"\x0e")
    time.sleep(0.45)

    # 2. Stream lines
    print(f"Sending {path} ({total} lines) at {char_delay*1000:.0f}ms/char, {line_delay*1000:.0f}ms/line...")
    for idx, line in enumerate(lines, 1):
        print(f"[{idx}/{total}] {line}")
        for ch in line:
            out.write(ch.encode("ascii"))
            time.sleep(char_delay)
        out.write(b"\r")
        time.sleep(line_delay)

    # 3. Auto-run via F2 (0x12) if --run was passed
    if run_after:
        print("Starting program (F2 / RUN)...")
        time.sleep(0.2)
        out.write(b"\x12")

elapsed = time.time() - start
print(f"Done in {elapsed:.1f}s!")
PYEOF
