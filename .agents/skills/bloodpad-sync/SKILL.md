---
name: bloodpad-sync
description: >-
  Check for new Blood toolchain releases, detect std/pkg API drift and new capabilities
  worth adopting in BloodPad (desktop GPU only), recommend upgrades/cleanups/new packages,
  and run PR-driven Blood toolchain upgrades without ever modifying main directly.
---

# BloodPad Toolchain & API Sync Skill

Use this skill whenever the user wants to:
- Check whether a newer Blood compiler or first-party package release is available (`blood update --check`)
- Audit BloodPad's dependencies (`std`, `pkg/ui`, `pkg/ui.desktop`, `pkg/ui.tokens`, `pkg/regex`, `pkg/lua`, `pkg/verify`) and desktop GPU surface (`ui.Style`, `ui.SurfaceMode`, `ui.Glass`, `ui.kit/*`) for API drift
- **Identify new or changed Blood APIs, compiler passes, and first-party packages that BloodPad should adopt, simplify with, or add**
- Generate a GitHub-ready Markdown Drift & Update Report
- Upgrade BloodPad's pinned `toolchain` (`package.blood`), `BUILD_TOOLCHAIN` (`src/app/model.blood`), and `package.lock` via a **dedicated Pull Request** (never committing directly to `main`)

## Golden Rules

1. **Read-only check & opportunity audit first:** Never run `--sync-apply`, `--sync-pr`, `blood update`, or `blood pkg update` automatically during a check or scheduled monitor run. Always run `--sync-blood`, read the release notes & API diff, and present a clear **Drift + Adoption Plan** before making changes.
2. **Never modify `main` directly:** Every Blood toolchain/lockfile upgrade must happen on a dedicated branch (`chore/sync-blood-v<NEW>`) and be reviewed through a labeled GitHub PR (see `.agents/skills/bloodpad-pr/SKILL.md`).
3. **Pure-Blood App & Desktop GPU Only:** BloodPad's application and sync engine (`src/sync/sync.blood`, exposed via `--sync-*` CLI flags) stay pure Blood — never propose or wire `pkg/tui`, `pkg/terminal`, `pkg/ui.terminal`, `pkg/vt`, or `pkg/pty`. Support, packaging, and CI scripts outside `src/` use TypeScript, `.mjs`, or shell (per `AGENTS.md`).

## 1. Read-Only Drift & Update Check (Default)

Run the pure-Blood sync checker (if your default `blood` binary enforces a newer minimum checkout pin than `package.blood`, prefix with `BLOOD_TOOLCHAIN=<PINNED>`):

```text
blood run -- --sync-blood
```

Useful read-only modifiers:
- `--sync-markdown` — emit a GitHub-ready Markdown PR description to stdout
- `--sync-pr-body <PATH>` — write the Markdown PR description directly to `<PATH>`
- `--sync-target <VER>` — inspect a specific installed Blood toolchain version (e.g., `0.0.26`)
- `--sync-notify` — deliver a macOS/Linux OS notification if an update or API drift is detected (strictly read-only)
- `--sync-pr --sync-dry-run` — preview the exact branch name, upgrade steps, and PR Markdown body without touching files, git, or GitHub

## 2. Actively Identify What BloodPad Should Adopt or Add (Required)

Do **not** stop at checking whether BloodPad still compiles. Whenever a newer Blood release or target toolchain exists, inspect:

1. **Release notes, third-party notices & full API diff:**
   - Read `~/.blood/toolchains/v<NEW>/share/migrations/UPGRADE.md` (both `Breaking changes & notes` and `Highlights`).
   - Diff `~/.blood/toolchains/v<NEW>/LICENSE`, `~/.blood/toolchains/v<NEW>/THIRD-PARTY-NOTICES.md`, and `~/.blood/toolchains/v<NEW>/UNICODE-LICENSE.txt` against BloodPad's root `THIRD-PARTY-NOTICES.md` (and `src/app/notices.blood` embedded fallback) and refresh them with the new pinned Blood toolchain version.
   - Filter `~/.blood/toolchains/v<NEW>/share/migrations/api-diff.txt` for `std`, `ui`, `ui.desktop`, `ui.tokens`, `regex`, `lua`, `verify`, and BloodPad's watchlist packages.
2. **Existing dependency improvements (`std`, `pkg/ui`, `pkg/ui.desktop`, `pkg/regex`, `pkg/lua`, `pkg/verify`):**
   - Look for new `pkg/ui` / `pkg/ui.desktop` capabilities (`ui.Style` fields, `ui.Glass`, `ui.SurfaceMode`, `ui.FrameRate`, `HostCap`, `ui.kit/*` controls, native menu/window/file-dialog APIs) that can improve UX/FPS or **shrink/replace custom C FFI workarounds in `src/native/macos_menu.c`**.
   - Look for faster or zero-alloc `pkg/regex` / `std` APIs (e.g., scratch-buffer regex matching, new `Bytes` / `Option` / `Vec` / `Fs` helpers) that can simplify or speed up hot paths (`src/editor/`, `src/syntax/`).
   - Look for new compiler passes or manifest cleanups (e.g., `blood rewrite --to <NEW> --from <OLD>`, `--pass drop-batches`, new `blood lint` checks).
