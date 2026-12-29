# Architecture & Verification

BloodPad is organized as a single idiomatic **Blood `0.0.25`** package (`package.blood` at the repository root, `entry: "bloodpad.main"`), with clean internal domain folders under `src/`, colocated sibling `*_tests.blood` suites, and one thin C FFI shim (`src/native/macos_menu.c`).

## Package Layout

```text
package.blood             # Single Blood package manifest (batches: bloodpad, tests)
src/
├── main.blood            # CLI argument parsing, headless tools, desktop entrypoint
├── editor/               # Core text buffer & editing engine
│   ├── buffer.blood      # Piece Table + 64 KiB LRU paged file engine + atomic save
│   ├── encoding.blood    # UTF-8 / UTF-8 BOM / UTF-16 LE/BE / Win-1252 / ISO-8859-1
│   ├── folding.blood     # Brace & indentation fold ranges + O(log F) visible-line mapping
│   ├── multicursor.blood # Synchronized multi-caret & rectangular column selection
│   ├── ops.blood         # Case transforms, line sorting/dedup, bookmark batch ops
│   ├── search.blood      # Extended mode, Find in Open Tabs, Find in Files
│   ├── watch.blood       # External file change detection & Live Tail (tail -f)
│   └── *_tests.blood     # Buffer, paged, folding, encoding, watch & ops tests
├── syntax/               # Linear-time syntax highlighting & outline engine
│   ├── engine.blood      # Scope tokenizer, line state stack, #repository & captures
│   ├── grammars.blood    # 18 zero-skipped-rule built-in grammars + file detection
│   ├── linguist.blood    # Curated catalog + live GitHub Linguist sync & installer
│   ├── outline.blood     # Structural Symbol Outline / Function List extractor
│   └── syntax_tests.blood
├── app/                  # Application state, reducer & scripting
│   ├── model.blood       # EditorState, TabDoc, Msg, Settings & modal types
│   ├── state.blood       # Initial state, highlight cache sync, helpers
│   ├── reducer.blood     # Pure state transitions & undo/redo coordination
│   ├── palette.blood     # Fuzzy + multi-token Command Palette scorer & catalog
│   ├── config.blood      # settings.json, session restore, XML plist -> JSON converter
│   ├── folder_tree.blood # Lazy Folder-as-Workspace directory tree & filter
│   ├── macro_lua.blood   # Sandboxed pkg/lua 5.1 VM host, emitter & macro storage
│   ├── samples.blood     # Built-in sample documents & large-log benchmark generator
│   └── state_tests.blood # Reducer, pkg/verify 780-state model, Lua & workspace tests
├── ui/                   # Native GPU presentation & headless visual audit
│   ├── theme.blood       # 13 theme palettes & syntax scope color mapping
│   ├── gpu_fx.blood      # 60 FPS GPU-animated Gouraud mesh & vector-lighting backdrops
│   ├── devtools.blood    # Dedicated Developer Tools OS side window
│   ├── platform.blood    # MacMenuSys FFI service, drag-and-drop, OS fonts, menu guards
│   ├── chrome.blood      # Unified titlebar, tabs, menu bar, Find/Inc bars, drawer, status bar
│   ├── editor_view.blood # Code canvas, wrap, scrollbars, minimap, split view, sidebars
│   ├── modals.blood      # Settings, Palette, Go To Line, Summary, Encoding, Macro, About
│   ├── runtime.blood     # Interactive desktop event loop & deferred PendingIo host runner
│   ├── scenes.blood      # Headless Retina 2x --snap / --audit / --bench-render harness
│   └── ui_tests.blood / e2e_tests.blood
├── perf/                 # Pure-Blood HTML performance report & history tracker
│   ├── report.blood
│   └── report_tests.blood
└── native/
    └── macos_menu.c      # macOS NSApp.mainMenu, Finder drop, right-click, OS fonts & telemetry
```

### Dependencies (`package.blood`)

- **Runtime:** `regex`, `ui.tokens`, `ui`, `ui.desktop`, `lua` (all pure-Blood packages).
- **Test:** `verify` (formal state-space model checking & conformance proofs).

## Piece Table & 64 KiB Paged Engine

Documents are backed by `bloodpad.buffer.TextBuffer` (`src/editor/buffer.blood`):

