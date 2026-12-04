#!/usr/bin/env bash
# Run after WSL reboot: bash /mnt/f/ui/tools/wsl_verify.sh
set -euo pipefail

ROOT=/mnt/f/ui
BUILD=$ROOT/build-wsl
export DEBIAN_FRONTEND=noninteractive

echo "[cetus] installing Linux build dependencies"
sudo apt-get update -qq
sudo apt-get install -y -qq cmake ninja-build g++ libx11-dev libvulkan-dev \
    mesa-vulkan-drivers xvfb imagemagick x11-apps x11-utils procps

# The Windows DXC binary cannot understand /mnt/... paths, so use a wrapper.
DXC=/mnt/f/ui/tools/dxc-wsl.sh
chmod +x "$DXC"
if [ ! -x "$DXC" ]; then
    echo "[cetus] DXC wrapper not found at $DXC" >&2
    exit 1
fi

echo "[cetus] configuring (X11 + Vulkan only; D3D12/Metal are Windows/macOS-only)"
cmake -S "$ROOT" -B "$BUILD" -G Ninja \
    -DCMAKE_BUILD_TYPE=Debug \
    -DCETUS_DXC_EXECUTABLE="$DXC" \
    -DCETUS_BUILD_EXAMPLES=ON \
    -DCETUS_BUILD_TESTS=ON

cmake --build "$BUILD"
ctest --test-dir "$BUILD" --output-on-failure

echo "[cetus] starting Xvfb and running the UI demo through X11"
pkill Xvfb 2>/dev/null || true
Xvfb :99 -screen 0 1400x900x24 >/tmp/cetus-xvfb.log 2>&1 &
sleep 2
export DISPLAY=:99

# Capture the application window itself; root-window captures stay black under Xvfb.
"$BUILD/cetus_example_ui" vulkan > /tmp/cetus-x11.log 2>&1 &
pid=$!
sleep 5
wid=$(xwininfo -root -tree | grep -i 'Cetus UI' | head -1 | awk '{print $1}')
if [ -n "$wid" ]; then
    xwd -id "$wid" -silent > /tmp/cetus-win.xwd
    convert /tmp/cetus-win.xwd "$BUILD/ui_x11.png"
fi
kill -9 "$pid" 2>/dev/null || true
wait "$pid" 2>/dev/null || true
cat /tmp/cetus-x11.log
echo "[cetus] screenshot: $BUILD/ui_x11.png"

echo "[cetus] running UI demo through Wayland (weston headless)"
mkdir -p /tmp/wlrun && chmod 700 /tmp/wlrun
export XDG_RUNTIME_DIR=/tmp/wlrun
pkill -x weston 2>/dev/null || true
weston --backend=headless-backend.so --socket=wayland-9 --width=1280 --height=800 \
    >/tmp/cetus-weston.log 2>&1 &
sleep 3
export WAYLAND_DISPLAY=wayland-9
timeout 5 "$BUILD/cetus_example_ui" vulkan > /tmp/cetus-wayland.log 2>&1 || true
cat /tmp/cetus-wayland.log
echo "[cetus] Wayland demo finished"
