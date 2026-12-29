---
name: bloodpad-pr
description: >-
  Use when creating, updating, or reviewing pull requests in BloodPad — enforces PR labeling,
  the Blood verification gate, and attaching UI screenshots as GitHub PR Artifacts
  (`gh pr-artifact publish`) instead of committing them to the repository.
---

# BloodPad Pull Request Workflow

Follow this workflow whenever creating or updating a pull request in `niklasfp/bloodpad`.

## 1. Run the Verification Gate First

Pass the full Blood verification gate before opening or updating a PR:

```sh
export PATH="$HOME/.blood/bin:$PATH"
blood check && blood lint && blood test && blood build --release -o /tmp/bloodpad
```

Require `0` lint findings and `100%` passing tests before pushing.

## 2. Always Label Every PR

Every PR in this repository **must** carry at least one appropriate GitHub label.

1. Check existing repository labels (`gh label list`) before creating or updating the PR.
2. Apply all relevant labels when creating the PR (e.g. `labels: [...]` in `pull_request_create` or `addLabels` in `pull_request_update`):
   - `bug` — bug fixes
   - `enhancement` — new features or user-facing improvements
   - `refactor` — structural/codebase reorganization without behavior change
   - `ui` — desktop GPU UI, chrome, themes, menus, modals, or layout changes
   - `documentation` — `README.md`, `AGENTS.md`, skills, or docs updates
   - `accessibility` — keyboard navigation, focus, contrast, or a11y fixes
   - `performance` — throughput, memory, TTFR, or benchmark improvements
3. If an essential category label (such as `refactor`, `ui`, or `performance`) does not exist yet in the repository, create it (`gh label create ...`) and apply it.

## 3. UI Changes: Attach Screenshots as GitHub PR Artifacts (Never Commit)

Whenever a PR modifies user-visible UI (`src/ui/`, themes, GPU FX, DevTools, modals, menus, `src/native/macos_menu.c`, fonts, layouts, etc.):

1. **Capture Retina 2× GPU screenshots into a temp directory** (e.g. `/tmp/`) using the built release binary or `blood run --release` (see `.agents/skills/blood-ui-audit/SKILL.md`):
   ```sh
   blood build --release -o /tmp/bloodpad
   /tmp/bloodpad --list-scenes
   /tmp/bloodpad --snap /tmp/pr-obsidian.png --scene obsidian-blood
   /tmp/bloodpad --snap /tmp/pr-settings.png --scene settings-modal
   ```
   Use `--audit /tmp/bloodpad-audit` when multiple scenes are affected.
2. **Visually inspect every PNG** (`read_file`) to confirm there is no clipping, overlap, stale frame, or broken contrast.
3. **Never commit PR review screenshots into Git.** Keep them in `/tmp/`. (Only regenerate `assets/*.png` when explicitly updating README showcase images.)
4. **Publish the screenshots as a GitHub PR Artifact** using `gh pr-artifact publish` so reviewers can inspect them right inside the PR's Artifacts view without bloating Git history:
   ```sh
   cat <<'EOF' > /tmp/pr-visual-review.md
   # Visual Verification

   ## Scene 1 — Obsidian Dark
   ![Obsidian Dark](/tmp/pr-obsidian.png)

   ## Scene 2 — Settings Modal
   ![Settings Modal](/tmp/pr-settings.png)
   EOF

   gh pr-artifact publish <PR_NUMBER> /tmp/pr-visual-review.md \
     --name "Visual Review" \
     --attach /tmp/pr-obsidian.png \
     --attach /tmp/pr-settings.png
   ```
   - Re-running `gh pr-artifact publish` with the same `--name` updates the artifact in place for the latest head commit.
   - Mention the attached `"Visual Review"` PR artifact in the PR body or review summary.
