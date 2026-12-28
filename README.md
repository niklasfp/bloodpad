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

### Find in All Open Tabs & Find in Files — Collapsible Search Results Drawer (`⇧⌘F` / `Ctrl+Shift+F`)
![BloodPad Search Results Drawer](assets/gui-search-results-drawer.png)

### Code Folding — Gutter Fold Chevrons (`▾`/`▸`), Inline `… (N lines)` Pills & O(log F) Visible-Line Mapping
![BloodPad Code Folding](assets/gui-code-folding.png)

### Side-by-Side Split View, Multi-Cursor (`⌘D` / `⌥+Click` / `⌥+Drag`) & Smart Word Highlighting
![BloodPad Split View & Multi-Cursor](assets/gui-split-view.png)

### Document Summary, Encoding Picker (`UTF-8`/`UTF-16`/`Win-1252`), Read-Only Lock & Extended Search (`\n`)
![BloodPad Document Summary](assets/gui-summary-modal.png)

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
  - **Clean single-row titlebar:** Non-truncating `BloodPad` titlebar chrome, live-resizing flexible single-line tabs with floating hover tooltips on shortened/file-backed tabs and icon buttons, and right-click context menus on both **Tabs** (`Close`, `Close Others`, `Close Tabs to the Right`, `Close All`, `Reopen Closed Tab`, `Move / Clone to Split Pane`, `Read-Only Lock`, `Rename File…`, `Move to Trash`, `Copy Path`, `Reveal`, `Reload`) and **Editor** (`Cut`, `Copy`, `Paste`, `Select All`, `Select Line`, `Expand to Word`, `Toggle Comment`, `Duplicate/Delete Line`, `Find`, `Go to Line`, `Bookmark`, `Pen 1`, `Inspect Scope`).
  - **Cross-Platform `⌘K` / `Ctrl+K` Command Palette:** Autofocused fuzzy + token search over 85+ commands, recent files, all 13 themes, all active syntax languages, and direct `:line[:col]` jumps (`↑`/`↓` navigation, `↵` execute, `Esc` cancel).
  - **Notepad++ Power Tools:** Five-Pen persistent token highlighters (`⌘1`–`⌘5`), gutter bookmarks, floating Regex + **Extended (`\n`, `\r`, `\t`, `\xNN`)** Find & Replace bar (with **Mark All / Bookmark Matching Lines**, **Find in All Open Tabs (`⇧⌘F`)**, **Find in Files** with glob filtering + `.git`/binary exclusion, and a collapsible bottom **Search Results Drawer**), **Side-by-Side 2-Pane Split View** (move/clone tabs, independent or synchronized V+H scrolling), **Multi-Cursor & Rectangular Column Selection** (`multicursor.blood`: `⌘D`/`Ctrl+D` Select Next Occurrence, `⌥+Click` add caret, `⌥+Drag` column selection, synchronized typing/backspace/delete/copy/cut), **Smart Word Highlighting** (soft viewport selection occurrence highlights, configurable in `Settings → Appearance`), **Encoding Detection & Conversion** (`encoding.blood`: UTF-8, UTF-8 BOM, UTF-16 LE/BE, Windows-1252, ISO-8859-1, clickable status bar pill with `Reload with Encoding` & `Convert to…`), **Document Summary (`Summary…`)**, per-tab **Read-Only lock (`RO`/`RW`)**, **Rename File…**, **Move to Trash**, **Code Folding** (brace/bracket & indentation folding with gutter `▾`/`▸` chevrons, inline `… (N lines)` pills, Fold/Unfold All & Fold Levels 1–4, O(log F) visible-line mapping), **Extended Line, Case & Bookmark Batch Ops** (`ops.blood`), **Session Restore & Unsaved Scratchpad Persistence** (`session.json` + `backup/*.bak`), **External File Change Auto-Detection & Live Tail (`tail -f`) Monitoring Mode** (`watch.blood`), Word Wrap (`↪` continuation gutter), Minimap, proportional Horizontal & Vertical scrollbars, non-Vim platform-native & PC keybinding profiles.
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

