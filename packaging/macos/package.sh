#!/bin/bash
# Builds BloodPad.app and the release archive that holds it.
#
#   packaging/macos/package.sh
#
# builds the release `bloodpad` binary for this Mac (unless `--binary` is passed) and writes:
#
#   dist/BloodPad.app
#   dist/bloodpad-v<version>-<target>.zip
#
# `.github/workflows/release.yml` runs this same script. It uses only Blood (when building) and
# standard macOS tools (`sips`, `iconutil`, `plutil`, `codesign`, `ditto`).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
APP_NAME="BloodPad"
EXECUTABLE="bloodpad"
MIN_MACOS="15.0"

usage() {
  cat <<'EOF'
Usage: packaging/macos/package.sh [--target <TRIPLE>] [--binary <PATH>] [--version <VER>] [--out <DIR>]

Builds (or reuses) the release `bloodpad` binary and wraps it in BloodPad.app: Info.plist,
AppIcon.icns generated from assets/brand/icon-dark-512.png, an ad-hoc signature, and a zip that
preserves the bundle layout and signature.

  --target <TRIPLE>  Target triple used in the archive name (default: aarch64-apple-darwin)
  --binary <PATH>    Package an existing bloodpad executable instead of running `blood build --release`
  --version <VER>    Expected release version without leading v (default: version from package.blood)
  --out <DIR>        Output directory for BloodPad.app and the zip (default: dist)
EOF
}

die() {
  echo "package.sh: $*" >&2
  exit 1
}

TARGET="aarch64-apple-darwin"
BINARY=""
VERSION=""
OUT="${ROOT}/dist"

while [ $# -gt 0 ]; do
  case "$1" in
    --target | --binary | --version | --out)
      [ $# -ge 2 ] || die "$1 needs a value"
      case "$1" in
        --target) TARGET="$2" ;;
        --binary) BINARY="$2" ;;
        --version) VERSION="$2" ;;
        --out) OUT="$2" ;;
      esac
      shift 2
      ;;
    -h | --help)
      usage
      exit 0
      ;;
    *)
      usage >&2
      die "unknown argument: $1"
      ;;
  esac
done

[ "$(uname -s)" = "Darwin" ] || die "an app bundle can only be built on macOS"

