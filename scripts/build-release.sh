#!/usr/bin/env bash
# Build Chordy in Release and package the AU / VST3 / Standalone into a zip.
# Usage: scripts/build-release.sh <version>
# Invoked by semantic-release (prepareCmd) with the next release version.
set -euo pipefail

VERSION="${1:?usage: build-release.sh <version>}"
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
cd "$ROOT"

JUCE_TAG="8.0.4"
JOBS="$( (command -v sysctl >/dev/null && sysctl -n hw.ncpu) || nproc || echo 3)"

# Vendored JUCE (skipped if already present, e.g. restored from CI cache).
if [ ! -f libs/JUCE/CMakeLists.txt ]; then
  echo "Cloning JUCE ${JUCE_TAG}..."
  git clone --depth 1 --branch "${JUCE_TAG}" https://github.com/juce-framework/JUCE.git libs/JUCE
fi

# Bundled piano SoundFont (not committed to git; embedded into the binary).
bash scripts/fetch-soundfont.sh

# CMake's project(VERSION) accepts numeric x.y.z only, so strip any
# prerelease/build suffix (e.g. 1.2.3-beta.1 -> 1.2.3) for the build.
CMAKE_VERSION="${VERSION%%-*}"

echo "Building Chordy ${VERSION} (cmake version ${CMAKE_VERSION})..."
cmake -B build -DCMAKE_BUILD_TYPE=Release -DCHORDY_VERSION="${CMAKE_VERSION}" .
cmake --build build --config Release -j"${JOBS}"

# Stage the artefacts and zip them.
STAGE="Chordy-${VERSION}"
rm -rf "dist/${STAGE}" "dist/${STAGE}.zip"
mkdir -p "dist/${STAGE}"

ART="build/Chordy_artefacts/Release"
cp -R "${ART}/AU/Chordy.component"        "dist/${STAGE}/"
cp -R "${ART}/VST3/Chordy.vst3"           "dist/${STAGE}/"
cp -R "${ART}/Standalone/Chordy.app"      "dist/${STAGE}/"
cp README.md                              "dist/${STAGE}/"

( cd dist && zip -ry "${STAGE}.zip" "${STAGE}" >/dev/null )
echo "Packaged dist/${STAGE}.zip"