# Generate a fresh single-page HTML performance report in 100% pure Blood (~1.9 s)
# Automatically appends to per-machine `perf-history.json` (same-machine comparisons only!)
blood run --release -- --perf-report perf-report.html --perf-label "Milestone Name"
blood run --release -- --perf-report perf-report.html --perf-label "Tier 1 Baseline" --perf-baseline

# Install any VS Code .tmLanguage.json or GitHub Linguist XML .tmLanguage grammar
blood run -- --install-grammar /path/to/Swift.tmLanguage
blood run -- --list-grammars

# Build optimized release binary
blood build --release -o /tmp/bloodpad-release

# Finish gate: type-check, lint, unit + live UI + formal pkg/verify tests
blood check && blood lint && blood test
```

## Formal Verification & Test Coverage (`verify_tests.blood` & `e2e_ui_tests.blood`)

All **32 / 32 tests pass** with **`0` lint findings**:

- Piece Table exact equivalence against reference `str` model, coalescing, UTF-8 offset ↔ line/col roundtrip, undo/redo, and `pkg/verify` formal conformance proof over all reachable edits.
- 2 MiB paged large-file roundtrip (sparse checkpoints, mid-file jump, O(1) edit, streaming `pkg/regex` search, streaming atomic save).
- All 18 built-in syntax grammars (`0` skipped rules) + capture sub-spans, `#repository` includes, multi-line `begin`/`end`, Oniguruma normalization, and pluggable XML Plist `.tmLanguage` + `.tmLanguage.json` directory loader + built-in catalog filter.
- Editor reducer suite, `@budget(max_heap_allocs: 0)` hot-path zero-alloc proof, persistent `settings.json` + `recent_files` MRU roundtrip.
- **Tier 1 Notepad++ verification suites:**
  - Full session restore roundtrip (file-backed + dirty untitled scratchpad `.bak` tabs, caret/scroll/bookmarks/grammar overrides, discard session).
  - UTF-8-safe Case (`UPPER`/`lower`/`Title`/`Invert`), Line (dedup/empty/sort desc & numeric/join/reverse), and Bookmark batch operations with single-step undo/redo restoration.
  - Multi-tab search, recursive Find in Files with glob filtering + `.git`/binary exclusion, Bookmark All Matches, and live `ui.Scene` click-to-jump inside the Search Results Drawer.
  - Code Folding brace/bracket & Python indentation detection, `pkg/verify` exhaustive bijection proof (`logical <-> visible`), caret navigation skipping collapsed interiors, and auto-unfold on Go To Line / edits.
  - External file change auto-reload vs dirty Reload/Keep banner and Live Tail (`tail -f`) incremental append + auto-scroll in both in-memory and 64K paged modes.
- **Tier 2 Notepad++ verification suites:**
  - Side-by-Side Split View (move/clone pane, independent & synchronized V+H scroll, close/focus pane), Multi-Cursor & Column Selection (`⌘D` select next occurrence, `⌥+Click`, `⌥+Drag` rectangular selection, synchronized multi-caret insert/backspace/delete/copy/cut, single-step undo), and Smart Word Highlighting (identifier boundary matching).
  - Encoding Detection & Conversion (UTF-8, UTF-8 BOM, UTF-16 LE/BE, Windows-1252, ISO-8859-1 + atomic UTF-16 LE roundtrip), Extended Search (`\n`, `\r`, `\t`, `\xNN`) find & replace, Document Summary metrics, unified Read-Only edit guard, Rename File modal, and live `ui.Scene` layout verification of `summary_card` & `enc_card`.
- **Comprehensive Headless UI E2E Suite (`e2e_ui_tests.blood` + `verify_tests.blood`):**
  - End-to-end `ui.Scene` / `ui.Tape` tests clicking real UI rects (`scene.rect_of`): Code Folding gutter chevrons + inline fold pills + keyboard skip, Find in Files scope switcher + folder/glob typing + drawer collapse/jump, external-change Reload/Keep banner + Live Tail status pill, in-window menu bar click-through, Word Wrap continuation hit-testing + `ui.Tape` replay, fractional trackpad wheel scrolling, mouse drag-selection, transactional `Esc` Cancel in Settings, hover tooltips, Tab & Editor right-click context menus, Boreal Aurora multi-frame GPU animation, `Cmd+K` Command Palette autofocus + live `.Commit` typing + `↓` + `Enter`, and Developer Tools side window.
