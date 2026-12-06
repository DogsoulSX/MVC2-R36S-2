#!/bin/bash
cd "$(dirname "$0")/mvc2" || exit 1
exec >gpu-probe-log.txt 2>&1
export LD_LIBRARY_PATH="$PWD/libs:$PWD:/usr/lib32"
chmod +x ./gpu-probe
for mode in gles vulkan; do
 echo "=== ARMHF $mode ==="
 timeout 25 ./gpu-probe "$mode"
 echo "exit=$?"
done
