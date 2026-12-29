# Keyboard Shortcuts

BloodPad uses platform-native modifiers by default: `⌘` (Command), `⌥` (Option), `⇧` (Shift), and `⌃` (Control) on **macOS**, and `Ctrl`, `Alt`, and `Shift` on **Linux & Windows**.

You can customize navigation behavior (including **Native** vs **PC Standard** keymap profiles, **Smart Home**, **camelCase/snake_case subword navigation**, and **macOS Emacs `⌃` keys**) in **Settings → Keybindings** (`⌘,` / `Ctrl+,`).

## File & Tabs

| Action | macOS | Linux / Windows |
|---|---|---|
| New File / New Tab | `⌘N` or `⌘T` | `Ctrl+N` or `Ctrl+T` |
| Open File… | `⌘O` | `Ctrl+O` |
| Save | `⌘S` | `Ctrl+S` |
| Save As… | `⇧⌘S` | `Ctrl+Shift+S` |
| Close Active Tab | `⌘W` | `Ctrl+W` |
| Reopen Closed Tab | `⇧⌘T` | `Ctrl+Shift+T` |
| Next Tab | `⌃Tab` | `Ctrl+Tab` |
| Previous Tab | `⌃⇧Tab` | `Ctrl+Shift+Tab` |
| Context Menu (Tab or Editor) | Right-click or `⌃+Click` | Right-click or `Ctrl+Click` |

## Edit & Selection

| Action | macOS | Linux / Windows |
|---|---|---|
| Undo | `⌘Z` | `Ctrl+Z` |
| Redo | `⇧⌘Z` or `⌘Y` | `Ctrl+Shift+Z` or `Ctrl+Y` |
| Cut / Copy / Paste | `⌘X` / `⌘C` / `⌘V` | `Ctrl+X` / `Ctrl+C` / `Ctrl+V` |
| Select All | `⌘A` | `Ctrl+A` |
| Select Current Line | `⌘L` | `Ctrl+L` |
| Select Next Occurrence (Multi-Cursor) | `⌘D` | `Ctrl+D` |
| Add Caret at Cursor | `⌥+Click` | `Alt+Click` |
| Rectangular Column Selection | `⌥+Drag` | `Alt+Drag` |
| Clear Extra Carets | `Esc` | `Esc` |
| Duplicate Line | `⇧⌘D` | `Ctrl+Shift+D` |
| Delete Line | `⇧⌘K` | `Ctrl+Shift+K` |
| Move Line Up / Down | `⌥↑` / `⌥↓` | `Alt+↑` / `Alt+↓` |
| Toggle Line Comment | `⌘/` | `Ctrl+/` |
| Indent / Outdent | `Tab` / `⇧Tab` | `Tab` / `Shift+Tab` |
| Toggle Insert / Overwrite Mode | `Insert` | `Insert` |
| Delete Word Left / Right | `⌥⌫` / `⌥⌦` | `Ctrl+Backspace` / `Ctrl+Delete` |
| Delete to Line Start / End | `⌘⌫` / `⌘⌦` | `Ctrl+Shift+Backspace` / `Ctrl+Shift+Delete` |

### Cursor Navigation

Hold `⇧` / `Shift` with any navigation key below to extend the selection.

| Action | macOS (Native) | Linux / Windows (or PC Standard) |
|---|---|---|
| Word Left / Right | `⌥←` / `⌥→` | `Ctrl+←` / `Ctrl+→` |
| Subword Left / Right (`camelCase` / `snake_case`) | `⌃←` / `⌃→` | `Alt+←` / `Alt+→` |
| Line Start (Smart Home) / Line End | `⌘←` / `⌘→` (or `Home` / `End`) | `Home` / `End` |
| Start / End of Document | `⌘↑` / `⌘↓` (or `⌘Home` / `⌘End`) | `Ctrl+Home` / `Ctrl+End` |
| Scroll Viewport Up / Down 1 Line | `⌃↑` / `⌃↓` | `Ctrl+↑` / `Ctrl+↓` |
| Page Up / Page Down | `PageUp` / `PageDown` | `PageUp` / `PageDown` |

> **macOS Emacs Control Keys:** When enabled in **Settings → Keybindings** (on by default on macOS), `⌃A` (line start), `⌃E` (line end), `⌃K` (delete to line end), `⌃B`/`⌃F`/`⌃P`/`⌃N` (left/right/up/down), `⌃H` (backspace), and `⌃D` (forward delete) are active in the editor.

## Search & Navigation

| Action | macOS | Linux / Windows |
|---|---|---|
| Find… | `⌘F` | `Ctrl+F` |
| Find & Replace… | `⌥⌘F` | `Ctrl+H` |
| Find in All Open Tabs… | `⇧⌘F` | `Ctrl+Shift+F` |
| Incremental Search Bar | `⌃⌥I` | `Ctrl+Alt+I` |
| Find Next / Previous (in Find or Incremental bar) | `Enter` / `⇧Enter` | `Enter` / `Shift+Enter` |
| Close Find / Incremental Bar / Search Drawer | `Esc` | `Esc` |
| Go to Line… | `⌘G` | `Ctrl+G` |
| Jump to Matching Bracket | `⇧⌘M` (menu) | `Ctrl+M` |
| Toggle Bookmark at Line | `⌘F2` | `Ctrl+F2` |
| Next / Previous Bookmark | `F2` / `⇧F2` | `F2` / `Shift+F2` |
| Mark Word with Highlighter Pen 1–5 | `⌘1` – `⌘5` | `Ctrl+1` – `Ctrl+5` |

## View & Folding

| Action | macOS | Linux / Windows |
|---|---|---|
| Toggle Workspace Sidebar | `⌘B` | `Ctrl+B` |
| Toggle Symbol Outline Sidebar | `⇧⌘O` | `Ctrl+Shift+O` |
| Toggle Side-by-Side Split View | `⌘\` | `Ctrl+\` |
| Toggle Word Wrap | `⌥Z` | View menu / Command Palette |
| Toggle Fold at Current Line | `⌥⌘[` | `Ctrl+Shift+[` |
| Zoom In | `⌘=` | `Ctrl+=` |
| Zoom Out | `⌘-` | `Ctrl+-` |
| Reset Zoom (`13.5 pt`) | `⌘0` | `Ctrl+0` |
| Toggle Developer Tools Side Window | `⌥⌘I` | `Ctrl+Shift+I` |
| Toggle Full Screen | `⌃⌘F` | OS window controls |

## Macros & Tools

| Action | macOS | Linux / Windows |
|---|---|---|
| Command Palette… | `⌘K` | `Ctrl+K` |
| Open Settings… | `⌘,` | `Ctrl+,` |
| Start / Stop Recording Macro (Lua) | `⇧⌘R` | `Ctrl+Shift+R` |
| Playback Last Macro | `⇧⌘P` | `Ctrl+Shift+P` |
| Cancel Dialog / Revert Settings Preview | `Esc` | `Esc` |
| Confirm Dialog / Execute Palette Item | `Enter` | `Enter` |
