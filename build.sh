#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

CC=x86_64-w64-mingw32-gcc
WINDRES=x86_64-w64-mingw32-windres

mkdir -p build
(cd src && "$WINDRES" app.rc -O coff -o ../build/app_res.o)
"$CC" -O2 -Wall -Wextra -mwindows -static \
  -finput-charset=UTF-8 -fwide-exec-charset=UTF-16LE \
  -o build/ConvexLens.exe src/main.c build/app_res.o -lgdi32 -luser32 -lm

echo "Built: build/ConvexLens.exe"
