# Macros & Lua Scripting

BloodPad includes a built-in **Lua 5.1 macro and scripting engine** powered by Blood's pure-Blood `pkg/lua` VM. Every recorded editing macro compiles into a clean, readable Lua script that you can inspect, edit, replay multiple times, and save for reuse.

## Recording & Replaying Macros

1. **Start recording:** Press `⇧⌘R` (macOS) or `Ctrl+Shift+R` (Linux/Windows), or choose **Edit → Macro (Lua) → Start Recording Macro**. A red `● REC (N)` pill appears in the status bar showing the recorded step count.
2. **Perform your edits:** Typing, cursor movement, line operations, comments, case transforms, bookmarks, and jumps are captured. Consecutive typed characters are automatically coalesced into clean `editor.insert("...")` calls.
3. **Stop recording:** Press `⇧⌘R` / `Ctrl+Shift+R` again (or click the `● REC` pill).
4. **Playback:** Press `⇧⌘P` / `Ctrl+Shift+P` to replay the last recorded macro. The entire playback applies as a **single atomic Undo step** (`⌘Z` / `Ctrl+Z` reverts the whole macro cleanly).

### Running Multiple Times or Until EOF

Open **Run Macro Multiple Times…** from **Edit → Macro (Lua)** or the Command Palette (`⌘K` / `Ctrl+K`) to:

- Preview the generated Lua script before running.
- Run the macro **N times** (up to `10,000` repetitions).
- Run **Until End of File (EOF)** (safety cap of `2,000` iterations; stops automatically when the caret reaches EOF or if an iteration makes no change to buffer length, caret, or anchor).

### Editing & Running Arbitrary Lua Scripts

- **Open Last Macro in Tab:** Opens the recorded Lua source in a new editor tab so you can add loops, conditionals, or string processing.
- **Run Current Buffer as Lua Script:** Executes the currently active tab directly as a Lua 5.1 script against the buffer.

## Saving & Reusing `.lua` Macros

Choose **Save Last Macro as Lua…** (via **Edit → Macro (Lua)** or Command Palette) to persist a macro by name. Names are sanitized to lowercase `[a-z0-9_-]` (up to 64 characters) and written atomically to:

- **macOS / Linux:** `~/.config/bloodpad/macros/<name>.lua` (or `$XDG_CONFIG_HOME/bloodpad/macros/`)
- **Windows:** `%APPDATA%\bloodpad\macros\<name>.lua`

All `.lua` files in that directory appear automatically in the **Command Palette** (`⌘K` / `Ctrl+K`) as `Macro: Run Saved Macro: <name>`.

## Sandboxed Security Model (`pkg/lua`)

Every macro runs inside an isolated, pure-Blood **Lua 5.1 VM** (`pkg/lua`) designed to keep untrusted or buggy scripts safe:

- **Zero OS capabilities (`caps: []`) & zero FFI:** Macros have no filesystem access, no shell/process execution, no network access, and no `io`/`os` escape hatches. The only bridge to the host is BloodPad's `editor.*` table.
- **Strict resource limits (`lua.Limits`):**
  - `max_steps`: **250,000** VM instructions (prevents infinite loops from freezing the editor)
  - `max_depth`: **64** nested call frames
  - `max_tables`: **4,096** Lua tables
  - `max_mem_bytes`: **4 MiB** (`4,194,304` bytes) VM memory cap
  - Per-line read cap: `1 MiB`; case-transform cap: `4 MiB`; buffered toast cap: `64`
- **Read-Only & Paged protection:** Any mutating `editor.*` call fails safely with `"Document is read-only"` on Read-Only tabs, and in-memory macro execution is disabled on 64 KiB paged tabs.

## Complete `editor.*` Lua API Reference

All line and column numbers returned by or passed to `editor.*` are **1-based**; raw byte offsets are **0-based**.

### Read APIs

