#!/bin/sh
# Builds Psychedelic for every Mac (Apple Silicon + Intel) and wraps it in a one-click installer: ~/Desktop/Psychedelic-Installer.pkg
# The installer puts the VST3 + AU where Ableton / Logic / etc. look for them, and the standalone app in Applications.
#
#   sh Tools/make_installer.sh
#
# OPTIONAL - for an installer with no "unidentified developer" warning (needs a paid Apple Developer account), set these first:
#   export SIGN_APP="Developer ID Application: Your Name (TEAMID)"
#   export SIGN_PKG="Developer ID Installer: Your Name (TEAMID)"
#   export NOTARY_PROFILE="my-notary-profile"      # created once with: xcrun notarytool store-credentials
set -e
cd "$(dirname "$0")/.."
VERSION="3.1.0"
OUT="${OUT:-$HOME/Desktop/Psychedelic-Installer.pkg}"
B=build-release

cmake -B $B -DCMAKE_BUILD_TYPE=Release -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0 -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64"
cmake --build $B --config Release -j 8

ART=$B/Psychedelic_artefacts/Release
ROOT=$B/pkgroot
rm -rf "$ROOT"
mkdir -p "$ROOT/Library/Audio/Plug-Ins/VST3" "$ROOT/Library/Audio/Plug-Ins/Components" "$ROOT/Applications"
cp -R "$ART/VST3/Psychedelic.vst3"            "$ROOT/Library/Audio/Plug-Ins/VST3/"
cp -R "$ART/AU/Psychedelic.component"         "$ROOT/Library/Audio/Plug-Ins/Components/"
cp -R "$ART/Standalone/Psychedelic.app"       "$ROOT/Applications/"

# sign the files: a real Developer ID if you have one, otherwise a free "ad-hoc" signature (needed for Apple Silicon)
for f in "$ROOT/Library/Audio/Plug-Ins/VST3/Psychedelic.vst3" "$ROOT/Library/Audio/Plug-Ins/Components/Psychedelic.component" "$ROOT/Applications/Psychedelic.app"; do
  if [ -n "$SIGN_APP" ]; then codesign --force --deep --options runtime --timestamp --sign "$SIGN_APP" "$f"
  else codesign --force --deep --sign - "$f"; fi
done

pkgbuild --root "$ROOT" --identifier com.psychedelic.plugin --version "$VERSION" --install-location / \
         --scripts Tools/installer/scripts "$B/Psychedelic-component.pkg"
productbuild --package "$B/Psychedelic-component.pkg" "$B/Psychedelic-unsigned.pkg"

if [ -n "$SIGN_PKG" ]; then productsign --sign "$SIGN_PKG" "$B/Psychedelic-unsigned.pkg" "$OUT"
else cp "$B/Psychedelic-unsigned.pkg" "$OUT"; fi

if [ -n "$NOTARY_PROFILE" ]; then
  xcrun notarytool submit "$OUT" --keychain-profile "$NOTARY_PROFILE" --wait
  xcrun stapler staple "$OUT"
fi

echo ""
ZIP="$(dirname "$OUT")/Psychedelic-Mac-Installer.zip"
rm -f "$ZIP"; (cd "$(dirname "$OUT")" && zip -q "$ZIP" "$(basename "$OUT")")
echo "DONE:  $OUT"
echo "Ready to upload:  $ZIP"
