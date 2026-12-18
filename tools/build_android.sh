#!/usr/bin/env bash
set -euo pipefail
project_root="$(cd "$(dirname "$0")/.." && pwd)"
build_root="${AZIBOX_ANDROID_BUILD_DIR:-/tmp/azibox-mobile-build}"
sdk_root="${AZIBOX_ANDROID_SDK:-$project_root/.build-tools/android-sdk}"
gradle_cache="${AZIBOX_GRADLE_CACHE:-$project_root/.build-tools/gradle-cache}"
if [[ ! -x "$sdk_root/platform-tools/adb" ]]; then
  echo "Android SDK не найден: $sdk_root. Укажите AZIBOX_ANDROID_SDK." >&2
  exit 1
fi
mkdir -p "$build_root" "$project_root/releases"
app_version="$(node -e 'process.stdout.write(require(process.argv[1]).expo.version)' "$project_root/mobile/app.json")"
apk_path="$project_root/releases/AziBox-$app_version-matrix8.apk"
# Build in an ASCII path: native CMake tools can fail on spaces in the source path.
python - "$project_root/mobile" "$build_root" <<'PY'
import shutil,sys
from pathlib import Path
source=Path(sys.argv[1])
def ignored(folder,names):
    path=Path(folder)
    if path==source:return {'dist','.expo'}.intersection(names)
    if path in [source/'android',source/'android/app']:return {'build','.gradle','.cxx'}.intersection(names)
    return set()
# Resource filenames can change (for example launcher WEBP to PNG).
# Mirror this source tree so obsolete resources do not survive incremental copies.
shutil.rmtree(Path(sys.argv[2])/'android/app/src/main/res',ignore_errors=True)
# Deleted or upgraded dependencies must not survive the build mirror.
shutil.rmtree(Path(sys.argv[2])/'node_modules',ignore_errors=True)
shutil.copytree(source,sys.argv[2],dirs_exist_ok=True,ignore=ignored)
PY
export ANDROID_HOME="$sdk_root"
export ANDROID_SDK_ROOT="$sdk_root"
export GRADLE_USER_HOME="$gradle_cache"
export EXPO_NO_TELEMETRY=1
export EXPO_OFFLINE=1
export CI=1
export NODE_ENV=production
export __UNSAFE_EXPO_HOME_DIRECTORY=/tmp/azibox-expo
export JAVA_HOME="${AZIBOX_JAVA_HOME:-/usr/lib/jvm/java-17-openjdk}"
cd "$build_root/android"
if [[ ! -f app/debug.keystore ]]; then
  "$JAVA_HOME/bin/keytool" -genkeypair -keystore app/debug.keystore \
    -storepass android -alias androiddebugkey -keypass android \
    -dname 'CN=Android Debug,O=Android,C=US' -keyalg RSA -keysize 2048 -validity 10000
fi
./gradlew assembleRelease --no-daemon --max-workers=2 -PreactNativeArchitectures="${AZIBOX_ANDROID_ABIS:-armeabi-v7a,arm64-v8a,x86_64}"
cp app/build/outputs/apk/release/app-release.apk "$apk_path"
"$sdk_root/build-tools/36.0.0/apksigner" verify --verbose "$apk_path"
