#!/bin/sh
# Installs the BloodPad desktop app from a GitHub release.
#
#   curl -fsSL https://raw.githubusercontent.com/niklasfp/bloodpad/main/packaging/macos/install.sh | sh
#
# A prerelease is not GitHub's latest release; select one explicitly with BLOODPAD_VERSION:
#
#   curl -fsSL https://raw.githubusercontent.com/niklasfp/bloodpad/main/packaging/macos/install.sh | BLOODPAD_VERSION=v0.1.0-alpha.1 sh
#
# All steps run inside main so a truncated download never changes the machine.

main() {
  set -eu

  fail() {
    printf 'install.sh: %s\n' "$1" >&2
    exit 1
  }

  [ "$(uname -s)" = "Darwin" ] || fail "this installs the macOS app"
  [ "$(uname -m)" = "arm64" ] ||
    fail "the macOS app bundle is built for Apple silicon. Build it from source on this Mac."

  repo="niklasfp/bloodpad"
  releases="https://github.com/${repo}/releases"

  if [ -n "${BLOODPAD_VERSION:-}" ]; then
    tag="${BLOODPAD_VERSION}"
    case "$tag" in
      v*) ;;
      *) tag="v${tag}" ;;
    esac
  else
    latest="$(curl -fsSL -o /dev/null -w '%{url_effective}' "${releases}/latest")" ||
      fail "there is no stable release yet. Pass BLOODPAD_VERSION=v0.1.0-alpha.1 for a prerelease, or build from source."
    case "$latest" in
      */releases/tag/v*) tag="${latest##*/}" ;;
      *) fail "there is no stable release yet. Pass BLOODPAD_VERSION=v0.1.0-alpha.1 for a prerelease, or build from source." ;;
    esac
  fi
  case "$tag" in
    *[!A-Za-z0-9._-]*) fail "the version is not a release tag" ;;
  esac

  archive="bloodpad-${tag}-aarch64-apple-darwin.zip"
  base="${releases}/download/${tag}"
  work="$(mktemp -d)"
  trap 'rm -rf "$work"' EXIT

  printf 'Downloading %s\n' "$archive"
  curl -fL --progress-bar -o "${work}/${archive}" "${base}/${archive}" ||
    fail "could not download ${archive}"
  curl -fsSL -o "${work}/SHA256SUMS.txt" "${base}/SHA256SUMS.txt" ||
    fail "the release has no SHA256SUMS.txt"

  # The release workflow writes SHA256SUMS.txt with sha256sum: the hash, then the name.
  want="$(awk -v name="$archive" '$2 == name || $2 == "*" name { print $1; exit }' \
    "${work}/SHA256SUMS.txt")"
  [ -n "$want" ] || fail "SHA256SUMS.txt has no line for ${archive}"
  got="$(shasum -a 256 "${work}/${archive}" | awk '{ print $1 }')"
  [ "$got" = "$want" ] || fail "the download does not match the published checksum"

  ditto -x -k "${work}/${archive}" "${work}/unpacked"
  [ -d "${work}/unpacked/BloodPad.app" ] || fail "the archive does not contain BloodPad.app"

  if [ -n "${BLOODPAD_INSTALL_DIR:-}" ]; then
    dest="${BLOODPAD_INSTALL_DIR}"
    mkdir -p "$dest"
  elif [ -w /Applications ]; then
    dest="/Applications"
  else
    dest="${HOME}/Applications"
    mkdir -p "$dest"
  fi

  if pgrep -x bloodpad >/dev/null 2>&1; then
    fail "quit BloodPad, then run this again"
  fi

  rm -rf "${dest}/BloodPad.app"
  ditto "${work}/unpacked/BloodPad.app" "${dest}/BloodPad.app"
  xattr -dr com.apple.quarantine "${dest}/BloodPad.app"
  codesign --verify --deep --strict "${dest}/BloodPad.app" ||
    fail "the installed app did not keep its signature"

  printf 'Installed %s\n' "${dest}/BloodPad.app"
  printf 'Open it with: open "%s"\n' "${dest}/BloodPad.app"
}

main
