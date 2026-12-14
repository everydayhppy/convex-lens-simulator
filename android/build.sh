#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"

BT="$PWD/toolchain/android-14"
PLATFORM="$PWD/toolchain/android-35/android.jar"
ECJ="$PWD/toolchain/ecj.jar:$PWD/toolchain/ecj-batch.jar"
OUT="$PWD/build"
SRC="$PWD/app/src/main"

rm -rf "$OUT/classes" "$OUT/dex" "$OUT/res.zip" "$OUT/unsigned.apk" "$OUT/aligned.apk" "$OUT/ConvexLens-v1.3.1-android.apk"
mkdir -p "$OUT/classes" "$OUT/dex"

echo "[1/5] aapt2 compile/link"
"$BT/aapt2" compile --dir "$SRC/res" -o "$OUT/res.zip"
"$BT/aapt2" link -o "$OUT/unsigned.apk" -I "$PLATFORM" \
  --manifest "$SRC/AndroidManifest.xml" -A "$SRC/assets" \
  --min-sdk-version 21 --target-sdk-version 34 \
  --version-code 1031 --version-name v1.3.1 "$OUT/res.zip"

echo "[2/5] compile Java"
java -cp "$ECJ" org.eclipse.jdt.internal.compiler.batch.Main \
  -source 8 -target 8 -nowarn -cp "$PLATFORM" -d "$OUT/classes" \
  "$SRC/java/cc/yefield/convexlens/MainActivity.java"

echo "[3/5] d8"
CLASSES=$(find "$OUT/classes" -name '*.class' | sort)
"$BT/d8" --lib "$PLATFORM" --min-api 21 --output "$OUT/dex" $CLASSES

echo "[4/5] package + zipalign"
python3 - "$OUT/unsigned.apk" "$OUT/dex/classes.dex" <<'PY'
import sys, zipfile
apk, dex = sys.argv[1], sys.argv[2]
with zipfile.ZipFile(apk, 'a', zipfile.ZIP_DEFLATED) as z:
    z.write(dex, 'classes.dex')
PY
"$BT/zipalign" -f 4 "$OUT/unsigned.apk" "$OUT/aligned.apk"

echo "[5/5] sign"
KS="$PWD/keystore/convexlens.jks"
if [ ! -f "$KS" ]; then
  mkdir -p "$PWD/keystore"
  keytool -genkeypair -keystore "$KS" -storepass convexlens -alias convexlens \
    -keypass convexlens -keyalg RSA -keysize 2048 -validity 10000 \
    -dname "CN=ConvexLens, OU=Yefield, O=Yefield, L=Wuhan, ST=Hubei, C=CN" >/dev/null 2>&1
fi
"$BT/apksigner" sign --ks "$KS" --ks-pass pass:convexlens --key-pass pass:convexlens \
  --out "$OUT/ConvexLens-v1.3.1-android.apk" "$OUT/aligned.apk"
"$BT/apksigner" verify --verbose "$OUT/ConvexLens-v1.3.1-android.apk" | head -8
ls -lh "$OUT/ConvexLens-v1.3.1-android.apk"
