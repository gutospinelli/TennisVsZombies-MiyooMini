#!/bin/sh
export LD_LIBRARY_PATH="/mnt/SDCARD/.tmp_update/lib:/usr/lib:/lib:$LD_LIBRARY_PATH"
cd "$(dirname "$0")"
./TennisVsZombies
