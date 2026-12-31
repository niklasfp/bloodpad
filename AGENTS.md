# AGENTS.md — BloodPad

**BloodPad** is a standalone, Notepad++-inspired cross-platform native GPU desktop code editor written in pure **Blood (`0.0.28`)** (+ thin `src/native/macos_menu.c` AppKit FFI shim).

## Non-Negotiable Constraints & Conventions

1. **100% Pure Blood Application (+ `src/native/macos_menu.c` FFI shim); TS/MJS/Shell for Tooling & CI:** Keep the BloodPad application itself (`src/`) 100% pure Blood (+ the thin `src/native/macos_menu.c` shim) with zero Python or non-Blood runtime dependencies. Support, packaging, release, and CI scripts (e.g., under `packaging/` or `.github/workflows/`) are explicitly allowed and should be written in **TypeScript (`.ts`), ES Modules (`.mjs`), or shell (`.sh`)** — avoid Python.
2. **Desktop GPU Only:** Do not introduce `pkg/tui` or `pkg/terminal`.
3. **UI Terminology:** Never mention "TextMate" anywhere in user-facing UI except inside `Settings → Syntax & Languages` solely to explain compatibility. Use "Syntax Highlighter" / "Syntax Scope".
4. **Platform-Idiomatic Menus & Chrome:**
   - **macOS:** Native `NSApp.mainMenu` (`src/native/macos_menu.c`) and a single-row unified titlebar (`ui.SurfaceMode.Standard { unified_toolbar: true, ... }` with an `84pt` left traffic-light safe inset, passive non-truncating `BloodPad` brand, flexible live-resizing tabs, hover tooltips, right-click Tab & Editor context menus). No redundant in-window menu strip or second toolbar row.
   - **Linux & Windows:** In-window `File | Edit | Selection | Search | View | Language` menu bar with `Ctrl` shortcuts.
   - Keep `Settings` toggles as native sliding switches (never `"ON"`/`"OFF"` text), keep dialogs transactional (`Esc` reverts/cancels, `Enter` confirms), and avoid macOS `sh.set_glass` vibrancy bleed.
   - Keep all menus, context menus, and the `⌘K`/`Ctrl+K` Command Palette strictly context-aware (disable/hide doc-only, edit-only, selection-only, paged-incompatible, and boundary actions when inapplicable).
5. **Known `pkg/ui` Patterns (Preserve These):**
   - **Autofocus:** Never put `fade_enter: true` on `modal_backdrop`. Trigger focus via the post-step `pending_focus: Option<ui.Id>` → `scene.input_with(mut state, .Focus { id }, draw, on_msg)` handoff in `run_desktop`.
   - **Field Key Precedence:** Bind `v.on_key` directly after `v.field(...)` for `Enter`, `Escape`, `Up`, `Down`.
   - **Resize & Repaint:** Always call `scene.invalidate()` on viewport/row/col/resize changes.
   - **Visual Audit:** Verify UI changes visually via `blood run --release -- --snap <temp-dir>/<name>.png --scene <name>` and inspect rendered HiDPI (2×) PNGs. Keep scratch PNGs in a temp directory outside the repo; attach PR visual reviews via GitHub PR Artifacts (`gh pr-artifact publish`).

## Blood Skills & Reference Docs

- Read [`.agents/skills/blood/SKILL.md`](.agents/skills/blood/SKILL.md) (also symlinked at `.claude/skills`) for Blood syntax, stdlib signatures, and pitfalls.
- Read [`.agents/skills/blood-ui-audit/SKILL.md`](.agents/skills/blood-ui-audit/SKILL.md) for headless `ui.Scene` / `ui.Tape` tests and offscreen Retina 2× GPU screenshots.
- Read [`.agents/skills/bloodpad-pr/SKILL.md`](.agents/skills/bloodpad-pr/SKILL.md) before creating or updating any pull request.
- Read [`.agents/skills/bloodpad-sync/SKILL.md`](.agents/skills/bloodpad-sync/SKILL.md) for the pure-Blood toolchain & API drift check (`--sync-blood`) and PR-driven upgrade workflow (`--sync-pr`).
- Offline CLI guides: `blood guide list` / `blood guide <topic>` (`std`, `packages`, `ffi`, `effects`, `bytes`, `concurrency`, `testing`, `ui`, `perf`, `style`, `naming`).

## Repository Layout (Idiomatic Blood Package)