| Method | Signature | Description |
|---|---|---|
| `editor.get_line` | `(n: number) -> string \| nil` | Returns the text of 1-based line `n` (without line ending), or `nil` if out of range |
| `editor.get_selection` | `() -> string` | Returns the currently selected text, or `""` if no selection |
| `editor.get_text` | `() -> string` | Returns the full buffer contents as a UTF-8 string |
| `editor.get_caret` | `() -> line, col, byte_offset` | Returns three numbers: 1-based `line`, 1-based `col`, and 0-based `byte_offset` |
| `editor.line_count` | `() -> number` | Returns the total number of lines in the document |
| `editor.get_path` | `() -> string` | Returns the file path on disk (or `""` for unsaved tabs) |
| `editor.get_language` | `() -> string` | Returns the active syntax language name (e.g. `"Blood"`, `"TypeScript"`) |

### Edit APIs *(Read-Only Guarded)*

| Method | Signature | Description |
|---|---|---|
| `editor.insert` | `(s: string)` | Inserts `s` at the caret (replacing any active selection) |
| `editor.replace_selection` | `(s: string)` | Replaces the active selection with `s` (or inserts at caret if empty) |
| `editor.backspace` | `()` | Deletes the selection or one UTF-8 character/CRLF before the caret |
| `editor.delete` | `()` | Deletes the selection or one UTF-8 character/CRLF after the caret |
| `editor.newline` | `()` | Inserts the document's line ending (`LF` / `CRLF` / `CR`) |
| `editor.indent` | `()` | Inserts one indent unit or indents all selected lines |
| `editor.outdent` | `()` | Removes one leading indent level from the current line or selected lines |
| `editor.duplicate_line` | `()` | Duplicates the current line below itself |
| `editor.delete_line` | `()` | Deletes the entire current line |
| `editor.move_line_up` | `()` | Swaps the current line with the line above |
| `editor.move_line_down` | `()` | Swaps the current line with the line below |
| `editor.toggle_comment` | `()` | Toggles the language's line comment prefix on the current or selected lines |
| `editor.uppercase` | `()` | Converts selection (or word/line at caret) to `UPPERCASE` |
| `editor.lowercase` | `()` | Converts selection (or word/line at caret) to `lowercase` |
| `editor.title_case` | `()` | Converts selection (or word/line at caret) to `Title Case` |
| `editor.invert_case` | `()` | Inverts letter casing of selection (or word/line at caret) |

### Navigation & Mark APIs

| Method | Signature | Description |
|---|---|---|
| `editor.move` | `(dir: string, extend?: boolean)` | Moves the caret (`extend = true` extends selection). Valid `dir` values: `"left"`, `"right"`, `"up"`, `"down"`, `"home"`, `"end"`, `"word_left"`, `"word_right"`, `"doc_start"`, `"doc_end"` |
| `editor.goto_line` | `(n: number)` | Jumps to the start of 1-based line `n` (clamped to `[1, line_count]`) |
| `editor.select_line` | `()` | Selects the entire current line including its trailing line ending |
| `editor.select_all` | `()` | Selects the entire document |
| `editor.find_next` | `(q: string) -> boolean` | Searches forward from the caret for literal substring `q`; selects it and returns `true` if found, else `false` |
| `editor.toggle_bookmark` | `()` | Toggles a bookmark on the current line |

### UI API

| Method | Signature | Description |
|---|---|---|
| `editor.toast` | `(msg: string)` | Displays a status-bar notification message when the macro completes |

## Practical Examples

### 1. Number Every Line in the Document

```lua
-- Prefix every line with a zero-padded line number (e.g. "001: ")
local total = editor.line_count()
for i = 1, total do
    editor.goto_line(i)
    editor.insert(string.format("%03d: ", i))
end
editor.toast("Numbered " .. tostring(total) .. " lines")
```

### 2. Wrap Selection in Double Quotes

```lua
-- Wrap the current selection in quotes, or report if nothing is selected
local sel = editor.get_selection()
if #sel == 0 then
    editor.toast("Select some text first")
else
    editor.replace_selection('"' .. sel .. '"')
    editor.toast("Wrapped selection in quotes")
end
```

### 3. Bookmark Every `TODO` Occurrence

```lua
-- Scan from the top of the file and bookmark every line containing "TODO"
editor.move("doc_start", false)
local hits = 0
while editor.find_next("TODO") do
    editor.toggle_bookmark()
    hits = hits + 1
end
editor.toast("Bookmarked " .. tostring(hits) .. " TODO(s)")
```
