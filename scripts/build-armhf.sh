#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
test -f ports/CMakeLists.txt
export DEBIAN_FRONTEND=noninteractive
dpkg --add-architecture armhf
apt-get update
apt-get install -y --no-install-recommends ca-certificates gcc-arm-linux-gnueabihf binutils-arm-linux-gnueabihf libsdl2-dev:armhf ninja-build python3 python3-pip file git
python3 -m pip install --no-cache-dir 'cmake==3.31.6'
git config --global --add safe.directory "$PWD"
export PKG_CONFIG_LIBDIR=/usr/lib/arm-linux-gnueabihf/pkgconfig:/usr/share/pkgconfig
unset PKG_CONFIG_PATH
cmake -S ports -B build-armhf -G Ninja \
  -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=armv7l \
  -DCMAKE_C_COMPILER=arm-linux-gnueabihf-gcc \
  -DCMAKE_C_FLAGS='-O3 -mcpu=cortex-a35 -mfpu=neon-fp-armv8 -mfloat-abi=hard' \
  -DCMAKE_BUILD_TYPE=Release -DMVC2_SDL3=OFF -DMVC2_NETPLAY=OFF -DMVC2_OSC=OFF \
  -DCMAKE_FIND_ROOT_PATH=/usr/arm-linux-gnueabihf \
  -DCMAKE_FIND_ROOT_PATH_MODE_PROGRAM=NEVER \
  -DSDL2_DIR=/usr/lib/arm-linux-gnueabihf/cmake/SDL2
cmake --build build-armhf --parallel 2
mkdir -p dist-armhf
cmake --install build-armhf --prefix "$PWD/dist-armhf"
for exe in mvc2 mvc2dc; do
  file "dist-armhf/$exe" | tee -a dist-armhf/ABI.txt
  arm-linux-gnueabihf-readelf -h -l -d -V "dist-armhf/$exe" >> dist-armhf/ABI.txt
  arm-linux-gnueabihf-readelf -h "dist-armhf/$exe" | grep -q 'Machine:.*ARM'
done
cp -L /usr/lib/arm-linux-gnueabihf/libSDL2-2.0.so.0 dist-armhf/
cp LICENSE dist-armhf/LICENSE
cp NOTICE.md dist-armhf/NOTICE.md
cp ports/NOTICE.md dist-armhf/NOTICE-ports.md
cp scripts/run-mvc2.sh dist-armhf/
cat > dist-armhf/mvc2.cfg <<'CFG'
mode = dc
dc = disc
scale = aspect
fullscreen = desktop
renderer = soft
render = fast+half
unlock = all
CFG
mkdir -p dist-armhf/disc
printf 'Coloque seu CHD USA aqui.\n' > dist-armhf/disc/LEIA-ME.txt
