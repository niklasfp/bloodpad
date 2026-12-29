# Getting Started

This guide covers installing the Blood toolchain, running and building BloodPad, opening files or workspace folders, and using the command-line interface.

## Prebuilt Releases

Prebuilt desktop archives (`BloodPad.app` on macOS, `.tar.gz`/`.tar.zst` + XDG desktop/icon files on Linux, portable `.zip` on Windows) and `SHA256SUMS.txt` are published on [GitHub Releases](https://github.com/niklasfp/bloodpad/releases). See [Releases & Prebuilt Installation](releasing.md) for checksum verification and platform install steps.

## Prerequisites

BloodPad requires the **Blood `0.0.25`** toolchain on your `PATH`.

1. Install Blood from [anomalyco/blood](https://github.com/anomalyco/blood).
2. Ensure the Blood binary directory is on your `PATH`:
   - **macOS / Linux:** `~/.blood/bin`
   - **Windows:** `%LOCALAPPDATA%\Programs\Blood\bin`

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood --version
```

> **Note:** Blood is `0.x` pre-alpha software. BloodPad's `package.blood` pins `toolchain: "0.0.25"`.

## Clone, Run & Build

```sh
git clone https://github.com/niklasfp/bloodpad.git
cd bloodpad

# Launch BloodPad in development mode
blood run

# Build an optimized release binary
blood build --release

# Or output the release binary to a specific path
blood build --release -o /tmp/bloodpad-release
```

Verify the version and toolchain info of your build:

```sh
blood run -- --version
```

## Opening Files & Folders

### From the Command Line

Pass one or more file paths directly to BloodPad, optionally overriding the startup theme or loading a custom syntax grammar:

```sh
blood run -- /path/to/main.blood
blood run -- /path/to/app.ts /path/to/cluster-50mb.log --theme github-black
blood run -- --theme boreal-aurora
```

Files larger than `4 MiB` (configurable in **Settings → Large Files**) automatically open in **64 KiB Paged LRU mode** (`PAGED 64K`) without loading the entire file into RAM.

### Inside the App

- **Open files:** Press `⌘O` (macOS) or `Ctrl+O` (Linux/Windows), pick from **File → Open Recent**, click **Open File…** on the Home page, or drag and drop files onto the window (on macOS, dropping a `.tmLanguage.json` or `.tmLanguage` file automatically installs and activates that syntax grammar).
- **Open a folder as a workspace:** Use **File → Open Folder as Workspace…**, click **Open Folder as Workspace…** on the Home page, or run `Open Folder as Workspace…` from the Command Palette (`⌘K` / `Ctrl+K`). Toggle the Workspace sidebar at any time with `⌘B` / `Ctrl+B`.

## CLI Flags Reference

All flags below are passed after `--` when invoking via `blood run -- ...`, or directly to a compiled `bloodpad` binary.

| Flag | Arguments | Description |
|---|---|---|
| `--version`, `-V` | — | Print BloodPad version, build commit SHA, and Blood toolchain |
| `--theme` | `<name>` | Start with a specific theme key or alias (e.g. `obsidian-dark`, `github-black`, `boreal-aurora`, `plastic-blood`; see [Themes & Syntax](themes-and-syntax.md)) |
| `--grammar` | `<path>` | Load a `.tmLanguage.json` syntax grammar file for the current session |
| `--install-grammar` | `<path>` | Install a `.tmLanguage.json` or GitHub Linguist XML `.tmLanguage` grammar into BloodPad's pluggable grammars folder |
| `--install-lang` | `<query>` | Search the VS Code / GitHub Linguist catalog (auto-syncing if needed) and install the best matching language grammar |
| `--list-grammars` | — | List all loaded built-in and pluggable syntax grammars with scopes, extensions, and compiled rule counts |
| `--search-langs` | `[query]` | Search the available VS Code / GitHub Linguist grammar catalog (optional filter, e.g. `--search-langs zig`) |
| `--sync-linguist` | — | Fetch and refresh the full live GitHub Linguist language catalog (`679+` languages) |
| `--perf-report` | `[out.html]` | Run the pure-Blood benchmark suite and write a self-contained HTML performance report (defaults to `perf-report.html`) |
| `--perf-label` | `<label>` | Attach a milestone label to the `--perf-report` history entry |
| `--perf-baseline` | — | Mark the current `--perf-report` run as the comparison baseline for this machine in `perf-history.json` |
| `--perf-no-record` | — | Generate `--perf-report` without appending a point to `perf-history.json` |
| `--bench-large` | `<size_mb>` | Run an end-to-end large-file benchmark (generate, open paged, jump to middle, highlight 40 lines, edit, streaming regex search, streaming atomic save) |
| `--bench-render` | — | Run headless GPU frame-time, syntax tokenization, and Piece Table micro-benchmarks and print JSON to stdout |
| `--snap` | `<out.png>` | Render a single headless Retina 2× GPU screenshot to `<out.png>` |
| `--scene` | `<name>` | Select the built-in scene for `--snap` (defaults to `obsidian-blood`) |
| `--list-scenes` | — | Print all built-in headless `--scene` names |
| `--size` | `<WxH>` | Set viewport dimensions in points for `--snap` (e.g. `--size 1024x720`; default `1380x860`) |
| `--audit` | `<out_dir>` | Run the 7-shot interactive headless visual audit suite (themes, Find/Replace, 50 MiB paged file, narrow viewport, and wheel scroll) into `<out_dir>` |

## Next Steps

- Explore [Features](features.md) for a tour of BloodPad's editing tools.
- Keep [Keyboard Shortcuts](shortcuts.md) handy while learning your workflow.
- Customize your look and languages in [Themes & Syntax Highlighting](themes-and-syntax.md).
