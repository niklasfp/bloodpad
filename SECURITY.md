# Security Policy

## Reporting a Vulnerability

If you discover a security vulnerability in BloodPad, **please do not open a public GitHub issue**.

Instead, report it privately via **GitHub Security Advisories** for this repository:

- Navigate to **Security → Advisories → Report a vulnerability** on [niklasfp/bloodpad](https://github.com/niklasfp/bloodpad/security/advisories/new).

Please include as much of the following as you can:

- BloodPad version / commit SHA (`blood run -- --version`), Blood toolchain version, and OS
- A clear description of the issue and its potential impact
- Minimal reproduction steps (e.g., a crafted file, grammar, or Lua macro script)

We will acknowledge your report and work with you on a coordinated fix before public disclosure.

## Sandboxed Lua Macro Scope

BloodPad executes user macros and buffer scripts inside a pure-Blood **Lua 5.1 VM (`pkg/lua`)** configured with:

- Zero OS capabilities (`caps: []`) and zero FFI bridges — scripts cannot access the filesystem, spawn processes, or make network calls.
- Strict execution bounds (`250,000` VM instruction steps, `64` call depth, `4,096` tables, `4 MiB` VM memory cap).
- Read-Only tab mutation guards and filename sanitization (`[a-z0-9_-]`) for saved macros under `~/.config/bloodpad/macros/`.

Any sandbox escape, path traversal, resource-limit bypass, or unintended host capability exposure in `src/app/macro_lua.blood` is considered a high-priority security issue.

## Pre-Alpha & Upstream Notice

- **Blood `0.x` pre-alpha:** BloodPad is built on Blood `0.0.25`, which is pre-alpha software with no backward-compatibility guarantees prior to 1.0, and upstream cryptography/TLS packages are unaudited.
- **Grammar downloads:** Optional grammar downloads (`--install-lang`, `--sync-linguist`, and **Settings → Syntax & Languages**) use the OS-bundled `curl` binary over HTTPS to fetch grammars from official VS Code and GitHub Linguist repositories.