- `pkg/verify` exhaustive **780-state** BFS model checking across all 13 themes (safety, deadlock freedom, Tarjan SCC liveness `ModalOpen ~> ModalClosed`, real-reducer conformance, and fail-first mutation gate).

## Build Times, Memory Usage, Time to First Render & Executable Size Report

Measured on **Apple M2 Pro** (`macos:apple-m2-pro:12c:32gb`, 12 cores, 32 GiB RAM, `blood 0.0.25`) via `/usr/bin/time -p`, `/usr/bin/time -l`, and `/tmp/bloodpad-live --perf-report perf-report.html --perf-label "Tier 2 Complete"` (see [perf-report.html](perf-report.html) & machine-isolated [perf-history.json](perf-history.json)):

| Metric / Command | Measured Value (Tier 2 Complete) | vs Apple M2 Pro Tier 1 Baseline |
|---|---|---|
| `blood check` | **`0.06 s`** (`ok: check`) | — |
| `blood lint` | **`0.06 s`** (**`0` lint findings**) | — |
| `blood test` (`32/32` incl. 5 UI E2E tests, 780-state `pkg/verify`, fold bijection) | **`4.48 s`** (**32 / 32 passed**) | — |
| `blood build` (dev binary) | **`1.14 s`** · **`4,295,129 bytes`** (`4.09 MiB`) | — |
| `blood build --release` (release binary) | **`0.13 s`** (incremental) · **`4,295,130 bytes`** (`4.09 MiB`) | `+2.3%` (+97 KiB for Tier 2) |
| Full perf suite (`--perf-report perf-report.html`, `/usr/bin/time -l`) | **`1,848 ms`** · Peak RSS **`73.76 MiB`** (`77,348,864 B`, peak footprint `88.50 MiB`) | — |
| **Time to First Render (Cold Startup → 1st Retina 2× GPU Frame)** | **`80.11 ms`** (`5.12 ms` grammars + `9.26 ms` Metal init + `4.56 ms` CPU + `61.14 ms` present / `1.30 ms` GPU kernel) | **`−4.7%`** (`84.15 ms` → `80.11 ms`) |
| **Time to First Render (Warm Window → 1st Frame)** | **`20.16 ms`** (`0.37 ms` window + `1.42 ms` CPU + `12.66 ms` present / `0.73 ms` GPU kernel) | `+0.4%` (`20.08 ms` → `20.16 ms`) |
| Process startup baseline (idle, pre-GPU) | **`1.70 MiB`** physical footprint (`4.73 MiB` RSS) | `0.0%` |
| Large-file scaling (`10 MiB` → `50 MiB` → **`100 MiB`** / `810,298` lines) | **`17.70 MiB` → `19.65 MiB` → `20.32 MiB`** physical footprint (`24.59 MiB` RSS on 100 MiB file; `+688 KiB` 50→100 MiB) | **`−0.6%`** (`20.47 MiB` → `20.32 MiB`) |
| Retina 2× Metal GPU frame (`Obsidian Dark`, `2760×1720 px`) | **`4.21 ms`** avg (**237 FPS**, `120 Hz+`) | `+12.6%` (`3.74 ms` → `4.21 ms`) |
| Retina 2× Metal GPU frame (`Boreal Aurora` / `Plastic Blood` GPU FX) | **`4.95 ms`** (**201 FPS**) / **`4.83 ms`** (**206 FPS**, `120 Hz+`) | `+0.3%` (`4.94 ms` → `4.95 ms`) |
| 60-frame **50 MiB Paged Scroll** (Retina 2× Metal GPU) | **`3.33 ms`** avg (**300 FPS**, `4.26 ms` max, `120 Hz+`) | **`−0.1%`** (`3.335 ms` → `3.331 ms`) |
| Syntax highlighter throughput (Blood + TS + Log) | **`342,574 lines/s`** · **`11.85 MiB/s`** | `−0.9%` (`345,811` → `342,574 ln/s`) |
| Piece-Table sequential typing / undo+redo | **`35 ns/op`** (10k inserts → 2 pieces) · **`2,446 ns/op`** undo/redo | `0.0%` |

