# Signed Updates & Linux Self-Update

BloodPad includes a privacy-first, cryptographically verified release update system modeled on Ed25519-signed release manifests (`latest.json`), monotonic anti-rollback state (`updates.json`), opt-in UI controls, and atomic in-app self-update for Linux user installs.

## Privacy-First Defaults

- **Manual by default (`updates.check = "manual"`):** BloodPad makes **zero network requests on startup** unless you explicitly click **Check for Updates** or opt into automatic startup checks in **Settings → Updates**.
- **Strict suppression:** Automatic startup checks are always disabled during:
  - Headless / snapshot / visual audit / test runs (`--snap`, `--audit`, `blood test`)
  - CI environments (`CI`, `GITHUB_ACTIONS`, `BUILDKITE`, `GITLAB_CI`, `CIRCLECI`, `TRAVIS`, `TF_BUILD`)
  - Local source / dev builds without embedded release public keys (`EMBEDDED_UPDATE_PUBLIC_KEYS == ""` or `BUILD_GIT_SHA == "dev"`)

## Per-OS Support Matrix

| Platform / Install Type | Signed Update Check | In-App Self-Update | Behavior When Newer Release Is Found |
| --- | --- | --- | --- |
| **Linux desktop** (`bloodpad --install-linux` unpacked user install under `~/.local/lib/bloodpad`, symlinked at `~/.local/bin/bloodpad`) | Yes | **Yes** | Downloads `.tar.zst` off the UI thread, verifies Ed25519 manifest + exact byte size + streaming SHA-256, probes the staged binary's `--version` & channel, and swaps atomically on **Restart to Update** (chaining through unsaved-buffer quit consent). |
| **Linux desktop** (read-only path, distro package, Flatpak/Snap/Nix, or local source build) | Yes | No | Guided fallback to the verified GitHub Release page derived strictly from the signed tag; never modifies installed executables. |
| **macOS desktop** (`BloodPad.app`, ad-hoc signed) | Yes | No (download-only while ad-hoc signed) | Guided fallback to the verified GitHub Release page. macOS Gatekeeper / Team ID verification is never bypassed. |
| **Windows desktop** (`bloodpad.exe`, unsigned portable `.zip`) | Yes | No (download-only while unsigned) | Guided fallback to the verified GitHub Release `.zip` page. |

## Linux Unpacked User Install CLI

Extract `bloodpad-vX.Y.Z-x86_64-unknown-linux-gnu.tar.gz` (or the unpacked `.tar.zst`) and run:

```sh
# From extracted .tar.gz:
./bloodpad --install-linux

# Or from extracted .tar.zst (unpacked bin/ layout):
./bin/bloodpad --install-linux

# Cleanly remove ~/.local/lib/bloodpad, the ~/.local/bin/bloodpad symlink,
# and the XDG desktop entry & icons:
bloodpad --uninstall-linux
```

Installed layout:

```text
~/.local/lib/bloodpad/
  releases/<version>/              # initial install (or <version>-<nonce> after self-update; prunes older slots keeping 1 rollback slot)
    bin/bloodpad
    share/applications/bloodpad.desktop
    share/icons/hicolor/...
  current -> releases/<slot>       # swapped atomically on Restart to Update
~/.local/bin/bloodpad -> ~/.local/lib/bloodpad/current/bin/bloodpad
```

## Update CLI Reference

```sh
# Check for signed updates on the stable or prerelease channel
bloodpad update check [--channel stable|prerelease] [--json]

# Inspect the Ed25519 trust root embedded in a release binary
bloodpad update embedded-keys

# Release tooling (used by .github/workflows/release.yml)
bloodpad update sign-manifest \
  --tag v0.1.0 \
  --assets-dir release-assets \
  --out release-assets/latest.json \
  [--ephemeral-dry-run]

bloodpad update verify-manifest \
  --manifest release-assets/latest.json \
  --assets-dir release-assets \
  --channel stable
```

## Cryptographic Design, Key Rotation & Blood `0.x` Crypto/TLS Evaluation

