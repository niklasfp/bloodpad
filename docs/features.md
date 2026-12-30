# Features

BloodPad combines instant responsiveness and power-user editing utilities with native GPU rendering (Metal on macOS, Vulkan on Linux, Direct3D 12 on Windows) in a single ~4.7 MiB pure-Blood executable.

## Piece Table + 64 KiB Paged Large-File Engine

- **O(1) Piece Table editing:** Every document uses a Piece Table (`Original` + append-only `Add` buffer) with sequential typing coalescing (`37 ns/op` for 10,000 sequential inserts collapsing into 2 pieces) and full undo/redo.
- **Lazy 64 KiB Paged Mode (`PAGED 64K`):** Files larger than `4 MiB` (configurable in **Settings → Large Files**) open lazily via `pread` with a bounded **32 × 64 KiB = 2 MiB** LRU page cache and a sparse newline checkpoint index every `512` lines.
- **Flat memory footprint:** Opening and navigating a **100 MiB** (`810,298`-line) log file uses **~27.6 MiB** physical footprint (`31.84 MiB` RSS) — compared to `1.68 MiB` idle startup.
- **Streaming I/O:** Both **Atomic Save** (`std.sys.AtomicFile`) and **Regex Search** stream in 64 KiB chunks without materializing the full file in RAM.

## Search & Replace

- **Floating Find & Replace bar:** Open with `⌘F` / `Ctrl+F` (Find) or `⌥⌘F` / `Ctrl+H` (Replace).
- **Four search modes:**
  - `Aa` — Match Case
  - `\b` — Whole Word
  - `\n` — **Extended Mode** supporting `\n`, `\r`, `\t`, and `\xNN` byte escapes
  - `.*` — **Regular Expression** powered by linear-time `pkg/regex` (no catastrophic backtracking)
- **Multi-file & multi-tab scopes:**
  - **Find in All Open Tabs** (`⇧⌘F` / `Ctrl+Shift+F`)
  - **Find in Files** powered by `pkg/walk` with folder browser, semicolon/comma-separated glob & path filters (e.g. `*.blood;src/**/*.ts`), a `.gitignore` toggle pill (default on) respecting `.gitignore`, nested `.gitignore`, `.git/info/exclude`, `.ignore`, and global gitignore rules, plus automatic hidden-file, symlink, `.git`, and binary exclusion
  - **Mark All** (`Bookmark All Matching Lines`) directly from the Find bar
- **Collapsible Search Results Drawer:** Groups matches by file with highlighted match previews, resizable drawer height, and click or `↑`/`↓` + `Enter` jump directly to the matching line and column.
- **Incremental Search Bar (`⌃⌥I` / `Ctrl+Alt+I`):** Slim bottom jump-as-you-type strip with live match count, `Aa` case toggle, and **Highlight All**.

## Code Folding

- **Dual-mode folding:** Automatic brace/bracket folding (`{}` / `[]`, ignoring comments and string literals) plus indentation-based folding for Python, YAML, Makefile, CoffeeScript, and Pug.
- **Interactive chrome:** Click gutter chevrons (`▾`/`▸`) or inline `… (N lines)` pills to collapse and expand blocks, or use **Fold All**, **Unfold All**, and **Fold Level 1–4**.
- **Fast navigation:** Uses O(log F) visible-line mapping (`visible_to_logical` / `logical_to_visible`) so cursor movement, scrolling, and minimap rendering skip hidden lines cleanly.

## Side-by-Side Split View