## Roadmap Status

### Tier 1 — Everyday Notepad++ Essentials (Completed)
- [x] **Session Restore & Unsaved Scratchpad Persistence** (restore open tabs, caret/scroll positions, bookmarks, grammar overrides, and unsaved scratchpad `.bak` buffers across restarts)
- [x] **Extended Line, Case & Bookmark Batch Ops** (`UPPER`/`lower`/`Title`/`Invert`, Remove Duplicate/Consecutive/Empty/Whitespace-Only Lines, Sort Desc/Numeric Asc/Desc, Join/Reverse Lines, Copy/Cut/Remove Bookmarked & Unmarked Lines, Invert Bookmarks)
- [x] **Find in Files / Find in All Open Tabs + Collapsible Search Results Drawer** (glob filtering, `.git`/binary exclusion, Bookmark All Matching Lines, click/keyboard jump)
- [x] **Code Folding** (brace/bracket & indentation folding, gutter `▾`/`▸` chevrons, inline `… (N lines)` pills, Fold/Unfold All & Fold Levels 1–4, O(log F) visible-line mapping)
- [x] **External File Change Auto-Detection & Live Tail (`tail -f`) Monitoring Mode** (clean auto-reload, dirty Reload/Keep banner, incremental paged/in-memory tail with auto-pinning scroll)

### Tier 2 — Power-User Notepad++ Signatures (Completed)
- [x] **Split View (Side-by-Side 2-Pane Editing)** (move/clone tabs, independent or synchronized V+H scroll)
- [x] **Multi-Cursor & Column / Rectangular Selection** (`⌘D`/`Ctrl+D`, `⌥+Click`, `⌥+Drag`, synchronized multi-caret editing)
- [x] **Smart Word Highlighting** (soft viewport selection occurrence highlights, configurable in Settings)
- [x] **Encoding Detection & Conversion** (UTF-8 / UTF-8 BOM / UTF-16 LE/BE / Windows-1252 / ISO-8859-1, status bar pill & atomic save)
- [x] **Extended Search Mode** (`\n`, `\r`, `\t`, `\xNN`) in Find & Replace
- [x] **Document Summary & Tab Power Actions** (`Summary…` modal, per-tab Read-Only lock, Rename File…, Move to Trash)

### Tier 3 — Nice-to-Have Extras (Next Up)
- [ ] **Scriptable Macros & Plugin Foundation (`pkg/lua`)** (record/replay editing macros as readable, editable Lua 5.1 scripts inside Blood's zero-FFI, `caps: []` sandboxed `pkg/lua` VM with `lua.Limits` step/memory caps, run N times / until EOF, save & run `.lua` macros/scripts from `~/.config/bloodpad/macros/` & Command Palette over a reusable `editor.*` host API)
- [ ] **Function List / Symbol Outline Sidebar** (grammar-scope outline with live filter, file/A–Z sort, active symbol highlight & click-to-jump)
- [ ] **Folder as Workspace Sidebar** (collapsible project file tree with lazy directory expansion, quick filter & click-to-open)
- [ ] **Incremental Search Bar** (`⌃⌥I` / `Ctrl+Alt+I` jump-as-you-type bottom strip)

### Future Exploration (Post-Tier 3)
- **Psychoscript Runtime (`anomalyco/psychoscript`):** Revisit confined, resumable JavaScript scripting/plugins (e.g. for JS-authored extensions or resumable async/agentic workflows) on top of BloodPad's `editor.*` host API once a pure-Blood `pkg/psychoscript` port is available or if an optional Rust FFI plugin host is ever desired.
- **Tree-sitter AST Engine (`pkg/tree_sitter`):** Revisit hybrid AST highlighting, structural folding, and AST symbol outlines once upstream `pkg/tree_sitter` opens `ExtScanner` as a user-implementable trait (beyond JS) and ships `.bstb` v2 grammar packs.
