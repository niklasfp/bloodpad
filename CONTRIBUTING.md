# Contributing to BloodPad

Thank you for your interest in contributing to **BloodPad**! Whether you are fixing a bug, improving syntax grammars, polishing GPU UI details, or expanding documentation, contributions are welcome.

## Prerequisites

- **Blood `0.0.25`** toolchain installed and available on your `PATH` (default: `~/.blood/bin` on macOS/Linux, `%LOCALAPPDATA%\Programs\Blood\bin` on Windows). See [Getting Started](docs/getting-started.md).

## Core Conventions

1. **100% Pure Blood Application (+ `src/native/macos_menu.c`); TS/MJS/Shell for Tooling & CI:** Keep the BloodPad application itself (`src/`) pure Blood (+ the thin `src/native/macos_menu.c` shim) with no Python or non-Blood runtime dependencies. Support, packaging, release, and CI scripts (e.g., under `packaging/` or `.github/workflows/`) should use **TypeScript (`.ts`), `.mjs`, or shell (`.sh`)**.
2. **Desktop GPU Only:** BloodPad is a native desktop GPU editor (`pkg/ui` + `pkg/ui.desktop`); do not add terminal/TUI frontends.
3. **Platform-Idiomatic UI:**
   - **macOS:** Native `NSApp.mainMenu` and single-row unified titlebar (no redundant in-window menu bar).
   - **Linux & Windows:** In-window `File | Edit | Selection | Search | View | Language` menu bar with `Ctrl` shortcuts.
   - Keep menus, right-click context menus, and the Command Palette strictly context-aware.
   - Keep dialogs transactional (`Esc` cancels/reverts live previews, `Enter` confirms) and use native toggle switches in Settings.
   - Use **Syntax Highlighter** / **Syntax Scope** in user-facing UI (only referencing grammar format compatibility inside `Settings → Syntax & Languages`).

## Repository Layout

BloodPad is a single Blood package (`package.blood` at repo root) with domain subfolders under `src/` and colocated `*_tests.blood` suites:

- `src/main.blood` — CLI and desktop entrypoint
- `src/editor/` — Piece Table, 64 KiB paged cache, encodings, folding, multi-cursor, search, file watch & live tail
- `src/syntax/` — Syntax highlighter engine, 18 built-in grammars, GitHub Linguist catalog & symbol outline
- `src/app/` — State, reducer, Command Palette, config/session persistence, Workspace tree & sandboxed Lua macros
- `src/ui/` — Themes, GPU FX, DevTools window, platform bridge, chrome, editor view, modals, runtime & headless scenes
- `src/perf/` — Pure-Blood HTML performance report (`--perf-report`)
- `src/sync/` — Pure-Blood toolchain & API sync workflow (`--sync-blood`, `--sync-pr`)
- `src/native/` — Thin C FFI shim (`macos_menu.c`)
- `packaging/` — Cross-platform release/packaging metadata & support scripts (`release-version.mjs`, `release-version.test.mjs`, `macos/Info.plist`, `macos/package.sh`, `linux/bloodpad.desktop`)

See [docs/architecture.md](docs/architecture.md) for deeper internals and [docs/releasing.md](docs/releasing.md) for version bumps and tagged releases.

## Development Workflow

### Inner Loop

Edit `.blood` files and run the colocated test suite as you iterate:

```sh
blood test
```

### Verification Gate (Required Before Every Commit / PR)

Every pull request must pass the Blood verification gate with zero warnings or lint findings, plus the manifest/version sync tests:

```sh
blood check
blood lint          # must report 0 findings
blood test          # 100% passing
blood build --release
node --test packaging/release-version.test.mjs
```

GitHub Actions (`.github/workflows/ci.yml`) enforces this automatically on non-draft PRs and pushes to `main` across Linux (`x86_64`) and macOS (`arm64`, including `src/native/macos_menu.c` and `packaging/macos/package.sh` app-bundle verification), validates website staging when `website/` or `assets/` change, and reports a single aggregate `CI` status check for branch protection.

### Visual Audit for UI Changes

Whenever you change `src/ui/`, `src/native/`, themes, GPU FX, chrome, modals, DevTools, or menus:

1. Capture offscreen Retina 2× GPU screenshots to a temporary directory **outside** the repository:

   ```sh
   mkdir -p /tmp/bp-review
   blood run --release -- --snap /tmp/bp-review/obsidian.png --scene obsidian-blood
   blood run --release -- --snap /tmp/bp-review/settings.png --scene settings-modal
   ```

   Run `blood run -- --list-scenes` to see all available scenes, or use `--audit /tmp/bp-review` for the 7-shot interactive audit suite.
2. Visually inspect the rendered PNGs for alignment, clipping, contrast, and typography.
3. Attach visual review screenshots to your pull request via **GitHub PR Artifacts** (`gh pr-artifact publish`) rather than committing review screenshots into the repository.

### Clean Working Tree

- Never commit `.blood/`, `.blood-db/`, compiled binaries, scratch screenshots, or `.env` files.
- Commit `package.lock` whenever dependencies in `package.blood` change.
- Apply relevant GitHub labels (`bug`, `enhancement`, `refactor`, `ui`, `documentation`, `accessibility`, `performance`) when opening a PR.
