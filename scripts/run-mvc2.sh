#!/bin/sh
cd "$(dirname "$0")" || exit 1
exec > log.txt 2>&1
export MVC2_RDTHREADS=4
export LD_LIBRARY_PATH="$PWD${LD_LIBRARY_PATH:+:$LD_LIBRARY_PATH}"
uname -a
if [ ! -e /lib/ld-linux-armhf.so.3 ]; then
  echo 'Loader ARMHF ausente; este sistema precisa de runtime ARMHF compatível.'
  exit 1
fi
chmod +x ./mvc2dc
exec ./mvc2dc
