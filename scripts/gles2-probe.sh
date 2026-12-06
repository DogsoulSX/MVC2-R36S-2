#!/bin/bash
cd "$(dirname "$0")/mvc2" || exit 1
exec >gles2-probe-log.txt 2>&1
export LD_LIBRARY_PATH="$PWD/libs:$PWD:/usr/lib32"
chmod +x gles2-probe
 timeout 30 /lib/ld-linux-armhf.so.3 ./gles2-probe
 echo "exit=$?"
