#!/bin/bash
# Builds RC Pad without Gradle: javac -> d8 -> aapt2 -> zipalign -> apksigner.
# Needs the Android command line tools (build-tools 34, platform android-34) and a JDK.
# Usage: ./build.sh            -> build/rcpad.apk
#        ./build.sh install    -> also adb install it on the connected phone
set -euo pipefail
cd "$(dirname "$0")"

SDK="${ANDROID_HOME:-/opt/homebrew/share/android-commandlinetools}"
BT="$SDK/build-tools/34.0.0"
JAR="$SDK/platforms/android-34/android.jar"
KEY="$HOME/.android/debug.keystore"

rm -rf build && mkdir -p build/classes build/dex

javac -source 1.8 -target 1.8 -Xlint:-options -encoding UTF-8 \
  -bootclasspath "$JAR:$BT/core-lambda-stubs.jar" -d build/classes $(find src -name '*.java')
"$BT/d8" --lib "$JAR" --min-api 23 --output build/dex $(find build/classes -name '*.class')
"$BT/aapt2" link -o build/unsigned.apk -I "$JAR" --manifest AndroidManifest.xml \
  --min-sdk-version 23 --target-sdk-version 34
(cd build/dex && zip -q ../unsigned.apk classes.dex)
"$BT/zipalign" -f 4 build/unsigned.apk build/aligned.apk

if [ ! -f "$KEY" ]; then
  keytool -genkeypair -keystore "$KEY" -storepass android -keypass android -alias androiddebugkey \
    -dname "CN=Android Debug,O=Android,C=US" -keyalg RSA -validity 10000
fi
"$BT/apksigner" sign --ks "$KEY" --ks-pass pass:android --key-pass pass:android \
  --out build/rcpad.apk build/aligned.apk
echo "built: $(pwd)/build/rcpad.apk"

if [ "${1:-}" = "install" ]; then
  adb install -r build/rcpad.apk
fi