- Toggle a 2-pane split editor with `⌘\` / `Ctrl+\`, or right-click any tab to **Open in Right Split View** or **Clone to Right Split View** (view two parts of the same file simultaneously).
- Independently switch tabs in the right pane or enable **Sync V** (synchronized vertical scrolling) and **Sync H** (synchronized horizontal scrolling) for side-by-side diffs and comparisons.

## Multi-Cursor & Column Selection

- **Select Next Occurrence (`⌘D` / `Ctrl+D`):** Select a word and repeatedly add matching occurrences with live synchronized multi-caret editing.
- **Add Caret (`⌥+Click` / `Alt+Click`):** Place extra carets anywhere in the file.
- **Rectangular Column Selection (`⌥+Drag` / `Alt+Drag`):** Drag vertically or diagonally to select and edit a column block across multiple lines.
- Press `Esc` to collapse extra carets back to the primary cursor.
- **Smart Word Highlighting:** Selecting any single-line token (`2–64` bytes) softly highlights all other visible occurrences in the viewport (configurable in **Settings → Appearance**).

## Folder as Workspace Sidebar

- Open a project folder via **File → Open Folder as Workspace…** and toggle the left sidebar with `⌘B` / `Ctrl+B`.
- Features `.gitignore`-aware lazy directory expansion powered by `pkg/walk` (up to 500 entries per folder, inheriting ancestor `.gitignore`, `.git/info/exclude`, `.ignore`, and global gitignore rules), live ancestor-preserving file filtering, hidden & ignored file visibility toggle, **Search in Workspace Folder**, Refresh, Collapse All, and automatic session persistence.
- Automatically hides dotfiles, `.git`, and `.gitignore`-excluded entries (falling back to hiding `node_modules`, `target`, `__pycache__`, `dist`, and `build` when no ignore rules exist) unless **Show Hidden & Ignored Files** is toggled on.

## Function List / Symbol Outline Sidebar

- Toggle the right-hand Symbol Outline with `⇧⌘O` / `Ctrl+Shift+O`.
- Extracts functions, methods, structs, enums, traits, impls, classes, interfaces, Markdown headings, JSON/YAML keys, and constants across Blood, Rust, TypeScript/JavaScript, Python, Go, C/C++, Java, Swift, Markdown, JSON, and YAML.
- Includes live symbol filtering, **File** vs **A–Z** sorting, active-symbol highlighting as you move the caret, and automatic unfolding when jumping to a symbol inside a collapsed block.

## Five-Pen Highlighters, Bookmarks & Line/Case Batch Ops

- **Five-Pen persistent token highlighters (`⌘1`–`⌘5` / `Ctrl+1`–`Ctrl+5`):** Mark up to 5 distinct words/tokens simultaneously in **Amber**, **Coral**, **Sky**, **Mint**, and **Violet** across the viewport — ideal for tracing IDs, threads, or variables in large logs and source files.
- **Bookmarks:** Click the left gutter or press `⌘F2` / `Ctrl+F2` to toggle bookmark dots; jump with `F2` / `Shift+F2`; batch-process via **Copy / Cut / Remove Bookmarked Lines**, **Remove Unmarked Lines**, and **Invert Bookmarks**.
- **Line & Case operations:** `UPPERCASE`, `lowercase`, `Title Case`, `Invert Case`, Trim Trailing Whitespace, Sort Lines (Asc / Desc / Numeric Asc / Numeric Desc), Remove Duplicate / Consecutive Duplicate / Empty / Whitespace-Only Lines, Join Lines, and Reverse Line Order.

## Encodings, Line Endings & Document Tools

- **Encoding detection & conversion:** Automatic detection, reloading, and atomic saving for **UTF-8**, **UTF-8 BOM**, **UTF-16 LE**, **UTF-16 BE**, **Windows-1252**, and **ISO-8859-1**. Click the encoding pill in the status bar to convert or reload.
- **Line endings:** Detect and convert between **LF**, **CRLF**, and **CR** from the status bar or Edit menu.
- **Tab & file utilities:** **Document Summary…** (lines, words, bytes, characters, selection stats), per-tab **Read-Only Lock (`RO`/`RW`)**, **Rename File…**, **Move to Trash**, **Copy Path**, and **Reveal in Finder / Explorer / File Manager**.
- **Session restore:** Automatically remembers open tabs, caret/scroll positions, bookmarks, language overrides, workspace folder, and unsaved scratchpad `.bak` buffers across restarts.

## External Change Detection & Live Tail (`tail -f`)

- **Auto-detection (~1 s polling):** Clean buffers automatically reload when modified on disk (configurable in Settings). Dirty buffers display a non-destructive top banner with **Reload from Disk** and **Keep** actions.
- **Live Tail (`tail -f`):** Toggle monitoring from **View → Monitoring (Tail -f)**, the Command Palette, or the status bar eye icon. Polls every ~250 ms and incrementally appends new bytes in both in-memory and 64 KiB paged modes, auto-pinning to the bottom (`TAIL`) and pausing cleanly if you scroll up (`TAIL · PAUSED`).

## Command Palette (`⌘K` / `Ctrl+K`)

- Autofocused fuzzy and multi-token search over 100+ context-aware commands (automatically omitting or disabling inapplicable actions), saved `.lua` macros, recent files, all 13 themes, and all active syntax languages.
- Type `:<line>` (e.g. `:250000`) to jump directly to a line number, or start with `>` if you prefer VS Code habits.

## Developer Tools Side Window (`⌥⌘I` / `Ctrl+Shift+I`)

- Opens as a separate native OS side window with **zero overhead when closed**.
- Displays a live sliding-window FPS readout, 60-frame stacked CPU/GPU frame-time sparkline (with `120 Hz` / `60 Hz` reference lines), startup **Time to First Render (TTFR)**, process **Physical Footprint / RSS / CPU %**, Piece Table piece count & 64K LRU cache usage, active caret syntax scope, and **Repaint / Reset / Close** controls.

## Scriptable Lua Macros

- Record editing sequences into editable Lua 5.1 scripts (`⇧⌘R` / `Ctrl+Shift+R`), replay with single-step undo (`⇧⌘P` / `Ctrl+Shift+P`), run `N` times or until EOF, and save reusable `.lua` scripts. See [Macros & Lua Scripting](macros-and-lua.md) for the full `editor.*` API.
