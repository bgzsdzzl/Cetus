#!/usr/bin/env bash
# WSL wrapper: translate /mnt/... paths to Windows paths before invoking dxc.exe.
set -e
args=()
for arg in "$@"; do
    case "$arg" in
        /mnt/*) args+=("$(wslpath -w "$arg")") ;;
        *)      args+=("$arg") ;;
    esac
done
exec /mnt/c/VulkanSDK/1.4.341.1/Bin/dxc.exe "${args[@]}"