### Canonical Signed Manifest (`latest.json`, `schema: 1`)

Every tagged release publishes `latest.json` alongside `SHA256SUMS.txt`. Signatures cover a deterministic, domain-separated canonical tuple (`bloodpad-update-manifest-v1`) over `schema`, `app_id`, `tag`, `version`, `channel`, monotonic UTC epoch `sequence`, `notes_url`, and sorted per-target asset tuples (`target|kind|filename|url|size|sha256`).

Verification is strictly **fail-closed** and rejects:
- Missing, malformed, or unverified Ed25519 signatures
- Malformed or empty public keys
- Unexpected hosts or URL paths (download URLs must be pinned to `https://github.com/niklasfp/bloodpad/releases/download/<tag>/<filename>`)
- Exact byte-size or streaming SHA-256 mismatches
- Prerelease manifests on the `stable` channel
- Archive extraction path traversal, symlinks, hardlinks, or oversized payloads

### Key Rotation & Embedded Trust Root

Release binaries embed `BLOODPAD_UPDATE_PUBLIC_KEYS` (`key_id:base64_32b,...`) at build time via `packaging/release-version.mjs stamp`. Tagged (`v*`) releases fail closed if `BLOODPAD_UPDATE_PUBLIC_KEYS` or `BLOODPAD_UPDATE_SIGNING_KEY` is missing or malformed, and CI verifies post-build that every shipped binary reports the exact expected trust root via `bloodpad update embedded-keys`. `workflow_dispatch` dry runs always sign with an ephemeral keypair and never access the production signing key (recommended: scope `BLOODPAD_UPDATE_SIGNING_KEY` to a GitHub Actions environment restricted to `v*` tags).

To rotate keys cleanly:
1. Add the new public key alongside the existing one in `BLOODPAD_UPDATE_PUBLIC_KEYS` (`old_id:<b64>,new_id:<b64>`).
2. Ship at least one release carrying both keys in its embedded trust root.
3. Switch `BLOODPAD_UPDATE_SIGNING_KEY` to the new private seed (or sign with both keys during overlap), then retire the old public key after users upgrade.

### Monotonic Anti-Rollback State (`updates.json`)

BloodPad persists the highest verified `sequence` per `(channel, target)` in its per-user state directory:
- **Linux:** `$XDG_STATE_HOME/bloodpad/updates.json` (fallback `~/.local/state/bloodpad/updates.json`)
- **macOS:** `~/Library/Application Support/BloodPad/updates.json`
- **Windows:** `%LOCALAPPDATA%\bloodpad\updates.json`

Any manifest with a `sequence` lower than the stored high-water mark for `(channel, target)` is rejected. If `updates.json` is corrupted or cannot be written atomically, BloodPad fails closed and refuses to promote the update.

### Blood `0.x` Crypto & TLS Security Evaluation

Per `AGENTS.md`, Blood's `0.x` cryptography and TLS packages are pre-alpha and unaudited:
- **HTTPS Transport (Audited OS TLS):** BloodPad deliberately avoids Blood's unaudited `pkg/tls` and delegates all HTTPS requests to the OS-bundled `curl` / `curl.exe` (SecureTransport on macOS, OpenSSL/GnuTLS on Linux, SChannel on Windows 10/11) with strict `--proto =https --proto-redir =https`, bounded response sizes, and timeouts.
- **Manifest Verification & Hashing:** BloodPad uses Blood's pure-Blood `std.crypto.ed25519` and `std.crypto.sha256` to stay 100% self-contained across macOS, Linux, and Windows without fragile dynamic libcrypto ABI linkage, paired with RFC 8032 Ed25519 and NIST SHA-256 test vectors verified on every `blood test` run, plus defense-in-depth (audited OS TLS + pinned GitHub Releases URLs + monotonic anti-rollback + staged binary probe). Once Blood reaches 1.0 or an audited C/OS verifier binding is warranted, the verification backend in `src/updates/manifest.blood` is isolated behind a single pure boundary.