Single Blood package (`package.blood` at repo root with `src: "src"`, `toolchain: "0.0.28"`, and automatic `*_tests.blood` test batching), keeping the repo root clean for docs, website, assets, and platform shims, with internal domain subfolders under `src/` (no nested manifests) and colocated sibling `*_tests.blood` suites:

- `src/main.blood` — CLI/desktop entrypoint (`namespace bloodpad`, `entry: "bloodpad.main"`).
- `src/editor/` — Core document & editing engine (`buffer`, `encoding`, `folding`, `multicursor`, `ops`, `search`, `watch`, plus `buffer_tests.blood` & `editor_tests.blood`).
- `src/syntax/` — Syntax highlighter engine, 18 built-in grammars, GitHub Linguist catalog & symbol outline (`engine`, `grammars`, `linguist`, `outline`, plus `syntax_tests.blood`).
- `src/app/` — Application model, state, reducer, Command Palette, config/session persistence, Workspace tree, Lua macros & samples (`model`, `state`, `reducer`, `palette`, `config`, `folder_tree`, `macro_lua`, `samples`, plus `state_tests.blood`).
- `src/ui/` — Desktop GPU presentation, themes, GPU FX, DevTools side window, platform bridge, chrome, editor view, modals, event loop & headless scenes (`theme`, `gpu_fx`, `devtools`, `platform`, `chrome`, `editor_view`, `modals`, `runtime`, `scenes`, plus `ui_tests.blood` & `e2e_tests.blood`).
- `src/perf/` — Built-in pure-Blood performance report & hardware-isolated history (`report.blood`, plus `report_tests.blood`).
- `src/sync/` — Pure-Blood toolchain & API drift detector and PR-driven upgrade engine (`sync.blood`, plus `sync_tests.blood`; exposed via `--sync-blood`, `--sync-check`, `--sync-apply`, `--sync-verify`, `--sync-pr`).
- `src/updates/` — Signed release manifest (`latest.json`) Ed25519 core, bounded HTTPS fetcher, monotonic anti-rollback (`updates.json`), Linux user installer & atomic `.tar.zst` self-updater (`manifest.blood`, `fetcher.blood`, `linux_self_update.blood`, `cli.blood`, plus `updates_tests.blood`).
- `src/native/` — Thin platform C FFI shim (`macos_menu.c`).
- `packaging/` — Cross-platform release/packaging metadata & TS/MJS/shell support scripts (`release-version.mjs`, `release-version.test.mjs`, `macos/Info.plist`, `macos/package.sh`, `linux/bloodpad.desktop`).

## Toolchain & Verification Gate

- Prerequisite: `blood` (`0.0.28`) on `PATH` (default install: `~/.blood/bin` on macOS/Linux, `%LOCALAPPDATA%\Programs\Blood\bin` on Windows).
- **Inner loop:** Edit `.blood` files and run `blood test`.
- **Finish gate (before every commit/PR):**
  1. `blood check`
  2. `blood lint` (require `0` findings)
  3. `blood test` (100% passing)
  4. `blood build --release`
- **Performance report:** Refresh `perf-report.html` / `perf-history.json` via `blood run --release -- --perf-report perf-report.html` when benchmarking milestones.

## Pull Requests & Git Conventions

- **Always label every PR** with appropriate GitHub labels (e.g., `bug`, `enhancement`, `refactor`, `ui`, `documentation`, `accessibility`, `performance`).
- **UI PR Screenshots via PR Artifacts Only:** Whenever a PR changes UI (`src/ui/`, `src/native/`, themes, GPU FX, DevTools, chrome, modals, or menus), capture offscreen GPU screenshots to a temp directory outside the repo via `blood run --release -- --snap <temp-dir>/<name>.png --scene <name>`, visually inspect them, and attach them to the PR using **GitHub PR Artifacts** (`gh pr-artifact publish <PR_NUMBER> <temp-dir>/pr-visual-review.md --name "Visual Review" --attach <temp-dir>/<shot>.png`). **Never commit** PR review screenshots to the repository (see [`.agents/skills/bloodpad-pr/SKILL.md`](.agents/skills/bloodpad-pr/SKILL.md)).
- Never commit `.blood/`, `.blood-db/`, compiled binaries, or `.env` files.
- Commit `package.lock` whenever dependencies change.
- Pre-alpha notice: Blood is `0.x` pre-alpha with no backward-compatibility guarantees before 1.0, and its cryptography/TLS packages are unaudited.
