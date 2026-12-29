# Brand Assets & GitHub Public-Launch Guide

BloodPad ships with a complete, theme-aware brand kit (vector SVGs + HiDPI PNGs), adaptive dark/light hero banners, and a GitHub-compliant Open Graph social preview.

## Official Logo & Icon Kit (`assets/brand/`)

| Asset | Purpose |
|---|---|
| `assets/brand/icon-dark.svg` | Square app icon mark for dark surfaces (`Obsidian Dark`) |
| `assets/brand/icon-light.svg` | Square app icon mark for light surfaces (`Classic Light`) |
| `assets/brand/icon-adaptive.svg` | Single favicon/icon SVG adapting automatically via `@media (prefers-color-scheme: dark)` |
| `assets/brand/logo-dark.svg` | Horizontal wordmark lockup for dark backgrounds |
| `assets/brand/logo-light.svg` | Horizontal wordmark lockup for light backgrounds |
| `assets/brand/icon-dark-512.png` / `icon-light-512.png` | 512×512 PNG icons for desktop packaging and social avatars |

Preview all brand assets, color tokens, and copyable `<picture>` embeds in [`website/brand.html`](../website/brand.html).

## GitHub Image & Social Preview Requirements

- **Social Preview (`assets/social-preview.png`)**
  - Dimensions: **`1280 × 640 px`** (exact `2:1` aspect ratio).
  - File size: **`394 KB`** (`< 1 MiB` PNG limit).
  - Safe margin: **`56 px × 64 px`** outer padding (`> 40 pt`) so nothing clips on GitHub, X/Twitter, Discord, Slack, or LinkedIn link cards.
  - **Uploading on GitHub (works even while the repo is private):** Open **Settings → General → Social preview → Edit → Upload an image…** and select `assets/social-preview.png`. GitHub stores it privately and automatically activates it when the repository becomes public.
- **Dark & Light Mode README Images (`<picture>`)**
  - Uses GitHub's recommended `<picture>` syntax with `<source media="(prefers-color-scheme: dark)">` and `<source media="(prefers-color-scheme: light)">`:
    - Top brand lockup: `assets/brand/logo-dark.svg` ↔ `assets/brand/logo-light.svg`
    - Product-first README hero: `assets/hero-banner-dark.png` ↔ `assets/hero-banner-light.png`

## Publishing the Website (`website/`)

The site under [`website/`](../website/) is **100% pure HTML5 + CSS** (zero JavaScript, zero build step) with automatic OS dark/light mode, a pure-CSS theme toggle, pure-CSS interactive showcase tabs, full web docs (`website/docs.html`), and the brand kit (`website/brand.html`).

- **Local preview:** Open `website/index.html` directly in any browser.
- **GitHub Pages:** Automated via [`.github/workflows/pages.yml`](../.github/workflows/pages.yml). Pushes to `main` touching `website/**`, `assets/**`, `perf-report.html`, `LICENSE`, or the workflow itself stage `_site/` with root-relative asset paths, absolute Open Graph URLs, and `.nojekyll`, then publish via GitHub Actions. Enable **Settings → Pages → Build and deployment → Source: GitHub Actions** once on the repository.

## Pre-Public Checklist

- [x] Add MIT [`LICENSE`](../LICENSE)
- [x] Finalize official Dark/Light/Adaptive logo & icon kit (`assets/brand/`)
- [x] Generate Dark/Light hero banners and `1280×640` `assets/social-preview.png`
- [x] Add GitHub Pages deployment workflow ([`.github/workflows/pages.yml`](../.github/workflows/pages.yml))
- [x] Enable **Settings → Pages → Source: GitHub Actions** (`https://niklasfp.github.io/bloodpad/`)
- [ ] Upload `assets/social-preview.png` under **Settings → General → Social preview** (can be done while private)
- [ ] Set repository description, website URL (`https://niklasfp.github.io/bloodpad/`), and topics (e.g., `code-editor`, `blood-lang`, `gpu`, `desktop`, `text-editor`, `lua`, `native`)
- [ ] Enable **Security Advisories** under **Settings → Code security** to match [`SECURITY.md`](../SECURITY.md)
