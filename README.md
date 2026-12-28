# BloodPad

A fast, standalone, Notepad++-inspired cross-platform native desktop code editor written in 100% [Blood](https://github.com/anomalyco/blood) (`0.0.25`, plus a small platform FFI shim in `native/macos_menu.c`), featuring a **Piece Table + 64 KiB Paged Large-File Engine**, **18 built-in + pluggable VS Code / GitHub Linguist syntax grammars**, **13 curated themes (6 matte + 7 real-time GPU-animated themes)**, **platform-native menus & right-click context menus**, a fuzzy **`⌘K` / `Ctrl+K` Command Palette**, a dedicated **Developer Tools side window**, and a built-in pure-Blood **single-page HTML Performance Report (`--perf-report`)** with **Time to First Render (TTFR)**.

## Visual Showcase (Retina 2× Metal GPU)

### Obsidian Dark — Clean Unified Titlebar, Hover Tooltips & Blood Syntax (`source.blood`)
![BloodPad Obsidian Dark](assets/gui-obsidian-blood.png)

### GitHub Black — True OLED Black Matte Theme
![BloodPad GitHub Black](assets/gui-github-black.png)

### Boreal Aurora — Hardware-Accelerated Flowing Northern Lights (GPU Animated)
![BloodPad Boreal Aurora](assets/gui-boreal-aurora.png)

### Plastic Blood — Signature Glossy Sculpted Liquid Crimson (GPU Animated)
![BloodPad Plastic Blood](assets/gui-plastic-blood.png)

### Bioluminescent Abyss — Underwater Caustics & Radial Spores (GPU Animated)
![BloodPad Bioluminescent Abyss](assets/gui-bioluminescent-abyss.png)

### Cross-Platform Command Palette (`⌘K` / `Ctrl+K`) — Fuzzy Search, Themes, Languages & `:line` Jump
![BloodPad Command Palette](assets/gui-command-palette.png)

### Dedicated Developer Tools Side Window (`⌥⌘I` / `Ctrl+Shift+I`) — Live FPS Sparkline, TTFR & OS Telemetry
![BloodPad Developer Tools](assets/gui-devtools-window.png)

### Categorized Settings (`⌘,` / `Ctrl+,`) — Native Toggle Switches, Live Preview & Transactional `Esc` Cancel
![BloodPad Categorized Settings](assets/gui-settings-modal.png)

### Searchable OS Font Combo Box & Live Typography Preview (`Settings → Typography`)
![BloodPad Font Selector](assets/gui-font-selector.png)

### Classic Light — Multi-Line TypeScript Syntax (`source.ts`) & Bookmarks
![BloodPad Classic Light](assets/gui-classic-light-ts.png)

### Monokai Pro — Real 50 MiB File (`406,006` lines) in `PAGED 64K` Mode Jumped to Line `250,000`
![BloodPad Large 50 MiB File](assets/gui-monokai-large-50mb.png)

### About BloodPad — Version, Commit SHA & Runtime Summary
![BloodPad About Modal](assets/gui-about-modal.png)

## Features & Architecture

- **Piece Table + Lazy Paged Large-File Engine (`buffer.blood`)**
  - O(1) edits via Piece Table (`PieceSource.Original | .Add`) with sequential typing coalescing (`39 ns/op`) and full undo/redo.
  - Files above `4 MiB` (configurable) open lazily in **Paged 64 KiB LRU mode** (`pread`, bounded `32 × 64 KiB = 2 MiB` page cache, sparse newline checkpoint index every 512 lines).
  - **Streaming Atomic Save (`std.sys.AtomicFile`)** and **Streaming `pkg/regex` Search** across 100 MiB+ files at flat ~`28.5 MiB` physical footprint (`1.67 MiB` idle startup).
- **18 Built-In + Pluggable Syntax Highlighting Engine (`textmate.blood`, `linguist.blood`, `config.blood`)**
  - **18 zero-skipped-rule built-in grammars:** Blood, TypeScript/JavaScript, Rust, Python, JSON, C/C++, C#, Go, Java, Swift, SQL, Shell, YAML, HTML, XML, Markdown, Log File, Plain Text — running on linear-time SIMD/DFA `pkg/regex`.
  - **Pluggable grammar catalog & folder:** Compatible with VS Code `.tmLanguage.json` and GitHub Linguist Apple XML Plist `.tmLanguage` grammars (`plist_xml_to_json`). Scans `~/.config/bloodpad/grammars/` (`%APPDATA%\bloodpad\grammars\` on Windows) automatically and fetches the full live GitHub Linguist catalog (`679+` extra languages) on demand from `Settings → Syntax & Languages`.
- **13 Curated Themes (`theme.blood`, `gpu_fx.blood`)**
  - **6 Classic Matte Themes** (0% idle display-link wakeups): `Obsidian Dark`, `GitHub Black`, `Blood Crimson`, `Classic Light`, `Monokai Pro`, `Solarized Dark`.
  - **7 Hardware-Accelerated GPU Animated Themes** (60 FPS Gouraud vertex meshes + feathered vector lighting): `Boreal Aurora`, `Plastic Blood`, `Bioluminescent Abyss`, `Volcanic Forge`, `Sakura Twilight`, `Synthwave Horizon`, `Solar Silk` (Light GPU).
- **Platform-Idiomatic Desktop Chrome & Navigation (`gui_app.blood`, `native/macos_menu.c`)**
  - **macOS:** Native AppKit system menu bar (`NSApp.mainMenu`) including persistent **`File → Open Recent`** submenu (`Clear Menu`, up to 12 MRU files persisted in `settings.json`), Finder drag-and-drop file open, fullscreen-aware unified titlebar traffic-light inset, and `BloodPad → About BloodPad`.
  - **Linux & Windows:** Classic in-window menu bar (`File`, `Edit`, `Selection`, `Search`, `View`, `Language`) with persistent `OPEN RECENT` section and OS-aware `Ctrl` shortcuts.
  - **Clean single-row titlebar:** Non-truncating `BloodPad` titlebar chrome, live-resizing flexible single-line tabs with floating hover tooltips on shortened/file-backed tabs and icon buttons, and right-click context menus on both **Tabs** (`Close`, `Close Others`, `Close Tabs to the Right`, `Close All`, `Reopen Closed Tab`, `Copy Path`, `Reveal`, `Reload`) and **Editor** (`Cut`, `Copy`, `Paste`, `Select All`, `Select Line`, `Expand to Word`, `Toggle Comment`, `Duplicate/Delete Line`, `Find`, `Go to Line`, `Bookmark`, `Pen 1`, `Inspect Scope`).
  - **Cross-Platform `⌘K` / `Ctrl+K` Command Palette:** Autofocused fuzzy + token search over 70+ commands, recent files, all 13 themes, all active syntax languages, and direct `:line[:col]` jumps (`↑`/`↓` navigation, `↵` execute, `Esc` cancel).
  - **Notepad++ Power Tools:** Five-Pen persistent token highlighters (`⌘1`–`⌘5`), gutter bookmarks, floating Regex Find & Replace bar, Word Wrap (`↪` continuation gutter), Minimap, proportional Horizontal & Vertical scrollbars, non-Vim platform-native & PC keybinding profiles (Smart Home, Subword `camelCase`/`snake_case`, macOS `⌃A/E/K`).
- **Dedicated Developer Tools Side Window (`devtools.blood`)**
  - Opens as a separate native OS side window (`⌥⌘I` on macOS / `Ctrl+Shift+I` on Linux & Windows, `View → Developer Tools`, or `⌘K`) with zero overhead when closed.
  - Live sliding-window FPS + 60-frame stacked CPU/GPU sparkline (`120 Hz` / `60 Hz` lines), live startup **Time to First Render**, Physical Footprint / RSS / CPU %, Piece Table & 64K LRU cache stats, active caret syntax scope, and `Repaint` / `Reset` / `Close` controls.

## Running, Testing & Repeatable Performance Reports

Run all commands from inside `bloodpad/`:

```sh
export PATH="$HOME/.blood/bin:$PATH"

# Launch BloodPad desktop GPU app
blood run
blood run -- /path/to/huge.log --theme github-black
blood run -- --theme boreal-aurora

# Print version, commit SHA, and toolchain
blood run -- --version

# Generate a fresh single-page HTML performance report in 100% pure Blood (~2.0 s)
blood run --release -- --perf-report perf-report.html

# Install any VS Code .tmLanguage.json or GitHub Linguist XML .tmLanguage grammar
blood run -- --install-grammar /path/to/Swift.tmLanguage
blood run -- --list-grammars

# Build optimized release binary
blood build --release -o /tmp/bloodpad-release

# Finish gate: type-check, lint, unit + live UI + formal pkg/verify tests
blood check && blood lint && blood test
```

## Formal Verification & Test Coverage (`verify_tests.blood`)

All **19 / 19 tests pass** with **`0` lint findings**:

- Piece Table exact equivalence against reference `str` model, coalescing, UTF-8 offset ↔ line/col roundtrip, undo/redo, and `pkg/verify` formal conformance proof over all reachable edits.
- 2 MiB paged large-file roundtrip (sparse checkpoints, mid-file jump, O(1) edit, streaming `pkg/regex` search, streaming atomic save).
- All 18 built-in syntax grammars (`0` skipped rules) + capture sub-spans, `#repository` includes, multi-line `begin`/`end`, Oniguruma normalization, and pluggable XML Plist `.tmLanguage` + `.tmLanguage.json` directory loader + built-in catalog filter.
- Editor reducer suite, `@budget(max_heap_allocs: 0)` hot-path zero-alloc proof, persistent `settings.json` + `recent_files` MRU roundtrip.
- Live headless `ui.Scene` / `ui.Tape` suites: fractional trackpad wheel scrolling, mouse drag-selection, typing/undo, transactional `Esc` Cancel in Settings, shortened-tab & icon hover tooltips, non-truncating titlebar brand + passive titlebar click, Tab & Editor right-click context menus, Boreal Aurora multi-frame GPU vertex animation, end-to-end `Cmd+K` Command Palette autofocus + live `.Commit` typing + `↓` + `Enter` execution, and Developer Tools side window telemetry & layout.
- `pkg/verify` exhaustive **780-state** BFS model checking across all 13 themes (safety, deadlock freedom, Tarjan SCC liveness `ModalOpen ~> ModalClosed`, real-reducer conformance, and fail-first mutation gate).

## Build Times, Memory Usage, Time to First Render & Executable Size Report

Measured on Apple Silicon (`macos-arm64`, 12 cores, 32 GiB RAM, `blood 0.0.25`) via `/usr/bin/time -p`, `/usr/bin/time -l`, and `blood run --release -- --perf-report perf-report.html` (see [perf-report.html](perf-report.html)):

| Metric / Command | Measured Value |
|---|---|
| `blood check` | **`0.79 s`** (`ok: check`) |
| `blood lint` | **`0.79 s`** (**`0` lint findings**) |
| `blood test` (`19/19` incl. 780-state `pkg/verify`, live `ui.Scene`, piece-table conformance) | **`8.17 s`** (**19 / 19 passed**) |
| `blood build` (dev binary) | **`3.57 s`** · **`3,798,489 bytes`** (`3.62 MiB`) |
| `blood build --release` (release binary) | **`1.22 s`** · **`3,798,490 bytes`** (`3.62 MiB`) |
| Full perf suite (`--perf-report perf-report.html`, `/usr/bin/time -l`) | **`2,002 ms`** · Peak RSS **`86.77 MiB`** (`90,980,352 B`) across 10/50/100 MiB + 7 Retina 2× GPU scenes |
| **Time to First Render (Cold Startup → 1st Retina 2× GPU Frame)** | **`131.21 ms`** (`5.80 ms` 18 grammars + `16.88 ms` Metal window init + `8.64 ms` 1st CPU layout + `99.85 ms` 1st GPU present / `4.63 ms` GPU kernel) |
| **Time to First Render (Warm Window → 1st Frame)** | **`21.86 ms`** (`0.46 ms` window + `1.60 ms` CPU + `13.83 ms` present / `0.86 ms` GPU kernel) |
| Process startup baseline (idle, pre-GPU) | **`1.67 MiB`** physical footprint (`4.70 MiB` RSS) |
| Large-file scaling (`10 MiB` → `50 MiB` → **`100 MiB`** / `810,298` lines) | **`20.37 MiB` → `24.50 MiB` → `28.51 MiB`** physical footprint (`32.70 MiB` RSS on 100 MiB file; bounded 2 MiB 64K LRU cache) |
| Retina 2× Metal GPU frame (`Obsidian Dark`, `2760×1720 px`) | **`4.01 ms`** avg (**249 FPS**, `120 Hz+`) |
| Retina 2× Metal GPU frame (`Boreal Aurora` / `Plastic Blood` GPU FX) | **`5.03 ms`** (**198 FPS**) / **`4.95 ms`** (**201 FPS**, `120 Hz+`) |
| 60-frame **50 MiB Paged Scroll** (Retina 2× Metal GPU) | **`3.52 ms`** avg (**283 FPS**, `6.75 ms` max, `120 Hz+`) |
| Syntax highlighter throughput (Blood + TS + Log) | **`316,398 lines/s`** · **`10.94 MiB/s`** |
| Piece-Table sequential typing / undo+redo | **`39 ns/op`** (10k inserts → 2 pieces) · **`2,392 ns/op`** undo/redo |

## Next Up — Tier 1 Notepad++ Roadmap

Planned next on this branch (`feat/bloodpad-editor`):
- [ ] **Session Restore & Unsaved Scratchpad Persistence** (restore open tabs, caret/scroll positions, and unsaved scratch buffers across restarts)
- [ ] **Find in Files / Find in All Open Tabs + Collapsible Search Results Drawer**
- [ ] **Code Folding** (gutter fold chevrons, Fold/Unfold All & Fold Levels)
- [ ] **Extended Line, Case & Bookmark Batch Ops** (`UPPER`/`lower`/`Title`/`Invert`, Remove Duplicate/Empty Lines, Sort Desc/Numeric, Join/Reverse Lines, Copy/Cut/Remove Bookmarked & Unmarked Lines)
- [ ] **External File Change Auto-Detection & Live Tail (`tail -f`) Monitoring Mode**
