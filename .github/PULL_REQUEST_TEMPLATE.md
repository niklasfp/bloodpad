## Summary

<!-- Briefly describe what this PR changes and why. -->

## Related Issue

<!-- Fixes #... (optional) -->

## Checklist

- [ ] **100% Pure Blood:** No Python, TypeScript, JS/MJS, or shell scripts introduced (only `.blood` files, docs/assets, or the existing `src/native/macos_menu.c` FFI shim).
- [ ] **Verification Gate Passed:**
  - [ ] `blood check`
  - [ ] `blood lint` (`0` findings)
  - [ ] `blood test` (100% passing)
  - [ ] `blood build --release`
- [ ] **UI Changes Visually Audited *(if touching `src/ui/`, `src/native/`, themes, chrome, modals, or menus)*:**
  - [ ] Captured offscreen Retina 2× PNGs to a temp directory outside the repo (`blood run --release -- --snap /tmp/.../shot.png --scene ...`) and visually inspected them.
  - [ ] Attached screenshots to this PR via **GitHub PR Artifacts** (`gh pr-artifact publish`) — **no** review screenshots committed to the repo.
- [ ] **Labels Applied:** Appropriate GitHub labels set on this PR (e.g., `bug`, `enhancement`, `refactor`, `ui`, `documentation`, `performance`).
- [ ] **Clean Diff:** No `.blood/`, `.blood-db/`, compiled binaries, or `.env` files committed.
