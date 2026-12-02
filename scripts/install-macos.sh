#!/bin/sh
# Installs or updates ComUtility on a Mac, without the "Apple could not verify ..." refusal.
#
#   curl -fsSL https://raw.githubusercontent.com/moseschanx/ComUtility/main/scripts/install-macos.sh | sh
#
# What it does: finds the latest release, downloads the disk image for this Mac's processor (Apple
# Silicon or Intel), checks it against the release's SHA256SUMS.txt, copies ComUtility.app to
# /Applications (a running ComUtility is asked to quit first) and clears the download flag macOS
# puts on files from the internet. The app is signed ad hoc, not notarized by Apple: that flag is
# what makes macOS refuse the first start of a copy downloaded in a browser.
#
# For tests and offline use:
#   COMUTILITY_DMG=<file.dmg>   install this disk image instead of downloading (no checksum check)
#   COMUTILITY_APP_DIR=<dir>    install into this folder instead of /Applications
# Ends with "INSTALL OK"; any other end is a failure (exit code not 0).
set -eu

REPO=moseschanx/ComUtility
APP_DIR=${COMUTILITY_APP_DIR:-/Applications}

[ "$(uname -s)" = Darwin ] || { echo "install-macos.sh: this is not macOS"; exit 1; }
case "$(uname -m)" in
  arm64) SUFFIX=arm64 ;;
  x86_64) SUFFIX=x64 ;;
  *) echo "install-macos.sh: unknown processor $(uname -m)"; exit 1 ;;
esac

WORK=$(mktemp -d)
MOUNT="$WORK/mnt"
cleanup() { hdiutil detach "$MOUNT" -quiet 2>/dev/null || true; rm -rf "$WORK"; }
trap cleanup EXIT

# One file with a time limit and up to three resumed tries (about 35 MB at 1 MB/s or more).
fetch() { # url file seconds
  for try in 1 2 3; do
    if curl -fsSL -m "$3" -C - -o "$2" "$1"; then return 0; fi
    echo "download try $try stopped at $(stat -f %z "$2" 2>/dev/null || echo 0) bytes"
  done
  echo "install-macos.sh: could not download $1"; exit 1
}

if [ -n "${COMUTILITY_DMG:-}" ]; then
  DMG=$COMUTILITY_DMG
  [ -f "$DMG" ] || { echo "install-macos.sh: no such file: $DMG"; exit 1; }
else
  # The latest release's tag: where github.com/<repo>/releases/latest redirects to.
  TAG=$(curl -fsSLI -m 30 -o /dev/null -w '%{url_effective}' "https://github.com/$REPO/releases/latest" | sed 's#.*/tag/##')
  case "$TAG" in v[0-9]*) ;; *) echo "install-macos.sh: could not find the latest release"; exit 1 ;; esac
  NAME="ComUtility-${TAG#v}-macos-$SUFFIX.dmg"
  DMG="$WORK/$NAME"
  echo "Downloading $NAME ..."
  fetch "https://github.com/$REPO/releases/download/$TAG/SHA256SUMS.txt" "$WORK/SHA256SUMS.txt" 30
  fetch "https://github.com/$REPO/releases/download/$TAG/$NAME" "$DMG" 180
  WANT=$(awk -v n="$NAME" '{ f = $2; sub(/^\*/, "", f); if (f == n) print $1 }' "$WORK/SHA256SUMS.txt")
  HAVE=$(shasum -a 256 "$DMG" | awk '{ print $1 }')
  [ -n "$WANT" ] && [ "$WANT" = "$HAVE" ] || { echo "install-macos.sh: checksum of $NAME does not match the release's"; exit 1; }
fi

mkdir -p "$MOUNT"
hdiutil attach "$DMG" -nobrowse -readonly -mountpoint "$MOUNT" -quiet
[ -x "$MOUNT/ComUtility.app/Contents/MacOS/ComUtility" ] || { echo "install-macos.sh: the disk image holds no ComUtility.app"; exit 1; }

# A running copy cannot be replaced: ask it to quit and give it a moment.
if pgrep -x ComUtility >/dev/null 2>&1; then
  echo "Closing the running ComUtility ..."
  osascript -e 'tell application "ComUtility" to quit' >/dev/null 2>&1 || true
  for i in 1 2 3 4 5 6 7 8 9 10; do pgrep -x ComUtility >/dev/null 2>&1 || break; sleep 1; done
  pgrep -x ComUtility >/dev/null 2>&1 && { echo "install-macos.sh: ComUtility is still running; close it and run this again"; exit 1; }
fi

mkdir -p "$APP_DIR"
rm -rf "$APP_DIR/ComUtility.app"
ditto "$MOUNT/ComUtility.app" "$APP_DIR/ComUtility.app"
xattr -dr com.apple.quarantine "$APP_DIR/ComUtility.app" 2>/dev/null || true
codesign --verify --deep --strict "$APP_DIR/ComUtility.app"
VERSION=$("$APP_DIR/ComUtility.app/Contents/MacOS/ComUtility" --version)
echo "$VERSION is in $APP_DIR"
echo "INSTALL OK"
