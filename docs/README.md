# BloodPad Documentation

Welcome to the documentation for **BloodPad**, a fast, standalone, Notepad++-inspired cross-platform native GPU desktop code editor written in pure [Blood](https://github.com/anomalyco/blood).

## Guides

| Guide | What You'll Find |
|---|---|
| [Getting Started](getting-started.md) | Installing Blood `0.0.25`, cloning & building BloodPad, opening files/folders, and full CLI flags reference |
| [Features](features.md) | Piece Table + 64 KiB paged large-file engine, search & replace, folding, split view, multi-cursor, sidebars, encodings, live tail, Command Palette, and DevTools |
| [Keyboard Shortcuts](shortcuts.md) | Complete macOS (`⌘`, `⌥`, `⇧`, `⌃`) and Linux/Windows (`Ctrl`, `Alt`, `Shift`) shortcut tables |
| [Themes & Syntax Highlighting](themes-and-syntax.md) | All 13 themes (6 matte + 7 GPU-animated), 18 built-in grammars, and installing VS Code / GitHub Linguist grammars |
| [Macros & Lua Scripting](macros-and-lua.md) | Recording/replaying macros, saving `.lua` scripts, sandboxed `pkg/lua` VM security model, and complete `editor.*` API reference |
| [Architecture & Verification](architecture.md) | Pure-Blood package layout, Piece Table & 64 KiB LRU internals, GPU rendering, headless audits, `pkg/verify` formal proofs, and benchmarks |
| [Releases & Prebuilt Installation](releasing.md) | Installing prebuilt macOS/Linux/Windows releases, SHA-256 checksum verification, SemVer tagging, and dry-run release workflow |
| [Signed Updates & Linux Self-Update](updates.md) | Privacy-first opt-in update checks, Ed25519 `latest.json` verification, anti-rollback (`updates.json`), `--install-linux` / `--uninstall-linux`, and per-OS support matrix |
| [Brand & GitHub Assets](brand-and-github-assets.md) | Official Dark/Light/Adaptive logo & icon kit, GitHub Social Preview & `<picture>` setup, and public-launch checklist |

## Quick Links

- [Project Overview & Visual Showcase](../README.md)
- [MIT License](../LICENSE)
- [Static Website (`website/index.html`)](../website/index.html) & [Brand Kit (`website/brand.html`)](../website/brand.html)
- [Interactive HTML Performance Report](../perf-report.html)
- [Contributing Guide](../CONTRIBUTING.md)
- [Security Policy](../SECURITY.md)
