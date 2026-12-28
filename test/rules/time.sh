#!/bin/sh
# time.sh LOG "FIRST LAST" [KEYS] [MUSIC]: how long the passes of the original take, room by
# room, in MAME's 128K Spectrum. PINESY is the emulator, MONTY_ROMS the folder of its ROM sets.
: "${PINESY:=/Applications/Pinesy.app/Contents/MacOS/Pinesy}"
here=$(cd "$(dirname "$0")" && pwd); mkdir -p "$here/../../build/test"
w=$(mktemp -d "$here/../../build/test/run.XXXXXX")
MONTY_LOG=$1 MONTY_ROOMS=$2 MONTY_KEYS=${3:-0} MONTY_MUSIC=${4:-0} MONTY_TAP="$here/../../original/AUFMONTY.TAP" SDL_VIDEODRIVER=dummy \
timeout -k 5 100 "$PINESY" -- spec128 ${MONTY_ROMS:+-rompath "$MONTY_ROMS"} -video none -sound none -nothrottle -seconds_to_run 400 \
 -skip_gameinfo -noplugins -autoboot_script "$here/time.lua" -autoboot_delay 0 -cfg_directory "$w" -nvram_directory "$w" \
 -snapshot_directory "$w" > "$w/out" 2>&1
tail -4 "$w/out"; rm -r "$w"
