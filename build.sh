#!/usr/bin/env bash
# Cross-compiles GTAndroidLink.asi with Zig (no Visual Studio needed).
set -euo pipefail
cd "$(dirname "$0")"

mkdir -p build

# The version resource: Windows Explorer shows it, and Palm reads it - a file
# Palm did not install itself is shown with the version it states here.
python3 -m ziglang rc /fo build/version.res src/version.rc

python3 -m ziglang c++ \
  -target x86_64-windows-gnu \
  -std=c++17 -Oz -shared -s \
  -o GTAndroidLink.asi \
  src/main.cpp src/notifications.cpp src/reply.cpp src/ui.cpp src/util.cpp \
  -I SDK/inc -I src \
  SDK/lib/ViceHook.lib \
  -lole32 -loleaut32 -lshell32 -luser32 -lkernel32 -ladvapi32 \
  build/version.res

echo "Built GTAndroidLink.asi"
