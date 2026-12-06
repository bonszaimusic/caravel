<!-- SPDX-License-Identifier: GPL-3.0-only -->
<!-- Copyright (C) 2026 bonszaimusic -->
# Caravel Pages: current release, 1.x archive and frozen Classic

The website is composed from three already verified, independently complete static sites. The composition does not
build or change firmware. **No public deployment occurs merely because this source exists:** the workflow runs only for
a published release or when started by hand, and a manual run can build and verify without deploying (`deploy` = false).

## URLs after an explicitly approved Pages deployment

| Path | Content |
| --- | --- |
| `/caravel/` | Current release (2.x): landing page, with links to the 1.x archive, the recovery installer and Classic |
| `/caravel/emulator/` | Current emulator (new screens). The Academy and the FX integration panel are hidden here, see below |
| `/caravel/webapp/installer/` | Current installer with its breaking-update backup/acknowledgement guard; texts corrected for 2.x |
| `/caravel/webapp/editor/` | Current editor |
| `/caravel/tutorials/` | Guides of the current release (pinned documentation commit), release notes, screens and sets |
| `/caravel/v1/...` | Complete 1.x site (1.2.2) as an archive, rebuilt from its own tag: emulator **with the Academy lessons**, installer with the W2 recovery (UBOOT) button, editor, 1.x guides, firmware |
| `/caravel/0.13/...`, `/caravel/classic/...` | Frozen Classic 0.13.0 site, byte for byte |
| `/caravel/versions/`, `/caravel/versions.json` | Generation chooser; `default` is the current release, `v1` the archive |

Old root URLs keep working: version-unique downloads of 1.x and Classic (`/firmware/caravel-1.2.2.fwsc`, ...) stay
byte-identical at the root, old-only HTML pages redirect into `/v1/` or `/0.13/` (query and hash kept). A path that exists
in several generations means the **current** release; use `/v1/` or `/0.13/` for the older page. The three generations share
one origin; `/` and `/v1/` use the same `caravel-v1-*` browser storage keys (FORMAT 2 is shared), Classic's `felucca-*` keys stay
isolated.

## How the site is built

`web/pages_site.sh` (used by `.github/workflows/pages.yml` and for local runs in the docker image) does everything:

1. Unit tests of the composition (`default_routes_test`, `dual_site_test`, `v2_docs_test`, `emulator_academy_test`, `pages_plan_test`).
2. **Current release:** the tag of the release is checked out into its own directory; *its* `web/make_site.py` verifies the
   downloaded inventory against that tag and *its* `web/emu/build.sh` builds the emulator (label `v<version>` via `EMU_VERSION`).
   `web/emulator_academy.py` switches the Academy off and hides the FX integration panel (see below), `web/make_site.py` writes the site,
   `web/v2_docs.py` adds the guides, `web/installer_texts.py` corrects the installer texts.
3. **1.x archive:** `web/legacy_v1_site.sh` runs the complete 1.x pipeline (frozen Classic, make_site, Academy overlay, 1.x
   guides, generation checks, W2 recovery installer) from the **pinned 1.x tag with that tag's own tooling**. Building an old
   tag with newer tooling is what broke the push run of 2026-12-06; it is no longer possible.
4. `web/dual_site.py --current` composes: current at the root, the 1.x site as `/v1/`, Classic as `/classic/` and `/0.13/`, re-verifies
   every input and the assembled default (release identity, installer guard, WASM, generation checks).

`web/pages_pins.json` holds the pins: the 1.x release/tag/commit of the archive and, per 2.x release, the documentation commit.
`web/pages_plan.py` refuses anything but a published, non-draft, non-prerelease 2.x release as the default.

## Decisions

- **Default = current release.** A 2.x release replaces the root; 1.x is the archive. Pages never serves an older release at the root.
- **No push trigger.** A push to `main` never deploys. Documentation corrections are published by bumping the docs pin and
  running the workflow; unreleased work of `main` cannot leak onto the site.
- **Guides come from a pinned commit** that descends from the release commit and differs from it only in documentation files
  (`docs/`, `CHANGELOG.md`, `RELEASE-NOTES.md`, `README.md`). The 1.0 audio diagrams are not published for 2.x (they show the 1.x FX
  routing with AFTERBURNER).
- **Academy is 1.x-only.** The lessons were written for the 1.x screens and are not verified against the 2.x UI. The 2.x emulator
  page statically imports the lesson data, so it receives an empty lesson set and a hidden launcher; the Academy stays
  available in the 1.x emulator under `/v1/emulator/#stage-N`. Re-enable it by re-recording the lessons for 2.x and
  adding an overlay for 2.x.
- **FX integration panel hidden.** The 2.x profile of the emulator shows "SHIMMER · AUDIO PROBE" (an integration aid, "not the final
  native UI"); the public page hides it by CSS in the composition (`web/emulator_academy.py`), the tag's sources are untouched.
- **Installer texts for 2.x.** The template of a tag is fixed and still says "Caravel 1.x", "will not load in 1.0.0", "Continue to
  install Caravel 1.0.0". `web/installer_texts.py` rewrites exactly those texts (6 dictionary keys in Japanese and English, 6 phrases)
  in the assembled page: the template blob must be one reviewed in the script (v2.0.0: `486ed3c0…`; the next release needs a new
  review, a changed template fails `tests/installer_texts_test.py`), the guard controls, the embedded libraries and the package
  metadata are not touched, and `dual_site` and `check_generation_site.mjs` verify the result like any site. The Japanese texts are a
  translation of the English ones; messages inside the shared libraries (`fm1ota.js`, `generation.js`, "1.x protocol") are
  byte-paired with the editor by `check_generation_site.mjs` and stay as they are.
- **W2 recovery installer** stays on the 1.x archive (`/v1/webapp/installer/`, UBOOT button for M-Flasher). The firmware still
  accepts the UBOOT request (protocol 18), so the button works for a 2.x device; the 2.x landing links to it. The W2 overlay is not
  applied to the 2.x installer: its hashes and the page text are specific to the 1.x installer.
- **Hub:** `fmhub.json` is not part of this pipeline (open item).

## Verification and release boundaries

`tests/dual_site_test.py` and `tests/default_routes_test.py` check composition, identity, redirects and the archive;
`web/check_generation_site.mjs` executes the real generation discovery, update entry and storage isolation of the assembled
sites. A hosted run is separate: run the workflow with `deploy` = false first, then with `deploy` = true.

Before the first deployment of a new generation also check in a browser: emulator start at `/` and `/v1/` (2.x: no Academy button,
1.x: Academy stages open), the installer handshake of both, the download routes (`/firmware/...`), and that the guides link
correctly. Host checks are not device, USB or listening tests.

Rollback: a 1.x release can no longer be the default, so redeploy the last approved Pages artifact (or fix forward with a new
run); do not change firmware or force-update either repository.
