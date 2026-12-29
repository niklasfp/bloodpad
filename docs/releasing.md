# Releases & Prebuilt Installation

BloodPad ships tagged cross-platform desktop releases via [`.github/workflows/release.yml`](../.github/workflows/release.yml) with strict SemVer validation, platform-native bundles, `SHA256SUMS.txt` checksums, and draft-then-publish GitHub Releases.

## Installing Prebuilt Releases

Download the matching archive and `SHA256SUMS.txt` from [GitHub Releases](https://github.com/niklasfp/bloodpad/releases).

### Release Assets

| Target | Archive | Contents |
|---|---|---|
| macOS (Apple Silicon, macOS 15+) | `bloodpad-vX.Y.Z-aarch64-apple-darwin.zip` | Ad-hoc signed `BloodPad.app` bundle (`Info.plist`, `AppIcon.icns`, `LICENSE`) |
| Linux (`x86_64`) | `bloodpad-vX.Y.Z-x86_64-unknown-linux-gnu.tar.gz` | `bloodpad` binary, `LICENSE`, `README.md`, `docs/`, XDG `share/applications/bloodpad.desktop` & `share/icons/hicolor/` |
| Linux (`x86_64`, unpacked layout) | `bloodpad-vX.Y.Z-x86_64-unknown-linux-gnu.tar.zst` | Unpacked `bin/bloodpad` + `share/` + docs layout (forward-compatible with Linux self-update) |
| Windows (`x86_64`) | `bloodpad-vX.Y.Z-x86_64-pc-windows-msvc.zip` | Portable `bloodpad.exe`, `LICENSE`, `README.md`, `docs/` |
| All platforms | `latest.json` | Canonical Ed25519-signed release manifest (`schema: 1`) verified by BloodPad's embedded trust root |
| All platforms | `SHA256SUMS.txt` | SHA-256 checksums for every published archive and `latest.json` |

### Verify Checksums

```sh
# Linux
sha256sum -c --ignore-missing SHA256SUMS.txt

# macOS
shasum -a 256 -c --ignore-missing SHA256SUMS.txt
```

```powershell
# Windows (PowerShell)
Get-FileHash .\bloodpad-v0.1.0-x86_64-pc-windows-msvc.zip -Algorithm SHA256
```

### Platform Install Steps

- **macOS (Apple Silicon, macOS 15+):** Install directly with `packaging/macos/install.sh`, which downloads the archive, verifies `SHA256SUMS.txt`, copies `BloodPad.app` into `/Applications`, clears the quarantine flag, and verifies the signature:
  ```sh
  # Latest stable release:
  curl -fsSL https://raw.githubusercontent.com/niklasfp/bloodpad/main/packaging/macos/install.sh | sh

  # Specific prerelease tag (prereleases are not GitHub's latest release):
  curl -fsSL https://raw.githubusercontent.com/niklasfp/bloodpad/main/packaging/macos/install.sh | BLOODPAD_VERSION=v0.1.0-alpha.1 sh
  ```
  If you download the `.zip` in a browser instead, macOS 15+ quarantines the ad-hoc signed bundle (`Right-click → Open` no longer bypasses Gatekeeper on macOS 15+). After moving `BloodPad.app` to `/Applications`, allow it once either via **System Settings → Privacy & Security → Open Anyway** (after dismissing the first warning) or by clearing the download flag in a terminal:
  ```sh
  xattr -dr com.apple.quarantine /Applications/BloodPad.app
  ```
- **Linux:** Either use the built-in user installer (enables atomic in-app self-updates; see [Signed Updates & Linux Self-Update](updates.md)):
  ```sh
  ./bloodpad-v0.1.0-alpha.1-x86_64-unknown-linux-gnu/bloodpad --install-linux
  ```
  Or extract the `.tar.gz`, copy `bloodpad` onto your `PATH` (for example `~/.local/bin/bloodpad`), and optionally install the desktop entry and icons manually:
  ```sh
  mkdir -p ~/.local/bin ~/.local/share
  cp bloodpad-v0.1.0-alpha.1-x86_64-unknown-linux-gnu/bloodpad ~/.local/bin/
  cp -R bloodpad-v0.1.0-alpha.1-x86_64-unknown-linux-gnu/share/. ~/.local/share/
  ```
- **Windows:** Prebuilt `x86_64` release archives are temporarily paused pending upstream [anomalyco/blood#214](https://github.com/anomalyco/blood/issues/214). Once re-enabled, extract the `.zip` into any folder and run `bloodpad.exe` (or add the folder to your user `PATH`).

---

## Versioning & Cutting a Release

### Single Source of Truth

`package.blood` (`version: "X.Y.Z"` and `toolchain: "0.0.25"`) is the canonical version source, mirrored by `APP_VERSION` and `BUILD_TOOLCHAIN` in `src/app/model.blood`. Both `node --test packaging/release-version.test.mjs`, the PR CI workflow ([`.github/workflows/ci.yml`](../.github/workflows/ci.yml)), and the release workflow `gate` job (`node packaging/release-version.mjs verify`) fail if `package.blood` and `src/app/model.blood` drift out of sync.

### SemVer Tag Rules

| Tag Pattern | Channel | Requirement |
|---|---|---|
| `vX.Y.Z` | `stable` | Must match `package.blood` (`version`) exactly |
| `vX.Y.Z-alpha`, `vX.Y.Z-alpha.1`, `vX.Y.Z-beta.1`, `vX.Y.Z-rc.1` | `prerelease` | Must share the `X.Y.Z` base version with `package.blood` (no manifest bump needed per prerelease) |

During release builds, the workflow stamps the exact release version (including any prerelease suffix) and the 7-character Git commit SHA into `src/app/model.blood` before running `blood build --release`, then verifies that the compiled `bloodpad --version` binary reports the exact expected version before packaging.

### Pre-Release Checklist & Dry Run

1. Update `version` in `package.blood` and `APP_VERSION` in `src/app/model.blood` (for a new `X.Y.Z` cycle).
2. Run the full Blood verification gate and release-tag validator locally:
   ```sh
   blood check
   blood lint
   blood test
   blood build --release
   node --test packaging/release-version.test.mjs
   node packaging/release-version.mjs verify --tag v0.1.0
   ```
   On macOS, you can also test building and verifying `BloodPad.app` locally with the exact script CI uses:
   ```sh
   packaging/macos/package.sh --out /tmp/bloodpad-bundle
   ```
3. Optionally trigger a dry run from the GitHub Actions UI (**Actions → Release → Run workflow**) with an optional `version` override (e.g. `0.1.0-rc.1`, without leading `v`). Dry runs execute the full gate, cross-platform builds, bundle verification, and `SHA256SUMS.txt` generation, upload the `release-assets` workflow artifact, and skip GitHub Release creation.
4. Create and push the annotated Git tag to publish:
   ```sh
   git tag -a v0.1.0 -m "BloodPad v0.1.0"
   git push origin v0.1.0
   ```

The `publish` job creates a **draft** GitHub Release with all verified archives, the Ed25519-signed `latest.json`, and `SHA256SUMS.txt` attached (marking `--prerelease` automatically for `alpha`/`beta`/`rc` tags), and flips `--draft=false` only after every asset upload succeeds.

### Signing Secrets & Repository Variables

- `BLOODPAD_UPDATE_PUBLIC_KEYS` (GitHub repository variable): comma-separated Ed25519 public keys (`key_id:base64_32b,...`) stamped into `src/app/model.blood` during release builds and verified post-build via `bloodpad update embedded-keys`. Tagged `v*` pushes fail closed if missing or malformed.
- `BLOODPAD_UPDATE_SIGNING_KEY` (GitHub Actions secret, recommended to scope to a tag-protected GitHub Environment restricted to `v*` tags): Ed25519 signing seed (`key_id:base64_32b`) used in the `assets` job on pushed `v*` tags to sign `latest.json`. Tagged `v*` pushes fail closed if unset; `workflow_dispatch` dry runs always use `--ephemeral-dry-run` and never touch the production key.

See [Signed Updates & Linux Self-Update](updates.md) for the full support matrix, key rotation procedure, and security model.