3. **BloodPad editor watchlist & brand-new `blood guide packages`:**
   - Check the `--sync-blood` **Editor Watchlist** section (`tree_sitter`, `diff`, `fuzzy`, `watch`, `walk`, `syntax`, `md`, `svg`, `image`) and any packages listed under `NEW in v<NEW>`.
   - Specifically evaluate high-value roadmap candidates when they change:
     - `pkg/tree_sitter`: check whether `ExtScanner` is now a user-implementable trait and `.bstb` v2 grammar packs are available for hybrid AST highlighting/folding/outline.
     - `pkg/watch` / `pkg/walk`: check whether they can replace polling or custom directory traversal in `src/editor/watch.blood`, `src/editor/search.blood`, and `src/app/folder_tree.blood`.
     - `pkg/fuzzy` / `pkg/diff`: check whether they can power Command Palette / Quick Open scoring or an in-editor Diff View.
     - `pkg/md` / `pkg/svg` / `pkg/image`: check whether they enable rich Markdown preview or crisp vector/image inspection.
   - Ignore terminal-only packages (`tui`, `terminal`, `ui.terminal`, `vt`, `pty`).

### Present a Prioritized 3-Tier Recommendation to the User

Before modifying any files or opening an upgrade PR, summarize findings in three clear buckets and ask which items to fold into the upgrade PR vs. split into follow-up PRs:

1. **Must-Fix Breaking Changes** — compiler/std/package breaks required to pass `blood check`, `blood lint`, and `blood test`.
2. **Adopt Now (Quick Wins & Cleanups)** — low-risk new APIs, lint/manifest cleanups, perf wins, or FFI simplifications that fit cleanly into the upgrade PR.
3. **Worth Considering (New Features / Packages)** — larger capabilities or newly ready watchlist packages (e.g. `pkg/watch`, `pkg/fuzzy`, `pkg/diff`, `pkg/tree_sitter`) best delivered in dedicated follow-up feature PRs.

## 3. PR-Driven Upgrade Workflow (After Approval)

### Automated single-command PR flow

On a clean git working tree:

```text
blood run -- --sync-pr
```

(Pass `--sync-target <VER>` to target a specific version.)

This executes the complete PR-safe pipeline:
1. Refuses to run on a dirty working tree.
2. Creates/checks out branch `chore/sync-blood-v<NEW>` (never commits directly to `main`).
3. Updates Blood if a newer release is available (`blood update`), bumps `package.blood` `toolchain` and `src/app/model.blood` `BUILD_TOOLCHAIN`, and runs `blood pkg update && blood pkg lock`.
4. Runs the full BloodPad verification gate (`blood check`, `blood lint`, `blood test`, `blood build --release`) plus headless Retina 2x GPU `--audit` into a temporary directory outside the repo.
5. If any step fails (e.g., breaking compiler/API migration needed), stops cleanly **before pushing**, keeps `chore/sync-blood-v<NEW>` checked out, and prints the exact failing step plus `UPGRADE.md` and `blood rewrite` instructions.
6. If everything passes, commits on `chore/sync-blood-v<NEW>`, pushes the branch, opens a labeled GitHub PR (`enhancement`, `ui`) with the generated Drift Report + Adoption Opportunities body, and publishes the offscreen GPU screenshots as a `"Visual Review"` GitHub PR Artifact via `gh pr-artifact publish`.

### Manual step-by-step migration flow (when breaking changes or adoptions require edits)

If `--sync-pr` stops on `blood check` / `blood test`, or you are also adopting approved quick wins from Section 2:
1. Stay on the `chore/sync-blood-v<NEW>` branch (or create it via `git checkout -b chore/sync-blood-v<NEW>`).
2. Preview and apply compiler rewrites if available:
   ```text
   BLOOD_TOOLCHAIN=<NEW> blood rewrite --to <NEW> --from <OLD>
   BLOOD_TOOLCHAIN=<NEW> blood rewrite --to <NEW> --from <OLD> --apply
   ```
3. Apply required breaking-change fixes, refresh `THIRD-PARTY-NOTICES.md` (and `src/app/notices.blood` fallback) from `~/.blood/toolchains/v<NEW>/{LICENSE,THIRD-PARTY-NOTICES.md,UNICODE-LICENSE.txt}`, and apply any user-approved Tier 2 adoptions.
4. Run the full verification & visual audit gate:
   ```text
   BLOOD_TOOLCHAIN=<NEW> blood run -- --sync-verify --sync-target <NEW>
   ```
5. Visually inspect the captured Retina 2x PNGs in the temp audit directory, commit, push, open a labeled PR following `.agents/skills/bloodpad-pr/SKILL.md`, and attach `"Visual Review"` via `gh pr-artifact publish`. Document both what was adopted in the PR and any deferred Tier 3 opportunities in the PR body.

## 4. Scheduled / CI Monitoring

- GitHub Actions: `.github/workflows/sync-blood.yml` runs a weekly read-only `--sync-blood --sync-markdown` check (publishing the Drift Report + Adoption Opportunities to the workflow summary) and supports manual `workflow_dispatch` runs in either `check` (read-only) or `pr` mode.
- Local/chat monitoring: run `blood run -- --sync-blood --sync-notify` or use `/schedule` to run read-only checks periodically and report back with the 3-tier Adoption Plan before taking any upgrade action.
