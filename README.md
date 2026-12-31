<div align="center">

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/brand/logo-dark.svg">
  <source media="(prefers-color-scheme: light)" srcset="assets/brand/logo-light.svg">
  <img alt="BloodPad — Native GPU Code Editor written in pure Blood" src="assets/brand/logo-dark.svg" width="380">
</picture>

**A fast, standalone, Notepad++-inspired cross-platform native GPU desktop code editor written in 100% [Blood](https://github.com/anomalyco/blood).**

4.7 MiB single binary · 91 ms cold startup · 100 MiB files in 27.6 MiB RAM · 371 FPS Metal GPU · Zero Electron.

[Releases](https://github.com/niklasfp/bloodpad/releases) · [Documentation](docs/README.md) · [Getting Started](docs/getting-started.md) · [Signed Updates](docs/updates.md) · [Features](docs/features.md) · [Shortcuts](docs/shortcuts.md) · [Themes & Syntax](docs/themes-and-syntax.md) · [Lua Macros](docs/macros-and-lua.md) · [Website](https://niklasfp.github.io/bloodpad/) · [Brand Kit](website/brand.html)

<br>

<picture>
  <source media="(prefers-color-scheme: dark)" srcset="assets/hero-banner-dark.png">
  <source media="(prefers-color-scheme: light)" srcset="assets/hero-banner-light.png">
  <img alt="BloodPad — Native GPU Code Editor showing Obsidian Dark & Plastic Blood (50 MiB Paged 64K) in dark mode, Classic Light & Solar Silk in light mode" src="assets/hero-banner-dark.png" width="100%">
</picture>

</div>

---

## Why BloodPad?

BloodPad pairs instant-open, power-user editing ergonomics with a modern hardware-accelerated GPU desktop UI and a formally verified pure-Blood core (`0.0.28`, plus a thin `src/native/macos_menu.c` AppKit menu shim):

- **Piece Table + Lazy 64 KiB Paged Large-File Engine:** O(1) edits with typing coalescing (`37 ns/op`) and full undo/redo. Files over `4 MiB` open lazily with a bounded `2 MiB` LRU page cache (`pread`), sparse newline checkpoints, streaming `pkg/regex` search, and streaming atomic save — keeping **100 MiB** files at a flat **`27.6 MiB`** physical memory footprint.
- **13 Curated Themes (6 Matte + 7 Real-Time GPU Animated):** Matte themes (`Obsidian Dark`, `GitHub Black`, `Blood Crimson`, `Classic Light`, `Monokai Pro`, `Solarized Dark`) hit 0% idle wakeups; GPU themes (`Boreal Aurora`, `Plastic Blood`, `Bioluminescent Abyss`, `Volcanic Forge`, `Sakura Twilight`, `Synthwave Horizon`, `Solar Silk`) run smooth 120 Hz+ Gouraud meshes & feathered lighting.
- **18 Built-In + 679+ Pluggable Syntax Grammars:** Linear-time SIMD/DFA `pkg/regex` syntax highlighter with 18 zero-skipped-rule built-in languages plus drop-in VS Code `.tmLanguage.json` and GitHub Linguist XML `.tmLanguage` grammar installation right from `Settings → Syntax & Languages` or the CLI.
- **Power Editing Tools & Sandboxed Lua 5.1 Macros (`pkg/lua`):** Side-by-side Split View, Multi-Cursor & Column Selection, Code Folding, Find in Tabs / Find in Files + Search Results Drawer, Incremental Search, Folder as Workspace & Symbol Outline sidebars, Five-Pen Highlighters, Bookmarks, Encoding conversion, Live Tail (`tail -f`), and recordable/editable Lua macros running in a zero-FFI `caps: []` sandbox.
- **Platform-Idiomatic Desktop Chrome & Developer Tools:** Native macOS `NSApp.mainMenu` + single-row unified titlebar, classic Linux/Windows menu bar, fuzzy `⌘K` / `Ctrl+K` Command Palette, and an optional native Developer Tools side window (`⌥⌘I` / `Ctrl+Shift+I`) with live FPS sparkline and TTFR telemetry.
- **Privacy-First Signed Updates & Linux Self-Update:** Manual by default (zero startup network calls). Opt-in update checks verify Ed25519-signed `latest.json` manifests over OS TLS with monotonic anti-rollback (`updates.json`), plus atomic `.tar.zst` in-app self-updates on Linux user installs (`bloodpad --install-linux`).

## Install

Prebuilt archives, `latest.json`, and `SHA256SUMS.txt` are on [GitHub Releases](https://github.com/niklasfp/bloodpad/releases) (current pre-release: **`v0.1.0-alpha.2`**). See [Releases & Prebuilt Installation](docs/releasing.md) for what each platform gets, or [build from source](#build-from-source) below.

### macOS (Apple Silicon, macOS 15+)

On an Apple silicon Mac, this installs the latest stable release into `/Applications` (verifying `SHA256SUMS.txt` and clearing the quarantine flag):

```sh
curl -fsSL https://raw.githubusercontent.com/niklasfp/bloodpad/main/packaging/macos/install.sh | sh
```

A prerelease is not GitHub's latest release. This selects one:

```sh
curl -fsSL https://raw.githubusercontent.com/niklasfp/bloodpad/main/packaging/macos/install.sh | BLOODPAD_VERSION=v0.1.0-alpha.2 sh
```

A copy downloaded in a browser is quarantined and macOS 15+ refuses to open it (`Right-click → Open` no longer bypasses Gatekeeper on macOS 15+). After moving `BloodPad.app` to `/Applications`, clear the flag once (or open it, dismiss the warning, and choose **Open Anyway** in **System Settings → Privacy & Security**):

```sh
xattr -dr com.apple.quarantine /Applications/BloodPad.app
```

From a terminal, launch with files or folders via:

```sh
open -n -a BloodPad --args /path/to/file.blood
```

### Linux (`x86_64`)

Download `bloodpad-v0.1.0-alpha.2-x86_64-unknown-linux-gnu.tar.gz` and `SHA256SUMS.txt` from [GitHub Releases](https://github.com/niklasfp/bloodpad/releases), verify the checksum, and run `--install-linux` to install to `~/.local/lib/bloodpad`, symlink `~/.local/bin/bloodpad`, register the XDG desktop entry & icons, and enable atomic `.tar.zst` in-app self-updates:

```sh
sha256sum -c --ignore-missing SHA256SUMS.txt
tar -xzf bloodpad-v0.1.0-alpha.2-x86_64-unknown-linux-gnu.tar.gz
./bloodpad-v0.1.0-alpha.2-x86_64-unknown-linux-gnu/bloodpad --install-linux
```

Remove cleanly anytime with `bloodpad --uninstall-linux`.

### Windows

Prebuilt `x86_64` Windows release archives are temporarily paused pending an upstream Blood compiler fix ([anomalyco/blood#214](https://github.com/anomalyco/blood/issues/214)).

### Updates & Auto-Updater

- **Zero network traffic on startup by default:** `updates.check = "manual"` is the default. BloodPad makes no update requests until you click **Check for Updates** (app/`Help` menu, About modal, or `⌘K`/`Ctrl+K` Command Palette), run `bloodpad update check`, or opt into startup checks in **Settings → Updates**.
- **Release channels:** **Stable** is the default. While every published release is a prerelease, checking the Stable channel reports that no stable release is published yet (not an error); set **Release channel** to **Prerelease** in **Settings → Updates** (or run `bloodpad update check --channel prerelease`) to check for alphas.
- **Per-platform behavior:** Every check verifies the Ed25519-signed `latest.json` manifest over OS TLS with monotonic anti-rollback (`updates.json`). Linux `--install-linux` user installs download, verify, probe, and swap `.tar.zst` releases atomically on **Restart to Update** (with unsaved-buffer quit consent). Ad-hoc signed macOS bundles and read-only/system installs open the verified GitHub Release page (or re-run `packaging/macos/install.sh`). See [docs/updates.md](docs/updates.md) for the full security model and support matrix.

## Build from Source

Prerequisite: install the [Blood](https://github.com/anomalyco/blood) toolchain (version pinned in `package.blood`, default install `~/.blood/bin` on macOS/Linux, `%LOCALAPPDATA%\Programs\Blood\bin` on Windows).

```sh
export PATH="$HOME/.blood/bin:$PATH"

# Launch BloodPad desktop GPU app
blood run

# Open a file or huge log directly with a chosen theme
blood run -- /path/to/huge.log --theme github-black
blood run -- --theme boreal-aurora

# Build optimized release binary (~4.7 MiB)
blood build --release -o /tmp/bloodpad-release

# Check Blood toolchain updates & pkg.sig API drift (read-only, 100% pure Blood)
blood run -- --sync-blood
blood run -- --sync-pr --sync-dry-run

# Verify everything: type-check, lint (0 findings), tests & pkg/verify proofs
blood check && blood lint && blood test
```

See [docs/getting-started.md](docs/getting-started.md) for the complete CLI flag reference (`--install-lang`, `--install-grammar`, `--perf-report`, `--snap`, `--audit`, `--sync-blood`, `--sync-pr`, `--version`).

## Visual Showcase (Retina 2× Metal GPU)

<table>
  <tr>
    <td width="50%">
      <strong>Obsidian Dark — Unified Titlebar &amp; Blood Syntax</strong><br>
      <img src="assets/gui-obsidian-blood.png" alt="BloodPad Obsidian Dark">
    </td>
    <td width="50%">
      <strong>Classic Light — Multi-Line TypeScript &amp; Bookmarks</strong><br>
      <img src="assets/gui-classic-light-ts.png" alt="BloodPad Classic Light">
    </td>
  </tr>
  <tr>
    <td width="50%">
      <strong>Boreal Aurora — GPU-Animated Northern Lights</strong><br>
      <img src="assets/gui-boreal-aurora.png" alt="BloodPad Boreal Aurora">
    </td>
    <td width="50%">
      <strong>Plastic Blood — Glossy Liquid Crimson (GPU Animated)</strong><br>
      <img src="assets/gui-plastic-blood.png" alt="BloodPad Plastic Blood">
    </td>
  </tr>
  <tr>
    <td width="50%">
      <strong>Split View, Multi-Cursor &amp; Smart Word Highlighting</strong><br>
      <img src="assets/gui-split-view.png" alt="BloodPad Split View and Multi-Cursor">
    </td>
    <td width="50%">
      <strong>Workspace Tree, Symbol Outline &amp; Live Lua Macro Recording</strong><br>
      <img src="assets/gui-tier3-sidebars.png" alt="BloodPad Workspace Sidebar and Symbol Outline">
    </td>
  </tr>
</table>

<details>
<summary><strong>Explore more screenshots (Command Palette, DevTools, Code Folding, 50 MiB Paged Mode, Lua Macros, Settings, Solar Silk &amp; more)</strong></summary>

### GitHub Black — True OLED Black Matte Theme
![BloodPad GitHub Black](assets/gui-github-black.png)

### Solar Silk — Light GPU-Animated Theme
![BloodPad Solar Silk](assets/gui-solar-silk.png)

### Bioluminescent Abyss — Underwater Caustics & Radial Spores (GPU Animated)
![BloodPad Bioluminescent Abyss](assets/gui-bioluminescent-abyss.png)

### Cross-Platform Command Palette (`⌘K` / `Ctrl+K`) — Fuzzy Search, Themes, Languages & `:line` Jump
![BloodPad Command Palette](assets/gui-command-palette.png)

### Dedicated Developer Tools Side Window (`⌥⌘I` / `Ctrl+Shift+I`) — Live FPS Sparkline, TTFR & OS Telemetry
![BloodPad Developer Tools](assets/gui-devtools-window.png)

### Find in All Open Tabs & Find in Files — Collapsible Search Results Drawer (`⇧⌘F` / `Ctrl+Shift+F`)
![BloodPad Search Results Drawer](assets/gui-search-results-drawer.png)

### Code Folding — Gutter Fold Chevrons (`▾`/`▸`), Inline `… (N lines)` Pills & O(log F) Visible-Line Mapping
![BloodPad Code Folding](assets/gui-code-folding.png)

### Scriptable Lua Macros (`pkg/lua`) — Live Recorded Lua Script Preview & Sandboxed Multi-Run Modal
![BloodPad Lua Macro Modal](assets/gui-macro-modal.png)

### Monokai Pro — Real 50 MiB File (`406,006` lines) in `PAGED 64K` Mode Jumped to Line `250,000`
![BloodPad Large 50 MiB File](assets/gui-monokai-large-50mb.png)

### Categorized Settings (`⌘,` / `Ctrl+,`) — Native Toggle Switches, Live Preview & Transactional `Esc` Cancel
![BloodPad Categorized Settings](assets/gui-settings-modal.png)

### Searchable OS Font Combo Box & Live Typography Preview (`Settings → Typography`)
![BloodPad Font Selector](assets/gui-font-selector.png)

### Document Summary, Encoding Picker (`UTF-8`/`UTF-16`/`Win-1252`), Read-Only Lock & Extended Search (`\n`)
![BloodPad Document Summary](assets/gui-summary-modal.png)

### Home / Start Page & About Modal
![BloodPad Home Page](assets/gui-home-page.png)
![BloodPad About Modal](assets/gui-about-modal.png)

</details>

## Documentation

| Guide | Description |
|---|---|
| [Getting Started](docs/getting-started.md) | Prerequisites, build/run commands, opening files & folders, complete CLI flags |
| [Releases & Prebuilt Installation](docs/releasing.md) | Prebuilt macOS/Linux archives, `SHA256SUMS.txt` verification, SemVer tagging & release pipeline |
| [Signed Updates & Linux Self-Update](docs/updates.md) | Opt-in Ed25519-signed `latest.json` checks, anti-rollback `updates.json`, `--install-linux`, and key rotation |
| [Features](docs/features.md) | Large-file engine, search & drawer, folding, split view, multi-cursor, sidebars, encodings, live tail, DevTools |
| [Keyboard Shortcuts](docs/shortcuts.md) | Complete macOS (`⌘`/`⌥`/`⇧`) and Linux/Windows (`Ctrl`/`Alt`/`Shift`) shortcut reference |
| [Themes & Syntax Highlighting](docs/themes-and-syntax.md) | All 13 themes, 18 built-in grammars, and installing VS Code / GitHub Linguist grammars |
| [Macros & Lua Scripting](docs/macros-and-lua.md) | Macro recording, sandboxed `pkg/lua` VM limits, and complete `editor.*` API reference |
| [Architecture & Verification](docs/architecture.md) | Package layout, Piece Table & LRU cache internals, headless audits, `pkg/verify` proofs |
| [Brand & GitHub Assets](docs/brand-and-github-assets.md) | Official Dark/Light/Adaptive logo & icon kit, GitHub Social Preview, and website guide |

## Benchmarks & Build Telemetry

Measured on **Apple M2 Pro** (`macos:apple-m2-pro:12c:32gb`, 12 cores, 32 GiB RAM, `blood 0.0.28`) via `--perf-report perf-report.html` (see [perf-report.html](perf-report.html) & hardware-isolated [perf-history.json](perf-history.json)):

| Metric / Command | Measured Value |
|---|---|
| `blood check` / `blood lint` (warm) | **`0.09 s`** · **`0.08 s`** (**`0` lint findings**) |
| `blood build --release` (incl. Lua, Diff, Git, Walk, Watch, MD/SVG/Image) | **`2.27 s`** · **`8.64 MiB`** (`9,068,381 bytes`) |
| **Time to First Render (Cold Startup → 1st Retina 2× GPU Frame)** | **`76.76 ms`** (`14.48 ms` warm window) |
| Idle startup baseline (pre-GPU) | **`1.70 MiB`** physical footprint (`4.84 MiB` RSS) |
| Large-file scaling (`10 MiB` → `50 MiB` → **`100 MiB`** / `810,298` lines) | **`15.35 MiB` → `16.51 MiB` → `16.56 MiB`** physical footprint |
| Retina 2× Metal GPU frame (`Obsidian Dark`, `2760×1720 px`) | **`3.10 ms`** avg (**322 FPS**, `120 Hz+`) |
| Retina 2× Metal GPU frame (`Boreal Aurora` / `Plastic Blood` GPU FX) | **`4.87 ms`** (**205 FPS**) / **`4.82 ms`** (**207 FPS**) |
| 60-frame **50 MiB Paged Scroll** (Retina 2× Metal GPU) | **`3.27 ms`** avg (**305 FPS**, `4.11 ms` max) |
| Syntax highlighter throughput (Blood + TS + Log) | **`345,703 lines/s`** · **`11.96 MiB/s`** |
| Piece-Table sequential typing / undo+redo | **`37 ns/op`** · **`2,259 ns/op`** undo/redo |

Regenerate a fresh single-page HTML performance report in ~2 seconds:

```sh
blood run --release -- --perf-report perf-report.html --perf-label "Milestone Name"
```

## Formal Verification & Test Coverage

All tests pass with **`0` lint findings** across colocated domain test suites (`src/editor/*_tests.blood`, `src/syntax/syntax_tests.blood`, `src/app/state_tests.blood`, `src/ui/*_tests.blood`, `src/perf/report_tests.blood`, `src/sync/sync_tests.blood`, `src/updates/updates_tests.blood`):

- Piece Table exact equivalence + `pkg/verify` formal conformance proof over all reachable edits, plus 2 MiB paged large-file roundtrip & streaming atomic save.
- All 18 built-in syntax grammars (`0` skipped rules) + pluggable `.tmLanguage.json` and XML Plist `.tmLanguage` loader tests.
- Tier 1–3 feature suites: session restore & `.bak` recovery, line/case/bookmark transforms, Find in Files, Code Folding (`pkg/verify` exhaustive bijection proof), Live Tail, Split View, Multi-Cursor, Encoding roundtrips, Workspace Tree, Symbol Outline, Incremental Search, and sandboxed `pkg/lua` macro tests (incl. infinite-loop `lua.Limits` termination proof).
- Headless `ui.Scene` / `ui.Tape` UI E2E suite clicking real rendered widget rects (`scene.rect_of`) + `pkg/verify` exhaustive **780-state** BFS model checking across all 13 themes.

## Roadmap Status

- [x] **Tier 1 — Everyday Essentials:** Session restore & scratchpads, extended line/case/bookmark ops, Find in Files + Search Results Drawer, Code Folding, External Change Detection & Live Tail (`tail -f`).
- [x] **Tier 2 — Power-User Signatures:** Side-by-side Split View, Multi-Cursor & Column Selection, Smart Word Highlighting, Encoding detection & conversion, Extended Search (`\n`, `\r`, `\t`, `\xNN`), Document Summary, Read-Only Lock, Rename & Move to Trash.
- [x] **Tier 3 — Scripting & Workspace:** Sandboxed Lua 5.1 Macros (`pkg/lua`), Function List / Symbol Outline Sidebar, Folder as Workspace Sidebar, Incremental Search Bar.
- [ ] **Future Exploration:** Hybrid Tree-sitter AST engine (`pkg/tree_sitter` once custom `ExtScanner` & `.bstb` v2 packs land) and confined resumable JS scripting (`psychoscript`) if a pure-Blood port becomes available.

## Contributing, Security & License

- Licensed under the [MIT License](LICENSE).
- Contributions are welcome — see [CONTRIBUTING.md](CONTRIBUTING.md) for the pure-Blood workflow and verification gate.
- To report a security issue privately, see [SECURITY.md](SECURITY.md).
- *Pre-alpha notice:* Blood is `0.x` pre-alpha with no backward-compatibility guarantees before 1.0, and its cryptography/TLS packages are unaudited.