MANIFEST_VERSION="$(awk '/^[[:space:]]*(deps|test_deps|batches):/ { exit } /^[[:space:]]*version:[[:space:]]*"/ { sub(/^[^"]*"/, ""); sub(/".*$/, ""); print; exit }' "${ROOT}/package.blood")"
VERSION="${VERSION:-${MANIFEST_VERSION}}"
[ -n "${VERSION}" ] || die "could not determine release version from ${ROOT}/package.blood"

WORK="$(mktemp -d)"
trap 'rm -rf "${WORK}"' EXIT

if [ -z "${BINARY}" ]; then
  PINNED_TOOLCHAIN="$(awk '/^[[:space:]]*toolchain:[[:space:]]*"/ { sub(/^[^"]*"/, ""); sub(/".*$/, ""); print; exit }' "${ROOT}/package.blood")"
  BINARY="${WORK}/${EXECUTABLE}"
  (
    cd "${ROOT}"
    if [ -n "${PINNED_TOOLCHAIN}" ]; then
      BLOOD_TOOLCHAIN="${PINNED_TOOLCHAIN}" blood build --release -o "${BINARY}"
    else
      blood build --release -o "${BINARY}"
    fi
  )
fi
[ -x "${BINARY}" ] || die "${BINARY} is not an executable"

# The bundle must never claim a version that the packaged binary does not report itself.
REPORTED="$("${BINARY}" --version | awk '{ print $2 }')" ||
  die "${BINARY} could not be run to read its version"
[ "${REPORTED}" = "${VERSION}" ] ||
  die "${BINARY} reports version '${REPORTED}', expected '${VERSION}'"

APP="${WORK}/${APP_NAME}.app"
mkdir -p "${APP}/Contents/MacOS" "${APP}/Contents/Resources"
cp "${BINARY}" "${APP}/Contents/MacOS/${EXECUTABLE}"
chmod 0755 "${APP}/Contents/MacOS/${EXECUTABLE}"
cp "${ROOT}/LICENSE" "${APP}/Contents/Resources/LICENSE"
cp "${ROOT}/THIRD-PARTY-NOTICES.md" "${APP}/Contents/Resources/THIRD-PARTY-NOTICES.md"

# Info.plist: Finder displays CFBundleShortVersionString (including any prerelease suffix), while
# CFBundleVersion stays strictly numeric (X.Y.Z).
PLIST="${APP}/Contents/Info.plist"
cp "${ROOT}/packaging/macos/Info.plist" "${PLIST}"
plutil -replace CFBundleShortVersionString -string "${VERSION}" "${PLIST}"
plutil -replace CFBundleVersion -string "${VERSION%%-*}" "${PLIST}"
plutil -replace LSMinimumSystemVersion -string "${MIN_MACOS}" "${PLIST}"
plutil -lint "${PLIST}" >/dev/null
[ "$(plutil -extract CFBundleExecutable raw "${PLIST}")" = "${EXECUTABLE}" ] ||
  die "CFBundleExecutable in packaging/macos/Info.plist must be ${EXECUTABLE}"

# AppIcon.icns: all standard 1x/2x sizes rendered from the 512x512 dark brand icon.
ICON_SOURCE="${ROOT}/assets/brand/icon-dark-512.png"
ICONSET="${WORK}/AppIcon.iconset"
mkdir -p "${ICONSET}"
render_icon() {
  local pixels="$1" file="${ICONSET}/$2"
  sips -s format png -z "${pixels}" "${pixels}" "${ICON_SOURCE}" --out "${file}" >/dev/null
  [ "$(sips -g pixelWidth "${file}" | awk '/pixelWidth/ { print $2 }')" = "${pixels}" ] ||
    die "sips did not render ${ICON_SOURCE} at ${pixels} px"
}
for size in 16 32 128 256 512; do
  render_icon "${size}" "icon_${size}x${size}.png"
  render_icon "$((size * 2))" "icon_${size}x${size}@2x.png"
done
iconutil --convert icns --output "${APP}/Contents/Resources/AppIcon.icns" "${ICONSET}"

# Ad-hoc signature seals the bundle; ditto preserves bundle layout and signature.
codesign --force --deep --sign - --timestamp=none "${APP}"

ARCHIVE="${EXECUTABLE}-v${VERSION}-${TARGET}.zip"
ditto -c -k --sequesterRsrc --keepParent "${APP}" "${WORK}/${ARCHIVE}"

# Round-trip verify: the unzipped bundle must keep its signature, plist version, and binary version.
ditto -x -k "${WORK}/${ARCHIVE}" "${WORK}/unzipped"
UNZIPPED="${WORK}/unzipped/${APP_NAME}.app"
codesign --verify --deep --strict "${UNZIPPED}" ||
  die "the signature did not survive the zip"
[ "$(plutil -extract CFBundleShortVersionString raw "${UNZIPPED}/Contents/Info.plist")" = "${VERSION}" ] ||
  die "the zipped bundle does not carry version ${VERSION}"
[ -s "${UNZIPPED}/Contents/Resources/THIRD-PARTY-NOTICES.md" ] ||
  die "the zipped bundle is missing Contents/Resources/THIRD-PARTY-NOTICES.md"
UNZIPPED_VER="$("${UNZIPPED}/Contents/MacOS/${EXECUTABLE}" --version | awk '{ print $2 }')"
[ "${UNZIPPED_VER}" = "${VERSION}" ] ||
  die "the zipped binary reports '${UNZIPPED_VER}', expected '${VERSION}'"

mkdir -p "${OUT}"
rm -rf "${OUT:?}/${APP_NAME}.app" "${OUT:?}/${ARCHIVE}"
mv "${APP}" "${OUT}/${APP_NAME}.app"
mv "${WORK}/${ARCHIVE}" "${OUT}/${ARCHIVE}"

echo "${OUT}/${APP_NAME}.app"
echo "${OUT}/${ARCHIVE}"
