#!/bin/bash
cd "$(dirname "$0")/mvc2" || exit 1
exec >gles1-probe-log.txt 2>&1
export LD_LIBRARY_PATH="$PWD/libs:$PWD:/usr/lib32"
chmod +x gles1-probe
 timeout 30 /lib/ld-linux-armhf.so.3 ./gles1-probe
 echo "exit=$?"
