#!/usr/bin/env bash
# Builds build/gbsystem1.gb. Downloads GBDK-2020 on first run.
set -euo pipefail
cd "$(dirname "$0")"

GBDK_VERSION=4.3.0
GBDK="${GBDK_HOME:-$(pwd)/../.tools/gbdk}"

if [ ! -x "$GBDK/bin/lcc" ]; then
  echo "Fetching GBDK-2020 $GBDK_VERSION..."
  mkdir -p "$(dirname "$GBDK")"
  curl -sSL "https://github.com/gbdk-2020/gbdk-2020/releases/download/$GBDK_VERSION/gbdk-linux64.tar.gz" \
    | tar xz -C "$(dirname "$GBDK")"
fi

node tools/gen_assets.mjs
mkdir -p build

# MBC5 + RAM + battery (0x1B), 4 x 8 KB SRAM banks = 32 KB "floppy"
"$GBDK/bin/lcc" -Wa-l -Wl-m -Wl-j \
  -Wm-yt0x1B -Wm-ya4 -Wm-yn"GBSYSTEM1" \
  -o build/gbsystem1.gb src/*.c

echo "Built build/gbsystem1.gb ($(stat -c %s build/gbsystem1.gb) bytes)"