- **Piece Table:** Maintains an immutable `OriginalStore` plus an append-only `add_buf` and a vector of `Piece { source, start, len, newlines }`. Sequential typing coalesces into the tail piece (`37 ns/op` across 10k inserts → 2 pieces), with full byte-accurate undo/redo.
- **Lazy Paged Mode (`PAGED 64K`):** When a file exceeds `LARGE_FILE_THRESHOLD` (`4 MiB`, configurable in **Settings → Large Files**), `OriginalStore.PagedFile` indexes newline checkpoints every `CHECKPOINT_STRIDE = 512` lines and serves viewport reads through a bounded LRU cache of `MAX_CACHED_PAGES = 32` blocks × `PAGE_SIZE = 64 KiB` (`2 MiB` max page RAM per buffer).
- **Streaming Save & Search:** `save_atomic` streams pieces in 64 KiB chunks via `std.sys.AtomicFile`, and `search_buffer` scans large paged files incrementally using linear-time `pkg/regex`, keeping 100 MiB+ files at a flat ~27.6 MiB physical footprint.

## GPU Rendering & Headless Visual Audit

BloodPad renders directly through `pkg/ui` and `pkg/ui.desktop` (Metal on macOS, Vulkan on Linux, Direct3D 12 on Windows) with platform-idiomatic chrome:

- **macOS:** Native `NSApp.mainMenu` (`src/native/macos_menu.c`) and a single-row unified titlebar (`unified_toolbar: true`, dynamic traffic-light safe inset, live-resizing tabs, hover tooltips, right-click Tab & Editor context menus).
- **Linux & Windows:** Classic in-window menu bar (`File | Edit | Selection | Search | View | Language`) with `Ctrl` shortcuts.

### Offscreen GPU Screenshots & E2E Tests

Every UI change can be verified headlessly without launching an interactive window:

```sh
# List built-in audit scenes
blood run -- --list-scenes

# Render a single Retina 2x PNG into a temp folder outside the repo
blood run --release -- --snap /tmp/bp-check.png --scene obsidian-blood
blood run --release -- --snap /tmp/bp-narrow.png --scene settings-modal --size 1024x720

# Run the 7-shot interactive visual audit (themes, regex Find/Replace, 50 MiB file, wheel scroll)
blood run --release -- --audit /tmp/bloodpad-audit
```

Headless unit and end-to-end UI tests (`src/ui/ui_tests.blood`, `src/ui/e2e_tests.blood`) drive real `ui.Scene` layouts and `ui.Tape` event scripts against `ui.FakeShell` and `ui.OutlineText`, clicking real widget bounding boxes via `scene.rect_of` (folding chevrons & pills, Find in Files drawer, external-change banner & Live Tail pill, in-window menu bar, Word Wrap hit-testing, Workspace & Outline sidebars, Incremental Search, and Lua macro recording).

## Formal Verification (`pkg/verify`) & Test Gate

Running `blood test` executes all colocated domain suites, including formal proofs:

- **780-state BFS model checking (`pkg/verify`):** Exhaustively verifies BloodPad's UI modal and theme state machine across all 13 themes for safety invariants, deadlock freedom, Tarjan SCC liveness (`ModalOpen ~> ModalClosed`), real-reducer conformance, and a fail-first mutation gate.
- **Code folding bijection proof (`pkg/verify`):** Exhaustively proves `visible_to_logical` ↔ `logical_to_visible` bijection invariants across hidden fold spans.
- **Piece Table conformance:** Verifies exact equivalence against a reference `str` model across reachable edits, UTF-8 offset ↔ line/col roundtrips, and undo/redo.
- **Zero-allocation hot-path proof:** `@budget(max_heap_allocs: 0)` verification on critical editor paths.
- **Lua sandbox proof:** Verifies infinite-loop termination under `lua.Limits`, Read-Only edit blocking, single-step Undo rollback, and macro filename sanitization.

Standard verification gate before every commit or PR:

```sh
blood check && blood lint && blood test && blood build --release
```

## Repeatable Performance Reports (`--perf-report`)

BloodPad ships with a 100% pure-Blood benchmark suite (`src/perf/report.blood`) that measures Cold & Warm **Time to First Render (TTFR)**, Retina 2× GPU frame times (matte, GPU FX, and 60-frame 50 MiB paged scroll), syntax highlighter throughput, Piece Table micro-benchmarks, and 10 → 50 → 100 MiB memory scaling:

```sh
# Generate perf-report.html and append a machine-isolated point to perf-history.json
blood run --release -- --perf-report perf-report.html --perf-label "Milestone Name"

# Record a new baseline for this machine
blood run --release -- --perf-report perf-report.html --perf-label "Baseline" --perf-baseline

# Generate a one-off report without modifying perf-history.json
blood run --release -- --perf-report /tmp/perf.html --perf-no-record
```

Historical deltas in `perf-history.json` are isolated per hardware signature (`os:cpu:cores:ram`) so comparisons are always apples-to-apples.
