# Apscribe

Apscribe is an independently developed desktop-publishing application based on [Scribus](https://www.scribus.net/) source code. It retains the GPL foundation while developing a revised workspace and additional long-document, production, import, and publishing tools. It is not affiliated with the Scribus project or a finished release. The development source uses version 2.0.1; that number does not imply feature-complete or production-ready status, and does not update existing downloadable releases.

**Where the changes are:** this repository contains the Apscribe changes as granular commits. The [feature inventory](FORK_CHANGES.md) separates implemented work from limited or experimental work and points to the relevant tests. Consult the [commit history](https://github.com/appajid/apscribe/commits/master/) for individual changes and [Actions](https://github.com/appajid/apscribe/actions) for the exact revision tested on each platform.

**Release candidates:** [RC1 downloads](https://github.com/appajid/apscribe/releases/tag/v2.0.0-rc1) and [RC2 downloads](https://github.com/appajid/apscribe/releases/tag/v2.0.0-rc2) remain separate from the current development version. RC2 integrates the newer GREP/search, style safety, import and crash fixes and EPUB caption sizing; it does not contain all later local work. This source version update is not a stable-release announcement. See the [packaging requirements and limitations](ci/release/README.md).

Versions use `major.minor.patch`: small revision increments are `2.0.1`, `2.0.2`, and so on; a larger feature milestone can use `2.1.0`. Candidate package names such as `2.0.1-rc1` remain separate from the numeric app version. Updating the development version does not publish a release.

## Highlights in the development branch

- A reorganized workspace with a compact tool rail, grouped tool flyouts, original SVG tool artwork, selection-sensitive inspector sections, refreshed dialogs, and light/dark appearance work.
- Document variables, running headers, facing master-page pairs, cross-references, anchored objects, Quick Apply, and object styles.
- Image-link repair, asset information, embedded-image extraction, font replacement, colour conversion, and image contour tools.
- CSV/JSON data merge, mail-merge PDFs, and a limited catalogue publisher.
- Improved PageMaker `.p65`/`.pm7` and IDML import paths. **Native INDD import is not available**; the current INDD work is read-only format research.
- A **limited reflowable EPUB** export path for supported text and linked images. It has explicit reading order and preflight but does not yet preserve every document feature or offer fixed-layout EPUB.
- Regular-expression Find/Replace, saved text queries, and inherited paragraph GREP styles that render without rewriting story text.
- Safer style cleanup and Apply/Reset handling, TOC/index style-reference updates, opt-in TOC page-number alignment, and safer rejection/recovery when opening incomplete SLA files.

See [what works and what remains](FORK_CHANGES.md) before relying on a feature for a production document. Automated checks cover parts of the macOS, Linux, and Windows builds; they are not a guarantee of identical behavior across all platforms or documents.

## Build and contribute

Build instructions are in [BUILDING](BUILDING), [README.MacOSX](README.MacOSX), and [BUILDING_win32_cmake.txt](BUILDING_win32_cmake.txt). Keep source files and license notices when distributing modified builds; see [COPYING](COPYING). The application executable is `Apscribe` on macOS, `Apscribe.exe` on Windows, and `apscribe` on Linux. The `.sla` format and some internal resource identifiers retain Scribus names for compatibility.

Apscribe requires Qt 6.5 or newer. The macOS, Linux, and Windows reference checks use Qt 6.11.2; Ubuntu 24.04's Qt 6.4.2 packages are too old for this branch, so use a newer Qt SDK when building there. Package the Qt runtime and platform plugins from the same SDK used for the build.

For issues about these fork changes, use this repository's [issue tracker](https://github.com/appajid/apscribe/issues). For upstream Scribus issues, use the [Scribus project](https://www.scribus.net/). This fork is independently developed and is not an official Scribus release.
