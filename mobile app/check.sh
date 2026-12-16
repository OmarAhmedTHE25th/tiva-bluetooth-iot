#!/usr/bin/env bash
# JDK 17 on PATH, Android SDK platform 35. Build tools 35 and zip for the optional APK.
set -eu
cd "$(dirname "$0")"
jar="${ANDROID_JAR:-${ANDROID_HOME:-}/platforms/android-35/android.jar}"
[ -f "$jar" ] || { echo "Set ANDROID_HOME or ANDROID_JAR"; exit 1; }
p=app/src/main/java/com/tivahome/bluetooth
out=$(mktemp -d)
mkdir "$out/classes" "$out/tests"
javac --release 8 -cp "$jar" -d "$out/classes" "$p"/*.java
javac --release 8 -cp "$out/classes:$jar" -d "$out/tests" tests/*.java
java -cp "$out/tests:$out/classes" ProtocolTest
java -cp "$out/tests:$out/classes:$jar" com.tivahome.bluetooth.ConnectionTest
if [ "${1:-}" = apk ]; then
  export PATH="${ANDROID_HOME:-}/build-tools/35.0.0:$PATH"
  aapt2 link -I "$jar" --manifest app/src/main/AndroidManifest.xml -o "$out/base.apk"
  d8 --lib "$jar" --min-api 23 --output "$out" "$out"/classes/com/tivahome/bluetooth/*.class
  zip -qj "$out/base.apk" "$out/classes.dex"
  zipalign 4 "$out/base.apk" "$out/aligned.apk"
  keytool -genkeypair -keystore "$out/test.jks" -keyalg RSA -alias debug -storepass android -keypass android -dname CN=TivaTest -validity 3650
  apksigner sign --ks "$out/test.jks" --ks-pass pass:android --out "$out/Tiva-Link-Test.apk" "$out/aligned.apk"
  apksigner verify "$out/Tiva-Link-Test.apk"
  echo "$out/Tiva-Link-Test.apk"
fi
