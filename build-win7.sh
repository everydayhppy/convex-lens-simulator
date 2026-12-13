#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

CC=x86_64-w64-mingw32-gcc
WINDRES=x86_64-w64-mingw32-windres

mkdir -p build
(cd src && "$WINDRES" app.rc -O coff -o ../build/app_res.o)
"$CC" -O2 -Wall -Wextra -mwindows -static \
  -DWINVER=0x0601 -D_WIN32_WINNT=0x0601 -D_WIN32_IE=0x0800 \
  -finput-charset=UTF-8 -fwide-exec-charset=UTF-16LE \
  -o build/ConvexLens-win7.exe src/main.c build/app_res.o -lgdi32 -luser32 -lm

echo "Built: build/ConvexLens-win7.exe"
