# Themes & Syntax Highlighting

BloodPad ships with **13 curated themes** (6 matte + 7 real-time GPU-animated) and **18 zero-skipped-rule built-in syntax grammars**, plus one-click installation of hundreds more languages from VS Code and GitHub Linguist.

## Curated Themes (13 Total)

Switch themes live from **Settings → Themes** (`⌘,` / `Ctrl+,`), the **Command Palette** (`⌘K` / `Ctrl+K`), the **View → Theme** menu, or at launch with `--theme <key>`.

### Classic Matte Themes (6)

Matte themes trigger **0% idle display-link wakeups** — the GPU sleeps completely until you type, scroll, or interact.

| Theme Name | `--theme` CLI Key | Aliases | Style |
|---|---|---|---|
| **Obsidian Dark** *(default)* | `obsidian-dark` | *(default fallback)* | Cool slate dark theme with balanced contrast |
| **GitHub Black** | `github-black` | `github`, `black`, `oled`, `pitch-black` | True OLED pitch-black matte surface |
| **Blood Crimson** | `blood-crimson` | `blood`, `crimson` | Deep obsidian-plum base with vivid crimson accents |
| **Classic Light** | `classic-light` | `light`, `classic` | Crisp high-contrast daylight theme |
| **Monokai Pro** | `monokai-pro` | `monokai` | Warm charcoal with classic Monokai syntax accents |
| **Solarized Dark** | `solarized-dark` | `solarized` | Precision teal-navy Solarized Dark palette |

### Hardware-Accelerated GPU-Animated Themes (7)

GPU-animated themes render smooth 60 FPS Gouraud vertex meshes and feathered vector lighting behind translucent surfaces while keeping code legible and responsive.

| Theme Name | `--theme` CLI Key | Aliases | Visual Effect |
|---|---|---|---|
| **Boreal Aurora** | `boreal-aurora` | `boreal`, `aurora`, `aurora-gpu`, `glass`, `gpu` | Flowing glacial Northern Lights over Arctic midnight |
| **Plastic Blood** | `plastic-blood` | `plastic`, `liquid-blood` | Signature glossy sculpted liquid crimson lacquer |
| **Bioluminescent Abyss** | `bioluminescent-abyss` | `abyss`, `bio-abyss` | Deep-sea underwater caustic rays and drifting luminous spores |
| **Volcanic Forge** | `volcanic-forge` | `volcanic`, `forge` | Basalt obsidian with breathing magma fissures and rising embers |
| **Sakura Twilight** | `sakura-twilight` | `sakura`, `twilight` | Kyoto dusk plum sky with gently drifting cherry blossom petals |
| **Synthwave Horizon** | `synthwave-horizon` | `synthwave`, `horizon` | Perspective laser grid and warm retro-horizon bloom |
| **Solar Silk** *(Light GPU)* | `solar-silk` | `silk`, `light-gpu` | Sunlit alabaster paper with slow-flowing champagne and sky-prism silk |

```sh
blood run -- --theme github-black
blood run -- --theme plastic-blood
```

## Built-In Syntax Grammars (18 Languages)

All 18 built-in grammars run on Blood's linear-time `pkg/regex` engine with **zero skipped rules** and automatic file-extension detection.

| # | Language | Syntax Scope | File Extensions |
|---|---|---|---|
| 1 | **Blood** | `source.blood` | `.blood` |
| 2 | **TypeScript** | `source.ts` | `.ts`, `.tsx`, `.js`, `.jsx`, `.mjs` |
| 3 | **Rust** | `source.rust` | `.rs` |
| 4 | **Python** | `source.python` | `.py`, `.pyi` |
| 5 | **JSON** | `source.json` | `.json`, `.tmLanguage.json`, `.jsonl` |
| 6 | **C / C++** | `source.c` | `.c`, `.h`, `.cpp`, `.hpp`, `.cc`, `.cxx` |
| 7 | **C#** | `source.cs` | `.cs`, `.csx`, `.cake` |
| 8 | **Go** | `source.go` | `.go` |
| 9 | **Java** | `source.java` | `.java` |
| 10 | **Swift** | `source.swift` | `.swift` |
| 11 | **SQL** | `source.sql` | `.sql` |
| 12 | **Shell** | `source.shell` | `.sh`, `.bash`, `.zsh`, `.ksh` |
| 13 | **YAML** | `source.yaml` | `.yml`, `.yaml` |
| 14 | **HTML** | `text.html.basic` | `.html`, `.htm`, `.xhtml` |
| 15 | **XML** | `text.xml` | `.xml`, `.svg`, `.csproj`, `.fsproj`, `.props`, `.targets`, `.plist`, `.xaml` |
| 16 | **Markdown** | `text.html.markdown` | `.md`, `.markdown` |
| 17 | **Log File** | `text.log` | `.log` |
| 18 | **Plain Text** | `text.plain` | `.txt` |

Click the language name or active syntax scope in the bottom status bar to switch languages or open the **Syntax Scope Inspector**.

## Installing More Languages

BloodPad's syntax highlighter supports both **VS Code `.tmLanguage.json`** grammars and **GitHub Linguist Apple XML Plist `.tmLanguage`** grammars (converted natively in pure Blood).

### Via the UI (`Settings → Syntax & Languages`)

1. Open **Settings** (`⌘,` / `Ctrl+,`) and select **Syntax & Languages** (which explains compatibility with TextMate `.tmLanguage` / `.tmLanguage.json` grammar files).
2. Browse or filter the **40+ curated extra languages** (Ruby, PHP, CSS, SCSS, Lua, Dockerfile, Makefile, Zig, Kotlin, TOML, Elixir, Haskell, Terraform/HCL, Svelte, Vue, WGSL, and more) and click **Install**.
3. Click **Fetch GitHub Linguist Catalog** to sync the full live catalog of **679+ languages**, then install any language in one click.
4. To load a local grammar file, click **Load Syntax Grammar…** (or on macOS, drag and drop a `.tmLanguage.json` / `.tmLanguage` file directly onto the BloodPad window).

### Via the CLI

```sh
# List all currently loaded built-in and pluggable grammars
blood run -- --list-grammars

# Search the curated / synced grammar catalog
blood run -- --search-langs zig
blood run -- --search-langs toml

# Sync the full live GitHub Linguist catalog (679+ languages)
blood run -- --sync-linguist

# Download and install a language directly by name or extension
blood run -- --install-lang zig
blood run -- --install-lang dockerfile

# Install a local VS Code .tmLanguage.json or GitHub Linguist XML .tmLanguage file
blood run -- --install-grammar /path/to/Kotlin.tmLanguage

# Temporarily load a .tmLanguage.json grammar for a single launch
blood run -- main.zig --grammar /path/to/zig.tmLanguage.json
```

## Pluggable Grammars Folder

Installed grammars are stored as `.tmLanguage.json` files in BloodPad's cross-platform grammars directory:

- **macOS / Linux:** `~/.config/bloodpad/grammars/` (or `$XDG_CONFIG_HOME/bloodpad/grammars/`)
- **Windows:** `%APPDATA%\bloodpad\grammars\`

BloodPad automatically scans this directory (and 1-level / `syntaxes/` subdirectories) at startup:

- Dropping any `.tmLanguage.json`, `.json`, `.tmLanguage`, or `.plist` grammar file into this folder makes it available immediately on next launch — or live without restarting via **Language → Reload Grammars Folder**.
- If a custom grammar has the same `scopeName` as a built-in grammar (e.g. `source.cs` or `source.ts`), your custom grammar cleanly overrides the built-in definition.
- You can remove installed pluggable grammars at any time from **Settings → Syntax & Languages**.
