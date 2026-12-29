---
name: bloodpad-sync
description: >-
  Check for new Blood toolchain releases, detect pkg/ui, pkg/ui.desktop, pkg/regex,
  pkg/lua, and pkg/verify API drift against BloodPad (desktop GPU only), and run
  PR-driven Blood toolchain upgrades without ever modifying main directly.
---

# BloodPad Toolchain & API Sync Skill

Use this skill whenever the user wants to:
- Check whether a newer Blood compiler or first-party package release is available (`blood update --check`)
- Audit BloodPad's dependencies (`pkg/ui`, `pkg/ui.desktop`, `pkg/ui.tokens`, `pkg/regex`, `pkg/lua`, `pkg/verify`) and desktop GPU surface (`ui.Style`, `ui.SurfaceMode`, `ui.Glass`, `ui.kit/*`) for API drift or new capabilities
- Generate a GitHub-ready Markdown Drift & Update Report
- Upgrade BloodPad's pinned `toolchain` (`package.blood`), `BUILD_TOOLCHAIN` (`src/app/model.blood`), and `package.lock` via a **dedicated Pull Request** (never committing directly to `main`)

## Golden Rules

1. **Read-only check first:** Never run `--sync-apply`, `--sync-pr`, `blood update`, or `blood pkg update` automatically during a check or scheduled monitor run. Always start with the read-only drift report and summarize findings for the user before making changes.
2. **Never modify `main` directly:** Every Blood toolchain/lockfile upgrade must happen on a dedicated branch (`chore/sync-blood-v<NEW>`) and be reviewed through a labeled GitHub PR (see `.agents/skills/bloodpad-pr/SKILL.md`).
3. **100% Pure Blood & Desktop GPU Only:** BloodPad's sync engine lives in `src/sync/sync.blood` (exposed via `--sync-*` CLI flags). Do not add shell/Python/JS scripts, and never propose or wire `pkg/tui`, `pkg/terminal`, `pkg/ui.terminal`, `pkg/vt`, or `pkg/pty`.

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

Present a concise **Update & Drift Summary** to the user:
- Pinned `package.blood` toolchain & `package.lock` tag vs. default installed & latest upstream Blood release
- Added/removed `pkg.sig` symbols across `pkg/ui`, `pkg/ui.desktop`, `pkg/ui.tokens`, `pkg/regex`, `pkg/lua`, `pkg/verify`
- New `ui.kit/*` modules and unused/new `ui.Style`, `ui.Glass`, or `ui.SurfaceMode` options
- Migration guide & rewrite pass pointers (`~/.blood/toolchains/v<NEW>/share/migrations/UPGRADE.md`, `api-diff.txt`, `blood rewrite --to <NEW> --from <OLD>`)

## 2. PR-Driven Upgrade Workflow (After Approval)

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
6. If everything passes, commits on `chore/sync-blood-v<NEW>`, pushes the branch, opens a labeled GitHub PR (`enhancement`, `ui`) with the generated Drift Report body, and publishes the offscreen GPU screenshots as a `"Visual Review"` GitHub PR Artifact via `gh pr-artifact publish`.

### Manual step-by-step migration flow (when breaking changes require edits)

If `--sync-pr` stops on `blood check` or `blood test` due to breaking Blood changes:
1. Stay on the `chore/sync-blood-v<NEW>` branch (or create it via `git checkout -b chore/sync-blood-v<NEW>`).
2. Read `~/.blood/toolchains/v<NEW>/share/migrations/UPGRADE.md` and `api-diff.txt`.
3. Preview and apply compiler rewrites if available:
   ```text
   BLOOD_TOOLCHAIN=<NEW> blood rewrite --to <NEW> --from <OLD>
   BLOOD_TOOLCHAIN=<NEW> blood rewrite --to <NEW> --from <OLD> --apply
   ```
4. Apply any remaining API adjustments manually, then run the full verification & visual audit gate:
   ```text
   BLOOD_TOOLCHAIN=<NEW> blood run -- --sync-verify --sync-target <NEW>
   ```
5. Visually inspect the captured Retina 2x PNGs in the temp audit directory, commit, push, open a labeled PR following `.agents/skills/bloodpad-pr/SKILL.md`, and attach `"Visual Review"` via `gh pr-artifact publish`.

## 3. Scheduled / CI Monitoring

- GitHub Actions: `.github/workflows/sync-blood.yml` runs a weekly read-only `--sync-blood --sync-markdown` check (publishing the Drift Report to the workflow summary) and supports manual `workflow_dispatch` runs in either `check` (read-only) or `pr` mode.
- Local/chat monitoring: run `blood run -- --sync-blood --sync-notify` or use `/schedule` to run read-only checks periodically and report back before taking any upgrade action.
