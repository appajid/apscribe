# Cross-platform validation

## Current EPUB workspace regression partitions

The configured native EPUB workspace regression is now split into
`workspace_verification_epub` (`epub-a`) and
`workspace_verification_epub_b` (`epub-b`). Run both for complete coverage:

```sh
ctest --test-dir <build-directory> --output-on-failure -R '^workspace_verification_epub(_b)?$'
```

The halves discover QtTest slots automatically and are disjoint; together
they retain the full `--workspace-part=epub` selection, including every data
row and lifecycle method. Each has separate preferences and the original
180-second limit. The unpartitioned command remains available for diagnosis.
Historical notes below that name only the original CTest target predate this
split. This is a local verification change, not a new Windows/Linux runtime
certification or a published CI run.

Scribus fork changes target three primary desktop configurations:

- Windows x64 with Visual Studio 2022 and Qt 6
- Linux x64 with GCC and Qt 6
- macOS ARM64 with Clang and Qt 6

The `cross-platform-portability.yml` workflow compiles and runs the isolated,
platform-neutral tests on all three configurations. This gate is intentionally
small so it gives quick feedback for core logic without requiring every Scribus
packaging dependency.

Run the same gate locally from the repository root with:

```sh
cmake -S ci/portable -B build/portable -DCMAKE_BUILD_TYPE=Release
cmake --build build/portable --config Release --parallel 4
ctest --test-dir build/portable -C Release --output-on-failure
```

## Release validation levels

1. **Portable logic:** the GitHub Actions matrix must pass on Windows x64,
   Linux x64, and macOS ARM64.
2. **Full application build:** build Scribus with its complete dependency set on
   each platform. The checked-in Visual Studio projects remain part of the
   Windows build contract and must include every application source.
3. **Integration tests:** run the installed-application tests, including SLA
   persistence, Scripter, dynamic variables, running headers, cross-references,
   and anchored objects.
4. **GUI smoke testing:** manually verify startup, document creation, themes,
   typography/font fallback, image import, PDF output, printing, and HiDPI on
   representative machines.

A feature is not considered certified for a platform merely because its
portable tests pass. Release certification requires the full build and relevant
integration and GUI checks on that platform.

The current Phase 3 results and remaining certification gates are recorded in
[`PHASE_3_VALIDATION.md`](PHASE_3_VALIDATION.md).

The current EPUB phase is tracked in the
[clickable Phase 7 checklist](../doc/PHASE_7_EPUB_CHECKLIST.html), with a
[Markdown copy](../doc/PHASE_7_EPUB_CHECKLIST.md). Verified status comes from
`doc/PHASE_7_EPUB_CHECKLIST.json`; browser ticks are personal cross-checks only.
After each EPUB implementation slice, update the relevant stable IDs, dates and
evidence, then run `node ci/render-epub-checklist.mjs`. Check consistency with
`node ci/render-epub-checklist.mjs --check`. Do not declare Phase 7 complete while
required items/final review remain open, and do not treat local Mac passes as
native Windows/Linux or reader/screen-reader acceptance.

Completed implementation slices have separate `RFL-*` checkboxes with a
required `P7-R*` parent and dated evidence. They do not inflate the 44 phase
gates or automatically complete their parent. Validate these rules and the
offline HTML script with `node --test ci/epub-checklist-tests.mjs` in addition
to the generated-document consistency check.

Grouped anchored EPUB content (RFL-04, 25 November 2026): run
`epub_anchored_groups`, `epubreadingordertests`, `epubreadingorderdialogtests`
and `workspace_verification_epub`. The new production script checks all three
anchor modes, nested text/image/rectangle/table content, source preservation,
styles/appearance, local order/reset and SLA header/RTL round trips. Native
tests include hierarchy cycles/shared members, invalid parents, missing images,
unsupported artwork, bounds and the actual Inspector Save/Cancel/Reset route.
Optional `APSCRIBE_EPUB_GROUP_PROOF` / `APSCRIBE_EPUB_GROUP_HEADER_PROOF` retain
proofs only at new absolute paths. Do not reuse an existing output or bypass
negative/no-overwrite assertions. Current bounds and exact reader/validator
scope are in [the group evidence record](../doc/epub-anchored-groups-2026-11-25.json).
Groups currently require an isolated body paragraph. Supported content becomes
a logical sequence, not a screenshot or preserved print composition. Select a
group/member, then Properties Attributes → EPUB order → Manage to review local
member order; it does not edit the publication's story ranks. Python offers
`setEpubGroupReadingOrder(groupName, memberNames)`; `[]` restores natural order.
Broader placement/effects/cross-scope, native-platform and phase-closure gates
remain separate; a passing synthetic proof is not whole-phase certification.

Semantic table appearance (RFL-05, 25 November 2026): `epub_table_appearance` adds
production export/SLA fixtures for direct and grouped tables in all three anchor
modes. With **Preserve supported text appearance** on, export keeps solid
table/cell fills, effective shades, physical per-side padding and top/middle/
bottom cell alignment as CSS. With it off, these snapshots are omitted and
preflight explains the omission. Header roles/associations, spans, direction,
mapped text and existing paragraph metrics stay semantic in both modes.
RFL-06 below now handles supported single-line borders and native shared-edge
conflicts. Compound/segmented merged borders, print widths/heights/effects and
reader theme overrides remain separate work; this is not whole-table fidelity.

Run `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`,
`epub_table_appearance`, `epub_anchored_tables` and `epub_anchored_groups`.
The portable reading-order target validates/copies the neutral appearance too.
Native cases include malformed appearance and named-style inheritance; the
production fixture compares saved native table subtrees before/after export
because legacy cell Scripter lookups cannot address grouped descendants.
Optional `APSCRIBE_EPUB_TABLE_APPEARANCE_PROOF_DIR` must be an existing absolute
directory without `table-0..2.epub` or `group-0..2.epub`; normal tests clean their
own transient content. Never disable the new-output/no-overwrite assertions.
Use EPUBCheck on exact retained proofs and record reader scope separately from
package/native/portable tests. See the
[table appearance evidence](../doc/epub-table-appearance-2026-11-25.json).

Table borders (RFL-06, 25 November 2026): the same appearance option now retains
single solid/dashed/dotted lines and explicit absent edges. The adapter uses the
existing native `TableUtils` resolvers before emitting CSS; it does not rely on
browser border-priority rules to reproduce explicit clears, inherited/direct
ties, widths or conditional table-area/header precedence. Both sides of a seam
carry the same resolved edge. RTL swaps edge ownership with column progression;
merged interiors have no seam. Uniform sides spanning multiple rows/columns are
supported; compound strokes, dash-dot/custom patterns or changing resolved
segments along one merged side report actionable errors. Reader dash lengths,
corner joins, print sizes/effects/proof colour and pagination can still differ.

Run `epub_table_borders`, `epub_table_appearance`, `epub_anchored_tables`,
`epub_anchored_groups`, `epubexporttests`, `epubreadingordertests` and
`workspace_verification_epub`. Writer/portable validation rejects malformed,
partial or inconsistent edge snapshots, covered-cell payloads and unsafe CSS.
Twenty-nine native border rows cover precedence, explicit/inherited/zero/None/
NoPen, merged sides and invalid/bounded strokes without modifying source state.
The production fixture checks direct/grouped × LTR/RTL × all three anchor modes,
SLA round trips, source subtrees, appearance-off, three no-output failures and
three invisible-edge cases. Zero is injected only into the synthetic native
fixture because existing Scripter border setters prohibit it; do not broaden
those APIs merely to make this test pass.

Optional `APSCRIBE_EPUB_TABLE_BORDER_PROOF_DIR` retains 12 named table/group
LTR/RTL/mode proofs plus `invisible-zero`, `invisible-none-colour` and
`invisible-clear`. Use an existing new absolute directory; no overwriting or
disabling assertions. Validate all exact proofs with EPUBCheck and keep native
reader evidence distinct. The
[border evidence record](../doc/epub-table-borders-2026-11-25.json) records hashes,
scoped reader observations, failed development fixtures and remaining limits.
Native print/PDF borders and SLA serialization are unchanged. Windows/Linux
runtime certification and the broader table/EPUB phase gates remain separate.

Paragraph shading (RFL-07, 25 November 2026): the existing appearance option
retains effective solid paragraph backgrounds/shades in body text, headings,
lists, table-cell paragraphs and native notes. Reader-relative paragraph boxes
are not native print-column rectangles or merged shading areas. Shaded blank
paragraphs have a 1em minimum height; no text-frame fill/padding is inferred.
List backgrounds exclude nested items; native CSS markers use outside positioning
on shaded items to avoid a separate marker-only line. Reader themes/contrast and
exact print-marker placement still require review. Promoted table/group/above-line
objects in shaded outer paragraphs need separate container semantics and fail
actionably, rather than silently losing that background. Ordinary inline image
paragraphs and supported shaded group members remain supported.

Run `epub_paragraph_shading`, `epub_native_notes`, `epub_notes`,
`epubexporttests`, `epubreadingordertests` and `workspace_verification_epub`.
Twenty native rows cover bounded shades, inheritance, headings/lists, linked/
grouped stories, cells, blanks, opt-out, invalid values and source preservation.
The production fixture tests standalone/linked/grouped/anchored-group stories,
nested lists, RTL, explicit cell headers, notes/backlinks, two SLA round trips,
unchanged source snapshots, no overwrite and no-output failures. Unknown colour
names repaired by the SLA loader are not treated as retained invalid input;
missing in-memory colours have separate native negative tests. Named parent
styles are created deterministically before inherited children in this fixture.

Optional `APSCRIBE_EPUB_SHADING_PROOF_DIR` must be a new existing absolute
directory without `standalone.epub`, `linked.epub`, `grouped.epub`,
`anchored-group.epub` or `notes.epub`. Tests retain those five proofs without
overwriting, and clean their own transient files normally. Validate the exact
packages and record reader results separately. See the
[paragraph-shading evidence](../doc/epub-paragraph-shading-2026-11-25.json).
Broader typography, drop caps, text-frame containers, native platform acceptance
and fixed layout remain separate work; no new native style/SLA format or API.

