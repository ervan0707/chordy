#!/usr/bin/env bash
#
# Fetch the bundled built-in piano SoundFont.
#
# Chordy embeds a small acoustic-piano SF2 as its default "Sound". The file is
# NOT committed to git (see .gitignore); this script downloads and extracts it so
# the build can embed it (juce_add_binary_data). Idempotent: does nothing if the
# SF2 is already present and matches the expected checksum.
#
# Source : FreePats "Upright Piano KW" (compact SF2)
#          https://freepats.zenvoid.org/Piano/acoustic-grand-piano.html
# License: Creative Commons CC0 1.0 (public domain) — safe to redistribute.

set -euo pipefail

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ASSETS_DIR="$REPO_ROOT/assets"
DEST="$ASSETS_DIR/UprightPianoKW-small.sf2"

ARCHIVE_URL="https://freepats.zenvoid.org/Piano/UprightPianoKW/UprightPianoKW-small-SF2-20190703.7z"
ARCHIVE_SHA256="3bd025e7c2ffa9e6f3f99215ce383c9cebbac991cfbf9be1453cdb4328ec3492"
SF2_SHA256="cf2a98eb38a32c4954b4b6e2caae4112d62dd8e892eceefdd7942b0e7d01ac2f"
# Name of the .sf2 inside the archive.
SF2_IN_ARCHIVE="UprightPianoKW-small-SF2-20190703/UprightPianoKW-small-20190703.sf2"

sha256_of() {
    if command -v shasum >/dev/null 2>&1; then shasum -a 256 "$1" | awk '{print $1}';
    else sha256sum "$1" | awk '{print $1}'; fi
}

if [[ -f "$DEST" && "$(sha256_of "$DEST")" == "$SF2_SHA256" ]]; then
    echo "SoundFont already present and verified: $DEST"
    exit 0
fi

mkdir -p "$ASSETS_DIR"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

echo "Downloading piano SoundFont..."
curl -fSL -o "$TMP/upkw.7z" "$ARCHIVE_URL"

if [[ "$(sha256_of "$TMP/upkw.7z")" != "$ARCHIVE_SHA256" ]]; then
    echo "ERROR: downloaded archive checksum mismatch." >&2
    exit 1
fi

echo "Extracting..."
# Prefer bsdtar (libarchive) which reads 7z and ships with macOS; fall back to 7z.
if command -v bsdtar >/dev/null 2>&1 && bsdtar -xf "$TMP/upkw.7z" -C "$TMP" 2>/dev/null; then
    :
elif command -v 7zz >/dev/null 2>&1; then 7zz x -y -o"$TMP" "$TMP/upkw.7z" >/dev/null
elif command -v 7z  >/dev/null 2>&1; then 7z  x -y -o"$TMP" "$TMP/upkw.7z" >/dev/null
else
    echo "ERROR: need bsdtar or 7z to extract .7z. On macOS: 'brew install sevenzip'." >&2
    exit 1
fi

cp "$TMP/$SF2_IN_ARCHIVE" "$DEST"

if [[ "$(sha256_of "$DEST")" != "$SF2_SHA256" ]]; then
    echo "ERROR: extracted SoundFont checksum mismatch." >&2
    exit 1
fi

echo "SoundFont ready: $DEST"