Drop caps (RFL-08, 27 November 2026): existing appearance opt-in retains ordinary
body/heading, cell and native-note drop caps as CSS first-letter initials. Text and
inline runs stay intact; no character slicing, duplicate initial, image fallback
or generated spoken label. Standard/prefixed initial-letter requests the native
2–99 line count; older readers fall back to that count as an em scale, with a
finite 0–1000 pt native effect gap. RTL floats right and moves
the gap to the left. A clearing after-pseudo-element keeps short initials from
intruding into the following paragraph. This is approximate reader typography,
not native line-count/glyph/baseline geometry. CSS punctuation/letter-unit
selection, complex-script shaping and font/theme overrides require review.
The [W3C first-letter specification](https://www.w3.org/TR/CSS22/selector.html#first-letter)
is the basis. Newer initial-letter sizing improves supported readers without
making it a requirement for readable content in older ones.
Only tables containing initials use reading-area width and fixed column layout:
this prevents observed Books intrinsic-width clipping, with an explicit preflight
warning about print widths. Other table exports retain their existing markup.

Effect indentation, separate effect character styles, list combinations and
paragraphs with anchored objects still require additional mapping and fail
actionably when appearance is on. Appearance off omits drop caps with a warning,
without editing source, including unsupported selected settings. These limits
must stay visible; RFL-08 is not all typography or all drop-cap combinations.

Run `epub_drop_caps`, `epub_native_notes`, `epub_notes`,
`epub_paragraph_shading`, `epubexporttests`, `epubreadingordertests` and
`workspace_verification_epub`. Twenty native rows cover body/headings,
inheritance, RTL, linked/grouped stories, cells, blanks, bad bounds/NaN/infinity,
list/effect/anchor rejection, maximum accepted bounds, invalid cell settings
and unchanged text/modified state. Writer/model
tests include exact Unicode/combining/Indic/bidi text, deduplicated safe CSS,
note links, invalid data and no overwrite. Production fixtures cover four story
contexts, cell paragraphs, native foot/endnotes, two SLA round trips, inherited
line/gap assertions, off-mode warnings, source snapshots and three no-output
failures. Parent styles must be created before inheriting children, and those
children must not retain local default overrides in the synthetic fixture.

Optional `APSCRIBE_EPUB_DROP_CAP_PROOF_DIR` retains `standalone.epub`,
`linked.epub`, `grouped.epub`, `anchored-group.epub` and `notes.epub` in a
new existing absolute directory. Do not overwrite proofs or disable assertions.
Record EPUBCheck and actual reader evidence separately. See the dated
[drop-cap evidence](../doc/epub-drop-caps-2026-11-27.json).
No native format, source style, installed font, application version or API change.

Font foundation, 4 November 2026: `epubfonttests` adds a Qt-only bounded SFNT/
permission model to portable coverage. The package writer can take explicitly
confirmed, referenced static full-font assets through its C++ model; normal GUI
and Python exports still supply none. `epubexporttests` checks copying, CSS/OPF,
four basic face styles, table/note references, invalid/restricted/unconfirmed/
unused assets, bounds and no-overwrite/source preservation. Writer validation
also opens one scalable memory face with existing FreeType; the standalone
writer test links FreeType on every platform. Fixtures are authored structural
fonts, not third-party font redistribution or actual Telugu/RTL reader proofs.
F01/F02 stay partial; no font-selection UI or new scripting option is claimed.

## Anchored objects, inspector and Indic/RTL verification (17 October 2026)

This is a scoped follow-up to the older Phase 3 checklist, not a declaration
that all typography, accessibility or anchored editing operations are certified.
The verification branch is `codex/apscribe-workspace-verification-2026-10-17`;
public RC2 installers have not been replaced by these test-instrumented builds.

Follow-up, 20 November 2026 (extending the 3 November partition): aggregate workspace coverage is split between
`workspace_verification` and `workspace_verification_core_b` (two disjoint,
automatically discovered halves of core canvas/inspector/import checks), plus
`workspace_verification_epub` (EPUB/default-body/preflight checks), each with its
own preferences directory and unchanged 90-second timeout. Run all three using
`ctest -R workspace_verification --output-on-failure`. Historical references to
the aggregate workspace suite encompass all current partitions. Cases are
discovered from the class's Qt metaobject, not maintained as a case allowlist;
data providers and lifecycle slots remain managed by QtTest. The portable
`workspacepartitiontests` checks complete/disjoint coverage. The Linux runtime
workflow's exact-match regex includes all partitions. No CI was launched here.
The unpartitioned `--document-tests --suite=workspace` command retains ordinary
QtTest function/data-tag/options support. Internal `--workspace-part=core|core-a|core-b|epub`
mode owns its case list and refuses additional QtTest arguments, empty/unknown
partitions or duplicate selectors rather than silently reducing coverage.
`core` retains the complete unsharded diagnostic list; CTest uses `core-a` and
`core-b` to avoid aggregate timing overruns without dropping functions or rows.

The new `epub_responsive_dialog` fixture checks all six export sections at
760 x 480 in synthetic Light/Dark palettes with normal/doubled fonts, 16 named
styles, reachable named-control bounds, keyboard scrolling and unchanged source state.
Section-wide scrolling replaces the nested style-list scrollbar; fields use
stacked labels, preset actions stack, and Export/Cancel remain outside scrolling
content. A section-local resize correction keeps a content layout from retaining
the wider pre-scrollbar geometry. These are offscreen checks, not normal native
desktop, screen-reader, Windows/Linux or reader certification.

Reproduced and corrected:

- Locked anchored images/tables could still be dragged. Both drag preview and
  release now honor the object's lock, as well as the existing frame/layer locks.
- Changing paragraph direction and its associated alignment required multiple
  Undo actions. The inspector also used the last clicked alignment rather than
  the currently displayed one, which could overwrite centered/justified text.
  Direction/alignment are now one transaction, with no duplicate alignment signal.
- Inspector stacks did not safely handle an empty stack or explicit page minima;
  the Type/Paragraph stack included inactive pages in its size requirements.
  Active-page hints now propagate without forcibly resizing the user's dock.
  This addresses a concrete sizing cause related to upstream #167, not a claim
  to have reproduced its original Ubuntu/KDE/Qt 5 environment.

New coverage:

- `workspace_verification`: actual canvas mouse events select, drag and resize
  image/table anchors in inline, above-line and custom modes, in ordinary,
  rotated and mirrored text frames (18 scenarios). Checks include inspector
  targeting, image crop-offset isolation, object/position/size locks, undo/redo,
  table text retention and SLA save/reopen. Hidden Type/Paragraph page sizing is
  tested on the actual main-window inspector.
  Six additional image/table x inline/above-line/custom cases exercise two
  linked frames on separate pages. Inserting ten paragraphs before an anchor
  moves it to page two and clears its page-one hit rectangle; removing that
  prefix moves it back, and reinserting it moves it forward again. On page two,
  real canvas events select the correct story frame and drag/resize the object,
  including undo/redo. Save/reopen checks preserve the frame chain, story,
  resolved geometry, resized dimensions, linked image and table cell text.
- `script_shaping`: ten Indic scripts, Arabic and Hebrew, including conjuncts,
  reordered marks and ZWJ/ZWNJ. Fourteen samples compare real glyph IDs, advances,
  mark offsets and source-character coverage against explicit HarfBuzz shaping
  with the same font. Mixed Arabic/Latin text and direction/font SLA persistence
  are checked. Twenty frame/table-cell scenarios exercise the real direction
  inspector across both directions and all five alignments, including one-step
  undo/redo and isolation of the following paragraph.
  The follow-up matrix expands each of the fourteen base samples across the
  listed families actually available on the machine, selecting a real Regular
  face where present and one alternate face per family. It does not certify
  every installed font or synthesize a second weight. A script with no covering
  face still fails under `APSCRIBE_REQUIRE_SCRIPT_FONTS=1`.
  When `APSCRIBE_SCRIPT_QA_OUTPUT` is set, each successful comparison emits a
  labelled, white-background PNG and a JSON record with the exact family/style,
  source text, script, language, platform and glyph count. Both explicitly mark
  specialist visual review as pending; numeric oracle success is not visual
  approval. These files are included in the existing CI report artifacts.
- `inspectorstacktests`: active-page resizing, explicit minimum sizes,
  expanded/collapsed size propagation and empty-stack safety; included in the
  Windows/Linux/macOS portable matrix.
- `workspace_verification` also exercises Light -> Dark -> Light through the
  toolbar commands and checks the application's and inspector's actual surface
  and text colours on native backends (and Linux's explicit fallback palettes).
  On macOS/Windows offscreen or minimal backends it checks commands/preferences
  only, explicitly logging that these cannot provide native palette evidence.

Mac/Qt 6.11.2: the rebuilt application and all plugins pass **64/64 CTest
tests** with `APSCRIBE_REQUIRE_SCRIPT_FONTS=1`, and **20/20 portable tests**.
All fourteen shaping samples had real font coverage; none were skipped. These
are installed-app/offscreen tests, not proof of every desktop gesture or script.
The normal macOS app also launched and opened the synthetic anchored fixture.
Both new native suites were subsequently repeated outside the sandbox using
the Cocoa backend: **21 workspace cases and 37 shaping/direction cases passed,
with no failures or skips**. The existing appearance self-test exercised
Light/Dark commands and restored its isolated `auto` preference; the workspace
cases remained green during that run. The subsequent actual-palette regression
test passed separately on native Cocoa (three QtTest cases including setup and
cleanup), followed by the complete expanded workspace suite (**22 passed, zero
failures/skips**). The complete Mac CTest suite was also repeated, **64/64
passed**. A desktop-control click had changed the button's checked state without
changing the preference; that observation was not reproduced by the actual
toolbar commands, so no production theme patch was made.
The multi-font follow-up passed **57 native Cocoa cases**, zero failures/skips:
34 font/script comparisons across 14 installed families, mixed-direction
persistence, 20 direction-inspector scenarios and setup/cleanup. All 34 native
PNG/JSON pairs were checked for valid files and pending review status; Telugu
and Arabic proof rendering was visually inspected for readable output. This
does not close specialist language review.
The user subsequently reviewed the **Telugu Sangam MN Regular / `క్షి`** proof
on 17 October 2026 and confirmed the conjunct/vowel-mark placement looks correct.
That approval applies only to this sample and face. Other faces/scripts and
longer-text behaviour remain pending; newly generated proof records correctly
start with pending review status rather than inheriting a blanket approval.
After adding the six linked-frame/page-boundary cases, the complete Mac build
and all **64/64 CTest tests** passed again. The expanded native Cocoa workspace
suite passed **28 cases with zero failures/skips**, including all six new cases.
No application-code change was required by this bounded reflow check.
An initial desktop-input service error was subsequently resolved for the
anchored-image walkthrough: direct selection displayed handles, canvas dragging
and handle resizing worked, and two Undo actions restored the original geometry
without saving the document. The tester reported that tables could be dragged
and subsequently confirmed the unlocked image was working too. This is scoped
Mac gesture evidence, not certification of every anchored-object operation.

The Scripter persistence fixture deliberately saves the image with manual
positioning locked. It now also creates and reopens a separate
`apscribe_anchored_manual_drag.sla` with image/table manual positioning and
keep-within-bounds constraints disabled, checking that both settings and the
linked image survive reopening. Use this separate file for free-drag acceptance
testing; the original lock-persistence assertions remain intact.

Linux CI installs `fonts-noto-core` and `fonts-dejavu-core` and requires all
script samples to run. The mixed Arabic/Latin test checks full coverage in a
single face; DejaVu Sans provides the explicit Linux candidate without relying
on font substitution.
Windows uses an opt-in `APSCRIBE_VERIFICATION_TESTS=true` main-project import
(VS 2019/2022/2026) to compile the same native suites and link QtTest. Ordinary
release builds do not enable this import. The Windows verification runner
requires native `qwindows` startup, complete font coverage and zero skipped
cases; its reports and rendered samples are retained as Actions artifacts.

Initial CI runs for the verification commit:

- [Linux native verification](https://github.com/appajid/apscribe/actions/runs/38957653312)
- [Windows native verification](https://github.com/appajid/apscribe/actions/runs/38957653213)
- [Three-platform portable checks](https://github.com/appajid/apscribe/actions/runs/38957653244)

The three-platform portable checks passed. The initial Linux run compiled the
full application/plugins and passed Phase 5, anchored-object and inspector
checks. All fourteen script-shaping samples and twenty direction-inspector
cases passed; the mixed Arabic/Latin persistence case failed because no listed
font covered both scripts. The explicit DejaVu dependency/candidate above
corrects the test setup. The `cb2d314` rerun passed the full app/plugin build,
all four Phase 5 CTest entries and all five focused verification CTest entries.
Its retained report confirms **22 workspace cases and 37 shaping/direction
cases**, zero failures/skips; mixed Arabic/Latin used DejaVu Sans Bold with real
coverage rather than substitution.
The baseline Windows run at `c264fdb` completed successfully: full application
and plugins, package smoke checks, Phase 5 Scripter runtime, **21 workspace cases
and 37 shaping/direction cases**, with zero failures or skips. It used the native
Windows platform backend, Nirmala UI for all ten Indic scripts and Arial for
Arabic/Hebrew. This proves the baseline fixes, not subsequent test additions.
The `cb2d314` follow-up [portable matrix](https://github.com/appajid/apscribe/actions/runs/38961392309)
also passed, as did its full [Linux](https://github.com/appajid/apscribe/actions/runs/38961392232)
and [Windows](https://github.com/appajid/apscribe/actions/runs/38961392246) runs.
The Windows follow-up passed package smoke checks, Phase 5 Scripter runtime,
**22 native workspace cases and 37 shaping/direction cases**, zero failures/skips.
Its new actual-palette check passed on `qwindows`; Linux's fallback-palette check
also passed. These results establish baseline evidence for the lock, inspector
sizing and atomic direction/alignment undo fixes across the three tested targets,
not complete GUI/accessibility or typography certification.

The newer `4a4d243` full
[Linux run](https://github.com/appajid/apscribe/actions/runs/38962837620) passed,
including **55 shaping/direction cases and 22 workspace cases**, zero failures
or skips. This verifies the expanded font matrix on Linux, but not the later
cross-page or PDF-failure additions. Its
[portable matrix](https://github.com/appajid/apscribe/actions/runs/38962837285)
also passed. The latest `4d656c2`
[portable matrix](https://github.com/appajid/apscribe/actions/runs/38963787180)
passed on all three platforms. Its full
[Linux](https://github.com/appajid/apscribe/actions/runs/38963787205) and
[Windows](https://github.com/appajid/apscribe/actions/runs/38963787624) runs were
still in progress at the latest check. The cross-page cases remain unconfirmed
on Windows/Linux, and the expanded font matrix remains unconfirmed on Windows;
do not attribute the older `cb2d314` results to these later additions.
Remaining acceptance includes native
light/dark and HiDPI walkthroughs, screen-reader/focus coverage, specialist Indic
and RTL visual review with multiple font families, large multi-frame and
multi-occurrence story stress, grouped/shape anchors, copy/paste/unanchor, and
PDF/print fidelity. The two-page image/table cases above are a bounded regression
check, not certification of arbitrary long-document reflow.

### PDF export failure handling follow-up

PDF smoke checks found that a failed anchored-image export could be silently
accepted. `PdfPainter::drawObject()` had already emitted `ET` and opened a `q`
graphics-state scope before returning early on an embedded-item failure. The
error never reached the page export. A sandbox-blocked JPEG temporary-file
write reproduced missing images and displaced later table/text content in an
apparently successful PDF. Normal export with ordinary temp-file access matched
the canvas, so this was not a general table-positioning defect.

The painter now processes the embedded item before altering its content buffer
and propagates failure through the containing item. Export reports the original
error and removes the incomplete PDF using the existing abort cleanup. A
separate failure flag leaves the existing user-cancellation path unchanged.

Twelve regression cases cover valid/missing image sources in regular text frames
and table cells, each in inline, above-line and custom modes. All six missing
source cases failed before the fix. Afterward all twelve pass: a failed export
returns false, retains its error, removes partial output, and succeeds with a
fresh export after restoring the source. Valid/retried PDFs contain an image
XObject. Only synthetic test-owned source files are removed in these tests.

The rebuilt Mac app passed **64/64 CTest tests** and **40 native Cocoa workspace
cases**, zero failures/skips. A separate Python Scripter check confirmed the
image-write error raises an exception and leaves no incomplete PDF. Healthy
exports were repeated after the fix: both anchored-image occurrences matched
canvas bounds within two pixels at 144 dpi, with a balanced PDF graphics stack;
the Indic/RTL proof rendered legibly with embedded fonts. These are bounded
smoke checks, not PDF/X, accessibility or physical-print certification.

At source revision `0578423`, the
[portable matrix](https://github.com/appajid/apscribe/actions/runs/38967161321)
passed **20/20 tests on macOS, 20/20 on Linux and 18/18 on Windows**. The Windows
portable configuration excludes the standalone object-style target and lacks
the optional TIFF-writer target; a successful full application build establishes
linkage, not equivalent runtime coverage for those excluded tests. This small
matrix does not run the PDF-failure regression. Its full
[Linux run](https://github.com/appajid/apscribe/actions/runs/38967161365) was
compiling and its full
[Windows run](https://github.com/appajid/apscribe/actions/runs/38967161503) was
pending at the latest check. The new PDF fix therefore still requires full
Windows/Linux CI verification; the older green runs do not include it.
Public RC2 remains unchanged.

### Local-only clipboard follow-up

Further work stays local until the phase is complete and verified, at the
user's request. No push or CI dispatch accompanies this follow-up. Older remote
results must not be attributed to these unpushed changes.

Copying an anchored image/table as selected story text and pasting into another
frame in the same document reused the source inline ID. The story loader replaced
the document's source-object mapping with the pasted object. All six new
image/table x inline/above-line/custom cases reproduced this collision.
Clipboard story imports now allocate fresh IDs and remap their object markers;
ordinary SLA loading continues to preserve its stored IDs. Import-only state
is scoped and restored on return.

Continuing through Undo/Redo also exposed duplicate ownership: importing the
anchor recorded a temporary page-object creation alongside the story paste.
Redo could restore the anchor into both page items and inline frames, causing a
double deletion when closing the document. Story import now suppresses those
internal undo actions while preserving the caller's single paste transaction.
The undo-enable counter is balanced with a scope guard, including error returns.

The six cases verify distinct source/copy IDs, source mapping retention,
dimensions and anchor/wrap settings, image path/scaling/crop offsets or table
cell content, one-step Undo/Redo, independent edits, and SLA save/close/reopen.
They explicitly reject a copied anchor also appearing in page items after Redo.
Native runs preserve and restore all available clipboard representations; no
clipboard contents are logged or saved by the test.

The initial local Mac build passed **64/64 CTest tests** with strict script-font
coverage and **46 native Cocoa workspace cases**, zero failures/skips. That
checkpoint covered same-document, cross-frame paste only.

The next local slice expands the independence matrix to twelve cases: both
object types in all three modes, pasted into the same or another frame. Same-frame
cases paste twice from the unchanged clipboard, undo/redo the second paste,
edit one copy, and reopen the saved SLA to check all three instances remain
independent. Eighteen further cases transfer images, tables and tables containing
an anchored image, in each mode, within a document or after closing the source
and creating a new document. They check clipboard object counts, Undo/Redo,
image links/crop independence and SLA reopening. An unrelated inline resource
must be excluded from the clipboard.

All six nested-table transfer cases initially failed: the clipboard contained
the parent table but omitted its anchored image. The existing dependency-first
writer now also traverses selected frame subsets, including their nested
dependencies without copying every inline resource in the document. Full-document
save ordering retains the same traversal. After rebuilding, the complete local
Mac regression suite again passed **64/64 CTest tests** with strict script-font
coverage. The expanded native Cocoa workspace suite passed **70 cases**, zero
failures/skips.

At that checkpoint, cut/paste, table-cell destinations and whole-frame/group
clipboard operations remained unverified.

### Local whole-frame, cut and cell-destination follow-up

Whole-frame clipboard imports used a separate loader path, reproducing the
inline-ID replacement and erroneous embedded-item creation history. Its import
scope now remaps inline IDs too, suppressing temporary inline-object creation
history while retaining undo for the pasted page frame. Normal document loading
does not enter this scope. The transfer matrix now has 36 cases, exercising both
selected story text and whole-frame copies, including nested images and a closed
source document. Whole-frame Undo/Redo checks page-item ownership and reacquires
the pasted frame rather than assuming its pointer survives undo.

Twelve cut cases initially restored an object placeholder without its object
reference. Text-deletion history now retains the IDs and relative positions of
inline objects in each character-style run. Undo restores those references before
reapplying the character style. Object-bearing deletions are not coalesced into
plain-text history; ordinary text coalescing retains its existing behavior.
Eighteen copy/cut scenarios cover images/tables in all three modes, with table-cell
or text-frame destinations. Two additional cases delete multiple shape anchors
across a paragraph boundary and then adjacent plain text, checking separate undo
steps, both object IDs, font size, paragraph spacing and redo.

A fresh-profile run found a further linked-image failure hidden by earlier
open/save operations: `saveStory()` wrote paths relative to the application data
directory, but `loadStory()` resolved them against the current working directory.
The loader now uses the same base as the writer. Cell-destination tests deliberately
switch to a deep, unrelated temporary directory before pasting and verify links
after saving/reopening. Three fresh-profile runs each passed all 22 focused
cut/cell/style cases, zero failures/skips.

After the final rebuild, the complete local Mac suite passed **64/64 CTest
tests** with strict script-font coverage. Both installed-app/offscreen and native
Cocoa workspace runs passed **108 cases**, zero failures/skips. That checkpoint
did not yet cover grouped anchors.

### Local grouped-anchor clipboard follow-up

The new matrix covers an anchored group copied as selected story text or within
a whole frame, and a page group containing text/table children with an anchored
image. All three anchor modes are tested, with the image inside either the text
child or a table cell, both within one document and after closing the source.
Thirty-six cases check complete clipboard resources, linked-image availability,
independent crop/content edits, group size/rotation, child coordinates/parent
pointers, ownership, one-step Undo/Redo and SLA save/close/reopen.

The first test draft used a fixed-length read after shortening table text. That
out-of-range test read was corrected before interpreting the application results;
it is not counted as an application fix. The corrected tests reproduced missing
inline resources when a selected page group contained a text frame with anchors.
Clipboard resource collection now uses the existing group/table item iterator to
visit those containers. Twelve page-group cases then exposed Redo re-registering
children as separate page items. Imported group-child creation history is now
suppressed; the group creation action retains its complete child tree.

One additional case places the anchor in overset text and closes the source
before pasting. It initially failed because resource collection examined only
the cached visible range, while the writer serialized the full story. Collection
now includes all inline references in the serialized story, including overset or
not-yet-laid-out content. The test checks that the copied frame remains the same
small size and retains the hidden image reference through reopening.

The final local Mac build passed **64/64 CTest tests** with strict script-font
coverage and **145 installed-app/offscreen workspace cases**, zero failures/skips.
The native Cocoa run did not finish and is not counted as green. It stalled
during document-close/window activation in font-combo rebuilding; a process
sample showed Qt's macOS accessibility table-model population on the main thread
and approximately 19 GB footprint. The desktop accessibility inspection also
timed out. Diagnostics were captured and termination requested for that synthetic
test instance only; no user document was open. This needs a separate native
accessibility investigation rather than attributing offscreen success to Cocoa.

More complex nesting/linked-story clipboard operations, grouped-anchor canvas
gestures, detach/unanchor and Windows/Linux execution of these local changes
remain acceptance work. These bounded tests do not declare the whole phase
complete; no GitHub update or release replacement accompanies the local work.

### Local font-list/accessibility follow-up

The document-close stall above was sampled in per-font insertion into the family
combo, repeatedly updating Qt's native macOS accessibility table. `FontCombo`
and `FontComboH` now prepare detached items and append the complete list in one
model operation. The original model, font filtering/sorting, type icons,
validator/delegate and selection-signal behaviour are retained. Model signals
and application accessibility are not disabled. The helper also respects the
combo's item limit (including zero) and retains QComboBox insertion for external
non-standard models.

`fontListsBatchUpdates` exercises installed/document scopes and the existing
annotation/substitution filters through repeated rebuilds. It checks one row
insertion notification per non-empty list, no per-item data-change notifications,
stable contents/styles/model identity, signal behaviour, icons, item limits,
the unchanged-scope no-op and a caller-supplied proxy model. Accessible row
counts, validity and names are checked after each rebuild. An initial test
failure came from inspecting cached accessible cells with accessibility inactive;
Qt does not update those caches in that state. The test now enables accessibility
before constructing the controls and restores its previous state after teardown.
The external-model fixture also requires a real data column. These fixture
corrections are not counted as application fixes.

For a native accessibility-active workspace run, set
`APSCRIBE_TEST_ACCESSIBILITY=1` in addition to `QT_QPA_PLATFORM=cocoa` and use
`--document-tests --suite=workspace` with an existing isolated `--prefs` directory.
The test harness asserts that activation succeeded and restores the prior state
at suite teardown. This opt-in affects tests only, not normal application startup.

The complete local Mac app/plugins build passed, followed by **64/64 CTest tests**
with `APSCRIBE_REQUIRE_SCRIPT_FONTS=1` (105.61 seconds). The installed-app/offscreen
workspace suite passed **146 cases**, and the native Cocoa workspace suite passed
the same **146 cases with accessibility explicitly active throughout**, with zero
failures/skips (54.764 seconds inside QtTest, excluding startup). The native run
completed under a 180-second / 1.5-GiB sampled-RSS / 3-GiB free-disk watchdog;
peak sampled RSS was 1,000,544 KiB, under 1 GiB. The previous stall was not
reproduced. Sampled RSS is not a leak-proof profiler measurement or directly
equivalent to the earlier process-sample physical-footprint metric.

Evidence is local: `/private/tmp/apscribe-font-batch-final-build.log`,
`/private/tmp/apscribe-font-batch-final-ctest.log` and
`/private/tmp/apscribe-font-batch-native-active.log`. Existing dependency deployment
target warnings remain; this is not a warning-free build. The full native run
also retains intentional missing-image diagnostics from the PDF failure tests.
Screen-reader usability, extended-session memory profiling, Windows/Linux runtime
verification of these local changes and the remaining anchored-editing acceptance
items above are still pending. All changes remain local; RC2 is unchanged.

### Release from Text (local feature)

Select an anchored image/table on the canvas and use its context menu's
**Release from Text** command. This removes only the selected occurrence and
creates an independent, editable page object at its painted position. Other
occurrences retain their original resource; that resource also remains in the
Inline Items palette for reuse and Undo. This command does not call the existing
Remove Item operation, which removes a resource and all of its occurrences.

The position comes from the actual ObjectBox rendering calculations, including
rotation corrections, baseline shifts and character scaling, then the enclosing
frame/table/group transforms. Rigid transforms yield a normal image/table frame.
Scaling or reflection that cannot be represented faithfully by a plain frame
uses an editable transform-preserving group containing the image/table, not a
rasterized replacement. Edit its child using normal grouped-object editing.
Image links, crop/scale, table content and nested inline resources are copied
through the existing SLA element serializer with independent resource IDs.
Custom anchor wrap geometry is retained as an editable page-object contour.
Removing an inline/above-line anchor allows normal text reflow; no spacer text
is inserted to keep the former anchor's advance or line reservation.

The new object uses the story owner's layer and sits immediately above its page
owner, below unrelated higher page artwork. One transaction owns the completed
object tree and the removal of the anchor character. A new optional
`CREATE_ITEM_INDEX` undo-state property preserves that stacking position on Redo;
existing creation actions without it retain their append behaviour. No new SLA
version or XML fields are required.

Locked objects, containing objects or layers are left unchanged. Master-page,
symbol-definition and inline-resource editing modes are excluded: releasing
within those shared definitions requires a separate workflow. Overset/unlaid-out
occurrences and singular/non-finite transforms are not assigned invented page
positions; the operation returns without removing the source anchor.

The workspace suite adds 57 scenarios: image/table/table-with-nested-image across
all three anchor modes and ordinary, rotated, double-mirrored, single-mirrored
and non-uniformly scaled/baseline-shifted text; plus image/table releases from a
table-cell story and a second page. Every scenario checks shared-occurrence
isolation, independent content/crop edits, Undo/Redo and SLA save/reopen. Artwork
is compared before/after release and after reopening. Editor overlays are
excluded from those comparisons: the first test draft mistakenly compared a
normal grouped image's low-resolution warning icon against an anchored rendering
without that icon. That was a fixture correction, not an image-content fix.

The real canvas context-menu action is exercised with keyboard activation, and
ordinary released images/tables must activate their usual inspector controls.
Additional checks cover locked-layer and overset refusal, and higher overlapping
artwork retained above a release through Undo/Redo and reopening.

After the final stacking-order change, the complete Mac app/plugins build passed
again, as did **64/64 CTest tests** with `APSCRIBE_REQUIRE_SCRIPT_FONTS=1`
(110.36 seconds). The installed-app/offscreen workspace suite passed **203 cases**,
zero failures/skips (25.270 seconds inside QtTest). The full native Cocoa suite,
with `APSCRIBE_TEST_ACCESSIBILITY=1`, passed the same **203 cases**, zero
failures/skips (67.688 seconds inside QtTest). That native run completed under a
180-second / 2-GiB sampled-RSS / 3-GiB free-disk watchdog, with peak sampled RSS
1,161,280 KiB. These are bounded native tests, not a long-session leak profile.
Evidence: `/private/tmp/apscribe-release-anchor-stacking-build.log`,
`/private/tmp/apscribe-release-anchor-stacking-ctest.log` and
`/private/tmp/apscribe-release-stacking-native.log`.

Modified feature files: `scribus.cpp/.h` (controller), `pageitem_textframe.cpp/.h`
(painted occurrence transform), `canvasmode_edit.cpp` (context actions),
`scpage.cpp` (optional Redo stacking index), and
`tests/testWorkspaceVerification.cpp/.h` (regressions), plus these notes.
The existing CRLF formatting of `canvasmode_edit.cpp` is retained; whitespace
review uses Git's `cr-at-eol` setting. Suggested commit, after its prerequisite
local clipboard/deletion fixes are committed: **feat(anchors): release selected
images and tables from text**, including the corresponding tests and notes.

This bounded matrix is not certification of every effect, clipping/blending
combination, group/linked-story nesting or screen-reader interaction. Additional
manual editing/HiDPI checks and Windows/Linux runtime verification remain pending.
All source changes remain local; no GitHub update or RC2 replacement is made.

### Released-object editing parity follow-up (local)

The next workspace slice adds 20 image/table scenarios: all three anchor modes
with ordinary, rotated and reflected/non-uniformly scaled releases, plus two
cases where the next inline occurrence reflows underneath the released object.
The tests send canvas press/move/release events while respecting the configured
drag timeout, exercise corner resizing and the rotation tool, and check each
operation's Undo/Redo. Transformed groups are moved/resized/rotated as groups;
Alt-click selects their editable child for image/table controls.

Image checks use the actual crop inspector, normal image-import mode after file
selection, replacement Undo/Redo, a deliberately missing link and successful
relink through the normal loader. The file chooser and Links-panel interactions
are not driven by this matrix. Table checks drive the real insert-row/column
dialogs via their normal document slots, type into a cell through the view, and
check Undo/Redo. Edits remain independent of the original inline resource and
survive SLA save/reopen. This is not a claim that individual group children have
been canvas-resized/rotated independently or that arbitrary nested groups,
effects and clipping combinations are certified.

Three reproducible bugs were corrected:

- Release used drawing-only geometry setters without adopting the final Undo
  baseline. A sample released at `(100, 150)` retained `(-100, -20)` as its old
  position, so the first normal drag's Undo jumped to the import coordinates.
  The complete released tree now calls `checkChanges(true)` while assembly Undo
  remains disabled, before recording the one-step creation transaction.
- Normal-mode anchor hit testing ignored higher page artwork. The next inline
  occurrence could steal clicks from the released image/table above it. Anchor
  selection now respects the normal canvas hit test's higher page object.
- A native Cocoa run exposed a Signal #11 during clipboard Undo after closing
  the source document. The diagnostic stack led through `UndoManager::undo`,
  `ScribusView::DrawNew` and `setRulerPos`: the document had been deleted while
  its MDI-owned view awaited deferred destruction and remained connected to
  `undoRedoDone`. `DoFileClose` now disconnects the document/view Undo callbacks
  before deleting the document. A dedicated lifecycle regression checks for the
  stale connection without deliberately dereferencing freed memory.

The initial native run's watchdog terminated only the identified synthetic test
process after its crash handler stalled in shutdown. Evidence is retained at
`/private/tmp/apscribe-release-edit-native-progress.sample.txt` and
`/private/tmp/apscribe-release-edit-native-guard.sample.txt`. Normal test exits
restore all clipboard MIME formats, but the interrupted run may have left
synthetic clipboard content; the user was notified to copy again before pasting.

Modified files in this follow-up: `scribus.cpp` (Undo baseline and close lifetime),
`canvasmode_normal.cpp` (hit stacking), `tests/testWorkspaceVerification.cpp/.h`
(editing/lifecycle regressions), and these notes. Existing CRLF in the canvas
source is retained. Suggested reviewable commits: **fix(anchors): preserve
released object editing and undo geometry** and **fix(ui): disconnect closed
document undo redraws**, each with its corresponding regression tests. These
depend on the preceding local Release from Text and clipboard changes.

A subsequent native run completed without a crash but reported one failed
test-window close (223 passed / 1 failed). Rather than suppressing or retrying
that assertion, the fixture now waits up to two seconds for the intended MDI
window to be active and explicitly delivers deferred-delete events between
documents/data rows. Cleanup must successfully close its synthetic document and
leave zero open documents; failures no longer silently accumulate test windows.

After those final fixture changes, the complete Mac app/plugins build passed.
**64/64 CTest tests passed** with `APSCRIBE_REQUIRE_SCRIPT_FONTS=1` (126.78 seconds),
including **224 workspace cases** with zero failures/skips (41.363 seconds inside
QtTest) and **57 shaping cases** with zero failures/skips. The full native Cocoa
suite with accessibility explicitly active passed the same **224 workspace
cases**, zero failures/skips (89.977 seconds inside QtTest). It exited normally
under a 240-second / 2-GiB sampled-RSS / 3-GiB free-disk watchdog, without guard
intervention; peak sampled RSS was 1,416,288 KiB. This is bounded runtime evidence,
not a long-session memory-leak certification. Existing deployment-target/linker
warnings remain; the build is not claimed warning-free.

Final evidence: `/private/tmp/apscribe-release-edit-teardown-build.log`,
`/private/tmp/apscribe-release-edit-teardown-ctest.log`, and
`/private/tmp/apscribe-release-edit-teardown-native.log`. Earlier failing evidence
is retained in `/private/tmp/apscribe-release-baseline-before.log`,
`/private/tmp/apscribe-release-edge-before.log`, and
`/private/tmp/apscribe-release-edit-final-native.log`.
The updated local app remains at
`/private/tmp/apscribe-rc2-2026-10-16-stage/Apscribe.app`.
Windows/Linux runtime, real file-chooser/Links-panel interactions, individual
group-child gestures, broader Indic/RTL visual approval and manual HiDPI checks
remain pending. All changes remain local; no commit, push or public release was
made during this follow-up.

### Reflected-group selection and content editing (local)

This follow-up corrects three independently reproduced interaction problems:

- The two returning `PageItem::getTransform` overloads omitted ancestor group
  reflections, despite those reflections being present in the renderer. An
  off-centre Alt-click could select the group or a different sibling instead of
  the painted image/table. Ancestor flips now follow the renderer's ordering,
  before group scaling. An item's own content flip is deliberately excluded
  from its frame matrix, including when that item is itself a nested group.
- `Canvas::itemInGroup` translated an already canvas-mapped clip a second time.
  This produced invisible duplicate hit areas; a double-reflected fixture
  selected a polygon sibling over the image/table. That extra translation is
  removed without changing the renderer or the saved clipping paths.
- Select in Group could bypass a group lock. Drilling into locked groups now
  stops during editing, including nested ancestors. Read-only interactive
  preview still permits form controls inside locked artwork; a separate
  checkbox hit-test regression verifies this exception and checks that editing
  in preview restores lock protection.

The new `groupedObjectInteraction` matrix has ten scenarios: image/table across
unreflected, H-reflected, V-reflected, doubly reflected, and nested reflected
groups, all with rotation and non-uniform scaling. Its independent reference
composes the documented rendering order, then confirms probe positions against
actual rendered artwork. Three off-centre Alt-clicks must select the intended
child. Both coordinate overloads, each ancestor's frame transform, and four
selection-handle hit positions are checked. Image content is dragged inside its
frame using the normal Edit Contents mode; a grouped table is entered using the
Text Cursor tool and typed into. Content Undo/Redo, unchanged group geometry,
ancestor locks, image links, and SLA save/reopen are also checked.

The first table raster oracle incorrectly expected document CMYK Black to be
literal RGB `(0,0,0)`. It now uses the document's colour-managed display value;
this was a fixture correction, not a change to table colours. Earlier failing
evidence is retained in `/private/tmp/apscribe-grouped-interaction-before.log`,
`/private/tmp/apscribe-grouped-interaction-fixed.log` (duplicate sibling hit area),
and `/private/tmp/apscribe-grouped-lock-before.log` (locked-group bypass).

Production changes are limited to `pageitem.cpp` (ancestor matrices) and
`canvas.cpp` (group hit testing); regressions are in
`tests/testWorkspaceVerification.cpp/.h`, with these QA notes. Existing CRLF in
`canvas.cpp` and GPL notices are retained. Suggested commit: **fix(groups): align
reflected child editing with painted geometry**, with its tests and notes.
No new dependency, SLA field, version change, GitHub update or release is needed.

This slice does not certify individual child-frame canvas resizing/rotation,
arbitrary effects/clipping combinations, symbol instances, real file-chooser or
Links-panel interactions, manual HiDPI/screen-reader use, or Windows/Linux runtime.
Those remain separate checks; only group-root resizing/rotation was covered by
the preceding Release from Text matrix.

The full Mac app/plugins build passed, followed by **64/64 CTest tests** with
`APSCRIBE_REQUIRE_SCRIPT_FONTS=1` (125.26 seconds). The installed-app/offscreen
workspace suite passed **235 cases**, zero failures/skips (40.410 seconds inside
QtTest), and shaping passed **57 cases**, zero failures/skips. Native Cocoa with
accessibility explicitly active passed the same **235 workspace cases**, zero
failures/skips (89.529 seconds inside QtTest). The native process exited normally
under the 240-second / 2-GiB sampled-RSS / 3-GiB free-disk watchdog, without guard
intervention; peak sampled RSS was 1,445,552 KiB. These are bounded regressions,
not a long-session memory profile or full platform certification. Existing
deployment-target/linker warnings remain.

Evidence: `/private/tmp/apscribe-grouped-interaction-final-build.log`,
`/private/tmp/apscribe-grouped-interaction-final-focused.log`,
`/private/tmp/apscribe-grouped-interaction-ctest.log`, and
`/private/tmp/apscribe-grouped-interaction-native.log`. The updated Mac test app
remains `/private/tmp/apscribe-rc2-2026-10-16-stage/Apscribe.app`. All changes remain
local and uncommitted; no CI workflow, push, PR or public release was made.

## Selective upstream importer and Scripter integration (21 October 2026)

This batch does not merge upstream master. It adapts three importer fixes by
Jean Ghali, preserving the existing GPL/copyright notices and mixed line endings:

- SVM: reject EMF+ record sizes smaller than the 12-byte header and stop on a
  failed seek ([upstream 7c7b1d0](https://github.com/scribusproject/scribus/commit/7c7b1d056c308f9b9e0a84c9e1adbcfb32880b91)).
- CGM: do not decode pixels into a null QImage; avoid unsigned remaining-length
  underflow ([upstream 8260d7e](https://github.com/scribusproject/scribus/commit/8260d7ebcc3ad06829944f7da3c12334a55fa25b)).
- XAR: guard bitmap metadata subtraction and bound seekable-stream thumbnail
  and bitmap allocations by available input
  ([upstream 0e950f0](https://github.com/scribusproject/scribus/commit/0e950f0e6c84fa129fae561371c2ede12f7a949b)).

Also adapted separately:

- [PR #213](https://github.com/scribusproject/scribus/pull/213), by D1ll1ng:
  increase square selection/node handles from six to ten logical screen pixels,
  keeping zoom compensation. No wholesale util_gui.cpp reformat is included.
  This is the visual handle change, not a change to the configured grab radius.
- [PR #127](https://github.com/scribusproject/scribus/pull/127), by xavidotron:
  `getCharCoordinates`, `getMark`, `setMarkText`, and `updateDocument`.
  The adaptation uses RAII Python argument strings, bounded indices, grouped
  frame lookup, automatic linked-frame layout, document units and painted frame
  transforms. Page resolution does not mutate off-page bookmarks. Docstrings
  match the actual dict/None return of getMark, unlike the original patch.
  Variable edits go through the document model for shared occurrences, Undo,
  invalidation and modified state. Calculated fields cannot be overwritten.
  Legacy mark Undo records must be constructed in the main executable, not
  inside Scripter: the latter's private ScItemsState RTTI was not recognized by
  the main executable's restoreMarks on Mac. The regression reproduced this
  silent failed Undo before moving construction into ScribusDoc.

`getCharCoordinates` returns the page-relative, axis-aligned bounds of a
**caret segment**, not a glyph's ink/advance bounding box. Path text, embedded
occurrences, master-page occurrences and pasteboard-only frames deliberately
raise exceptions rather than return misleading geometry; overset text raises
IndexError. Those geometry extensions need their own design and tests.

New real-plugin fixtures in workspace_verification cover short/zero/failed-seek
SVM records, CGM zero/invalid/null image dimensions in both cell decoders and
patterns, normal and oversized XAR thumbnails, and XAR bitmap metadata underflow
and truncated lengths. Valid rectangle/thumbnail controls accompany malformed
inputs. Twelve handle-rendering cases cover 25%, 100%, 400% zoom, DPR 1/2 and
active/inactive appearance. These are bounded regression fixtures, not fuzzing
or proof of safety for all malformed/compressed input; XAR sequential streams
retain upstream's behaviour.

The new `text_mark_api` CTest exercises actual installed Scripter calls:
document/type/index errors, selection defaults, unit conversion, rotation,
group-child movement, linked text across pages, overset/pasteboard rejection,
Unicode shared variables, no-op edits, Undo/Redo, calculated-field rejection,
SLA reopening, flipped text and legacy free-text mark Undo/Redo.

Suggested independent commits (with their corresponding tests/notes):

1. `fix(import): adopt upstream SVM, CGM and XAR bounds guards`
2. `ui: enlarge selection handles from upstream PR 213`
3. `feat(scripter): adapt upstream text-coordinate and mark APIs`

No dependency, SLA schema or application version change is required. Remaining
upstream Undo/table/gradient/UI candidates are not included in this batch.
Windows/Linux build and runtime verification remain pending; nothing has been
committed, pushed, merged or released.

Final validation: the full Mac application/plugins build passed, including a
follow-up incremental build check. **65/65 CTest tests passed** with
`APSCRIBE_REQUIRE_SCRIPT_FONTS=1` and `PYTHONDONTWRITEBYTECODE=1` (136.43 seconds).
The workspace suite passed **263 cases**, zero failures/skips (42.381 seconds
inside QtTest); shaping passed **57 cases**, zero failures/skips. The focused
importer/handle run passed 30 cases including init/cleanup. The new Scripter
integration passed both independently and in the full suite, including legacy
Undo/Redo and its subsequent save/reopen. The CRLF-aware git diff check passed.
No new native Cocoa interaction run or Windows/Linux execution was performed
for this batch. Existing deployment-target/linker warnings and sandbox cache/
palette-write warnings remain; these results are not full release certification.

Files changed for this batch (earlier dirty workspace edits are retained):

- Importers: `scribus/plugins/import/{svm/importsvm,cgm/importcgm,xar/importxar}.cpp`.
- Handles: `scribus/util_gui.cpp`.
- Scripter/document model: `scribus/plugins/scriptplugin/cmdtext.cpp/.h`,
  `cmddoc.cpp/.h`, `scriptplugin.cpp`, and `scribus/scribusdoc.cpp/.h`.
- Tests/notes: `scribus/tests/testWorkspaceVerification.cpp/.h`,
  `scribus/tests/scripts/test_text_mark_api.py`, `scribus/tests/CMakeLists.txt`,
  and this file.

Evidence: `/private/tmp/apscribe-upstream-model-build.log`,
`/private/tmp/apscribe-upstream-build-recheck.log`,
`/private/tmp/apscribe-upstream-focused.log`,
`/private/tmp/apscribe-text-mark-api-model.log`, and
`/private/tmp/apscribe-upstream-ctest.log`. The updated local Mac app remains
`/private/tmp/apscribe-rc2-2026-10-16-stage/Apscribe.app`; public RC2 assets and
GitHub history are unchanged.

### Phase 7 resumed: nested local decimal EPUB lists (2026-10-21, local only)

Slice 45 extends the reflowable extractor/writer to one nested decimal level.
Native compound markers are preserved (`3.`, `3.2.`, `3.3.`, `4.`, `4.2.`),
with semantic nested `ol` elements and separate per-depth counters. Unsupported
orphan/deeper/mixed-format lists remain blocking. Numeric bounds are checked
before incremented labels can overflow. A nested LTR list explicitly overrides
an RTL parent. Existing flat Roman/A–Z and nested bullet support is retained.
No SLA schema, dependency, version, Scripter signature or print-layout change
was introduced.

New coverage includes model/writer acceptance and rejection cases, the installed
`epub_nested_numbering` Scripter test (actual native mark comparison, SLA
save/reopen, unchanged native labels, no-overwrite and no-output-on-rejection),
and the reading-order suite added to the portable CMake target. Focused core
tests passed 2/2; installed EPUB regression tests passed 3/3 including the install
fixture. The local Mac portable build passed 21/21 tests (6.32 seconds).
The full Mac application/plugins build passed, and all 66 CTest tests passed
with `APSCRIBE_REQUIRE_SCRIPT_FONTS=1` and `PYTHONDONTWRITEBYTECODE=1`
(140.43 seconds). The CRLF-aware git diff check passed. Existing deployment-
target/linker and sandbox cache/palette-write warnings remain; this is not a
public-release certification.

EPUBCheck 5.4.0 reported zero fatal/error/warning/info messages for the generated
compound-numbering sample. Its current log says EPUB 3.4 rules; this does not
change the exporter's declared EPUB 3.3 target or certify older reading systems.
The official W3C release ZIP was SHA-256 verified against its published asset
digest `33350c61038e71dfb3d45a76aed04bf5481e6d5500cb780f6e98db8bbd15a28c`.
Validator and sample remain outside the repository.

Apple Books imported/opened the synthetic sample and exposed all expected
labels/content in its accessibility text. The captured reading surface was
blank, so this is an opening/semantic check only, not a visual or screen-reader
certification. The generated sample was added to Books; no existing library
item was modified. Native Windows/Linux tests and wider reader validation are
pending, as are the remaining Phase 7 features documented in `doc/phase7-epub.md`.

Files for this slice: `scribus/epubdocument.cpp`, `epubexport.cpp/.h`,
`epubreadingorder.cpp/.h`, `scribus/tests/epubexporttests.cpp`,
`epubreadingordertests.cpp`, `scripts/test_epub_nested_numbering.py`,
`scribus/tests/CMakeLists.txt`, `ci/portable/CMakeLists.txt`, and the two notes.
Earlier dirty workspace/upstream changes are preserved. Suggested reviewable
commit: `feat(epub): preserve one-level compound decimal numbering`.
Nothing has been committed, pushed, merged or released.

Evidence: `/private/tmp/apscribe-epub-nested-{app-build,rebuild,core-tests,integration-final,portable-tests,epubcheck,ctest}.log`.

### Phase 7 slice 46: mixed local numbering (2026-10-21, local only)

One nested numbered level now accepts every combination of decimal, lower/upper
Roman and lower/upper alphabetic counters. The extractor follows the native
`ScribusDoc::updateLocalNums()` rule: descent or a format change relative to the
immediately previous paragraph resets the current depth, including on ascent.
A child-format change closes/reopens its own `ol`, not its parent. The writer
emits the matching semantic list type and formatted compound labels, retaining
the numeric safety bounds from slice 45. Print numbering behaviour is untouched.
Custom markers, non-default restart scopes, changed starts inside continuing
runs, deeper nesting and mixed bullet/number children remain fail-closed.

Model/writer tests cover all 25 format combinations, child transitions, missing
child-restart flags, default starts and Roman/alphabetic boundaries. The expanded
installed Scripter test compares actual native marks with XHTML list structure
and visual labels for 25 combinations plus three child-format transitions,
repeating each after SLA save/reopen. It verifies native state is unchanged by
export and existing output is preserved. Rejected fixtures create no archive.
An initially incorrect test XPath (lists are inside `main`, not directly under
`body`) was fixed; the subsequent focused run passed 3/3 including install
(8.82 seconds). Core tests passed 2/2, and the local Mac portable suite passed
21/21 (1.11 seconds). The full application/plugins build passed, retaining
previous deployment-target/linker warnings.

The generated mixed-format EPUB passed the already verified EPUBCheck 5.4.0
with zero fatal/error/warning/info messages. Its log still reports EPUB 3.4
rules; the exporter's target is unchanged. No new reader visual/screen-reader
or native Windows/Linux runtime verification was performed. These results do
not certify full EPUB fidelity, accessibility conformance or release readiness.

Modified for this slice: `scribus/epubreadingorder.cpp`, `epubexport.cpp/.h`,
`epubdocument.cpp`, `scribus/tests/epubreadingordertests.cpp`,
`epubexporttests.cpp`, `scripts/test_epub_nested_numbering.py`, and the two
documentation files. No dependencies, persisted attributes or public API were
added. Suggested commit (not made):
`feat(epub): preserve mixed local list formats and native restart rules`.
All preceding dirty work is retained; no commit, push, CI dispatch or release.

Evidence: `/private/tmp/apscribe-epub-mixed-{app-build,core-build,core-rebuild,core-tests,integration,portable-build,portable-tests,epubcheck,ctest}.log`.

Final full Mac regression: **66/66 CTest tests passed** (136.87 seconds), with
`APSCRIBE_REQUIRE_SCRIPT_FONTS=1` and `PYTHONDONTWRITEBYTECODE=1`. The expanded
installed nested-numbering test passed in this full run too (4.60 seconds).
The final CRLF-aware diff check passed. Prior sandbox cache/palette-write and
deployment-target warnings remain; no new platform runtime claim is made.

### Phase 7 slice 47: true inline linked images (2026-10-21, local only)

The mixed reflowable path now replaces true inline image anchors with `img`
elements in their text position. UTF-16 token positions and named character
semantics are preserved. Images do not need independent reading-order ranks.
Asset references are rebased across mixed ranked stories and standalone images.
Heading navigation/title strings use descriptions, not object placeholders.
The writer checks referenced assets, token/run consistency, alt/decorative
combinations and width bounds before creating a publication. Descriptive and
decorative linked PNG/JPEG images use existing saved EPUB metadata; explicit
exact PNG crops and reader-area widths apply without changing the print layout.

Structured per-occurrence `inline-image-fidelity` warnings identify the story,
paragraph and image. Floating/above-line anchors, tables and other inline
objects, captions inside inline images, embedded image-file data, missing links
and missing alt text remain blocking. Original pixels (or the selected exact
PNG crop) are exported; print size, anchor offsets, wrap/effects, general frame
geometry and colour adjustment fidelity are not claimed. The text-only path
still rejects images. The mixed Scripter `texts` field can now contain internal
U+FFFC image placeholders, while the EPUB itself cannot leak those tokens.
No Scripter signature, persisted attribute, anchor or SLA layout change is made.
The internal exported C++ run/frame structures changed, so application/plugins
were rebuilt together; binary plugin ABI compatibility is not asserted.

New model/writer cases cover linked-story positions, mixed-order asset offsets,
style runs, headings/navigation, lists, decorative semantics, invalid references
and tokens, widths and PNG/JPEG bytes. The installed `epub_inline_images` test
uses an emoji/Telugu prefix, repeated PNG anchors with a 2x2 exact crop, a
decorative JPEG, linked frames and independent story/image ranks. It checks
asset bytes/dimensions, text placement, save/reopen, unchanged native text and
anchor options, no-overwrite, and no-output failures for missing alt/link,
inline captions, above-line/floating anchors and tables. An initial test-only
namespace ambiguity was fixed during the core build. Core tests passed 2/2;
the first installed regression run passed 4/4 including install (13.38 seconds).

The full Mac application/plugins build passed, including a follow-up build
that retains the plain-text fast path when no inline runs are needed. The full
Mac regression run passed **67/67 CTest tests** (144.95 seconds), with
`APSCRIBE_REQUIRE_SCRIPT_FONTS=1` and `PYTHONDONTWRITEBYTECODE=1`. Existing
deployment-target/linker and sandbox cache/palette-write warnings remain.

The generated inline-image sample passed the previously SHA-256-verified
EPUBCheck 5.4.0 with zero fatal/error/warning/info messages. Its current log
reports EPUB 3.4 rules; the exporter still targets EPUB 3.3. Apple Books opened
the synthetic sample; its accessibility tree exposed the text and descriptive
images, with no image entry for the decorative JPEG. The captured reading
surface was blank, so visual and screen-reader fidelity are not certified.
The sample was added to Books without modifying existing library items.
Native Windows/Linux execution and wider reader tests remain pending.

Files: `scribus/epubdocument.cpp/.h`, `epubreadingorder.cpp/.h`,
`epubexport.cpp/.h`, `scribus/plugins/scriptplugin/cmdepub.cpp`,
`scribus/tests/epubexporttests.cpp`, `epubreadingordertests.cpp`,
`scripts/test_epub_inline_images.py`, `scribus/tests/CMakeLists.txt`, and the
two documentation files. Earlier dirty work is retained. Suggested commit
(not made): `feat(epub): preserve linked images at inline text anchors`.
No version bump, commit, push, CI dispatch or release.

Evidence: `/private/tmp/apscribe-epub-inline-{core-build,core-tests,app-build,final-build,integration,final-focused,portable-build,portable-tests,epubcheck,ctest}.log`.

After the follow-up build, the focused core/installed EPUB recheck passed 6/6
including install (9.44 seconds); the rebuilt portable suite passed 21/21
locally on Mac (1.05 seconds). The final CRLF-aware diff check passed. HEAD is
unchanged at `96a2a32`; these changes remain uncommitted.

### Phase 7 slice 48: anchored image captions and above-line figures (2026-10-22, local only)

Inline captions use phrasing-level `span role="figure"` groups with per-occurrence
caption IDs and `aria-labelledby`; no block-level `figure` is placed inside a
paragraph. Caption alignment/relative size and image width use existing saved
metadata. Above-line anchors are promoted to normal figure blocks only when
isolated in a default-spaced body paragraph without character semantics. Their
direction/alignment and image/caption settings survive extraction. Mixed prose,
headings, lists, custom spacing, floating/invalid modes and non-image objects
remain blocking. No native anchor, print-layout or SLA attribute changes.

Review caught and fixed a new offset hazard: after promoting an image token to
an alt-text block, subsequent story offsets must still advance by the original
paragraph length. Both neutral and installed-script fixtures now include a
later inline image. Asset indices are also rebased for promoted image blocks
when stories are combined with independently ranked images.

Core tests cover caption grouping/IDs/styles, heading navigation without caption
leakage, malformed caption metadata, decorative restrictions, above-line
direction/alignment, mixed-order asset indices, subsequent text/image offsets,
and rejection of unsupported placements. The Scripter fixture is extended for
repeated captioned inline occurrences and isolated above-line figures, both
after SLA reopen, retaining text/anchor options and the later inline image.

The former `/private/tmp/apscribe-rc2-2026-10-16-build` directory was no longer
present. A fresh build was configured at
`/private/tmp/apscribe-epub-2026-10-22-build`, installing to
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`. Configuration found
Qt 6.11.2, Python 3.14.7 and libpagemaker 0.0.4. PoDoFo/Boost/OSG remain disabled
as in the earlier local test configuration; these flags do not alter the source
feature defaults. The fresh core run passed 2/2, and the rebuilt portable suite
passed 21/21 locally on Mac (1.42 seconds). Earlier results are not substituted
for today's verification.

Modified for this slice: `scribus/epubdocument.cpp/.h`, `epubexport.cpp/.h`,
`epubreadingorder.cpp/.h`, `scribus/tests/epubexporttests.cpp`,
`epubreadingordertests.cpp`, `scripts/test_epub_inline_images.py`, and the two
documentation files. Suggested commit (not made):
`feat(epub): export inline captions and isolated above-line image figures`.
Prior dirty changes are preserved; no GitHub write, commit or release.

Evidence: `/private/tmp/apscribe-epub-captions-{configure,core-build,core-tests,app-build,portable-configure,portable-build,portable-tests}.log`.

The fresh application/plugins build and follow-up incremental build passed.
All 7 focused core/installed EPUB tests passed, including install (34.26
seconds). The expanded saved-document test passed in 7.14 seconds, covering
caption grouping/unique IDs, caption styling and surrounding text, isolated
above-line figures, the later inline image and unchanged native anchor options
before/after export and SLA reopen. Existing deployment-target/deprecation/
linker warnings remain. Full-suite and validator results are recorded below
once available, rather than inferred from the focused run.

Both generated samples (captioned-inline and isolated above-line) passed the
previously SHA-256-verified EPUBCheck 5.4.0 with zero fatal/error/warning/info
messages. Its logs report EPUB 3.4 rules; the exporter still targets EPUB 3.3.
Logs: `/private/tmp/apscribe-epub-captions-epubcheck-inline.log` and
`/private/tmp/apscribe-epub-captions-epubcheck-above-line.log`. These are package/
markup checks, not certification of reader visual output or screen-reader
announcements. No new reader/UI or Windows/Linux runtime check was performed
for this slice; these gaps remain open.

Final fresh Mac regression: **67/67 CTest tests passed** (338.26 seconds), with
`APSCRIBE_REQUIRE_SCRIPT_FONTS=1` and `PYTHONDONTWRITEBYTECODE=1`. The expanded
installed caption/above-line test passed again in the full run (2.12 seconds).
Both sample EPUBs were generated by that run and then passed EPUBCheck. The
final diff check passed, with existing dirty work retained. Full evidence:
`/private/tmp/apscribe-epub-captions-final-build.log`,
`/private/tmp/apscribe-epub-captions-integration.log`, and
`/private/tmp/apscribe-epub-captions-ctest.log`. The local test app is
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`.

### Phase 7 slice 49: basic anchored text tables (2026-10-22, local only)

The mixed reflowable path now exports rectangular text tables anchored as the
sole token of a default-spaced body paragraph (inline or above-line). It writes
real XHTML tables/rows/cells, plain cell paragraphs, direction/alignment and
preserved spaces. Native table RTL is retained. Exactly one explicitly configured
header row becomes `thead`/`th scope="col"`; zero headers stays ordinary `td`.
An optional String object attribute `scribus:epub-table-caption` supplies the
native `caption`, using existing SLA attribute persistence. No table name,
font size or colour is used to guess a caption or header role.

Limits: unmerged grid, <=100 columns, <=1000 rows, <=10000 cells, <=1 header
row and no total-row classification. Named/rich/list/grid/spacing cell content,
marks, controls, nested objects, complex/merged tables, floating/invalid modes,
standalone page tables and anchors mixed with prose/headings/lists remain
blocking. `table-fidelity` warnings disclose omitted borders, fills, padding,
typography and print dimensions. This is not full print-layout fidelity or
accessibility certification. Native table text, anchors and cells are read-only;
the existing story-offset rule preserves a following inline image.

Core tests cover semantic markup, row/cell order, header scopes, paragraphs,
RTL/alignment, spaces, malformed grids/text, conflicting tokens and unsupported
anchor contexts. The installed `epub_anchored_tables` fixture covers Unicode/
emoji text before the table, a later JPEG, caption and configured header/RTL
styles, inline/above-line modes, unchanged native text/anchors/cells, SLA
save/reopen and no-overwrite. Failures create no EPUB for merged cells, controls,
floating/standalone tables, complex headers, totals or a named paragraph style.
Its initial synthetic XML used obsolete `DOCUMENT`/`ANNAME` names; those were
corrected to this format's `Document`/`AutoName` before the successful run.

Application/plugins build and follow-up build passed. Core tests passed 2/2
(1.59 seconds); the local Mac portable suite passed 21/21 (1.45 seconds).
The final focused core/installed run passed 6/6 including install (7.90 seconds).
Existing deployment-target/linker and sandbox font-cache/palette warnings remain.
The full installed Mac suite passed 68/68 (147.36 seconds), including the new
table fixture. The generated table sample passed EPUBCheck 5.4.0 with zero
errors, warnings, fatal messages or informational messages. The validator
reports current EPUB 3.4 rules; the exporter target remains EPUB 3.3.

Apple Books imported and opened the synthetic Anchored Table Proof. The page
capture visibly showed its caption, bold first-row headers, two-column RTL
placement, Telugu/Arabic cell text and separate One/Two cell paragraphs. The
following page showed the later image and After text; its accessibility tree
exposed the image description. The first page's accessibility tree exposed the
caption/header/cell text as one combined text entry, not separate table/cell
roles. This checks basic visible rendering and content order only, not
screen-reader table navigation, shaping correctness or accessibility conformance.
One synthetic sample was added to Books; existing library items were untouched.
Native Windows/Linux runtime and broader reader/screen-reader checks remain
pending.

Files: `scribus/epubexport.cpp/.h`, `epubreadingorder.cpp/.h`,
`epubdocument.cpp/.h`, `scribus/plugins/scriptplugin/cmdepub.cpp`,
`scribus/tests/epubexporttests.cpp`, `epubreadingordertests.cpp`,
`scripts/test_epub_anchored_tables.py`, `scribus/tests/CMakeLists.txt`, and the
two documentation files. No new source translation unit/dependency or SLA
schema is added. C++ model structures expanded and application/plugins were
rebuilt together; external binary plugin ABI compatibility is not claimed.
Suggested commit (not made):
`feat(epub): export isolated anchored rectangular text tables`.
Earlier dirty work is retained. No commit, push, CI dispatch, version or release.

Evidence: `/private/tmp/apscribe-epub-tables-{core-build,core-tests,app-build,final-build,portable-build,portable-tests,integration,integration-final,ctest,epubcheck}.log`.

### Phase 7 slice 50: merged body cells (2026-10-25, local only)

The bounded anchored text-table path now preserves native body-cell row/column
spans. The XHTML writer emits each origin once with `rowspan`/`colspan`, skipping
covered grid positions; origin text/paragraphs, caption, ordinary column headers
and RTL direction remain semantic content. Dormant native underlying cells are
not exported as extra content. No native geometry/layout or SLA schema changes.
Merged headers, including a header/body crossing, are blocked with a specific
preflight error until explicit header associations can be mapped. Existing
limits on cell content, anchor context and grid size are retained.

The dense neutral grid carries origin spans or empty covered positions. Shared
validation rejects out-of-range/negative/partial-zero spans, holes, overlaps,
content in covered positions and merged header rows before writing. Core writer
tests cover simultaneous distinct merges and fully covered later rows; the
reading-order test verifies preserved span data and rejects covered-cell text.
The installed Scripter fixture exports horizontal, vertical, rectangular and
whole-table headerless merges, then checks each after SLA save/reopen. Both
anchor modes, exact following-image bytes, unchanged native text/anchor options,
no-overwrite and merged/crossing-header no-output rejection are exercised.

Core tests passed 2/2 (1.77 seconds), the Mac application/plugins build succeeded,
and portable tests passed 21/21 locally on Mac (1.35 seconds). The initial
installed table/image/mixed-content run passed 4/4 including install (9.00
seconds). Three generated span samples passed EPUBCheck 5.4.0 with zero errors,
warnings, fatal or informational messages. Its current rules report EPUB 3.4;
the exporter still targets EPUB 3.3. All 68 Mac CTest tests passed (148.40
seconds). A final installed run passed 4/4 including install (8.36 seconds),
after assigning distinct identifiers/titles to the three reader samples to
avoid confusing a cached earlier book with new output. These final samples
also passed EPUBCheck with zero messages.

Apple Books imported Merged Table Proof — rowspan and visibly showed one copy
of the merged origin's text, the caption and column headers, and the other
body-cell paragraphs; the following image rendered on the next page and its
description appeared in the accessibility tree. Covered native cell text did
not appear as an additional cell. The first-page accessibility tree still
exposed the table as one combined text entry, not separate cell roles. This is
a bounded visual/content-order check, not screen-reader navigation or full
layout/accessibility certification. One synthetic book was added without
changing existing library items. Existing newer-Homebrew-library
deployment-target warnings remain; native Windows/Linux compatibility is not
certified by local Mac tests.

Files: `scribus/epubexport.h/.cpp`, `epubdocument.cpp/.h`,
`scribus/tests/epubexporttests.cpp`, `epubreadingordertests.cpp`,
`scripts/test_epub_anchored_tables.py`, and these two documentation files.
Existing model structures expanded and app/plugins were rebuilt together;
external binary plugin ABI compatibility is not claimed. No dependency added.
Suggested commit (not made): `feat(epub): retain anchored table body-cell spans`.
Earlier dirty work is preserved. No commit, push, CI dispatch, version or release.

Evidence: `/private/tmp/apscribe-epub-spans-{core-build,core-tests,app-build,portable-build,portable-tests,integration,integration-final,ctest,rowspan-epubcheck,rectangle-epubcheck,headerless-epubcheck,rowspan-final-epubcheck,rectangle-final-epubcheck,headerless-final-epubcheck}.log`.

### App version 2.0.1 (2026-10-25, local only)

The numeric app version is now `2.0.1` using major.minor.patch notation, not
`2.01`. Small revision increments can continue as `2.0.2` etc.; larger feature
milestones can use `2.1.0`. This is a development-version change, not a stable
release or completion of Phase 7. Existing GitHub RC1/RC2 tags/assets are untouched.

Updated CMake, Mac bundle/legacy installer plists, Windows MSVC 2019/2022/2026
resource/config headers, NSIS/PowerShell defaults and distribution metadata.
Fixed `config.h.cmake` to substitute `@VERSION@`, preventing a future CMake bump
from leaving the running app on a hard-coded old version. Mac Finder short/build
versions now agree. Future candidate packaging defaults use `2.0.1-rc1`; shell
smoke checks compare the exact requested numeric version instead of a stale
constant. Candidate files/workflows were edited locally only, not executed on
GitHub. Readmes distinguish source version from existing downloads.

Added `ci/portable/check_app_version.cmake` to both CTest suites to catch drift
among those sources. It passed on this tree, and an isolated temporary fixture
with CMake version 2.0.2 correctly failed against 2.0.1 Windows resources without
changing the real source. All 22 portable tests passed locally on Mac (1.85
seconds); source plists passed `plutil -lint`, and the Mac staging script passed
`bash -n`. The full Mac application/plugins rebuild and install succeeded.
Both the build executable and installed app reported `Apscribe Version 2.0.1`;
installed `CFBundleShortVersionString`/`CFBundleVersion` were both `2.0.1`.
An isolated offscreen Scripter smoke test confirmed `SCRIBUS_VERSION == '2.0.1'`
and the first three `SCRIBUS_VERSION_INFO` values `(2, 0, 1)`. All 69 full Mac
CTest tests passed (142.86 seconds), including the new consistency check and
the retained EPUB, document-open, workspace and shaping tests. Existing
deployment-target/linker and offscreen/font warnings remain. No new
Windows/Linux native installer or runtime is certified by these source checks.

Version-file changes are separate from the retained Phase 7 and earlier dirty
work. Suggested commit (not made): `chore(version): bump Apscribe to 2.0.1`.
No commit, push, CI dispatch, release publication or user app replacement.
Evidence: `/private/tmp/apscribe-2.0.1-{build,portable-build,portable-tests,negative-version-test,build-version,install,installed-version,scripter-version,ctest}.log`.
Updated local test app: `/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`.

### Phase 7 slice 51: table-cell character semantics (2026-10-25, local only)

Supported anchored table cells now accept named character styles when explicitly
mapped through the existing Emphasis/Strong choices. Text-only runs become
`em`/`strong`; plain text and paragraph boundaries are preserved. Unmapped styles
report their cell coordinates/name and block output. Shared style discovery
includes cell origins so the existing export dialog and Scripter report see the
same names, without offering unused definitions or dormant covered-cell styles.
No new UI control, Scripter signature, dependency or SLA schema was introduced.
Cell paragraph styles and broader typography remain unsupported; the existing
fidelity warning still discloses omitted native appearance. Named styles are not
guessed from appearance or rewritten by export.

Core tests cover markup/escaping, Unicode, empty paragraphs, run concatenation,
invalid semantic kinds/text and raw object tokens; reading-order tests retain
the neutral runs. The installed table fixture uses saved native style definitions
and `TableData/Cell/StoryText` runs for header/body/Unicode/multi-paragraph cells.
It checks used-style discovery, unmapped/partial-map no-output errors, explicit
mapping, SLA save/reopen, no-overwrite, unchanged native text/anchors, a later
JPEG, merged origins and exclusion of a style used only in a covered cell. Its
first new XML fixture mistakenly searched for direct Cell children; it was
corrected to TableData/Cell before the successful installed run.

Application/plugins build succeeded; core tests passed 2/2 (1.93 seconds),
portable tests passed 22/22 locally on Mac (1.40 seconds), and the focused native
run passed 5/5 including install (11.97 seconds). The styled sample passed
EPUBCheck 5.4.0 with zero errors/warnings/fatal/informational messages; its current
rules report EPUB 3.4 while the exporter target remains 3.3. Apple Books visibly
rendered italic Alpha/One and bold Two/Telugu in the synthetic sample, with its
caption and RTL columns. Its accessibility tree still combined cell text into
one entry; screen-reader cell navigation/conformance is unverified. One synthetic
book was imported without changing existing library items. Native Windows/Linux,
broader readers and native mapping-control click-through remain pending. The
shared UI data path is covered through Scripter discovery, not a new UI click test.
All 69 Mac CTest tests passed (158.86 seconds), including the final extended
table fixture with the covered-cell-style and partial-map no-output checks.
The version-consistency check still passes at 2.0.1. Diff whitespace checks pass.

Files: `scribus/epubexport.h/.cpp`, `epubdocument.cpp/.h`,
`scribus/tests/epubexporttests.cpp`, `epubreadingordertests.cpp`,
`scripts/test_epub_anchored_tables.py`, and the two documentation files.
Model structures expanded and app/plugins were rebuilt together; external binary
plugin ABI compatibility is not claimed. Existing deployment-target/linker and
offscreen/font-cache warnings remain. Earlier dirty work is preserved; version
stays 2.0.1. Suggested commit (not made):
`feat(epub): map named character semantics in table cells`.
No commit, push, CI dispatch or release publication.

Evidence: `/private/tmp/apscribe-epub-table-styles-{core-build,core-tests,build,portable-build,portable-tests,integration,integration-final,epubcheck,ctest}.log`.

### Phase 7 slice 52: named cell paragraphs mapped to Body (2026-10-25, local only)

The native table adapter now accepts an effective named cell paragraph style
only with an explicit existing paragraphStyles mapping to Body (0). Missing or
partial maps and Heading 1–6 choices produce a cell/name-specific error before
output. Named styles in visible cell paragraphs now feed the shared style list
used by the native export dialog and Scripter; unused definitions and covered
cell styles do not require mappings. Header roles remain tied to native header
metadata, not style names. A shared story/cell style needs a global Body mapping
in this limited path; separate native styles are needed for different roles.

The existing style/layout limits still apply after mapping, including rejection
of non-default indents/spacing and baseline grids. Table-wide paragraph-style
defaults are still separately unsupported. Character runs, effective alignment,
empty/final cell paragraphs, Unicode, captions, RTL columns and body spans remain
supported. No neutral model/writer, native layout, SLA schema, public signature,
dependency or version change was made.

The installed fixture creates native paragraph definitions and explicit saved
cell paragraph references, checks used/unused names, no-output rejection for
unmapped/partial/heading choices, successful Body mapping, right/center alignment,
empty and final paragraphs, character semantics, SLA save/reopen, no-overwrite,
unchanged native text/anchor options and the following JPEG. An unmapped visible
paragraph style must disappear from required mappings when its cell is covered
by a merge. Separate mapped fixtures with indents or grids remain blocking.

Mac application/plugins build succeeded. Core tests passed 2/2 (0.73 seconds),
all 22 portable tests passed locally on Mac (1.65 seconds), and the initial
focused native run passed 5/5 including install (13.92 seconds). The generated
paragraph-style sample passed EPUBCheck 5.4.0 with zero error/warning/fatal/info
messages; current rules report EPUB 3.4 while export targets 3.3. All 69 Mac
CTest tests passed (160.18 seconds), including the added covered-paragraph-style
check. Version consistency and diff whitespace checks also passed. No new reader visual, screen-reader or native
mapping-control click-through check was performed in this slice; the writer and
model were unchanged. Native Windows/Linux runtime and broader reader/accessibility
verification remain pending. Existing deployment-target/linker and offscreen/font
warnings remain.

Files: `scribus/epubdocument.cpp/.h`,
`scribus/tests/scripts/test_epub_anchored_tables.py`, and the two documentation
files. Suggested commit (not made):
`feat(epub): allow explicit Body mappings for named table-cell paragraphs`.
Earlier dirty work is preserved; app version remains 2.0.1. No commit, push,
CI dispatch, reader-library change or release publication.

Evidence: `/private/tmp/apscribe-epub-table-paragraphs-{build,core-tests,portable-tests,integration,epubcheck,ctest}.log`.

### Phase 7 slice 53: cell paragraph distances (2026-10-26, local only)

Supported cell paragraphs now carry effective left/right indents, first-line
indent, and before/after spacing. Ordinary paragraphs and cells use the same
CSS formatter and finite-distance helper; RTL paragraphs swap physical margins.
Non-default distances are emitted in points; default cell markup stays unchanged.
Each value must be finite and within +/-10000 points inclusive, retaining the
existing ordinary-paragraph limits. Negative/hanging values are supported, not
automatically recommended. Readers may override CSS; no exact print or viewport
fit is promised. Table-fidelity warnings now distinguish retained paragraph
distances from omitted cell padding, font appearance, borders/fills and print
dimensions. Baseline grids, lists/drop caps, merged headers, nested content and
floating/standalone tables remain blocked; fixed leading is still not reproduced.

Core tests cover both directions, default/empty paragraphs, strong runs with
spacing, boundary values and no-output rejection for NaN/infinity/out-of-range
values in every metric. The reading-order model retains metrics and rejects an
invalid table snapshot. The installed fixture checks inherited named Body style
distances in LTR/RTL, mixed/final/empty paragraphs, alignment/emphasis, unchanged
native text/anchor options, exact following-image bytes, no-overwrite, save/reopen
and merged cells. Invalid distances and mapped grids/lists still reject output.
An initial compile error in the new pointer-to-member test helper was corrected
before the successful core and application builds; no production workaround was
needed for it.

Mac app/plugins build and follow-up build passed. Core tests passed 2/2 (1.48
seconds), portable tests passed 22/22 locally on Mac (1.31 seconds), the focused
installed run passed 5/5 including install (13.36 seconds), and all 69 Mac CTest
tests passed (155.71 seconds). Version consistency and diff whitespace checks pass.
Existing deployment-target/linker and offscreen/font warnings remain.

The old temporary validator directory was absent. With turn-scoped network
permission, EPUBCheck 5.4.0 was restored from the official W3C GitHub release.
Its ZIP SHA-256 matched the release API digest:
`33350c61038e71dfb3d45a76aed04bf5481e6d5500cb780f6e98db8bbd15a28c`.
The archive paths were checked before extraction. Both new samples then passed
with zero fatal/error/warning/info messages; current validator rules report
EPUB 3.4 while the exporter still targets 3.3. Failed initial validator invocations
only reported the missing jar and are not counted as successful validation.
Restored validator: `/private/tmp/apscribe-epubcheck-2026-10-26.iJ0efF`.

Apple Books imported Cell Spacing Proof 1. Its visible page showed the cell text,
caption, emphasis and separated columns, and the next page showed the later
image with its description in the accessibility tree. Exact point distances
were not measured. Cell text still appeared as one combined accessibility entry,
so screen-reader cell navigation/conformance remains unverified. One synthetic
book was added without changing existing library items. Native Windows/Linux,
other readers and native mapping-control click-through remain pending.

Files: `scribus/epubexport.h/.cpp`, `epubdocument.cpp/.h`,
`scribus/tests/epubexporttests.cpp`, `epubreadingordertests.cpp`,
`scripts/test_epub_anchored_tables.py`, and the two documentation files. No new
dependency, source translation unit, public Scripter signature or SLA schema.
Model structures expanded; app/plugins were rebuilt together. External binary
plugin ABI compatibility is not claimed. Earlier dirty work is preserved;
version remains 2.0.1. Suggested commit (not made):
`feat(epub): preserve bounded table-cell paragraph distances`.
No commit, push, CI dispatch or release publication.

Evidence: `/private/tmp/apscribe-epub-table-spacing-{core-build,core-build-final,core-tests,build,build-final,portable-build,portable-tests,integration,ctest,ltr-epubcheck,rtl-epubcheck,ltr-epubcheck-final,rtl-epubcheck-final}.log`.

### Phase 7 slice 54: single-row merged column headers (26 October 2026)

Supported isolated anchored text tables now accept horizontal merges in their
single configured header row. A table with a merged header gets a unique ID on
each visible header origin and explicit `headers` associations on every body
origin. References cover all logical columns of a body colspan, deduplicated
within a group and retained across groups, independently of LTR/RTL display.
IDs use global block positions to avoid collisions across tables and chapters.
Unmerged headers retain `scope="col"`; merged headers do not invent colgroup
scope. Simple-header and headerless output stays unchanged. Every visible header
must have non-whitespace text when this explicit-association path is active.
More than one header row, header/body-crossing merges and the existing unsupported
cell/content/layout cases still block export without output.

The mechanism follows [W3C WAI's explicit ID/headers guidance](https://www.w3.org/WAI/tutorials/tables/multi-level/)
and [HTML's same-table, unique-reference requirements](https://html.spec.whatwg.org/multipage/tables.html#attr-tdth-headers),
but supports only a single header tier. No upstream or third-party source code
was copied. This is semantic association, not an accessibility certification.

Core writer tests cover two tables in a chapter, chapter splits, distinct IDs,
RTL/LTR, rectangular body spans, spanning across header groups and no duplicate
header references. Model tests retain merged headers and reject blank labels.
The installed Scripter fixture checks both directions, merged header/body cells,
SLA save/reopen, unchanged native text/anchor options, exact following-image
bytes, no-overwrite, and no-output rejection of blank/cross-body/multi-row
headers. Earlier covered-cell and malformed-grid tests remain in place.

Mac application/plugins build and final no-op build passed. Core tests passed
2/2 (1.30 seconds); all 69 Mac CTest tests passed (154.09 seconds); all 22 portable
tests passed locally on Mac (1.31 seconds); focused installed tests passed 5/5
including install (13.64 seconds). Version consistency and diff whitespace checks
pass. Existing deployment-target/linker and offscreen/font warnings remain.

LTR and RTL samples in `/private/tmp/apscribe-epub-merged-header-proof.xjEKEM`
both passed the restored official EPUBCheck 5.4.0 with zero fatal/error/warning/info
messages (current EPUB 3.4 rules, exporter target 3.3). Apple Books visibly showed
the RTL merged header once above its body cells and the later image on page 2.
The accessibility tree still exposed combined table text rather than navigable
cells, so screen-reader header announcements/conformance are not certified.
One synthetic book was added without changing existing library items.
Native Windows/Linux and other reader/accessibility testing remain pending.

Files: `scribus/epubexport.h/.cpp`, `epubdocument.cpp/.h`,
`scribus/tests/epubexporttests.cpp`, `epubreadingordertests.cpp`,
`scripts/test_epub_anchored_tables.py`, and the two documentation files. No new
dependency, model field, Scripter signature or SLA schema. Earlier dirty work is
preserved; version remains 2.0.1. Suggested commit (not made):
`feat(epub): associate single-row merged headers with table data`.
No commit, push, CI dispatch or release publication. Phase 7 remains incomplete.

Evidence: `/private/tmp/apscribe-epub-header-{core-build,core-tests,build,build-final,portable-build,portable-tests,integration,ctest,ltr-epubcheck,rtl-epubcheck}.log`.

### Phase 7 slice 55: reflowable content batch (26 October 2026)

This batch closes four bounded content gaps, not all reflowable requirements:

- Multiple configured column-header tiers with horizontal/vertical header merges
  confined to the header area. Lower headers reference applicable earlier tiers;
  body cells reference all tiers over their logical columns. Stable unique IDs,
  deduplicated same-table references, no self/cyclic links, nonblank labels and
  RTL/LTR parity are covered. Single simple-header markup is unchanged. Invalid
  header counts and header/body-crossing spans remain rejected. The mechanism
  follows [W3C explicit header associations](https://www.w3.org/WAI/tutorials/tables/multi-level/),
  not guessed header roles from formatting. Deduplication uses a set so long
  header chains do not require repeated linear searches.
- Forced native U+2028 breaks become `br` in text, headings, supported lists,
  table cells and visible captions; repeated/trailing breaks stay in the same
  paragraph/list item. Navigation labels normalize those separators to spaces.
  Paragraph, column and frame breaks retain their distinct handling. Unsupported
  controls/marks continue to block export rather than being flattened.
- Native super/sub effects become independent text-position metadata and
  `sup`/`sub`, combined with existing mapped `em`/`strong` in stories and cells.
  Invalid positions, mismatched snapshots, conflicting effects and shifted
  anchored objects are rejected. This does not preserve arbitrary baseline
  offsets, script scaling or full typography. Scripter kind/text tuples and
  signatures are unchanged; those tuples do not expose the new position field.
- Explicit pixel-aligned JPEG frame crops join the bounded PNG crop path. Crops
  are encoded as PNG with matching media type and extension, retaining decoded
  pixels without another JPEG compression. Crop-off restores original file bytes.
  Rectangular, positive uniform scale, integer viewport, full coverage and size
  limits remain; general colour/rotation/masks/effects/fractional crops are not
  implemented. Full-image viewports need not re-encode the source.

Core tests cover three header tiers, ancestor links, body spans across groups,
header rowspans, blank/malformed/cross-boundary rejection, run positions,
semantic nesting, repeated/trailing line breaks and navigation labels. The
portable reading-order suite covers position propagation and invalid snapshots.
The expanded anchored-table fixture checks two header tiers with plain,
horizontal and vertical headers in both directions before/after SLA reopen.
New installed `epub_content_text` checks headings, lists, super/sub mixed with
semantic character styles, Telugu/emoji, cell breaks/effects, native save/reopen,
unchanged text/anchors, no-overwrite, conflicting-effect no-output rejection,
and JPEG crop packaging after reopen. Workspace tests compare PNG/JPEG crop
pixels against the Qt-decoded source and check exact bytes with cropping off.

During development, an obsolete unit expectation still rejected two header
rows; it was replaced with an out-of-bounds-header test. New fixture fixes
included clearing the text selection before reading all text, using the actual
`setCharacterStyle` API, native CR paragraph offsets, and flushing its final
success marker. These were test-helper errors, not production crash fixes.
JPEG fixtures now use `scaleImage` (points per pixel), since `setImageScale`
uses the source DPI and the repository JPEG is not the PNG fixture's resolution.
Initial failed runs are retained in logs and are not counted as successful QA.

Files: `scribus/epubexport.h/.cpp`, `epubreadingorder.h/.cpp`,
`epubdocument.h/.cpp`, Scripter's `cmdepub.h`, tests' CMake registration,
`epubexporttests.cpp`, `epubreadingordertests.cpp`,
`testWorkspaceVerification.h/.cpp`, `scripts/test_epub_anchored_tables.py`,
`test_epub_content_text.py`, `test_epub_mixed_reading_order.py`,
`test_epub_image_frame_preflight.py`, and the two documentation files.
No new runtime dependency, public Scripter command or SLA schema. Neutral
structures expanded; app/plugins must be rebuilt together. External binary
plugin ABI compatibility is not claimed. Earlier dirty changes remain intact.
Suggested commits (not made): `feat(epub): support multiple column-header tiers`,
`feat(epub): retain forced breaks and native script positions`,
`feat(epub): crop decoded JPEG pixels into PNG assets`.

The current completion checklist is at the top of `doc/phase7-epub.md`.
Fonts/CSS, deeper/mixed/custom lists, rich/standalone/floating tables, general
image transforms/colour, links/notes/publication structure and broader
preflight/reader/platform verification are still pending. Fixed-layout is not
part of this batch. Version stays 2.0.1; no commit, push, CI dispatch or release.

Final verification: app/plugins builds and the final no-op build pass; the focused
run passed 10/10 (21.46 seconds), all 70 Mac CTest tests passed (161.07 seconds),
and all 22 portable tests passed locally on Mac (0.72 seconds). The workspace
suite passed (45.85 seconds), including decoded PNG/JPEG crop pixel comparisons.
Version consistency and CRLF-aware diff whitespace checks pass. Plain default
`git diff --check` still flags pre-existing CRLF lines in unrelated dirty files;
they were preserved. Existing Homebrew deployment-target/linker, sandbox
font-cache/charpalette and offscreen warnings remain.

All ten fresh EPUBs in `/private/tmp/apscribe-epub-content-reviewed-proof.v3kNGl`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages. Each has a
matching `.epubcheck.log` in that directory. This uses the previously restored
official W3C validator, whose current rules report EPUB 3.4, while the exporter
still targets 3.3. No new dependency was downloaded or committed.

Apple Books exposed the text proof's heading/breaks/formula/list/cells in its
accessibility text; the page capture was blank, so script-position visual fidelity
is not certified. The RTL multi-tier proof visibly showed both header tiers,
caption and body cells, then the following image on page 2. Table accessibility
text was still combined, not navigable cells. Two synthetic books were added
without modifying existing library items. Native Windows/Linux, wider readers,
screen-reader navigation and the remaining content checklist are pending.

Evidence: `/private/tmp/apscribe-epub-content-{core-build-1,core-tests-1,core-build-2,core-tests-2,build,build-2,build-final,build-final-2,build-review,integration-1,text-integration-2,text-integration-3,text-integration-4,text-integration-5,text-integration-6,text-integration-7,integration-final,jpeg-integration-2,focused-final,portable-build-final,portable-tests-final,ctest}.log`.
Early failed test-helper runs are not counted as passing verification. Final
successful runs include all subsequent production and fixture corrections.

### Phase 7 slice 56: text appearance and deeper/mixed lists (26 October 2026)

The limited export dialog now has an unchecked-by-default
`epubPreserveTextAppearance` checkbox. It reads resolved family, base size,
bold/italic face flags, shaded RGB colour, tracking and supported decorations
into validated CSS spans in stories and cells. Character semantics still require
explicit maps. Font names are escaped as CSS strings, colour tokens restricted
to hex/transparent, numeric fields bounded/finite, and malformed values reject
output. Appearance surrounds script-position elements so a base font size does
not suppress relative super/sub sizing. Fonts are not embedded; reader overrides,
substitution, colour differences and unsupported typography/effects remain
disclosed. The Book/Frame/run structures grew; app/plugins were rebuilt together.
External binary plugin ABI compatibility is not claimed.

Scripter mixed preflight accepts an optional third Boolean
`preserveTextAppearance`; both export calls accept it after the existing optional
author. Default false preserves existing semantic export behaviour. Non-Boolean
options raise TypeError. The in-app checkbox refreshes a structured
`text-appearance` warning. A bounded offscreen modal test checks initial-off,
warning refresh and unchanged text on Cancel. No native preferences or SLA schema
were added and no font files were copied.

Lists use a bounded stack up to eight levels, not the previous fixed two-level
writer. Standard bullets and existing supported local numeric formats may mix.
Level jumps/orphans, depth beyond seven, custom formats/markers/restart scopes,
overflow and invalid labels remain blocking. Native generated visual labels are
retained as escaped plain text for nested numbering; mixed numeric branches
require such a mark rather than guessing bullet-ancestor counters. Native marks
are read only, not generated/updated by the exporter. All-number model callers
can still derive labels from validated counter metadata. Existing semantic list
type/start data remains; explicit visual labels retain the existing aria-hidden
policy, which is not screen-reader compound-number certification.

Opt-in authored list CSS drops container defaults and uses inside markers.
Physical child left/right margins subtract the actual parent item's physical
margins, after resolving both directions. First-line and before/after distances
remain authored values. One style attribute carries both spacing and custom
number-marker rules. List marker alignment/wrapping may differ from print.
Default export still blocks authored list distances unless the option is enabled.
Child direction is based on the actual parent item, not only the first item's
list-container direction.

Writer/model tests cover CSS escaping/token rejection, numeric bounds, position
and semantic nesting, eight-level/mixed structural validity, unknown mixed
labels, over-depth rejection, parent-relative spacing in LTR/RTL and an LTR child
of a later RTL item in an initially LTR list. Installed fixtures compare native
number marks against XHTML for deep and mixed branches before/after reopen,
including opt-in distances, semantic fallback rejection, unchanged native text,
no overwrite and retained story/image/table behaviour. CSS tests cover both
export APIs, option typing, preflight warning, cell spans and unique reader-proof
metadata. Existing numbering-format combinations/rejection fixtures remain.

Initial compile fixes were explicit typed construction for a Qt list append and
a QString test literal. An obsolete model rejection for a now-valid third level
was replaced by an out-of-range-depth test. Initial spacing assertions assumed a
different CSS number formatter; the final tests parse/check the existing point
format. The no-overwrite repeat needed to retain the appearance flag. Production
corrections included a missing CSS declaration separator, script-size nesting,
and actual-parent-item direction inheritance. Early failed runs are retained and
not counted as successful QA.

Files: `scribus/epubexport.h/.cpp`, `epubreadingorder.h/.cpp`, `epubdocument.cpp`,
`scribus.cpp`, Scripter `cmdepub.h/.cpp`, `epubexporttests.cpp`,
`epubreadingordertests.cpp`, `testWorkspaceVerification.h/.cpp`,
`scripts/test_epub_content_text.py`, `scripts/test_epub_nested_numbering.py`,
and the two documentation files. Suggested commits (not made):
`feat(epub): add opt-in resolved text appearance CSS`,
`feat(epub): preserve deep and mixed native list numbering`,
`feat(epub): map authored list distances relative to parent items`.
No new runtime dependency, commit, push, CI dispatch or release publication.
Version remains 2.0.1; earlier dirty work and GPL notices are preserved.

This does not finish all reflowable work: font embedding, remaining typography,
rich/standalone/floating tables, links/references/notes, general image transforms,
publication options, exhaustive preflight and broader reader/platform verification
remain open. Fixed-layout remains a separate track, not a fallback.

Final verification: Mac application/plugins builds and the no-op review build
pass. The focused run passed 9/9 (20.88 seconds). A first full run passed 70/70
(156.67 seconds); after the final actual-parent-direction correction the full
suite passed 70/70 again (162.00 seconds), with workspace/UI tests passing in
47.70 seconds. All 22 portable tests passed locally on Mac (0.86 seconds).
The default-off checkbox/warning refresh/Cancel path is tested offscreen, not a
claim of complete manual UI or cross-platform interaction verification.

All seven fresh samples from the final full run passed the restored official
EPUBCheck 5.4.0 with zero fatal/error/warning/info messages. The validator reports
current EPUB 3.4 rules; export target is still 3.3. Final samples and matching
`.epubcheck.log` files:
`/private/tmp/apscribe-epub-styled-lists-verified-proof.kB3T8G`.
Earlier successful samples were also validated in
`/private/tmp/apscribe-epub-lists-complete-proof.a2xy5F` and
`/private/tmp/apscribe-epub-appearance-reviewed-proof.XELsjD`; neither path name
is a feature-completion claim.

Apple Books imported the uniquely identified Reflowable Text Appearance proof.
Its accessibility text exposed the heading/formula/breaks/bullet/cells, but the
reading page capture was blank. No visual font/colour/script or screen-reader
fidelity certification is claimed. One synthetic book was added without changing
existing library items. No new deep-list reader visual test or native
Windows/Linux run was completed. Broader verification and remaining content work
are still open.

Version consistency and CRLF-aware whitespace checks pass. Existing Homebrew
deployment-target/linker, sandbox font-cache/charpalette and offscreen warnings
remain. HEAD stays `96a2a32`; no staging/commit/push/CI/release operation occurred.
Evidence includes `/private/tmp/apscribe-epub-text-lists-{direction-build,focused-verified,portable-build-verified,portable-tests-verified,ctest,ctest-verified,build-review}.log`,
plus the earlier appearance/deep-list/authored-list build and failure logs.

## Phase 7 slice 57 — authored URI links (27 October 2026, local only)

`epubexport.h/.cpp` add validated whole-text-block external targets and escaped,
fully encoded XHTML links. `epubreadingorder.h/.cpp` carry explicit frame targets,
reject chained/empty/object-bearing link frames, and leave empty paragraphs
unlinked. `epubdocument.cpp` admits native URI text annotations only, rejects
unsafe/ambiguous targets and additional event scripts, and reports the frame-level
mapping through structured preflight. No external target is fetched or activated.
Existing SLA/PDF annotation data and native editing are unchanged. Internal
cross-references, notes, arbitrary text ranges and image links remain pending.

`epubexporttests.cpp` covers encoding, escaped query strings, semantic runs,
unsafe input and proper nested-list link closure. `epubreadingordertests.cpp`
covers mapped heading/body/list links, blank paragraphs and invalid source frames
in C++17. New `scripts/test_epub_links.py` plus `tests/CMakeLists.txt` exercise
both actual Scripter export paths, native annotation save/reopen, no-overwrite,
mail links, extra-event scripts, chain-root/continuation rejection, unmodified
source data and absence of URL auto-linking. `doc/phase7-epub.md` records the
bounded policy and standards references. Existing dirty work is retained.

Suggested reviewable commits for a later approved phase publication (not made):

1. `EPUB: validate and preserve explicit external text-frame links` — neutral
   model, writer, native adapter and unit/portable coverage.
2. `EPUB: verify native URI links across export and SLA reopen` — native fixture,
   CTest registration and progress/verification documentation.

These suggestions describe this slice only; the surrounding uncommitted EPUB
changes require their own staged review. App version remains 2.0.1.

Verification evidence: Mac app/plugins build passed after explicitly rerunning
CMake autogen for missing temporary UI headers (the first build stopped in
unrelated colorwheel/pixmap generated headers). The final review build reports
no work. The full native suite passed **71/71**, 160.39 seconds, including
workspace/UI verification at 44.76 seconds. All **22/22 portable** C++17 tests
passed locally on Mac, 6.75 seconds; the old portable CMake cache was absent, so
`/private/tmp/apscribe-epub-2026-10-27-portable` was configured afresh. Native
Windows/Linux and reader activation are not verified. Existing deployment-target,
offscreen and sandbox font/charpalette warnings remain; no unrelated source
refactor was made to address them.

The initial focused EPUB run passed 12/12, 32.97 seconds. Review then strengthened
the empty-link and email-presence test assertions; the final focused rerun
passed 12/12, 26.70 seconds.
The full-run synthetic proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_links/external-links-epub-links-lnbj65or.epub`
passes official EPUBCheck 5.4.0 with zero fatal/error/warning/info messages.
It reports EPUB 3.4 rules; the exporter target remains 3.3. This is package
validation, not destination reachability, reader activation, accessibility or
all-content certification. No reader/library/user document was changed.

Logs: `/private/tmp/apscribe-epub-links-{build,regenerate,rebuild,review-build,review-tests-build,core-tests,focused-tests,focused-final,full-tests,portable-configure,portable-build,portable-tests,epubcheck,epubcheck-final}.log`.
CRLF-aware whitespace/version checks pass; HEAD remains `96a2a32`. Nothing was
staged, committed, pushed or published, and no GitHub workflow was dispatched.

## Phase 7 slice 58 — internal paragraph references (27 October 2026, local only)

Changed `epubexport.h/.cpp` for zero-text anchors, validated internal targets and
deterministic chapter-aware XHTML IDs/hrefs; `epubreadingorder.h/.cpp` for UTF-16
anchor offsets, expanded-reference targets, global validation across stories and
safe mixed-story assembly; `epubdocument.cpp` for read-only native anchor/
paragraph-reference extraction, current target text, source style replication,
structured warnings and explicit rejections. Only reference-bearing stories
allocate the per-unit target vector. No SLA schema, native editing, PDF output or
application-version change is needed. Existing dirty work and GPL notices remain.

`epubexporttests.cpp` covers cross-chapter hrefs/IDs, styled labels, opaque Unicode
names and invalid graphs. `epubreadingordertests.cpp` covers cross-story and mixed
order, adjacent/end anchors, malformed offsets, surrogate splitting, missing/
duplicate targets and external/internal nesting. New `scripts/test_epub_references.py`
and CTest registration cover actual Scripter exports with/without appearance CSS,
forward/backward/same-chapter links, OPF spine order, native list targets, linked
stories, SLA reopen, current edited target labels, no-overwrite, source snapshots
and page/missing/recursive-reference rejection. The first native failure was a
fixture ZIP-order assumption, corrected to follow the actual OPF spine; the
exported links were already correct. Details/limits are in `doc/phase7-epub.md`.

Final builds passed; no-op review build reports no work. Core tests initially
passed 2/2, final focused EPUB tests **13/13** (28.46 seconds), full Mac CTest
**72/72** (163.42 seconds), native reference fixture 2.24 seconds and workspace/UI
46.23 seconds. Final portable C++17 suite **22/22** passed locally on Mac
(0.89 seconds), not on native Windows/Linux. The full-run sample
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_references/internal-references-epub-references-s9gawy18.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages. Current rules
report 3.4; exporter target remains 3.3.

Apple Books imported one synthetic Internal Paragraph References book and
visibly rendered both chapters, Telugu labels, strong forward-reference styling
and a backward label. Keyboard page turns worked; link activation did not get
verified because coordinate control returned `AXError.noValue` and Tab exposed
no focused link. No reader settings or existing library entries were changed.
Screen-reader operation, broader readers, native Windows/Linux and remaining
content gaps stay open. No general EPUB/accessibility/phase-completion claim.

Suggested later commits (not staged or made):

1. `EPUB: preserve named anchors and paragraph references across chapters` —
   neutral/writer/native code and core/portable tests.
2. `EPUB: exercise native references, persistence and rejection paths` — native
   Scripter fixture, CTest registration and verification/progress notes.

Logs: `/private/tmp/apscribe-epub-internal-{build,rebuild,final-build,review-build,core-tests,portable-build,portable-rebuild,portable-tests,portable-final,focused,native-retry,focused-final,full-tests,epubcheck,epubcheck-final}.log`.
Version/whitespace checks pass, HEAD `96a2a32`, app 2.0.1. Existing warnings remain;
no staging, commit, push, CI dispatch or release operation occurred.

## Phase 7 slice 59 — native footnotes and endnotes (27 October 2026, local only)

Changed `epubexport.h/.cpp` for bounded note bodies, validated call/body graphs,
chapter footnotes, final endnotes, backlinks, manifest/spine/navigation and ZIP
packaging. Changed `epubreadingorder.h/.cpp` for complete note-call runs across
ranked stories, and `epubdocument.cpp` for read-only extraction of live native
note-frame spans rather than stale serialized caches. Numbering, prefixes and
suffixes, supported rich paragraphs, direction, script positions and optional
appearance CSS are retained. Unsupported bodies and broken relationships block
export with diagnostics. No SLA schema, native note editing, PDF or app-version
change; existing dirty work and GPL notices are preserved.

Core/portable tests cover call/body validation, overlap and nested links, styled
output, bidirectional href targets and packaging. Native `epubNativeNotes` in
`testWorkspaceVerification.cpp/.h` verifies stale caches, unchanged source data,
multiple footnotes sharing a frame, controls/exclusions, native save preparation
and SLA reopen. New CTest fixture `epub_native_notes` generates a synthetic SLA;
`scripts/test_epub_notes.py` and `epub_notes` exercise both public export APIs,
appearance CSS, three calls/backlinks, separate spans and no-overwrite. CTest
registration is in `scribus/tests/CMakeLists.txt`. Progress/limits are recorded
in `doc/phase7-epub.md`.

Testing caught and fixed a missing `notes.xhtml` ZIP entry. Apple Books exposed
an empty visible Footnotes heading when hiding footnote asides for popups; the
generated heading is now hidden while retaining the section label relationship,
with a regression assertion. Corrected rendering was checked. Calls and final
endnote text, including Telugu, rendered; popup/backlink activation remains
unverified because link accessibility IDs were transient. Two synthetic library
entries were added; no existing entries, settings or user documents changed.
Screen-reader operation, other readers and native Windows/Linux remain pending.

Mac app/plugins builds passed. Final full CTest: **74/74**, 167.19 seconds
(workspace/UI 46.52 seconds); final reader-fix subset **4/4**, 6.13 seconds.
Portable C++17: **22/22**, 0.84 seconds, locally on Mac only. The full-run sample
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-97y53628.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages. It reports
3.4 rules; exporter target remains 3.3. Package validation is not reader or
accessibility certification. Existing deployment-target, offscreen and sandbox
font/charpalette warnings remain.

Suggested later commits (not staged or made; review shared-file hunks first):

1. `EPUB: model and validate native note calls and bodies` — neutral model,
   reading order and corresponding core/portable tests.
2. `EPUB: package chapter footnotes and final endnotes with backlinks` — writer,
   vocabulary, CSS, navigation and ZIP regression tests.
3. `EPUB: extract live native notes without mutating caches` — native adapter
   and native persistence/workspace tests.
4. `EPUB: verify native notes through public export APIs` — Python fixture,
   CTest registration and verification/progress documentation.

Logs: `/private/tmp/apscribe-epub-notes-{build,rebuild,native-build,multiple-build,multiple-tests,focused-final,portable-final,reader-fix-build,reader-fix-tests,full-final,epubcheck-full-final}.log`.
HEAD stays `96a2a32`, app 2.0.1. No staging, commit, push, CI dispatch or release.

## Phase 7 slice 60 — nested bullets in notes (27 October 2026, local only)

`epubexport.h` introduces note-specific rich paragraphs with bounded bullet depth,
independent of table-cell semantics. `epubexport.cpp` validates appearance opt-in
for custom bullet distances and writes real, independently scoped nested lists
inside both note types. CSS keeps standard round markers at every depth and
outside block paragraphs. `epubdocument.cpp` accepts standard U+2022 bullets,
strips only one leading generated marker and rejects numbered/custom lists,
misplaced markers and malformed hierarchies. Ordinary text closes the list.
Maximum depth is eight; no parent items are synthesized. Note counts/body bounds
and existing rich-text validation remain in force.

`epubexporttests.cpp` checks structural hierarchy, both note kinds, mixed text,
eight levels, escaping, scripts, forced breaks, appearance distances and invalid
inputs. `epubreadingordertests.cpp` checks note metadata propagation and skipped
parent rejection. `testWorkspaceVerification.cpp` extends the native fixture
with LTR/RTL lists, generated markers, text between lists, multiple notes sharing
a frame, rejection/restoration, no-selection synchronization and save/reopen.
`scripts/test_epub_notes.py` checks both public APIs against that saved document,
keeping note-local lists separate from the endnotes collection and other notes.
No new CTest entry or schema/version change is required.

Failures found and addressed:

- Rich endnotes were pretty-printed, inserting whitespace into mixed XHTML.
  Automatic formatting is now disabled, as for chapter text.
- Fixture `applyStyle` merged a temporary indent instead of restoring inherited
  values; fixture restoration now uses `setStyle`. This was a test-state issue.
- A native save-preparation crash occurred in `StoryText::saxx()` through
  `PageItem_NoteFrame::updateNotesText()`. LLDB confirmed a null selected-frame
  dereference. `text/storytext.cpp` now guards selection-dependent filters and
  advances the text cursor past omitted generated markers, preventing their
  placeholders leaking into serialized text. The selected-frame behavior is
  retained; export still does not synchronize caches or mutate selection.
- A CSS assertion initially expected shorthand `12pt`; it now checks the
  existing writer's exact `12.000000pt` representation.

The focused regression run passed **5/5** (5.41 seconds, including installation),
then the complete pre-final-CSS Mac suite passed **74/74** (161.91 seconds).
The final portable C++17 suite passed **22/22** locally on Mac (0.77 seconds),
not natively on Windows/Linux. Existing deployment-target, sandbox font/cache,
charpalette and offscreen warnings remain; none were suppressed as a workaround.

Final app/plugins and no-op review builds passed. After the last CSS adjustment,
the complete Mac suite again passed **74/74** (159.98 seconds): native notes 1.77
seconds, public note export APIs 1.79 seconds, workspace/UI 46.69 seconds. The
final full-run proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-rk1eop9j.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages. Validator
rules report 3.4; exporter target stays 3.3. Version and CRLF-aware whitespace
checks pass. Validation is not reader interaction or accessibility certification.

Apple Books imported one additional synthetic Footnotes and Endnotes entry.
The final sample visibly rendered nested RTL endnote bullets, sibling items,
ordinary text between lists, a new list, Telugu body text and forced breaks.
Existing entries and reader settings were not changed. Backlink activation did
not demonstrate navigation; footnote popup interaction, screen-reader behavior,
other readers and native Windows/Linux checks remain pending. Numbered/custom
note lists and other richer note objects are not completed by this slice.

Suggested later commits (not staged or made; review shared-file hunks):

1. `Text: serialize generated markers safely without a canvas selection` —
   `text/storytext.cpp` and the native synchronization regression.
2. `EPUB: preserve nested standard bullets in footnotes and endnotes` — note
   model, adapter, writer, core/portable tests and public API fixture.
3. `Docs: record note list scope and verification limits` — progress and CI notes.

Logs: `/private/tmp/apscribe-epub-note-bullets-{build,tests-build,focused,core,core-final,native,debug-backtrace,serialization-build,focused-final,full,css-build,full-final,portable-final,epubcheck-final}.log`.
All changes stay local, version 2.0.1, HEAD `96a2a32`; GPL notices and unrelated
dirty work remain. No staging, commits, push, CI dispatch or publication.

## Phase 7 slice 61 — native numbered note lists (27 October 2026, local only)

`epubexport.h` extends note-local list metadata to ordered items with complete
native labels, renaming the former bullet-only depth. `epubexport.cpp` emits
mixed nested ordered/bullet lists, with real-text native labels and suppressed
browser counters. Latin/digit number labels have explicit LTR isolation inside
RTL paragraphs. Label expansion counts against the existing note/publication
text budgets. The writer never computes replacement counters. `epubdocument.cpp`
accepts the existing local decimal/Roman/Latin-alphabetic style subset only when
a nonblank valid live generated marker exists, and adds the `note-numbering`
warning. Custom punctuation, non-local/restart policies and missing markers
remain fail-closed. Notes starting with a numbered paragraph but no separate
native list mark remain unsupported; the note-call number is not a fallback.

`pageitem_noteframe.cpp` restores native local number marks once after a complete
note-frame rebuild. This fixes labels disappearing across native SLA cache
reconstruction; an explicit Update Document alone had not fixed the regression.
`scribusdoc.cpp` bounds corrupt local depths before indexing/allocating native
counter arrays (negative or over 1000 skipped). The native regeneration uses the
existing engine; EPUB extraction stays read-only. No new SLA schema, PDF path,
version change or platform-specific API is introduced.

`epubexporttests.cpp` checks both note types, mixed nesting/switches, compound
labels, escaped labels, invalid metadata, expanded-size bounds, scripts/hard
breaks and bidi isolation. `epubreadingordertests.cpp` checks label preservation
and missing-label rejection. The native workspace fixture now checks all five
formats, starts/restarts, compound labels, mixed branches, RTL, shared frames,
unchanged text/cache/labels after export, native rebuild/persistence and invalid
depth/custom/non-local/missing/empty-marker paths. `scripts/test_epub_notes.py`
exercises both public APIs on reopened notes without an extra Update Document,
checks all eight labels in each note and verifies the new warning. A fixture
assertion was corrected to read full paragraph text across appearance spans.

Focused tests passed **5/5** (5.90 seconds, including app installation); the
pre-isolation full Mac suite passed **74/74** (158.64 seconds, workspace/UI 46.89
seconds). Portable C++17 tests passed **22/22** locally on Mac (1.23 seconds),
not natively on Windows/Linux. The pre-isolation proof passed EPUBCheck 5.4.0
with zero fatal/error/warning/info messages. Reader QA caught RTL punctuation
reordering, addressed by the isolation change and explicit regression checks.

Suggested later commits (not staged or made; review overlapping hunks):

1. `Notes: restore generated local numbers after frame rebuilds` — native frame
   maintenance, corrupt-depth guard and native persistence regression.
2. `EPUB: preserve native ordered note labels and mixed nesting` — model,
   extraction, warning, writer, bidi CSS and core/portable/public API tests.
3. `Docs: record numbered-note scope and verification evidence` — progress/CI notes.

Reader QA added three synthetic Footnotes and Endnotes library entries; none of
the existing entries/settings/user documents were changed or deleted. Apple
Books visibly rendered decimal/compound/Roman/alphabetic labels, mixed branches,
RTL, resets, Telugu and hard breaks. The intermediate RTL check exposed reversed
punctuation and glued label/body spacing. Final output uses `bdi dir="ltr"` with
the separator outside that element. Keyboard page turning worked; popup/backlink
activation, screen-reader operation, other readers and native Windows/Linux
remain unverified. No general phase-completion or accessibility claim.

An intermediate `unicode-bidi` CSS rule failed EPUBCheck (`CSS-001`, forbidden
property). It was removed in favor of HTML `bdi`, with regression assertions
against the forbidden rule. The final focused run passed **5/5** (5.60 seconds).
Its sample
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-37rvq7el.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (3.4 rules;
exporter target remains 3.3). No-op review build, version consistency and
CRLF-aware whitespace checks pass. The absence of package errors is not reader
interaction or accessibility certification.

Final post-fix evidence for slice 61: the complete Mac CTest run passed **74/74**
(158.68 seconds), native notes 1.76 seconds, public note APIs 1.70 seconds and
workspace/UI 46.25 seconds. All **22/22** portable C++17 tests passed locally on
Mac (1.23 seconds), not native Windows/Linux. The full-run proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-h3dz15kp.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages. Final logs:
`/private/tmp/apscribe-epub-note-numbers-{bdi-tests,release-check,bdi-epubcheck,full-proof-epubcheck,review-build}.log`.

Logs: `/private/tmp/apscribe-epub-note-numbers-{build,tests-build,warning-build,focused,refresh-tests,native-fixed,depth-build,focused-final,portable-final,full,bidi-build,full-final,epubcheck}.log`.
Existing deployment-target, sandbox font/cache/charpalette and offscreen warnings
remain. All work stays local, 2.0.1, HEAD `96a2a32`; GPL notices and unrelated dirty
work are preserved. No staging, commits, push, workflow dispatch or publication.

## Phase 7 slice 62 — numbered first paragraphs in notes (27 October 2026, local only)

`scribusdoc.cpp` preserves a paragraph-leading native note marker and maintains
the generated local number mark immediately after it. Numbering resets at each
such note start, including multiple notes in one frame. `pageitem_textframe.cpp`
recognizes that second position during native layout, avoiding insertion before
the note label and permitting plain/bullet/number toggles without changing the
note's marker identity. Regular text-frame starts keep their existing path.
No EPUB writer/model/schema, PDF exporter or version changes are needed.

`testWorkspaceVerification.cpp` extends the native note fixture with leading
`5.` items in both note kinds and a separate shared-frame note containing
`5.`, `5.2.`, `6.`. The preceding note ends with numbering so independent restart
is tested, not merely inferred from a blank/non-list predecessor. Actual native
text-frame layout checks prefix identity, generated labels, consumed text,
plain/bullet/number transitions and repeated-layout idempotence. Missing and
duplicate leading markers reject export, which remains read-only. Native
save/reopen and source text/cache/label snapshots remain covered. The Python
public-API fixture checks each note's independent list hierarchy and labels,
including the separate leading list and placement/numbering warnings.

The initial toggle assertion failed because the overlapping synthetic note
frames' default wrap left the lower frame no layout region. The fixture now
disables wrap only on those test-owned frames, updates the clip after resizing
and asserts that layout consumed text. Production wrap behavior was not altered.
This is native layout/style-regression coverage, not a mouse-driven/undo audit.

The final focused run passed **5/5** (5.32 seconds, including installation).
Portable C++17 tests passed **22/22** locally on Mac (0.98 seconds), not on native
Windows/Linux. The focused proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-5ubarm0l.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (3.4 rules;
exporter target remains 3.3). No new reader library entries/settings were changed
in this slice. Reader interaction, screen-reader operation and native Windows/
Linux checks remain pending; previous reader rendering is not fresh interaction
verification for this change. Custom/non-local numbering remains unsupported.

Suggested later commits (not staged or made; inspect overlapping hunks):

1. `Notes: preserve note prefixes when numbering the first body paragraph` —
   native counter/layout changes and native toggle/persistence regressions.
2. `EPUB: verify leading numbered note bodies through both export APIs` —
   Python fixture updates and progress/verification documentation.

Logs: `/private/tmp/apscribe-epub-note-leading-{build,tests-build,focused,clip-build,clip-tests,wrap-build,layout-tests,final-build,focused-final,portable,full,epubcheck}.log`.
Existing GPL notices and unrelated dirty work are preserved. Work stays local,
2.0.1, HEAD `96a2a32`; no staging, commit, push, CI dispatch or publication.

Final slice-62 regression evidence: app/plugins and no-op review builds passed.
All **74/74** Mac CTest tests passed (152.57 seconds): native notes 1.68 seconds,
public note APIs 1.79 seconds, workspace/UI verification 45.16 seconds. Version
consistency and CRLF-aware whitespace checks pass. Existing deployment-target,
offscreen and sandbox font/cache/charpalette warnings remain. The portable suite
is a local-on-Mac regression run, not native Windows/Linux coverage of the new
counter/layout code.

The final full-run proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-brx1ro_w.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages; log:
`/private/tmp/apscribe-epub-note-leading-full-epubcheck.log`.

## Phase 7 slice 63 — safe frame-wide note links (27 October 2026, local only)

`epubexport.h` adds an explicit URI to note paragraphs and validates it using
the existing safe-link policy. Repeated hrefs count toward per-note/aggregate
expansion bounds. `epubexport.cpp` wraps only rich body text, not native number
labels or return/backlinks. `epubdocument.cpp` maps a native note-frame URI to
each nonblank paragraph in every note sharing that frame and reports the
`note-external-link` warning. This is frame-wide metadata, not selected-text
hyperlink authoring. Empty annotated frames and unsupported forms/scripts/files/
extra actions reject export; no target is contacted. Existing SLA and Scripter
URI-annotation facilities are reused without changing their implementation.

`epubexporttests.cpp` covers rich RTL/list content, hard breaks, safe HTTP(S) and
simple mailto, XML escaping, no nested anchors, unlinked blank paragraphs and
bounded repeated links. `epubreadingordertests.cpp` preserves the URI through
mixed extraction and rejects unsafe targets. `testWorkspaceVerification.cpp`
checks frame-wide scope across shared notes, source nonmutation, unsupported
annotation kinds/actions, annotated-empty-frame rejection and native persistence.
`test_epub_notes.py` checks both export APIs and preflight warnings after native
save/reopen, and uses the real Scripter URI setter to prove unsafe-link rejection
without archive creation before restoring the safe target. Text snapshots remain
unchanged. Existing source caches, list labels and styled note bodies stay covered.

App/plugins builds passed. Focused CTest passed **5/5** (5.80 seconds including
installation); the complete Mac suite passed **74/74** (160.18 seconds), with
native notes 1.85 seconds, public note APIs 1.83 seconds and workspace/UI 45.55
seconds. Portable C++17 passed **22/22** locally on Mac (1.48 seconds); native
Windows/Linux verification is still pending. The focused proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-bzmit15s.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (3.4 rules;
exporter target remains 3.3). No reader-library entries or settings were changed
and no fresh reader rendering/activation check was performed. Reader interaction
and accessibility are not certified by these tests. Selected-text note links,
richer note content and general Phase 7 completion remain pending.

Suggested later commits (not staged or made; inspect overlapping dirty hunks):

1. `EPUB: preserve safe URI annotations on native note bodies` — model, writer,
   extraction and writer/portable regression coverage.
2. `EPUB: verify note links, persistence and unsafe-action rejection` — native
   and public-API fixtures plus progress/verification documentation.

Logs: `/private/tmp/apscribe-epub-note-links-{build,tests-build,final-build,focused,focused-final,portable-build,portable,full,epubcheck}.log`.
Existing deployment-target, offscreen and sandbox font/cache/charpalette warnings
remain. GPL notices and unrelated dirty work are preserved. Version remains
2.0.1, HEAD `96a2a32`; no staging, commit, push, CI dispatch or publication.

Final slice-63 proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-m_h8comd.epub`
also passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages. No-op
review build, version consistency and CRLF-aware whitespace checks passed. Logs:
`/private/tmp/apscribe-epub-note-links-{full-epubcheck,review-build}.log`.

## Phase 7 slice 64 — custom Unicode note bullets (27 October 2026, local only)

`epubexport.h` adds an optional single-symbol `NoteParagraph::bulletLabel` and a
Unicode-scalar/category validator. Labels count toward existing size budgets
and cannot coexist with numbered-list labels or plain paragraphs. Supported
punctuation/symbols include supplementary-plane scalars. Multi-character markers,
emoji sequences, letters/digits, whitespace, controls/formatting, combining
marks, private-use/unassigned glyphs, replacement/object tokens and the blank
Braille cell reject export. `epubexport.cpp` emits explicit isolated text labels
outside body links and suppresses reader discs only on custom-symbol `li`s.
Semantic `ul` lists, standard-disc siblings, nested numbering, RTL and rich
body markup retain their existing paths.

`epubdocument.cpp` accepts these note bullet styles only when a current generated
native marker matches the authored symbol. Extraction does not refresh layout
or guess a missing marker. The `note-bullet-symbol` preflight warning explains
font substitution and omitted print positioning. Existing annotation rules,
note graphs and read-only guarantees remain unchanged. Main-story/table bullet
support, native editing, SLA, Scripter APIs, PDF and version code are not changed.

`epubexporttests.cpp` checks footnote/endnote symbols, nesting/standard siblings,
linked bodies, hard breaks/strong/subscript, RTL isolation, CSS and bad metadata.
`epubreadingordertests.cpp` preserves the label and rejects malformed values.
`testWorkspaceVerification.cpp` exercises square/supplementary symbols in both
note types, actual layout of leading custom bullets after the native note prefix,
stale/missing marker rejection, read-only snapshots and save/reopen.
`test_epub_notes.py` checks both public export APIs, semantic lists, isolated
labels outside URI links, warnings and native-persistence output.

Suggested later commits (not staged or made; inspect overlapping dirty hunks):

1. `EPUB: preserve single-symbol Unicode bullets in native notes` — model,
   validation, native extraction, XHTML/CSS and writer/portable tests.
2. `EPUB: verify custom note bullets through layout, persistence and public APIs`
   — native/public fixtures and verification/progress documentation.

All changes stay local. Reader font/glyph fidelity, marker announcements,
interaction and screen-reader behavior require separate verification. No new
reader-library entry was imported or settings changed in this slice. Native
Windows/Linux runtime remains unverified; a portable run on Mac is not a
substitute. GPL notices and unrelated dirty work are preserved. No staging,
commit, push, CI dispatch, release or version change; local 2.0.1, HEAD `96a2a32`.

Builds: app/plugins, final-guard rebuild and no-op review build passed. Final
focused CTest passed **5/5** (6.02 seconds, including installation); final
portable C++17 passed **22/22** locally on Mac (1.11 seconds). Initial focused
and portable runs also passed before the final review added explicit rejection
of the object/replacement characters and blank Braille cell, all now covered
by regression cases. Final focused proof:
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-1dxg_hua.epub`.
Logs: `/private/tmp/apscribe-epub-note-symbols-{build,tests-build,final-build,review-build,focused,focused-final,portable-build,portable,final-portable-build,final-portable,full,full-final,epubcheck,final-epubcheck}.log`.
Existing deployment-target, offscreen and sandbox font/cache/charpalette warnings
remain; they were not suppressed or repaired by this note-only change.

Final slice-64 full CTest passed **74/74** on Mac (161.44 seconds), including
native notes 1.92 seconds, public note APIs 1.86 seconds and workspace/UI 46.03
seconds. Both the final focused proof above and full-run proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-_glm4l2n.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (3.4 rules;
exporter target stays 3.3). Version consistency and CRLF-aware whitespace checks
passed; nothing is staged and HEAD remains `96a2a32`. Additional validator log:
`/private/tmp/apscribe-epub-note-symbols-full-epubcheck.log`.

## Phase 7 slices 65–66 — variable snapshots and publication metadata (28 October 2026, local only)

`epubdocument.cpp` resolves permitted variable-text marks in stories, native notes
and anchored table cells. Registered user variables and built-in document title/
author use live document values; legacy marks without an ID use authored mark
text. Unknown/detached IDs, other variable types, print-page fields and running
headers reject export. Expansion inherits character semantics/script position
and optional CSS, retains U+2028 hard breaks and handles empty values without
empty runs. Controls/paragraph breaks/object tokens/invalid Unicode reject.
Bounds are 4096 UTF-16 units/value, 10,000 occurrences (including empty values)
and 1,000,000 expanded units across the publication. Existing note limits remain.
`variable-text-snapshot` warns that EPUB values are static; extraction does not
refresh layout, native marks or cached strings.

`text/storytext.cpp` fixes a related native SAX persistence bug: a mark's own
character-style change must be emitted before the mark token. Ordinary text,
other special-character handling and generated-marker omission remain unchanged.
The original public test also selected the return-link paragraph instead of the
body; its selector was corrected. A later metadata test assumed `getInfo()` on
an unnamed document returned a tuple; it instead returns an empty value. The
synthetic text-only source is now saved before that assertion, without changing
the unrelated Scripter API. Failed/intermediate runs remain in the logs below.

`epubexport.h/.cpp` add bounded optional `PublicationDetails`, distinguishing
unset/inherited details from explicitly cleared fields. The neutral writer emits
plain-text `dc:publisher`, `dc:description`, `dc:rights` and `dc:subject`; blank
values are omitted, XML is escaped, invalid values never produce an archive.
`epubdocument.h/.cpp` supply Document Information defaults (comments become
description) and the independent `publication-details` preflight error.
Subject is not split into keywords and rights do not verify a license or DRM.
Reference: [EPUB 3.3 optional metadata](https://www.w3.org/TR/epub-33/#sec-opf-dcmes-optional).

`scribus.cpp` adds a compact **Publication details…** child editor with plain-text
controls, length/content validation and export-only state. Cancel discards edits;
OK never changes native Document Information. `cmdepub.cpp/.h` append an optional
`publicationDetails` string dict to both export APIs and mixed preflight. Missing
keys inherit and empty strings clear fields; unknown keys/type errors/invalid
values reject before writing. Existing positional arguments remain compatible.
Independent preflight errors now prevent a misleading ready status in the mixed
Scripter query even when content extraction succeeded.

Tests: `epubexporttests.cpp` adds metadata round trips/bounds/omission/no-output
coverage; `testWorkspaceVerification.cpp/.h` add real story/note/table variable
fixtures, stale-cache/source snapshots, format-preserving save/reopen, expansion
limits and metadata inheritance/clearing/error checks, plus nested modal UI
default/Cancel/OK/invalid-input/source-preservation checks. New
`scripts/test_epub_variables.py` exercises both public APIs, variable updates and
empty values, named character mapping, URI links, malformed values, no overwrite,
SLA round trips, inherited/partial/cleared metadata, strict input validation and
no-archive rejection. `tests/CMakeLists.txt` registers native-variable, public-API
and publication-dialog tests using isolated preferences and synthetic sources.

Suggested later commits (not staged or made; review overlapping dirty hunks):

1. `EPUB: snapshot supported variable text in stories, notes and tables` —
   bounded read-only resolution, warnings and native/public fixtures.
2. `Text: preserve character style spans on serialized marks` — targeted SAX
   fix and the styled-note persistence regression.
3. `EPUB: add publication details, export-only editor and API overrides` —
   model/writer/native metadata, UI, Scripter, tests and documentation.

Everything remains local at 2.0.1, HEAD `96a2a32`; no staging, commits, push,
CI dispatch or release. Existing GPL notices and unrelated dirty work are
preserved. Covers, advanced metadata/refinements, other rich content, reader
interaction/accessibility and native Windows/Linux verification remain open.

The final `publication-metadata` warning discloses included optional fields and
the default use of document comments; authors can review/clear fields before
sharing. Public tests verify that the warning appears for inherited/partial
metadata but not an explicitly cleared set. This is a disclosure, not a claim
that descriptive rights establish permissions. Books reader-QA was subsequently
approved and performed as recorded below; no external URI/mail target was
activated and no reader settings changed.

Builds, no-op review build, version consistency and CRLF-aware whitespace checks
passed. Combined focused CTest passed **11/11** (26.44 seconds, installation
included); portable C++17 passed **22/22** locally on Mac (1.54 seconds), not on
native Windows/Linux. Before the final inclusion warning, a complete Mac suite
passed **77/77** (171.78 seconds), native variables 2.73 seconds, public variables/
metadata 2.09 seconds and workspace/UI 47.36 seconds. The final warning is being
covered by the final results below.

Focused proof paths:

- `/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_variables/variables-epub-variables-bj_lr2fl.epub`
- `/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_variables/plain-epub-plain-variables-2qom_rh6.epub`

Both passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (3.4 rules,
exporter target stays 3.3). Logs:
`/private/tmp/apscribe-epub-variables-{build,baseline-tests,tests-build,final-build,focused,persistence-build,persistence-tests,coverage-build,review-build,portable-build,portable}.log`
and `/private/tmp/apscribe-epub-publication-{build,tests-build,final-build,api-build,focused,focused-final,portable-build,portable,noop-build,full,epubcheck,plain-epubcheck,warning-build,warning-tests}.log`.
Existing deployment-target, offscreen and sandbox font/cache/charpalette warnings
remain. All work stays local, GPL notices preserved, 2.0.1, HEAD `96a2a32`.

Final verification after the metadata-inclusion warning: focused **6/6** passed
(8.40 seconds); complete Mac CTest **77/77** passed (171.47 seconds), publication
dialog 1.72 seconds, native variable/persistence 2.65 seconds, public API 2.03
seconds and workspace/UI 47.74 seconds. Both full-run proofs passed EPUBCheck
5.4.0 with zero fatal/error/warning/info messages (3.4 rules; exporter target 3.3):

- `/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_variables/variables-epub-variables-di7_krlp.epub`
- `/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_variables/plain-epub-plain-variables-azxmys0c.epub`

Final no-op build, version consistency and CRLF-aware whitespace checks passed;
nothing staged, HEAD unchanged. Additional logs:
`/private/tmp/apscribe-epub-publication-{full-final,full-epubcheck,full-plain-epubcheck,final-noop-build}.log`.
Portable results remain local-on-Mac coverage, not native Windows/Linux.
The bounded reader follow-up below does not complete catalogue/accessibility
verification or remaining Phase 7 work; no publication/CI was performed.

### Approved Apple Books follow-up — 28 October 2026

Imported the two final variable proofs above plus
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-_glm4l2n.epub`
after approval of possible iCloud sync. Three new synthetic entries appeared;
the two same-title/same-identifier variable proofs remained separate entries.
Existing books were not edited/removed, settings unchanged and no external
HTTP/mailto link was activated.

Both variable books opened and exposed their expected current variable text,
Telugu, forced breaks and escaped characters through accessibility; the mixed
proof also exposed the table text and `1)` note call. Its flattened tree repeated
some content, but direct XHTML inspection confirmed single authored runs.
The captured variable pages remained blank after a bounded reopen, so visual
styling/table/note rendering is **not verified**. Title/Unknown Author matched
the test input; the other optional catalogue fields were not inspected.

The custom-note proof visibly rendered square/supplementary-symbol bullets,
standard discs, nested decimal, Roman and alphabetic labels and the hard break.
These RTL paragraphs placed labels on the right, with compound labels internally
LTR. The exposed internal endnote backlink `[7] ↩` successfully returned from
Endnotes to page 1/main text (`chapter.xhtml#epub-noteref-2`). External body links
were left untouched. Footnote-call interaction remains **unverified**: coordinate
input returned `AXError.noValue`, and bounded text/keyboard attempts did not
demonstrate a popup. Screen-reader operation, wider readers, native Windows/Linux
and general shaping/layout fidelity remain open.

Only documentation changed in this follow-up; no fresh build or suite pass is
claimed. Prior **77/77 Mac**, **22/22 portable-on-Mac** and clean EPUBCheck results
remain the baseline. Full details are in `doc/phase7-epub.md`. No staging, commit,
push, CI, release or version change; HEAD `96a2a32`, version 2.0.1.

## Phase 7 slice 67 — Unicode story bullets (28 October 2026, local only)

Main stories now share notes' single-Unicode-punctuation/symbol bullet policy.
The neutral frame carries per-paragraph `bulletSymbols`, the block carries an
optional `bulletLabel`, and both model/writer validate them. Standard discs keep
reader-generated markers. Custom glyph text is escaped in a separate LTR `bdi`
outside body links/runs, suppressing only that item's disc. Alignment, nested
mixed lists, RTL and optional list CSS coexist. Main unordered lists explicitly
retain `role="list"`. Private-use/invisible/multi-character/variation-sequence
bullets remain rejected; reader fonts need not match native marker appearance.
Mixed preflight/UI disclose `bullet-symbol`; text Scripter preflight reports
`bulletSymbols`. Existing export API arguments remain unchanged.

Native SLA regression testing found that `updateBulletsNum()` did not recreate
a bullet after leading zero-width anchors on reload. Its narrow bullet-prefix
fix leaves numbering/note-prefix rules unchanged. Tests check two leading
anchors, repeated layout without duplicates, current/missing/stale/misplaced
markers, invalid symbols, source nonmutation and save/reopen. Public tests cover
both exporters and appearance spans; reader artifacts have distinct identities
per API/run. Initial test-validator references and a direct-text assertion that
ignored appearance spans were corrected after their build/test failures.

Verification:

- Native builds passed; focused final CTest **10/10**, 19.89 seconds.
- Complete Mac CTest **79/79**, 174.95 seconds; native bullets 1.78 seconds,
  public bullets 1.84 seconds, workspace/UI 46.66 seconds.
- Portable C++17 **22/22**, 1.31 seconds, run locally on Mac, not Windows/Linux.
- Focused text/mixed proofs passed EPUBCheck 5.4.0 with zero fatals/errors/
  warnings/infos (3.4 validator rules, exporter target 3.3):
  `output-epub_bullets/{text,mixed}-epub-story-bullets-9nw07hnp.epub` under the
  native build's `scribus/tests` directory.

The prior variable proofs' unchanged XHTML visibly rendered in the in-app
browser, including super/subscript, forced breaks and table/note content.
Its internal footnote/return fragment links navigated correctly there. Books
captures remained blank after window resizing, so no Books visual/popup pass
or exporter fix is inferred. This follow-up used a loopback-only temporary
server, not uploaded user content or third-party scripts.

One newly generated mixed story-bullet proof was imported under the existing
Books/iCloud approval. It exposed some expected text/symbols but had a blank
captured reading surface; its flattened tree did not independently expose the
RTL-star paragraph. Browser rendering of the identical XHTML showed the square
parent, supplementary diamond child, standard disc, RTL-star/Arabic paragraph
and following prose. Books visual fidelity, VoiceOver announcements, general
bidi shaping, other readers and native Windows/Linux remain unverified. No
existing book was edited/removed, no appearance preference changed, and no
external link target was activated.

Implementation/test file map and suggested granular later commits are in
`doc/phase7-epub.md`. Build/test logs use
`/private/tmp/apscribe-epub-story-bullets-{core-build,core-rebuild,core-tests,native-build,final-build,anchor-build,persistence,review-build,final-native-build,focused-final,portable-build,portable,full,epubcheck,text-epubcheck,final-review-build}.log`.
Existing deployment-target, offscreen and sandbox font/cache/charpalette warnings
remain. Unrelated dirty work and GPL notices preserved; nothing staged,
committed, pushed, dispatched to CI or released. Version 2.0.1, HEAD `96a2a32`.

Final review: both full-run `5w4yjfun` EPUBs also passed EPUBCheck with zero
messages. Reinstalled-app/unit smoke **5/5** passed (5.78 seconds), final build
was a no-op, scoped diff whitespace checks passed and staging stayed empty.
The diagnostic browser tab was closed and its loopback server stopped. Logs:
`/private/tmp/apscribe-epub-story-bullets-{full-epubcheck,full-text-epubcheck,final-review-build,final-smoke,noop-build}.log`.

### EPUB slice 68 — categorized workflow and InDesign reference study

`epub_workflow_dialog` now exercises the installed app's categorized General,
Text & Styles, Metadata and Preflight dialog. It checks field retention while
switching pages, blocked/ready export status, nested reading-order cancellation,
explicit saved rank assignment surviving export cancellation, successful output
and unchanged source text/document metadata. `prefs-epub_workflow_dialog` is
created during configuration; its initial absence was caught and corrected.

Focused final tests passed **4/4**, 11.89 seconds, including install,
`epubreadingorderdialogtests`, `epub_publication_dialog` and the new workflow
test. Portable C++17 tests passed **22/22** locally on Mac, 0.24 seconds (not a
native Windows/Linux result). Native builds passed. Logs:
`/private/tmp/apscribe-epub-workflow-{core-build,tests-build,final-build,focused-final,full}.log`.

The user-authorized InDesign 2026/real-book study and official references are
recorded in `doc/phase7-epub.md`. After the user relinked assets, the second EPUB
passed EPUBCheck with zero errors/warnings and two font-obfuscation infos. Books
visibly rendered Telugu/English text, but large cover objects fragmented across
reading pages. This does not certify the full book or shaping/accessibility.
No user INDD save was performed; export settings left it dirty in memory.
Only the approved relinked proof was added to Books (possible sync authorized).
Private content stayed out of this repository/GitHub.

This slice changes workflow organization, not exporter format scope. Existing
preflight blocks, no-overwrite and final validation are retained; fixed layout
and persistent style mappings are not newly implemented. Unrelated dirty work
and GPL notices remain intact. Local only, no staging/commit/push/CI/release;
version 2.0.1, HEAD `96a2a32`.

Slice 68 final regression: **80/80** Mac tests passed (180.49 seconds), including
the new workflow test and full workspace suite. Final build was a no-op; scoped
diff whitespace checks passed and staging remained empty. Existing unrelated
CRLF warnings were left intact. Offscreen integration coverage does not claim
manual visual QA of the new dialog or native Windows/Linux execution.

### EPUB slice 69 — saved style mappings, undo and Scripter

New tests `epub_native_style_mappings` and `epub_style_mappings` exercise
inheritable paragraph Body/Heading and character Emphasis/Strong export metadata.
The native fixture covers atomic validation, no-ops, explicit clearing,
undo/redo restoring inherited flags, non-shaping metadata, unchanged native text
and print values, temporary dialog edits versus explicit Save, paragraph and
character rename, current SLA round trips and malformed/legacy attributes.
It also verifies that applying cached Style Manager typography edits preserves
newer export metadata without discarding the pending font/spacing work.

The native fixture writes `output-epub_style_mappings/native-style-mappings.sla`;
the Python test consumes it through the installed app. Public coverage includes
`setEpubStyleMappings`/`getEpubStyleMappings`, invalid types/names/values, partial
patches, None clears, inherited defaults, temporary overrides, both exporters,
heading/strong XHTML, no-overwrite, SLA reopening and no-document errors.
Retained synthetic proofs receive separate identities for each exporter/run.
Existing default-less calls now inherit saved mappings; explicit dictionary
entries override only their named keys, and empty dictionaries do not clear them.

The first focused run caught numeric -1 being accepted by the new public setter.
It now accepts only None for clears; numeric levels remain 0-6. This was corrected
before the final regression. All changes remain local at 2.0.1, HEAD `96a2a32`;
no staging/commit/push/CI/release. Broader EPUB workflow tasks remain open.
Build/test evidence uses `/private/tmp/apscribe-epub-style-mappings-*.log`.

Verification: application/plugins rebuilt successfully. Focused checks passed
**7/7** (9.15 seconds); complete Mac CTest passed **82/82** (186.60 seconds),
including workspace/UI (50.03 seconds). After a final assertion-only extension
for metadata undo versus later cached typography edits, rebuilt and reran the
focused checks **7/7** (8.86 seconds). Production code was unchanged after the
full-suite run. Portable tests passed **22/22** locally on Mac (0.30 seconds).
These are not native Windows/Linux or new manual reader/visual/accessibility
results. Both focused synthetic EPUBs passed EPUBCheck 5.4.0 with zero messages
(3.4 rules; target 3.3). Final proof names use `6oiu0zh8` under
`output-epub_style_mappings`; source/code map is in `doc/phase7-epub.md`.
Scoped whitespace checks passed; staging stayed empty. Existing Homebrew
deployment-target and offscreen/cache warnings are not suppressed.

### EPUB slice 70 — chapter split control and content-file plan

`epub_chapter_dialog` tests the installed app's live split-depth choices (single
file or headings through levels 1–6), unchanged default, cancellation without
source mutation, invalid option preflight and an actual selected-depth export.
`epub_chapter_plan` independently checks both public preflight and export APIs
against all seven depth settings, spine order, chapter filenames/titles/ranges,
navigation targets, no-overwrite, invalid-input/no-output behavior, unsupported
content gating and unchanged source text/saved style mappings. SLA reopening
restores the unchanged default, since the new setting is export-only.

Core `epubexporttests` now covers plans versus actual output, consecutive and
leading headings/content, Unicode titles, empty/no-heading plans, invalid depths,
and internal-reference/footnote/endnote resolution under multiple boundaries.
The shared outline is not a reader-page preview or full content validator.
Endnotes may add their own file; inclusion/group authoring remains pending.

Native builds passed. Focused **9/9** passed (25.85 seconds, fixture/install
included). Portable C++17 **22/22** passed locally on Mac (0.39 seconds), not
Windows/Linux runtime validation. No new reader/visual/accessibility pass is
claimed. Synthetic proofs are in `output-epub_chapter_plan`; detailed API and
source changes are recorded in `doc/phase7-epub.md`. Logs use
`/private/tmp/apscribe-epub-chapter-plan-*.log`. Local only, version 2.0.1,
HEAD `96a2a32`, no staging/commit/push/CI/release.

Four retained focused proofs (`{text,mixed}-depth-{0,3}` with suffix `exa8l_5i`)
passed EPUBCheck 5.4.0 with zero messages (3.4 rules; exporter target 3.3).
Final build was a no-op, scoped whitespace checks passed and staging remained
empty. Existing deployment-target/offscreen/cache warnings remain visible.

Complete Mac regression **84/84** passed (189.51 seconds), including full
workspace/UI 48.50 seconds, native chapter dialog 1.74 seconds and public chapter
plan 2.07 seconds. All four full-run synthetic proofs (suffix `7n0rov9r`) also
passed EPUBCheck with zero messages. Manual visual/reader checks and native
Windows/Linux runtime validation remain open. No GitHub changes were made.

### EPUB slice 71 — explicit described PNG/JPEG covers

`epub_cover_dialog` verifies the new export-only Cover category: opt-in, required
description, media/dimensions/size and thumbnail, disabled/reopened/cancelled
state, unchanged document, actual export and a source disappearing immediately
before final acceptance. In document-test mode ScMessageBox warnings are logged,
so the negative check asserts no output rather than expecting a native modal.
The light offscreen capture is `output-epub_cover/cover-dialog.png`.

`epub_cover` checks both public preflight/export paths with PNG and JPEG, exact
original bytes, cover summaries, spine order, manifest cover property, described
cover XHTML and landmark, strict invalid-option errors/no output, unchanged
source and saved document, default no-cover behavior and an independent body
image using the same file. Core tests additionally exercise corrupt/truncated
data, MIME mismatch, invalid XML/Unicode descriptions, encoded-size bounds and
oversized PNG dimensions rejected before pixel allocation.

Application/plugin builds passed; focused checks **8/8** passed (13.12 seconds)
and complete Mac CTest **86/86** passed (191.90 seconds). Portable C++17 checks
passed **22/22** locally on Mac (0.35 seconds), not native Windows/Linux runtime
validation. All four focused and all four full-run PNG/JPEG synthetic EPUBs
passed EPUBCheck 5.4.0 with zero messages (3.4 rules; exporter target 3.3).
Full-run proofs have suffix `fpk9e6g0` under `output-epub_cover`; build/test logs
use `/private/tmp/apscribe-epub-cover-*.log`. Final application build was a no-op.

Under prior approval, one synthetic mixed PNG proof was imported into Apple
Books: its library thumbnail was recognized; after keyboard navigation the
complete cover rendered on Page 1 with its description in accessibility text,
and live English/Telugu body text rendered on Page 2. The initial reading capture
was blank. This bounded proof is not VoiceOver speech, specialist shaping,
colour, all-reader or all-platform certification. Existing Books entries/settings
were not changed and the added synthetic entry remains. Offscreen dialog review
does not certify native dark/high-DPI layouts.

Original cover bytes/metadata are retained, not normalized or recompressed;
automatic first-page compositing and body-artwork removal are not implemented.
Details/source map are in `doc/phase7-epub.md`. Local only, version 2.0.1,
HEAD `96a2a32`; no staging/commit/push/CI/release. Phase 7 remains incomplete.
Existing deployment-target/offscreen/cache warnings remain visible.

### EPUB slice 72 — imported prose tabs

The user's IDML preflight failures were caused by literal U+0009 in ordinary
body text. The adapter now retains tabs at their original text offsets, and the
writer uses scoped `scribus-tab` spans/`white-space: pre-wrap` instead of losing
whitespace or blocking export. Full preflight warns with `tab-spacing`; both
export APIs disclose that print tab stops, leaders and alignment are not mapped.
Other unsupported controls remain blocked, now with character position/code.
Table-cell, note, variable and reference-label policies are unchanged.

Core `preservesTabsAsWhitespace` plus expanded `epub_content_text` cover styled
Telugu/supplementary text, heading/body tabs, adjacent/leading/trailing tabs,
forced breaks, text-only/mixed exports, appearance on/off, warnings, exact XHTML,
no-overwrite, nonmutation, SLA reopening and continued U+2029 rejection.
Focused checks passed **4/4** (6.62 seconds, including install); portable C++17
checks passed **22/22** on Mac (1.21 seconds), not Windows/Linux runtime checks.

A separate offscreen process exported the actual IDML with paragraph-to-Body
mappings, retained all 19 tabs in its imported `ufe` story, and asserted unchanged
story text/source SHA-256. EPUBCheck 5.4.0 reported zero messages (3.4 rules;
export target 3.3). Proof: `/private/tmp/apscribe-epub-tabs-real-check/konaseema-tabs.epub`.
This is not a reader-visual/shaping certification. The user's already-open
document was not edited/saved; no Books import was performed. An existing
blocked charpalette preferences write was logged by the headless process.
Logs: `/private/tmp/apscribe-epub-tabs-*.log`; source map/limits in
`doc/phase7-epub.md`. Local only at 2.0.1, HEAD `96a2a32`, no staging/commit/push/
CI/release. GPL notices and unrelated work remain intact.

Final Mac regression **86/86** passed (180.65 seconds). Application build was a
no-op, scoped whitespace checks passed and staging remained empty. Existing
Homebrew deployment-target warnings remain visible. Test app:
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; already-running GUI
instances need an explicit save/quit/relaunch and were not closed by this test.

### Live preflight / EPUB slice 73

New installed `live_preflight` CTest runs workspace cases `liveDocumentPreflight`
and `liveEpubPreflight`, which are also in `workspace_verification`. The new live
mode checks after editing pauses (750 ms, adaptive backoff up to five seconds),
defers loading/undo/modal/script/mouse operations, binds only to the current
QPointer-guarded document and preserves native print/export decision reports.
It skips explicit mark updates/notes-notice consumption in automatic checks;
manual native checking retains the old behavior. Diagnostic caches and text
layout can refresh without rewriting authored content.

Coverage includes native missing images, cached previews after external link
removal/restoration, overflow clearing with glyph checking disabled, pause/
manual/resume, burst coalescing, pending close/unbind, output-report protection,
EPUB missing/saved mappings through undo/redo, Unicode/tabs, details/status and
unchanged text/modified/notes flags under automatic checking. The shared EPUB
content checker uses saved document settings, not an output destination or
temporary export metadata/options. It is not EPUBCheck/accessibility validation.
An offscreen capture is written to `output-live_preflight/epub-content.png`.

Native profile checks now refresh layout before overflow/underflow and check
linked-file availability instead of trusting cached pixels alone. They do not
auto-relink images, mutate the authored style mappings or add a filesystem
watcher. GUI-thread scans are debounced, not worker-threaded; large-document
latency, native Windows/Linux runtime and manual native/dark/high-DPI UI checks
remain open. Logs use `/private/tmp/apscribe-live-preflight-*.log`.
Detailed behavior/source map is in `doc/phase7-epub.md`. Local only at 2.0.1,
HEAD `96a2a32`; no staging, commit, push, CI or release. Existing warnings and GPL
notices remain intact.

Application/plugin builds passed. Final focused **4/4** passed (22.33 seconds,
including install), full Mac regression **87/87** passed (214.84 seconds), and
portable checks **22/22** passed locally on Mac (0.88 seconds). The offscreen
light capture was inspected for readable controls and the full selected-issue
description. This does not certify native dark/high-DPI layouts or accessibility.
Final build was a no-op, scoped whitespace checks passed and staging stayed
empty. Test app: `/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`.
The older `/Applications/Apscribe.app` was not replaced; save/quit/relaunch the
test copy to load these changes.

### Preflight footer/navigation verification — 29 October 2026

`preflight_navigation` (also in the workspace suite) covers a two-page linked
story with precise source diagnostics, footer click/double-click reopening,
page/object/character selection, red/error, green/no-error and neutral/pending
states, document-wide warnings and native overset cursor placement. Native
multi-error child rows preserve their own positions. Source locations are
structured diagnostic metadata, not text-message parsing or export changes.
The footer's action-state connection is made after action creation; the focused
tests caught and verified the fix for the initial startup-order regression.

Focused tests passed **4/4** (21.46 seconds, including install); portable checks
passed **22/22** locally on Mac (0.84 seconds). The updated offscreen light
capture `output-live_preflight/epub-content.png` was inspected for page/object
grouping and a complete readable selected-issue description. Native dark/high-
DPI, Windows/Linux runtime and accessibility verification remain open.
Logs: `/private/tmp/apscribe-preflight-navigation-*.log`. Local only, version
2.0.1; no staging, commit, push, CI or release. See slice 74 in
`doc/phase7-epub.md` for behavior, cleanup scope and source map.

Final full Mac CTest passed **88/88** (217.13 seconds), including the workspace
suite and source-navigation tests. Application/plugins rebuilt successfully;
final build was a no-op. Scoped whitespace checks passed, staging stayed empty
and HEAD remained `96a2a32`. The older `/Applications/Apscribe.app` was not
replaced; save/quit/relaunch the staged test app to load these local changes.

### EPUB reading-order undo verification — 29 October 2026

`epub_order_undo` (also in the workspace suite) tests text-only and mixed-content
rank assignments as one undo action, validated rejection without mutation,
stale linked-frame rank cleanup, legacy rank restoration, no-op history/dirty/
signal behavior, preservation of unrelated item attributes, live preflight
after undo/redo, SLA save/reopen, individual clear/undo/redo and undo-disabled
edits. The existing export-workflow test covers undoing an actual dialog
assignment after export cancellation. The mixed-content Python fixture covers
the public image-rank API and repeated-value no-op behavior. Rank serialization
and EPUB output contracts are unchanged.

Application/plugins built successfully. Focused checks passed **8/8** (35.59
seconds including install); current portable checks passed **22/22** locally on
Mac (0.86 seconds). Native Windows/Linux runtime and new manual reader/UI/
accessibility verification are not claimed. Existing warnings remain.
Logs use `/private/tmp/apscribe-epub-order-undo-*.log`; full regression follows.
See slice 75 in `doc/phase7-epub.md` for behavior/source map and remaining work.
Local only at 2.0.1; no staging, commit, push, CI, release or version change.

Final slice-75 full Mac regression passed **89/89** (243.59 seconds), including
the workspace suite (68.39 seconds). Final application build was a no-op;
scoped whitespace checks passed, staging stayed empty and HEAD stayed `96a2a32`.
Test app: `/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; the older
`/Applications/Apscribe.app` was not replaced. Save/quit/relaunch the test copy
to use this local slice.

### EPUB content inclusion verification — 29 October 2026

`epub_publication_inclusion` (also in the workspace suite) checks complete-plan
validation, grouped leaf objects, omitted missing images/unsupported artwork,
contiguous ranks, stale continuation cleanup, no-op/undo/redo, malformed and
unsupported flag placement, references to excluded targets, empty publication,
nested editor Save/Cancel, candidate style availability, unchanged text/print
flags, SLA reopening and synthetic export. Dialog unit tests check native
checkbox state, ordering, counts and empty summaries. The native-notes fixture
checks included/excluded calls sharing a physical footnote frame and undoing
back to all three notes. Existing exporters/preflight respect the same saved
Boolean attribute; malformed flags never silently omit content.

Per-scan exclusion caching avoids repeated backward chain walks. A 64-frame
reverse-stacking-order test covers root inheritance, not a latency benchmark.
Application/plugins built. Final focused checks passed **10/10** (38.07 seconds
including install); current portable checks passed **22/22** locally on Mac
(0.80 seconds).
The offscreen light capture `/private/tmp/apscribe-epub-inclusion-dialog.png`
was inspected for readable, unclipped controls. The synthetic EPUB proof passed
EPUBCheck 5.4.0 with zero errors/warnings (current 3.4 validation rules, exporter
target 3.3). No new native dark/high-DPI, reader/accessibility or Windows/Linux
runtime verification is claimed. Existing warnings remain. Full regression
results follow; logs use `/private/tmp/apscribe-epub-inclusion-*.log`.
Behavior/source map and remaining limits: slice 76 in `doc/phase7-epub.md`.
Local only at 2.0.1; no staging, commit, push, CI, release or version change.

Final slice-76 full Mac regression passed **90/90** (238.23 seconds), including
the workspace and 64-frame reverse-order story case. Final build was a no-op;
scoped whitespace checks passed, staging stayed empty and HEAD stayed `96a2a32`.
The proof XHTML contains only the retained Telugu paragraph, with no excluded
content/assets. Test app: `/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`;
the older `/Applications/Apscribe.app` was not replaced. Save/quit/relaunch the
test copy to use this local slice.

### Body Paragraph default verification — 29 October 2026

`body_paragraph_default` (also in the workspace suite) verifies the lone
paragraph default's Body Paragraph (Default) label and unchanged stored ID,
editable typography, distinct frame-inheritance action, safe imported-name
collisions, initial Body roles for new/copy styles and SLA save/reopen. Three
real-dialog exports select no roles: built-in Body has no mapping row, while
newly authored and copied styles already show Body. Existing imported styles
are preserved, and arbitrary named styles do not silently acquire Body roles.

The initial full run caught a temporary editor observer surviving document
closure in this new fixture. Detaching the local editors before close/reopen
fixed that lifecycle error; the repaired focused test passed three consecutive
runs. Application/plugins built successfully. Current portable checks passed
**22/22** locally on Mac (0.91 seconds). All three synthetic EPUBs passed
EPUBCheck 5.4.0 with zero errors/warnings (current 3.4 rules, exporter target
3.3). Final full/scoped regression results follow. Existing warnings remain;
native Windows/Linux, dark/high-DPI and reader/accessibility checks are not
newly certified. Logs use `/private/tmp/apscribe-body-paragraph-*.log`.
See slice 77 in `doc/phase7-epub.md` for behavior, source map and limits.
Local only at 2.0.1; no staging, commit, push, CI, release or version change.

Final slice-77 full Mac CTest passed **91/91** (236.71 seconds), including the
workspace suite (70.79 seconds). A final portable rerun passed **22/22**
(0.88 seconds), and final focused tests passed **7/7** (13.10 seconds,
including install). Final build was a no-op, scoped whitespace checks passed,
staging stayed empty and HEAD stayed `96a2a32`. Rebuilt test app:
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; save/quit/relaunch that
copy to load these changes. The older `/Applications/Apscribe.app` was not
replaced.

### IDML readable master names — 29 October 2026

Before implementation, Adobe's parent-page help and MasterSpread DOM reference
were checked: a spread's readable name/prefix and pages are separate from its
internal ID. A parent can also be based on another parent, and need not be an
ordinary two-page spread. References:

- https://helpx.adobe.com/indesign/desktop/create-and-organize-pages/create-and-manage-parent-pages/edit-parent-page-layout.html
- https://helpx.adobe.com/indesign/uxp/dom/api/m/master-spread/

The IDML importer now uses the source MasterSpread `Name`, falling back to
`NamePrefix` plus `BaseName`, then a readable Imported Master label. It keeps
the source `Self` as the lookup key, rather than exposing combined source IDs
as master names. Ordinary two-page facing masters have ` — L` / ` — R`
suffixes in Apscribe's individual-page master model. L/R is our presentation
choice, not an Adobe naming requirement. The pair's horizontal transforms
identify its sides, with XML order as the tie fallback. Document pages use
the matching master side; a single-page parent applies as a single master on
either document side. Duplicate readable labels get numeric disambiguators,
without merging the source spreads or their page assignments. Wider spreads
have distinct numbered names, not invented L/R labels; their existing import
assignment policy is unchanged. Per-import name lookup state is cleared.

This is an import naming/ordinary-facing-side fix, not a redesign of the Pages
panel or a claim of full parent inheritance, overrides, multi-page/RTL spread,
margin, master artwork or visual-layout fidelity. Existing open documents and
previously saved SLAs are not migrated or renamed. Save unsaved edits, quit,
relaunch the rebuilt app and reopen the original IDML to import its source
names; do not overwrite an edited SLA merely to change its names.

New `idml_master_names` integration test generates eight proprietary-free IDML
packages: named L/R masters, reversed XML order, Unicode prefix/base fallback,
duplicate names with independent assignments, a single parent in a facing
document, a single-page document, absent-name fallback and a wider master.
It checks page counts, public master names/assignments, saved SLA side flags
and names/assignments after reopen. Existing minimal-IDML, rejection and
running-header master/spread tests remain enabled.

Application/plugin builds passed. Focused tests passed **6/6** (18.13 seconds,
install included); portable checks passed **22/22** locally on Mac. Full
regression results follow. Qt/C++ and Python changes have no platform-specific
branches, but native Windows/Linux runtime and manual visual-layout/GUI
certification are not claimed. Existing deployment-target warnings remain.
Mixed line endings in the importer are retained; whitespace checks permit
the existing CR-at-EOL convention.

Modified files for this fix: `scribus/plugins/import/idml/importidml.h/.cpp`,
`scribus/tests/scripts/test_idml_master_names.py`,
`scribus/tests/CMakeLists.txt` and this document. Suggested later commits:
`IDML: preserve readable master names and facing assignments` and
`Tests: cover imported master names and SLA persistence`.
Logs use `/private/tmp/apscribe-idml-master-names-*.log`. Local only at 2.0.1;
no staging, commit, push, CI, release or version bump. GPL notices and unrelated
dirty work are preserved. Test app remains
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; the older
`/Applications/Apscribe.app` was not replaced.

The master-name fix alone passed the complete Mac suite **92/92** (235.31
seconds), including the workspace suite (68.20 seconds). The subsequent
text-style fix below has its own final combined regression.

### IDML named paragraph and character styles — 29 October 2026

Import already handled simple text-style definitions. The new generated test
reproduced loss of definitions in nested groups before implementation. The
reader now discovers all descendant paragraph/character definitions, registers
source references before parsing and loads valid BasedOn parents before their
children, including forward references. Character parents use the character
style namespace, not the paragraph lookup. Cyclic definitions fall back at
one node with a console warning rather than creating a parent cycle; exhaustive
malformed-style recovery is not certified by this fixture.

Source names remain readable, unused styles are retained and duplicate leaf
names receive numeric disambiguators without overwriting one another or the
native defaults. Source groups are flattened into Apscribe's named-style list;
an InDesign folder hierarchy is not recreated. Applied paragraph/character
references use the resolved names. Character runs keep a named-style parent,
not a copied appearance snapshot. Font/line-spacing defaults no longer replace
inherited values unconditionally. Supported fixed leading stays inherited;
tracking is imported, and supported effect overrides retain inheritance with
explicit native positive/negative feature tokens rather than freezing inherited
effects. A face-only style can resolve its named parent's font family through
the existing font resolver; missing fonts still follow the existing policy.

`idml_text_styles` generates a package with a separate Resources/Styles.xml,
deep groups, forward parents, unused and duplicate styles, Unicode names,
named text assignments and a local size override. It checks public style lists,
paragraph/character assignment, inherited size/leading, tracking and SLA parent/
effect attributes. After reopening it repeats those checks, changes an imported
character base, saves/reopens and checks the edited size with the local override
preserved. This is persistence evidence, not manual Style Manager interaction.
The first attempt at checking the Scripter base redefinition immediately still
read a cached old size until reopen; that general scripting invalidation issue
is not fixed or certified by this importer change. No immediate-redefinition
or native GUI editing claim is made from that persistence test.

Existing minimal-IDML tests still cover named font selection, inherited auto
leading and local overrides. This does not claim complete InDesign formatting,
GREP/nested styles, style-group UI, advanced typography or visual parity.
Imported named styles are not assigned guessed EPUB heading/body semantics;
the built-in Body default and deliberate saved mappings retain their existing
behavior. Existing open documents/SLAs are unchanged; reopen the source IDML
with the rebuilt app to use the corrected importer.

Final focused tests passed **7/7** (12.89 seconds, install included), including
both new IDML tests, minimal import/rejection and the default-Body/native EPUB
mapping regressions. Application/plugin builds passed; full combined regression
results follow. Existing warnings and native Windows/Linux/manual GUI/reader
verification limits remain. Sources are `scribus/plugins/import/idml/importidml.cpp`,
`scribus/tests/scripts/test_idml_text_styles.py`, `scribus/tests/CMakeLists.txt`
and this document. Suggested later commits: `IDML: preserve named text-style
definitions and inheritance` and `Tests: verify imported text-style assignments
and persistence`. Logs use `/private/tmp/apscribe-idml-text-styles-*.log` and
`/private/tmp/apscribe-idml-import-final-*.log`. Local only at 2.0.1; no staging,
commit, push, CI, release or version bump. GPL notices and unrelated work remain.

Final combined Mac regression passed **93/93** (234.06 seconds), including
the workspace suite (66.06 seconds) and both new IDML tests. Final portable
checks passed **22/22** locally on Mac (0.90 seconds). The final build
was a no-op; scoped whitespace review passed with the importer's retained
CR-at-EOL convention. New test scripts also have no whitespace diagnostics.
Staging stayed empty and HEAD stayed `96a2a32`. The rebuilt test app remains
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; save unsaved work,
quit and relaunch that copy, then import the original IDML again. Existing
open documents and saved SLAs are intentionally not automatically migrated.
The older `/Applications/Apscribe.app` was not replaced.

### User workflow and GUI audit — local Apscribe 2.0.1

This is an audit of the current dirty working tree on top of `96a2a32`, not
release certification. No production code was changed by this audit. Existing
uncommitted feature work, GPL notices, version and GitHub state were preserved.

The application build was a no-op. A fresh complete Mac CTest run passed
**93/93** (241.29 seconds), including the workspace verification suite
(68.33 seconds). Portable checks passed **22/22** locally on Mac (1.00 second).
Logs: `/private/tmp/apscribe-user-audit-build.log`,
`/private/tmp/apscribe-user-audit-regression.log` and
`/private/tmp/apscribe-user-audit-portable.log`.

Hands-on checks used a copy of the rebuilt staged app at
`/private/tmp/apscribe-user-audit.f8RNdg/Apscribe.app`. Only a synthetic new
document was edited, saved and exported in that temporary directory; existing
user documents were not edited. A separate `--prefs` directory was requested
on the initial launch, but recent-document/search settings appeared inherited,
so complete preference isolation is not claimed. The original search fields
were restored. With user approval, Light and Dark were applied through
Preferences and inspected; Appearance was restored to **Auto** and verified
by reopening Preferences. The installed `/Applications` app was not replaced.

#### Workflow evidence

| Area | Result in this audit | Limit |
| --- | --- | --- |
| Welcome / new document | Welcome, A4 setup, Create and empty-page inspector exercised | Template catalogue not manually audited |
| Text creation | Insert Frames created a text frame; Select All then Story Editor worked | Pointer drawing was blocked by the desktop-control service |
| Text editing | Pasted English, Telugu and Arabic; word/paragraph counts updated; applied to frame | Default Arial lacks Telugu glyphs; editor display is not canvas shaping certification |
| Find / replace | Backward search and one replacement persisted into saved text | Forward search at story end reported end-of-selection; wrap behavior not certified |
| Native persistence | Save As, close and reopen succeeded; saved SLA retained the replacement and Unicode text | One synthetic document, not a compatibility corpus |
| Zoom | Cmd-plus changed 100 to 125%; Cmd-minus restored 100% | Gesture/trackpad behavior not tested |
| Inspector | Empty-page and selected-text contexts inspected; Type/Paragraph separation present | Full image/shape/multiselection manual coverage pending |
| Live preflight | Footer changed to red error state; click opened Page 1 / Text1 / Glyphs missing | Issue-row pointer navigation and screen-reader behavior not certified |
| Links discovery | Command search `links` returned text-chain actions, not image management; exact `Manage Images` opened the modal | Empty-image state inspected; relink algorithms covered by existing automated tests |
| EPUB | Command discovery, export dialog, Review Preflight and actual export succeeded with built-in Body semantics; one leading warning | No reader import in this audit; this is reflowable, not fixed layout |
| Appearance | Preferences changed the rendered workspace to Light and Dark; Auto restored | Toolbar AX activation changed check state without reliably applying theme; physical-click retest needed |

The synthetic EPUB is `gui-workflow.epub` beside `gui-workflow.sla`. ZIP
integrity passed and `OEBPS/chapter.xhtml` retained all three paragraphs,
including Telugu and Arabic and the search replacement. EPUBCheck results,
when run separately, are not implied by archive integrity alone. The exported
file was also checked with the existing EPUBCheck 5.4.0 installation: **0 fatal
messages, 0 errors, 0 warnings and 0 infos**. This does not certify reader
appearance, semantic accessibility or all documents.

Automated regression includes anchored-object canvas/clipboard/undo logic,
inspector contexts, text/regex/style workflows, variables/marks, master pages,
import subsets, image-link utilities, font shaping and EPUB content/export
subsets. These are assertion-level results, not evidence that every feature
has been manually used or that proprietary document fidelity is complete.

#### Prioritized findings (not implemented by this audit)

1. **P1 — Preferences layout:** Cmd-comma, User Interface / Main Window, at
   its observed approximately 920 x 672 default size, compresses the Appearance
   form into overlapping theme/icon selectors, checkboxes and labels. Reproduced
   over multiple openings. Make the page scrollable or enforce sufficient
   layout minimums; verify default and smaller windows in both themes.
2. **P2 — Workspace clutter and clipping:** a text selection leaves unrelated
   disabled image controls in the contextual strip, with several buttons drawn
   as ellipses. Right-hand dock tabs are clipped and an empty Custom Shapes
   column consumes width. Review a clean default layout as well as inherited
   layouts before changing docking persistence.
3. **P2 — Dark contrast:** Command Palette helper text/counts and disabled
   results are extremely dark against dark backgrounds; several dialog disabled
   labels are also difficult to distinguish. Enabled recent-file results were
   readable after applying explicit Dark. This is visual evidence, not a
   measured contrast/accessibility compliance result.
4. **P2 — Paragraph-style naming:** Story Editor reports `No Style` and Find /
   Replace formatting shows `Default Paragraph Style`, while the newer UI uses
   Body Paragraph (Default). Harmonize display labels without renaming stored
   style identities or flattening imported styles.
5. **P2 — Save/Open wording:** the custom dialogs use generic `OK`; Save As
   shows `Scribus 1.7.1+ Document` and clipped sidebar names. Prefer Save/Open
   actions and an Apscribe SLA label that explicitly explains compatibility.
6. **P2 — Image-management discoverability:** no dockable global Links panel
   exists. Extras / Manage Images, selection-specific Links and EPUB image
   attributes are separate surfaces. Add command-search aliases first; design
   a shared, anchored-image-aware management surface before a larger redesign.
7. **P2 — Insert Frames continuation:** one inserted text frame is not selected,
   leaving Story Editor unavailable until selection. Consider selecting the
   sole inserted frame, while preserving intended bulk-insertion behavior.
8. **P2 — Appearance state feedback:** after Dark -> Auto in Preferences, the
   preference read Auto but the Dark toolbar checkbox remained checked in the
   same session. Toolbar accessibility activation also changed checks without
   consistently applying the palette. Keep these two observations distinct;
   verify physical pointer/keyboard activation before attributing its latter
   behavior to application code.
9. **P2 — EPUB guidance:** the dialog's introductory text still describes only
   ranked stories, linked PNG/JPEG and a precomposed cover and says image-frame
   appearance is not preserved. Reconcile wording with the tested supported
   inline/table/crop subset, without claiming universal fidelity. Output path
   is visually cramped. Keep print-profile errors clearly separate from EPUB
   export readiness (the test legitimately had a print missing-glyph error but
   EPUB could retain Unicode for reader font rendering).
10. **Needs reproduction — accessibility text editing:** setting Story Editor's
    AX text value changed its displayed text but not counts or committed frame
    content. Normal paste updated counts and saved correctly. Reproduce with
    assistive technology; do not describe this as normal typing/paste data loss.
11. **Needs timed reproduction — recovery scan:** startup Recovery Check was
    observed waiting without a cancel action. Source scans recovery locations
    asynchronously. No permanent hang or crash was established in this audit.
12. **Known functional gap, not newly fixed:** the preceding imported-style
    test reads stale inherited size immediately after Scripter base-character
    redefinition until save/reopen. Add a direct invalidation regression before
    fixing the general scripting path; persistence success is not live-update
    success.

#### Remaining acceptance work

Do not mark the application fully user-tested from these runs. Native Windows
and Linux GUI/runtime testing, real canvas pointer selection/drag/resize/crop
(including anchored images/tables and grouped text), full undo/redo sequences,
all inspector contexts, keyboard-only and screen-reader navigation, font/Indic/
RTL visual proofs with suitable fonts, large-document responsiveness/recovery,
printing/PDF/color-management, data merge, template/plugin workflows and
multi-reader EPUB checks remain a manual acceptance matrix. The desktop service
returned `windowNotFoundAtPosition` for direct canvas and toolbar pointer input;
that restriction is not evidence of a drag or click defect in Apscribe.

Recommended order: repair Preferences geometry; add visual/geometry regression
coverage; resolve contrast and stale theme feedback; streamline contextual and
dock layout; unify labels and Links discovery; then run the remaining end-to-end
matrix on all three platforms. Suggested later documentation commit:
`QA: record user-workflow evidence and prioritized GUI acceptance gaps`.

### User-workflow repairs and regression — 30 October 2026

Implemented locally at **2.0.1**, preserving the earlier dirty working tree,
GPL notices and native style/file-format identities. Nothing was staged,
committed, pushed or released; HEAD remains `96a2a32`. The installed
`/Applications/Apscribe.app` was not replaced. Verification used synthetic
documents and temporary test outputs; no existing user documents were
deliberately opened or saved in this repair session.

#### Repairs against the audit above

| Finding | Implemented behavior / evidence |
| --- | --- |
| Overlapping Appearance preferences | Each User Interface tab now has a scrollable viewport with its content layout minimum preserved. Regression checks actual control separation/readable line height at 13/18pt in a 920 x 640 dialog and scrolling to the last control. It reproduced overlap before the fix. |
| Irrelevant contextual controls | Visibility is applied to the toolbar's QWidgetActions, not just its child buttons and never the shared menu actions. Tests exercise page, text, image, shape, table, multiselection and clearing selection. Commands without icons use readable text instead of fixed-width ellipses. |
| Stale Light/Dark selection in Auto | The appearance updater can clear the auto-exclusive buttons and refreshes after palette/style changes and Preferences application, including an Auto change that does not change the system's actual color scheme. A previously failing state test now passes. |
| Command Palette contrast / discovery | Helper text uses the foreground palette role, not a border/shading role. Unavailable commands have a visible textual qualifier and remain non-executable. The image manager has translated search keywords for Links, relinking, missing images, paths and extraction. Tests check discovery and foreground readability with explicit light/dark test palettes. This does not add a dockable Links panel. |
| Save/Open dialog clarity | The outer action says Open, Save or Select Folder according to the existing file-mode flags; selection/overwrite behavior is unchanged. Sidebar minimum width is bounded rather than left at a very narrow default. Native-format display text identifies Apscribe and Scribus SLA compatibility; serialization version/format IDs/extensions are unchanged. Preview visibility gets named controls and toggle regression coverage. |
| Paragraph-style naming | Find/Replace uses paragraph-style display names while matching retains the original indexes. Story Editor says Inherit frame style when there is no explicit paragraph parent and translates the native default parent to its Body label; it does not falsely assign Body semantics to imported/custom styles. |
| Frame insertion continuation | A sole newly inserted text/image frame is selected immediately. Cancelling preserves the previous selection, while insertion across multiple pages retains the previous unselected bulk policy. UI-dialog tests cover both frame types, Cancel and two-page insertion. |
| Extra Custom Shapes column | Plugin docks share the inspector's tab stack. Startup registration precedes standard dock creation, so early plugin docks are rehomed when Default is assembled. Custom Shapes starts closed but remains available from Windows; opening it does not create a second column. The test checks initial closed state, common dock area and reopening. |
| EPUB guidance | Introductory help now describes supported inline/table content and directs users to preflight for conversion/fidelity limits. The output-path form can grow horizontally. No new EPUB capability or fixed-layout completion is claimed by these wording changes. |
| Live inherited character-style updates | Document paragraph contexts and StoryText's default/final-paragraph character contexts are invalidated as well as ordinary paragraph-terminator contexts. The imported-style test now asserts the changed inherited size immediately after Scripter redefinition and checks that the local point-size override survives, before save/reopen. The assertion failed before the complete invalidation fix. |
| Long startup recovery scan | Recovery Check now offers Skip for Now. A cancellation token suppresses eventual scan results and checks between directory entries; startup completion is guarded against duplicate callbacks. Skipping does not delete or rewrite recovery files. A filesystem call already blocked in the OS is not forcefully terminated or joined on the UI thread. Cancellation/unit tests verify the original recovery bytes remain intact. |

An additional **Find/Replace lifetime crash** was found during this work:
`collapseFormat()` queued an unbound lambda capturing `this`. Destroying the
dialog before delivery left a dangling resize callback and reproduced Signal
#11 in the Body/EPUB workflow test. The timer now has the dialog as its QObject
context, so destruction cancels delivery. Repeated create/collapse/destroy/event
flush cycles and the enclosing workflow pass. This fixes that reproduced crash,
not every possible source of Signal #11.

#### Verification and limits

Each meaningful implementation group was rebuilt and exercised before the
next group. Initially failing Preferences/context/Auto tests, the queued-resize
crash and the immediate-style assertion were retained as regressions. A failed
first plugin-placement attempt exposed startup ordering; its null access was
corrected before verification. The final focused UI run passed all ten selected
functions (12 QtTest passes including setup/cleanup). The imported-style focused
CTest run passed **2/2**, including the install fixture. Recovery tests passed.

Before the last recovery UI change, the complete Mac suite passed **93/93**
(246.94 seconds), workspace 71.80 seconds. The final rebuild after that change
also passed **93/93** (249.92 seconds), workspace **72.98 seconds**. Portable
checks passed **22/22** locally on Mac (0.88 seconds). These 93 CTest entries
include the added assertions/functions; they are not 93 manually completed GUI
workflows. Qt/C++ remains shared across platforms; native Windows/Linux runs
were not launched and no CI/public release was changed.

Logs use `/private/tmp/apscribe-gui-*`, notably
`apscribe-gui-repro-tests.log`, `apscribe-gui-slice1-tests.log`,
`apscribe-gui-slice2-tests.log`, `apscribe-gui-slice3-tests.log`,
`apscribe-gui-slice4-tests.log`, `apscribe-gui-style-repro-tests.log`,
`apscribe-gui-style-fix-tests.log`, `apscribe-gui-recovery-tests.log`,
`apscribe-gui-final-after-recovery.log` and `apscribe-gui-portable-tests.log`.
Scoped whitespace checks passed with the existing CR-at-EOL convention retained.

The staged test build is still
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`. Temporary review copies
were made outside the repository; the last copied app uses a QA-only bundle
identifier/name and an ad-hoc signature to distinguish it from other running
Apscribe instances. Those identity changes are not in production source.
The rebuilt native Recovery Check visibly exposed its new Skip for Now action,
but the subsequent native UI observation returned no-windows/timeouts. Even a
uniquely identified copy timed out in the desktop-control service. No successful
native skip-to-Welcome or final full visual inspection is claimed from that
attempt; no other user app/document was deliberately closed to work around it. Sandbox
native logs also contain XPC/pasteboard service failures. Treat these as a
verification limitation, not proof of another Apscribe crash or full GUI success.

The isolated CLI launch later returned exit 134. Its report
`Apscribe-2026-10-30-004827.ips` identifies the QA-only bundle and shows SIGABRT
in macOS `_RegisterApplication` / `NSApplication` initialization through Qt's
Cocoa platform constructor, before Apscribe feature/startup initialization.
This is not the reproduced Find/Replace Signal #11 stack. In conjunction with
the unavailable GUI services it prevents certifying that launch; it does not
establish a document or recovery-skip regression. Verify the standard staged
app through Finder in the normal desktop session. Other user instances were
not force-terminated. A redundant post-test build invocation stalled without
output and was interrupted; a direct Ninja dry run then reported **no work to
do**. Production sources were unchanged after the completed final regression.

Outstanding acceptance remains: final native visual/theme/large-font checks,
physical canvas gestures, assistive-technology editing (including the observed
Story Editor AX-setter discrepancy), all Windows/Linux native workflows,
large-document performance/recovery and publishing/reader checks listed in the
audit. General dialog disabled-text contrast and narrow inspector-tab overflow
still need further visual review; the Command Palette fix is not a universal
contrast certification. A true dockable global Links surface remains separate
feature work, rather than being silently substituted for Manage Images.

Existing Mac linker warnings also remain: the app requests macOS 11 while
installed Homebrew Qt dependencies report newer deployment targets (Qt base
14 and SVG 27). This host build is not proof of compatibility with older macOS;
public release readiness needs compatible dependency builds or an explicit
supported-OS decision. No deployment-target policy was silently changed.

Reviewable commit group suggestions (with their tests, after phase review):

1. `Fix Preferences layout and contextual toolbar state`
2. `Improve command discovery, dialog labels and style display names`
3. `Fix deferred Find and Replace resize after dialog destruction`
4. `Keep plugin utilities in the inspector workspace`
5. `Refresh inherited character styles without reopening documents`
6. `Select singly inserted frames and preserve selection on Cancel`
7. `Allow safe skipping of startup recovery checks`

Modified implementation groups: `ui/preferences/prefs_userinterface.cpp`,
`ui/edittoolbar.cpp/.h`, `manager/dock_manager.cpp`,
`plugins/shapes/shapeplugin.cpp`, `actionmanager.cpp`, `actionsearch.cpp/.h`,
`ui/actionsearchdialog.cpp`, `scribus.css`, `ui/customfdialog.cpp`,
`plugins/fileloader/scribus171format/scribus171format.cpp`, `ui/search.cpp`,
`ui/storyeditor.cpp`, `scribus.cpp`, `scribusdoc.cpp`, `text/storytext.cpp`,
`recoveryfiles.h` and `scribuscore.cpp` (under `scribus/`). Tests are in
`scribus/tests/testWorkspaceVerification.cpp/.h`, `actionsearchtests.cpp`,
`recoveryfilestests.cpp` and `scripts/test_idml_text_styles.py`, plus this
verification record. Several of these already contained earlier local work;
do not stage their entire accumulated diffs as though all changes belong to
this repair group.

### GUI detail follow-up — 30 October 2026

Continued locally on the same 2.0.1 working tree, without staging, commits,
GitHub writes, release changes or replacement of the installed application.
Three additional regressions were reproduced before their implementation fixes:

- **Large-font contextual controls:** at a 24-point application font, a
  contextual text button was fixed at 32px while its text alone required 38px.
  Context buttons now have a 32px minimum rather than a fixed height, allowing
  Qt's font/stylesheet size hint to allocate text plus padding. Compact icon
  widths and selection-dependent commands are unchanged. The regression changes
  the application font and refreshes the real toolbar stylesheet, restores it
  afterwards, and checks text fit, accessible names and keyboard focusability.
- **Disabled dialog/inspector text:** the actual modern stylesheet overrode
  the Disabled Text/ButtonText palette with Mid, a border/shading colour. A
  test reproduced `#dddddd` where the selected test theme requested `#555555`.
  Disabled controls now retain their native disabled foreground roles; the
  primary-action highlight applies only while enabled. Tests use contrasting
  explicit light/dark palettes on both modern-dialog and dock surfaces, covering
  push/tool buttons, combo boxes, line edits and integer/double spin boxes.
  They also check that accessibility still reports the controls as disabled.
  This respects theme/high-contrast choices, not a universal contrast guarantee
  for every operating-system palette.
- **Narrow inspector tabs / keyboard access:** long titles may now elide instead
  of being forced to full width. The ADS panel-list button previously had
  NoFocus; every newly created dock area now gives it keyboard focus and an
  accessible name/description. No third-party ADS sources, saved layouts or
  inactive-tab-label preferences were changed. Synthetic 280px stacks at 13/18pt
  verify abbreviated titles, all full names in the panel menu, opening with
  Space, selecting with Down/Return and activating the chosen panel.

The first draft of the new checks did not apply the actual dialog stylesheet
or refresh stylesheet-resolved fonts. Those checks were tightened before fixing
production code; the resulting three failures and subsequent passing focused
run are recorded in `/private/tmp/apscribe-gui-detail-before3.log` and
`/private/tmp/apscribe-gui-detail-after2.log`. A test-only `ModernUI` namespace
typo was corrected during compilation. The panel-menu test uses ordinary arrow
navigation rather than assuming End selects the last item on every platform.

Implementation files for this follow-up are `scribus/ui/edittoolbar.cpp`,
`scribus/scribus.css`, `scribus/scribus.cpp` and
`scribus/manager/dock_manager.cpp`; regression additions are in
`scribus/tests/testWorkspaceVerification.cpp/.h`. Suggested later reviewable
commit: `Improve large-font controls, disabled palette roles and inspector navigation`.

These checks exercise Qt widgets using the offscreen platform on this Mac.
Normal native desktop appearance, physical pointer gestures and Windows/Linux
runtime acceptance remain outstanding; portable contract checks are not native
cross-platform GUI tests. The earlier deployment-target mismatch and other
acceptance limits above remain unchanged.

Verification completed for this follow-up:

- Rebuilt and installed the temporary Mac test app successfully; the final
  Ninja dry run reports no work to do. Only documentation changed afterwards.
- **93/93 CTest checks passed**, 244.03 seconds, including the complete workspace
  suite in 72.26 seconds (90-second timeout).
- **22/22 portable contract checks passed locally**, 0.83 seconds; not a native
  Windows/Linux runtime certification.
- The three new focused checks passed both normally and with
  `APSCRIBE_TEST_ACCESSIBILITY=1` (820ms with accessibility active, plus fixture
  startup). This is Qt accessibility-state coverage, not a screen-reader audit.
- Diff whitespace checks passed for this follow-up's CSS, toolbar, tests and
  report. The broader dirty tree retains older whitespace/CRLF findings; those
  unrelated changes were not mechanically reformatted.

Logs: `/private/tmp/apscribe-gui-detail-fix-build2.log`,
`/private/tmp/apscribe-gui-detail-regression.log`,
`/private/tmp/apscribe-gui-detail-portable.log` and
`/private/tmp/apscribe-gui-detail-accessibility.log`. The staged test app remains
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`.

### Toolbar overflow and Command Palette navigation — 30 October 2026

Continued the local GUI QA pass at 2.0.1. No staging, commits, GitHub writes,
release/version changes or replacement of `/Applications/Apscribe.app`.

Reproduced and repaired:

- **Command Palette activation from its results:** Return and keypad Enter
  already worked in the search field, but neither accepted the selected
  available command when focus was in the results list. The list now filters
  those two keys through the existing enabled-command guard. Native list
  navigation, double-click activation and Escape remain unchanged. Four data
  rows cover both focus locations and both Enter keys, including skipping an
  unavailable result. Additional checks ensure disabled/empty search results
  cannot be accepted, and Escape rejects from either focus location.
- **Contextual overflow keyboard/accessibility:** Qt's extension control used
  NoFocus and had no accessible name in this configuration. A guarded lookup
  gives it keyboard focus, a translated name and a tooltip (also refreshed on
  language changes). The Qt object name used for this integration is covered
  by the regression; no Qt internals or third-party sources were patched.
- **Commands omitted from the fallback popup:** the expanded-toolbar case
  worked after allowing Qt's asynchronous relayout, but the short-window popup
  was disabled because the controls were default-widget actions. Qt 6.11.2
  explicitly omits those widgets from the popup (see
  [Qt toolbar layout source](https://raw.githubusercontent.com/qt/qtbase/v6.11.2/src/widgets/widgets/qtoolbarlayout.cpp)).
  Contextual commands now use factory-backed QWidgetActions, with the original
  command still driving the toolbar button and ordinary action metadata driving
  a standard popup row. Text, icon, tooltip, availability and checked state
  follow the source action. Shortcuts are not duplicated, and selection-context
  visibility never hides the shared menu action. Source pointers are guarded;
  deleting a command disables its proxy instead of leaving a dangling callback.
- **Appearance controls in overflow:** Light/Dark are now ordinary toolbar
  actions with the existing icon buttons, so the popup includes their names,
  icons and checked states. Activation follows the same appearance handlers;
  Auto can still clear both explicit selections. No theme colours or saved
  workspace layouts were changed by this follow-up.

The overflow matrix uses isolated 260px test toolbars at 13/24pt, exercising
expanded controls and a deliberately short 90px test window that forces Qt's
popup fallback. This is a boundary fixture, not a claim that the full application
has a usable 90px-high workspace. A synthetic replacement command is used only
while constructing the isolated toolbar; the main command map is restored
immediately. Tests exercise popup selection by Down/Return and by a QtTest mouse
click, require exactly one source activation and automatic popup closure, check
state propagation and verify safe source deletion. Light/Dark/Auto and all
selection-dependent command sets are rerun as companion regressions.

The original failures are in `/private/tmp/apscribe-gui-navigation-probe.log`
(results-list Enter and overflow focus) and
`/private/tmp/apscribe-gui-overflow-matrix-before.log` (disabled popup fallback).
Tightening accessibility assertions then exposed the unnamed extension control;
it was fixed rather than weakening the check. A test-only QPointer type-inference
compile error was corrected before the final build. Initial toolbar visibility
assertions were changed to wait for Qt's layout instead of misclassifying its
queued expansion as a persistent defect.

Modified implementation: `scribus/ui/edittoolbar.cpp/.h` and
`scribus/ui/actionsearchdialog.cpp`. Tests: `scribus/tests/testWorkspaceVerification.cpp/.h`.
Suggested later granular commits: `Fix Command Palette results keyboard activation`
and `Keep contextual and appearance commands accessible in toolbar overflow`.
Do not stage the files' entire earlier accumulated diffs as this group alone.

Native Mac/Windows/Linux visual, pointer and screen-reader acceptance is still
outstanding. These are offscreen Qt widget tests on the Mac host, not physical
desktop input or a VoiceOver certification. The earlier deployment-target
mismatch, recovery/native-app launch limits and broader workflow acceptance
items remain unchanged.

Final verification for this follow-up:

- Mac test app rebuilt and installed successfully; Ninja reports no work to
  do. Only this verification record changed after the final regression.
- **93/93 CTest checks passed**, 238.45 seconds. The complete workspace suite
  passed in 71.45 seconds, within its existing 90-second timeout.
- **13/13 focused QtTest cases passed**, including existing selection, font
  sizing and appearance checks. The new cases also passed with accessibility
  explicitly active (**10/10**, 402ms plus fixture startup).
- **22/22 portable contract checks passed locally**, 0.81 seconds. No new
  Windows/Linux native builds or runtime validation are claimed.
- Whitespace checks passed for the implementation/test files in this follow-up
  and this report. Earlier unrelated dirty-tree whitespace was not rewritten.

Logs: `/private/tmp/apscribe-gui-navigation-final-build3.log`,
`/private/tmp/apscribe-gui-navigation-final-focused3.log`,
`/private/tmp/apscribe-gui-navigation-accessibility.log`,
`/private/tmp/apscribe-gui-navigation-regression.log` and
`/private/tmp/apscribe-gui-navigation-portable.log`.
The current test app is `/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`.

### Image manager / linked-file QA — 30 October 2026

Continued local user-workflow verification at 2.0.1, preserving the earlier dirty
tree and GPL notices. No staging, commits, GitHub updates, release changes or
replacement of the installed application. This improves the existing Manage
Images dialog; it does **not** claim a new dockable global Links panel.

Reproduced and repaired:

- **Anchored-group images missing from the list:** FrameItems were enumerated
  only at the top level. The dialog now traverses group children and deduplicates
  against previously listed frames. Ordinary, directly anchored and grouped
  anchored images remain separate rows, with existing status/path/frame-name
  filtering. The fixture had five frames, but the old list contained only four.
  Parent-chain anchor detection keeps grouped anchors labelled Anchored in text
  and prevents invalid standalone page navigation. Off-page frames also cannot
  navigate to page -1, including direct invocation of the navigation slot.
- **Incorrect nonuniform print height:** the display used imageXScale for both
  dimensions. Height now uses imageYScale. An 80x40 image at 0.5x0.25 must display
  40x10pt, not the reproduced 40x20pt. This fixes metadata only, not image layout.
- **Uncopyable file details:** filename and folder path are now enabled,
  read-only plain-text fields with accessible names, selection and native
  horizontal scrolling. They replace static labels without allowing accidental
  link edits. Field contents, read-only accessibility state and selection are
  checked; no actual user's clipboard is modified by these tests.
- **Return unexpectedly closed Manage Images:** typing/filtering then pressing
  Return activated the default Close button. Return/keypad Enter now continue
  into matching results, or stay in search when no results exist. The platform
  Find shortcut focuses/selects search text; tab order includes filters, bulk
  operations and copyable details. Existing initial list focus is retained when
  there are images. A keyboard test opens the selected-image search dialog and
  cancels without changing the link or starting a filesystem scan.

The anchored fixture covers available, missing and empty rows, an image inside
an anchored group and a directly anchored image. It checks unique frame pointers,
all/missing/available/empty status filters, frame-name search, correct selection,
zero-result disabled actions and restoring the full list. These are not new
claims about pattern resources, embedded-byte extraction or all importer cases.

A cross-workflow issue in the preceding toolbar implementation was also caught:
legacy document/view rebinding disconnected every outgoing signal on six
contextual commands, removing their new proxy state observers. Those six calls
now disconnect the existing triggered-command bindings only, preserving changed
and lifetime observers. Other legacy disconnections were not broadly refactored.
A close/reopen regression selects the appropriate text/image/shape context and
checks enabled/text propagation for all six commands. An initial assertion had
looked at hidden actions, whose enabled reporting is not comparable; the fixture
was strengthened to require visible commands. With the old disconnect code
restored temporarily, that valid visible-context test failed for
itemAdjustFrameHeightToText. The precise disconnect fix was then reapplied and
all six checks passed.

Failure evidence: `/private/tmp/apscribe-links-qa-before.log` (four image-dialog
failures) and `/private/tmp/apscribe-links-qa-visible-before.log` (visible toolbar
proxy after document rebinding). Passing focused evidence is
`/private/tmp/apscribe-links-qa-verified-focused.log`.

Modified implementation: `scribus/ui/picstatus.cpp/.h/.ui` and six rebinding
statements in `scribus/actionmanager.cpp`; regressions are in
`scribus/tests/testWorkspaceVerification.cpp/.h`. Suggested later commits:
`Improve image manager anchored coverage, metadata and keyboard workflow` and
`Preserve contextual command observers during document rebinding`. Existing
unrelated changes in these files must remain separated during later staging.

Verification is still offscreen on this Mac. Native desktop visuals, actual
pointer/assistive-technology workflows and Windows/Linux runtime acceptance
remain outstanding. The existing Mac deployment-target mismatch and the other
acceptance limits above are unchanged.

Final verification for this follow-up:

- Rebuilt and installed the temporary Mac app. The final Ninja dry run reports
  no work to do; only this record changed after the completed regression.
- **93/93 CTest checks passed**, 240.57 seconds. The full workspace suite passed
  in 72.52 seconds, within its unchanged 90-second timeout.
- **11/11 focused QtTest cases passed**, including toolbar companion checks.
  The five new checks also passed with accessibility explicitly enabled
  (**7/7 including initialization/cleanup**, 586ms plus fixture startup).
- **22/22 portable contract checks passed locally**, 0.78 seconds. These are
  not native Windows/Linux GUI checks.
- Scoped diff whitespace checks passed. Older unrelated dirty-tree whitespace,
  the pre-existing unused-capture warning and dependency deployment-target
  warnings were not hidden or broadly rewritten. Existing test-process attempts
  to write charpalette.ucp outside the sandbox still log a denied-write warning;
  they do not turn this into an isolated-user-profile certification.

Logs: `/private/tmp/apscribe-links-qa-verified-build.log`,
`/private/tmp/apscribe-links-qa-verified-focused.log`,
`/private/tmp/apscribe-links-qa-accessibility.log`,
`/private/tmp/apscribe-links-qa-regression.log` and
`/private/tmp/apscribe-links-qa-portable.log`. The staged test app remains
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; HEAD is still `96a2a32`.

### Imported anchored-image scaling follow-up (2026-10-30, local only)

The user reported being unable to enlarge/reduce anchored pictures, especially
after IDML import. Read-only structural inspection of the previously supplied
Balabhiramam IDML found manually cropped, directly anchored image frames. No
source document or linked image was modified. A generated IDML package now
exercises the actual importer and Image inspector, rather than only constructing
an anchor through internal APIs.

Two independent failures were reproduced and corrected:

- An imported frame started at 80 x 50 points, but undoing its first inspector
  scale change also restored the constructor's 10 x 10 placeholder dimensions.
  Loading-time geometry setters had left stale undo baselines. Newly parsed
  IDML items now finalize their change baselines with recording blocked; this
  does not create a user-visible undo step or change imported geometry.
- Anchored manual-fit image frames ignored the ordinary frame resize gesture's
  Alt modifier. Option on macOS / Alt on Windows and Linux now scales picture
  content together with the anchored frame. Plain resizing still changes the
  crop only; automatic fitting still uses its existing fitting path. Table
  resizing and lock checks are unchanged.

Picture-only resizing remains available through the Image inspector's scale
percentages (turn Auto-Fit off for manual scaling). Its operation on an imported
anchor is explicitly tested; this control was not rewritten.

The regression covers reduction/enlargement, unrotated/rotated host frames,
frame-only/content-scaling drags, correct inspector target, undo/redo, crop
offsets, retained anchor/story identity and SLA save/reopen. The old code failed
the numeric undo dimensions in all four initial data rows. Fixing only that
baseline exposed the separate missing-content-scaling failure in all four rows.
Evidence: `/private/tmp/apscribe-anchor-scale-before.log` and
`/private/tmp/apscribe-anchor-scale-baseline.log`. The completed eight-row test
and existing eighteen-row canvas suite passed (**28/28 including setup/cleanup**)
in `/private/tmp/apscribe-anchor-scale-fixed.log`. The new test also passed with
accessibility enabled (**10/10 including setup/cleanup**) in
`/private/tmp/apscribe-anchor-scale-accessibility.log`.

Implementation: `scribus/canvasmode_edit.cpp` (content scaling) and
`scribus/plugins/import/idml/importidml.cpp` (imported undo baseline);
regressions: `scribus/tests/testWorkspaceVerification.cpp/.h`. Suggested later
commits are `Initialize IDML item geometry undo baselines` and
`Support anchored image content scaling during Alt resize`, each with its
relevant assertions. Preserve the older unrelated changes in these files when
staging later. Nothing was staged, committed, pushed or version-bumped here.

The rebuilt temporary Mac app is still
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; the installed
Applications copy was not replaced. Tests use offscreen Qt input events, not
physical mouse/keyboard or VoiceOver acceptance. Native Windows/Linux execution
and verification against every possible IDML image/group/fitting combination
remain outstanding. Existing dependency deployment-target and denied
charpalette.ucp-write warnings remain unchanged.

Final verification for the anchored-image scaling follow-up:

- Rebuilt and installed the temporary Mac app; Ninja reports no work to do.
- **93/93 CTest checks passed**, 241.67 seconds, including the complete workspace
  suite in 73.52 seconds (304 internal QtTest cases including setup/cleanup).
- **22/22 portable contract checks passed locally**, 0.95 seconds; these are not
  native Windows/Linux runtime tests.
- Scoped whitespace checks passed with existing CRLF line endings recognized;
  unrelated work was preserved. The original GPL notices remain intact.

Logs: `/private/tmp/apscribe-anchor-scale-verified-build.log`,
`/private/tmp/apscribe-anchor-scale-regression.log` and
`/private/tmp/apscribe-anchor-scale-portable.log`. Only this verification record
changed after the final build/test run; HEAD remains `96a2a32`.

### Anchored resize constraints and Auto-Fit undo (2026-10-31, local only)

Continued the anchored-image user-workflow checks without modifying user
documents. Two further failures were reproduced before their fixes:

- Anchored resize ignored both the normal frame gesture's ControlModifier
  constraint and the object's stored aspect-ratio lock. All 64 initial
  constraint rows failed, while the eight preceding imported-image rows passed
  (including their added inspector-refresh assertion). Evidence is
  `/private/tmp/apscribe-anchor-constraints-before.log`.
- For imported Auto-Fit images, undo restored frame geometry but discarded the
  original crop offset. All eight added Auto-Fit IDML rows exposed this. A
  separate ordinary image-frame canvas test reproduced the same failure in
  its two cropped rows; its uncropped rows passed. Evidence is
  `/private/tmp/apscribe-anchor-fitting-focused.log` and
  `/private/tmp/apscribe-fit-undo-before.log`.

Anchored resize now keeps current gesture modifiers for both preview and
commit, clears them on activation/deactivation/release, and honors the stored
frame ratio lock or proportional-resize modifier. Corner handles retain the
opposite corner; side handles retain the opposite edge's midpoint. The
constraint uses frame geometry rather than the stroke-inclusive interaction
ratio, and retains the minimum frame dimension. Unconstrained cropping and the
preceding Alt/Option content-scaling behavior are unchanged. This does not add
new locking controls or claim to audit every locking command's availability.

The Auto-Fit failure came from undo transaction ordering: the image-offset
state was restored first, then sizeItem re-fitted the image while restoring
geometry and overwrote that offset. PageItem::restoreResize now preserves the
already restored offset through this Auto-Fit undo operation, using the
existing image-offset update API to keep clipping data in sync. It does not
introduce a new undo record format, alter redo fitting, or affect manual-fit
image frames.

Regressions cover all eight handles, enlargement/reduction, modifier and stored
ratio-lock modes, plain hosts and rotated/flipped hosts with six-point borders,
opposite-handle preservation, image scaling and undo/redo. The actual IDML
import tests now include both manual and Auto-Fit modes, inspector values and
enabled state after dragging, original crop restoration, anchor/story identity
and SLA round trips. Ordinary Auto-Fit image frames are checked with and without
crop offsets, with and without proportional fitting, across three undo/redo
cycles. **104/104 focused QtTest cases passed** in
`/private/tmp/apscribe-anchor-constraints-verified-focused.log` before the final
three-cycle extension. The final extended subset also passed with accessibility
enabled (**86/86 including setup/cleanup**, 9.21 seconds) in
`/private/tmp/apscribe-anchor-precision-accessibility.log`.

Implementation: `scribus/canvasmode_edit.cpp/.h` and `scribus/pageitem.cpp`;
regressions: `scribus/tests/testWorkspaceVerification.cpp/.h`. Suggested later
commits: `Respect proportional constraints during anchored object resize` and
`Preserve Auto-Fit crop offsets when undoing frame resize`. Separate older
unrelated changes in these files during staging. Nothing was staged, committed,
pushed, version-bumped or installed over the Applications copy.

Verification remains offscreen on this Mac, not physical pointer/keyboard or
assistive-technology acceptance. Native Windows/Linux runs, Shift center-pivot
parity, every locking command's selection targeting, and all possible imported
image/group/transform combinations are not certified by this slice. Existing
Mac deployment-target and denied charpalette.ucp-write warnings remain. The
rebuilt test app is `/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`.

Final verification for this follow-up:

- **93/93 CTest checks passed**, 254.68 seconds. The complete workspace suite
  passed in 82.05 seconds within its unchanged 90-second timeout; its QtTest log
  reports **388 passed, zero failures**, including initialization/cleanup.
- **22/22 portable contract checks passed locally**, 0.98 seconds. These remain
  contract checks, not native Windows/Linux application tests.
- Final build/install succeeded and Ninja reports no work to do. Scoped diff
  whitespace checks passed with existing CRLF endings recognized. Original GPL
  notices and unrelated dirty-tree work were preserved.

Evidence: `/private/tmp/apscribe-anchor-precision-final-build.log`,
`/private/tmp/apscribe-anchor-precision-regression.log`,
`/private/tmp/apscribe-anchor-precision-accessibility.log` and
`/private/tmp/apscribe-anchor-precision-portable.log`. Only this record changed
after the final build/test run. HEAD is still `96a2a32`; there are no staged
changes from this follow-up.

### Direct picture-content handles (2026-10-31, local only)

The user confirmed that inspector scaling worked and requested handles for
drag-scaling the picture itself. Selected anchored images now have a small
center content selector. A click on it switches between frame controls and
picture controls; an ordinary drag while still in frame mode continues to move
the anchor as before. The anchored-image context menu also offers Scale Image
on Canvas. Ordinary image frames show the picture handles in their existing
content-edit mode (double-click the frame).

Content mode draws eight screen-sized handles around the actual picture
boundary, including the cropped part outside the frame. Dragging one previews
the new boundary and applies the picture scale/offset on release, without
resizing the container or changing the anchor, story, or text-wrap geometry.
The existing linked-proportions setting is honored. The transform follows the
same image rotation, flips and host/inline-occurrence transforms as rendering;
anchored occurrences use anchoredObjectTransform rather than an approximate
frame rectangle. Normal image-body panning and Shift rotation remain on their
existing path; anchored content mode supports panning inside its frame. Escape
cancels an uncommitted drag or returns an anchored image to its frame controls.
The status area explains the current interaction and shows preview scale.

The picture is not resampled or replaced. Auto-Fit becomes manual only when a
content change is committed. The fit-mode undo path now saves and restores the
original fitted image transform too, preserving nonzero imported crop offsets
when undoing this switch. This adds an internal undo flag, not SLA fields, a
document-version change, or a public plugin API. Original GPL notices remain.

Verification caught an interaction regression: a movement prevented by the
anchor's manual-positioning setting had zero recorded drag delta and could be
misinterpreted as a content-selector click. Click detection now checks the real
release displacement; the existing anchor movement tests pass again. Rendering
review also caught an opaque brush on the new boundary polygon; the boundary
now uses NoBrush, and a dedicated interior-pixel assertion protects the image
from being covered by its controls. The initial overlay test fixture had also
applied the canvas transform twice; it was corrected before assessing handles.

The new 32-row test exercises all eight handles on ordinary and anchored image
frames, 1x/2x zoom, image rotation/reflection, and rotated/reflected text hosts.
It checks filled-handle visibility and transparent interiors, picture-only
scaling, proportional scaling, opposite-handle preservation, lock guards,
Escape cancellation, undo/redo of fitting/crops, retained frame geometry and
anchor identity, and an anchored SLA round trip. All sixteen real-IDML-import
fixture rows now also exercise content handles after their frame checks.
The final focused run passed **72/72 cases including setup/cleanup** (8.722s),
and the handle/import subset passed with accessibility explicitly enabled
(**50/50 including setup/cleanup**, 7.057s).

Implementation: `scribus/canvasmode_edit.cpp/.h`; fit-switch undo:
`scribus/pageitem.cpp`; regressions:
`scribus/tests/testWorkspaceVerification.cpp/.h`. Suggested later commits:
`Add direct image-content scaling handles` and
`Preserve fitted image transforms when undoing manual scaling`. Separate older
unrelated work in these files when staging. Changes remain local and unstaged;
the Applications copy was not replaced, and user documents were not changed.

This is offscreen Qt verification, not physical pointer, VoiceOver or native
Windows/Linux acceptance. Preview is a boundary preview; image pixels update
on release, not continuously during the drag. Group-child drill-in, all master
page/character-scale combinations, and free-distortion combinations are not
certified by this test matrix. Existing deployment-target and denied
charpalette.ucp-write warnings remain. The temporary test app remains
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`.

Final verification for direct picture-content handles:

- **93/93 CTest checks passed**, 251.66 seconds, on the final rebuilt and
  installed temporary Mac app. The complete workspace suite passed in 83.15
  seconds within its unchanged 90-second timeout (**420 internal QtTest cases
  passed**, including setup/cleanup).
- **72/72 focused cases passed** on that same final build, including the new
  transparent-interior assertion and SLA round trip.
- **50/50 accessibility-enabled focused cases passed**, and **22/22 portable
  contract checks passed locally** (0.98 seconds). Neither is native desktop
  assistive-technology or Windows/Linux acceptance.
- Scoped whitespace checks passed with existing CRLF endings recognized. The
  final Ninja dry run reports no work to do. No new unused-variable warning
  remains; pre-existing dependency/deployment warnings were not hidden.

Final logs: `/private/tmp/apscribe-content-handles-final-verified-build.log`,
`/private/tmp/apscribe-content-handles-final-focused.log`,
`/private/tmp/apscribe-content-handles-final-regression.log`,
`/private/tmp/apscribe-content-handles-accessibility.log` and
`/private/tmp/apscribe-content-handles-portable.log`. Only this record changed
after the final build/test run. HEAD remains `96a2a32`, with no staged changes.

### Picture-content interaction follow-up (2026-10-31, local only)

Added a four-row `imageContentWorkflow` regression covering untransformed and
rotated/reflected anchored-image occurrences, unlinked image proportions and
temporary Ctrl-constrained scaling. The test pans from both the picture body
and center selector, checks the screen-to-document displacement, retained
container geometry and anchor identity, and fitted crop restoration through
undo/redo. It also checks that a center click or Escape returns to functional
container resize controls. Existing real IDML-import fixtures remain in the
focused run; no user document was modified.

The new idle-pointer check reproduced an actual UX defect: in picture mode,
hovering near the container edge advertised container resizing even though a
drag pans the picture. `CanvasMode_Edit::mouseMoveEvent` now displays a panning
hand and matching status help inside an active anchored image. Hidden container
handles no longer advertise resizing in picture mode, and leaving the content
controls restores ordinary selection status. Actual picture-handle scaling and
ordinary non-anchored image editing remain on their existing paths.

Two test-fixture expectations were corrected during development: pointer
coordinates must account for canvas screen-pixel rounding, and geometry undo
leaves edit mode, so the occurrence must be reselected before reentering picture
mode. Container resizing may intentionally adjust anchor positioning to retain
its canvas placement; the test checks identity and story retention there, not
an unchanged placement record. Picture-only operations must still retain the
placement record exactly.

The rebuilt temporary Mac app passed **76/76 focused QtTest cases**, including
setup/cleanup (9.239 seconds), **38/38 accessibility-enabled focused cases**
(4.713 seconds), and **22/22 portable contract checks** (0.84 seconds). These
are offscreen checks, not physical pointer, VoiceOver, or native Windows/Linux
acceptance. Original GPL notices, SLA format, version number and GitHub state
were not changed. Source/test changes in this slice are limited to
`scribus/canvasmode_edit.cpp` and
`scribus/tests/testWorkspaceVerification.cpp/.h`, plus this record. Earlier
unrelated changes remain unstaged. Suggested later commit:
`Clarify anchored picture controls and verify content editing transitions`.

Test app: `/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`.
Logs: `/private/tmp/apscribe-content-workflow-verified-build.log`,
`/private/tmp/apscribe-content-workflow-verified-focused.log`,
`/private/tmp/apscribe-content-workflow-accessibility.log`,
`/private/tmp/apscribe-content-workflow-portable.log` and
`/private/tmp/apscribe-content-workflow-regression.log` (full-suite result below).

Final full-suite verification passed **93/93 CTest checks** in 257.47 seconds.
The workspace check passed in 86.90 seconds within its unchanged 90-second
timeout, with **424/424 internal QtTest cases**, including setup/cleanup.
The final scoped whitespace check passed with CRLF recognized, and Ninja
reports no work to do. Existing macOS deployment-target warnings and the
denied charpalette.ucp preference write remain; they were not hidden or
reclassified as native-platform acceptance. Only this record changed after
the final build/test run. No application in `/Applications` was replaced.

### GUI audit and prioritized problem register 31 October 2026

The current **Apscribe 2.0.1 Mac test build still has visible usability and
state-refresh problems despite passing its automated regression checks**.
Address the pending preflight report and incorrect page information first,
then inspector readability/accessibility and the EPUB export workflow.
This pass records findings only; no application source, document content,
version, staged changes or GitHub state was deliberately changed.

#### Build and audit scope

The current native window identified itself as Apscribe 2.0.1, with
`Balabhiramam.idml(converted)` open, 33 pages, and a dark system appearance.
The staged executable is
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app/Contents/MacOS/Apscribe`.
The separately installed `/Applications/Apscribe.app` reports **2.0.0** in its
Info.plist, with an executable timestamp of 4 October; the test executable
was rebuilt on 31 October. This installation mismatch is an operational
support risk, not a new GUI rendering defect. Do not assume opening the Dock
icon launches the latest test build, and do not overwrite the installed app
without a separate installation task.

| Surface | Evidence in this pass |
| --- | --- |
| Native document workspace | Screenshot and accessibility tree; page 1 to 2 and back; no-selection and selected-image contexts |
| Image inspector and Manage Images | Native screenshot/tree; inspected the existing 44-image list and selected its cover frame through the dialog; did not relink, scale or replace anything |
| Preflight | Native pending/empty state and Check again action; synthetic live EPUB report screenshot and tests |
| Preferences | Native User Interface page, including its scrollable layout; cancelled without applying settings |
| About and credits | Native About screenshot, Acknowledgements and Back/Close navigation; developer/designer credit visible |
| Help and Extras discovery | Native menus; no external website or update check opened |
| Toolbars, Type/Paragraph tabs, command palette | Fresh offscreen geometry, selection-context, keyboard and contrast assertions, with Qt accessibility enabled; implementation reviewed |
| File dialog, links, frame insertion, EPUB dialogs | Fresh offscreen assertions; EPUB Cover and preflight screenshots inspected |

The native test app initially showed Recovery Check. Skip for Now was invoked
without deleting recovery files; subsequent native observations timed out,
but the 2.0.1 document window later became accessible. Those service timeouts
are not evidence of an application crash. Coordinate-based canvas interaction
still returned `windowNotFoundAtPosition`, so pointer drag/crop/resize was not
manually certified. Menu and accessibility-button actions were usable.

No user-document content was edited or saved. The page was returned to 1 and
the temporary image selection cleared. Preferences was cancelled, and the
opened audit dialogs were closed. The system's Auto appearance was retained;
native Light mode was not applied. The user changed zoom during the session;
the later 70.5 percent setting was not deliberately changed by this audit.

#### Prioritized findings

P1 means investigate before calling the workflow reliable. P2 means repair
before a usability-complete release. P3 means clarity/polish work. Native
findings are observations of this session; source-confirmed gaps are not
represented as manually reproduced on every platform.

| ID | Priority | Problem | Evidence |
| --- | --- | --- | --- |
| GUI-01 | P1 | Live preflight remains pending with an empty, disabled report | Native session; cause not yet isolated |
| GUI-02 | P2 | Page inspector reports the wrong current page until selection refresh | Native repeated navigation and selection refresh |
| GUI-03 | P2 | Inspector and Tools dock titles collapse to unreadable abbreviations | Native screenshot/tree |
| GUI-04 | P2 | Restored workspace retains a separate, almost-empty Custom Shapes column | Native restored workspace; clean-default tests pass |
| GUI-05 | P2 | Image inspector cuts off long link paths and lacks keyboard text selection | Native clipping plus source flags |
| GUI-06 | P2 | Inspector disclosure buttons have no accessible names or expansion state | Native unnamed buttons plus shared widget source |
| GUI-07 | P2 | About description is vertically clipped at its opening size | Native dark screenshot |
| GUI-08 | P2 | About copyright/license footer is almost invisible in Dark | Native screenshot plus palette role |
| GUI-09 | P2 | Disabled Manage Images actions are difficult to read in native Dark | Native screenshot; not a numeric contrast-conformance assessment |
| GUI-10 | P2 | Links management remains fragmented and modal rather than a persistent overview | Native dialog and inspector; dock setup source |
| GUI-11 | P2 | Preflight row navigation is wired to mouse clicks, not keyboard activation | Source-confirmed; native keyboard reproduction still needed |
| GUI-12 | P2 | EPUB export report cannot take the user to the affected document object | Source-confirmed plain-text report |
| GUI-13 | P2 | Named character styles have no neutral EPUB semantic mapping choice | Source-confirmed mapping choices |
| GUI-14 | P2 | Most EPUB export choices must be re-entered when reopening export | Source-confirmed local dialog state |
| GUI-15 | P3 | Preferences presents the default widget theme as a blank choice | Native screenshot plus explicit empty item |
| GUI-16 | P3 | Help does not clearly expose guides for Apscribe-specific workflows | Native Help menu |
| GUI-17 | P3 | Successful EPUB export has no completion/location feedback | Source-confirmed success path |

#### Reproduction notes and proposed acceptance criteria

**GUI-01 — Pending preflight.** In the observed converted IDML document, the
footer remained `Preflight pending…` across navigation, inspector changes and
multiple dialog openings. Opening the verifier showed Live preflight checked,
Document / print profile selected, PDF 1.4, and an empty disabled issue tree.
Check again did not visibly change that state in subsequent observations.
The synthetic live-preflight tests passed; this is not a claim that all scans
hang. `CheckDocument::runChecks` can defer for loading, undo, mouse-button,
modal-widget and scripting states. Identify which guard or scheduling state
persists in the real session, and reproduce with normal physical/keyboard
input to distinguish application behavior from desktop automation effects.
Acceptance: idle documents complete checking; legitimate deferrals explain
their reason; manual rescan eventually produces a result or actionable error.

**GUI-02 — Wrong page information.** With no object selected, the canvas/footer
showed page 1 while Content displayed `Page 33 of 33`. Next changed the footer
to 2; the inspector still said 33. Returning to 1 also left 33. Selecting the
cover via Manage Images and then Escape refreshed the inspector to 1.
`ContentPalette_Page` subscribes to selection/document changes and UpdateRequest;
review its connection to page-navigation/import completion. Acceptance: the
canvas, footer, inspector and page-properties target agree after importing,
navigating, scrolling and switching documents, without requiring reselection.

**GUI-03 — Panel names.** In the approximately 2018-pixel-wide native workspace,
Appearance, Content, Align and Distribute, Document Navigator, Tools and Custom
Shapes appeared as fragments such as `Ap…`, `Co…`, `Al…`, `Do…` and `To…`.
Show All Panels exposes the full names and its keyboard test passes; the
commands are not missing. Acceptance: a deliberately designed compact tab or
panel chooser remains understandable at the normal inspector width, rather
than several nearly identical ellipses with close/pin controls dominating.

**GUI-04 — Extra column.** An inherited/restored workspace still showed Custom
Shapes as a very narrow independent right column. The current default-layout
test correctly puts plugin panels in the common inspector stack, so do not
report the clean default as broken. Acceptance: offer a clear, reversible
layout cleanup/reset and verify migration of older layouts without silently
overwriting a user's intentional custom arrangement.

**GUI-05 — Linked-file path.** Select the cover from Manage Images and close
the dialog. The inspector's Links section showed only the beginning of its
wrapped external path; the final folders and filename were cut off. The
source sets WordWrap and a tooltip but only `TextSelectableByMouse`, unlike
the manager's named read-only text fields. Acceptance: the full path can be
read/copied by mouse, keyboard and assistive technology without widening the
whole workspace; test long paths, Unicode names and both themes.

**GUI-06 — Disclosure accessibility.** The native image inspector exposed
Dimensions, Links, PDF Compression and Effects arrows as unnamed `button`
entries, with separate text labels. `SectionContainerHeader` constructs an
icon-only 20 x 20 QPushButton; its label is buddied to the header, not the
button, and collapse changes the icon/body visibility without exposing an
expanded state. Acceptance: each control announces its section and state,
works from the keyboard, and retains adequate text height at larger UI fonts.
Verify with VoiceOver and the corresponding Windows/Linux assistive tools.

**GUI-07 and GUI-08 — About.** Open Apscribe > About at the normal opening size.
The lower line `and print-ready documents.` was partially cut off beneath the
centered description. The copyright/GPL footer was nearly invisible against
the dark card. `aboutSummary` uses rich text inside a vertically constrained
card; `QLabel#aboutFooter` explicitly uses `palette(mid)` for text. Acceptance:
all content is readable at the default size, larger UI fonts and longer
translations in both themes. Preserve all existing attribution notices.

**GUI-09 — Disabled image actions.** Extras > Manage Images showed Extract
Selected, Extract All Embedded, Map Moved Folder and Relink All Missing Images
as very dark labels on dark backgrounds. Their disabled state was appropriate
for this linked-image/no-missing-links selection; lack of availability is not
the defect. Acceptance: users can still read what unavailable actions do and
find a reason/help text. The earlier generic offscreen palette tests do not
prove readability of this native Auto-theme dialog.

**GUI-10 — Links overview.** Global management is Extras > Manage Images, while
the selected-image inspector offers Links > Manage All. The global surface is
a modal thumbnail gallery, not a dockable sortable table of file, status,
page/anchor, path, colour mode and effective resolution. Details are primarily
per selection. Acceptance: a consistent discoverable Links entry and shared
data model, with a persistent overview that includes anchored/grouped images.
Do not regress the already-tested search, relinking and extraction safeguards.

**GUI-11 — Keyboard preflight navigation.** `checkDocument.cpp` connects
`QTreeWidget::itemClicked` to `slotSelect`; current-item changes update the
description but no itemActivated/Return route to canvas selection is connected.
Acceptance: Enter on a navigable issue performs the same safe jump as a click.
The synthetic screenshot also explicitly notes that story-wide tab warnings
jump to their first occurrence, not every affected page. More precise issue
locations are a separate navigation improvement, not a claim that existing
paragraph-specific errors all lack locations.

**GUI-12 — Export report navigation.** SaveAsEpub builds a read-only QTextEdit
containing formatted error/warning lines, unlike the live verifier's page and
object tree. A blocked export can describe a story/paragraph but offers no
select-object or go-to-issue action. Acceptance: structured issue entries with
safe navigation/fix guidance, preserving export choices while users correct
the document and return.

Local follow-up, 2 November 2026: the export report now has explicit, keyboard-
accessible Go to Source links and Refresh Preflight. Links resolve actual linked
text frames/pages or independent page objects; document-wide findings have no
invented target. Navigation closes the modal export dialog and retains a
document-owned temporary draft; reopening export resumes it. Cancel discards that
draft without changing the last successful setup, while successful export clears
it. Closed/changed documents, stale report generations, removed/deleted objects
and malformed parent/story chains are rejected before selection. No object/layer
is unlocked or unhidden. The shared text-location selection helper also now uses
a redraw, not PageItem's content-change notification, for caret movement.
Native offscreen regressions cover source editing, draft/metadata ownership,
mouse and Tab/Return activation, locks and unchanged source-file bytes. Reader,
screen-reader and native Windows/Linux acceptance remain separate.

**GUI-13 — Character-style semantics.** Text & Styles offers named character
styles only Unmapped, Emphasis and Strong. A colour/font-only named style has
no explicit ordinary-text/span choice; Unmapped can block export, while the
other choices incorrectly imply semantic emphasis. Acceptance: provide a
neutral supported mapping with explicit CSS/appearance behavior, without
silently discarding the user's styling or mislabelling it as emphasis.

Local follow-up, 2 November 2026: added explicit Neutral (no emphasis), stored as
EpubSemantic=0 and exposed as 'plain' in Scripter. Unmapped/-1 remains distinct;
unknown mappings still fail closed. Supported visual CSS remains independently
opt-in and never embeds fonts. Native UI/inheritance/undo/reopen, both public
script exporters and malformed/legacy SLA cases now cover neutral mappings.
Plain/CSS proof EPUBs passed EPUBCheck without errors or warnings. Normal native
desktop, reader and screen-reader acceptance remain separate.

**GUI-14 — Repeated export setup.** SaveAsEpub reconstructs chapter splitting
at Heading 1, text appearance unchecked, cover disabled/empty and other
export-only edits from document defaults each time. Saved reading order and
explicitly saved style mappings are exceptions. Acceptance: reusable export
presets/last-used choices with clear document-versus-export ownership, so
reopening the dialog does not require repeatedly finding a cover and entering
its description. Do not make Cancel silently save document edits.

Local follow-up, 1 November 2026: successful exports now remember setup for the
current open document, including cover source/description, metadata, chapter
split, appearance and style overrides. Cancel or failed export retains the prior
successful setup; Reset Export Setup changes only the draft. Current document
metadata/style changes supersede stale remembered baselines. Automatically
generated publication IDs remain stable through Reset. Session data is not saved
to SLA and is discarded on document close; persistent named presets remain a
separate future enhancement. Dedicated and workspace regression coverage includes
document isolation, source changes, cancellation, no-overwrite races and reopen.

Local follow-up, 3 November 2026: a separate Presets section now provides named,
reusable chapter-split, appearance and exact-name style-mapping presets. Selecting
is inert; Apply changes the export draft only, leaving unmatched current styles
and all publication-specific fields alone. Explicit Save/Delete use application
preferences (normal preference-save lifecycle), survive document closure and are
not rolled back by export Cancel. Replacement/deletion default to No and require
confirmation. Titles, IDs, paths, covers, content and reading-order IDs are never
serialized into presets. Bounded/versioned JSON rejects malformed data without
overwriting it or blocking ordinary export. Native workflow and isolated real
preference-file round-trip tests accompany portable model coverage. This does
not implement font embedding, fixed layout or reader/accessibility acceptance.

**GUI-15 — Blank theme.** Preferences > User Interface displayed a blank Theme
combo and a separate Appearance = Auto. The theme constructor adds an empty
string for the default choice. Acceptance: show a meaningful System Default
label while preserving the stored default identity; explain widget theme,
colour appearance and icon set as distinct settings.

**GUI-16 — Product help.** Help prominently offers Scribus Manual, upstream
documentation/wiki/tutorial/releases and Quick Actions. It does not clearly
expose Apscribe-specific instructions for direct picture handles, Links,
Type/Paragraph controls, live preflight or EPUB setup. Acceptance: add a short
discoverable Apscribe workflow guide while retaining accurately labelled
upstream resources and credits.

**GUI-17 — Export completion.** After a successful `EpubExport::writeBook`,
SaveAsEpub closes without a completion message, output-location action or
validation summary; only failure gets a warning. Acceptance: unobtrusive
confirmation with file location and an optional user-invoked reader/open
action. Do not automatically import books into a syncing library.

Local follow-up, 1 November 2026: implemented a modeless saved-file receipt with
selectable path, explicit Open EPUB/Open Folder actions, validation/sync notices
and Close as the default keyboard action. Light/Dark and doubled-font offscreen
proofs caught and fixed wrapped-message clipping; tests intercept all desktop
open requests. Missing output/folder feedback and source-document-independent
lifetime have regression coverage. This addresses GUI-17 in source and automated
tests; normal native-desktop/reader acceptance remains separate. See the
export-completion entry in `doc/phase7-epub.md` for current build/test results.

#### Verification results and evidence

Fresh completed runs, without modifying tests or production source:

- **18/18 QtTest cases** passed in the toolbar/preferences/command-palette
  subset with Qt accessibility enabled, including setup/cleanup (2.896 s).
- **16/16 QtTest cases** passed in the file-dialog/image-manager/insertion/EPUB/
  preflight subset, including setup/cleanup (7.762 s). These are offscreen Mac
  assertions, not native Windows/Linux acceptance or seventeen GUI bug fixes.
- Fresh light offscreen captures were inspected at
  `../../output/gui-audit-2026-10-31/preflight.png` and
  `../../output/gui-audit-2026-10-31/epub-cover.png` relative to this directory.
  They show no obvious overlapping controls at their tested sizes. Native
  dark observations above are from the desktop session, not those light PNGs.
- Logs are in `../../output/gui-audit-2026-10-31/workspace-tests.log` and
  `../../output/gui-audit-2026-10-31/dialog-tests.log`. Counts include the
  separate processes' setup/cleanup; they are not 34 distinct manual workflows.

The first combined audit run did not complete. A two-second process sample
showed it waiting in macOS getcwd/open, called by QDir::currentPath during
QFileDialog construction, with cwd `/Users/appajiambarishadarbha/Documents`.
The exact offscreen audit process (PID 68478) was identified and terminated;
no normal user Apscribe process was targeted. The sample is
`/private/tmp/apscribe-gui-audit-stall.sample.txt`. Subsequent bounded subsets
used a copied known test preference directory and completed. Treat the first
stall as environment-sensitive evidence needing isolation, not an established
file-dialog deadlock or accessibility regression.

#### Remaining acceptance work and repair order

This is a broad GUI audit, not certification of every screen or feature.
Still required: native Light-mode visual comparison, clean and migrated
workspaces at laptop/small-window sizes, current Welcome/templates and splash
visual checks, physical canvas gestures, VoiceOver/keyboard-only workflows,
native Windows/Linux and high-DPI runs, print/PDF/data-merge dialogs, and
representative long-document responsiveness. Text/table/shape inspector
contexts have automated checks but were not all manually exercised here.
Anchored frame-lock/size-lock/aspect-lock action routing also needs a focused
parity audit; existing content-scale and drag tests do not certify every menu.
EPUB's per-keystroke synchronous refresh deserves a large-book latency test
before alleging or dismissing UI freezes.

Recommended batches: (1) reproduce and fix GUI-01/02 with imported-document
regressions; (2) inspector path, disclosure metadata, tab layout and restored
workspace cleanup; (3) About/disabled-action readability; (4) unified Links
and navigable preflight; (5) EPUB mappings, presets, completion and help.
Rebuild and verify each repair separately. This audit authorizes no merge,
release or automatic replacement of the user's installed application.

#### Real EPUB export attempt and additional crash finding

On the subsequent request to try EPUB export, the current 2.0.1 native app
already presented `Apscribe crashed due to Signal #11` when inspected. No
Export command was sent to that crashed session, and its alert was not
deliberately dismissed. **GUI-18, P1:** investigate native accessibility
selection stability. A two-second sample of that exact process (68347) shows
AppKit copying accessibility attributes through Qt Cocoa's
`QMacAccessibilityElement accessibilitySelectedChildren`, followed by
`_sigtramp` and Apscribe's crash handler. The sample also captures shutdown
cleanup; it is not a complete first-fault debugger report or proof that the
EPUB exporter or low-DPI warning caused the crash. Evidence:
`/private/tmp/apscribe-epub-live-crash-2026-10-31.sample.txt`.

A separate bounded, offscreen Scripter process imported the saved
`/Users/appajiambarishadarbha/Downloads/Balabhiramam.idml` (33 pages) and
attempted `exportEpubTextAndImages` to a fresh output filename. It returned
`unsupported-content`; **no EPUB was created**. This tests the saved IDML,
not any unsaved metadata/content in the crashed native session. Preflight
reported **46 errors and 2 warnings**: 43 inline images without alt text or an
explicit decorative role, cover frame `u111` without alt text/decorative role,
unsupported page object `u11c`, and missing contiguous reading-order ranks.
The two warnings concerned tabs and fixed line spacing. Low DPI was not one
of these EPUB blockers. IDML inspection identifies `u11c` as an Unassigned
filled/stroked Rectangle and `u111` as a GraphicType Rectangle; do not conflate
the separate page artwork with the linked cover-image frame.

No descriptions, decorative roles, order, exclusions or semantic mappings
were invented to force output. Those decisions and any later style-mapping
errors must be resolved explicitly before a faithful export. The diagnostic
process exited normally, without saving the IDML/SLA. Script and detailed log:
`../../output/balabhiramam-epub-attempt-2026-10-31/try_export.py` and
`../../output/balabhiramam-epub-attempt-2026-10-31/export.log`.

## EPUB font-selection controls (20 November 2026)

Native `epubfontpaneltests` uses the actual writer/FreeType/ZIP stack with
authored structural fonts. It covers explicit permission, matching faces,
rejection and reset, snapshot bytes, CSS/manifest, body/table/note face discovery,
keyboard access and synthetic Light/Dark/large-font geometry (11 internal
QtTest cases). `epub_font_dialog` exercises the installed app, shared preflight,
export, reopening and source nonmutation. The automatic EPUB workspace partition
includes this new function. `epub_responsive_dialog` now checks all seven export
sections with font controls enabled, including settled scroll geometry.

Local Mac results: initial full regression 104/106; both failures were the older
workflow test's six-section expectation. After updating it to verify all seven,
the 10-check corrective/focused run passed, including both failed checks and
the EPUB workspace partition. This is not represented as a second full run.
Portable checks passed 26/26 locally; accessibility-enabled offscreen subset
passed 7/7 internal cases. Existing 90-second workspace limits are unchanged.
Windows project/header registrations are covered by the portable contract, not
by a native Windows/Linux runtime result. Real-font, EPUBCheck-font-package,
reader, glyph-coverage and screen-reader acceptance remain open, as do Python
font-selection options. See `doc/phase7-epub.md` and the Phase 7 checklist.

The fresh local stage is `/private/tmp/apscribe-epub-2026-11-20-stage/Apscribe.app`.
For this Mac test harness, pass the staging parent to `CMAKE_INSTALL_PREFIX`,
not the app's Contents directory. No dependencies or application version were
changed; no GitHub workflow, commit, push or release was performed.

## EPUB Scripter font options (20 November 2026)

`epub_font_api` exercises the installed plugin's mixed preflight and both
exporters with strict, explicit per-call font permissions. It checks keyword
and positional compatibility, unchanged no-font results, malformed/restricted/
missing/oversize/mismatched files, unused/duplicate assets, exact package bytes,
fresh file revalidation, source preservation and SLA reopening. Authored
structural fonts have empty glyphs: these are API/package tests, not actual
typography, glyph-coverage or reader acceptance.

The final full Mac run passed **108/108** checks in 489.54 seconds. Local portable
checks passed **26/26** in 4.03 seconds. The earlier 107-check run had one core
workspace timeout at the unchanged 90-second bound, also seen on isolated retry.
The discovered core functions now run in deterministic core-a/core-b halves;
EPUB is still separate. Focused and full runs pass all **21 + 21 + 24 = 66**
functions, without dropping cases, data rows or lifecycle hooks, or increasing
the per-process limits. `workspacepartitiontests` checks disjoint completeness.
CLI guards reject unknown/duplicate partitions or extra QtTest options.
The local Linux filter includes all three groups and the new API test;
no remote workflow was run. The final rebuild has no remaining work.

F01 controls/permission is now verified in the checklist; real-font publication,
EPUBCheck, independent-reader, glyph-coverage/Indic-RTL, screen-reader and native
platform acceptance remain open. Version 2.0.1 and dependencies are unchanged.
See `doc/phase7-epub.md` for full scope, logs and suggested later commits.
No commit, push, release, installed-app replacement or GitHub update occurred.

## Opt-in real-font EPUB acceptance (20 November 2026)

`epub_real_fonts` is a separate, opt-in acceptance test using the shared
production writer and actual Source Serif 4 outlines. Ordinary builds do not
download, install or bundle fonts, run a skipped real-font test, or acquire an
EPUBCheck runtime. The test is registered only when the explicit CMake cache
path `APSCRIBE_EPUB_REAL_FONT_DIR` is set. Missing/altered assets or licence are
test failures, not skips. This does not alter the app's font-discovery policy.

Prepare an external directory using these upstream files at **commit
80d3f8894c09c937bebfa9011247d2e1c79fd6f4** of
[Source Serif](https://github.com/adobe-fonts/source-serif/tree/80d3f8894c09c937bebfa9011247d2e1c79fd6f4):

- `LICENSE.md` (the complete Adobe copyright and SIL OFL 1.1 notice).
- `TTF/SourceSerif4-{Regular,Bold,It,BoldIt}.ttf` (four separate files).
- `OTF/SourceSerif4-{Regular,Bold,It,BoldIt}.otf` (four separate files).

Keep that exact layout. The native test pins/checks all nine SHA-256 values;
do not substitute local system fonts, rewrite names or use variable instances.
The upstream licence permits embedding subject to its conditions; each generated
proof includes the **entire unchanged copyright/licence text** in a human-readable
Font licence spine chapter, as well as preserving the original full font bytes.
This fixture's reviewed licence is not a grant for other fonts or distributions.

Using an already configured test build, for example on Mac/Linux:

```sh
cmake -S . -B /absolute/test-build -DAPSCRIBE_EPUB_REAL_FONT_DIR=/absolute/prepared-fonts
cmake --build /absolute/test-build --target epubrealfonttests --parallel 4
ctest --test-dir /absolute/test-build -R '^epub_real_fonts$' --output-on-failure
```

Keep the platform's normal Qt/dependency/staging options when configuring a new
build; the commands above do not replace them. Windows uses the same option with
an absolute native path and its existing generator/configuration. No native
Windows/Linux run is implied by this cross-platform CMake source.
To stop registering the opt-in test, reconfigure with
`-DAPSCRIBE_EPUB_REAL_FONT_DIR=`. The default suite has no external-font dependency.

The test prints `REAL_FONT_PROOF_DIRECTORY` and creates a **new unique** directory
under `scribus/tests/output-epub_real_fonts` for every invocation. It never
overwrites a prior proof. Since 21 November, each publication also gets a fresh
UUID and a title containing the printed `REAL_FONT_READER_RUN` label. Receipts
record the identifier/title alongside hashes. This prevents a newly generated
proof from sharing the identity of an earlier reader-library entry; the real
writer emits the metadata, with no ZIP rewriting. Retained TTF, OpenType-CFF and mixed-format packages
exercise all four face bindings in body/table content and a footnote. Tests
compare exact original ZIP payloads, source bytes, CSS, manifest, sample charmap,
notices and no-overwrite behavior; JSON receipts record hashes, not private paths.
Real outlines and sample codepoints do not prove shaping or reader appearance.

For external validation, download the official
[EPUBCheck 5.4.0 release](https://github.com/w3c/epubcheck/releases/tag/v5.4.0),
verify its ZIP SHA-256
`33350c61038e71dfb3d45a76aed04bf5481e6d5500cb780f6e98db8bbd15a28c`,
retain its licence/notices and use an existing compatible Java runtime:

```sh
java -jar /absolute/epubcheck-5.4.0/epubcheck.jar /absolute/proof.epub --json /absolute/proof.epubcheck.json
```

The local 20 November proof set passes all three cases and EPUBCheck with zero
errors/warnings. The durable [acceptance record](../doc/epub-real-font-acceptance-2026-11-20.json)
identifies the exact packages, validator and scope. Independent reader tests,
real-font GUI/document-adapter workflows, glyph fallback, Indic/RTL and final
platform/accessibility acceptance remain open; F02 is not yet complete.

On 21 November, run `90f85428` passed the focused native test (1/1, 0.89 seconds)
and all three packages passed EPUBCheck 5.4.0 with zero findings. Apple Books
9.0 (6655) imported and opened all three. The first-page four-style samples
were readable; TTF/mixed page turns showed table continuation and the licence
chapter. This is a limited smoke review, **not** proof of embedded-face identity,
working footnote/backlink interaction, contents navigation, reader-setting
changes or a second independent engine. The TTF note click was inconclusive
and the appearance panel could not be inspected. The durable
[reader record](../doc/epub-reader-acceptance-2026-11-21.json) lists exact hashes,
observations and outstanding checks. No reader preferences were deliberately
changed; the three approved synthetic books remain in the library and may sync.

Follow-up, 22 November: the writer now emits Apple's documented EPUB 3
`ibooks:specified-fonts` metadata and vocabulary prefix **only with embedded
font assets**. Explicit tests cover both appearance-on/no-font and default
no-font absence. Real TTF/CFF/mixed packages retain their original bytes and
pass EPUBCheck. In Books 9.0 (6655), the fresh proofs show changed original-font
rendering; the TTF book's Font setting explicitly reads Original. Applying
Avenir Next visibly changes the preview/book; restoring Original restores the
serif appearance. Dark/Light was also checked and restored; font size unchanged.

One footnote popup with the expected styled text and visible backlink was
observed, and Escape returned to the same reference spread. Direct backlink
activation and repeatable keyboard navigation remain **unverified**, not failed
exporter requirements silently waived. Books exposes no popup children to this
automation surface. A separate attempted local-browser check was policy-blocked
and no workaround was used. See the exact-package
[22 November reader record](../doc/epub-reader-acceptance-2026-11-22.json).
This is not a second independent EPUB engine or screen-reader acceptance.

Second-reader follow-up, 22 November: after explicit approval, temporary official
Thorium Desktop 3.5.1 arm64 (Readium Desktop/Electron) was verified by release
digest, app signature and normal notarized execution assessment. Only the exact
OTF proof was imported. From the opened book, **Tab → Return** uses Skip to content,
then **Tab → Return** focuses/activates call 1. Inside its popup, **Tab → Return**
follows the backlink. **Three consecutive cycles** returned to the same source
page with call focus restored; **two Escape dismissals** and reopening after
Escape also passed. There were no content clicks or preference changes.
The [Thorium record](../doc/epub-thorium-keyboard-acceptance-2026-11-22.json)
contains exact identities, observed focus/targets and limitations. This is a
passed sample keyboard subcheck and a second implementation, not full two-engine
content/mode, screen-reader or native Windows/Linux acceptance. No production
code changed or regression/EPUBCheck rerun was claimed in this reader-only slice.

Expanded Thorium follow-up (22 November, E18): the new
[matrix record](../doc/epub-thorium-matrix-2026-11-22.json) covers ten additional
exact synthetic packages: TTF/mixed face-table-note samples, rich notes/endnotes
and nested lists, depth-3 contents/chapter/history navigation, PNG cover, cropped
inline/caption/above-line images, coloured SVG rectangles and a merged two-tier
header table. Approved 150% Sans/Night settings were tested, then
Original/100%/Neutral/customisation-off restored and explicitly confirmed.
Existing tests `epub_anchored_tables`, `epub_inline_images` and
`epub_anchored_rectangles` plus setup pass **4/4 in 16.42s**; all ten exact packages
pass EPUBCheck 5.4.0 with zero messages. These are fresh targeted runs, not a full
suite rerun. No production source/dependency/version or GitHub changes.

The checklist generator now accepts optional `readerChecks` with unique `THR-NN`
IDs. Its **10/12** sample subchecks are separate from the unchanged **15/44** phase
gates, including in counters/sign-off; personal-review imports may still contain
the older phase-only ID set. Completed checks require dated evidence as before.
Specialist Indic/RTL/assistive-technology and fixed-layout reader acceptance are
not ticked. Verify generated documents with
`node ci/render-epub-checklist.mjs --check`.

## Opt-in Telugu/Arabic reader and VoiceOver proofs (22 November)

### Image-description language regression (25 November)

`epub_image_language` exercises the real Scripter plugin and production export,
not a rewritten EPUB. It checks image-local language for ordinary, inline and
above-line images, English caption/story inheritance, decorative images, invalid
tags/types, clearing, source/anchor nonmutation and SLA save/reopen. Set
`APSCRIBE_EPUB_ALT_LANGUAGE_PROOF` to an absolute **new** `.epub` path to retain
the reopened proof and its unique publication receipt; never reuse an existing
output. The ordinary test run cleans its own generated fixture directory.

Authoring: use **Description language** in the selected image's Properties,
or the column with the same name in **EPUB Image Descriptions and Roles**.
`te` labels a Telugu description within an English book; blank inherits the
publication language. Bulk edits validate all changed rows before one undoable
save. Existing descriptions/roles and unchanged rows are preserved. The Python
equivalent is `scribus.setEpubImageAltLanguage(frameName, "te")`; passing `""`
clears the override. Syntax is bounded BCP 47, not a language-registry lookup.

Matching `lang`/`xml:lang` occur only on meaningful image elements. Story, caption,
file links, native layout and decorative-image behaviour are not relabelled.
This labels the **whole description**; it neither translates text nor assigns
different languages to individual words inside one alt attribute. A file-only
custom cover's description is separate from the page-image metadata path.

The exact proof and actual user-confirmed Thorium/VoiceOver pronunciation result
are in [the 25 November record](../doc/epub-alt-language-2026-11-25.json).
Writer/model tests cover language validation and propagation, while workspace
tests cover bulk-review cancellation/commit and undo/redo. Current platform and
full-regression results belong to that record, not an inferred cross-platform pass.

`APSCRIBE_EPUB_SCRIPT_FONT_DIR` optionally enables `epubscriptreadertests` and
CTest `epub_script_reader_proofs`. Ordinary builds do not download/install fonts
or silently claim skipped script acceptance. Prepare an external directory with:

```
telugu/NotoSansTelugu-Regular.ttf
telugu/OFL.txt
arabic/NotoNaskhArabic-Regular.ttf
arabic/OFL.txt
```

Use the unchanged static files and complete root OFL notices from the official
[Noto Sans Telugu 2.005 release](https://github.com/notofonts/telugu/releases/tag/NotoSansTelugu-v2.005)
(`NotoSansTelugu/googlefonts/ttf/NotoSansTelugu-Regular.ttf`) and
[Noto Naskh Arabic 2.021 release](https://github.com/notofonts/arabic/releases/tag/NotoNaskhArabic-v2.021)
(`NotoNaskhArabic/full/ttf/NotoNaskhArabic-Regular.ttf`). The test pins font/licence
SHA-256 values; the evidence record also pins downloaded archives. Arabic's archive
matches the official release API digest; Telugu's API supplies no digest, so its
recorded hash pins the downloaded official artifact, not an upstream attestation.
No font binaries are added to the repository or installed into system/user fonts.

Configure `-DAPSCRIBE_EPUB_SCRIPT_FONT_DIR=/absolute/prepared/path`, build target
`epubscriptreadertests`, then run
`ctest --test-dir /absolute/build -R '^epub_script_reader_proofs$' --output-on-failure`.
The same opt-in CMake code uses existing Qt/FreeType/ZIP/ICU dependencies on each
platform; only macOS execution is verified here. Each run retains uniquely
identified books and JSON receipts under `scribus/tests/output-epub_script_reader`.
The production writer preserves original font bytes, GSUB/GPOS resources,
ZWJ/ZWNJ text, block direction, footnote and full human-readable licence text;
font/source nonmutation and no-overwrite guards are asserted. GSUB/GPOS presence
and scalar coverage are not shaping correctness or native document-adapter tests.

Actual reader/speech outcomes, exact imported book hashes and user-reported
VoiceOver results live in
[the Indic/screen-reader record](../doc/epub-indic-screenreader-2026-11-22.json).
User approves the named Telugu and Arabic visual/speech/note-return samples.
The English-labelled mixed-image proof's Telugu alt pronunciation is not thereby
certified. No TTS button or accessibility-tree extraction is substituted for an
actual screen-reader report. Checklist subchecks remain separate from phase gates.

## EPUB character-map and fallback warnings (20 November 2026)

Selected font snapshots now get bounded, non-blocking Unicode character-map
inspection through the same FreeType/Qt path on all platforms. Mixed preflight
returns `font-missing-glyphs`, `font-reader-fallback` and
`font-coverage-incomplete` as **warnings**, not export errors. The in-app export
report uses those same findings; successful Python export details include them
too. The default no-font export behavior/result shape is unchanged.

Diagnostics name the family/400-or-700/normal-or-italic binding and up to eight
missing codepoints (for example `U+0C15`), deduplicated across body/table/note
runs. Unembedded-face warnings include up to eight face examples. There is no
system-font scan or promise that reader fallback will succeed. Users can select
an eligible, permitted matching font with the needed characters, adjust their
authored face choices, or explicitly export and review the reader's fallback.
Do not rewrite font flags, source fonts or document text to silence a warning.

The shared inspector selects a Unicode charmap explicitly. Unsupported maps
report incomplete inspection, not all characters missing or covered. Surrogate
pairs are single scalars; repeated missing characters are counted once per
face. Controls, format/joiner characters and the U+FE00–FE0F / U+E0100–E01EF
selector ranges are not treated as independent glyphs. These sequences and other
default-ignorable/variation cases still require shaping/reader review.
Uppercase transformations and small-caps runs are not certified by looking only
at their source text: they report incomplete inspection. At 1,048,576 scanned
scalars or 16,384 distinct scalars per selected face, remaining work is explicitly
unverified; examples remain bounded. No-warning results certify neither complete
glyph coverage nor shaping, variation sequences, generated labels or reader
appearance. See the [FreeType mapping reference](https://freetype.org/freetype2/docs/reference/ft2-character_mapping.html)
and [CSS font fallback model](https://www.w3.org/TR/css-fonts-4/).

`epubexporttests` covers missing/repeated/supplementary characters, body/table/
note traversal, format characters, missing face, transformed text, both bounds,
invalid assets and absent Unicode charmap. `epub_font_api` verifies structured
non-blocking preflight plus both successful export receipts and unchanged source/
SLA state through the installed plugin. `epub_real_fonts` verifies no false
missing-character warning for all four real Source Serif faces in TTF/CFF/mixed
proofs, and a deliberate Telugu character gap. Neither test installs fonts.
Reader and specialist Indic/RTL acceptance remain separate open gates.

These findings are per-face publication summaries, not source-paragraph
navigation or a complete Unicode default-ignorable/variation-sequence model.
F03 stays partial until the broader face/fallback and authoring matrix is
verified. No new missing-character warning changes native text or print output.

Final local results for this slice: **109/109** whole-app CTest checks in
502.34 seconds; **26/26** portable checks on Mac in 3.06 seconds; three regenerated
real-font packages pass EPUBCheck 5.4.0 with zero findings. Workspace groups
remain below their unchanged 90-second limits. The final build has no work
remaining. These results do not replace independent-reader, normal native GUI,
Windows/Linux or specialist shaping/screen-reader acceptance. Detailed logs,
scope and suggested later commits are in `doc/phase7-epub.md`; no GitHub change
or installed-app/font replacement was made.

## Unicode default-ignorable coverage correction (20 November 2026)

The font coverage inspector now uses ICU's versioned
`UCHAR_DEFAULT_IGNORABLE_CODE_POINT` property rather than a blanket Qt `Cf`
category test and two hard-coded selector ranges. This supersedes the previous
partial classification, not its outstanding reader/shaping acceptance gates.
ICU is already required by the application; no new package was installed or
upgraded. The application include path and three writer-based test targets now
explicitly use the existing ICU headers/library. Existing MSVC main projects
already list ICU include/library dependencies; this is not a native Windows run.

This fixes false missing-glyph reports for characters such as U+034F and
Mongolian variation selectors, and avoids silently ignoring visible format
characters such as U+0600. Default-ignorable text is **preserved unchanged** in
source and XHTML. It produces an advisory `font-sequence-review` warning naming
the face and up to eight examples, instead of an independent missing-glyph
count. Shaping, joining, bidi, variation and other layout effects still need
reader review; this does not implement or certify sequence rendering.
Characters which are not default-ignorable—including visible format characters,
ordinary spaces and actual combining marks—retain the existing glyph checks.
The scan/example bounds, asset restrictions, permission policy, default no-font
behavior and non-blocking warning policy are unchanged.

`epubexporttests` tests representative classes, the full Unicode scalar space
against the runtime ICU property (4,174 default-ignorable scalars on this Mac),
bounded examples, visible-format/combining-mark counterexamples and exact
control/font preservation in the resulting EPUB. `epub_font_api` checks native
preflight and both exporters with real supplementary/control text, warning
severity/counts, unchanged font bytes and XML/source preservation.
`epub_font_dialog` now explicitly asserts the missing-glyph finding is visible
and Export remains enabled. These tests are not reader/Indic-RTL acceptance.

Primary references: [Unicode UAX #44](https://www.unicode.org/reports/tr44/),
[Unicode display guidance](https://www.unicode.org/versions/Unicode17.0.0/core-spec/chapter-5/)
and [ICU binary property API](https://unicode-org.github.io/icu-docs/apidoc/released/icu4c/uchar_8h.html).
The runtime's existing Unicode data version governs classification; no local
property database or hand-copied range table is introduced. See the Phase 7
journal/checklist for results and remaining independent-reader/platform gates.

Final local results: 44/44 Phase 7/setup checks in 139.33 seconds; 6/6 additional
inspector/core workspace/shaping/anchored-object/setup checks in 80.30 seconds;
26/26 portable checks on Mac in 1.50 seconds. Setup overlaps between runs; these
are not a new whole-app 109-check run or 50 unique checks. Three fresh real-font
samples passed EPUBCheck 5.4.0 without findings. Final build has no work remaining
and scoped review/checklist consistency pass. Version 2.0.1, existing dependencies
and the user's installed app/documents/fonts are unchanged; no GitHub publication.

## Run-local variation-mapping diagnostics (21 November 2026)

Selected font snapshots now use FreeType's existing format-14 lookup for
adjacent VS1–VS256 pairs within one text run (U+FE00–FE0F and U+E0100–E01EF).
`font-variation-mapping` is advisory when no nonzero, in-range explicit mapping
is found. It does **not** say the text is invalid or that a reader cannot use
its ordinary glyph, shaping or fallback. `font-variation-context` requests review
when a generic selector has no adjacent eligible base in that run, including
style/font boundaries, preceding controls or repeated selectors. No context is
carried between paragraphs, cells or notes, nor guessed across styled runs.
Mongolian/contextual selectors remain under the general sequence-review policy.

An explicit default/non-default mapping prevents a false ordinary-base missing
warning for that specific pair; a genuinely ordinary occurrence of the base
still gets its ordinary glyph check. Both lookahead and selector processing use
one bounded cache (4,096 distinct pairs per selected face). Reaching it produces
incomplete inspection rather than a coverage claim. Existing 1M-scalar / 16,384
ordinary-scalar bounds, eight-example limits, permissions and no-font defaults
remain. The generic `font-sequence-review` warning stays even for declared pairs:
a font table is not Unicode sequence-validity or reader/rendering certification.

Authored structural fixtures add three empty glyphs and format-12/14 tables:
default, non-default, BMP and supplementary pairs. They are neither installed
fonts nor real typography proofs. Tests verify ordinary-base independence,
duplicate/bounded pair reports, run/control/cell/note boundaries, unchanged bytes
and the new pair bound. Installed Scripter tests check both advisory codes and
successful text/mixed exports with unchanged sequence text. Real-font workflows,
all previous Unicode classification cases and the dialog's enabled Export
assertion remain covered. Primary references:
[FreeType variation API](https://freetype.org/freetype2/docs/reference/ft2-glyph_variants.html)
and [OpenType cmap specification](https://learn.microsoft.com/en-us/typography/opentype/spec/cmap#format-14-unicode-variation-sequences).
No new dependency, automatic fallback or source edit is introduced.

Final local results: 44/44 Phase 7/setup checks in 128.31 seconds; 6/6 additional
workspace/shaping/inspector/anchored-object/setup checks in 76.02 seconds; 26/26
portable checks on Mac in 1.73 seconds. Setup overlaps between suites, so this
is not 50 unique checks or a new whole-app run. Three fresh real-font samples
pass EPUBCheck 5.4.0 with zero findings. Final build/review/checklist consistency
pass. Positive variation tables remain authored empty-glyph fixtures, not reader
or real-font variation-rendering approval. Everything stays local; F03 remains
partial and no installed app/font/document or GitHub state changed.

## Inline Fonts preflight findings (21 November 2026)

The EPUB Fonts page now has a visually grouped Font checks summary and
keyboard-expandable details. The export controller forwards the already computed
font-prefixed warnings and asset error; expansion never runs another coverage
scan or reads a file. This is the same preflight result, not a second validator.
It does not change which findings block export.

States distinguish appearance disabled, extraction unavailable, no snapshots,
refresh required, actual error/warning counts and no current font-specific
findings. A no-findings message explicitly leaves reader appearance/fallback/
shaping unverified. Source/selection changes invalidate cached text immediately;
disabling appearance or clearing fonts hides/collapses it. Normal same-source
refresh preserves the user's disclosure choice. An inactive source document
also disables the old panel context; old findings are not left visible.

Details are read-only plain text, not HTML or links. A size-to-document text view
wraps long tokens at character boundaries and grows within the page's existing
scroll area. It has no inner scrolling; tests assert the entire document fits
its viewport and rendered line widths fit, rather than merely hiding scrollbars.
Keyboard focus and Select All preserve the exact cached Unicode text. Errors
stay errors, warnings stay advisory, and snapshots/permissions remain export-only.

The initial fixed-height standalone panel test exposed compressed text at large
fonts. A first label-based implementation also clipped very long unbroken font
names despite fitting widget rectangles. Those results are not counted as
visual acceptance. The final tests use the actual scrolling-container contract
and check wrapped-label height, full document/line geometry, reachability of the
bottom actions, Light/Dark and normal/doubled fonts, cache invalidation and plain
text safety. The native offscreen export test verifies the summary/details are
fed from preflight and warnings leave Export enabled. Screenshots were reviewed
for the final wrapping behavior, not used as native desktop/reader approval.

The first final Phase 7 run passed 43/44; the EPUB aggregate exposed an old
unnamed text-editor lookup now selecting the new details view. It was corrected
to the existing named preflight browser, preserving every warning/nonmutation
assertion. Final corrected results: **44/44** Phase 7/setup in 140.34 seconds;
**6/6** related workspace/inspector/shaping/anchored-object/setup in 119.21
seconds; **26/26** portable on Mac in 1.64 seconds. Setup overlaps, not 50 unique
tests or a new whole-app run. Final build/review/checklist consistency pass.
The package writer is unchanged; EPUBCheck/readers were not rerun for this UI
slice. Native platform, screen-reader and reader acceptance remain open.

## Native real-font EPUB workflow (27 November 2026)

With the existing explicit `APSCRIBE_EPUB_REAL_FONT_DIR` fixture option,
`epub_real_font_workflow` now runs the initialized application and its actual
export dialog. It registers the prepared Source Serif 4 TTF faces in that test
process only; no OS font installation or user font-path preference is changed.
The three data rows embed TTF, OpenType-CFF and mixed-format snapshots. Supplying
the existing `APSCRIBE_EPUB_SCRIPT_FONT_DIR` additionally runs pinned Noto Sans
Telugu and Noto Naskh Arabic native/GUI rows. Missing/corrupt configured fixtures
fail assertions rather than becoming skipped acceptance. Existing real-font and
script-reader tests verify the source hashes and licences independently.

Each workflow covers actual face bindings in body, anchored semantic table and
live native note text; full readable licence notices; explicit GUI permission;
bounded missing-character/source-location warnings; deliberate missing-face
fallback and wrong-face rejection; unchanged styled text/geometry/font files;
no-overwrite safety; and export after native SLA save/reopen. The TTF row also
follows the real report's guarded font-warning source action. Its test-owned
proofs are retained under `output-epub_real_workflow`, not installed or released.

```sh
cmake --build /path/to/build --parallel 4
ctest --test-dir /path/to/build \
  -R '^(epubexporttests|epub_real_fonts|epub_script_reader_proofs|epub_real_font_workflow|epub_font_api|epub_font_dialog|epub_source_navigation)$' \
  --output-on-failure
```

Font inspection joins adjacent runs only when their full appearance and text
position are compatible. It flushes at font/style/position, object, paragraph,
cell and note boundaries; its existing scalar/face/pair/example limits remain.
U+2028 exports as an XHTML line break and no longer triggers a false missing
glyph warning. Font findings can carry one bounded native source sample,
including a table owner or a live note position; unmatchable/aggregate findings
remain document-wide. This is not a full occurrence list or shaping certificate.

The exact package/validator/reader results and current regression totals are in
[the F02/F03 evidence record](../doc/epub-font-workflow-2026-11-27.json).
Static 400/700 normal/italic full-face support retains existing permission and
unsupported-format restrictions. No variable/collection support, subsetting,
obfuscation or automatic native font replacement is implied. Mac tests and two
Mac reader implementations do not certify native Windows/Linux; those phase
gates remain separate. All changes stay local.
