# Apscribe — Phase 7 EPUB checklist

**Phase status: IN PROGRESS — not complete**

Updated: 2026-12-13 · App: 2.0.1 · Verified checkpoints: 27/44.

[Open the clickable checklist](PHASE_7_EPUB_CHECKLIST.html). Browser ticks are personal cross-checks, not technical verification or phase sign-off.

This generated document is maintained from [the verification record](PHASE_7_EPUB_CHECKLIST.json). Edit that record and run `node ci/render-epub-checklist.mjs`; do not independently edit these generated ticks.

Checkpoint counts are not estimates of development effort. Checked items are complete only for their stated scope; all partial/pending items remain unchecked.

The HTML separately shows technically verified entries and your saved personal ticks. A saved unchecked tick can override the default for an entry that is now verified; this does not undo implementation or testing. Entry totals include overlapping phase gates, reader samples and slices, not an overall completion percentage.

## Update and completion rules

- This file is the authoritative verification record. Generate the clickable HTML and Markdown with node ci/render-epub-checklist.mjs.
- Keep stable item IDs. After each implementation slice, update the relevant status, verification date and evidence, then regenerate both documents.
- Only complete means verified for the exact scope stated. Partial items stay unticked. Code existing, a manual tick or one passing sample is not sufficient evidence.
- A regression reopens its item. Do not remove requirements or replace them with limitations merely to finish the phase; scope changes must be explicit and agreed with the user.
- Announce Phase 7 — EPUB is complete only after every required checkpoint and final review is verified and declaredComplete is set to true.
- Browser ticks are personal cross-checks, not edits to this verification record. They cannot change phase-completion status.
- Keep implementation local until phase review/publication instructions permit GitHub updates. Creating this checklist does not publish or release anything.

## 1. Implemented reflowable baseline

- [x] **P7-B01 — Reflowable EPUB 3.3 package writer** — Verified 2026-11-03

  Acceptance/scope: Supported content writes EPUB packaging, XHTML, manifest and navigation; automated rejection/no-overwrite tests pass. This is not fixed layout or universal EPUB conformance certification.

  Evidence: E01, E03.

  CTest: `epubexporttests`.

- [x] **P7-B02 — Natural/custom reading order and continuous linked stories** — Verified 2026-11-03

  Acceptance/scope: Natural page ordering is available without saved ranks; valid custom ordering overrides it. Linked stories and anchors remain continuous. Invalid/partial custom ranks are rejected.

  Evidence: E01, E03.

  CTest: `epubreadingordertests`, `epub_mixed_reading_order`, `epub_order_undo`.

- [x] **P7-B03 — Paragraph/character semantics, including Neutral** — Verified 2026-11-03

  Acceptance/scope: Supported body/headings and Plain/Emphasis/Strong mappings persist with inheritance and undo; Body Paragraph defaults are recognized. Unknown named styles are not silently guessed.

  Evidence: E01, E03.

  CTest: `epub_style_mappings`, `epub_neutral_character_mapping`, `body_paragraph_default`.

- [x] **P7-B04 — Supported text formatting and bounded nested lists** — Verified 2026-11-03

  Acceptance/scope: Supported optional CSS, Unicode bullets and local decimal/Roman/alphabetic list semantics work within documented bounds. This does not mean all print typography is reproduced.

  Evidence: E01, E03.

  CTest: `epubexporttests`, `epubreadingordertests`, `epub_nested_numbering`, `epub_bullets`.

- [x] **P7-B05 — Supported links, references, notes and variable snapshots** — Verified 2026-11-03

  Acceptance/scope: Supported safe external links, internal targets, native notes and whitelisted variable snapshots are retained. Print-page fields/running headers are not presented as dynamic reader-page fields.

  Evidence: E01, E03.

  CTest: `epub_links`, `epub_references`, `epub_notes`, `epub_native_variables`.

- [x] **P7-B06 — Linked PNG/JPEG images and basic image authoring** — Verified 2026-11-03

  Acceptance/scope: Supported independent/inline/above-line images, relative widths, captions and bounded explicit crops work. Optional descriptions, filename fallback and explicit decorative roles are available; missing descriptions alone do not block export.

  Evidence: E01, E03.

  CTest: `epub_inline_images`, `epub_image_frame_preflight`, `epubexporttests`.

- [x] **P7-B07 — Plain coloured rectangles as vector artwork** — Verified 2026-11-03

  Acceptance/scope: Supported independent/anchored plain rectangles retain solid fill, shade, opacity, border and proportions as SVG. Zero-width borders remain absent. Arbitrary shapes/effects are not included in this completed scope.

  Evidence: E01, E03.

  CTest: `epub_anchored_rectangles`, `epubexporttests`.

- [x] **P7-B08 — Supported semantic anchored tables** — Verified 2026-11-03

  Acceptance/scope: Supported inline/above-line tables retain semantic rows/cells, supported spans, column-header associations, text direction and mapped text. Broad print borders/fills/padding are a separate open item.

  Evidence: E01, E03.

  CTest: `epub_anchored_tables`, `epubexporttests`.

- [x] **P7-B09 — Precomposed cover, publication metadata and chapter splitting** — Verified 2026-11-03

  Acceptance/scope: Supported PNG/JPEG covers, publication fields and heading-based chapter splitting are export settings with preflight. No forced flattening of source cover artwork is required.

  Evidence: E01, E03.

  CTest: `epub_cover`, `epub_chapter_plan`, `epub_publication_dialog`.

- [x] **P7-B10 — Python Scripter EPUB export/preflight APIs** — Verified 2026-11-03

  Acceptance/scope: Existing supported text-only/mixed export, mapping and preflight APIs have installed-application tests. No new fixed-layout API is implied.

  Evidence: E01, E03.

  CTest: `epub_style_mappings`, `epub_mixed_reading_order`.

- [x] **P7-B11 — Live preflight and actionable export report** — Verified 2026-11-03

  Acceptance/scope: Status/report navigation and supported page/frame/text locations work; stale targets are guarded. Go to Source permits editing and a resumable temporary export draft.

  Evidence: E01, E03.

  CTest: `live_preflight`, `preflight_navigation`, `epub_source_navigation`.

- [x] **P7-B12 — Session setup, reset and explicit export completion receipt** — Verified 2026-11-03

  Acceptance/scope: Successful per-document setup is remembered, Reset/Cancel ownership is defined, and saved-file actions are explicit. No reader library is opened automatically; exports do not overwrite an existing destination silently.

  Evidence: E01, E03.

  CTest: `epub_session_setup`, `epubexportresultdialogtests`, `epub_workflow_dialog`.

- [x] **P7-B13 — Reusable named export presets** — Verified 2026-11-03

  Acceptance/scope: Explicit Apply/Save/Delete and exact-name mapping reuse work with normal preference persistence. Publication identity, paths, covers and document content are excluded; malformed presets are not silently overwritten.

  Evidence: E01, E03.

  CTest: `epubexportpresetstests`, `epub_export_presets`.

- [x] **P7-B14 — Responsive export sections and keyboard scrolling** — Verified 2026-11-03

  Acceptance/scope: Recorded offscreen Light/Dark, normal/doubled-font and small-window checks pass, with footer actions visible and no nested style-list scroller. Normal native desktop acceptance remains open below.

  Evidence: E01, E02.

  CTest: `epub_responsive_dialog`, `workspace_verification`, `workspace_verification_epub`.

## 2. Font embedding — supported static-face workflow

- [x] **P7-F01 — Embedding controls and permission policy** — Verified 2026-11-20

  Acceptance/scope: Provide explicit font selection, permission restrictions and clear unembedded/fallback handling. Technical flags alone must not be represented as proof of a licence grant.

  Progress: Explicit export-dialog selection and Python per-call options are locally verified for supported standalone static font faces. Matching snapshots, permission restrictions, fallback status, removal/reset and shared preflight are tested. No automatic font selection or remembered permission; technical flags are not a licence grant. Broader actual-face, glyph-coverage, reader and platform acceptance remain in their separate checkpoints below.

  Evidence: E05, E06, E07.

  CTest: `epubfonttests`, `epubexporttests`, `epubfontpaneltests`, `epub_font_dialog`, `epub_font_api`, `epub_responsive_dialog`, `workspace_verification_epub`.

- [x] **P7-F02 — Correct EPUB font resources and CSS** — Verified 2026-11-27

  Acceptance/scope: Package approved faces with correct manifest/media/CSS references, deterministic resource names and no unrelated/private font files.

  Progress: Verified permitted static full-face TTF/OpenType-CFF snapshots through the actual initialized application export dialog, not only the neutral writer. Five native workflows cover four Source Serif faces in TTF/CFF/mixed plus pinned Telugu/Arabic, body/table/live-note bindings and full readable licences. Exactly selected original payloads, deterministic font-N resources, manifest/media/CSS references, Apple specified-fonts and no unrelated/private paths are checked. Ten exact GUI/SLA-reopened packages pass EPUBCheck; native mixed proof visibly reviewed in Books and Thorium. Full Mac 117/117 and local portable 26/26 pass. Broader reader/content/platform and fixed-layout acceptance remain their separate gates; no per-glyph engine tracing or arbitrary-font certification.

  Evidence: E05, E06, E07, E08, E13, E14, E18, E19, E29.

  CTest: `epubexporttests`, `epubfontpaneltests`, `epub_font_dialog`, `epub_font_api`, `epub_real_fonts`, `epub_real_font_workflow`, `epub_script_reader_proofs`.

- [x] **P7-F03 — Face selection, character coverage and nonmutation** — Verified 2026-11-27

  Acceptance/scope: Handle actual family/weight/style faces, missing glyphs and fallback predictably without changing native document fonts or print layout.

  Progress: Verified supported standalone static 400/700 normal/italic face selection, explicit missing-character/unembedded-face/incomplete/sequence warnings and wrong/restricted/unsupported-face rejection. Compatible adjacent text runs now share bounded variation checks while style/position/object/paragraph/cell/note boundaries remain explicit; U+2028 no longer falsely needs a glyph. One bounded matching body/note/table source sample and actual guarded report navigation are tested. Five real native/GUI workflows preserve styled text, frame geometry, native/export font bytes and modified state, plus SLA reopen; existing Python and panel safety tests pass in full Mac 117/117. Native mixed-face Books/Thorium and te/ar Thorium samples support this contract. Maps do not certify arbitrary shaping, sequence validity, generated/transformed text or actual reader fallback; native platform/final reader gates remain separate and open.

  Evidence: E07, E08, E09, E10, E11, E12, E18, E19, E29.

  CTest: `epubexporttests`, `epub_real_fonts`, `epub_font_api`, `epub_font_dialog`, `epubfontpaneltests`, `epub_responsive_dialog`, `epub_real_font_workflow`, `epub_source_navigation`, `epub_script_reader_proofs`.

- [x] **P7-F04 — Embedded-font proof for Telugu/Indic and RTL** — Verified 2026-11-22

  Acceptance/scope: Verify shaping resources and reader output for permitted embedded fonts. If subsetting or obfuscation is offered, test it separately; do not break conjuncts/marks or use an unverified licence assumption.

  Progress: Named Noto Sans Telugu 2.005 / Noto Naskh Arabic 2.021 Regular full-font samples: pinned original payloads/licences and shaping tables preserved; exact reader books/controls/direction checked, EPUBCheck zero findings, user approves visual conjunct/marks and Arabic joining/bidi. Book-level te/ar VoiceOver reading and note return approved. No subsetting/obfuscation offered in this proof. Bounded Mac/two-font acceptance, not every Indic/RTL font/script or native document adapter; mixed-language alt speech remains separate.

  Evidence: E19.

  CTest: `epub_script_reader_proofs`.

## 3. Reflowable content and fidelity

- [x] **P7-R01 — Floating and grouped anchored content** — Verified 2026-12-02

  Acceptance/scope: Define and implement meaningful semantic placement/reading order for the agreed anchor/group cases, with real fixtures. Do not discard group members or imply preservation of print coordinates in reflowable output.

  Progress: E83 verifies the six finite R01 semantic placement/content acceptance cases below. Heading-hosted tables/groups,live table-cell notes,semantic note-body objects and whole-subtree supported group compositing retain content,order,semantics and source safety. Final141Mac/27portable pass after a fixed pattern-cache regression. This is not universal print fidelity or reader/AT qualification:the legacy RFL23 exact first-initial/complex-script selection question remains partial under R06-04/P7-A,as do broader R02/R05 effects and unperformed Books/platform checks. Historical evidence: E82: finite acceptance cases R01-02 (heading tables/groups), R01-03 (table-cell live notes) and R01-04 (semantic note-body objects) are verified; expand the acceptance matrix below for exact tests/reader evidence. Prior heading/note blanket limitations are superseded only for those cases. Whole-group appearance is currently being implemented, not verified. Existing floating/list/RTL/order/cross-scope source-safety regressions and final package/reader acceptance remain required before this parent can be ticked. Historical evidence: RFL-03/RFL-04/RFL-11 retain semantic floating/group/mixed body content order. RFL-13 adds shared non-default paragraph margins/spacing with RTL physical sides and prefix-only first indent. RFL-14 adds bounded paragraph references across direct/nested anchored groups and normal stories, with strict final target validation. Twelve mixed and six cross-scope production/SLA contexts, 64 neutral cases, exclusion/no-overwrite negatives and actual Thorium text selection/link navigation pass. E33 corrects obsolete uppercase empty SLA snapshots in the earlier mixed fixture: actual PageObject/FrameObject/Mark captures are now required nonempty and compared exactly within each reopened session. Heading/list/drop-cap anchor semantics, cross-scope note bodies, group effects and wider real-document/reader/native-platform acceptance remain open; parent stays unticked. E43/RFL-23 adds following inline images in drop-cap body/heading text, including RTL/multiple/grouped cases, retaining Unicode text and existing CSS. Eight native/SLA layouts and leading/promoted/custom/table/group negatives pass with25validated packages. Advanced/list/promoted-object combinations and reader visual/selection acceptance remain open. Browser file-protocol denial was respected without workaround; no parent tick. E48/RFL-28 now permits promoted image/table/group blocks after real opening text in drop-cap body paragraphs, keeping one initial and source order with continuation caps cleared. Shared metrics/shading and24production/SLA contexts pass;72validated packages and fullMac128/128. This supersedes the prior blanket body-block rejection, not heading/list restrictions. Reader launch failure prevents fresh visual acceptance; other gate requirements remain open. E49/RFL-29 shares authentic live note bodies across group scopes and repairs native SLA numbering/story-endnote placement;32contexts/128packages and fullMac129/129 pass. This narrows the cross-scope note gap, not other unsupported note forms or reader/platform acceptance. Grouped-note preset style discovery/omission is under separate review. E50 completes narrow RFL-28/RFL-29 native sample acceptance and preset omission review. Fresh checksum-verified Thorium launches without security/settings changes; five exact proofs verify visible flow/selection and grouped-note keyboard returns. AX first-letter summary omission is recorded, not converted to speech/copy approval. Other requirements remain open. E51/RFL-30 adds semantic list/item wrappers for promoted image/table/group content, preserving each owning item, source/native labels and bounded counters, eight-depth fallback, physical RTL indents and shared metrics/shading. Member headings do not split their owning item. All292final packages validate,144reopened chapter/CSS comparisons,native74,neutral163,writer68,final E51 fullMac130/130 and portable26 pass. Three native Thorium samples verify flow and selectable table/group/continuation text. Heading-hosted blocks, advanced marker/cap/tab fidelity, other note forms/group appearance and broader reader/AT/platform checks remain open. E53 adds actual native Thorium heading/body/group inline-cap/image flow and continuation selections; initial visual highlight and AX-selected-text summary disagree, so RFL23 stays partial. No clipboard, AT or specialist complex-script approval is inferred. All other parent requirements remain open. E54/RFL-32 preserves bounded authored paragraph font bases on actual body/heading/list/table/note elements, including grouped and split text, only with appearance preservation. Native58/neutral163/writer69,225clean packages and112exact reopened XHTML sets, fullMac132/132648.54s and portable26/26 pass. Three actual native Thorium samples verify stated heading/group/cell scale and flow. Inline overrides and reader-default opt-out remain separate; no first-initial copy/AT or whole-gate closure. E55/RFL33 now retains own-line images/canonical rectangular artwork inside one intact heading, with caption/alt semantics and text-only TOC labels.36native/72writer contexts yield216clean packages and72exact reopenpairs; five native Thorium samples verify stated flow/selection/TOC/opt-out. E56 also fixes list-owner marker font bases and grouped child direction inheritance, with406clean packages/192reopenpairs and paired reader controls. Final combined133Mac/26portable pass. Heading-hosted tables/groups, other note forms/compositing and wider reader/AT/platform acceptance remain open.

  Evidence: E23, E24, E32, E33, E43, E48, E49, E50, E51, E53, E54, E55, E56, E82, E83.

  CTest: `epub_inline_images`, `epub_anchored_rectangles`, `epub_anchored_tables`, `epub_anchored_groups`, `epubreadingordertests`, `epubreadingorderdialogtests`, `workspace_verification_epub`, `epub_mixed_anchors`, `epub_cross_scope`, `epub_grouped_native_notes`, `epub_list_anchored_blocks`.

  Finite acceptance cases (6/6 verified):

  - [x] **R01-01** — Regress existing inline/above-line/custom anchors, direct/nested groups, lists, RTL, saved order and cross-scope references/notes without member loss or duplication.

    Result: Final141/141Mac and27/27local portable CTests pass;existing anchor/list/RTL/order/cross-scope/SLA/source-safety regressions retained. The exposed pattern-cache refresh/reopen regression is repaired without relaxing pixel assertions;the failing order now passes637results.

    [Evidence](epub-r01-closure-2026-12-02.json) · 2026-12-02

  - [x] **R01-02** — Heading-hosted tables and groups at opening/middle/end/object-only boundaries retain meaningful title, source order, selectable prose, table semantics and one host heading/chapter/TOC identity. Test multiple objects, nested/member headings, heading levels1–6, chapter splitting and appearance opt-out.

    Result: 608 clean EPUBCheck packages, 256 complete reopen comparisons and three Thorium flow/selection/TOC proofs; object-only headings lacking host text require an authored title, not a guessed title.

    [Evidence](epub-heading-blocks-2026-12-02.json) · 2026-12-02

  - [x] **R01-03** — Live native footnote/endnote calls in ordinary/merged/header/list table cells retain labels, language/character styling, unique destinations and correct backlinks through native save/reopen.

    Result: 99 focused native results,404 neutral/sanitized results,224 writer results;160 clean packages and64 complete reopen pairs. Two Thorium proofs retain exact-call focus in one fully observed keyboard backlink cycle each;additional batched returns are not counted as stepwise stress verification. Native cell-note persistence and discovery bugs fixed.

    [Evidence](epub-table-note-calls-2026-12-02.json) · 2026-12-02

  - [x] **R01-04** — Images, semantic tables and groups in native note bodies retain source flow, descriptions/decorative roles, selectable text and note backlink. Reject recursive/cyclic/malformed references with locations.

    Result: 147 final focused native results,268 writer results,405 neutral/sanitized results;136 clean fresh packages and48 complete reopen pairs. Final native Thorium image/table/nested-group proofs retain selectable text, metadata, unclipped list markers and exact backlinks;three fully observed table keyboard cycles restore call focus. Foreign document-local cache references fail safely. Group effects remain R01-05,not claimed here.

    [Evidence](epub-note-body-objects-2026-12-02.json) · 2026-12-02

  - [x] **R01-05** — Group opacity, supported shadows/masks/blends and nested group appearance have an explicit non-text-flattening representation; compare source/output and reader-default opt-out.

    Result: Whole-subtree supported opacity/blend/shadow/gradient-mask representation verified:70native contexts/280packages/140reopenpairs,340writer and406neutral/sanitized results;352validated group payloads andfour actual Thorium CSS/Plain/note proofs. Print/unsupported-effect and exact-selection limitations remain explicit and cross-cutting with R02/R05/R06.

    [Evidence](epub-r01-closure-2026-12-02.json) · 2026-12-02

  - [x] **R01-06** — Validate synthetic representative exports with EPUBCheck and direct reader flow/selection/TOC/backlink tests without VoiceOver; preserve source bytes, cache, attributes, geometry, story/anchor state, dirty flag and no-overwrite safety.

    Result: Heading608,table-note160,note-body136 andgroup352 representative package records plus direct Thorium flow/selection/TOC/exact-backlink checks verify the finite R01 contract. Final full141Mac regression passes. No VoiceOver or unperformed exact-copy/AT/Books/other-platform qualification is claimed;RFL-23/R06/P7-A stays open.

    [Evidence](epub-r01-closure-2026-12-02.json) · 2026-12-02

- [x] **P7-R02 — Coloured text containers and complex artwork** — Verified 2026-12-02

  Acceptance/scope: Preserve text as text where possible, plus supported background/padding. Provide tested vector or explicit image conversion for agreed artwork/effect cases with accessible alternatives; no silent dropping.

  Progress: Finite R02 cases verified:distinct linked-frame paint ranges preserve semantic text,explicit bounded mesh/pattern/mask/shadow/blend conversion preserves non-text artwork and independent group prose/tables. Final254native checks pass,including newly reproduced/fixed compound-border shadow clipping and malformed-pen guard;540clean EPUBCheck packages/264complete native reopenpairs,independent pixels and actual Thorium rendering/selection pass. Full141Mac regression passed before final localized guard/bounds/help changes;all-target rebuild and focused final rerun pass afterward.27portable/407neutral sanitized/341writer pass. Cached tile detail,isolated-backdrop blending and reader-width geometry are explicit;original-source pattern quality remains R05. AT/Books/native-platform qualification stays separately open.

  Evidence: E30, E31, E57, E83, E84.

  CTest: `epub_text_containers`, `epub_artwork`, `epub_paragraph_shading`, `epubexporttests`, `epubreadingordertests`, `epubreadingorderdialogtests`, `workspace_verification_epub`, `epub_hatch_artwork`.

  Finite acceptance cases (4/4 verified):

  - [x] **R02-01** — Distinct linked-frame fills, borders, padding and opacity follow their actual text ranges in reflowable order, including boundaries inside paragraphs, RTL and appearance opt-out.

    Result: 407 neutral and341 writer results;12native range contexts/48EPUB,17existing container cases;60fresh clean EPUBCheck packages/24complete reopenpairs. Three actual native Thorium CSS/RTL-heading/Plain-list proofs retain semantic text;print fragment outlines and exact cross-block whitespace-copy limitations remain explicit.

    [Evidence](epub-linked-frame-ranges-2026-12-02.json) · 2026-12-02

  - [x] **R02-02** — Explicit non-text artwork conversion covers native gradient/pattern/mesh/hatch/mask/shadow/blend samples with output pixel comparisons and meaningful accessibility metadata.

    Result: Bounded mesh/pattern/hatch/gradient/mask/shadow/blend conversion passes native pixels and final compound-border shadow regression. Original-source pattern quality remains R05, not misrepresented.

    [Evidence](epub-r02-closure-2026-12-02.json) · 2026-12-02

  - [x] **R02-03** — Mixed text/image/table groups retain semantic selectable members, supported group compositing and source order without flattening whole groups.

    Result: Current complete workspace partitions pass all70native R01 group-appearance contexts and new converted-artwork groups,with semantic prose/table/header/image members through nesting,notes and anchor modes. Actual new group reader paragraphs remain independently selectable;RFL23/R06/AT and unsupported effects are not declared solved.

    [Evidence](epub-r02-closure-2026-12-02.json) · 2026-12-02

  - [x] **R02-04** — Native persistence, malformed/effect-bound guards, package validation, reader rendering and source/non-overwrite safety pass.

    Result: Full141Mac suite passes before final localized shadow-bounds/pen-guard/help changes;final all-target rebuild/install and254focused native results pass afterward.27portable,407neutral sanitized and341writer results pass. Final288composite packages validate cleanly;all144reopenpairs and independent native pixels pass.

    [Evidence](epub-r02-closure-2026-12-02.json) · 2026-12-02

- [x] **P7-R03 — Richer table appearance and edge cases** — Verified 2026-12-02

  Acceptance/scope: Extend supported borders, fills, cell padding and text appearance without losing table semantics. Validate headers/spans and expose remaining unsupported cases clearly.

  Progress: Finite R03 verified,including newly authored row-header columns and merged tier associations via Inspector/undo/SLA.211final native,342writer,407neutral,27portable and6targeted CTests pass.189current table packages verified:48new EPUBCheck-clean plus141exact normalized regenerated clean-baseline payloads;76complete native reopenpairs. Current Thorium LTR andBooks grouped RTL long tables retain endpoints/borders/continuations at1024x768and3440x1395defaults;window sizes restored. Native row-header proof exposes roles andexact Telugu/Arabic/group selections. Known Books short-view/AT/print-geometry/platform limits remain separate;noVoiceOver.

  Evidence: E25, E26, E34, E35, E36, E47, E53, E54, E85.

  CTest: `epub_table_appearance`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`, `epub_anchored_tables`, `epub_anchored_groups`, `epub_table_borders`, `epub_interleaved_borders`, `epub_whole_side_borders`.

  Finite acceptance cases (4/4 verified):

  - [x] **R03-01** — LTR/RTL merged and interleaved borders, multiple components/presets, fills, padding and vertical alignment retain native ownership and do not clip or overlap selectable cell text.

    Result: Current native merged/interleaved LTR/RTL borders,multiple components/presets,fill/shade/padding/vertical alignment and strict native pixel regressions pass. Whole-side and partial seams follow reader-sized tracks,not native row heights.

    [Evidence](epub-r03-closure-2026-12-02.json) · 2026-12-02

  - [x] **R03-02** — Row/column/multilevel headers and spans retain explicit accessible associations; nested decimal/Roman/alphabetic/bullet cell lists preserve labels, restarts and paragraph styling.

    Result: Authored leading logical row-header columns now have an EPUB inspector control and undoable source-preserving metadata. Native column/multilevel headers and row-header tiers emit th roles,unique IDs and explicit deduplicated associations through merged ownership,without header/data crossing or cycles. Existing nested decimal/Roman/alphabetic/bullet cell lists retain native labels/restarts and paragraph appearance;separate marker typography remains R06.

    [Evidence](epub-r03-closure-2026-12-02.json) · 2026-12-02

  - [x] **R03-03** — Long tables paginate with working semantic fallback, tested in Thorium and Books at narrow/wide views and reader font/size/theme defaults; any actual reader failure stays recorded.

    Result: Current long native LTR proof inspected over4Thorium pages at1024x768 and a3440x1395two-column view. Current RTL custom-anchored grouped proof inspected inBooks across5pages at1024x768 and one complete3440x1395wide page. Endpoints word200,neighbor90,dotted bottom,changing seams,Group tail/After retained. Earlier semantic fallback controls remain valid;unsupported-CSS notice retains table/header/text instead of silent artwork loss.

    [Evidence](epub-r03-closure-2026-12-02.json) · 2026-12-02

  - [x] **R03-04** — Native/SLA round trips, package validation, malformed border/list/header cases and source safety pass.

    Result: Final all-target build/install,211native results,342writer,407neutral,27portable and6targeted table CTests pass.189final current representative packages verified,with16row-header+24list+36whole-side complete normalized reopenpairs. Source and no-overwrite safety preserved.

    [Evidence](epub-r03-closure-2026-12-02.json) · 2026-12-02

- [x] **P7-R04 — Broader image formats and embedded-image conversion** — Verified 2026-12-02

  Acceptance/scope: Implement and test the agreed additional format/conversion matrix and embedded-image path. Existing PNG/JPEG support alone, or merely documenting rejection of every additional format, does not close this item.

  Progress: Finite R04 complete under the declared source-format contract. Declared PNG/JPEG/BMP/staticGIF/staticWebP/single-directoryTIFF/PSD/SVG matrix is published in EPUB_IMAGE_FORMAT_CONTRACT.json. Final1003native results pass across source decoding,profiles,EXIF/crops,linked/embedded/inline/grouped and native persistence; no skipped cases. Higher-depth PSD raw/PackBits support added to bounded export decoder and native loader, retaining original16-bit/32-bit samples through colour conversion. Static original-source SVG paths/shapes/groups/gradients render sharply with separate logical display width,without optional image codecs/editor thumbnails. Exact source/decode/output/XML/ICC/depth/channel/layer/animation/HDR/delegate limits and prepared-copy workflow are published. Unsupported unsafe/malformed sources fail with actionable located preflight; no silent profile replacement,first-page/layer selection or story-text rasterization. Final1003native,343writer,407neutral,27portable and1997ASan/UBSan PSD results pass.954new representative packages validate with zero EPUBCheck messages;468complete normalized reopenpairs and independent source/PNG decoding pass. Thorium CMYK/Lab full/crop/group and sharpSVG/crop samples render with selectable prose. Other native platforms/AT/production colour remain separate.

  Evidence: E21, E30, E60, E61, E62, E63, E64, E65, E66, E67, E68, E69, E70, E71, E72, E73, E74, E75, E76, E77, E78, E79, E80, E81, E86.

  CTest: `epub_image_frame_preflight`, `epub_inline_images`, `workspace_verification_epub`, `epubpsdtests`, `epub_psd_sources`, `epub_psd_higher_depth`.

  Finite acceptance cases (4/4 verified):

  - [x] **R04-01** — Run a declared format matrix for PNG/JPEG/BMP/staticGIF/staticWebP/single-imageTIFF and supported RGB/Gray/indexed/CMYK/Lab PSD modes, compression and sample depths, linked/embedded/cropped/anchored/grouped, with explicit source-profile and memory policy.

    Result: Declared PNG/JPEG/BMP/staticGIF/staticWebP/single-directoryTIFF/PSD/SVG matrix is published in EPUB_IMAGE_FORMAT_CONTRACT.json. Final1003native results pass across source decoding,profiles,EXIF/crops,linked/embedded/inline/grouped and native persistence; no skipped cases.

    [Evidence](epub-r04-closure-2026-12-02.json) · 2026-12-02

  - [x] **R04-02** — Finish high-depth PSD raw/RLE and supported original-source vector conversion; no optional-codec/editor-thumbnail substitution or hidden colour-profile fallback.

    Result: Higher-depth PSD raw/PackBits support added to bounded export decoder and native loader, retaining original16-bit/32-bit samples through colour conversion. Static original-source SVG paths/shapes/groups/gradients render sharply with separate logical display width,without optional image codecs/editor thumbnails.

    [Evidence](epub-r04-closure-2026-12-02.json) · 2026-12-02

  - [x] **R04-03** — Publish exact limits for layered/PSB/multipage/HDR/spot/extra-channel or unavailable-delegate inputs, with actionable preflight and source-preserving explicit conversion where supported; do not claim universal PSD/ICC/print-proof support.

    Result: Exact source/decode/output/XML/ICC/depth/channel/layer/animation/HDR/delegate limits and prepared-copy workflow are published. Unsupported unsafe/malformed sources fail with actionable located preflight; no silent profile replacement,first-page/layer selection or story-text rasterization.

    [Evidence](epub-r04-closure-2026-12-02.json) · 2026-12-02

  - [x] **R04-04** — Image precision/alpha/profile/source and embedded persistence tests, independent decoding, full package corpus and representative reader samples pass. Keep deployment/native-platform qualification separately unticked where unperformed.

    Result: Final1003native,343writer,407neutral,27portable and1997ASan/UBSan PSD results pass.954new representative packages validate with zero EPUBCheck messages;468complete normalized reopenpairs and independent source/PNG decoding pass. Thorium CMYK/Lab full/crop/group and sharpSVG/crop samples render with selectable prose. Other native platforms/AT/production colour remain separate.

    [Evidence](epub-r04-closure-2026-12-02.json) · 2026-12-02

- [x] **P7-R05 — Transformed image crops, scaling and colour policy** — Verified 2026-12-02

  Acceptance/scope: Extend agreed rotation/flip/crop/clip/effect cases with faithful generated assets and an explicit reader-safe colour policy. Review source versus output; unsupported transforms must remain actionable, not silently lost.

  Progress: Finite R05 verified under EPUB_IMAGE_RENDERING_CONTRACT.json. Final645native results cover original pixel crops,offset/scale/rotation/flip/clip,linked/embedded/inline/grouped paths,SVG sampling and source/state persistence. Source-content transforms remain distinct from frame placement;existing strict native per-pixel crop assertions are retained. Declared native effects and process-CMYK multi-tone kernels retain original-source sampling and explicit8-bit sRGB processing/approximation policy. Artwork working RGB now converts through the selected valid document RGB ICC before sRGB tagging;6sRGB/P3/AdobeRGB shade cases match independent LittleCMS within1code. Unsupported spot/print/HDR/profile effects are not inferred. Pattern image/vector/group members are freshly rendered at required output density,including nested group scale,member image effects and bounded nested patterns. Original1001px detail survives a deliberately degraded5px cache and SLA reopen. Native alpha/luminance/inversion/transforms and paint-state isolation pass;cycles/missing/unsafe/excessive content fail with actionable preflight. 645/645final native,343writer,407neutral and27portable tests pass.792fresh clean EPUBCheck packages,396complete normalized reopenpairs and792independent PNG decodes pass. Actual Thorium source-group and skewed translucent crop proofs preserve before/after flow and exact English/Telugu/Arabic group selections,without VoiceOver.

  Evidence: E22, E32, E33, E42, E44, E45, E46, E52, E53, E58, E87.

  CTest: `workspace_verification_epub`, `epub_mixed_reading_order`, `epub_inline_images`, `epub_image_language`, `epub_image_frame_preflight`, `epub_mixed_anchors`, `epub_image_effects`, `image_multitone_kernels`, `epub_pattern_masks`.

  Finite acceptance cases (4/4 verified):

  - [x] **R05-01** — Verify offset/scale/rotation/flip/clip crops across linked/embedded/inline/grouped images against native source pixels, retaining frame versus content transform distinctions.

    Result: Final645native results cover original pixel crops,offset/scale/rotation/flip/clip,linked/embedded/inline/grouped paths,SVG sampling and source/state persistence. Source-content transforms remain distinct from frame placement;existing strict native per-pixel crop assertions are retained.

    [Evidence](epub-r05-closure-2026-12-02.json) · 2026-12-02

  - [x] **R05-02** — Declared native effect combinations and process multi-tone conversion use original source resolution, explicit sRGB/ICC policy and native-equivalent compositing; unsupported spot/print effects are not guessed.

    Result: Declared native effects and process-CMYK multi-tone kernels retain original-source sampling and explicit8-bit sRGB processing/approximation policy. Artwork working RGB now converts through the selected valid document RGB ICC before sRGB tagging;6sRGB/P3/AdobeRGB shade cases match independent LittleCMS within1code. Unsupported spot/print/HDR/profile effects are not inferred.

    [Evidence](epub-r05-closure-2026-12-02.json) · 2026-12-02

  - [x] **R05-03** — Pattern masks preserve source-resolution quality rather than silently enlarging cached thumbnails; alpha edges, transforms and nested effects survive persistence.

    Result: Pattern image/vector/group members are freshly rendered at required output density,including nested group scale,member image effects and bounded nested patterns. Original1001px detail survives a deliberately degraded5px cache and SLA reopen. Native alpha/luminance/inversion/transforms and paint-state isolation pass;cycles/missing/unsafe/excessive content fail with actionable preflight.

    [Evidence](epub-r05-closure-2026-12-02.json) · 2026-12-02

  - [x] **R05-04** — Native pixel comparisons, package validation, reader full/crop/group proofs and all source/non-overwrite checks pass.

    Result: 645/645final native,343writer,407neutral and27portable tests pass.792fresh clean EPUBCheck packages,396complete normalized reopenpairs and792independent PNG decodes pass. Actual Thorium source-group and skewed translucent crop proofs preserve before/after flow and exact English/Telugu/Arabic group selections,without VoiceOver.

    [Evidence](epub-r05-closure-2026-12-02.json) · 2026-12-02

- [x] **P7-R06 — Typography/CSS and list fidelity** — Verified 2026-12-03

  Acceptance/scope: Complete an agreed matrix for drop caps, paragraph shading/spacing and remaining list/text styling. Print-only tab stops/leaders need an honest semantic conversion or reported limitation, not a claim of exact reflowable print positioning.

  Progress: All four finite R06 acceptance cases verified under EPUB_TYPOGRAPHY_CONTRACT.json: complete-unit styled/hanging drop caps and normal body baselines, separate native marker typography and anchored local counters, located tab/leader fallback, and mixed-script reader selection/keyboard navigation. Final147/147Mac regression passes in1057.13s with no failures/skips;183focused native,345writer,408sanitized neutral and27portable results pass.666fresh zero-message EPUBCheck packages,250complete all-resource reopenpairs and82PNGdecodes pass. Thorium exact Telugu/Arabic/tab selections and two keyboard note returns pass; Books long list spans all four pages. ABK06's short-book blank view is reproduced and remains open. This completes the finite implementation gate, not wholePhase7,clipboard/speech or broad reader/native-platform qualification.

  Evidence: E27, E28, E30, E33, E43, E47, E48, E50, E51, E53, E54, E56, E59, E88.

  CTest: `epub_paragraph_shading`, `epub_native_notes`, `epub_notes`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`, `epub_drop_caps`, `epub_text_containers`, `epub_leading`, `epub_list_anchored_blocks`, `epub_dropcap_styles`, `epub_list_marker_styles`, `epub_tab_limits`.

  Finite acceptance cases (4/4 verified):

  - [x] **R06-01** — Drop-cap styles, offsets/indents, paragraph shading/spacing, authored font bases and inline/promoted anchors preserve one initial and complete selectable Unicode text.

    Result: 72 native styled-initial contexts across body/heading/cell/group/footnote/endnote, native cap/anchor controls and 80 writer unit proofs pass. Actual Thorium checks retain complete Telugu/Arabic units and normal body baselines, including inline/grouped images; appearance opt-out also keeps Telugu joined. Native source/dirty/SLA equality is preserved. Books short-view failure remains a separate explicit qualification, not a visual pass.

    [Evidence](epub-r06-closure-2026-12-03.json) · 2026-12-03

  - [x] **R06-02** — Native bullet/number marker character styles, multilevel labels, restarts and advanced anchored list content retain semantic lists and separate body/marker typography.

    Result: 48 native marker contexts and 40 writer proofs verify separate face/size/colour/tracking/decorations/language, local hierarchy and safe authored labels through groups/images/cells/notes. Inline local counter/bullet refresh is repaired without export-time mutation. Long-list pagination passes in Thorium and all four Books pages; two observed keyboard note/backlink cycles restore exact-call focus. Stale/malformed labels remain guarded.

    [Evidence](epub-r06-closure-2026-12-03.json) · 2026-12-03

  - [x] **R06-03** — Provide an explicit semantic conversion or honest located limitation for tab stops/leaders, never silently claim print alignment; verify resulting XHTML/CSS and author workflow.

    Result: Five native body/group/cell/footnote/endnote scopes verify located warnings, actual Unicode tabs, native stop/leader persistence and source safety in both CSS modes through SLA reopening. Thorium selects the exact tab-separated English/Telugu/Arabic values with no invented leaders. The contract documents the existing semantic-table authoring workflow; print alignment is explicitly not promised.

    [Evidence](epub-r06-closure-2026-12-03.json) · 2026-12-03

  - [x] **R06-04** — Test Telugu/Arabic/English, joins/combining marks, keyboard/text selection, native/SLA round trips, packages and reader appearance opt-out without VoiceOver. Preserve previous unresolved AT evidence separately.

    Result: Final current-build full147/147Mac regression passes in1057.13seconds, with no failures or skips;183focused native,345writer,408sanitized neutral and27portable results also pass.666fresh EPUBCheck-clean packages,250complete normalized all-resource reopenpairs and82independent PNG decodes pass. Exact Telugu/Arabic unit and tab selections plus grouped/inline mixed-script range selection and two keyboard backlink cycles are observed. Explicit-empty language override remains authoritative. Clipboard whitespace/speech and prior Books/AT/native-platform qualifications remain separately open, not falsely completed.

    [Evidence](epub-r06-closure-2026-12-03.json) · 2026-12-03

## 4. Fixed-layout EPUB — implementation in progress

- [x] **P7-X01 — Separate fixed-layout publication model and package** — Verified 2026-12-03

  Acceptance/scope: Implement correct per-page resources, viewport and rendition metadata, page progression and navigation; do not silently fall back to reflowable export.

  Progress: Separate bounded typed writer passes24 progression/spread/orientation cases,4 real licensed-font packages,414 full writer tests, official EPUBCheck and independent archive/XML/viewport/spine/page-list/resource checks. Single-page side-hint conflict fixed and observed in Thorium/Books. Three foundation acceptance cases verified; this does not certify native fidelity or the full fixed-layout track.

  Evidence: E89.

  CTest: `epub_fixed_layout`.

  Finite acceptance cases (3/3 verified):

  - [x] **X01-01** — Separate typed fixed-page model and writer emit one XHTML resource per page, correct positive viewport dimensions, pre-paginated/orientation/spread metadata, explicit LTR/RTL progression and optional left/right/center hints. Mixed-size and deliberately blank pages remain in spine/page-list order.

    [Evidence](epub-fixed-layout-foundation-2026-12-03.json) · 2026-12-03

  - [x] **X01-02** — Validate XML/Unicode, finite affine geometry, object IDs, internal/external links, images and explicit font/licence/substitution policy before output. Bound pages/objects/text/resources; preserve input and never overwrite existing files, directories or symlinks.

    [Evidence](epub-fixed-layout-foundation-2026-12-03.json) · 2026-12-03

  - [x] **X01-03** — Independent archive/resource/namespace/manifest/spine/navigation checks and official EPUBCheck pass on the progression/spread/orientation matrix. Existing reflowable writer regression remains green; no package-only test counts as native page extraction or reader acceptance.

    [Evidence](epub-fixed-layout-foundation-2026-12-03.json) · 2026-12-03

- [ ] **P7-X02 — Page appearance with selectable text** — Partial; not complete

  Acceptance/scope: Preserve agreed page geometry, artwork, linked/anchored objects and typography with text selectable/searchable where supported. Raster-only pages do not satisfy this item.

  Progress: X02-04 through X02-12 verify native images/anchors,static/dynamic/linked masters,complete master flow and normal/grouped/anchored/master tables. E98 adds independent per-page cell stories,named/conditional styles and source-safe folio/variable/running-header resolution. Native paint,affine/character transforms,rectangular clips and LTR/RTL order pass through92 SLA pairs. Cell objects,normal-page fields/marks,generated lists/drop caps,non-solid borders,additional paint,authoritative fonts/complex scripts and broad reader/platform gates remain open. E99 verifies exact static TTF/OpenType-CFF source bytes and live SFNT tables across eight style/format faces and four normal/master text/cell contexts,including complete SLA reopening and stale-face controls. Exact identity does not certify all glyph positioning or complex scripts;X02-01 remains partial. E100 preserves explicit global OpenType feature maps and separates otherwise-identical adjacent runs when their feature settings differ. Native liga counts,feature boundaries,baselines/advances and all64 packages pass through32 exact SLA reopen pairs. The safe subset excludes ranged/repeated/malformed/excessive settings;comprehensive glyph/complex-script/reader fidelity remains partial. E101 preserves native nonleader tabs as separate positive-advance whitespace runs,including auto,left/right/decimal/centred and consecutive stops in normal/static-master text/cells. Native positions,text/fonts and48 full SLA pairs pass. RTL/dynamic-field combinations,leaders,nonpainting/nonpositive tabs and general copy/reader typography remain open. E102 now verifies the common LTR dot,dash,underscore and middle-dot leader subset. Generated marks retain exact native origins and glyph advances as decorative live paint,while each logical tab stays separate.32 new TTF/CFF normal/static-master text/cell rows include scaled/baseline-shifted decimal and feature-styled centred cases. Other/RTL leaders and broader typography remain open;this does not complete X02-01. E103 adds bounded native single-glyph LTR drop caps in normal/static-master text/cells. Separate actual glyph width from reserved gap/tracking,clear initial CSS tracking only,and keep the initial isolated from body runs. Exact Unicode,baseline,size,paint advance and every following line match native layout through32 SLA pairs. Negative gaps,complex/RTL/multi-glyph initials and wider typography remain unverified/blocked;X02-01 remains partial. E104 resolves bounded signed drop-cap spacing:negative -8/-4point native gaps retain actual ink advance and wrapping,including18point paragraph margin,-6point first-line indent and effect-indent enabled.16 new TTF/CFF normal/static-master text/cell rows pass through SLA reopening;reserved span is explicitly smaller than the initial's paint advance. Tight authored overlap is preserved,not silently corrected. Other hanging/optical-margin effects,complex/RTL initials and wider typography remain separate. E105 adds original-source printable-ASCII all-caps text with live CSS casing,exact native metrics/features and per-run language validation.24 TTF/CFF normal/static-master text/cell rows cover English,adjacent normal text and authored Turkish dotted-I casing through full SLA reopening;16 guards reject non-ASCII/expanding source,small caps and mismatched inherited EPUB language. No Unicode replacement,language inference,source mutation or text rasterization. Broader casing/effects/typography/semantics/readers/platforms remain open. E106 extends one-to-one all-caps mapping to NFC/precomposed BMP Latin,Greek,Cyrillic letters. Preserve original Unicode and verify both individual clusters and complete emitted runs against native casing. Reject contextual Greek άι/ήταν differences,unsupported normalization/expansions/scripts and missing native all-caps glyphs before they can be skipped.64 positive/40 guard rows in four TTF/CFF normal/static-master text/cell contexts pass through full SLA reopening,including French,Greek,Cyrillic,Turkish and inherited-language fixtures. Broader Unicode/small-cap/typography/reader/platform acceptance remains separate. E107 adds bounded native synthesized small caps:keep original Unicode and measured full/reduced glyph sizes,clear reader font-variant and retain uppercase CSS.72 TTF/CFF normal/static-master text/cell rows verify60/75/90percent ratios,mixed normal text,precomposed languages,inherited language and combined flags through SLA reopening.48 guards include0/101percent cached-layout preferences and missing glyphs;previous all-caps output remains exact. Books appearance and IDENTITY selection pass,but AX M/INI size fragmentation leaves full-word continuity,clipboard/search and assistive behavior open. This does not complete X02-01 or the broader typography/reader/platform gates. E108 preserves word continuity across eligible native small-cap size spans with one live text parent and positioned tspan children;every source run,metric,font,clip,transform and object ID remains. Strict LTR/same-language/baseline/opaque/consecutive-unique-paint guards prevent unsafe grouping. Cross-size Greek Ήταν contextual casing fails actionably. 27 new writer scenarios,72 positive/52 native guards,28 affected Mac targets and144 clean EPUBCheck packages pass;9472 native runs/72 exact SLA pairs retained. Books75percent TTF and60percent CFF master-cell samples render both pages and select whole MINI across sizes without artificial aggregate AX spaces. Detailed AX can still expose only M:actual assistive semantics,clipboard/search,excluded contexts and wider typography/readers/platforms remain open. X02-01 stays partial.

  Evidence: E89, E90, E91, E92, E93, E94, E95, E96, E97, E98, E99, E100, E101, E102, E103, E104, E105, E106, E107, E108.

  CTest: `epub_fixed_native`, `epub_fixed_images`, `epub_fixed_anchored_images`, `epub_fixed_masters`, `epub_fixed_master_context`, `epub_fixed_linked_masters`, `epub_fixed_master_wrap`, `epub_fixed_tables`, `epub_fixed_nested_tables`, `epub_fixed_master_tables`, `epub_fixed_font_identity`, `epub_fixed_font_features`, `epub_fixed_tabs`, `epub_fixed_dropcaps`, `epub_fixed_allcaps`, `epub_fixed_smallcaps`, `epubexporttests`.

  Finite acceptance cases (9/12 verified):

  - [ ] **X02-01** — Read-only native page extraction preserves physical page geometry, masters/layers, clipping/transforms and laid-out live Unicode text with authoritative licensed font snapshots. Stale layout/overset and unsupported typography are located preflight findings, not silently missing text.

    [Evidence](epub-fixed-text-continuity-2026-12-07.json) · Partial work; not a completion date

  - [ ] **X02-02** — Native linked/embedded/cropped images, grouped/anchored text/images/tables and supported artwork/compositing retain their actual page position and stacking. Text/tables are not flattened into screenshots; unsupported cases stay explicit and do not close this gate.

  - [ ] **X02-03** — Independent source/output geometry and visual comparisons plus real-reader selection/search verify the declared mixed-content/facing/Indic/RTL matrix through native SLA reopening, without changing source/cache/dirty state.

  - [x] **X02-04** — Ordinary normal-page native linked/embedded image frames preserve physical placement, offsets/scales/flips/internal and frame rotation, actual frame crop, alpha/sRGB conversion and fill-image-border order with live story text. Verify PNG/BMP/JPEG/EXIF/static SVG fixtures, persisted frame geometry through SLA reopening, located missing/invalid-source guards and source/cache/metadata/dirty-state safety. Record transient runtime image-clip tests separately; do not infer named-path persistence, grouped/anchored/master/table or all-compositing acceptance from this image-only subcheck.

    [Evidence](epub-fixed-native-images-2026-12-03.json) · 2026-12-03

  - [x] **X02-05** — Native inline/above-line/custom images, page/anchored/nested groups of images/live text/solid rectangles and images anchored in grouped text retain native ObjectBox placement, affine scale/flips/rotation, source-local crops, actual rectangular ancestor clips, logical before/object/after order and paint stacking. Verify all declared contexts on both sides of SLA reopening against native canvas transforms; retain exact text/image resources and report existing native path-coordinate rounding separately. Located ownership/reference/cycle/geometry/clip/missing-source/cross-page guards preserve source/cache/metadata/dirty state. Confirm current named Thorium/Books body rendering and Thorium grouped-text selection without inferring unperformed Books selection, VoiceOver, master/table/compositing or all-reader acceptance.

    [Evidence](epub-fixed-native-anchors-2026-12-03.json) · 2026-12-03

  - [x] **X02-06** — Static applied-master text,linked/embedded images,image/text groups and inline images repeat on their assigned physical pages using native master-origin translation and layer-local master-before-page painting. Verify A/B/A application,rotation,single/facing layouts,print visibility,native runtime ChangedMasterItem separately,source-state safety and complete SLA reopening for persisted cases. Master preflight findings navigate to their editor/source; stale references and excessive repeated instances fail safely. Named Thorium/Books body navigation/rendering and Thorium live-caption selection pass. This static subcheck does not certify dynamic master fields,page-dependent anchors or full master/native typography.

    [Evidence](epub-fixed-static-masters-2026-12-03.json) · 2026-12-03

  - [x] **X02-07** — Per-page native master text/anchor snapshots preserve correct visible folios,page-count fields,supported dynamic variables/running headers and non-inline anchored placement through section numbering,changed digit widths,page assignment and repagination. Match native values,alignment/wrapping and geometry without changing shared source shadows,caches,selection,undo or dirty state. Verify persisted/native/reader cases; until then explicit fixed-master-context errors must prevent stale values from being repeated.

    [Evidence](epub-fixed-master-context-2026-12-03.json) · 2026-12-03

  - [x] **X02-08** — Same-applied-master linked text chains preserve complete nonduplicated native story flow, current fields, contiguous frame ranges and logical story order separately from paint stacking, including empty tails and reversed frame positions. Grouped/nested master page/spread-relative images follow composed native ancestor translation/scale/rotation/flips and existing frame-local reference-envelope semantics. Compare independent native flow and all affine coefficients through complete SLA reopening; preserve source links,selection,cursor,layout identity,undo,dirty state,fonts and watches. Verify named actual reader body/navigation/selection samples and fail closed on malformed,omitted,cross-master,hidden,cyclic,divergent,overset or unverified external-wrap chains. This subcheck does not replace the broader typography/table/reader/platform gates.

    [Evidence](epub-fixed-linked-masters-2026-12-03.json) · 2026-12-03

  - [x] **X02-09** — Complete isolated master flow instances retain non-printing object/layer geometry and native layer-flow,stacking and group-sibling rules for bounding-box,frame-shape,contour and image-clip wrapping,including validated named-stroke geometry,multiple obstacles,linked/reversed/grouped/nested stories and combined anchored-image wrapping. Unprinted text marks and missing image sources do not become painted content or export prerequisites. Compare exact story text,per-run native baselines/advances and active/no-wrap region controls through complete SLA reopening; verify a real named source clipping path independently from transient cache-only geometry,without claiming cache persistence or changing the native SLA format. Preserve source graph,selection/layout/undo/dirty/resource state. Verify current reader rendering/navigation/selectable text and located malformed/stale/overset geometry guards. Local-page and unrelated-master obstacles must not enter master flow. Unsupported painted effects/tables/fonts and broad reader/platform gates remain separate.

    [Evidence](epub-fixed-master-wrap-2026-12-04.json) · 2026-12-04

  - [x] **X02-10** — Normal-page native tables preserve live cell text,solid table/cell fills and native collapsed solid border endpoints,precedence and compound overlay order,including merged/interleaved spans,padding,vertical alignment,grid offsets,rotation and effective-direction logical cell order independently of paint stacking. Compare exact native text runs,world baselines/advances,border geometry/colours and bounded native decoration raster interiors; require complete archive resource equality through SLA reopening after timestamp normalization. Preserve inherited/direct/no-fill style overrides and source text/layout/selection/undo/dirty/resource state. Located stale/overset/ownership/geometry/budget/control/nested-context/non-solid-border guards must fail safely. Verify representative current Books/Thorium body/page rendering and actual Thorium text selection. These positioned live cells do not certify semantic table/header or cell keyboard/screen-reader navigation;master/grouped/anchored tables,cell objects/fields,non-solid borders and authoritative font/complex-script/reader/platform gates remain separate.

    [Evidence](epub-fixed-native-tables-2026-12-04.json) · 2026-12-04

  - [x] **X02-11** — Grouped/nested normal-page tables,direct inline/above-line/custom anchored tables,anchored table groups/nested groups and tables anchored in grouped text retain native composed canvas transforms,character scaling/baseline offsets,merged/compound solid paint,all rectangular ancestor/table clips and selectable cell text. Native ObjectBox placement and effective-direction logical cell order must match before/table/caption/after independently of stacking,including page-relative facing contexts. Preserve source structure/text/geometry/layout/selection/undo/dirty/resource state. Read nested cell OwnPage as a non-authoritative cache while retaining strict top-level page,document/parent/inventory/chain and master-identity guards;cell fields remain blocked. Prove genuine partial clipping with an independent convex oracle and compare exact native cell runs,fill corners,border endpoints and exported clip corners on both sides of complete SLA reopening. Compare all archive resources with exact text/styles/colors and only measured existing six-significant-digit native clip-bound rounding and sub-1e-9 transform representation differences. Validator,current Books/Thorium rendering/page navigation and actual Thorium cell-text selection must pass;malformed,stale,overset,cross-page and unsupported cases fail actionably. Master tables,cell objects/fields/non-solid borders,authoritative fonts and semantic table/header keyboard/screen-reader acceptance remain separate.

    [Evidence](epub-fixed-grouped-anchored-tables-2026-12-04.json) · 2026-12-04

  - [x] **X02-12** — Applied master tables preserve live cell text, native solid/compound collapsed borders, fills, merged spans, padding, inherited styles and effective-direction cell order on every assigned physical page. Independently compare direct, grouped/nested and inline/above-line/page-relative anchored contexts, including grouped owners, rotations/scales/reflections and rectangular ancestor clips. Section folios/counts, supported user variables and running headers must resolve using isolated per-page cell stories without changing source cells, selections, layout caches, mark values, inventories, undo, fonts, watches or dirty state. Require positive and located invalid/unsupported controls, complete SLA reopening, archive/payload/EPUBCheck verification and named Books/Thorium body-page rendering plus actual Thorium live-cell text selection. Cell objects, normal-page cell fields, non-solid borders, semantic table/header navigation and broader font/reader/platform gates remain separate.

    [Evidence](epub-fixed-master-tables-2026-12-04.json) · 2026-12-04

- [ ] **P7-X03 — Fixed-layout reading order and accessibility** — Partial; not complete

  Acceptance/scope: Provide meaningful page content order, language/direction and accessible alternatives; visual placement alone is not reading-order proof.

  Progress: E126 implements source-anchor targeting in the fixed-layout writer: linked object IDs move from outer SVGs onto their existing anchors, while unlinked IDs, continuation-span IDs, paint and text grouping remain intact. Generated internal links to a coalesced linked continuation resolve to its shared source anchor; validation and native annotation scope are unchanged. Sixteen new model cases fail before the fix and pass afterward, with same/cross-page text,image,rectangle,clip,coalescing and unlinked-target checks. The 493-result writer suite,5/5 writer/UI CTests,106 native QtTest results and20/20 broader fixed-layout CTests pass; these CTest sets overlap.104 EPUBs pass EPUBCheck5.4.0 with zero findings,520 XML documents/1204 local references are checked,and52 SLA reopen pairs match excluding timestamps. A real native-text exact-return proof,exported after SLA reopening with explicitly test-authored model destinations,passes three Safari27.0.1 keyboard cycles with exact source5 focus and immediate Return reactivation. It is not a new native object-destination authoring feature: unmodified native annotations still target page tops. Books9.0 renders both unchanged proofs and follows links by pointer,but the tested Tab/Option-Tab/Control-Tab routes expose no usable link focus and Return has no effect. Books exact keyboard return and a visible SVG focus ring remain unverified. The last Books pointer action was interrupted and excluded. The full Mac build and final no-op audit pass after removing only this QA build's regenerable PCH files to recover about3GiB; deployment-floor and sandbox-blocked charpalette warnings are retained,not silently fixed. All work remains uncommitted and unpublished; no VoiceOver,TTS or reader/system setting changes. Prior statuses,IDs,evidence,history and personal ticks are preserved; X03-02/P7-X03 stay partial.

  Evidence: E89, E91, E96, E97, E98, E112, E113, E114, E115, E116, E117, E118, E119, E120, E121, E122, E123, E124, E125, E126.

  CTest: `epub_fixed_tables`, `epub_fixed_nested_tables`, `epub_fixed_master_tables`, `epub_fixed_page_order`, `epub_fixed_master_story_order`, `epub_fixed_group_order`, `epub_fixed_cross_group_order`, `epub_fixed_linked_contexts`, `epub_fixed_cross_page_hosts`, `epub_fixed_empty_calls`, `epub_fixed_native_links`.

  Finite acceptance cases (0/2 verified):

  - [ ] **X03-01** — Logical DOM reading order is explicit and independent of visual z-order; native authoring/review can correct meaningful page content order without re-stacking objects.

    Result: Verified zero-paint reference subchecks:empty anchor/group/cell heads,source-position object calls,reviewed group/cell order,two anchored calls,empty tails/fully empty chains,once-only source flow,native171/compatibility170 persistence,exact paint and Undo/Redo. Cross-master,partial-import topology and broader semantics/readers/platforms remain open;the parent stays partial.

    [Evidence](epub-fixed-empty-calls-2026-12-08.json) · Partial work; not a completion date

  - [ ] **X03-02** — Publication/run languages and directions, image descriptions/decorative choices, page labels and internal/cross-page navigation retain meaningful semantics. Structural/keyboard evidence is recorded separately from unperformed VoiceOver or other speech verification.

    Result: Source-anchor writer fix,16 model cases,104 EPUBCheck-clean packages and3/3 Safari exact source5 keyboard returns verified on actual native-text writer output. Test-authored exact model destinations are distinguished from unchanged native page-top authoring. Books renders and follows pointer links but tested keyboard activation/focus remains unverified; visible SVG focus is open. No settings/VoiceOver used; parent remains partial.

    [Evidence](epub-source-anchor-fix-2026-12-13.json) · Partial work; not a completion date

- [x] **P7-X04 — Explicit export workflow and its own preflight** — Verified 2026-12-07

  Acceptance/scope: Offer an honest mode selector, settings, actionable mode-specific findings and safe export behaviour. Preserve source documents and existing reflowable settings.

  Progress: Help includes master tables and group/anchor clips. Isolated page-resolved cell/object graphs preserve source stories/styles/layout/selections/marks/inventories/undo/resources/dirty state. Invalid/shared/linked ownership,malformed fields,overset,geometry/clip/budget errors and unsupported cell objects,normal-page fields,generated typography/non-solid borders remain located preflight blockers. Reflowable settings and destination safety stay unchanged. Full settings/font-consent lifecycle and table/header semantics remain separate. E99 adds bounded strict native-font checks,located errors and navigable explicit-substitution warnings. Diagnostic live text/face plans remain available after rejection;actual Qt file/permission/Add controls repair wrong snapshots without losing the font selector. No permission or fallback is implicit. E100 automatically carries the existing native character-style overrides into fixed export. Bound source strings,feature count/tag/value and per-frame distinct-style cache;located preflight errors prevent silent omissions. Existing font consent,exact snapshot validation,destination safety and reflowable settings are unchanged. E101 permits isolated positive-advance tabs while retaining mark/drop-cap and generated-leader guards. Verify cached/painted tab identities;reject omission,duplicates,stale/nonfinite geometry and malformed typed runs. Preserve the original unsupported leader diagnostic before later completeness checks;no silent whitespace loss. E102 maps supported LTR punctuation leaders automatically from existing native tab styles without adding source characters or a new permission. Bound direct-cmap mark identity,offsets,1024 marks/tab and100000/book;unsupported/RTL/nonpainting cases retain located blockers. Existing font consent,first-error specificity,source state,reflowable settings and destination safety remain unchanged. E103 automatically exports the supported drop-cap subset without changing native layout or reflowable settings. Require complete Latin/Greek/Cyrillic single-letter graphemes,LTR,2–10lines and finite0–1000point gaps;validate glyph identity and expected/painted caps. Unsupported/omitted/stale cases stay located blockers. Master size checks precede the new style scan;lists/marks/overset/ownership/font consent/destination guards remain. E104 accepts finite drop-cap gaps within -1000..1000points without changing native documents or layout. Keep positive/negative bound,NaN,unsupported-initial/omission guards;replace the old -1 rejection fixture with genuinely out-of-range -1001. Native source metrics,styles,selection,layout/undo/resource/dirty state and prior export behavior remain unchanged. E105 adds original-source printable-ASCII all-caps text with live CSS casing,exact native metrics/features and per-run language validation.24 TTF/CFF normal/static-master text/cell rows cover English,adjacent normal text and authored Turkish dotted-I casing through full SLA reopening;16 guards reject non-ASCII/expanding source,small caps and mismatched inherited EPUB language. No Unicode replacement,language inference,source mutation or text rasterization. Broader casing/effects/typography/semantics/readers/platforms remain open. E106 extends one-to-one all-caps mapping to NFC/precomposed BMP Latin,Greek,Cyrillic letters. Preserve original Unicode and verify both individual clusters and complete emitted runs against native casing. Reject contextual Greek άι/ήταν differences,unsupported normalization/expansions/scripts and missing native all-caps glyphs before they can be skipped.64 positive/40 guard rows in four TTF/CFF normal/static-master text/cell contexts pass through full SLA reopening,including French,Greek,Cyrillic,Turkish and inherited-language fixtures. Broader Unicode/small-cap/typography/reader/platform acceptance remains separate. E107 adds bounded native synthesized small caps:keep original Unicode and measured full/reduced glyph sizes,clear reader font-variant and retain uppercase CSS.72 TTF/CFF normal/static-master text/cell rows verify60/75/90percent ratios,mixed normal text,precomposed languages,inherited language and combined flags through SLA reopening.48 guards include0/101percent cached-layout preferences and missing glyphs;previous all-caps output remains exact. Books appearance and IDENTITY selection pass,but AX M/INI size fragmentation leaves full-word continuity,clipboard/search and assistive behavior open. This does not complete X02-01 or the broader typography/reader/platform gates. E108 preserves word continuity across eligible native small-cap size spans with one live text parent and positioned tspan children;every source run,metric,font,clip,transform and object ID remains. Strict LTR/same-language/baseline/opaque/consecutive-unique-paint guards prevent unsafe grouping. Cross-size Greek Ήταν contextual casing fails actionably. 27 new writer scenarios,72 positive/52 native guards,28 affected Mac targets and144 clean EPUBCheck packages pass;9472 native runs/72 exact SLA pairs retained. Books75percent TTF and60percent CFF master-cell samples render both pages and select whole MINI across sizes without artificial aggregate AX spaces. Detailed AX can still expose only M:actual assistive semantics,clipboard/search,excluded contexts and wider typography/readers/platforms remain open. X02-01 stays partial. E109 adds document-lifetime fixed-layout export setup memory for ordinary metadata,destination,progression,spread and orientation after export attempts or real Go to source. Cancel discards new edits;changed source metadata invalidates only its dependent remembered fields. Unknown schema/invalid choice indices are ignored. Font snapshots,licence consent and substitution approval are never recalled;reflowable setup stays separate.13 new lifecycle rows plus7 existing workflow rows pass (22 QTest results including lifecycle). Tests verify successful/failed exports,destination races,invalid metadata,missing parents,two-document isolation and synthetic SLA save/close/reopen without session serialization. Eight lifecycle output files of the same synthetic publication pass official EPUBCheck5.4.0 without findings and preserve requested metadata/live text. All144 E108 small-cap packages/1152 resources remain exact after OPF timestamps only. Build,regression and checklist details are recorded in E109. No new reader or spoken-accessibility claim;no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. Persistent fixed-layout presets and wider workflow/reader/platform gates remain open. X04-02 advances to partial,not complete;13/22 fixed cases,1/5 fixed gates,26/44 checkpoints. Local only. E111 completes fixed-layout reusable page presets and the bounded native export workflow gate. Separate versioned fixed-layout preferences retain only progression,spread and orientation;publication fields,paths,fonts,licence/substitution permissions are excluded.32 names/80UTF16 units/64KiB and exact scalar ranges are bounded;malformed/unknown/cross-mode input rejects transactionally. Page Presets offers inert selection,explicit Apply,Save and No-default Replace/Delete confirmations. Stale preferences before actions or during confirmations cannot be clobbered;unusable-source callbacks refuse work. Actual isolated PrefsFile Unicode/XML save/reload and cross-document reuse pass. Save survives export Cancel;Apply preserves identity/path/consent and reruns preflight. Final all-target Mac build and31/31 affected CTests pass255.13s,including105 preset-codec,23 fixed-workflow,477 writer,106 all-caps and126 small-caps results plus existing reflowable session/preset checks. Final proof passes EPUBCheck5.4.0 with0findings and independent metadata/live-text checks;all144 prior small-cap packages/1152resources remain timestamp-only exact. Actual Qt850x650 offscreen panel capture is readable and unchanged between runs;no new Books/Thorium/native desktop or assistive certification. Persistence follows normal application-preference saves,not a new immediate-write/crash guarantee. E109+E111 close X04-02 and P7-X04:14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints;Phase7 stays incomplete. Local only,no VoiceOver/TTS/user-settings/real-document/GitHub/release changes.

  Evidence: E89, E90, E91, E92, E93, E94, E95, E96, E97, E98, E99, E100, E101, E102, E103, E104, E105, E106, E107, E108, E109, E111.

  CTest: `epub_fixed_workflow`, `epub_fixed_tables`, `epub_fixed_nested_tables`, `epub_fixed_master_tables`, `epub_fixed_font_identity`, `epub_fixed_font_features`, `epub_fixed_tabs`, `epub_fixed_dropcaps`, `epub_fixed_allcaps`, `epub_fixed_smallcaps`, `epubexporttests`, `epubexportpresetstests`.

  Finite acceptance cases (2/2 verified):

  - [x] **X04-01** — In-app explicit fixed/reflowable mode choice exposes appropriate page/spread/orientation/font settings and a separate actionable fixed-layout preflight; existing reflowable options and eligibility remain unchanged.

    [Evidence](epub-fixed-layout-foundation-2026-12-03.json) · 2026-12-03

  - [x] **X04-02** — Native export cancellation, failure, save/reopen settings and destination safety preserve source documents, existing archives and unrelated preferences. Font licence consent is never inferred or persisted accidentally.

    [Evidence](epub-fixed-presets-2026-12-07.json) · 2026-12-07

- [ ] **P7-X05 — Fixed-layout automated and reader proofs** — Partial; not complete

  Acceptance/scope: Validate representative mixed-content/facing-page/Indic-RTL output, selectable text, page navigation and appearance in the chosen readers; retain reproducible fixtures and expected results.

  Progress: E107 maps native synthesized small caps as original live Unicode with measured full/reduced glyph sizes and uppercase CSS,clearing font-variant small-caps to avoid double reader synthesis.72 TTF/CFF normal/static-master text/cell rows include60/75/90percent scaling,mixed normal text,French/Greek/Cyrillic/Turkish,inherited language and combined all-/small-caps flags through complete SLA reopening.48 guards retain source/context/normalization/expansion/missing-glyph protections and reject0/101percent cached-layout preferences. The newly supported small-caps rejection becomes an unsupported-shadow guard,not a weakened blocker. Final all-target build and28/28 affected Mac CTests pass364.77s,including450 writer,106 all-caps and122 small-caps results. All144 EPUBs pass official EPUBCheck without findings:288pages,9472 live-text elements,144 exact native fonts and72 timestamp-only exact SLA pairs. Sizes18/13.5/10.8/16.2px match native full/75/60/90percent paint;160 zero-advance trailing-whitespace runs retain source text. All128 earlier all-caps packages/1024resources remain exact after timestamps. Books9.0(6655) renders both physical pages of75percent ordinary TTF and60percent mixed-normal CFF master-cell proofs;IDENTITY visibly selects on Page2. AX exposes M/INI size fragments:full-word continuity,clipboard/search and actual assistive behavior remain open,not inferred from appearance. Offscreen/stale UI targets recover via visible coordinates/fresh View thumbnails;exact file imports and Home restoration confirmed. No VoiceOver/TTS/user settings/clipboard/annotations/bookmarks. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 checkpoints. Complex casing,semantics/readers/platforms remain open. Local only. E108 preserves word continuity across eligible native small-cap size spans with one live text parent and positioned tspan children;every source run,metric,font,clip,transform and object ID remains. Strict LTR/same-language/baseline/opaque/consecutive-unique-paint guards prevent unsafe grouping. Cross-size Greek Ήταν contextual casing fails actionably. 27 new writer scenarios,72 positive/52 native guards,28 affected Mac targets and144 clean EPUBCheck packages pass;9472 native runs/72 exact SLA pairs retained. Books75percent TTF and60percent CFF master-cell samples render both pages and select whole MINI across sizes without artificial aggregate AX spaces. Detailed AX can still expose only M:actual assistive semantics,clipboard/search,excluded contexts and wider typography/readers/platforms remain open. X02-01 stays partial. E109 adds document-lifetime fixed-layout export setup memory for ordinary metadata,destination,progression,spread and orientation after export attempts or real Go to source. Cancel discards new edits;changed source metadata invalidates only its dependent remembered fields. Unknown schema/invalid choice indices are ignored. Font snapshots,licence consent and substitution approval are never recalled;reflowable setup stays separate.13 new lifecycle rows plus7 existing workflow rows pass (22 QTest results including lifecycle). Tests verify successful/failed exports,destination races,invalid metadata,missing parents,two-document isolation and synthetic SLA save/close/reopen without session serialization. Eight lifecycle output files of the same synthetic publication pass official EPUBCheck5.4.0 without findings and preserve requested metadata/live text. All144 E108 small-cap packages/1152 resources remain exact after OPF timestamps only. Build,regression and checklist details are recorded in E109. No new reader or spoken-accessibility claim;no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. Persistent fixed-layout presets and wider workflow/reader/platform gates remain open. X04-02 advances to partial,not complete;13/22 fixed cases,1/5 fixed gates,26/44 checkpoints. Local only. E111 completes fixed-layout reusable page presets and the bounded native export workflow gate. Separate versioned fixed-layout preferences retain only progression,spread and orientation;publication fields,paths,fonts,licence/substitution permissions are excluded.32 names/80UTF16 units/64KiB and exact scalar ranges are bounded;malformed/unknown/cross-mode input rejects transactionally. Page Presets offers inert selection,explicit Apply,Save and No-default Replace/Delete confirmations. Stale preferences before actions or during confirmations cannot be clobbered;unusable-source callbacks refuse work. Actual isolated PrefsFile Unicode/XML save/reload and cross-document reuse pass. Save survives export Cancel;Apply preserves identity/path/consent and reruns preflight. Final all-target Mac build and31/31 affected CTests pass255.13s,including105 preset-codec,23 fixed-workflow,477 writer,106 all-caps and126 small-caps results plus existing reflowable session/preset checks. Final proof passes EPUBCheck5.4.0 with0findings and independent metadata/live-text checks;all144 prior small-cap packages/1152resources remain timestamp-only exact. Actual Qt850x650 offscreen panel capture is readable and unchanged between runs;no new Books/Thorium/native desktop or assistive certification. Persistence follows normal application-preference saves,not a new immediate-write/crash guarantee. E109+E111 close X04-02 and P7-X04:14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints;Phase7 stays incomplete. Local only,no VoiceOver/TTS/user-settings/real-document/GitHub/release changes. E112 adds a physical-page selector and fixed-layout page-root reading-order editor. Separate Integer ranks persist in native object attributes through SLA and undo/redo,without changing reflowable ranks,print geometry or stacking. Save is explicit;Cancel is read-only;Use Default clears only fixed ranks and supports stale/master/linked-context recovery. Independent text,image,table,group and anchored-content roots stay whole. Complete contiguous ranks are required;malformed,duplicate,partial,non-printing-stale or unsupported custom contexts block with located preflight errors. Ownership is checked before reset writes,so a foreign-owned item in a corrupt inventory cannot be touched. Default y/x ties match native layer order.26 focused results cover7 positive contexts/16 guards plus the actual dialog,with7 complete SLA pairs and exact per-SVG paint payload invariance.14 EPUB proofs pass official EPUBCheck5.4.0 without findings and independent logical-text/z-stack checks;all144 previous small-cap packages/1152resources remain timestamp-only exact. Final build,regression and checklist results are in E112. Qt offscreen dialog capture is readable;no new reader,keyboard or spoken-accessibility certification. Master and linked-story authoring,internal group/table/anchor order and broader semantics remain open. X03-01 remains partial;14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints unchanged. Local only,no VoiceOver/TTS/user-settings/real-document/GitHub changes.

  Evidence: E89, E90, E91, E92, E93, E94, E95, E96, E97, E98, E99, E100, E101, E102, E103, E104, E105, E106, E107, E108, E109, E111, E112.

  CTest: `epub_fixed_master_tables`, `epub_fixed_font_identity`, `epub_fixed_font_features`, `epub_fixed_tabs`, `epub_fixed_dropcaps`, `epub_fixed_allcaps`, `epub_fixed_smallcaps`, `epubexporttests`, `epub_fixed_workflow`, `epubexportpresetstests`, `epub_fixed_page_order`.

  Finite acceptance cases (0/3 verified):

  - [ ] **X05-01** — Reproducible native/writer fixtures cover mixed sizes, blank/facing pages, RTL progression, Indic/Arabic shaping, font snapshots, text selection/search, internal/TOC/page navigation and image/artwork placement. Official validator and independent payload checks pass.

  - [ ] **X05-02** — Actual Thorium and Apple Books page/zoom/navigation/rendering checks pass for the declared current proofs. Record failures without weakening criteria; no VoiceOver, preference change or all-reader/accessibility/platform claim is inferred.

  - [ ] **X05-03** — All-target build, applicable automated/native/Scripter/reflowable regressions, portable guards and scoped diff review pass after the final implementation. Native Windows/Linux and production release qualification remain separately tracked, not inferred from a Mac portable build.

## 5. Accessibility completion

- [ ] **P7-A01 — End-to-end document semantics** — Partial; not complete

  Acceptance/scope: Review headings, landmarks/navigation, table associations, note/back-link behaviour and reading order across the final supported content set.

  Progress: E41 preserves authored text languages through body/table/live-note export and adds equivalent native table roles. Role-only diagnostic LTR cell/header navigation passes twice, but combined native3 only reaches heading/Name. Primary-te diagnostic confirms Telugu body/header/note and Arabic speech; not final native4 table/backlink acceptance. Original standalone Arabic and wider table/reader checks remain open. User stopped spoken tests; VoiceOver Off and Books size restored. Prior E39/E40 scope retained.

  Evidence: E39, E40, E41.

- [ ] **P7-A02 — Accurate accessibility publication metadata** — Pending

  Acceptance/scope: Export supported accessibility metadata based on actual content/review. Do not claim unverified conformance or infer that filename descriptions are meaningful alternatives.

- [ ] **P7-A03 — Author review of descriptions, language and decorative roles** — Partial; not complete

  Acceptance/scope: Make remaining accessibility problems understandable and reviewable. Preserve the user's policy: missing image descriptions alone are warnings, filename fallback is permitted, and decorative roles are explicit.

  Progress: E41 retains explicit authored text language from direct/named styles in body/table/notes regardless of appearance CSS. Exact native te_IN alias -> te; distinct native English regions and authored te-IN retained; no script inference or default-dictionary leakage. Primary-te mixed diagnostic user confirms Telugu body/header/note speech and Arabic speech. Final native4 reader acceptance, standalone Arabic speech and broader author/fixed-layout review remain open. Image-description/decorative policy unchanged.

  Evidence: E20, E40, E41.

- [x] **P7-A04 — Real screen-reader verification** — Verified 2026-11-25

  Acceptance/scope: Record actual reader/screen-reader versions and results for navigation, tables, notes, images and Indic/RTL samples. Qt accessibility-enabled tests alone do not close this item.

  Progress: Thorium 3.5.1 / VoiceOver 10 (993), macOS 27.0.1: user confirms actual heading/note/backlink, table/header context, descriptions/decorative skip and named te/ar speech/note returns. New English-book proof 07f6693d confirms Telugu descriptions for all three image-frame placements after explicit image-local te labels. Accepted as named user-reported screen-reader samples, not automatic audio capture, every platform/language, custom-cover or future fixed-layout certification. VoiceOver restored off.

  Evidence: E19, E20.

## 6. Final package and reader acceptance

- [ ] **P7-V01 — Final reflowable EPUBCheck matrix** — Partial; not complete

  Acceptance/scope: Regenerate representative final-output proofs after the remaining changes, record validator/version/results, and resolve errors. Historical package checks are supporting evidence only.

- [ ] **P7-V02 — Final fixed-layout EPUBCheck matrix** — Pending

  Acceptance/scope: Validate final fixed-layout packages separately, including manifests, rendition/page metadata, links and resources.

- [ ] **P7-V03 — Multiple independent reader engines** — Partial; not complete

  Acceptance/scope: Record at least two independent reader engines with names/versions and results for the supported modes. Opening a book without checking appearance/navigation is not acceptance.

  Progress: E41 local language/role improvements have bounded Books diagnostic positives: role-only LTR headers twice and primary-te mixed Telugu/Arabic speech. Actual native3 heading/Name limitation and original standalone Arabic failure remain recorded; fresh native4 final reader acceptance paused at user request. Thorium evidence remains separately scoped. Generic AX-popup abort, default short rendering and wider settings/reader/mode acceptance remain open; Books7/10, no blanket certification.

  Evidence: E13, E14, E15, E16, E17, E18, E29, E30, E36, E37, E38, E39, E40, E41.

- [ ] **P7-V04 — Representative content and reader-setting matrix** — Partial; not complete

  Acceptance/scope: Review real and synthetic books covering Telugu/selected Indic, RTL, notes, tables, images, covers and artwork, with reader font-size/theme/orientation changes. Obtain user/specialist visual review where required.

  Progress: E41 adds local body/table/live-note language/alias and role tests with Plain/CSS/SLA reopening, Unicode safety and no-overwrite. Exact native4 reader acceptance paused when user requested VoiceOver stop; diagnostic positives are not generalized. Native switch Off/user confirms silent and Books default size restored. Full/portable/validator results and exact hashes are in E41 report. Native Windows/Linux and broader settings/default-render/fixed-layout matrix remain open.

  Evidence: E13, E14, E15, E16, E17, E18, E19, E20, E36, E37, E38, E39, E40, E41.

## 7. Cross-platform acceptance

- [ ] **P7-P01 — Current macOS native GUI acceptance** — Partial; not complete

  Acceptance/scope: Test the final built app in a normal desktop session: Light/Dark, keyboard/HiDPI, preflight correction/resume, both export modes and result actions. Existing offscreen Mac passes do not replace this.

- [ ] **P7-P02 — Current Windows build, runtime and GUI acceptance** — Pending

  Acceptance/scope: Build and run the final app on Windows, validate Qt plugin deployment, relevant integration tests and both EPUB workflows. Earlier installers do not certify the current code.

- [ ] **P7-P03 — Current Linux build, runtime and GUI acceptance** — Pending

  Acceptance/scope: Build and run the final app on Linux, validate dependencies, integration tests and both EPUB workflows. Record the distribution/architecture; local Mac portable tests are insufficient.

- [ ] **P7-P04 — Final portable matrix and architecture record** — Partial; not complete

  Acceptance/scope: Run the current portable suite on all three platforms and record toolchain/Qt/architecture. Any additional advertised architecture needs its own evidence, not an inference from Mac ARM64.

## 8. Required phase-closure gates

- [ ] **P7-C01 — Reviewed capability/limitation matrix and user guidance** — Pending

  Acceptance/scope: Document supported reflowable/fixed-layout cases, conversion choices and remaining limitations honestly. Resolve required scope decisions with the user; do not silently waive open items.

- [ ] **P7-C02 — Final regression, safety and evidence review** — Partial; not complete

  Acceptance/scope: Rebuild all final targets, run applicable full/portable/integration tests, review the final diff, verify source preservation/no-overwrite safety and record all warnings/known defects with durable evidence.

  Progress: Latest E32: final all-target Mac rebuild; full 120/120 (342.82s), rebuilt local portable 26/26 (1.41s), 63 neutral reading-order cases and 205 native EPUB workspace cases; checklist 7/7 and generated consistency checks. Twenty-four exact regenerated packages pass EPUBCheck; all non-OPF resources of the two reader samples match final proofs. Thorium actual mixed prose selection/order/continuation and rotated image visual check pass. First full run's old frame-rotation rejection was updated for the deliberately implemented capability, and the complete suite rerun with strengthened note/image split coverage. All six R gates, Books ambiguity, fixed layout and final platform/release/user review remain open. No GitHub write. E44 provides the latest local curve-change build, regression, validator/hash and scoped-diff evidence in its report. Current portable checks run on Mac only; final reader/Windows/Linux and phase-wide regression/sign-off requirements remain open. E45 provides the latest Colorize/integer-fidelity build and regression evidence, including105native tests,134validated packages and canonical-pixel comparisons. An earlier full run was interrupted after the parser bug was found and not accepted. Final full/hash/checklist results are recorded in E45; native platforms and phase-wide visual/sign-off gates stay open. E46 adds JPEG camera orientation/native pixel and48 page/anchor/group source/SLA contexts. Full regression/validator results are in its report; no reader or native Windows/Linux acceptance inferred. E47/RFL-27 adds semantic nested cell-local bullets/numbering, native per-cell counter refresh, strict stale/misplaced-marker and hierarchy checks, rich text/header/source preservation and12production/SLA/anchor/RTL contexts.29native checks,4writer and48production proofs pass;63validated packages. Marker/hanging-indent print geometry, fresh reader visual/selection and wider platform acceptance remain open.

  Evidence: E21, E22, E23, E24, E25, E26, E27, E28, E29, E30, E31, E32, E44, E45, E46, E47.

- [ ] **P7-C03 — Final user cross-check and phase sign-off** — Pending

  Acceptance/scope: Record final review after the other required checkpoints are verified, with no unresolved phase-blocking defects. Then update this record and announce phase completion explicitly; prepare GitHub handoff under the user's publication instructions.

## Reader subchecks — Thorium and Apple Books samples, not additional phase gates

- [x] **THR-01 — OTF keyboard footnote round trips** — Verified 2026-11-22

  Acceptance/scope: Exact a8a7dd6a OTF proof: keyboard-only entry, three note/backlink returns, Escape dismissal and reopening with call focus preserved.

  Evidence: E17.

- [x] **THR-02 — TrueType face/table/note sample** — Verified 2026-11-22

  Acceptance/scope: Inspect all four faces and table continuation in the exact TTF proof; activate its note/backlink using the keyboard.

  Progress: All four body styles and the four table rows are readable across two views. Keyboard-only Skip to content/Tab/Return opens the styled note; Tab/Return follows the backlink and restores call focus. One cycle, not a glyph-identity or shaping certification.

  Evidence: E18.

- [x] **THR-03 — Mixed-font face/table/note sample** — Verified 2026-11-22

  Acceptance/scope: Inspect all four faces and table continuation in the exact mixed TTF/CFF proof; activate its note/backlink using the keyboard.

  Progress: All four body styles and four table rows are readable across two views; keyboard entry opens the expected styled popup and follows its backlink to the same call with focus restored. One cycle; not per-glyph font tracing.

  Evidence: E18.

- [x] **THR-04 — Contents hierarchy and chapter targets** — Verified 2026-11-22

  Acceptance/scope: Review the nested contents in the depth-3 chapter proof and activate top-level, chapter and section targets; confirm displayed text.

  Progress: Reviewed level-1/2/3 hierarchy and activated Part Two, Chapter One and Section A. Each displays its expected heading; no specialist shaping acceptance inferred.

  Evidence: E18.

- [x] **THR-05 — Chapter movement and reading history** — Verified 2026-11-22

  Acceptance/scope: Use keyboard chapter movement and the reader's history return/forward after contents jumps; verify destination/source text.

  Progress: Ctrl+Shift+Left moves Part Two to Chapter Two; Ctrl+Shift+Right restores Part Two. History Back/Forward after contents jumps restores Chapter One/Section A respectively. History buttons, not keyboard-only history, tested.

  Evidence: E18.

- [x] **THR-06 — Text size, font and reading theme with restoration** — Verified 2026-11-22

  Acceptance/scope: Record original settings, review enlarged text, a reader font override and a dark reading theme on a synthetic proof, then restore and verify the original values.

  Progress: TTF proof: Original/100%/Neutral with text customisation off recorded. Enabled customisation, reviewed 150% Sans in light and Night views, then restored Original/100%/Neutral and customisation off. UI values and original serif appearance confirmed; layout/alignment/columns stayed at their defaults.

  Evidence: E18.

- [x] **THR-07 — Rich footnotes and endnote return** — Verified 2026-11-22

  Acceptance/scope: Open both footnotes and the endnote in the native-notes proof; verify distinct bodies and backlink return. Do not open external URI annotations.

  Progress: Calls (3), (4), [7] open their distinct expected bodies. Each internal backlink restores its own reference and explicit focus. Long popup content scrolls. Pointer activation checked; external HTTP/mailto annotations unopened.

  Evidence: E18.

- [x] **THR-08 — Nested note lists and numbering** — Verified 2026-11-22

  Acceptance/scope: Review the native-notes proof's nested bullets, restarted numbering and endnote-list boundaries; distinguish visual/list checks from specialist RTL and screen-reader acceptance.

  Progress: Scrolled rich footnote through nested bullets, 3.2/3.3 numbering, Roman/alpha and mixed-child lists. Endnotes contents target exposes an outer collection with separate internal lists; two views reach the final numbered item. Fixture RTL markers are visible but specialist RTL/assistive-technology acceptance remains open.

  Evidence: E18.

- [x] **THR-09 — PNG cover and accessible image description** — Verified 2026-11-22

  Acceptance/scope: Review the synthetic blue/gold PNG cover, cover/body navigation and exposed image description; no screen-reader or universal crop/resolution certification.

  Progress: Full blue cover with both gold bands displayed; native accessibility exposes its complete authored description. Reader forward opens the body and backward restores the cover/description. Initial unfocused Right key did not advance, so no cover keyboard-navigation pass is claimed.

  Evidence: E18.

- [x] **THR-10 — Complex tables and inline image/artwork matrix** — Verified 2026-11-22

  Acceptance/scope: Use representative span/header tables and inline images/artwork with wrap/caption cases; simple four-row font tables and cover images do not meet this requirement.

  Progress: Fresh production-export proofs reviewed: two-tier merged header and post-table image; cropped inline image text flow; two centred 125% captions; 60%-width above-line figure/right-aligned 150% caption; bordered and borderless red SVG rectangles. Native text/image/table structure and pagination inspected. This covers ordinary reflow wrapping, not unsupported print floating-wrap fidelity, all span cases, colourimetric equality or specialist accessibility.

  Evidence: E18.

- [x] **THR-11 — Indic/RTL and assistive-technology matrix** — Verified 2026-11-25

  Acceptance/scope: Use appropriate permitted fonts, specialist shaping review and actual assistive-technology navigation on representative content; visible Unicode text alone is insufficient.

  Progress: Named Telugu/Arabic full-font, visual and actual VoiceOver samples THR-13–19 pass; THR-20 now confirms Telugu image descriptions inside an English book after explicit language tagging. This closes the stated representative Thorium sample set, not every script/reader/platform or fixed-layout acceptance.

  Evidence: E19, E20.

- [ ] **THR-12 — Fixed-layout reader matrix** — Pending

  Acceptance/scope: After fixed-layout export exists, verify page geometry, navigation, orientation, fonts/images and accessibility separately; reflowable results cannot close this.

- [x] **THR-13 — Permitted Telugu/Arabic font packaging** — Verified 2026-11-22

  Acceptance/scope: Pin official static font payloads and full licences; production writer must preserve bytes, shaping tables and text/direction in uniquely identified synthetic EPUBs.

  Progress: Pinned official Noto Sans Telugu 2.005 and Noto Naskh Arabic 2.021 Regular static faces and complete OFL notices. Opt-in writer proof checks hashes, glyph coverage, GSUB/GPOS, exact font/text/control bytes, direction, notes, licence text and no-overwrite. Build and focused writer/proof tests pass 2/2; no fonts installed. Not linguistic/reader sign-off.

  Evidence: E19.

  CTest: `epub_script_reader_proofs`.

- [x] **THR-14 — Telugu/Arabic reader proof and sequence preservation** — Verified 2026-11-22

  Acceptance/scope: Open exact embedded-font proofs, review joining/marks and mixed-direction text, validate unchanged control sequences and EPUBCheck; this is not specialist sign-off.

  Progress: Opened exact Telugu/Arabic books in Thorium; inspected conjunct/mark and bidi screenshots and logical AX text. Production tests preserve exact ZWJ/ZWNJ sequences and font bytes. Both exact packages pass EPUBCheck 5.4.0 with zero messages. No per-glyph font tracing inferred.

  Evidence: E19.

- [x] **THR-15 — Specialist Indic/RTL visual acceptance** — Verified 2026-11-22

  Acceptance/scope: Obtain competent-language review for the named conjunct/mark and Arabic joining/bidi samples; do not generalize from visible Unicode or a single previous native-app proof.

  Progress: User approves visual Telugu 16479d36 and Arabic 1cea8e01 samples, including requested conjunct/marks and mixed-number order. Accepted as user visual review of those named samples, not independent linguistic auditing or all-script/all-font certification.

  Evidence: E19.

- [x] **THR-16 — Actual VoiceOver heading, note and backlink sample** — Verified 2026-11-22

  Acceptance/scope: Use actual VoiceOver, not only AX extraction, to announce the OTF proof heading, reach call 1, read its popup and follow the backlink to the same call.

  Progress: User confirms VoiceOver active and all four requested steps work in the a8a7dd6a OTF proof. Accepted as user-reported sample evidence; no automated speech recording or broader acceptance inferred.

  Evidence: E19.

- [x] **THR-17 — VoiceOver table and image semantics** — Verified 2026-11-22

  Acceptance/scope: Verify actual screen-reader table entry/header-cell context and authored image description versus decorative-image handling on named synthetic proofs.

  Progress: User confirms table/header context, English image descriptions and decorative cyclist skip in the named proofs. The separate Telugu pronunciation finding was retained as THR-20 and subsequently resolved with explicit image-language authoring in E20, not waived by this earlier scoped pass.

  Evidence: E19, E20.

- [x] **THR-18 — VoiceOver Indic/RTL reading and return order** — Verified 2026-11-22

  Acceptance/scope: Review actual screen-reader reading/navigation on the Telugu and Arabic proofs; note speech-language/voice limitations separately from logical content order.

  Progress: User confirms visual/speech/note return in both te-labelled Telugu and ar-labelled Arabic books. User-reported actual VoiceOver sample evidence, not automated speech capture. The later English-book image-description case is separately verified in THR-20/E20.

  Evidence: E19, E20.

- [x] **THR-19 — Named Telugu visual and VoiceOver sample** — Verified 2026-11-22

  Acceptance/scope: Review sample 16479d36 conjunct/vowel/joiner variants and actual Telugu speech plus note-return navigation in the te-labelled book.

  Progress: User confirms looks correct, Telugu speech and note return work. Native screenshot/content inspected. Exact named sample only, no all-Indic or Arabic acceptance inferred.

  Evidence: E19.

- [x] **THR-20 — Mixed-language image-description pronunciation** — Verified 2026-11-25

  Acceptance/scope: Verify explicit language handling for Telugu alt text inside an English-language publication; retain authored text and avoid automatic language guesses or blaming fonts/voices without evidence.

  Progress: Implemented explicit image-description language, inherited by default. Exact English-book proof 07f6693d preserves Telugu text with img-local lang/xml:lang=te; surrounding English captions/story stay unchanged. User confirms all three meaningful-image placements speak Telugu correctly and decorative image is skipped. EPUBCheck zero findings; writer/model/Scripter/persistence/undo tests pass. Whole-description language only, not per-word mixed-alt translation or automatic inference.

  Evidence: E19, E20.

  CTest: `epub_image_language`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`.

- [x] **ABK-01 — Books long LTR table border pagination** — Verified 2026-11-27

  Acceptance/scope: Review all five pages of exact current ltr-rowspan-long proof: compound/dash sides, changing inner seam, final words/neighbors and dotted bottom. Not every viewport/accessibility setting.

  Progress: Pages 1, 2–3 and 4–5 inspected with word200 and neighbor endings retained; final dotted bottom aligned. Exact production package, not ZIP rewrite.

  Evidence: E37.

- [x] **ABK-02 — Books native grouped RTL table continuation and fallback view** — Verified 2026-11-27

  Acceptance/scope: Review exact SLA-reopened rowspan-rtl-group-2 through five pages, mirrored sides/seams and following group prose; characterize expanded table separately. No selection or speech inference.

  Progress: All pages retain endings, final dotted boundary, Group tail and After. Expanded table retains text/fill and notice without advanced paint; Escape returns to paginated view. Drag did not establish selection.

  Evidence: E37.

- [x] **ABK-03 — Books hierarchical contents, targets and page keys** — Verified 2026-11-27

  Acceptance/scope: Inspect three-level contents, activate Section A and Part Two and verify correct heading/spreads plus Left/Right keys in exact current chapter-plan export.

  Progress: Indentation 0/1/2 exposed; Section A page3 and Part Two page5 visible. Left/Right restores 2–3 and 4–5 spreads. Does not certify keyboard-only note/link focus.

  Evidence: E37.

- [x] **ABK-04 — Books PNG cover, description and body after redraw** — Verified 2026-11-27

  Acceptance/scope: Inspect actual cover page rather than import animation, full exposed description and cover/body navigation. Preserve startup blankness separately, not unconditional first-open acceptance.

  Progress: Actual blue/gold cover and full description exposed. Initial body blank despite AX; Left to cover/Right back renders correct text. Post-redraw sample passes only; startup reliability remains ABK-06.

  Evidence: E37.

- [x] **ABK-05 — Books current rich notes and repeatable keyboard/backlink navigation** — Verified 2026-11-28

  Acceptance/scope: Open current notes/endnote and verify distinct rich bodies and repeatable same-call backlink return, including keyboard-only activation. Isolate reader/control failures.

  Progress: E38 retains three distinct rich bodies and matched XML graphs. E39 user confirms VoiceOver keyboard-only actual backlinks, not Escape: plain note1 three times returns page2/same-call focus; rich (3), [7], (4) each twice returns page1/correct-call focus without crash. CUA observes source pages; actual focus/repetition are named user-reported results, not audio/cursor capture or all-pointer/platform acceptance. Generic popup-area AX activation separately reproduces Books SIGABRT even in plain note and was stopped; normal CUA Tab remains unusable. That unresolved control route is not declared fixed or evidence of an EPUB backlink defect. Both OS switches restored Off; user confirms VoiceOver off. ABK-08 keeps broader assistive checks open.

  Evidence: E37, E38, E39.

- [ ] **ABK-06 — Books reliable short-publication first rendering** — Partial; not complete

  Acceptance/scope: Resolve or conclusively bound valid-short-book blank captured body, obtain user visual check, and verify any evidence-backed exporter fix. No dummy content, silent IDs/fonts or weakened tests.

  Progress: User confirms visible blankness; unchanged pinned W3C nav-access reproduces blank captured body with AX text, pointing away from Apscribe-only markup. Center/landmark/DOCTYPE/global-spread controls also fail. Four text-size increases render the unchanged short table in a full-width single-page view, but default-size controls remain blank. ABK-09 records this bounded reader workaround, not an exporter repair or reliable default first opening. In-app help added; no dummy content/IDs/fonts/spine rewrite. E88 reproduces the blank one-page view in the final native cluster-v3 Telugu initial proof with complete AX text; no preferences changed or workaround applied. The separate long nested-list proof renders through all four pages. Reliable short-publication first opening remains unverified.

  Evidence: E37, E38, E88.

- [ ] **ABK-07 — Books current font, text-size and theme matrix with restoration** — Partial; not complete

  Acceptance/scope: After permission, record baseline, test current representative proofs with font/size/theme changes, then restore and confirm originals. Historical other-reader results do not close this.

  Progress: Current user approves tests/restoration. One-step/four-step size, Quiet theme and temporary Customise inspection tested. Original theme/font and default size restored; Reset Font Size disabled, Bold off and Customise off confirmed. Columns remained Auto Set; picker not controllable, manual check parked without result. Broader successful font-override/dark/content/settings review still required; Qt help screenshots are not reader settings acceptance.

  Evidence: E37, E38.

- [ ] **ABK-08 — Books table selection, actual assistive technology and Indic/RTL acceptance** — Partial; not complete

  Acceptance/scope: Verify current table selection and actual Books screen-reader headings/table context/notes/descriptions/decorative skip/languages with competent Indic/RTL visual review. AX text and Thorium speech are not substitutes.

  Progress: E40 baseline positives/failures retained. E41 role-only exact LTR diagnostic passes both cell/header attempts, but actual native3 only reaches heading/Name. Primary-te diagnostic user confirms Telugu body/header/note and Arabic speech. Exact native dictionary alias mapping implemented with region safeguards and native4 Plain/CSS/SLA tests; actual final native4 speech/table navigation/backlink acceptance remains pending after user requested VoiceOver stop. Original standalone Arabic span/font/direction controls still fail. Native Off/user confirms silent; Books size reset/default confirmed; no more spoken testing without asking. Correct metadata/validator/diagnostic success is not all-reader acceptance. Keep unticked.

  Evidence: E37, E39, E40, E41.

- [x] **ABK-09 — Books independent short-view diagnosis and bounded text-size workaround** — Verified 2026-11-27

  Acceptance/scope: Confirm original blankness with user and compare a pinned unchanged independent short EPUB; test a content-preserving reader text-size workaround and restore baseline. Do not close ABK-06's default reliability requirement.

  Progress: User confirms blank. W3C nav-access bytes match five Git blob hashes and its valid one-page body also appears blank. Four rejected controls remain diagnostic only. Four Increase Font Size actions show the unchanged short table full-width; default controls still blank. Original/default settings restored; no EPUB repair claimed.

  Evidence: E38.

- [x] **ABK-10 — Books current footnote/endnote activation and Escape page returns** — Verified 2026-11-27

  Acceptance/scope: Activate actual source links (3), (4), [7], verify distinct expected popup bodies and Escape return to source page 1 without a crash. This is not backlink activation, keyboard-only entry or same-call focus acceptance.

  Progress: All three expected bodies open and Escape restores page 1. Exact source graph has three matched references/targets/backlinks; no new observed crash in this controlled path. Note4 scroll automation is unavailable, so full popup-body scrolling is not certified. External test annotations were not activated. ABK-05 stays partial.

  Evidence: E38.

## Completed reflowable implementation slices — not additional phase gates

- [x] **RFL-01 — Embedded raster sources plus BMP/static-GIF conversion** — Verified 2026-11-25

  Acceptance/scope: Linked/embedded PNG/JPEG/BMP/single-frame GIF preserve decoded pixels. Embedded originals can be removed before SLA reopen and EPUB export. Animated/malformed/oversized input fails clearly, without mutating native source/cache/scale. Broader formats and platform/reader acceptance belong to parent R04.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E21.

  CTest: `workspace_verification_epub`, `epub_image_frame_preflight`.

- [x] **RFL-02 — Image transforms, rectangular crops and explicit sRGB output** — Verified 2026-11-25

  Acceptance/scope: Ten named image-crop pixel cases, including IDML-style custom rectangle, use exact or native-sampler output without changing native state. Tagged colour converts to sRGB; untagged assumption is explicit. Generated proofs pass EPUBCheck, with rotation/fractional/clip reader samples. Masks/effects/frame rotation and wider coverage remain parent R05 work.

  Progress: RFL-12/E32 separately extends the matrix to rotated and bounded non-rectangular frame crops; masks/effects and print-colour policy remain parent work.

  Part of phase gate: P7-R05 (this slice does not close the parent gate).

  Evidence: E22, E32.

  CTest: `workspace_verification_epub`, `epub_mixed_reading_order`, `epub_inline_images`, `epub_image_language`.

- [x] **RFL-03 — Floating image, rectangle and table placement at text anchors** — Verified 2026-11-25

  Acceptance/scope: Production export preserves supported floating-object content at its text anchor, warns about lost print placement/wrap, and retains source text/options through SLA reopen. Verify nonzero print offsets/wrap, meaningful table headers/RTL and rectangle/image assets. Grouped/real-document/reader/platform cases remain parent R01 work.

  Progress: RFL-11/E32 extends promoted table/group/above-line placement to mixed ordinary body prose. Floating images still follow their inline anchor; print positioning is not inferred.

  Part of phase gate: P7-R01 (this slice does not close the parent gate).

  Evidence: E23, E32.

  CTest: `epub_inline_images`, `epub_anchored_rectangles`, `epub_anchored_tables`.

- [x] **RFL-04 — Grouped anchored content and editable member reading order** — Verified 2026-11-25

  Acceptance/scope: In isolated body paragraphs, preserve supported styled/linked text, image assets/captions/alt language/decorative roles, plain vector rectangles and semantic table headers/RTL through nested groups, all three anchor modes and SLA reopen. Expose group-local natural/custom order with Inspector/Python validation, undo/reset and source preservation. Reject unsupported members and malformed hierarchy rather than dropping them. Verify real native fixtures, negative cases, EPUBCheck and a named reader sample. Mixed-prose/effects/cross-scope and wider platform/real-document cases remain parent R01 work.

  Progress: RFL-11/E32 separately verifies mixed body prose around supported groups, while heading/list/effect/metric and cross-scope cases remain parent work.

  Part of phase gate: P7-R01 (this slice does not close the parent gate).

  Evidence: E24, E32.

  CTest: `epub_anchored_groups`, `epubreadingordertests`, `epubreadingorderdialogtests`, `workspace_verification_epub`.

- [x] **RFL-05 — Semantic table fills, cell padding and vertical alignment** — Verified 2026-11-25

  Acceptance/scope: With Preserve supported text appearance enabled, retain effective solid table/cell fills and shades, transparent cells over table fill, bounded physical per-side padding and top/middle/bottom alignment while keeping text, explicit headers, spans and RTL semantic. Verify inherited styles, all three anchor modes, direct/grouped tables, SLA round trips, source preservation, opt-out, malformed values, EPUBCheck and a named Thorium sample. Borders/print dimensions/effects and broader reader/platform/real-document acceptance remain parent R03 work.

  Part of phase gate: P7-R03 (this slice does not close the parent gate).

  Evidence: E25.

  CTest: `epub_table_appearance`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`, `epub_anchored_tables`, `epub_anchored_groups`.

- [x] **RFL-06 — Native-resolved single-line table borders** — Verified 2026-11-25

  Acceptance/scope: With appearance enabled, retain native-resolved solid/dashed/dotted borders, widths/colours/shades, explicit clears and invisible zero/None edges while keeping table text, headers/spans and RTL semantic. Test shared-edge width/tie/area/inheritance precedence, uniform merged sides, all direct/grouped anchor modes, source/SLA preservation, opt-out, invalid/compound/pattern/segmented rejection, EPUBCheck and named LTR/RTL/zero reader samples. Compound/segmented borders, exact print geometry and broader native-platform/reader/real-document acceptance remain parent R03 work.

  Part of phase gate: P7-R03 (this slice does not close the parent gate).

  Evidence: E26.

  CTest: `epub_table_borders`, `epub_table_appearance`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`, `epub_anchored_tables`, `epub_anchored_groups`.

- [x] **RFL-07 — Semantic paragraph shading and isolated list backgrounds** — Verified 2026-11-25

  Acceptance/scope: With appearance on, retain effective solid paragraph colour/shade in body/headings/lists, cell paragraphs and native notes, with inherited styles, blank minimum height, RTL and linked/grouped/anchored-group stories. Keep nested children unshaded and list markers beside own text. Verify opt-out, invalid metadata/colour/shade no-output errors, two SLA round trips, source preservation, no overwrite, EPUBCheck and named Thorium chapter/group/note/backlink samples. Exact print-column shading and broader reader/platform/CSS acceptance remain open parent work.

  Progress: Original promoted-block rejection was deliberate E27 scope, not permanent required behavior. RFL-09/E30 now supersedes it with positively tested semantic outer shading containers for isolated promoted tables/images/groups; native source preservation and malformed-value rejection remain required. Drop caps have their own RFL-08 acceptance.

  Part of phase gate: P7-R06 (this slice does not close the parent gate).

  Evidence: E27, E30.

  CTest: `epub_paragraph_shading`, `epub_native_notes`, `epub_notes`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`.

- [x] **RFL-08 — Ordinary drop caps with progressive initial-letter sizing** — Verified 2026-11-27

  Acceptance/scope: Appearance opt-in retains effective ordinary drop caps on body/headings/cells/native notes, with safe 2–99 lines and finite 0–1000 pt gap, unchanged Unicode/runs, RTL side, blank/short paragraphs and linked/grouped contexts. Verify fallback/initial-letter CSS, isolated table-width fix, native/production/SLA/negative/source-preservation/no-overwrite checks, EPUBCheck, Books/Thorium sizing/cell samples and note/backlink returns. Advanced effect styles/indents, lists/anchored combinations and broader script/reader/platform fidelity remain parent work.

  Part of phase gate: P7-R06 (this slice does not close the parent gate).

  Evidence: E28.

  CTest: `epub_drop_caps`, `epubexporttests`, `epubreadingordertests`, `epub_native_notes`, `epub_notes`, `epub_paragraph_shading`, `workspace_verification_epub`.

- [x] **RFL-09 — Semantic solid text containers and promoted paragraph shading** — Verified 2026-11-27

  Acceptance/scope: With appearance enabled, retain bounded solid rounded/rectangular frame fill/shade/opacity, single-line stroke and per-side insets around semantic text/tables/images. Verify standalone/uniform linked/grouped/anchored-group contexts, promoted shading, RTL, blank painted content, safe nesting/list/chapter boundaries, SLA/source preservation, opt-out, no overwrite, malformed/complex no-output failures, EPUBCheck and a named Thorium box/table/order/actual-text-selection sample. Explicit complex artwork conversion, differing linked boxes, Books visual ambiguity and broader reader/native-platform acceptance remain open parent/verification work.

  Progress: RFL-10/E31 adds separately verified explicit conversion for its bounded non-text shape matrix; advanced effects and broader acceptance remain open. The original E30 evidence and container contract are unchanged. RFL-11/E32 neutral tests additionally verify shared paragraph-background/frame containers across mixed promoted content. Earlier container evidence remains scoped, not a new Books or all-native-platform pass.

  Part of phase gate: P7-R02 (this slice does not close the parent gate).

  Evidence: E30, E31, E32.

  CTest: `epub_text_containers`, `epub_paragraph_shading`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`.

- [x] **RFL-10 — Explicit artwork conversion without flattening story text or tables** — Verified 2026-11-27

  Acceptance/scope: Explicitly convert only supported non-text closed shapes to bounded sRGB PNG: polygon/ellipse/custom path, regular polygon/arc, rotation, solid/linear/radial paints, gradient masks, opacity and single/compound/dashed borders with zero-width borders absent. Preserve alternatives/language/decorative role and reader width through Inspector/Python/SLA/undo. Verify native paint oracle and negative bounds/effects, source nonmutation, six direct/group/anchor contexts, neighboring semantic text/table retention, SLA reopen, invalid edits/metadata, no overwrite, EPUBCheck and actual Thorium story/table selection. Whole-group flattening is forbidden; unsupported advanced effects, print positioning and broader reader/native-platform acceptance remain open parent work.

  Part of phase gate: P7-R02 (this slice does not close the parent gate).

  Evidence: E31.

  CTest: `epub_artwork`, `epub_mixed_reading_order`, `epubreadingorderdialogtests`, `workspace_verification_epub`.

- [x] **RFL-11 — Semantic body-paragraph splitting around anchored blocks** — Verified 2026-11-27

  Acceptance/scope: Split only exported ordinary default-metric body prose around supported groups, semantic tables and above-line images. Preserve exact Unicode order, runs/positions, bookmark/reference and note-call data, image rebasing, shared shading/frame containers and source state, including multiple/adjacent tokens. Verify 20 placement cases plus note/image split coverage, nine installed initial/SLA-reopened production contexts, no overwrite, EPUBCheck and named Thorium actual prose selection/continuation. Headings/lists/drop caps/non-default spacing, cross-scope links/notes and complex group effects remain parent work.

  Progress: E33 strengthens this slice's native-state evidence: actual PageObject/FrameObject snapshots must be nonempty and compare exactly before/after preflight/export in each initial/reopened session. The earlier uppercase-tag assertion was ineffective and is corrected, not retrospectively counted. Twelve contexts now pass (including the original nine); RFL-13/RFL-14 separately add non-default metrics and cross-scope paragraph references.

  Part of phase gate: P7-R01 (this slice does not close the parent gate).

  Evidence: E32, E33.

  CTest: `epubreadingordertests`, `epub_mixed_anchors`, `epub_inline_images`, `epub_anchored_groups`, `epub_anchored_tables`, `workspace_verification_epub`.

- [x] **RFL-12 — Rotated and closed-path image frame crops** — Verified 2026-11-27

  Acceptance/scope: Extend the explicit frame-crop option to bounded frame rotation and closed custom clips, keeping integer rectangular sampling, source geometry/cache and sRGB policy. Verify 15 native transform cases including oblique/quarter frame turns, ellipse/triangle and combined rotation/flip/fractional clip against native alpha/appearance, malformed/NaN/bounds/effects negatives, an actual rotated anchored SLA round trip, EPUBCheck, native/export imagery and a Thorium oblique sample. Masks/effects, print proof/assigned colour and broader source/reader/native-platform cases remain parent work.

  Part of phase gate: P7-R05 (this slice does not close the parent gate).

  Evidence: E32.

  CTest: `workspace_verification_epub`, `epub_mixed_anchors`, `epub_mixed_reading_order`, `epub_image_frame_preflight`, `epub_inline_images`.

- [x] **RFL-13 — Shared paragraph spacing around promoted anchored blocks** — Verified 2026-11-27

  Acceptance/scope: Promote ordinary-body left/right/space-before/space-after values once around split group/table/above-line-image content, with RTL physical sides and prefix-only first-line indent. Preserve native text/metrics and opt-out behavior. Verify the twenty neutral placement cases, three non-default-metric installed/SLA contexts, strict writer negatives, EPUBCheck and actual Thorium prose selection. Headings/lists/drop caps remain parent work.

  Part of phase gate: P7-R01 (this slice does not close the parent gate).

  Evidence: E33.

  CTest: `epubreadingordertests`, `epubexporttests`, `epub_mixed_anchors`.

- [x] **RFL-14 — Cross-scope paragraph references through anchored groups** — Verified 2026-11-27

  Acceptance/scope: Resolve native paragraph references from grouped children to outer/separate stories and back into direct/nested anchored groups. Bound document inventory/scan, avoid mutating mark caches and defer target existence only for internal fragment assembly; final book validation stays strict. Verify six mode/nesting production/SLA contexts, duplicate/missing/malformed/excluded targets, no overwrite, EPUBCheck and actual Thorium navigation in both directions. Cross-scope note bodies remain separate work.

  Part of phase gate: P7-R01 (this slice does not close the parent gate).

  Evidence: E33.

  CTest: `epubreadingordertests`, `epub_cross_scope`, `epubexporttests`.

- [x] **RFL-15 — Relative fixed/grid leading in semantic text, cells and notes** — Verified 2026-11-27

  Acceptance/scope: With supported appearance enabled, convert finite fixed leading and baseline-grid step to a bounded unitless font-relative line-height; automatic leading stays reader-controlled. Preserve native styles/guide grid and report loss of fixed baseline alignment. Verify body/group/cell/note writer paths, RTL, native malformed cases, six production/SLA contexts, opt-out behavior, no overwrite, EPUBCheck and a named Thorium grouped-grid visual sample. This is not reproduction of print grids or all mixed-size/effect typography.

  Part of phase gate: P7-R06 (this slice does not close the parent gate).

  Evidence: E33.

  CTest: `epub_leading`, `epub_native_notes`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`.

- [x] **RFL-16 — Bounded native image effects on export-local cropped pixels** — Verified 2026-11-27

  Acceptance/scope: Only with frame-crop opt-in, reproduce invert, grayscale, brightness, contrast, posterize and bounded blur in native order on a source-independent sRGB copy. Validate effect count/parameters before legacy kernels; retain original source policy when crop is off. Verify 25 native positive/negative rows including alpha/order/flip, actual native kernel parity and manual pixel probes, six production page/anchor/group effect/mask contexts before/after SLA reopen, cache/source safety, no overwrite, EPUBCheck and a Thorium ordered-effect visual sample. Sharpen, tone/curve effects, wider bounds/performance and print-colour policy remain open.

  Part of phase gate: P7-R05 (this slice does not close the parent gate).

  Evidence: E33.

  CTest: `workspace_verification_epub`, `epub_image_effects`, `epub_image_frame_preflight`.

- [x] **RFL-17 — Linear/radial image gradient masks without source-cache mutation** — Verified 2026-11-27

  Acceptance/scope: Frame-crop opt-in supports bounded linear/radial alpha/luminance masks, local/named gradients and valid RGB palette stops. Snapshot values rather than drawing/cloning the source item. Verify fifteen native rows with exact alpha/bounded RGB against native drawing, named-cache safety, flips/rotation, missing/invalid/excessive/pattern negatives, production/SLA masked contexts, EPUBCheck and a Thorium alpha-ramp sample. Process-colour soft-proof luminance, pattern masks and wider platform/reader acceptance remain parent work.

  Part of phase gate: P7-R05 (this slice does not close the parent gate).

  Evidence: E33.

  CTest: `workspace_verification_epub`, `epub_image_effects`.

- [x] **RFL-18 — Compound table strokes and native dash presets on semantic cells** — Verified 2026-11-27

  Acceptance/scope: With supported appearance enabled, retain the native 1–37 preset range: ordinary single solid/dashed/dotted sides keep existing CSS output; compound layers and presets 4–37 use decorative vectors on semantic cell sides. Keep canonical colours, native point dash arrays in vector output, zero/None/NoPen invisibility, headers/text and source state. Verify all native preset cases, six-pattern horizontal/vertical LTR/RTL pixel probes, strict writer/model negatives, seven advanced cases across twelve production/SLA contexts, no overwrite, EPUBCheck and named Thorium header/selection/border samples. This does not preserve reader-CSS dash spacing, continuous print dash phase/corner joins or certify every preset visually, reader or platform.

  Progress: E36/RFL-21 supersedes the historical whole-side SVG renderer with fragment-aware shared-grid point gradients and an explicit reader-capability warning/fallback. Native point stroke/preset/source contracts remain; updated independent CSS-strip/native-paint probes and all preset/production cases pass. Ordinary CSS remains unchanged. This does not claim universal older-reader styling or print-exact phase/joins.

  Part of phase gate: P7-R03 (this slice does not close the parent gate).

  Evidence: E34, E36.

  CTest: `epub_table_borders`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`.

- [x] **RFL-19 — Nonuniform merged borders with exact semantic-cell-side ownership** — Verified 2026-11-27

  Acceptance/scope: Resolve native seams before paint and find a non-overlapping whole-cell-side cover, allowing row/column-spanned sides to use the neighboring cells' actual reflowed dimensions. Never substitute native row-height percentages, scripts or rasterized text. Verify LTR/RTL row/column variants, source nonmutation, duplicate/reservation/model failures, aligned production/SLA cases and no-output rejection of genuinely interleaved nonuniform spans. Verify selectable text, exposed headers and unequal-height segment alignment in Thorium. Interleaved spans without a valid cover, long-cell fragmentation and wider reader/platform cases remain parent work.

  Progress: E35/RFL-20 supersedes the historical interleaved no-output rejection with an explicit shared-grid/gradient path and capability warning. E34 remains the dated whole-cell-side coverage evidence; its rejection-only cases are no longer the current contract. Whole-side SVG long-cell fragmentation and broader reader/platform acceptance remain open. E36/RFL-21 also migrates whole-side paint to shared tracks, closes the tested whole-side pagination gap and corrects the captionless fallback. Native interval coverage/ownership is unchanged; wider reader/platform acceptance remains open.

  Part of phase gate: P7-R03 (this slice does not close the parent gate).

  Evidence: E34, E35, E36.

  CTest: `epub_table_borders`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`.

- [x] **RFL-20 — Interleaved merged-cell borders on shared reflow-sized tracks** — Verified 2026-11-27

  Acceptance/scope: For interleaved nonuniform row/column spans without a whole-cell-side cover, retain native shared-edge ownership as bounded logical grid segments. Use semantic HTML/ARIA table/header/cell structure, text-sized CSS Grid tracks and layered point-gradient borders, never print-height percentages, scripts or flattened text. Verify 28 direct/grouped LTR/RTL placement/header contexts, initial and SLA-reopened source/anchor snapshots, opt-out/no-overwrite, strict model/writer negatives, EPUBCheck and scoped Thorium RTL/group/header/actual-selection and five-page tall-cell continuation. Readers lacking CSS Grid/display:contents get an explicit visible compatibility notice and retain table text. This does not certify other readers, all fragmentation/viewport cases, screen-reader keyboard navigation or native Windows/Linux; parent remains partial.

  Progress: E36/RFL-21 reuses this track renderer for whole-side borders and fixes its inherited captionless fallback positioning plus generated-English language/direction. Existing interleaved native/model/production tests rerun successfully. E35 remains the dated original implementation evidence; wider acceptance stays partial.

  Part of phase gate: P7-R03 (this slice does not close the parent gate).

  Evidence: E35, E36.

  CTest: `epub_interleaved_borders`, `epub_table_borders`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`.

- [x] **RFL-21 — Whole-side border pagination on semantic reflow tracks** — Verified 2026-11-27

  Acceptance/scope: Replace absolute whole-side border SVGs with shared text-sized tracks and layered point gradients, retaining native seam ownership, clearance, colours/dashes, source state, headers/spans and selectable text. Verify short/long ordinary rows, rowspans and colspans in LTR/RTL, 36 native direct/grouped/placement/SLA contexts, strict model/writer negatives, ordinary CSS/opt-out/no-overwrite, all native presets and independent CSS/native point-kernel probes. Validate exact packages with EPUBCheck and final-source Thorium four-page LTR rowspan, RTL colspan and grouped RTL anchor continuation, actual multilingual selection, semantic AX and two forced-unsupported-CSS notices. Fix captionless notice placement/language without changing authored content. Complex borders now explicitly require CSS Grid/display:contents; unsupported readers retain text with a notice, not guaranteed border styling. This is not all-reader/viewport/screen-reader/native-platform or print-exact phase/join acceptance; parent remains partial.

  Part of phase gate: P7-R03 (this slice does not close the parent gate).

  Evidence: E36.

  CTest: `epub_whole_side_borders`, `epub_table_borders`, `epub_interleaved_borders`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`.

- [x] **RFL-22 — Bounded native sharpening in reflowable image conversion** — Verified 2026-11-29

  Acceptance/scope: Preserve explicit finite native sharpening through crop/effect conversion with pixel/alpha/chain checks, strict parameter and aggregate-work bounds, original-byte opt-out and page/anchor/group initial/SLA-reopened/no-overwrite safety. Validate exact EPUBs and visually review image rendering and selectable surrounding/group text in an independent reader without changing user settings. Reader startup failures are not visual acceptance.

  Progress: Implementation,42 native tests,12 initial/reopened production contexts,37 EPUBCheck inputs and local portable tests pass. Final full regression is recorded in E42. Thorium imported the exact grouped sharpen+mask proof but failed reader initialization; previously imported control also fails and restart service times out. Visual/text-selection acceptance remains open; no VoiceOver/settings changes. E53 now supplies exact native Thorium sample acceptance described in the linked reader report: visible resources/flow and stated actual selections,with unchanged settings and proof hashes matching prior validation. Only the representative slice is complete; no all-reader,screen-reader,print or native-platform certification.

  Part of phase gate: P7-R05 (this slice does not close the parent gate).

  Evidence: E42, E53.

  CTest: `workspace_verification_epub`, `epub_image_effects`.

- [x] **RFL-23 — Drop-cap paragraphs with following inline images** — Verified 2026-12-03

  Acceptance/scope: Preserve semantic selectable body/heading drop caps with following inline images, supported RTL/multiple/group cases, complete Unicode units, image alternatives/resources and native state through SLA reopening. Retain appearance opt-out/no-overwrite safety and explicit leading/unsupported-combination guards. Verify model/writer/native/validator output plus actual reader visual flow and text selection; XML/browser output alone is not reader acceptance.

  Progress: E88 replaces reader ::first-letter splitting with one complete Unicode initial outside character/semantic wrappers. Native inline-heading, inline-multiple and inline-grouped proofs show the initial, live images and following mixed-script prose/group tail. Actual range/Select All includes complete క్షి, combining accent, Arabic and emoji; separate current native styled/Plain Telugu proofs double-click-select exactly క్షి, and an RTL cell selects exactly العربية. Exact source Unicode and initial ownership are independently asserted across666packages and250complete reopenpairs; final147Mac/345writer/408sanitized neutral regressions pass. Earlier failed summaries/controls are retained in E43/E53/E54/E59/E88, not rewritten. This closes finite visual/selectable-content acceptance only: AX can normalize whitespace around floats/images, clipboard whitespace is untested, and Books short-view/actual speech/AT/platform qualifications remain explicitly open in their own gates.

  Part of phase gate: P7-R01 (this slice does not close the parent gate).

  Evidence: E43, E53, E54, E59, E88.

  CTest: `epub_drop_caps`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`.

- [x] **RFL-24 — Bounded native RGB tone-curve image conversion** — Verified 2026-11-29

  Acceptance/scope: Preserve supported native RGB tone curves via export-local image conversion, with strict finite ordered points/flags/work-input limits, native pixel/alpha and independent goldens, ordered effects, original-byte opt-out/source-state safety, page/anchor/group/mask/SLA/no-overwrite tests and exact validated packages. Review representative final images/flow and surrounding selectable text in a reader. Do not claim print-CMYK/coloured-tone or all-reader fidelity from native pixel tests alone.

  Progress: 68native checks and24 initial/reopened production contexts pass;70exact EPUBs validate,3source/70package hashes and8stable asset groups audited. Portable-on-Mac26/26; final full regression in E44. Fresh reader visual/text-selection review remains open; no VoiceOver/UI/settings actions this pass. Prior E42/E43reader constraints are historical, not retested here. E53 now supplies exact native Thorium sample acceptance described in the linked reader report: visible resources/flow and stated actual selections,with unchanged settings and proof hashes matching prior validation. Only the representative slice is complete; no all-reader,screen-reader,print or native-platform certification.

  Part of phase gate: P7-R05 (this slice does not close the parent gate).

  Evidence: E44, E53.

  CTest: `workspace_verification_epub`, `epub_image_effects`.

- [x] **RFL-25 — Named RGB process Colorize and native integer fidelity** — Verified 2026-11-29

  Acceptance/scope: Preserve native RGB process Colorize with strict name/shade/size/model/process validation, Unicode and long names, full pixel/alpha and independent goldens, raw source/palette/cache safety, original-byte opt-out, ordered effects, masked page/anchor/group SLA/no-overwrite checks and validated packages. Match fully consumed native effect integers rather than decimal reinterpretation, preserving canonical output. Review representative final coloured images/flow and actual surrounding text selection in a reader; no print-CMYK or unverified reader claim.

  Progress: Implementation/native105 and48initial/reopened contexts pass;134EPUBCheck inputs,3source/134package hashes,16stable asset groups and103canonical images unchanged. Native numeric parser discrepancy010=8not10 corrected; partial/junk tokens remain rejected. Full regression recorded in E45. Fresh reader visual/selection acceptance remains open; no VoiceOver/UI/settings action this pass. E53 now supplies exact native Thorium sample acceptance described in the linked reader report: visible resources/flow and stated actual selections,with unchanged settings and proof hashes matching prior validation. Only the representative slice is complete; no all-reader,screen-reader,print or native-platform certification.

  Part of phase gate: P7-R05 (this slice does not close the parent gate).

  Evidence: E45, E53.

  CTest: `workspace_verification_epub`, `epub_image_effects`.

- [x] **RFL-26 — Camera JPEG EXIF orientation before native frame crop** — Verified 2026-11-29

  Acceptance/scope: Apply native camera orientation to JPEG pixels before opt-in frame crop/effects, preserving source JPEG bytes/metadata when conversion is off. Verify all8 transformations, both EXIF byte orders, linked/embedded original removal, independent/native pixel and geometry agreement, crop/flip/effect order, page/anchor/group SLA reopening and source state, no-overwrite and exact EPUBCheck packages. Review representative final camera images/flow in a reader; do not claim all-format orientation, separate-cover normalization or fresh reader acceptance from pixels alone.

  Progress: 32native checks and48production contexts pass;120native and144production proofs retained. All8orientations, linked/embedded paths, big-endian controls, absent/invalid tags and four render variants verified. Exact original JPEG opt-out, source object/byte/cache safety and semantic prose/group text retained. Final regression/validation evidence in E46. Fresh reader visual review remains open; no VoiceOver/UI/settings action. E53 now supplies exact native Thorium sample acceptance described in the linked reader report: visible resources/flow and stated actual selections,with unchanged settings and proof hashes matching prior validation. Only the representative slice is complete; no all-reader,screen-reader,print or native-platform certification.

  Part of phase gate: P7-R05 (this slice does not close the parent gate).

  Evidence: E46, E53.

  CTest: `workspace_verification_epub`, `epub_jpeg_orientation`.

- [x] **RFL-27 — Semantic nested lists inside table cells** — Verified 2026-11-29

  Acceptance/scope: Preserve bounded cell-local native bullets/numbering as real ul/ol/li without rasterizing text or guessing counters. Validate local hierarchy, marker location/labels, cell-boundary reset, supported rich text/direction/appearance and header semantics. Refresh native local cell counters/widths safely; test direct/grouped all-anchor-mode LTR/RTL initial/SLA/appearance/no-overwrite and exact packages. Review final representative lists/text selection/flow in a reader; marker fonts/offsets/effect indentation/drop caps and unverified print or reader equivalence must not be silently accepted.

  Progress: Native29/29 and writer3/3 pass (four packages,56negative checks plus style opt-out);12production contexts xinitial/reopen xappearance on/off produce48passing exports. Native ? placeholder and independent cell counter tests pass.63packages validate,10source/63package hashes and24reopened-table groups/178semantic lists pass audit. Fresh reader visual/selection review remains pending; no VoiceOver/UI/settings changes. E53 now supplies exact native Thorium sample acceptance described in the linked reader report: visible resources/flow and stated actual selections,with unchanged settings and proof hashes matching prior validation. Only the representative slice is complete; no all-reader,screen-reader,print or native-platform certification.

  Part of phase gate: P7-R03 (this slice does not close the parent gate).

  Evidence: E47, E53.

  CTest: `workspace_verification_epub`, `epubexporttests`, `epubreadingordertests`, `epub_table_lists`.

- [x] **RFL-28 — First-only drop caps around promoted body-paragraph objects** — Verified 2026-11-29

  Acceptance/scope: Retain a single drop cap on opening source text before image/table/group block promotion, preserve order/semantics/rich text/source/SLA/no-overwrite, shared margins and shading, and clear cap on continuations/promoted resources. Keep leading objects and unsupported heading/list semantics explicit. Verify native/model/writer/production/EPUBCheck and representative actual reader selection/flow without changing user settings.

  Progress: 31native,65neutral,67writer and24initial/plain/reopened contexts (72EPUBs) pass; full128/128,portable26/26. Custom images stay inline per existing policy, not falsely called block promotions. Reader cannot launch; visual/selection remains open. Exact first-step source snapshot and logs in E48. Six-gate closure active, not complete. E50 fresh native Thorium3.5.1 reviews actual reopened image/table/group proofs: one initial clears before blocks, shared shading/order, semantic table and selected cell/group/continuation text. Initial double-click visibly highlights O+pening; AX summary omitsO, so broader AT/speech/copy review stays open. Narrow stated sample acceptance complete; no parent tick.

  Part of phase gate: P7-R01 (this slice does not close the parent gate).

  Evidence: E48, E50.

  CTest: `epub_dropcap_blocks`, `epub_drop_caps`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`.

- [x] **RFL-29 — Cross-scope grouped native footnotes/endnotes with SLA integrity** — Verified 2026-11-29

  Acceptance/scope: Retain live native note bodies/calls across grouped anchors, source integrity, exact reciprocal links, native save/reopen and explicit omissions; verify native/model/writer/package/reader behavior without silently losing notes.

  Progress: 32contexts,128EPUBs,EPUBCheck and reciprocal graph audit pass; fullMac129/129,portable26/26. Native zero-number and invalid story-endnote page lookup fixed; source snapshots retained. Preset discovery/omission UX review and fresh reader/platform verification remain open. No gate tick. E50 fixes grouped-note preset discovery/omission with32style-bearing contexts,128clean packages, focused9/9 and final fullMac129/129. Native Thorium verifies grouped endnote and grouped-body footnote, each three real keyboard backlink returns restoring source call/focus; exact live body/group prose selectable. Narrow group-note slice complete; unsupported note forms, platform/AT and broader gate stay open.

  Part of phase gate: P7-R01 (this slice does not close the parent gate).

  Evidence: E49, E50.

  CTest: `epub_grouped_native_notes`, `epub_native_notes`, `epub_notes`, `workspace_verification_epub`.

- [x] **RFL-30 — Semantic list-hosted anchored images, tables and groups** — Verified 2026-11-29

  Acceptance/scope: Keep promoted blocks and text fragments inside their original bounded semantic list item, preserving source order, native counters/labels, rich text, metrics and nonmutation; validate packages and representative real-reader selection/flow.

  Progress: 72native contexts xinitial/reopened xappearance produce288packages;4writer packages,all292EPUBCheck-clean,144exact reopened chapter/CSS comparisons. Native74/neutral163/writer68,fullMac130/130480.87s,portable26. Three final Thorium samples verify nested numbering/table selection,RTL group flow/selection and image continuation selection. Forbidden CSS and alignment errors corrected before final regeneration. No whole-gate, speech/AT, exact print-marker or native Windows/Linux certification.

  Part of phase gate: P7-R01 (this slice does not close the parent gate).

  Evidence: E51.

  CTest: `epub_list_anchored_blocks`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`.

- [x] **RFL-31 — Process-CMYK multi-tone conversion and isolated native ink curves** — Verified 2026-11-29

  Acceptance/scope: Prevalidate bounded process-CMYK duotone/tritone/quadtone inks/shades/curves, retain native per-ink contributions and source safety, make the RGB approximation explicit, and verify independent mixed/clipped pixels, production SLA/masks/groups, packages and representative reader selection.

  Progress: Two reproduced native curve-cross-contamination errors fixed.84independent kernel cases plus225effect rows and2lifecycle pass311/311;full131/131 on identical product source,expandedfocused4/4,portable26.206EPUBs0findings,66exactreopenpairs,134priorassetsunchanged. Three exact Thorium samples show image/alpha/order and selectable text. Process-CMYK approximation only, not ICC/spot-ink proofing; other ink/profile/pattern/reader/platform requirements remain open.

  Part of phase gate: P7-R05 (this slice does not close the parent gate).

  Evidence: E52.

  CTest: `image_multitone_kernels`, `epub_image_effects`, `workspace_verification_epub`.

- [x] **RFL-32 — Authored paragraph font bases for relative typography** — Verified 2026-11-29

  Acceptance/scope: Use bounded native paragraph font sizes as actual p/h1–h6/li bases when preserving appearance; retain local run overrides, split/group/cell/note ownership and reader-default opt-out. Verify native/SLA/source/output safety, packages and representative reader scale/flow. This does not certify first-initial AX/copy/speech or all marker/print typography.

  Progress: 24paragraph and32grouped-note contexts,58native/163neutral/69writer;225EPUBCheck-clean packages and112byte-identical complete XHTML reopenpairs. FullMac132/132648.54s and portable26/26 pass. Three exact native Thorium samples show heading12pt,group24pt andtable-cell8pt initial scale/flow with unchanged settings. Ineffective span wrappers rejected; first-initial/script/AT and wider parent gates remain open.

  Part of phase gate: P7-R06 (this slice does not close the parent gate).

  Evidence: E54.

  CTest: `epub_paragraph_font_base`, `epub_grouped_native_notes`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`.

- [x] **RFL-33 — Own-line images and canonical artwork within intact headings** — Verified 2026-11-29

  Acceptance/scope: Keep a single semantic h1–h6 around own-line phrasing image anchors, preserving source text/order, descriptions/captions, chapter labels and native state. Verify native/model/writer/SLA/no-overwrite, packages and real-reader flow/selection/TOC. Heading-hosted tables/groups remain separate parent work.

  Progress: 216clean packages across36native and72writer contexts,72exact reopenpairs; final combined133Mac/26portable tests. Five exact Thorium proofs verify leading/multiple/grouped/RTL/opt-out/SVG samples and text-only single heading TOC navigation. No first-initial/script/speech/Books/native-platform certification.

  Part of phase gate: P7-R01 (this slice does not close the parent gate).

  Evidence: E55, E56.

  CTest: `epub_heading_images`, `epubreadingordertests`, `epubexporttests`, `workspace_verification_epub`.

- [x] **RFL-34 — Authored list marker font bases and child direction** — Verified 2026-11-29

  Acceptance/scope: Preserve bounded authored font bases on promoted semantic li elements, reset nested/sibling bases independently, and retain authored child direction inside RTL list owners without altering text. Verify bounds/opt-out, native/SLA/source/no-overwrite, packages and paired reader sizing/direction/selection. Separate marker styles and print geometry remain parent work.

  Progress: 96native contexts,384native/20writer/2diagnostic packages,406clean EPUBCheck,192exact complete reopenpairs,216heading payloadsets unchanged. Neutral211/writer95/native134,final fullMac133/133684.01s,portable26/26. Five Thorium actual/control samples confirm24/8pt bases, LTR group reset, selectable text and distinct-ID opt-out. VoiceOver/preferences unchanged.

  Part of phase gate: P7-R06 (this slice does not close the parent gate).

  Evidence: E56.

  CTest: `epub_list_anchored_blocks`, `epubreadingordertests`, `epubexporttests`, `workspace_verification_epub`.

- [x] **RFL-35 — Explicit bounded single/cross/triple hatch artwork conversion** — Verified 2026-11-29

  Acceptance/scope: Convert only opted-in closed-shape hatch artwork to sRGB PNG, retaining native type/spacing/angle/colours/background/rotation/opacity/gradient masks and image alternatives or decorative role. Bound hatch work; preserve story/group text, source/SLA/no-overwrite. Verify independent native rendering, invalid cases, packages and real-reader flow/selection. Patterns/mesh/shadows/blends/group compositing remain parent work.

  Progress: 70focused checks,18production contexts/72native plus32oracle packages;104EPUBCheck-clean and36exact complete reopened payloadpairs. Exact alpha andexisting1levelblack/whitecompositebounds retained using aligned raster grid for masked hatches. Final134Mac/26portable tests. Three Thorium proofs verify single/rotated grouped cross/masked decorative triple artwork and exact continuation/group selections. No VoiceOver/settings/native-platform certification.

  Part of phase gate: P7-R02 (this slice does not close the parent gate).

  Evidence: E57.

  CTest: `epub_hatch_artwork`, `epub_artwork`, `workspace_verification_epub`.

- [x] **RFL-36 — Bounded native raster pattern masks and stable preview offsets** — Verified 2026-11-29

  Acceptance/scope: Retain selected frame-crop native cached pattern alpha/luminance/inverted masks, authored transforms/mirrors and image-scale mapping without changing source resources. Validate bounds/singular/missing resources, native preview/full-resolution drawing, RGB/RGBA composition,SLA/source/no-overwrite, packages and real-reader flow/selection. Cache resolution/print-profile and vector-source fidelity remain explicit parent work.

  Progress: 96positive contexts,10malformed cases and2lifecycle:108focused pass;384EPUBCheck-clean packages,192complete normalized reopenpairs,288RGBpayloadsets unchanged. Native preview drift and full-resolution scaling fixed, exact alpha andexisting1levelcompositing bound retained. FullMac135/135565.40s on product-identical code beforeRGBA fixture expansion,portable26/26. Five Thorium samples verify stated mask/flow and exact After/group selections; long-tail drag not certified. No VoiceOver/settings/Books/native-platform certification.

  Part of phase gate: P7-R05 (this slice does not close the parent gate).

  Evidence: E58.

  CTest: `epub_pattern_masks`, `epub_image_effects`, `workspace_verification_epub`.

- [x] **RFL-37 — Bounded named drop-cap character styles and host-base sizing** — Verified 2026-11-30

  Acceptance/scope: Map supported named/inherited initial font face, RGB fill/shade, tracking and automatic decorations with direct overrides; preserve native/SLA text/styles, host sizing, semantic containers, appearance opt-out and no-overwrite. Verify unsafe-style guards, neutral/writer/native/packages and exact real-reader samples. Other effects/indents, first-initial accessibility/copy, native named-note matrix and broader reader/script/platform fidelity remain parent work.

  Progress: Named drop-cap appearance with host-base sizing and normal-value resets;15native guards,24production contexts,96native packages plus2writer packages:98EPUBCheck-clean,48normalized complete reopenpairs. Focused56,writer96,neutral211,portable26 and fullMac136/136 pass. Five exact Thorium samples verify stated colours/underlines, heading/cell/group placement, ordinary text selection and appearance opt-out. First-initial AX/copy/speech and wider scripts/readers/platforms remain open. Local only.

  Part of phase gate: P7-R06 (this slice does not close the parent gate).

  Evidence: E59.

  CTest: `epub_dropcap_styles`, `epubexporttests`, `epubreadingordertests`, `workspace_verification_epub`.

- [x] **RFL-38 — Bounded flattened RGB PSD source conversion** — Verified 2026-11-30

  Acceptance/scope: Convert flattened three-channel 8-bit RGB PSD v1 raw/RLE source planes with bounded resource/profile/row handling to sRGB PNG; support linked/embedded standalone/inline/group scopes, existing crop and semantic alternatives/captions. Verify independent native pixels, source/SLA/no-overwrite safety, malformed-input guards, validated packages and actual reader flow/selection. Other PSD modes/layers/compression and broader reader/platform/profile fidelity remain required parent work.

  Progress: Flattened 8-bit RGB PSD raw/RLE source planes and RGB ICC-to-sRGB PNG conversion, independent of editor cache/optional codecs. 43decoder checks incl4000mutations,51native checks/48contexts/10guard assertions,96EPUBCheck-clean packages and48complete normalized reopenpairs. FullMac138/138,portable27/27. Three exact Thorium samples show full/cropped/grouped output, captions and exact continuation/group-word selections, including next-page After. Layered/extra-channel/high-depth/ZIP/other-mode/PSB and broader reader/profile/platform requirements stay open. Local only; no VoiceOver/settings changes.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E60.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`.

- [x] **RFL-39 — Bounded untagged grayscale PSD source conversion** — Verified 2026-11-30

  Acceptance/scope: Convert flattened one-channel 8-bit untagged grayscale PSD v1 raw/RLE source planes to neutral RGB PNG with an explicit sRGB-assumption warning. Verify source-located classification independently of stale preview, channel/profile/row guards, linked/embedded standalone/inline/group crop and persistence, exact source safety, validated packages and visible reader flow/selection. Gray ICC/dot-gain and other PSD layers/modes/depth/compression/readers/platforms remain parent work.

  Progress: Bounded flattened one-channel 8-bit untagged grayscale PSD raw/RLE exports as neutral RGB PNG under an explicit source-located sRGB assumption; Gray ICC/dot-gain is not guessed. Actual-source classification survives stale RGB/gray preview replacement. 56decoder checks/8000mutations,76native results/72contexts,144clean EPUBs/72complete reopenpairs; previous96RGB payloads unchanged. Mac138/138,portable27/27,ASan+UBSan56pass. Three exact Thorium samples show full/cropped/grouped images, captions, flow and selectable continuation/group text. Broader profiles/layers/compression/readers/platforms remain open; local only, no VoiceOver/settings changes.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E61.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`.

- [x] **RFL-40 — Bounded indexed PSD palette and transparency conversion** — Verified 2026-11-30

  Acceptance/scope: Convert flattened one-channel 8-bit indexed PSD v1 raw/RLE source indices through its complete planar RGB palette to sRGB PNG, honoring valid declared palette count and optional transparent entry. Verify malformed/duplicate/undefined palette rejection, RGB-profile conversion, exact visible RGBA pixels, crop, linked/embedded standalone/inline/group persistence, source safety, package validity and visible reader flow/selection. Other PSD modes/layers/depth/compression and broader reader/platform work remain pending.

  Progress: Bounded flattened one-channel 8-bit indexed PSD raw/RLE converts planar RGB palettes to sRGB PNG with defined-count/transparent-index guards, RGB ICC and exact palette alpha. 165decoder results/12000mutations,173native results/168contexts,336clean EPUBs/168complete reopenpairs; previous144RGB/gray payloads unchanged. Mac138/138,portable27/27,ASan+UBSan165pass. Three exact Thorium proofs show full/cropped/grouped output, transparent bands, captions and selectable continuation/group text. Native editor preview is not a palette-alpha oracle. Broader PSD/readers/platforms remain open; local only, no VoiceOver/settings changes. Initial full run:137pass/one180-second combined-EPUB timeout without assertion failure. Unchanged-source retry under the original limit passed in 133.6s; all138unique Mac checks passed after retry, not a clean first pass.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E62.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`.

- [x] **RFL-41 — Bounded embedded Gray ICC PSD conversion** — Verified 2026-11-30

  Acceptance/scope: Convert bounded one-channel8bit raw/RLE PSD Gray samples using a valid embedded v2/v4 tone-curve ICC profile to sRGB without relabelling or modifying source/editor state. Verify isolated intent/noBPC context, profile/directory/CMM guards, same-name changed profiles and tagged/untagged source replacement, independent analytic/table pixel references, linked/embedded crop/anchor/group SLA persistence, package validity and actual reader flow/selection. Broader profile/print/PSD/reader/platform work remains pending.

  Progress: Bounded embedded Gray ICC v2/v4 tone-curve PSD raw/RLE conversion to sRGB, relative intent/noBPC in an isolated LittleCMS context using the existing app dependency. Strict directory/CMM/profile/white-point guards; located conversion notice instead of an untagged assumption. 238decoder/16000mutation checks,198native results/192contexts,384clean EPUBs/192complete reopenpairs; prior336payloads unchanged. Mac138/138,portable27/27,ASan+UBSan238pass. Three exact Thorium proofs show full/cropped/grouped conversion, captions, flow and selectable text. Other profile/print/PSD/readers/platform variants remain open. Local only; no VoiceOver/settings changes.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E63.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`.

- [x] **RFL-42 — Bounded tagged CMYK PSD conversion** — Verified 2026-11-30

  Acceptance/scope: Decode bounded four-channel8bit PSD v1 raw/RLE ink samples and convert using a valid embedded CMYK ICC profile to sRGB PNG without guessed defaults or source/editor mutation. Verify exact plane/polarity oracle, profile/CMM/source guards, changed source versus stale preview, RGB16 conversion reference, linked/embedded full/crop/anchor/group SLA persistence, package validity and actual reader flow/selection. Larger/untagged/profile variants, print calibration and broader PSD/reader/platform work remain pending.

  Progress: Bounded tagged four-channel8bit CMYK PSD raw/RLE source conversion to sRGB, with explicit profile/no-default requirement, normalized ink storage and isolated relative-intent/noBPC CMM context. 251decoder/20000mutation checks,223native results/216contexts,432clean EPUBs/216complete reopenpairs; prior384payloads unchanged. Exact legacy native ink oracle and separate original-sample RGB16 reference within1code/channel (same CMM, not independent colour proof). Mac138/138,portable27/27,ASan+UBSan251pass. Three exact Thorium full/crop/group proofs retain captions/flow/selectable text. Existing GenericCMYK/Graeme Gill public-domain credit unchanged. Untagged/oversized profiles and broader CMYK/PSD/readers/platforms remain open. Local only; no VoiceOver/settings changes.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E64.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`.

- [x] **RFL-43 — Bounded larger CMYK press profiles** — Verified 2026-11-30

  Acceptance/scope: Accept matching embedded CMYK ICC up to2MiB while retaining1MiB RGB/indexed/Gray and all other bounds. Verify real ISO profile and exact cap, above-cap/total-resource guards, source/cache preservation, conversion reference, linked/embedded full/crop/inline/group SLA reopen, valid packages and actual reader flow/selectable text. Broader profile/PSD/press/reader/platform cases remain pending.

  Progress: CMYK-only ICC ceiling raised to2MiB, enabling the already-bundled1052612-byte ISOcoated_v2_300_bas.icc. RGB/indexed/Gray retain1MiB;4MiB total resources and other bounds unchanged. 264decoder/ASan+UBSan results,247native results/240contexts,480clean EPUBs/240complete normalized reopenpairs; prior432payloads unchanged. Real ISO profile and marked padding-only exact2MiB derivative match sRGB output; above-cap guards reject without stale-preview mutation. Mac138/138,portable27/27; three actual Thorium full/crop/group proofs retain selectable text. Original profiles/credits unchanged. Local only/no VoiceOver; broader profiles/PSD/readers/platforms and P7-R04 remain open.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E65.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`.

- [x] **RFL-44 — Bounded explicit Gray colour-space lut16 conversion** — Verified 2026-11-30

  Acceptance/scope: Permit an explicit bounded A2B1 lut16 Gray-to-XYZ colour-space forward profile without usable kTRC, with no alternate-intent/curve/white-point defaults. Verify directory/table/override/CMM guards, analytic pixels, v2/v4 direct conversion, existing tone-curve compatibility, linked/embedded crop/anchor/group SLA persistence, current new-package validity and unchanged prior payloads, and actual reader flow/selection. Other profile/LUT/PCS/classes/press/readers/platforms remain pending.

  Progress: Gray colour-space profiles without usable kTRC can use an explicit bounded A2B1 lut16 Gray-to-XYZ transform; no alternate intent, guessed curve or floating D2B override. Existing tone-curve paths/bounds unchanged. 337decoder/ASan+UBSan results,28000 deterministic storage/policy mutations,271native results/264contexts. All48new EPUBs pass current EPUBCheck;480previous validated normalized complete payloads unchanged;264complete reopenpairs/528packages checked. Three actual Thorium full/crop/group proofs retain selectable continuation text. Mac138/138,portable27/27. Authored forward-only v2/v4 fixtures are not measured device/ICC conformance/press proofs. Broader LUT/PCS/profile/PSD/readers/platforms remain open; local only/no VoiceOver.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E66.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`.

- [x] **RFL-45 — Bounded Gray lut16 Lab PCS conversion** — Verified 2026-11-30

  Acceptance/scope: Accept explicit Gray colour-space A2B1 lut16 with bounded legacy Lab PCS and identity output tables, in both v2/v4 profiles. Reject invalid L*/output/intent/profile data without silent clipping/fallback. Verify analytic pixels, prior XYZ/tone-curve compatibility, source/cache safety, linked/embedded crop/anchor/group SLA persistence, current new-package validity/unchanged prior payloads and actual reader flow/selection. Not three-channel Lab PSD or broad Lab/profile/reader/platform completion.

  Progress: Gray colour-space A2B1 lut16 profiles can now use bounded legacy-encoded Lab PCS, with identity output tables and L*0–100 rather than silent clipping. Existing XYZ/tone-curve/CMM paths and global bounds unchanged. 410decoder/ASan+UBSan results,36000 deterministic mutations,295native results/288contexts. All48new EPUBs pass current EPUBCheck;528prior validated normalized complete payloads unchanged;288complete reopenpairs/576packages checked. Three actual Thorium full/crop/group proofs retain selectable text. Mac138/138,portable27/27. Synthetic neutral v2/v4 forward-only profiles, not measured device/press/ICC-conformance proof or three-channel Lab-mode PSD support. Broader Lab output curves/colour corpus/LUT/PSD/readers/platforms remain open. Local only/no VoiceOver.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E67.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`.

- [x] **RFL-46 — Bounded non-identity Lab output curves** — Verified 2026-11-30

  Acceptance/scope: Retain authored Lab PCS output curves within bounded Gray colour-space A2B1 lut16, checking exact final L* range over conservative CLUT interval rather than requiring identity outputs or silently clipping. Verify interior extrema/endpoints/constant ranges, v2/v4 and2/17/4096entry cases, independent neutral analytic pixels/tint precision, prior-output compatibility, source/cache safety, linked/embedded crop/anchor/group SLA persistence, new validated packages/unchanged prior payloads and actual reader flow/selection. Broader profile/measured/readers/platforms remain pending.

  Progress: Lab PCS Gray colour-space A2B1 lut16 output tables now retain bounded non-identity curves. Exact64bit range checks cover the whole conservative CLUT L interval, interpolated endpoints and interior extrema; reject reachable final L*>100 without clipping/sorting/normalizing authored curves. 699decoder/ASan+UBSan results,44000deterministic mutations,319native results/312contexts. All48new EPUBs pass current EPUBCheck;576prior validated normalized complete payloads unchanged;312complete reopenpairs/624packages checked. Three Thorium squared-lightness full/crop/group proofs preserve text selection. Neutral analytic references and a direct Lab-double/RGB16 tint precision reference pass; tint reference uses same CMM, not independent colour science. Mac138/138,portable27/27. Broader measured/profile/PSD/readers/platforms remain open; local only/no VoiceOver.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E68.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`.

- [x] **RFL-47 — Standard parametric Gray curve verification and guards** — Verified 2026-11-30

  Acceptance/scope: Verify existing standard Gray kTRC function0–4 conversion with exact authored parameters and independent analytic pixels; guard malformed/undefined domains without substituting parameters. Retain mandated ICC output clipping,prior curv/LUT compatibility,source/cache safety,crop/anchor/group persistence,clean packages and actual reader text selection. Not general measured/profile/PSD/platform completion.

  Progress: Standard parametric Gray kTRC functions0–4 now have explicit bounded storage/domain guards and verified pixel fidelity. Valid curve conversion already existed in LittleCMS; this is verification/hardening, not a new colour engine. Exact signed16.16 parameters/reserved fields/counts, positive gamma/a and defined power domains; retain ICC-mandated output clipping. 820decoder/ASan+UBSan results,52000deterministic mutations,343native results/336contexts,80direct type/variant/raw-RLE/class combinations. All48new EPUBs pass current EPUBCheck;624prior validated normalized complete payloads unchanged;336complete reopenpairs/672packages checked. Three Thorium full/crop/group proofs preserve selectable text. Mac138/138,portable27/27. Broader measured/profile/PSD/readers/platforms remain open; local only/no VoiceOver.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E69.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`.

- [x] **RFL-48 — Bounded untagged Lab-mode PSD conversion** — Verified 2026-11-30

  Acceptance/scope: Convert flattened untagged three-channel8bit PSD mode9 raw/RLE from original Lab bytes to sRGB with isolated standard D50 Lab conversion and located notice. Preserve source/cache/text/geometry/attributes,full/crop/anchor/group SLA persistence and no-overwrite. Verify exact byte decoding,physical-Lab/RGB16 and neutral analytic references,unsafe/tagged rejection,clean packages and actual reader text selection. Not general colour/PSD/profile/platform completion.

  Progress: Flattened untagged three-channel8bit Lab-mode PSD raw/RLE now converts standard D50 Lab source samples to sRGB in an isolated existing LittleCMS context, with located preflight notice. Original Lab bytes remain separate from RGB; embedded Lab profiles are explicitly rejected, not ignored. 833decoder/ASan+UBSan results,56000deterministic mutations,367native results/360contexts; six source-replacement/chroma-extreme checks plus neutral analytic and physical-Lab-double/RGB16 references within1code/channel (colour reference uses same CMM, not independent measured proof). All48new EPUBs pass current EPUBCheck;672prior validated normalized complete payloads unchanged;360complete reopenpairs/720packages checked. Three Thorium full/crop/group proofs preserve selectable text. Mac138/138,portable27/27. Tagged/layered/high-depth/ZIP/broader PSD/colour/readers/platforms remain open; local only/no VoiceOver.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E70.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`.

- [x] **RFL-49 — Bounded embeddable Lab ICC source conversion** — Verified 2026-11-30

  Acceptance/scope: Honor matching bounded v2/v4 Lab source profiles through selected AToB1/ICC-defined AToB0 fallback,not standard-profile substitution. Reject mismatches,non-embeddable classes,invalid selected pipelines/white point,float overrides/oversized data with located errors. Verify identity and changed profiles,precision/source/cache safety,persistent full/crop/anchor/group output,clean packages/actual reader selection and complete disjoint regression partitions. Broader profiles/PCS/measured/readers/platforms pending.

  Progress: Flattened8bit Lab PSD now retains matching v2/v4 embedded Lab ICC and converts its actual AToB1 (or ICC-defined AToB0 fallback) to sRGB, with strict class/PCS/white-point/three-channel pipeline/storage checks and located notice. Abstract/device-link/named/floating-DToB/mismatched/broken profiles remain explicit errors, never ignored or replaced. 858decoder/ASan+UBSan results,60000deterministic mutations,391native results/384contexts,80direct variant/version/raw-RLE/class cases and18invalid-profile cases.48new current EPUBCheck passes;720prior validated complete normalized payloads unchanged;384complete reopenpairs/768packages checked. Three exact Thorium tagged full/crop/group proofs preserve selectable text. Mac139/139 includes two proven-disjoint complete EPUB partitions with unchanged180second limits;portable27/27. Broader Lab/PSD/measured/readers/platforms remain open; local only/no VoiceOver.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E71.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`, `workspace_verification_epub_b`.

- [x] **RFL-50 — Bounded floating-point Lab ICC matrix/CLUT support** — Verified 2026-12-01

  Acceptance/scope: Honor bounded selected v4 DToB1 mpet matrix/float-CLUT Lab transforms in physical units without intermediate output clipping. Verify precedence,float-only profiles,CLUT input clipping,finite/arithmetic/storage bounds,explicit unsafe/unsupported rejection,source and SLA safety,clean packages and actual reader text selection. Curves/other elements,broader real/PCSXYZ/numeric/profile/readers/platforms stay pending.

  Progress: Bounded ICC v4 relative-intent DToB1 mpet matrix/float-CLUT pipelines now convert embedded Lab PSD samples to sRGB. Physical Lab units and negative intermediate values retained; CLUT input clipping only, no element-output clipping or selected-transform substitution. DToB1 precedes AToB1/A2B0; DToB0 is not a relative fallback. Strict storage/channel/finite/arithmetic bounds and located rejection remain. 883 decoder and sanitizer results,66000 deterministic source/policy mutations,415 native results/408 contexts,48 direct float combinations plus 2 other-intent controls and 8 float rejection cases. 48 new current EPUBCheck passes,768 prior validated complete normalized payloads unchanged,408 complete reopen pairs. Three exact Thorium full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass. Curves/other float elements,broader profiles/PCS/readers/platforms remain open;local only,no VoiceOver.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E72.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`, `workspace_verification_epub_b`.

- [x] **RFL-51 — Floating Lab segmented curve sets (formula and sampled)** — Verified 2026-12-01

  Acceptance/scope: Honor bounded selected DToB1 cvst/curf curves with formula0–2 and sampled interiors,including implicit origins and exact boundary ownership. Validate whole finite formula domains,strict storage/count/reserved/alias checks and conservative numeric envelopes without output clipping or integer-transform substitution. Verify pixels,SLA/source/cache safety,clean packages,actual reader selectable text and full regressions. Repeated breakpoints,wider numeric/profile/PCS/reader/platform domains remain pending.

  Progress: Bounded floating Lab DToB1 curve sets now support formula types0–2 (power/log/exp) and interior float samples,including the implicit left endpoint. Validate whole declared finite formula domains,storage,reserved fields,strict breakpoints,first/last formulas,shared versus overlapping curve data and conservative reachable envelopes;never invent clipping or fall back from a broken selected transform. 906decoder and906sanitizer results,72000deterministic mutations,439native results/432contexts,64direct curve profile cases,72raw boundary inputs plus6discontinuity inputs and12invalid-curve preflight cases.48new current EPUBCheck passes,816prior complete normalized payloads unchanged,432complete reopen pairs. Three Thorium full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass;local only,no VoiceOver. Wider numeric/real-profile/PCS/reader/platform corpus remains pending.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E73.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`, `workspace_verification_epub_b`.

- [x] **RFL-52 — Repeated breakpoints and empty Lab curve segments** — Verified 2026-12-01

  Acceptance/scope: Accept bounded non-decreasing repeated breakpoints without editing source profiles. Empty formula/sample segments own no input or interpolation endpoint but retain storage/type/count/finite-parameter checks. Preserve the last non-empty owner and exact sampled right endpoints;keep decreasing,malformed,unsafe positive-width and CMM-unreadable profiles blocked. Verify raw boundaries,flags,pixels,SLA/source/cache safety,clean packages and actual reader text selection. Broader numeric/real/PCS/reader/platform coverage stays pending.

  Progress: Bounded floating Lab curves now accept non-decreasing repeated breakpoints. Empty formula/sample segments retain storage,signature,count,finite-parameter checks but own no input or interpolation endpoint. Preserve the last non-empty boundary owner across empty runs;fix isolated sampled-right-endpoint bounds.943decoder and943sanitizer results,78000deterministic mutations,463native results/456contexts,84direct repeated-curve cases,112raw boundary inputs across3channels with no invalid/divide-by-zero/overflow flags and restored floating environment.9invalid-profile preflight cases retain source/cache/dirty safety.48new current EPUBCheck passes,864prior normalized complete payloads unchanged,456complete reopenpairs. Three exact Thorium full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass. Existing CMM numeric file-reader restrictions and broader profile/PCS/reader/platform gaps remain;local only,no VoiceOver.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E74.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`, `workspace_verification_epub_b`.

- [x] **RFL-53 — Standard ICC Lab bACS/eACS pass-through placeholders** — Verified 2026-12-02

  Acceptance/scope: Accept bounded exact16-byte bACS/eACS placeholders per ICC without inferred pairing,CAM or source rewriting. Preserve channel values and neighboring range checks;malformed/unknown/unsafe profiles remain located errors,no integer fallback. Verify storage,opaque identifiers,identity/signed zero,stage counts,pixels,SLA/source/cache safety,packages and actual Thorium text selection. Broader numeric/real/PCS/reader/platform acceptance stays open.

  Progress: ICC v4 Lab DToB1 now accepts exact16-byte bACS/eACS placeholders as channel pass-through,irrespective of opaque signature,pairing or order;no colour-appearance model inferred. Keep reserved/channel/alignment/storage/overlap/count checks and bounds through neighboring stages.992decoder and992sanitizer results,84000deterministic mutations,487native results/480contexts,96direct profiles,144raw input cases x3channels,12invalid selected-profile cases.48new current EPUBCheck passes,912prior complete normalized payloads unchanged,480complete reopenpairs. Three exact Thorium full/crop/group proofs retain selectable text. Mac139/139,portable27/27 pass. Wider numeric/CMM-reader/real/PCS/PSD/reader/platform gaps remain;local only,no VoiceOver.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E75.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`, `workspace_verification_epub_b`.

- [x] **RFL-54 — Bounded PSD ZIP without prediction and decode-failure propagation** — Verified 2026-12-02

  Acceptance/scope: Preserve existing8bit RGB/Gray/indexed/CMYK/Lab samples/profiles with bounded checksum-valid compression2. Require exact planar output and one stream;reject corrupt/trailing/dictionary/unknown-compression data. Prediction was outside this slice and is now verified separately in RFL-55. Native loading must report decode failure;verify raw equivalence,source/cache safety,SLA,crops/anchors,packages and Thorium text selection. Broader PSD/real/readers/platforms remain pending.

  Progress: Bounded 8-bit RGB/Gray/indexed/CMYK/Lab PSD ZIP without prediction now uses one complete checksum-valid zlib stream with exact declared planar length. Preserve source profiles, palette transparency and existing colour policy; reject truncated/trailing/concatenated/dictionary/raw-deflate/gzip/overlong streams. Native composite preview/import uses the same bounded expansion and propagates decoding failures rather than reporting damaged files successful. 1191 decoder and 1191 sanitizer results,90000 deterministic mutations,511 native results/504 contexts,30 direct native raw-vs-ZIP comparisons and14 bad-source checks.48 new current EPUBCheck passes,960 prior complete normalized payloads unchanged,504 complete reopen pairs. Three Thorium RGB full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass. ZIP prediction,layers/high depths/extra channels and broader real/reader/platform coverage remain open;local only,no VoiceOver. E77: The original prediction exclusion is superseded by RFL-55; the compression2 contract and original E76 evidence are retained.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E76, E77.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`, `workspace_verification_epub_b`.

- [x] **RFL-55 — Bounded8bit PSD ZIP prediction** — Verified 2026-12-02

  Acceptance/scope: Restore compression3 horizontal8bit prediction modulo256 with first-sample and per-row/per-channel resets. Retain exact bounded/checksum-valid zlib,source/profile/colour and invalid-source policies. Verify manual byte vectors,native/raw pixels,PNG,crops/anchors/SLA,independent decoder,packages and Thorium selectable text.The16/32-bit RGB ZIP exclusion is superseded by RFL-56;higher-depth non-RGB/layers/extra-alpha/real/readers/platforms remain pending.

  Progress: ZIP prediction now restores bounded 8-bit RGB/Gray/indexed/CMYK/Lab channel scan lines using modulo-256 horizontal accumulation,reset at every row and plane. Exact checksum-valid zlib storage/profile/length limits remain.1391decoder and1391sanitizer results,96000deterministic mutations,535native results/528contexts,30new direct prediction comparisons(60ZIP total),12new bad-prediction cases(26bad sources total).48new current EPUBCheck passes,1008prior complete normalized payloads unchanged,528complete reopenpairs. 24independent psd-tools1.27.0 RGB comparisons match authored source planes byte-for-byte;three Thorium prediction full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass.16/32bit/layer/extra-alpha/PSB and broader real/reader/platform verification remain open;local only,no VoiceOver. E78: RFL-56 supersedes the higher-depth RGB ZIP exclusion only;original8-bit E77 evidence is retained.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E77, E78.

  CTest: `epubpsdtests`, `epub_psd_sources`, `workspace_verification_epub`, `workspace_verification_epub_b`.

- [x] **RFL-56 — Bounded higher-depth RGB PSD ZIP prediction** — Verified 2026-12-02

  Acceptance/scope: Decode16-bit BE word deltas and32-bit byte-plane prediction exactly;preserve precision to sRGB conversion and source/profile/state through crop,embedded,inline/grouped SLA round trips. Explicit finite SDR/linear32-bit and bounded-file policy;bad sources fail with located preflight. Verify packages,independent decoder and selectable Thorium proofs. Higher-depth grayscale ZIP is superseded by RFL-57;higher-depth CMYK/Lab/other modes,raw-RLE/HDR/layers/alpha/PSB and broader files/readers/platforms remain pending.

  Progress: Flattened three-channel16-bit integer and finite SDR32-bit floating RGB PSD ZIP, with/without prediction, now imports and exports using depth-specific row reconstruction.16-bit word accumulation is modulo65536;32-bit accumulates shuffled byte planes before interleaving BE floats. Higher precision survives until export-local sRGB conversion,then8-bit PNG.32-bit requires explicit linear RGB ICC or untagged linear sRGB;reject HDR/negative/non-finite/nonlinear/ambiguous data,no silent tone mapping.4million-pixel bound.1537decoder/ASan+UBSan results and102000deterministic mutations;535legacy plus51focused native results across576contexts,including48new linked/embedded/inline/group/crop save-reopen cases and19new rejection sources.96new current EPUBCheck passes,1056prior complete normalized payloads unchanged,576complete reopenpairs.48independent psd-tools comparisons recover exact16-bit words/32-bit float bytes.Three Thorium full/crop/group proofs retain selectable text and next-page continuation. Mac141/141 and portable27/27 pass. Higher-depth non-RGB,raw/RLE,HDR/layers/alpha/PSB and broader real/reader/platform validation remain open. Local only,no VoiceOver. E79: RFL-57 supersedes the grayscale ZIP exclusion only;original RGB E78 evidence and other remaining requirements are retained.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E78, E79.

  CTest: `epubpsdtests`, `epub_psd_higher_depth`, `epub_psd_sources`, `workspace_verification_epub`, `workspace_verification_epub_b`.

- [x] **RFL-57 — Bounded higher-depth grayscale PSD ZIP prediction** — Verified 2026-12-02

  Acceptance/scope: Decode one-channel16-bit words and32-bit floats from ZIP2/3;preserve Gray precision to selected ICC/sRGB conversion. Explicit encoded-sRGB16/linear-sRGB32 untagged policies and identity Gray kTRC/XYZ-only tagged32-bit policy;retain SDR,source/profile/file/state bounds and located errors. Verify original samples,independent decoder,colour/persistence,crops/anchors/groups,packages and selectable Thorium proofs. Nonlinear/LUT32-bit Gray,HDR/layers/alpha/PSB and broader files/readers/platforms remain pending.

  Progress: Flattened one-channel 16-bit integer and finite SDR 32-bit float grayscale PSD ZIP (with or without prediction) now imports and exports. Original grayscale precision is retained through Gray ICC-to-sRGB conversion, then encoded as the existing 8-bit PNG output. Untagged 16-bit assumes encoded sRGB; untagged 32-bit assumes linear sRGB. Tagged 32-bit requires an explicit identity Gray kTRC in an XYZ input/display/output ICC profile. Nonlinear/LUT/ambiguous float profiles, HDR/negative/non-finite samples and higher-depth raw/RLE remain explicit errors. The 4-million-pixel bound is retained. Verification: 1,682 decoder and sanitizer cases, 108,000 deterministic mutations; 535 legacy plus 99 focused native results across 624 contexts, including 48 new grayscale persistence/crop/linked/embedded/anchor/group cases, 48 native plain-vs-prediction comparisons, 24 direct higher-depth Gray ICC conversions and 28 new bad-source checks. All 96 new EPUBs pass EPUBCheck; 1,152 earlier complete normalized payloads are unchanged, with 624 matching reopen pairs. The independent psd-tools reader recovers exact source samples from all 48 new grayscale files. Three Thorium full/crop/group proofs retain selectable text and next-page continuation. Mac 141/141 and portable 27/27 pass. Broader Gray ICC, PSD, real-file, reader and platform work remains open. Local only; no VoiceOver.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E79.

  CTest: `epubpsdtests`, `epub_psd_higher_depth`, `epub_psd_sources`, `workspace_verification_epub`, `workspace_verification_epub_b`, `workspace_verification_epub_c`.

- [x] **RFL-58 — Bounded16-bit-per-channel CMYK PSD ZIP prediction** — Verified 2026-12-02

  Acceptance/scope: Restore exactly4inverted16-bit CMYK word planes from ZIP2/3;normalize full-range ink words once and retain precision through the selected embedded ICC to sRGB conversion. Preserve bounds/profile/source/state through linked/embedded/crop/anchor/group SLA round trips. Verify native ink channels,alternate-precision colour reference,located rejection,independent decoding,packages and selectable Thorium proofs. Untagged/unsupported-profile/layer/extra-channel/raw-RLE/32-bit CMYK is never guessed. Broader real/colour/reader/platform verification remains pending.

  Progress: Flattened four-channel 16-bit-per-channel CMYK PSD ZIP (with or without prediction) now imports and exports. Stored ink complements are normalized once at full precision into native-endian ink words, then converted using the matching embedded CMYK ICC and LittleCMS TYPE_CMYK_16; reduction to 8-bit sRGB PNG happens after colour conversion. No RGB/alpha reinterpretation or default print profile is guessed. Native preview remains 8-bit. The 4-million-pixel and 2 MiB CMYK-profile bounds remain. 32-bit CMYK is explicitly rejected: Adobe documents CMYK at 8/16 bpc, not 32-bpc HDR. Verification: 1,755 decoder/sanitizer cases and 114,000 deterministic mutations; 535 legacy plus 123 focused native results across 648 contexts, including 24 new CMYK crop/linked/embedded/anchor/group save-reopen cases, 24 native plain-vs-prediction comparisons, six direct ICC cases (generic, press and exact-2-MiB padding-only QA derivative), 19 new export rejection sources and 18 native rejection checks. All 48 new EPUBs pass EPUBCheck; 1,248 prior complete normalized payloads are unchanged, with 648 matching reopen pairs. The independent psd-tools reader recovers exact stored words and ink amounts from all 24 CMYK sources. Three Thorium full/crop/group proofs retain selectable text and next-page continuation. Mac 141/141 and portable 27/27 pass. Broader CMYK/profile/raw-RLE/layer/real-file/reader/platform verification remains open. Local only; no VoiceOver.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E80.

  CTest: `epubpsdtests`, `epub_psd_higher_depth`, `epub_psd_sources`, `workspace_verification_epub`, `workspace_verification_epub_b`, `workspace_verification_epub_c`.

- [x] **RFL-59 — Bounded16-bit-per-channel Lab PSD ZIP prediction** — Verified 2026-12-02

  Acceptance/scope: Restore exactly3full-range unsigned16-bit Lab planes from ZIP2/3;retain original precision through standard D50 or matching embedded ICC conversion before sRGB8 output. Preserve source/profile/cache/document state through linked/embedded/crop/anchor/group SLA round trips. Verify native colour-managed preview,analytic neutral and alternate-precision references,early-quantization control,located rejection,independent decoding,packages and selectable Thorium proofs. Unsupported-profile/layer/extra-channel/raw-RLE/32-bit Lab is not guessed. Broader real/colour/reader/platform verification remains pending.

  Progress: Flattened three-channel 16-bit-per-channel Lab PSD ZIP (with or without prediction) now imports and exports. Original BE full-range unsigned words become interleaved host-endian Lab16 codes, with all bits retained through LittleCMS conversion before final 8-bit sRGB PNG output. Standard untagged D50 Lab and the existing matching bounded v2/v4 Lab ICC pipeline policy are retained; no signed-chroma or ICC v2 PCS encoding is guessed. Native Lab16 preview is colour-managed from original words in an isolated CMM context, labelled sRGB after conversion rather than attaching a Lab ICC to RGB bytes. Existing 8-bit paths remain unchanged. The 4-million-pixel/1 MiB Lab ICC bounds remain. 32-bit Lab is explicitly rejected because Adobe documents Lab8/16,not32. Verification: 1,864 decoder/sanitizer results and 120,000 deterministic mutations; 534 legacy plus147 focused native results across672 unique contexts,including24 new crop/linked/embedded/anchor/group save-reopen contexts,24 plain-vs-prediction comparisons,22 direct profile/ZIP cases and18 native/export invalid-source cases. Neutral ramps match an analytic D50 reference;alternate Lab-double/RGB16 colour reference and explicit early-quantization negative control pass. All48 new EPUBs pass EPUBCheck;1296 prior complete normalized payloads are unchanged,with672 matching reopenpairs. Independent psd-tools decoding recovers exact words from24 Lab sources. Three Thorium full/crop/group proofs render with selectable continuation/group text. Mac141/141 and portable27/27 pass. Broader profile/raw-RLE/layer/real-file/colour/reader/platform gaps remain open. Local only;no VoiceOver.

  Part of phase gate: P7-R04 (this slice does not close the parent gate).

  Evidence: E81.

  CTest: `epubpsdtests`, `epub_psd_higher_depth`, `epub_psd_sources`, `workspace_verification_epub`, `workspace_verification_epub_b`, `workspace_verification_epub_c`.

## Evidence register

### E127 — Fixed-layout focus cues implemented; reader visibility still open

2026-12-13: Linked fixed-layout text receives a focus underline; linked images and rectangles receive a hidden, non-interactive SVG focus cue. Writer CTest, 18 focused QtTest results and 24 checklist tests pass. Safari loaded the synthetic proof and CSS, but visible keyboard focus could not be reliably observed. Books and EPUBCheck were not rerun; no reader acceptance or phase tick is claimed. The focused test target, not the full app, was rebuilt. No VoiceOver, settings changes or publication.

[Source record](../doc/epub-fixed-visible-focus-2026-12-13.json)

### E126 — Source-anchor writer fix and native Safari return verified; Books keyboard remains open

2026-12-13: E126 implements source-anchor targeting in the fixed-layout writer: linked object IDs move from outer SVGs onto their existing anchors, while unlinked IDs, continuation-span IDs, paint and text grouping remain intact. Generated internal links to a coalesced linked continuation resolve to its shared source anchor; validation and native annotation scope are unchanged. Sixteen new model cases fail before the fix and pass afterward, with same/cross-page text,image,rectangle,clip,coalescing and unlinked-target checks. The 493-result writer suite,5/5 writer/UI CTests,106 native QtTest results and20/20 broader fixed-layout CTests pass; these CTest sets overlap.104 EPUBs pass EPUBCheck5.4.0 with zero findings,520 XML documents/1204 local references are checked,and52 SLA reopen pairs match excluding timestamps. A real native-text exact-return proof,exported after SLA reopening with explicitly test-authored model destinations,passes three Safari27.0.1 keyboard cycles with exact source5 focus and immediate Return reactivation. It is not a new native object-destination authoring feature: unmodified native annotations still target page tops. Books9.0 renders both unchanged proofs and follows links by pointer,but the tested Tab/Option-Tab/Control-Tab routes expose no usable link focus and Return has no effect. Books exact keyboard return and a visible SVG focus ring remain unverified. The last Books pointer action was interrupted and excluded. The full Mac build and final no-op audit pass after removing only this QA build's regenerable PCH files to recover about3GiB; deployment-floor and sandbox-blocked charpalette warnings are retained,not silently fixed. All work remains uncommitted and unpublished; no VoiceOver,TTS or reader/system setting changes. Prior statuses,IDs,evidence,history and personal ticks are preserved; X03-02/P7-X03 stay partial.

[Source record](../doc/epub-source-anchor-fix-2026-12-13.json)

### E125 — Safari target-placement comparison: exact anchor focus candidate, Books still open

2026-12-13: E125 compares script-free reconstructed controls in Safari27.0.1 on macOS27.0.1, not byte-identical native EPUB output. Option-Tab reaches SVG links without setting changes. Three authored source5/return5 cycles restore exact anchor focus in the documented control. The current-writer-style wrapper-ID reconstruction instead returns focus to the document in two cycles; immediate Return does nothing until an extra Option-Tab reaches source5. Moving the same fragment ID onto the SVG anchor, without adding tabindex, restores exact source5 focus and immediate Return activation in three cycles with identical SVG paint geometry/styles. This isolates target placement as a candidate, not a production or Books fix. A visible SVG focus ring remains unverified. File-URL sibling loading failed with NSURLErrorDomain:-3001; loopback-only serving enabled the comparison without changing security settings. User clarifies the earlier Books barrier affects both menu bar and toolbar, item search cannot find EPUB links, and Full Keyboard Access was restored Off. Twelve synthetic XHTML documents and sixty local links pass structural checks; no app build, CTest or EPUBCheck rerun is claimed. Exporter source is unchanged. All prior statuses/IDs/evidence/history and personal-review storage remain intact; X03-02/P7-X03 stay partial. All work is local; no VoiceOver/TTS, reader/system settings, real documents, external target activation, GitHub, commits or releases.

[Source record](../doc/epub-safari-focus-comparison-2026-12-13.json)

### E124 — Manual native keyboard reverse activation reported; diagnostic content remains unreachable

2026-12-13: E124 records user-reported manual Books results, not a new automated run or shipped fix. For Native link link3-context1-master1-format1 the user says Tab and Control-Tab work and Space returns physical page2 to page1, while explicitly answering No to specific link focus and describing the outline only as surrounding Text. This supplies manual reverse-destination activation evidence beyond the prior automated no-effect attempts; it does not establish a specific link focus ring, exact source-link return, a measured three-pass activation rate or an exporter/reader root cause. For Apscribe Books Focus Controls cp75BM the user cannot reach source link5 or its return and clarifies that keyboard navigation did not get past the menu. The exact menu/toolbar is unspecified. TestB therefore stops before EPUB content; return/fragment/focus restoration was not executed, not observed to fail after activation. The reported repeated result is retained as repeated inability to reach the content, not three successful return cycles. Books/macOS versions, original/restored Full Keyboard Access state, immediate return focus and next Tab stop were not supplied. Do not copy the earlier automated setting-restoration or version data into this manual session. Prior negative automated observations remain historical and do not prove global Books incapability; manual evidence now supports a narrower keyboard activation path for the native sample. Both focus acceptance checks remain open, X03-02/P7-X03 stay partial and all stable IDs, statuses and personal-review storage remain unchanged. No app code, reader/system setting, document, GitHub, commit or release was changed by this recording step.

[Source record](../doc/epub-books-manual-report-2026-12-13.json)

### E123 — Focus helper rejected for production; Full Keyboard Access route remains unverified

2026-12-09: E123 records an attempted focus fix, not a completed fix. A diagnostic-only self-contained scripted EPUB uses standard load/pageshow/hashchange focus calls and visible active-element/key-event telemetry. It does not intercept keys, access reader internals, use network/storage or change production output. Books9.0 runs the helper and reports focus=call1/dest1, but the tested Tab/Return routes still expose no usable link focus; its document key counter stays0. One Option-Tab/Return transition from destination to source did not repeat and is not a reliability pass. Pointer activation of link5 and its matching return restores physical pages but helper telemetry still reports the first links, not call5/dest5; this does not establish the cause or prove that Books globally drops fragments. The user then explicitly approved a temporary macOS Full Keyboard Access test, distinct from Keyboard Navigation and VoiceOver. Its switch was observed Off, enabled and verified On. A reopened unchanged native basic proof reaches page2 after Tab/Control-Tab/Space, but this is ambiguous with ordinary forward page navigation. An unchanged reverse-master control was imported: from page2 its link targets page1, yet Tab/Control-Tab/Space did not navigate or expose link focus. No supported keyboard route or exact-source return was verified. Full Keyboard Access was restored and verified Off; ordinary Keyboard Navigation was rechecked Off and Settings returned to General. The helper was rejected for production: adding scripted EPUB dependence without a verified keyboard/focus improvement would not fulfill the request. Apscribe source, staged binary and all four native EPUB archive hashes still match prior pins. The prototype passes EPUBCheck5.4.0 with zero findings and structural/safety checks for five XML documents,ten unique reciprocal fragments,manifest script declarations and no network/storage/key-trapping APIs. No app rebuild or CTest rerun is claimed. Books host behavior and automation/event delivery remain unresolved; a manual supported-keyboard trace is needed before diagnosing an exporter remedy. Both focus acceptance checks remain unticked; X03-02/P7-X03 stay partial with27/44 phase checkpoints,112/133 technical entries,14/22 fixed cases and2/5 fixed gates unchanged. Personal-review storage and stable IDs are preserved. No VoiceOver/TTS, external target activation, real user document, GitHub, commit, release or installed-main-app changes.

[Source record](../doc/epub-fixed-focus-helper-attempt-2026-12-09.json)

### E122 — Books keyboard controls investigated; fragment return is not exact source-link focus

2026-12-09: E122 investigates the remaining Books keyboard-focus and exact-return checks without VoiceOver. The unchanged native basic proof still has no observable focused link or Return activation through Control-F6/Option-Tab, Return and reverse entry, including a fresh Keyboard Navigation On retry. Rich-link pointer activation reaches page2/TARGET, but Books Controls > Back remains disabled. A separate diagnostic-only fixed-layout EPUB compares plain XHTML, baseline SVG xlink, explicit tabindex=0, dual href and dual href plus tabindex links, with unique authored return fragments. With Keyboard Navigation both Off and On, the bounded Books traversal/Return routes expose no usable focus or blue focus outline; six Tab presses and reverse traversal do not establish activation. This narrows but does not diagnose reader/configuration/automation causality: there is no proven exporter-specific fix. Pointer activation of the diagnostic fifth SVG link and its authored return restores page1, but exact source fragment/focus is not observed. The identical control works by keyboard in Thorium3.5.1. Two fifth-link round trips reach page2#dest5 and return to page1#call5 with the orange target outline. Each return focuses the page container; next Tab reaches link1, not link5. Exact fragment navigation is therefore verified for this diagnostic only, not automatic exact source-link focus. Static inspection confirms the native basic proof has two page-top links and no authored backlink; reader history and authored returns are distinct. No production EPUB was patched and no app markup was changed from these inconclusive Books tests. Keyboard Navigation was restored Off after each of two temporary On intervals and Settings returned to General; no reader preferences changed. The diagnostic passes26 structural assertions; it and the unchanged native basic proof pass fresh EPUBCheck5.4.0 with zero findings. All four E121 native source hashes and E119 source/binary pins remain unchanged. X03-02/P7-X03 remain partial, with27/44 phase checkpoints,112/133 technical entries,14/22 fixed cases and2/5 fixed gates unchanged. Existing IDs and personal-review storage are preserved. No VoiceOver/TTS, external targets, real user documents, GitHub, commits, releases or installed-main-app changes.

[Source record](../doc/epub-fixed-books-focus-return-2026-12-09.json)

### E121 — Thorium native link keyboard checks pass in bounded samples; Books focus remains open

2026-12-09: E121 completes the authorized bounded keyboard test without VoiceOver. macOS Keyboard Navigation was observed Off, temporarily enabled for Books 9.0, restored Off before Thorium, and rechecked Off at the end; Settings returned to General. Books still exposed no usable link focus or Return activation after reopening the basic proof, although Left/Right page turns worked. This is retained as unresolved reader/configuration/automation/exporter compatibility, not an exporter diagnosis or a pass. Official notarized Thorium 3.5.1 arm64 was run from a temporary folder after its published SHA256, disk image, code signature and normal Gatekeeper assessment passed. Three unchanged synthetic native EPUBs were imported. In Thorium, Skip to content and Tab produce focused native links with visible outlines; forward/reverse traversal and Return activation pass on basic and styled-master samples. Both basic paragraph links reach page2/TARGET; the styled master link reaches page2/TARGET; a rotated grouped master link on page2 returns to page1. Destination HTML content receives focus. Keyboard history restores the basic source page but leaves focus on the history button; Skip to content and Tab re-enter its first link. Automatic restoration to the original link is not certified. An early batched re-entry landed on reader navigation controls; single-step re-entry succeeded, so it is not counted as a clean all-attempts pass. Four source/copy archives remain SHA256-identical and pass fresh EPUBCheck 5.4.0 with zero findings. App source and staged binary still match E119 pins; no app code change, rebuild or CTest rerun is claimed. Self-page activation, external HTTP/mail activation, selected-text/hotspot contexts and wider reader/platform/accessibility gates remain open. X03-02/P7-X03 remain partial; counts stay 14/22 fixed cases, 2/5 fixed gates, 27/44 phase checkpoints and 112/133 technical entries. Stable IDs and personal-review storage are preserved. No VoiceOver/TTS, reader preference change, real user document, external target activation, GitHub, commit, release or installed-main-app change.

[Source record](../doc/epub-fixed-link-keyboard-checks-2026-12-09.json)

### E120 — Books native fixed-link activation observed;keyboard focus remains open

2026-12-09: E120 records a bounded Books9.0 reader check of the unchanged E119 fixed-layout link output. The ordinary native proof imports and renders;three clear activations of its two paragraph links reach physical page2 and display TARGET. These include an element-targeted first link,a direct coordinate click on its first paragraph and an element-targeted second link. Left/Right keyboard page turns work as an input-delivery control. Initial coordinate attempts in the toolbar/partially exposed view did not navigate,and one later coordinate attempt returned AXError.noValue;those attempts are retained,not counted as successes. Rich native accessibility states and inline screenshots confirm the successful destinations. A second rotated-group/self-page proof renders its text and separate CAPTION,but no self-link activation pass is inferred from a no-op page destination. Keyboard focus remains unverified:Tab then Return did not activate a link,Option-Tab produced no observed focus,and a Control-F6/Tab/Return reading-pane route also remained on page1. No reliable focus outline or focused link was reported. macOS Keyboard Navigation was observed Off and left Off;this does not establish whether the cause is reader,configuration,automation or exporter. The previous temporary Thorium path is absent. Optional approval requests for temporary Keyboard Navigation with restoration and replacement official temporary Thorium are pending;neither action was taken. Two source archives remain hash-identical and pass fresh EPUBCheck5.4.0 with zero findings. App source and staged binary match E119 pins;no code/build/46-target rerun is claimed. X03-02/P7-X03 stay partial,with14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints and112/133 technical entries unchanged. IDs,statuses and personal-review storage are preserved. No VoiceOver/TTS,external target activation,reader/keyboard preference change,real user document,GitHub,commit,release or installed-main-app change.

[Source record](../doc/epub-fixed-link-reader-checks-2026-12-09.json)

### E119 — Native fixed-layout text URI and physical page-top links

2026-12-08: E119 verifies bounded native text-frame links in fixed-layout EPUB. Extraction no longer rejects every annotation:standalone visible text can map native HTTP(S),simple mailto and existing physical-page top-left GoTo destinations into the existing FixedLink model. Only visible text runs receive links;native backgrounds,borders,whitespace and empty frame area do not become hotspots. A located preflight warning explains that scope and unperformed reader activation. Scripts,file/remote actions,extra action hooks,icons,PDF visibility/form flags,visible annotation/frame borders,empty/linked/anchored/cell content,fields,invalid URLs and unsupported coordinate/zoom targets remain errors. Internal Action parsing follows native Annota::SetValues x,page-height-y,0;only page top/default zoom is accepted,with0.001pt allowance for native six-significant-digit height serialization. Normal roots,rotated groups,styled runs and repeated master links through isolated per-page folio contexts pass.48 positive native171/compatibility170 rows,54 located rejection rows and lifecycle yield104 new QtTest results. Clearing only output link metadata reproduces exact unannotated SVG payloads;full native reopening retains exact linked payloads and authored URI/page targets. Source text,annotation data,layout identity,Undo and dirty state remain unchanged by extraction. All46 affected Mac CTests pass (442.81s;2939 QtTest results).96 EPUBs/48 exact native pairs pass EPUBCheck5.4.0 with zero findings;independent XML checks validate every linked text body and local page fragment. All480 older books/3626 resources remain timestamp-only exact. X03-02 moves pending→partial without a completion tick;P7-X03 stays partial.14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints and112/133 technical entries remain verified. Existing IDs and personal-review storage are unchanged. Native selected-text hyperlinks,image/box hotspots,arbitrary coordinates,linked/anchored/cell links,reader activation/focus,languages/alternatives and broader platform/accessibility gates remain open. No VoiceOver/TTS,Books/Thorium,external target activation,reader/system settings,real documents,GitHub,commits,releases or installed-main-app changes;all work is local.

[Source record](../doc/epub-fixed-native-links-2026-12-08.json)

### E118 — Zero-paint anchor/group/table linked-story references retain authored flow

2026-12-08: E118 verifies bounded zero-paint linked-story references in fixed-layout EPUB. A native frame can consume only a frame break,or have no text/paint at all,yet its call still belongs at its authored logical position. Extraction now carries transient frame-call/paint traces through native source-sorted object fragments,reviewed group members and logical table cells. Each page-local story expands once from that reference,including empty heads/tails,without hidden text,dummy SVGs,new paint stamps,rasterization or restacking. The original linked-table regression read OTHER before FLOW;the empty first-cell call now reads FLOW before OTHER.32 positive normal/master and native171/compatibility170 rows cover direct anchored heads,anchored text/caption groups,anchored tables,ordinary table cells,two anchored continuation calls,structural groups,empty tails and fully empty chains. Known source text/order,exact SVG payloads,Undo/Redo,dirty-state safety and complete native reopening pass. All45 affected Mac CTests pass (466.70s;2835 QtTest results,34 new including lifecycle).64 EPUBs preserve32 exact native pairs and pass EPUBCheck5.4.0 with zero findings;416 older packages/3178 resources remain timestamp-only exact. Existing cycle,depth,ownership,source-layout and emission-completeness guards remain;traces add unique-item and4Mi aggregate-event guards. Source overset is still blocked,not bypassed. Local structural/native evidence only:no Books,Thorium,keyboard,speech or other-platform certification. X03-01/P7-X03 stay partial;14/22 fixed cases,2/5 fixed gates,27/44 checkpoints and112/133 technical entries are unchanged. Cross-master templates,partial-import topology,wider semantics/accessibility,complex-script,performance and platform acceptance remain open. Stable IDs and personal-review storage are preserved. All changes local;no VoiceOver/TTS,reader/system settings,real documents,GitHub,commits,releases or installed-main-app changes.

[Source record](../doc/epub-fixed-empty-calls-2026-12-08.json)

### E117 — Cross-page anchor-host linked-story order with native placement and explicit migration repair

2026-12-07: E117 verifies bounded normal-document cross-page anchor-host linked-story order. A lazy read-only source index resolves each anchor reference to the exact native ObjectBox in its laid-out host frame, recursively through owned groups/tables and nested anchors; neither source-story head, embedded OwnPage=-1 nor geometry guesses decide physical page ownership. Complete host-chain ranges and native object/reference identity must agree. Stale,missing,duplicate,overset,hidden,foreign,backwards-page or mixed-master contexts fail before metadata writes. Per-page connected units retain source-flow before/object/after order and exact native paint. Host chains can span three single or facing pages; both child-link directions,inline/above-line/page-relative anchors,grouped hosts,grouped image/text content,anchored tables,two anchored continuation frames and empty leading/trailing frames are qualified.40 positive rows include native171/compatibility170 reopening;24 fault rows,4 page-migration/undo/redo rows and the actual page-selector/editor test yield71 new QtTest results. Moving an anchor to another page invalidates incompatible saved units until explicit repair/reset;no silent publication-metadata rewrite. All44 affected Mac CTests pass (470.44s;2801 QtTest results).80 EPUBs preserve40 exact SLA pairs and pass EPUBCheck5.4.0 with zero findings. All336 older packages/2530 resources remain timestamp-only exact. Scoped source/binary pins,per-SVG paint comparisons,known source text/page oracles,dirty-state safety and readable offscreen UI capture are recorded. No new schema,stable IDs or personal-review storage. X03-01/P7-X03 remain partial:14/22 fixed cases,2/5 fixed gates,27/44 checkpoints and112/133 technical entries are unchanged. Cross-master template instances,zero-paint reference semantics,partial-import topology,wider table/reader accessibility,performance and platform acceptance are not certified. Local only;no VoiceOver/TTS,Books/Thorium,reader/system settings,real documents,GitHub,commits,releases or installed-main-app changes.

[Source record](../doc/epub-fixed-cross-page-hosts-2026-12-07.json)

### E116 — Cross-anchor and table-cell linked-story order with safe native persistence

2026-12-07: E116 verifies bounded cross-anchor and table-cell linked-story fixed-layout order. Source-linked frames and their host/table owners form connected authoring units. Native paint is produced first; explicit frame/call events expand each page-local story once in source flow at its first emitted logical reference, preserving host before/object/after order, repeated-container chains and all original paint stamps. Ordinary structural-group order stays independent; source tables/text are not rasterized. Save/Cancel/Default uses the existing guarded Stories Across Groups editor and page JSON; incompatible or split connected orders fail before writes. A native persistence bug was reproduced: FrameObject master identity was lost before relinking. Full native loading now restores known saved inline-master identity, including nested groups, separately from clipboard/pattern import. Native171 and compatibility170 cells now save outgoing links and unique frame IDs, omit repeated continuation stories and reconnect through the existing identity map. Full-save cross-inventory predecessors no longer duplicate shared text. Invalid cell identities/targets reject safely, and missing generic source pointers no longer cause null dereferences. Isolated master snapshots allow validated linked cells and settle only invalid cloned chain layouts after final parent placement; source caches remain untouched. Reflowable linked-cell content fails explicitly rather than repeating a whole story in every cell.40 positive contexts span10 geometries,normal/master ownership and171/170 reopening:both anchor/cell link directions,nested groups,same-page linked hosts,within/across/revisited tables and an anchored table.24 model/corrupt-file guards plus the actual connected-unit editor yield67 new QtTest results. All43 affected Mac CTests pass (578.86s;2730 QtTest results).80 EPUBs preserve40 exact SLA pairs and pass EPUBCheck5.4.0 with zero findings. All256 older packages/1970 resources remain timestamp-only exact. Full per-SVG invariance,source-chain text/count checks,undo/redo,dirty-state safety,readable Qt offscreen capture and scoped source/binary pins are in E116. Cross-page anchor-host attribution,zero-paint reference semantics,partial-import/clipboard topology,broad complex-script/reader/platform acceptance and fixed table/header accessibility are not certified. Mixed/cross-master or backwards-spine graphs remain explicit blockers. X03-01/P7-X03 stay partial;14/22 fixed cases,2/5 fixed gates,27/44 checkpoints and112/133 technical entries are unchanged. Stable IDs and personal ticks are preserved. Local only;no VoiceOver/TTS,reader/system settings,real documents,GitHub,commits,releases or installed-main-app changes.

[Source record](../doc/epub-fixed-linked-contexts-2026-12-07.json)

### E115 — Cross-group linked-story fixed-layout reading order and page persistence

2026-12-07: E115 verifies an explicit physical-page Stories Across Groups override. Structural wrappers are flattened only for logical ordering; a linked story stays one source-flow unit even when it leaves and revisits groups, and multiple stories may share groups. Anchored images/tables remain with their host; anchored groups retain their own saved internal order. Page/structural-group ranks are retained but explicitly inactive under the override, with a visible scope label and preflight warning; Reset restores them and re-exposes any stale underlying metadata. Page-owned JSON and separate leaf UUIDs persist in native171/compatibility170 SLA and undo/redo, including page swaps, insertion, Delete Undo and Add Redo. Master-first duplicate-ID repair preserves another page's valid shared-master references. Save repairs stale/malformed complete orders explicitly; split/reversed/partial/foreign proposals fail before writes.16 normal/master fixtures cover revisited/shared/nested/transformed groups, two stories, native paint interleaving and anchored mixed content.24 guard rows, the real modal editor and5 lifecycle rows yield48 new QtTest results; all42 affected Mac CTests pass (422.86s;2663 QtTest results).32 EPUBs cover64 physical pages,16 exact SLA pairs and396 unchanged SVG paint payloads; EPUBCheck5.4.0 reports zero findings.224 older group/master/small-cap packages and1734 resources remain timestamp-only exact. The final all-target build, source/binary pins, readable Qt offscreen capture and scoped diff review are recorded in E115. Cross-anchor/table-cell linked chains, mixed/cross-master contexts, backwards spine flow and the broader reader/semantic/platform matrix remain unqualified or explicitly blocked. X03-01/P7-X03 remain partial;14/22 fixed cases,2/5 fixed gates,27/44 checkpoints and112/133 technical entries are unchanged. Stable IDs and personal ticks are untouched. Local only;no VoiceOver/TTS,reader/system settings,real documents,GitHub or release changes.

[Source record](../doc/epub-fixed-cross-group-order-2026-12-07.json)

### E114 — Internal fixed-layout group reading order and recursive SLA owner restoration

2026-12-07: E114 verifies per-level fixed-layout group member ordering without restacking. Group Contents lists source-referenced normal,nested and anchored groups; master sequences belong only to the selected physical page. Group-owned JSON UUID sequences and child identities persist through current native SLA and undo/redo,independent of page order,reflowable ranks and other page/group scopes. Linked member units remain contiguous in source flow; native paint,coordinates,transforms,clips,resources and grouping stay unchanged. Default follows native member order with internal linked units kept together; unsupported external/revisited/multiple cross-unit stories reject rather than guessing an article tree. Explicit Save repairs stale/malformed identity lists;Cancel is read-only and Default clears only the selected sequence. The final chooser retains the selected nested path after Save/Cancel/reset.20 normal/master contexts cover nested groups,all three anchor modes,linked/nested-linked groups,interleaved native stacking and transformed text/image/table content.26 guards and the real nested chooser/editor yield49 new focused QtTest results,alongside63 prior order results. A real native171 loader bug was reproduced and fixed: nested master frames/table cells now inherit owner identity recursively before relinking.40 EPUB proofs cover80 physical pages and20 exact native reopen pairs;EPUBCheck5.4.0 reports no findings and full SVG payload maps prove paint invariance.184 earlier small-cap/master packages and1448resources remain timestamp-only exact.41 broader Mac CTests pass before the final UI-only correction;the final all-target rebuild and5 UI/order/workflow targets pass afterward. Model/loader hashes are unchanged across that correction;exact chronology and final source/proof pins are in E114. Qt offscreen editor and scrolled Group Contents captures are readable;no new reader,keyboard,speech or Windows/Linux certification. This closes the stated internal group slice,not every cross-boundary ordering/semantic context. X03-01/P7-X03 remain partial;14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints and112/133 technical entries are unchanged. Personal ticks/IDs are untouched. Local only,no VoiceOver/TTS,settings,real-document,GitHub or release changes.

[Source record](../doc/epub-fixed-group-order-2026-12-07.json)

### E113 — Page-scoped master and linked-story fixed-layout reading order

2026-12-07: E113 adds combined applied-master/normal-page order and atomic page-local linked-story units. Canonical physical-page UUIDs persist in current171 and compatibility170 SLA; page-scoped master rank attributes keep shared masters independent across pages and through swaps,insertion/reopen/deletion. A reproduced page-identity loss in Delete Undo and Add Redo is fixed using existing undo state;three repeated restore cases retain UUIDs and reconnect master ranks. Save/Default/undo/redo and no-op behavior preserve other pages,reflowable ranks and native paint. Linked frames stay contiguous in source flow,including reversed positions,grouped chains,cross-page continuation,empty tails,inline images and page-dependent folios/user marks. Stale/reversed/split/hidden/duplicate-identity or ambiguous ownership contexts are rejected without partial writes;nonprinting-layer roots are excluded.20 single/facing native contexts pass initial/reopen checks;9 guards,actual modal UI,identity and scope lifecycle checks give37 new QtTest results plus26 prior order results.40 exact native EPUB proofs cover80 pages and20 timestamp-only exact SLA pairs;all pass EPUBCheck5.4.0 with zero findings. Full per-SVG payloads retain paint,geometry and stacking;independent native/known-authored text verifies logical flow. All144 prior small-cap packages/1152resources remain timestamp-only exact. Final all-target build,37/37 affected Mac CTests (416.10s) and24 checklist checks pass after the page-undo fix. A166-target baseline passed before that last correction;it is not a final full-suite claim. Source/proof pins and chronology are in E113. Partial evidence links no longer display undefined completion dates. The Qt offscreen editor capture is readable;no new reader/keyboard/speech or Windows/Linux runtime certification. Whole groups/tables/anchors retain internal order;ambiguous interleaving,cross-master chains,backwards spine flow and broader semantics remain open. X03-01/P7-X03 remain partial;14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints and112/133 technical entries are unchanged. Personal ticks/IDs are preserved. Local only,no VoiceOver/TTS,settings,real-document,GitHub or release changes.

[Source record](../doc/epub-fixed-master-story-order-2026-12-07.json)

### E112 — Independent fixed-layout page-root reading-order authoring

2026-12-07: E112 adds a physical-page selector and fixed-layout page-root reading-order editor. Separate Integer ranks persist in native object attributes through SLA and undo/redo,without changing reflowable ranks,print geometry or stacking. Save is explicit;Cancel is read-only;Use Default clears only fixed ranks and supports stale/master/linked-context recovery. Independent text,image,table,group and anchored-content roots stay whole. Complete contiguous ranks are required;malformed,duplicate,partial,non-printing-stale or unsupported custom contexts block with located preflight errors. Ownership is checked before reset writes,so a foreign-owned item in a corrupt inventory cannot be touched. Default y/x ties match native layer order.26 focused results cover7 positive contexts/16 guards plus the actual dialog,with7 complete SLA pairs and exact per-SVG paint payload invariance.14 EPUB proofs pass official EPUBCheck5.4.0 without findings and independent logical-text/z-stack checks;all144 previous small-cap packages/1152resources remain timestamp-only exact. Final build,regression and checklist results are in E112. Qt offscreen dialog capture is readable;no new reader,keyboard or spoken-accessibility certification. Master and linked-story authoring,internal group/table/anchor order and broader semantics remain open. X03-01 remains partial;14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints unchanged. Local only,no VoiceOver/TTS/user-settings/real-document/GitHub changes.

[Source record](../doc/epub-fixed-page-order-2026-12-07.json)

### E111 — Persistent fixed-layout page presets and workflow verification

2026-12-07: E111 completes fixed-layout reusable page presets and the bounded native export workflow gate. Separate versioned fixed-layout preferences retain only progression,spread and orientation;publication fields,paths,fonts,licence/substitution permissions are excluded.32 names/80UTF16 units/64KiB and exact scalar ranges are bounded;malformed/unknown/cross-mode input rejects transactionally. Page Presets offers inert selection,explicit Apply,Save and No-default Replace/Delete confirmations. Stale preferences before actions or during confirmations cannot be clobbered;unusable-source callbacks refuse work. Actual isolated PrefsFile Unicode/XML save/reload and cross-document reuse pass. Save survives export Cancel;Apply preserves identity/path/consent and reruns preflight. Final all-target Mac build and31/31 affected CTests pass255.13s,including105 preset-codec,23 fixed-workflow,477 writer,106 all-caps and126 small-caps results plus existing reflowable session/preset checks. Final proof passes EPUBCheck5.4.0 with0findings and independent metadata/live-text checks;all144 prior small-cap packages/1152resources remain timestamp-only exact. Actual Qt850x650 offscreen panel capture is readable and unchanged between runs;no new Books/Thorium/native desktop or assistive certification. Persistence follows normal application-preference saves,not a new immediate-write/crash guarantee. E109+E111 close X04-02 and P7-X04:14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints;Phase7 stays incomplete. Local only,no VoiceOver/TTS/user-settings/real-document/GitHub/release changes.

[Source record](../doc/epub-fixed-presets-2026-12-07.json)

### E110 — Separate technical verification from personal cross-check counts

2026-12-07: E110 separates technical verification from browser-personal ticks in the offline checklist. Current111/133 technically verified entries are shown independently of the26/44 main phase checkpoints;entry totals include overlapping gates,reader samples and implementation slices. Saved-review provenance and both unchecked-verified/ticked-unfinished counts explain differences without resetting user decisions. A controlled nine-false review reproduces102/133 while technical111/133 stays unchanged;the user's actual storage was not inspected because the prior local-file UI route is restricted. Ten new DOM/storage tests bring the checklist suite to23/23:initialization never writes storage,old overrides persist,opposite overrides remain visible,malformed/unavailable/quota cases report honestly,and import rejects invalid state transactionally. All personal ticks still cannot certify Phase7. Storage key/schema/item IDs and all technical statuses are unchanged. No C++/exporter/build/reader/platform claim or actual browser-preference/tick mutation. Persistent fixed-layout presets remain pending. Local only;no VoiceOver.

[Source record](../doc/epub-checklist-review-counts-2026-12-07.json)

### E109 — Fixed-layout export setup lifetime,cancellation and revalidation

2026-12-07: E109 adds document-lifetime fixed-layout export setup memory for ordinary metadata,destination,progression,spread and orientation after export attempts or real Go to source. Cancel discards new edits;changed source metadata invalidates only its dependent remembered fields. Unknown schema/invalid choice indices are ignored. Font snapshots,licence consent and substitution approval are never recalled;reflowable setup stays separate.13 new lifecycle rows plus7 existing workflow rows pass (22 QTest results including lifecycle). Tests verify successful/failed exports,destination races,invalid metadata,missing parents,two-document isolation and synthetic SLA save/close/reopen without session serialization. Eight lifecycle output files of the same synthetic publication pass official EPUBCheck5.4.0 without findings and preserve requested metadata/live text. All144 E108 small-cap packages/1152 resources remain exact after OPF timestamps only. Build,regression and checklist details are recorded in E109. No new reader or spoken-accessibility claim;no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. Persistent fixed-layout presets and wider workflow/reader/platform gates remain open. X04-02 advances to partial,not complete;13/22 fixed cases,1/5 fixed gates,26/44 checkpoints. Local only.

[Source record](../doc/epub-fixed-session-lifecycle-2026-12-07.json)

### E108 — Native small-cap word continuity with original positioned Unicode spans

2026-12-07: E108 groups compatible native small-cap size spans into a shared live SVG text parent, retaining every original Unicode run, measured position/advance/size, font feature, clip, transform and destination ID. Only explicit LTR native line identities with identical language/baseline/transform/clips/link, full opacity and consecutive unique paint order can join; tabs, drop caps and intervening artwork remain independent. Complete cross-size casing context is checked; Greek Ήταν now rejects safely instead of silently changing casing. 27 writer scenarios and 72 positive/52 native guard rows pass through SLA reopening. Final all-target build and 28/28 affected Mac CTests pass in 384.04s, including 477 writer,106 all-caps and126 small-caps results. All144 EPUBs pass official EPUBCheck5.4.0 without findings; independent comparison retains9472 native runs,144 exact fonts,72 exact SLA pairs and all10048 object keys in576 continuous parents. All128 earlier all-caps packages/1024 resources remain timestamp-only exact. Books9.0(6655) renders both physical pages of75percent TTF and60percent CFF master-cell samples; MINI is exposed without artificial internal spaces and full-word selection across sizes succeeds. Coordinate AXError.noValue failures recover using visible toolbar/fresh native AX targeting,not exporter changes. No VoiceOver/TTS/settings/clipboard/annotations/bookmarks; Home restored. Other word/assistive semantics,complex typography/readers/platforms remain open. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 checkpoints. Local only.

[Source record](../doc/epub-fixed-text-continuity-2026-12-07.json)

### E107 — Native small-caps appearance and scaling without double synthesis

2026-12-07: E107 maps native synthesized small caps as original live Unicode with measured full/reduced glyph sizes and uppercase CSS,clearing font-variant small-caps to avoid double reader synthesis.72 TTF/CFF normal/static-master text/cell rows include60/75/90percent scaling,mixed normal text,French/Greek/Cyrillic/Turkish,inherited language and combined all-/small-caps flags through complete SLA reopening.48 guards retain source/context/normalization/expansion/missing-glyph protections and reject0/101percent cached-layout preferences. The newly supported small-caps rejection becomes an unsupported-shadow guard,not a weakened blocker. Final all-target build and28/28 affected Mac CTests pass364.77s,including450 writer,106 all-caps and122 small-caps results. All144 EPUBs pass official EPUBCheck without findings:288pages,9472 live-text elements,144 exact native fonts and72 timestamp-only exact SLA pairs. Sizes18/13.5/10.8/16.2px match native full/75/60/90percent paint;160 zero-advance trailing-whitespace runs retain source text. All128 earlier all-caps packages/1024resources remain exact after timestamps. Books9.0(6655) renders both physical pages of75percent ordinary TTF and60percent mixed-normal CFF master-cell proofs;IDENTITY visibly selects on Page2. AX exposes M/INI size fragments:full-word continuity,clipboard/search and actual assistive behavior remain open,not inferred from appearance. Offscreen/stale UI targets recover via visible coordinates/fresh View thumbnails;exact file imports and Home restoration confirmed. No VoiceOver/TTS/user settings/clipboard/annotations/bookmarks. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 checkpoints. Complex casing,semantics/readers/platforms remain open. Local only.

[Source record](../doc/epub-fixed-native-smallcaps-2026-12-06.json)

### E106 — Precomposed Unicode all-caps and missing-glyph safety

2026-12-06: E106 extends native fixed-layout all-caps to one-to-one NFC/precomposed BMP Latin,Greek,Cyrillic letters while retaining original Unicode and exact native metrics/features. Whole emitted runs must reproduce native casing:Greek άι/ήταν contextual differences now fail actionably. Missing all-caps font glyphs are rejected before the empty-glyph early return;the first regression exposed8 silent-omission failures,retained in evidence and fixed without weakening tests.64 TTF/CFF normal/static-master text/cell rows include French accents,Greek final sigma,Cyrillic diaeresis,Turkish dotted/dotless letters and inherited publication language through full SLA reopening.40 guards retain normalization/expansion/script/small-cap/language/context/font protections. Final all-target build and27/27 affected Mac CTests pass335.72s,including450 writer and106 all-caps results. All128 EPUBs pass official EPUBCheck without findings:256pages,800 live-text elements,704 all-caps runs,96 plain runs,128 exact native fonts and64 timestamp-only exact SLA pairs. All1024 resources match the earlier positive generation;all48 E105 packages/384 resources remain exact after timestamps. Books9.0(6655) renders both actual pages of Greek TTF and Cyrillic CFF master-cell samples,with visible Page2 word selection. Original XML remains unchanged;clipboard/search/speech and comprehensive linguistic review are not inferred. Exact single-file imports and Home restoration confirmed;no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 checkpoints. Expansions,combining sequences,other scripts,small caps and broader typography/semantics/readers/platforms remain open. Local only.

[Source record](../doc/epub-fixed-unicode-caps-2026-12-06.json)

### E105 — Native all-caps source and language-safe visual mapping

2026-12-06: E105 preserves original printable-ASCII text for native all-caps styling, using live SVG text-transform and exact native baselines/advances rather than replacing characters. Effective EPUB language must reproduce the native casing; non-ASCII/expanding source, small caps and mismatched language fail with located blockers.24 TTF/CFF normal/static-master text/cell rows cover English, adjacent normal runs and authored Turkish dotted-I casing through full SLA reopening;16 guards preserve source/layout/selection/undo/dirty state. Final all-target build and27/27 affected Mac CTests pass239.74s,including450 writer and42 all-caps results.48 final EPUBs pass official EPUBCheck without findings:96pages,320 live-text elements,224 all-caps runs,96 plain runs,48 exact native fonts and24 timestamp-only exact SLA pairs. All384 resources equal the reader-tested generation after OPF timestamps only. Books9.0(6655) renders both pages of English mixed-case TTF and Turkish CFF master-cell proofs;Page2 word selection is visible. Original XML case is retained;clipboard/search/speech precision is not certified. Import-key/temporary path-resolution failures are UI automation issues recovered with exact file selection and keypad Enter,not exporter fixes. Both QA windows closed and Home restored;no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 phase checkpoints. Broader Unicode casing,small caps,typography/semantics/readers/platforms remain open. Local only.

[Source record](../doc/epub-fixed-native-allcaps-2026-12-06.json)

### E104 — Signed native drop-cap spacing and paragraph indents

2026-12-06: E104 permits finite native drop-cap gaps from -1000 through1000points,retaining native glyph paint width and all body positions rather than shrinking the initial to its reserved span.48 TTF/CFF normal/static-master text/cell rows include16 new -8/-4point cases,with18point paragraph margin,-6point first-line indent and effect-indent enabled in one mode.40 guards retain both signed bounds,NaN and unsupported-initial rejection. Final all-target build and26/26 affected Mac CTests pass320.42s,including450 writer and90 native-cap results.96 EPUBs pass official EPUBCheck without findings:192pages,992 live-text elements,192 initials,96 exact native fonts and48 timestamp-only exact SLA pairs. All64 E103 fixture packages/512 resources remain exact after timestamps. Books9.0(6655) renders both actual pages of TTF negative-spacing and indented CFF master-cell samples;Page2 initial selection is visible. Tight authored spacing produces native overlap in these deliberate fixtures;export preserves it,not auto-corrects typography. Tall selection rectangles/copy precision remain uncertified. Fading toolbar target failure is recovered via fresh state/View thumbnails;Home restored,no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 checkpoints. RTL/complex initials,other typography/semantics/readers/platforms remain open. Local only.

[Source record](../doc/epub-fixed-cap-spacing-2026-12-06.json)

### E103 — Native live drop caps with preserved glyph width and wrapping

2026-12-06: E103 maps bounded native single-letter LTR drop caps as live Unicode,with exact effective font size,offsets and painted glyph advance separate from paragraph gap/tracking.32 TTF/CFF normal/static-master text/cell rows include A/É/Ω/Ж,2–4 lines and an authored initial style;40 located guards protect unsupported initials/metadata/omission. Final all-target build and26/26 affected Mac CTests pass249.35s,including450 writer and74 native-cap results.64 regenerated EPUBs pass official EPUBCheck without findings:128pages,672 live-text elements,128 live initials,64 exact native fonts and32 timestamp-only exact SLA pairs. All512 resources equal Books-tested earlier output after timestamps. Books9.0(6655) renders both pages of TTF É and CFF named-style Ж master-cell samples;enlarged initials visibly select on Page2. Tall selection rectangles extend below initials;separate body-word/copy/range/search/speech precision is not certified. Explicit thumbnails confirm Page1 after arrow navigation only pans focused content. Home restored;no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. Initial fixture auto-type compile and snapshot-helper deselection failures are retained honestly;source selection/export behavior was not patched to hide them. Broader typography/RTL/complex initials/semantics/readers/platforms remain open. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 phase checkpoints. Local only.

[Source record](../doc/epub-fixed-native-dropcaps-2026-12-06.json)

### E102 — Native punctuation tab leaders with live story text

2026-12-06: E102 adds native LTR dot,dash,underscore and middle-dot tab leaders as decorative live punctuation at exact native glyph origins;logical TAB and surrounding text remain selectable.80 TTF/CFF normal/static-master text/cell rows,including32 new leader rows,pass through full SLA reopening;20 located guards and19 typed writer cases cover unsupported/omitted/bounded paint. Final all-target build and96/96 Phase7 Mac CTests pass1222.32s,including450 writer results and102 native tab results. All160 EPUBs pass official EPUBCheck with zero findings:320pages,1600 logical live-text elements,672 tabs,256 leader groups/4800 marks,160 exact font assets and80 timestamp-only exact SLA pairs. Books9.0(6655) renders both pages of TTF dot and scaled CFF underscore master-cell samples;actual Item selection succeeds on Page1/2 respectively. Initial blank TTF view recovers after page navigation;collapsed CFF selection targets fail before a refreshed Page2 word target succeeds. Those observations remain recorded,not declared exporter fixes. Home restored;no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 phase checkpoints. Other/RTL leaders,broader typography/semantics/readers/platforms remain open. Local only.

[Source record](../doc/epub-fixed-native-leaders-2026-12-06.json)

### E101 — Native nonleader tabs with exact fixed-layout positions

2026-12-06: E101 adds standalone positive-advance tab runs without merging or reconstructing reader tab stops.48 TTF/CFF normal/static-master text/cell rows cover auto,left,right,decimal,centred and leading/consecutive tabs through full SLA reopening.431 writer results,96 clean final EPUBs/192 pages/960 live-text elements/416 tab runs/48 exact SLA pairs pass. Full161 configured Mac CTests pass1397.15s before final diagnostic-only first-error preservation;after it,the all-target rebuild and9 focused targets pass82.04s,including62 native tab results and strict multi-tab leader error checks. All768 final resources equal earlier proofs apart from timestamps. Books9.0(6655) shows both pages of TTF decimal and CFF centred-master-cell samples;Page1 word selection succeeds in both after resolving transient UI automation failures. Home restored;no VoiceOver/settings changes. X02-01 remains partial:13/22 fixed cases,1/5 fixed gates,26/44 phase checkpoints. Leaders,nonpainting/nonpositive tabs,RTL/dynamic-field combinations,wider semantics/readers/platforms remain open. Local only.

[Source record](../doc/epub-fixed-native-tabs-2026-12-06.json)

### E100 — Bounded native OpenType overrides in fixed-layout live text

2026-12-05: E100 preserves explicit ligature,kerning and number-style settings as safe per-run CSS without merging adjacent feature changes or rasterizing text. Strict malformed/ranged/repeated/budget preflight guards remain located. Fresh all-target Qt6.11.2 build;160/160 configured Mac CTests pass1882.13s,425 writer results,42 focused native feature results and48 font-identity results.64 EPUBs are EPUBCheck-clean:128 pages,160 live-text elements,64 exact native font assets,32 exact SLA pairs. Books9.0(6655) renders both body pages of TTF ordinary and CFF mixed-feature master-table samples;actual word selection succeeds in both;Home restored,no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. Thorium and optional Noto script-font fixtures were not restored this slice;do not infer current Indic/RTL or wider reader/platform acceptance from the160 count. X02-01 remains partial;13/22 fixed cases,1/5 fixed gates,26/44 overall. Local only.

[Source record](../doc/epub-fixed-font-features-2026-12-05.json)

### E99 — Exact native fixed-layout font identity and recoverable selection

2026-12-04: Strict export verifies exact standalone TTF/OpenType-CFF source bytes and all live SFNT tables rather than family/style alone;reject stale or wrong same-family snapshots without emptying the font selector. Explicit valid substitution is warned and navigable,not implicit permission. Final all-target build and160/160 Mac CTests pass1343.73s;48 focused native results,415 writer and27 local portable checks. All64 EPUBs pass EPUBCheck without findings:128 pages,128 live-text elements,32 exact SLA reopen pairs and64 byte-identical native font assets,no rasterized text. All512 resources match reader-tested proofs apart from timestamps. Books9.0/Thorium3.5.1 render Regular TTF and BoldItalic CFF master-cell samples on both pages;Thorium text selection passes. X02-01 is partial;no new broad completion tick:13/22 fixed cases,1/5 fixed gates,26/44 overall. Complex-script/glyph,semantic and wider reader/platform gates remain. Local only,no VoiceOver/settings changes.

[Source record](../doc/epub-fixed-native-font-identity-2026-12-04.json)

### E98 — Per-page master tables with live cells and fields

2026-12-04: X02-12 verifies isolated cells/styles, native paint, LTR/RTL order, grouped/anchored transforms and per-page folios/variables/running headers without source mutation. Mac159/159 CTests pass1351.56s;120 focused native,415 writer,27 local portable. All184 EPUBs pass EPUBCheck:552 pages,6192 live-text elements,92 SLA pairs,no rasterized text.38 pairs are timestamp-only exact;54 differ only in bounded native clip rounding and sub-2.05e-12 transform representation. Text/styles/colours/resources stay exact. Books9.0/Thorium3.5.1 render all pages of direct,inline-group and transformed custom/RTL proofs;Thorium cell selection passes in all three.13/22 fixed cases,1/5 fixed gates,overall26/44;Phase7 incomplete. No VoiceOver/settings changes;all code local.

[Source record](../doc/epub-fixed-master-tables-2026-12-04.json)

### E97 — Grouped and anchored live fixed tables on native canvas transforms

2026-12-04: X02-11 verifies grouped/nested normal-page tables, direct inline/above-line/custom tables, anchored table groups/nested groups and tables anchored in grouped text. Reuse validated native group/ObjectBox transforms, character scale/baseline adjustment, real ancestor crops, native solid/compound paint and live cell runs; effective RTL DOM order remains independent of z-order and before/table/caption/after prose. Handle inline OwnPage=-1/cell-cache differences without source relayout; top-level page and all structural/master guards remain strict, and cell fields stay blocked. Final all-target build and full Mac158/158 CTests pass in1244.29s;92 nested-native,55 normal-table,415 writer,27 local portable and12 checklist results pass. All144 current EPUBs pass EPUBCheck with zero messages:320 pages,3352 live-text elements,72 complete SLA pairs.44 pairs are timestamp-only exact;28 differ only in six-significant-digit native clip-bound dimensions (<0.000483) and transform representation (<7.05e-12); text/styles/colors/resources are exact. Native per-run baselines/advances,border endpoints,fill/clip corners and an independent convex active-crop oracle pass on both sides of reopening. Books/Thorium show inline-caption,grouped-owner above-line and reflected nested page-relative tables on all declared pages;actual Thorium cell-text selection passes. Authored clipping/reflections are retained,not removed to reveal hidden source content. Earlier native overset and Qt path-boolean fixture failures are retained honestly in E97.12/21 fixed cases,1/5 fixed gates;overall26/44,Phase7 incomplete. Local only,no VoiceOver.

[Source record](../doc/epub-fixed-grouped-anchored-tables-2026-12-04.json)

### E96 — Live normal-page fixed tables and preserved native no-fill overrides

2026-12-04: X02-10 verifies normal-page fixed-layout tables with live cell text, solid fills and native collapsed solid/compound borders, merged/interleaved spans, rotation, padding, alignment and effective-direction DOM order. Fixed a real native SLA loader bug that discarded explicit no-fill overrides on colored parent cell styles. Final all-target build and full Mac 157/157 CTests pass in 1208.39s; 54 native table results, 415 writer results, 27 local portable checks and 12 checklist tests pass. All 64 current EPUBs are EPUBCheck-clean: 128 pages, 1072 live-text elements, 32 complete SLA reopen pairs with all resources exact after timestamps only. Native baselines/advances and border endpoints/thickness/CSS colors match; stable native raster interiors allow only one RGB quantization step with exact alpha. Books/Thorium render rotated interleaved, compound and inherited/direct/no-fill samples on both pages; actual Thorium cell-text selection passes. Original fixture/frame mismatch and native None-fill failure are retained in E96. Nested tables, non-solid borders, semantic table/header navigation, native fonts/complex scripts and broad reader/platform gates remain open. 11/20 fixed cases, 1/5 fixed gates; overall 26/44, Phase 7 incomplete. Local only, no VoiceOver.

[Source record](../doc/epub-fixed-native-tables-2026-12-04.json)

### E95 — Complete isolated master text-wrap contexts

2026-12-04: X02-09 verifies native master-flow instances with non-printing obstacles/layers,bbox/frame/contour/image-clip and validated named-stroke geometry,linked/reversed/grouped/nested stories and combined anchored-image wrap.60 final native results compare exact text,world baselines/advances and active/no-wrap controls;44 complete native SLA pairs plus two runtime-only cache cases generate90 EPUBs/270pages. Real named PSD paths persist;bare missing-source clipping caches are explicitly runtime-only.42pairs are timestamp-only exact;two have numeric geometry differences below3e-13.24PNGs/1152exact pixels and4494live text elements pass.156/156Mac CTests pass1252.43s before the last incomplete-cubic guard/two rows;final all-target rebuild,13focused CTests and all90 regenerated validator/payload checks pass afterward. All90 match the reader-tested generation apart from timestamps. Thorium/Books render printed/hidden/named-path/anchored wrap and current9/10/11folios;Thorium continuation selection passes.415writer,27portable and12checklist checks pass.10/19fixedcases,1/5fixedgates;overall26/44,Phase7 incomplete. Local only,noVoiceOver.

[Source record](../doc/epub-fixed-master-wrap-2026-12-04.json)

### E94 — Linked master stories and grouped page/spread anchors

2026-12-03: X02-08 verifies same-applied-master native shared-chain flow, current fields, empty tails, reversed physical order and grouped/nested page/spread anchors with scale/rotation/flips. Final155/155Mac CTests1082.17s,14focused,50linked-native,55prior-context,415writer,27portable and12checklist checks pass.76zero-message EPUBCheck packages cover228pages,38complete SLA reopenpairs,144PNGs and6912exact pixels.35pairs are timestamp-only exact;three differ solely in numeric SVG geometry below2.1e-13,with exact text/resources. Thorium/Books show complete current9/10/11folios andChapter0/1/2pluspage-right images;Thorium continuation/reversed-head text selection and transformed spread-spine navigation pass. Linked external-wrap/cross-master and broader table/font/reader/platform requirements remain open.9/18fixedcases,1/5fixedgates,overall26/44;Phase7 incomplete,local only,noVoiceOver.

[Source record](../doc/epub-fixed-linked-masters-2026-12-03.json)

### E93 — Per-page master folios,running headers and anchored images

2026-12-03: X02-07 verifies isolated native snapshots for section folios/counts,variable-text fields,running headers and supported non-inline master images,including grouped field text and multiline expansion. Fixed source/resource/cache bugs are covered by154/154Mac CTests1097.76s;the final grouped-reference/non-printing-flow guards,source-target correction and wrapping fixtures then receive an all-target rebuild,13/13focused CTests,55native and415writer results.27portable and84zero-message EPUBCheck packages pass,with256pages,40complete normalized SLA reopenpairs,96PNGs and4608exact pixels.208mode/case/fallback comparisons and four runtime edit/repagination/reassignment exports pass. Thorium/Books show correct9/10/11folios,Chapter0/0/2andpage-relative images;Thorium exact-header selection passes. All76earlier resources match final regeneration apart from timestamps. Linked master chains,grouped page/spread-relative anchors,non-printing wrap obstacles,unsupported marks/tables/effects/full typography and broader reader/platform gates stay open. Phase7 remains incomplete;local only,noVoiceOver.

[Source record](../doc/epub-fixed-master-context-2026-12-03.json)

### E92 — Static applied masters in fixed-layout EPUB

2026-12-03: X02-06 verifies static master text/images/groups and inline images on assigned pages,with native origin/layer ordering,source-state safety and master-source navigation.191 focused native/regression,415 writer and27 portable checks pass;60 zero-message EPUBCheck packages cover180 pages,28 complete normalized SLA reopen pairs,96 PNGs and4608 exact pixels. Runtime ChangedMasterItem cases are separate from persistence. Thorium/Books show A/B/A physical-page navigation and master artwork;Thorium exact caption selection passes. Final153/153Mac CTests pass1097.37s after the final implementation;12 checklist tests and scoped diff review also pass. Dynamic folios/counts/marks,running headers and non-inline master anchors remain blocked under pending X02-07,not falsely ticked. Phase7 remains incomplete;local only,no VoiceOver.

[Source record](../doc/epub-fixed-static-masters-2026-12-03.json)

### E91 — Native fixed-layout anchored and grouped images

2026-12-03: X02-05 verified for inline/above-line/custom images,page/anchored/nested image/live-text/rectangle groups and images anchored in grouped text. Native ObjectBox geometry,group flips/scales/rotations,actual rectangular ancestor clips,source-local crops and logical/paint order are retained without text rasterization or source mutation.67 native checks,415 writer,27 portable and27 sanitizer-enabled portable pass;104 zero-message EPUBCheck packages,52 all-resource SLA comparisons and936 independent pixels pass.42 reopen pairs are timestamp-only exact;10 have only measured native SLA geometry rounding below0.0004,not exact geometry-byte equality. Thorium andBooks show current nested proof;Thorium group caption selection passes. Final152/152Mac CTests pass1091.00s after the final implementation; broad fixed gates and phase remain open. No VoiceOver or publication.

[Source record](../doc/epub-fixed-native-anchors-2026-12-03.json)

### E90 — Native fixed-layout image placement and cropping

2026-12-03: X02-04 verified for ordinary normal-page linked/embedded images: automatic frame-local crops,scales/offsets/flips/rotations,PNG alpha/sRGB and fill-image-border order; original source/reflowable crop setting/cache/metadata/dirty state unchanged. Final396 native/image results,414 writer,9 focused CTests,27 local portable pass;92 zero-message EPUBCheck packages,44 complete normalized SLA reopen pairs and2016 independent pixel probes. A151-test full run precedes the final reader-driven CSS-grid alpha/SVG sampling correction; the correction is rebuilt and retested. Current Thorium/Books show clean clip boundaries and native placement; no VoiceOver/TTS/preferences/publication. Grouped/anchored/master/table/compositing and named source-path persistence remain open.

[Source record](../doc/epub-fixed-native-images-2026-12-03.json)

### E89 — Fixed-layout foundation, safe package writer and initial native/UI work

2026-12-03: Separate bounded fixed pages and safe writer verified: 414 writer tests,28 native/workflow results,eight final focused CTests,27 local portable and408 sanitized neutral results pass.46 current packages pass official EPUBCheck with zero messages and independent payload checks,eight complete SLA reopen pairs,30 PNG decodes and18 original font copies. Two150-test Mac runs pass before a final isolated stroke-join correction; that correction receives an all-target rebuild and focused retest. P7-X01 and explicit-mode/preflight subcase close; full native object/master/font fidelity,settings lifecycle and broader reader/facing/keyboard qualification stay open. No VoiceOver or publication.

[Source record](../doc/epub-fixed-layout-foundation-2026-12-03.json)

### E88 — R01–R06 finite reflowable implementation gates verified

2026-12-03: All six finite reflowable gates verified. Final current-build147/147Mac regression passes in1057.13s, with no failures/skips;183focused native,345writer,408sanitized neutral and27portable results pass.666fresh zero-message EPUBCheck packages,250complete all-resource reopenpairs and82PNGdecodes pass. Actual Thorium Unicode/inline/group/tab selection and two exact keyboard note returns pass; Books long list paginates through four pages. Its short initial proof still reproduces the separately open ABK06 blank view. RFL23 closes only finite visual/selectable-content acceptance, not clipboard/speech certification. Phase7 remains incomplete;fixed-layout/reader/AT/native-platform gates remain open. No VoiceOver or publication.

[Source record](../doc/epub-r06-closure-2026-12-03.json)

### E87 — R05 original-source masks,effects and colour verified

2026-12-02: 645/645final native,343writer,407neutral and27portable tests pass.792fresh clean EPUBCheck packages,396complete normalized reopenpairs and792independent PNG decodes pass. Actual Thorium source-group and skewed translucent crop proofs preserve before/after flow and exact English/Telugu/Arabic group selections,without VoiceOver.

[Source record](../doc/epub-r05-closure-2026-12-02.json)

### E86 — R04 supported-format and source fidelity gate verified

2026-12-02: Final1003native,343writer,407neutral,27portable and1997ASan/UBSan PSD results pass.954new representative packages validate with zero EPUBCheck messages;468complete normalized reopenpairs and independent source/PNG decoding pass. Thorium CMYK/Lab full/crop/group and sharpSVG/crop samples render with selectable prose. Other native platforms/AT/production colour remain separate.

[Source record](../doc/epub-r04-closure-2026-12-02.json)

### E85 — R03 finite tables,borders,row/column headers and pagination verified

2026-12-02: Finite R03 verified,including newly authored row-header columns and merged tier associations via Inspector/undo/SLA.211final native,342writer,407neutral,27portable and6targeted CTests pass.189current table packages verified:48new EPUBCheck-clean plus141exact normalized regenerated clean-baseline payloads;76complete native reopenpairs. Current Thorium LTR andBooks grouped RTL long tables retain endpoints/borders/continuations at1024x768and3440x1395defaults;window sizes restored. Native row-header proof exposes roles andexact Telugu/Arabic/group selections. Known Books short-view/AT/print-geometry/platform limits remain separate;noVoiceOver.

[Source record](../doc/epub-r03-closure-2026-12-02.json)

### E84 — R02 finite linked-container/artwork contract verified

2026-12-02: Finite R02 cases verified:distinct linked-frame paint ranges preserve semantic text,explicit bounded mesh/pattern/mask/shadow/blend conversion preserves non-text artwork and independent group prose/tables. Final254native checks pass,including newly reproduced/fixed compound-border shadow clipping and malformed-pen guard;540clean EPUBCheck packages/264complete native reopenpairs,independent pixels and actual Thorium rendering/selection pass. Full141Mac regression passed before final localized guard/bounds/help changes;all-target rebuild and focused final rerun pass afterward.27portable/407neutral sanitized/341writer pass. Cached tile detail,isolated-backdrop blending and reader-width geometry are explicit;original-source pattern quality remains R05. AT/Books/native-platform qualification stays separately open.

[Source record](../doc/epub-r02-closure-2026-12-02.json)

### E83 — R01 finite semantic anchored/grouped-content contract verified

2026-12-02: All six finite R01 cases verified,including whole-subtree opacity,supported blends/shadows/gradient masks without flattening text/tables.70native group contexts yield280exports/140complete reopenpairs;340writer and406neutral/sanitized results pass.352group payloads are validated,with four actual Thorium CSS/Plain/note reader proofs. Final combined233native results and141/141fullMac plus27/27local portable CTests pass. A real seven-case aggregate pattern-mask reopen regression was isolated to inconsistent4x4/500x500preview sampling;five refresh paths now use the existing whole-pattern renderer. New refresh/multi-member/reopen regression and full mask matrix pass109results;the originally failing PSD-before-pattern order passes637results. Prior failure logs retained;no assertions relaxed. An extra384fresh canonical-pattern packages pass EPUBCheck with zero messages and192complete normalized reopenpairs;PNG/alpha/resource checks pass. R01 completion is scoped to its finite semantic placement/content contract;RFL23/R06/P7A exact-initial/complex-script selection reporting and all unperformed AT/Books/platform qualifications stay open. Phase7 is not complete;R02–R06 remain pending. Local only;no VoiceOver or GitHub publication.

[Source record](../doc/epub-r01-closure-2026-12-02.json)

### E82 — Finite R01 acceptance:heading blocks,table note calls and semantic note bodies

2026-12-02: Introduced a finite case matrix for R01–R06,rendered beneath the existing stable gate IDs. R01-02,03,04 verified:608 heading packages,160 table-note packages and136 final note-body packages pass fresh EPUBCheck with zero messages;256,64,48 complete native reopen pairs respectively. New semantic note-body writer/native extraction and document-owned SAX references retain images,tables,nested groups,Unicode metadata and exact backlinks. Final native147/writer268 results pass;neutral405 and sanitizer405 results pass. Final staged EPUB10/10 CTest rerun passes after the earlier full141/141 Mac regression. Actual final Thorium table/image/nested-group proofs retain selectable text,metadata,visible markers and exact-call returns,including three stepwise keyboard table cycles. R01 group compositing is in progress and not verified;the parent gate and all six reflowable gates remain unticked. No VoiceOver,TTS,settings change or GitHub publication.

[Source record](../doc/EPUB_REFLOWABLE_ACCEPTANCE.json)

### E81 — Bounded16-bit-per-channel Lab PSD ZIP and precision-preserving colour conversion

2026-12-02: Flattened three-channel 16-bit-per-channel Lab PSD ZIP (with or without prediction) now imports and exports. Original BE full-range unsigned words become interleaved host-endian Lab16 codes, with all bits retained through LittleCMS conversion before final 8-bit sRGB PNG output. Standard untagged D50 Lab and the existing matching bounded v2/v4 Lab ICC pipeline policy are retained; no signed-chroma or ICC v2 PCS encoding is guessed. Native Lab16 preview is colour-managed from original words in an isolated CMM context, labelled sRGB after conversion rather than attaching a Lab ICC to RGB bytes. Existing 8-bit paths remain unchanged. The 4-million-pixel/1 MiB Lab ICC bounds remain. 32-bit Lab is explicitly rejected because Adobe documents Lab8/16,not32. Verification: 1,864 decoder/sanitizer results and 120,000 deterministic mutations; 534 legacy plus147 focused native results across672 unique contexts,including24 new crop/linked/embedded/anchor/group save-reopen contexts,24 plain-vs-prediction comparisons,22 direct profile/ZIP cases and18 native/export invalid-source cases. Neutral ramps match an analytic D50 reference;alternate Lab-double/RGB16 colour reference and explicit early-quantization negative control pass. All48 new EPUBs pass EPUBCheck;1296 prior complete normalized payloads are unchanged,with672 matching reopenpairs. Independent psd-tools decoding recovers exact words from24 Lab sources. Three Thorium full/crop/group proofs render with selectable continuation/group text. Mac141/141 and portable27/27 pass. Broader profile/raw-RLE/layer/real-file/colour/reader/platform gaps remain open. Local only;no VoiceOver.

[Source record](../doc/epub-psd-lab-depth-2026-12-02.json)

### E80 — Bounded16-bit-per-channel CMYK PSD ZIP and precision-preserving ink/profile conversion

2026-12-02: Flattened four-channel 16-bit-per-channel CMYK PSD ZIP (with or without prediction) now imports and exports. Stored ink complements are normalized once at full precision into native-endian ink words, then converted using the matching embedded CMYK ICC and LittleCMS TYPE_CMYK_16; reduction to 8-bit sRGB PNG happens after colour conversion. No RGB/alpha reinterpretation or default print profile is guessed. Native preview remains 8-bit. The 4-million-pixel and 2 MiB CMYK-profile bounds remain. 32-bit CMYK is explicitly rejected: Adobe documents CMYK at 8/16 bpc, not 32-bpc HDR. Verification: 1,755 decoder/sanitizer cases and 114,000 deterministic mutations; 535 legacy plus 123 focused native results across 648 contexts, including 24 new CMYK crop/linked/embedded/anchor/group save-reopen cases, 24 native plain-vs-prediction comparisons, six direct ICC cases (generic, press and exact-2-MiB padding-only QA derivative), 19 new export rejection sources and 18 native rejection checks. All 48 new EPUBs pass EPUBCheck; 1,248 prior complete normalized payloads are unchanged, with 648 matching reopen pairs. The independent psd-tools reader recovers exact stored words and ink amounts from all 24 CMYK sources. Three Thorium full/crop/group proofs retain selectable text and next-page continuation. Mac 141/141 and portable 27/27 pass. Broader CMYK/profile/raw-RLE/layer/real-file/reader/platform verification remains open. Local only; no VoiceOver.

[Source record](../doc/epub-psd-cmyk-depth-2026-12-02.json)

### E79 — Bounded higher-depth grayscale PSD ZIP and precision-preserving Gray ICC conversion

2026-12-02: Flattened one-channel 16-bit integer and finite SDR 32-bit float grayscale PSD ZIP (with or without prediction) now imports and exports. Original grayscale precision is retained through Gray ICC-to-sRGB conversion, then encoded as the existing 8-bit PNG output. Untagged 16-bit assumes encoded sRGB; untagged 32-bit assumes linear sRGB. Tagged 32-bit requires an explicit identity Gray kTRC in an XYZ input/display/output ICC profile. Nonlinear/LUT/ambiguous float profiles, HDR/negative/non-finite samples and higher-depth raw/RLE remain explicit errors. The 4-million-pixel bound is retained. Verification: 1,682 decoder and sanitizer cases, 108,000 deterministic mutations; 535 legacy plus 99 focused native results across 624 contexts, including 48 new grayscale persistence/crop/linked/embedded/anchor/group cases, 48 native plain-vs-prediction comparisons, 24 direct higher-depth Gray ICC conversions and 28 new bad-source checks. All 96 new EPUBs pass EPUBCheck; 1,152 earlier complete normalized payloads are unchanged, with 624 matching reopen pairs. The independent psd-tools reader recovers exact source samples from all 48 new grayscale files. Three Thorium full/crop/group proofs retain selectable text and next-page continuation. Mac 141/141 and portable 27/27 pass. Broader Gray ICC, PSD, real-file, reader and platform work remains open. Local only; no VoiceOver.

[Source record](../doc/epub-psd-gray-depth-2026-12-02.json)

### E78 — Bounded higher-depth RGB PSD ZIP and prediction

2026-12-02: Flattened three-channel16-bit integer and finite SDR32-bit floating RGB PSD ZIP, with/without prediction, now imports and exports using depth-specific row reconstruction.16-bit word accumulation is modulo65536;32-bit accumulates shuffled byte planes before interleaving BE floats. Higher precision survives until export-local sRGB conversion,then8-bit PNG.32-bit requires explicit linear RGB ICC or untagged linear sRGB;reject HDR/negative/non-finite/nonlinear/ambiguous data,no silent tone mapping.4million-pixel bound.1537decoder/ASan+UBSan results and102000deterministic mutations;535legacy plus51focused native results across576contexts,including48new linked/embedded/inline/group/crop save-reopen cases and19new rejection sources.96new current EPUBCheck passes,1056prior complete normalized payloads unchanged,576complete reopenpairs.48independent psd-tools comparisons recover exact16-bit words/32-bit float bytes.Three Thorium full/crop/group proofs retain selectable text and next-page continuation. Mac141/141 and portable27/27 pass. Higher-depth non-RGB,raw/RLE,HDR/layers/alpha/PSB and broader real/reader/platform validation remain open. Local only,no VoiceOver.

[Source record](../doc/epub-psd-higher-depth-2026-12-02.json)

### E77 — Bounded8bit PSD ZIP prediction and row/channel fidelity

2026-12-02: ZIP prediction now restores bounded 8-bit RGB/Gray/indexed/CMYK/Lab channel scan lines using modulo-256 horizontal accumulation,reset at every row and plane. Exact checksum-valid zlib storage/profile/length limits remain.1391decoder and1391sanitizer results,96000deterministic mutations,535native results/528contexts,30new direct prediction comparisons(60ZIP total),12new bad-prediction cases(26bad sources total).48new current EPUBCheck passes,1008prior complete normalized payloads unchanged,528complete reopenpairs. 24independent psd-tools1.27.0 RGB comparisons match authored source planes byte-for-byte;three Thorium prediction full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass.16/32bit/layer/extra-alpha/PSB and broader real/reader/platform verification remain open;local only,no VoiceOver.

[Source record](../doc/epub-psd-prediction-2026-12-02.json)

### E76 — Bounded PSD ZIP composite import and EPUB source conversion

2026-12-02: Bounded 8-bit RGB/Gray/indexed/CMYK/Lab PSD ZIP without prediction now uses one complete checksum-valid zlib stream with exact declared planar length. Preserve source profiles, palette transparency and existing colour policy; reject truncated/trailing/concatenated/dictionary/raw-deflate/gzip/overlong streams. Native composite preview/import uses the same bounded expansion and propagates decoding failures rather than reporting damaged files successful. 1191 decoder and 1191 sanitizer results,90000 deterministic mutations,511 native results/504 contexts,30 direct native raw-vs-ZIP comparisons and14 bad-source checks.48 new current EPUBCheck passes,960 prior complete normalized payloads unchanged,504 complete reopen pairs. Three Thorium RGB full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass. ZIP prediction,layers/high depths/extra channels and broader real/reader/platform coverage remain open;local only,no VoiceOver.

[Source record](../doc/epub-psd-zip-2026-12-02.json)

### E75 — Standard ICC Lab pass-through placeholders

2026-12-02: ICC v4 Lab DToB1 now accepts exact16-byte bACS/eACS placeholders as channel pass-through,irrespective of opaque signature,pairing or order;no colour-appearance model inferred. Keep reserved/channel/alignment/storage/overlap/count checks and bounds through neighboring stages.992decoder and992sanitizer results,84000deterministic mutations,487native results/480contexts,96direct profiles,144raw input cases x3channels,12invalid selected-profile cases.48new current EPUBCheck passes,912prior complete normalized payloads unchanged,480complete reopenpairs. Three exact Thorium full/crop/group proofs retain selectable text. Mac139/139,portable27/27 pass. Wider numeric/CMM-reader/real/PCS/PSD/reader/platform gaps remain;local only,no VoiceOver.

[Source record](../doc/epub-lab-acs-2026-12-02.json)

### E74 — Repeated floating Lab curve breakpoints and empty-segment ownership

2026-12-01: Bounded floating Lab curves now accept non-decreasing repeated breakpoints. Empty formula/sample segments retain storage,signature,count,finite-parameter checks but own no input or interpolation endpoint. Preserve the last non-empty boundary owner across empty runs;fix isolated sampled-right-endpoint bounds.943decoder and943sanitizer results,78000deterministic mutations,463native results/456contexts,84direct repeated-curve cases,112raw boundary inputs across3channels with no invalid/divide-by-zero/overflow flags and restored floating environment.9invalid-profile preflight cases retain source/cache/dirty safety.48new current EPUBCheck passes,864prior normalized complete payloads unchanged,456complete reopenpairs. Three exact Thorium full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass. Existing CMM numeric file-reader restrictions and broader profile/PCS/reader/platform gaps remain;local only,no VoiceOver.

[Source record](../doc/epub-lab-repeats-2026-12-01.json)

### E73 — Bounded floating Lab segmented-curve sets

2026-12-01: Bounded floating Lab DToB1 curve sets now support formula types0–2 (power/log/exp) and interior float samples,including the implicit left endpoint. Validate whole declared finite formula domains,storage,reserved fields,strict breakpoints,first/last formulas,shared versus overlapping curve data and conservative reachable envelopes;never invent clipping or fall back from a broken selected transform. 906decoder and906sanitizer results,72000deterministic mutations,439native results/432contexts,64direct curve profile cases,72raw boundary inputs plus6discontinuity inputs and12invalid-curve preflight cases.48new current EPUBCheck passes,816prior complete normalized payloads unchanged,432complete reopen pairs. Three Thorium full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass;local only,no VoiceOver. Wider numeric/real-profile/PCS/reader/platform corpus remains pending.

[Source record](../doc/epub-lab-curves-2026-12-01.json)

### E72 — Bounded floating-point Lab ICC matrix/CLUT support

2026-12-01: Bounded ICC v4 relative-intent DToB1 mpet matrix/float-CLUT pipelines now convert embedded Lab PSD samples to sRGB. Physical Lab units and negative intermediate values retained; CLUT input clipping only, no element-output clipping or selected-transform substitution. DToB1 precedes AToB1/A2B0; DToB0 is not a relative fallback. Strict storage/channel/finite/arithmetic bounds and located rejection remain. 883 decoder and sanitizer results,66000 deterministic source/policy mutations,415 native results/408 contexts,48 direct float combinations plus 2 other-intent controls and 8 float rejection cases. 48 new current EPUBCheck passes,768 prior validated complete normalized payloads unchanged,408 complete reopen pairs. Three exact Thorium full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass. Curves/other float elements,broader profiles/PCS/readers/platforms remain open;local only,no VoiceOver.

[Source record](../doc/epub-lab-float-2026-12-01.json)

### E71 — Bounded embeddable Lab ICC source conversion

2026-11-30: Flattened8bit Lab PSD now retains matching v2/v4 embedded Lab ICC and converts its actual AToB1 (or ICC-defined AToB0 fallback) to sRGB, with strict class/PCS/white-point/three-channel pipeline/storage checks and located notice. Abstract/device-link/named/floating-DToB/mismatched/broken profiles remain explicit errors, never ignored or replaced. 858decoder/ASan+UBSan results,60000deterministic mutations,391native results/384contexts,80direct variant/version/raw-RLE/class cases and18invalid-profile cases.48new current EPUBCheck passes;720prior validated complete normalized payloads unchanged;384complete reopenpairs/768packages checked. Three exact Thorium tagged full/crop/group proofs preserve selectable text. Mac139/139 includes two proven-disjoint complete EPUB partitions with unchanged180second limits;portable27/27. Broader Lab/PSD/measured/readers/platforms remain open; local only/no VoiceOver.

[Source record](../doc/epub-lab-icc-2026-11-30.json)

### E70 — Bounded untagged Lab-mode PSD conversion

2026-11-30: Flattened untagged three-channel8bit Lab-mode PSD raw/RLE now converts standard D50 Lab source samples to sRGB in an isolated existing LittleCMS context, with located preflight notice. Original Lab bytes remain separate from RGB; embedded Lab profiles are explicitly rejected, not ignored. 833decoder/ASan+UBSan results,56000deterministic mutations,367native results/360contexts; six source-replacement/chroma-extreme checks plus neutral analytic and physical-Lab-double/RGB16 references within1code/channel (colour reference uses same CMM, not independent measured proof). All48new EPUBs pass current EPUBCheck;672prior validated normalized complete payloads unchanged;360complete reopenpairs/720packages checked. Three Thorium full/crop/group proofs preserve selectable text. Mac138/138,portable27/27. Tagged/layered/high-depth/ZIP/broader PSD/colour/readers/platforms remain open; local only/no VoiceOver.

[Source record](../doc/epub-lab-mode-2026-11-30.json)

### E69 — Standard parametric Gray curve verification and guards

2026-11-30: Standard parametric Gray kTRC functions0–4 now have explicit bounded storage/domain guards and verified pixel fidelity. Valid curve conversion already existed in LittleCMS; this is verification/hardening, not a new colour engine. Exact signed16.16 parameters/reserved fields/counts, positive gamma/a and defined power domains; retain ICC-mandated output clipping. 820decoder/ASan+UBSan results,52000deterministic mutations,343native results/336contexts,80direct type/variant/raw-RLE/class combinations. All48new EPUBs pass current EPUBCheck;624prior validated normalized complete payloads unchanged;336complete reopenpairs/672packages checked. Three Thorium full/crop/group proofs preserve selectable text. Mac138/138,portable27/27. Broader measured/profile/PSD/readers/platforms remain open; local only/no VoiceOver.

[Source record](../doc/epub-gray-parametric-2026-11-30.json)

### E68 — Bounded non-identity Lab output curves

2026-11-30: Lab PCS Gray colour-space A2B1 lut16 output tables now retain bounded non-identity curves. Exact64bit range checks cover the whole conservative CLUT L interval, interpolated endpoints and interior extrema; reject reachable final L*>100 without clipping/sorting/normalizing authored curves. 699decoder/ASan+UBSan results,44000deterministic mutations,319native results/312contexts. All48new EPUBs pass current EPUBCheck;576prior validated normalized complete payloads unchanged;312complete reopenpairs/624packages checked. Three Thorium squared-lightness full/crop/group proofs preserve text selection. Neutral analytic references and a direct Lab-double/RGB16 tint precision reference pass; tint reference uses same CMM, not independent colour science. Mac138/138,portable27/27. Broader measured/profile/PSD/readers/platforms remain open; local only/no VoiceOver.

[Source record](../doc/epub-lab-output-curves-2026-11-30.json)

### E67 — Bounded Gray lut16 Lab PCS conversion

2026-11-30: Gray colour-space A2B1 lut16 profiles can now use bounded legacy-encoded Lab PCS, with identity output tables and L*0–100 rather than silent clipping. Existing XYZ/tone-curve/CMM paths and global bounds unchanged. 410decoder/ASan+UBSan results,36000 deterministic mutations,295native results/288contexts. All48new EPUBs pass current EPUBCheck;528prior validated normalized complete payloads unchanged;288complete reopenpairs/576packages checked. Three actual Thorium full/crop/group proofs retain selectable text. Mac138/138,portable27/27. Synthetic neutral v2/v4 forward-only profiles, not measured device/press/ICC-conformance proof or three-channel Lab-mode PSD support. Broader Lab output curves/colour corpus/LUT/PSD/readers/platforms remain open. Local only/no VoiceOver.

[Source record](../doc/epub-gray-lab-2026-11-30.json)

### E66 — Bounded explicit Gray colour-space lut16 conversion

2026-11-30: Gray colour-space profiles without usable kTRC can use an explicit bounded A2B1 lut16 Gray-to-XYZ transform; no alternate intent, guessed curve or floating D2B override. Existing tone-curve paths/bounds unchanged. 337decoder/ASan+UBSan results,28000 deterministic storage/policy mutations,271native results/264contexts. All48new EPUBs pass current EPUBCheck;480previous validated normalized complete payloads unchanged;264complete reopenpairs/528packages checked. Three actual Thorium full/crop/group proofs retain selectable continuation text. Mac138/138,portable27/27. Authored forward-only v2/v4 fixtures are not measured device/ICC conformance/press proofs. Broader LUT/PCS/profile/PSD/readers/platforms remain open; local only/no VoiceOver.

[Source record](../doc/epub-gray-lut-2026-11-30.json)

### E65 — Bounded larger CMYK press profiles

2026-11-30: CMYK-only ICC ceiling raised to2MiB, enabling the already-bundled1052612-byte ISOcoated_v2_300_bas.icc. RGB/indexed/Gray retain1MiB;4MiB total resources and other bounds unchanged. 264decoder/ASan+UBSan results,247native results/240contexts,480clean EPUBs/240complete normalized reopenpairs; prior432payloads unchanged. Real ISO profile and marked padding-only exact2MiB derivative match sRGB output; above-cap guards reject without stale-preview mutation. Mac138/138,portable27/27; three actual Thorium full/crop/group proofs retain selectable text. Original profiles/credits unchanged. Local only/no VoiceOver; broader profiles/PSD/readers/platforms and P7-R04 remain open.

[Source record](../doc/epub-press-icc-2026-11-30.json)

### E64 — Bounded tagged CMYK PSD conversion

2026-11-30: Bounded tagged four-channel8bit CMYK PSD raw/RLE source conversion to sRGB, with explicit profile/no-default requirement, normalized ink storage and isolated relative-intent/noBPC CMM context. 251decoder/20000mutation checks,223native results/216contexts,432clean EPUBs/216complete reopenpairs; prior384payloads unchanged. Exact legacy native ink oracle and separate original-sample RGB16 reference within1code/channel (same CMM, not independent colour proof). Mac138/138,portable27/27,ASan+UBSan251pass. Three exact Thorium full/crop/group proofs retain captions/flow/selectable text. Existing GenericCMYK/Graeme Gill public-domain credit unchanged. Untagged/oversized profiles and broader CMYK/PSD/readers/platforms remain open. Local only; no VoiceOver/settings changes.

[Source record](../doc/epub-cmyk-psd-2026-11-30.json)

### E63 — Bounded embedded Gray ICC PSD conversion

2026-11-30: Bounded embedded Gray ICC v2/v4 tone-curve PSD raw/RLE conversion to sRGB, relative intent/noBPC in an isolated LittleCMS context using the existing app dependency. Strict directory/CMM/profile/white-point guards; located conversion notice instead of an untagged assumption. 238decoder/16000mutation checks,198native results/192contexts,384clean EPUBs/192complete reopenpairs; prior336payloads unchanged. Mac138/138,portable27/27,ASan+UBSan238pass. Three exact Thorium proofs show full/cropped/grouped conversion, captions, flow and selectable text. Other profile/print/PSD/readers/platform variants remain open. Local only; no VoiceOver/settings changes.

[Source record](../doc/epub-gray-icc-2026-11-30.json)

### E62 — Bounded indexed PSD palette and transparency conversion

2026-11-30: Bounded flattened one-channel 8-bit indexed PSD raw/RLE converts planar RGB palettes to sRGB PNG with defined-count/transparent-index guards, RGB ICC and exact palette alpha. 165decoder results/12000mutations,173native results/168contexts,336clean EPUBs/168complete reopenpairs; previous144RGB/gray payloads unchanged. Mac138/138,portable27/27,ASan+UBSan165pass. Three exact Thorium proofs show full/cropped/grouped output, transparent bands, captions and selectable continuation/group text. Native editor preview is not a palette-alpha oracle. Broader PSD/readers/platforms remain open; local only, no VoiceOver/settings changes. Initial full run:137pass/one180-second combined-EPUB timeout without assertion failure. Unchanged-source retry under the original limit passed in 133.6s; all138unique Mac checks passed after retry, not a clean first pass.

[Source record](../doc/epub-indexed-psd-2026-11-30.json)

### E61 — Bounded untagged grayscale PSD source conversion

2026-11-30: Bounded flattened one-channel 8-bit untagged grayscale PSD raw/RLE exports as neutral RGB PNG under an explicit source-located sRGB assumption; Gray ICC/dot-gain is not guessed. Actual-source classification survives stale RGB/gray preview replacement. 56decoder checks/8000mutations,76native results/72contexts,144clean EPUBs/72complete reopenpairs; previous96RGB payloads unchanged. Mac138/138,portable27/27,ASan+UBSan56pass. Three exact Thorium samples show full/cropped/grouped images, captions, flow and selectable continuation/group text. Broader profiles/layers/compression/readers/platforms remain open; local only, no VoiceOver/settings changes.

[Source record](../doc/epub-grayscale-psd-2026-11-30.json)

### E60 — Bounded full-source flattened RGB PSD conversion

2026-11-30: Flattened 8-bit RGB PSD raw/RLE source planes and RGB ICC-to-sRGB PNG conversion, independent of editor cache/optional codecs. 43decoder checks incl4000mutations,51native checks/48contexts/10guard assertions,96EPUBCheck-clean packages and48complete normalized reopenpairs. FullMac138/138,portable27/27. Three exact Thorium samples show full/cropped/grouped output, captions and exact continuation/group-word selections, including next-page After. Layered/extra-channel/high-depth/ZIP/other-mode/PSB and broader reader/profile/platform requirements stay open. Local only; no VoiceOver/settings changes.

[Source record](../doc/epub-psd-sources-2026-11-30.json)

### E59 — Named drop-cap character styles, sizing and persistence

2026-11-30: Named drop-cap appearance with host-base sizing and normal-value resets;15native guards,24production contexts,96native packages plus2writer packages:98EPUBCheck-clean,48normalized complete reopenpairs. Focused56,writer96,neutral211,portable26 and fullMac136/136 pass. Five exact Thorium samples verify stated colours/underlines, heading/cell/group placement, ordinary text selection and appearance opt-out. First-initial AX/copy/speech and wider scripts/readers/platforms remain open. Local only.

[Source record](../doc/epub-dropcap-styles-2026-11-30.json)

### E58 — Native cached pattern image masks and preview-offset correction

2026-11-29: Four alpha/luminance/inverted modes with bounds,source-copy safety and located cache/profile warnings. Native preview offset compensation fixes16x12→12x9 fractional drift; full-resolution image-scale mapping retained.96RGB/RGBA contexts,108focused checks,384EPUBCheck-clean packages,192normalized complete reopenpairs;288RGBpayloadsets unchanged. FullMac135/135565.40s on product-identical source beforeRGBA-only expansion,portable26/26. Five scoped Thorium samples resolve masks/flow and selectable words,including combined source alpha.35/36narrow slices;phase19/44,Books7/10,six parents/RFL23partial. Localonly.

[Source record](../doc/epub-pattern-masks-2026-11-29.json)

### E57 — Explicit bounded hatch artwork conversion with native/SLA/reader checks

2026-11-29: Single/cross/triple hatch fills,optional background,rotation/opacity/gradient masks through explicit per-shape conversion; text stays semantic.32768-line work budget and9invalid-hatch cases.70focused native/inspector checks,104EPUBCheck-clean packages,18production contexts/36exact complete reopenpairs; fullMac134/134523.54s,portable26/26. Three exact Thorium samples show resolved artwork, selectable surrounding/group text and decorative AX omission.34/35narrow slices; six parents andRFL23partial,phase19/44,Books7/10. Localonly.

[Source record](../doc/epub-hatch-artwork-2026-11-29.json)

### E55 — Own-line images in intact headings and text-only TOC labels

2026-11-29: 36native heading contexts plus72writer proofs yield216EPUBCheck-clean packages,72exact SLA reopenpairs; final combined fullMac133/133684.01s,portable26/26. Five exact final Thorium samples verify leading/multiple/grouped/RTL/opt-out/SVG flow, real text selections and single intact TOC navigation. Heading-hosted tables/groups and all other parent requirements remain open.

[Source record](../doc/epub-heading-images-2026-11-29.json)

### E56 — Authored list marker font bases and child direction isolation

2026-11-29: 96native list contexts ×initial/reopen ×appearance on/off plus20writer and2diagnosticcontrols:406EPUBCheck-clean packages,192exact complete reopened payloadpairs; all216heading payloadsets unchanged. Neutral211,writer95,focusednative134,final fullMac133/133684.01s,portable26/26. Actual Thorium/control pairs verify24/8pt marker bases and LTR group isolation insideRTL items; opt-out and real text selections pass.33/34narrow slices,phase19/44,Books7/10; six parents and RFL23partial. Localonly; noVoiceOver/settings/GitHub changes.

[Source record](../doc/epub-list-typography-2026-11-29.json)

### E54 — Authored paragraph font bases; no unsafe initial-selection wrapper

2026-11-29: Correct relative leading/initial scale using native paragraph sizes rather than reader heading bases.24body/heading/cell/group contexts and32grouped-note contexts, appearanceoff/on andSLA reopen. Native58/neutral163/writer69,225EPUBCheckclean,112exact XHTML reopenpairs;fullMac132/132648.54s,portable26/26. Three exact native Thorium samples reviewed. Rejected span wrappers; RFL23and six parents stay partial.31/32slices,phase19/44,Books7/10. NoVoiceOver/settings/GitHub changes.

[Source record](../doc/epub-paragraph-font-bases-2026-11-29.json)

### E53 — Fresh non-spoken Thorium acceptance with one retained initial-selection gap

2026-11-29: 11exact previously validated synthetic proof hashes match. Native Thorium reviews sharpening,spline/linear curves,half/full Colorize,orientation6/8 camera resources,inline heading/body/group initials and LTR/RTL nested table-cell lists. Real text selections and table/header/list AX structures recorded;no speech or all-reader claim. Complete narrowRFL22/24/25/26/27;RFL23partial because visible Opening highlight and AX selected Openin disagree,with no clipboard/specialist-script/AT certification.30of31slices;phase19/44,Books7/10,six parent gatespartial. No source/settings/VoiceOver/GitHub changes.

[Source record](../doc/epub-reflowable-reader-followup-2026-11-29.json)

### E52 — Bounded process-CMYK multi-tone conversion and native ink-curve repairs

2026-11-29: Independent goldens reproduce10native failures, corrected by two source lines. Expanded84kernel/225effect rows plus2lifecycle pass311/311, mixed/clipped inks included. FullMac131/131513.70s on product-identical source, then expanded4/4focused84.71s;portable26/26.206retainedEPUBs0findings,66exactreopenedpairs,134priorassetpayloadsunchanged. Three exact Thorium samples resolve with actual prose/group/continuation selection. Strict ink/curve/shade bounds and located RGBapproximation-not-printproof warning propagate acrossgroups. NarrowRFL31complete only;phase19/44,six parentspartial. Localonly.

[Source record](../doc/epub-image-multitone-2026-11-29.json)

### E51 — Semantic list-hosted image/table/group flow

2026-11-29: 72native/SLA contexts yield288EPUBs plus4writer; all292pass EPUBCheck and144reopened chapter/CSS comparisons. Native74/74,neutral163/163,writer68/68,final E51 fullMac130/130480.87s,portable26/26. Three final native Thorium samples show ordered/RTL flow and real text selection. Initial forbidden CSS and marker alignment corrected; regenerated final proofs. Narrow RFL30 complete; six parent gates partial. No GitHub/VoiceOver/settings changes.

[Source record](../doc/epub-list-anchored-blocks-2026-11-29.json)

### E50 — Grouped-note preset omission fix and fresh native reader acceptance

2026-11-29: 32named-preset contexts/128styled EPUBCheck packages, focused9/9 and final fullMac129/129416.86s pass. Grouped/ordinary note bodies now share omission-aware preset discovery. Fresh official3.5.1 ARM64 checksum matches and native launch restores local reader QA. Five exact proofs: footnote/endnote each three keyboard backlink same-call/focus returns and selectable prose/body; image/table/group drop-cap blocks show one initial/shared shading and selectable continuation/cell/group text. First-letter AX summary omission and all speech/copy/native-platform/wider-reader gaps retained. RFL28/29 complete for narrow scope only; all six parent gates partial,phase19/44. No security/deep/VoiceOver/settings/publication changes.

[Source record](../doc/epub-grouped-note-styles-reader-2026-11-29.json)

### E49 — Live footnotes/endnotes across anchored-group scopes and native reopen repairs

2026-11-29: 32native contexts through initial/reopened x appearance on/off produce128clean EPUBCheck packages with exact reciprocal note/backlink targets, live body/source/cache integrity, omission and duplicate-call guards. Fixes native zero-number restoration and story-endnote host-page crash; one note frame retained. Full Mac129/129(445.68s),portable26/26 pass on retained core source snapshot. Reader/native-platform acceptance stays open; grouped-note preset discovery/omission receives separate additional regression review. Local only, VoiceOver off; no phase tick.

[Source record](../doc/epub-grouped-notes-2026-11-29.json)

### E48 — Drop-cap body paragraphs with promoted blocks; six-gate closure continues

2026-11-29: Opening cap remains once before promoted images/tables/groups; continuation and promoted nodes clear it, source word/object order and shared margins/shading retained. Opening-letter check remains; custom-position images retain existing inline semantics.31native,65neutral,67writer,24contexts/72production proofs and72EPUBCheck packages pass; portable-on-Mac26/26 and fullMac128/128(435.20s). Exact first-step seven-file snapshot retained before next closure implementation. Thorium ordinary launch fails Cocoa256/launchd163 before book opens; Craft clean-room offers no target inspection, diagnosis stays unknown (unk_4b26ea20d19b634d), no bypass/settings/VoiceOver. RFL28partial; no gate/phase tick,19/44 unchanged. R01heading/list/group-note/effect and otherR-gate work continues locally.

[Source record](../doc/epub-dropcap-blocks-2026-11-29.json)

### E47 — Semantic nested table-cell lists and native counter refresh; reader review pending

2026-11-29: Cell-local list model/writer retains semantic ul/ol/li, exact labels, rich runs, direction and paragraph appearance without rasterization. Native table layout now refreshes local counters with existing engine; fixes ? placeholders and reflows label widths independently per cell.29native checks, four LTR/RTL xappearance writer proofs (56invalid-model checks),12production direct/group x3anchor xRTL contexts initial/SLA/appearance on-off pass.63EPUBCheck packages;10source/63proof hashes,178semantic lists and24reopened-table groups audited. Final fullMac127/127(430.83s), portable-on-Mac26/26(1.46s), checklist10/10 and generated consistency pass. Final test-only mark-state review rebuild/native29/29 and full writer67/67 pass; post-review integrity/scoped baseline diff/whitespace clean. Updated legacy rejection passes before full result. Native Windows/Linux runtime not inferred. No VoiceOver/reader/browser/settings/remote actions; RFL27partial,phase19/44/Books7/10 unchanged.

[Source record](../doc/epub-table-lists-2026-11-29.json)

### E46 — Camera JPEG orientation in frame-crop export; fresh reader review pending

2026-11-28: Native import already applies EXIF orientation;14pre-fix linked/embedded failures demonstrate crop-coordinate mismatch. JPEG-only opt-in auto-transform corrects it before effects/crop while retaining original-byte opt-out and other codec/cover policies.32native checks (30rows+2lifecycle) include all8orientations linked/embedded and big-endian controls, absent/invalid tags, independent mapping/native pixels, four render variants and source/cache safety.48production page/anchor/group xorientation xembedded contexts pass initial/SLA reopen with144packages;120native proofs retained. Final fullMac126/126(442.22s), new production CTest20.88s, portable-on-Mac26/26(1.18s),264EPUBCheck packages and checklist10/10 pass. Audit verifies5source/264package hashes,216PNG/48originalJPEG assets,48stable production groups and44stable native groups; generated consistency/scoped baseline diff/whitespace clean. No VoiceOver/reader/browser/settings/remote actions; RFL26partial pending fresh visual review, phase19/44 andBooks7/10 unchanged.

[Source record](../doc/epub-jpeg-orientation-2026-11-28.json)

### E45 — RGB process Colorize and native integer-parser fidelity; reader review pending

2026-11-28: Existing opt-in image conversion now supports exact named RGB process Colorize swatches/shades0–100, with UTF16/name/delimiter/size/model/process/range validation and explicit errors; CMYK/Lab/spot/registration/None/missing cases remain unsupported. Palette/native object/effect/cache/source state retained. Qt probe confirmed010native8 versus decimal10; scoped exporter integer reads now match ScTextStream/QTextStream with full-token validation for Colorize, brightness/contrast and curve count/mode.105native cases and48initial/SLA production contexts pass;134EPUBCheck packages,3source/134proof hashes,16stable asset groups and103unchanged canonical assets audited. Portable-on-Mac26/26; final fullMac125/125(431.12s), checklist10/10, generated consistency and post-regression integrity pass; scoped baseline diff/whitespace reviewed. Earlier interrupted/pre-fix tests excluded as final. No new UI/VoiceOver/settings or remote actions. RFL25partial;phase19/44 andBooks7/10 unchanged.

[Source record](../doc/epub-image-colorize-2026-11-28.json)

### E44 — Bounded native RGB tone curves with pixel and SLA checks; visual review pending

2026-11-28: Existing opt-in image conversion now accepts native linear/spline RGB curves with2–32finite normalized points, increasing x spacing>=0.000001, strict token/flag/range/size checks and export-local normalization. Original y reversals/endpoint holding/source settings retained.68native checks pass including independent inversion/constant/chain goldens and malformed negatives.24page/anchor/group x effect/mask contexts initial/SLA reopen preserve prose/native snapshots/no-overwrite.70exact EPUBs are EPUBCheck-clean;3source/70package hashes and8stable pixel-asset groups pass audit. Portable-on-Mac26/26; final fullMac125/125(415.25s), checklist10/10, generated consistency and post-regression integrity pass; scoped baseline diff/whitespace reviewed. Native Windows/Linux runtime not claimed. No new reader, VoiceOver or settings actions. Visual/reader/native-platform acceptance remains open, no phase-completion claim; local only.

[Source record](../doc/epub-image-curves-2026-11-28.json)

### E43 — Drop caps with following inline images; visual acceptance pending

2026-11-28: Native preflight and shared writer/model/group validation now permit inline images after opening letters/numbers in drop-cap body/heading text. Original Unicode/runs/CSS remain intact; no split/duplicate/rasterized initial. Leading/whitespace/punctuation/format-only prefix and promoted/custom/table/group objects stay explicit rejections. Native31/31, focused5/5, eight initial/opt-out/SLA-reopened layouts and25EPUBCheck packages pass, with8source/25proof hashes and36inline image references audited. Portable-on-Mac26/26. Final fullMac125/125(399.52s), checklist10/10, generated consistency and post-regression integrity audit pass; scoped baseline diff/whitespace reviewed. Native Windows/Linux runtime not claimed. Optional browser CSS check is denied by file-protocol policy; no bypass or visual/reader/VoiceOver claim. RFL23partial, phase19/44 andBooks7/10 unchanged; local only.

[Source record](../doc/epub-inline-dropcaps-2026-11-28.json)

### E42 — Bounded native sharpening and non-spoken safety checks; visual reader acceptance pending

2026-11-28: Export-local crop conversion now supports validated native sharpening with explicit radius/sigma,1million-pixel and64million cumulative kernel-sample bounds; opt-out retains original source. Focused42 native checks and12 page/anchor/group x mask/effect contexts before/after SLA reopening pass, preserving pixels/alpha/native state/text/no-overwrite.37 exact EPUBs pass EPUBCheck, portable-on-Mac26/26. Final fullMac125/125(396.30s), checklist10/10, generated consistency and5source/37proof hash audit pass; scoped diff/whitespace reviewed. No native Windows/Linux runtime acceptance. Thorium imports the grouped mask/sharpen proof but reader initialization times out; earlier imported control also times out, and ordinary restart meets control-service timeout. No visual/selection/reader-engine conclusion claimed. VoiceOver remains Off; no reader preferences changed. RFL22 remains partial; no new ticks or phase completion, all local.

[Source record](../doc/epub-image-sharpening-2026-11-28.json)

### E41 — Text-language preservation, native aliases and equivalent table semantics; reader acceptance partial

2026-11-28: Local semantic run-language export now retains authored direct/named languages in body/table/live notes independently of CSS. Exact native te_IN alias canonicalizes to te; native en_US/en_GB and explicit te-IN preserved, unknown input not truncated. Equivalent roles added to native tables without changing header graphs, text/direction/fonts. User role-only diagnostic passes two LTR cell/header attempts, but actual native3 reaches heading/Name only. Primary-te diagnostic explicitly passes Telugu body/header/note and Arabic speech; not a final native4/table/backlink approval. Original standalone Arabic controls still fail; final native4 reader speech/navigation not verified because user stopped VoiceOver. Native Off/user confirms silent, Books default size restored/reset disabled; no further spoken checks without asking. Native roundtrip/Plain-CSS/no-overwrite/region-negative tests pass; final Mac125/125(389.41s), rebuilt portable-on-Mac26/26(0.32s), native case3/3, checklist9/9 and final9source/13proof hashes pass. No native Windows/Linux run. Thirteen retained inputs EPUBCheck-clean. ABK08 remains partial, no ticks/phase completion; local only.

[Source record](../doc/epub-text-language-table-semantics-2026-11-28.json)

### E40 — Books accessibility matrix with reproducible header and speech failures

2026-11-28: Five fresh current-writer proofs plus one unchanged official DAISY control tested in Books9.0(6655). User confirms table text selection (One visible selected), heading, three Telugu image descriptions in English context/decorative skip, named Telugu visual/speech/note return, and RTL table cell/header navigation. LTR tiered table fails as one text block in paginated/enlarged views and twice after reopening; independent unchanged DAISY reading-610 simple table also fails cell/header navigation. Standalone ar-labelled Arabic proof visibly renders words but AX exposes only numbers; user confirms Arabic words are not spoken. RTL table Arabic cell is spoken but Telugu header pronunciation fails; explicitly not a reversal of script-book results. Source keeps correct header graphs/Arabic Unicode+language/direction; mixed table lacks text-local language tags. No speculative exporter fix or reader/root-cause claim. VoiceOver final native Off, user confirms active during DAISY test then fully off; other aids/prefs unchanged. Build no work, focusedMac6/6(9.33s), all Phase7Mac60/60(220.98s), six exact EPUBCheck-clean inputs, source10/proof6 hashes and checklist9/9 pass. ABK08 stays partial, Books7/10, phase19/44,21slices. Local docs only; no GitHub/app changes.

[Source record](../doc/epub-books-accessibility-2026-11-28.json)

### E39 — User-verified Books keyboard backlinks and focus restoration

2026-11-28: Exact unchanged plain Source Serif 4 proof: user confirms three VoiceOver keyboard-only note1/actual-backlink cycles restore the same call on page2 with focus. Current rich (3), [7], (4): each repeated once; user confirms all six actual returns restore page1/correct-call focus without crash. CUA observes corresponding source pages but does not independently capture audio/cursor; acceptance is explicitly user-reported. Normal Tab/ShiftTab with approved Keyboard Navigation On exposes no usable CUA focus. A prior single generic plain-popup accessibility activation reproduces Books SIGABRT even without external note-body links; stop that route and preserve it separately, not an EPUB backlink failure or a fixed crash. Both OS switches restored Off and confirmed; user confirms VoiceOver silent/caption gone. Caption preference was already checked and left unchanged; Books preferences unchanged. Fresh unchanged build, focused Mac6/6 (8.31s), both exact proofs EPUBCheck-clean and checklist9/9 pass; all ten application/test source and both proof hashes match. ABK-05 ticked for these named manual keyboard samples; ABK-08 partial only for note navigation, wider assistive/selection/Indic-RTL/default-render/native-platform checks open. Books7/10, phase19/44,21slices. No application changes or GitHub updates.

[Source record](../doc/epub-books-navigation-2026-11-28.json)

### E38 — Independent Books blank-view control, bounded workaround and local reader help

2026-11-27: User confirms visible blank short book. Unchanged pinned W3C nav-access reproduces a blank body despite AX text; five upstream resource hashes match. Four valid center/landmark/DOCTYPE/global-spread controls fail, so no speculative EPUB rewrite is shipped. Four text-size increases reveal the unchanged short table in a full-width single-page view; this is a reader workaround, not reliable default rendering. All three current references open expected footnote/endnote bodies and Escape restores page 1 without an observed crash; all three XML return graphs match. Actual backlinks/keyboard-only focus remain unverified through native automation; manual prompts had no result and were parked before resuming. Added collapsed plain-text Reader troubleshooting in export receipt, with keyboard toggle, correct heading scroll, wrapping, always-visible actions and no URL/preferences effects. Full Mac 125/125 (392.02 s), final focused 6/6 (6.32 s), real-font writer 5/5, portable 26/26 on Mac (1.54 s), ten exact EPUBCheck-clean inputs and checklist 9/9 pass. Extra final GUI scroll-position assertion was rerun after the full suite's earlier GUI slot; product UI was unchanged during full run. Four final expanded Light/Dark normal/doubled-font images inspected. Approved temporary Books settings restored; Original/default/Bold off/Customise off confirmed. ABK-09/10 tick only bounded diagnosis/workaround and Escape samples; Books 6/10, phase 19/44,21 slices. Reader/default/backlink/assistive/native-platform gates remain open. Local only.

[Source record](../doc/epub-books-workarounds-2026-11-27.json)

### E37 — Bounded Apple Books compatibility and open first-render/popup findings

2026-11-27: Books 9.0 (6655): current five-page LTR and native grouped RTL tables, three-level contents/chapter page keys, and actual PNG cover/body navigation after redraw pass for exact samples. Initial blank cover-body view and repeated blank short table despite AX text remain open. Rich note popup renders, but a following accessibility interaction coincides with confirmed Books SIGABRT; keyboard/current-proof backlinks remain unverified. UUID-only, publisher-font-only and valid nonlinear-nav controls do not remedy blankness; diagnostic second linear content is not a shipped fix. Fresh unchanged all-target build, focused Mac 8/8 (23.73s; 65 writer/64 neutral cases) and eleven EPUBCheck-clean valid inputs (six production/five diagnostic) pass; failed nonlinear control E is excluded transparently. All eight E36 source hashes match. Four of eight scoped ABK samples ticked separately from THR and phase gates. No app source or reader preferences changed; temporary window zoom restored. Wider settings/user visual/Books screen reader/selection/full matrix remains open. Phase 19/44, twenty-one slices; local only.

[Source record](../doc/epub-books-compatibility-2026-11-27.json)

### E36 — Whole-side table-border pagination and corrected compatibility captions

2026-11-27: RFL-21 replaces the fragile whole-side absolute SVG branch with the shared text-sized grid/point-gradient renderer, keeping native precedence, widths/dashes, text, spans, headers and source state. Ordinary CSS borders remain unchanged; actual SVG illustrations keep their manifest flags. Complex whole-side borders now have the explicit CSS Grid/display:contents capability boundary and located warning, with semantic text plus a visible notice in unsupported readers. Reader QA rejected an absolute-div alternative that ended rowspan borders early, and found/fixed captionless fallback notice placement and English language/direction. Twelve short/long row/rowspan/colspan LTR/RTL writer proofs, 36 direct/grouped/anchor/SLA native contexts, 24 independent CSS-strip/native-paint kernel probes and existing all-preset/advanced cases pass. Final all-target build, full Mac 125/125 (483.99s; 321 EPUB workspace, 65 writer, 64 neutral cases), portable 26/26 on Mac and 180 EPUBCheck-clean packages pass. Three exact final-source four-page Thorium books verify LTR rowspan, RTL colspan and grouped RTL anchor continuation; real Telugu selection, exposed table/header/cell nodes and both corrected forced-unsupported-CSS controls pass. No preferences changed. Earlier 125/125 pre-caption run was not accepted as final; complete rerun followed corrections. All R parents partial; phase 19/44, twenty-one bounded slices. Native platforms, broader readers/viewports/screen-reader acceptance and print-exact joins/phase remain open. Local only.

[Source record](../doc/epub-whole-side-pagination-2026-11-27.json)

### E35 — Interleaved merged-cell borders on shared text-sized grid tracks

2026-11-27: RFL-20 adds native unit-seam ownership and bounded logical segments when a full semantic-cell-side cover cannot exist. Explicit HTML/ARIA table/header/cell structure remains, with text-sized CSS Grid tracks and layered point-gradient decoration rather than print geometry, scripts or rasterized text. Actual reader testing found and replaced displaced/first-page-only absolute SVG prototypes. Twenty-eight real native direct/grouped LTR/RTL anchor/header contexts, source/SLA/no-overwrite/opt-out checks, strict writer/model negatives and eight native row/column variants pass. Full Mac 124/124 (448.81s), 321 EPUB workspace, 64 writer/64 neutral cases and rebuilt local portable 26/26 pass. All 34 packages are EPUBCheck-clean, including a repaired test-only fallback negative control. Thorium verifies RTL/compound seams, all five pages of a tall merged cell, grouped horizontal continuation, two header tiers and actual Telugu text selection. Unsupported CSS shows an explicit compatibility notice with semantic text retained. Final all-target rebuild and 5/5 focused checks (53.00s) pass after a header comment-only correction; checklist tests pass 7/7. No parent/phase completion: phase remains 19/44, twenty bounded slices, wider reader/native-platform/accessibility and whole-side SVG fragmentation work stays open. Local only.

[Source record](../doc/epub-interleaved-table-borders-2026-11-27.json)

### E34 — Compound/native-preset vector table borders and aligned merged-side coverage

2026-11-27: Export-only value snapshots preserve native seam precedence, widest-first compound layers and preset 1–37 support while keeping HTML tables/headers/text semantic. Ordinary CSS remains unchanged; complex edges use decorative cell-relative vectors with point dashes, half-width text clearance and single shared-seam ownership. Interleaved nonuniform spans without whole-side coverage reject actionably, not via guessed print-height percentages. All 63 native border rows, eight merged-side rows, 24 normalized native pixel probes, strict writer/model negatives, 84 advanced direct/grouped LTR/RTL/anchor contexts and two actual-export no-output rejections pass. Final full Mac 123/123 (379.95s), 321 EPUB workspace cases, 64 neutral cases, 63 writer cases and rebuilt portable 26/26 pass. All 143 retained packages EPUBCheck-clean. Six Thorium imports verify headers/spans, actual Telugu text selection, unequal row-height segment alignment, compound/dash/preset output and RTL/group continuation; no reader settings changed. Fixed an unchanged warning-contract regression and corrected the Qt SVG Tiny oracle viewport fixture, with full rerun afterward. RFL-18/RFL-19 ticked only for stated scope. P7-R03 and other R parents remain partial; phase 19/44, nineteen slices. Local only.

[Source record](../doc/epub-vector-table-borders-2026-11-27.json)

### E33 — Paragraph-flow metrics, cross-scope references, relative leading and image effects/masks

2026-11-27: Five bounded slices RFL-13–RFL-17 verified locally. Ordinary-body spacing is shared once across promoted blocks; bounded native paragraph references cross direct/nested groups; fixed/grid leading becomes opt-in relative CSS in body/cells/notes; six bounded native effect types and linear/radial alpha/luminance image masks render on export-local sRGB copies. Twelve mixed, six reference, six leading and six image-effect/mask document contexts verify initial/SLA-reopened content, no-overwrite and strengthened nonempty native snapshots. Final all-target build, full Mac 123/123 (404.49s), 255 EPUB workspace cases, 64 neutral reading-order cases and rebuilt portable 26/26 pass. All 52 retained EPUBs pass EPUBCheck without findings. Five Thorium imports verify actual group text selection, links in both directions, relative grid leading, gradient alpha and ordered effects. An earlier empty uppercase-tag SLA snapshot was found and corrected; E32's prior exact mixed-object subtree claim was not established by that fixture, and this strengthened matrix now supplies that verification. Phase remains 19/44, seventeen slices, all six R parents partial. Advanced table/format/container/typography/effect, Books and native-platform acceptance remain open. No GitHub write.

[Source record](../doc/epub-flow-references-leading-effects-2026-11-27.json)

### E32 — Mixed anchored prose and rotated/closed-path image crops

2026-11-27: Export-only body paragraph splitting keeps Unicode prose, styles, reference/bookmark/note data, shared containers, semantic tables and image indices. Crop opt-in adds frame rotation/closed clips through an immutable native sampler. Twenty placement cases plus a separate note/image regression (63 neutral tests), fifteen native crop cases and nine production/SLA contexts preserve source subtrees and no-overwrite safety. Final all-target build; full Mac 120/120 (342.82s), portable 26/26. Twenty-four exact packages EPUBCheck-clean; two reader samples match final non-OPF resources. Thorium actual Unicode prose selection/order/continuation and oblique image visual pass. RFL-11/RFL-12 ticked only for bounded scopes; all six R parents remain partial. Remaining-by-gate ledger retains advanced effects, cross-scope, table border, format, typography and wider acceptance work. Phase 19/44, twelve slices, local only. Subsequent E33 audit: the former mixed fixture's uppercase tags captured no native objects, so its exact subtree assertion was not established. Corrected nonempty actual-SLA captures now pass all twelve mixed contexts, with separate within-session baselines after reopening; other prior native/content/reader evidence is unchanged.

[Source record](../doc/epub-mixed-anchors-crops-2026-11-27.json)

### E31 — Explicit non-text artwork conversion with selectable prose and tables

2026-11-27: Opt-in Attributes controls and strict undoable SLA/Python settings drive a source-immutable, bounded sRGB paint snapshot renderer for supported closed paths, rotation, solid/linear/radial paints, gradient masks and single/compound/dashed borders. Text/tables/whole groups are never flattened. Twenty-two native positive/negative paint cases, Inspector/API safety, six native document contexts, semantic table/prose retention, source snapshots, SLA reopen and no-overwrite tests pass. Group lookup, 300-DPI grid rounding and ordinary-image duplicate diagnostics fixed. Final full Mac 119/119 (326.14s summed test time, not wall-clock total); local portable 26/26. Twenty exact proofs EPUBCheck-clean. Thorium actual mouse selection of native story and table text, meaningful/decorative AX roles and alpha-mask visual sample pass. Books ambiguity and advanced effects/platform/reader acceptance remain open. RFL-10 ticked, parent R02 partial; Phase 19/44, ten slices, local only.

[Source record](../doc/epub-artwork-conversion-2026-11-27.json)

### E30 — Semantic text containers and bounded TIFF/static WebP conversion

2026-11-27: Solid rounded/rectangular frame fills, per-side insets, opacity and single-line borders export as bounded semantic containers, including promoted paragraph shading. Text/tables stay selectable and source/SLA state is preserved; seventeen native cases and four production contexts pass. TIFF/static WebP linked/embedded, crop, alpha/grayscale/P3 and animation/directory/layer rejection tests pass; shared RGB normalization corrects invalid grayscale ICC output. Exact container and format packages pass EPUBCheck. Thorium group box/table/order and actual text selection pass; tiny TIFF/WebP resources resolve visibly. Books captured blank persists with built-in font/minimal content; Original restored, cause/user visual cross-check open. Final current build/test details and exact remaining gates are retained in the evidence file. RFL-09 ticked for bounded container scope; all six R gates remain partial. No GitHub write.

[Source record](../doc/epub-containers-formats-2026-11-27.json)

### E29 — Native real-font GUI workflow, compatible-span coverage and source navigation

2026-11-27: Actual native/GUI TTF, OpenType-CFF, mixed, Telugu and Arabic workflows pass with body/table/live-note bindings, explicit permission, full OFL notices, correct resources/CSS, bounded missing-character/fallback warnings and wrong-face rejection. Compatible cross-run variation inspection keeps limits and source text; U+2028 false missing-glyph warning fixed. Bounded source samples and actual guarded Go to Source tested. Native styled text/geometry/font bytes/modified state and SLA reopened exports preserved. Full Mac 117/117 in 382.60s; local portable 26/26 in 1.45s; ten exact GUI/reopened packages EPUBCheck-clean. Mixed native proof reviewed in Books/Thorium; native te/ar body/cell/note/backlink samples in Thorium. Books backlink attempt not counted. F02/F03 complete for supported static-face contract, not arbitrary font/shaping/native-platform or phase certification. Phase 19/44, eight slices; local only.

[Source record](../doc/epub-font-workflow-2026-11-27.json)

### E28 — Ordinary drop caps with reader-discovered sizing/table fixes

2026-11-27: Appearance opt-in preserves effective drop-cap lines/gap on body/headings/cells/native notes without slicing or duplicating Unicode. Safe CSS initial-letter plus float fallback, RTL sides and scoped full-width fixed-column cap tables. Twenty native cases, four production contexts, native notes, SLA/source/no-overwrite and no-output failures pass. All-target build; final full Mac 116/116 in 341.30s; final focused 4/4 in 10.18s; portable 26/26 in 1.04s. Five exact EPUBCheck-clean proofs; corrected standalone reviewed in Books and Thorium; foot/endnote own-call returns pass. RFL-08 ticked, parent R06 stays partial for advanced combinations/broader CSS. F02/F03 still separate. Phase 17/44, eight slices, local only.

[Source record](../doc/epub-drop-caps-2026-11-27.json)

### E27 — Semantic paragraph shading with corrected list markers

2026-11-25: Existing appearance opt-in preserves effective solid shading on body/headings/lists, cells and native notes. Native RGB/CMYK shades, inherited styles, blanks and linked/grouped/anchored-group contexts retain semantic text and source state. List wrappers exclude nested children; Thorium exposed and verified the fix for marker-only extra lines. Twenty native cases plus production/SLA/negative/no-overwrite tests pass. All-target build; full Mac 115/115 in 326.87s; focused 7/7 in 39.40s; local portable 26/26 in 1.08s. Five exact proofs pass EPUBCheck 5.4.0; corrected standalone/group/note proofs visibly/AX reviewed in Thorium 3.5.1, including note return. RFL-07 ticked; R06 stays partial for drop caps/broader CSS and promoted outer shading containers remain open. Phase 17/44, seven slices; no settings/user-document/version/GitHub change.

[Source record](../doc/epub-paragraph-shading-2026-11-25.json)

### E26 — Native-resolved semantic table borders

2026-11-25: Appearance opt-in retains single solid/dashed/dotted edges and absent/zero/None borders, resolving native table perimeter, explicit-clear, inherited/direct, width/tie and area/header precedence before CSS collapse. Uniform merged sides and RTL edge ownership keep headers/spans/text semantic. Twenty-nine native cases, twelve direct/grouped LTR/RTL/mode fixtures, three no-output failures and three invisible-edge packages pass with source/SLA preservation. All-target build; final full Mac 114/114 in 310.21s; rebuilt local portable 26/26 in 1.33s. Fifteen exact EPUBs pass EPUBCheck 5.4.0; LTR, RTL/grouped and zero proofs visibly/AX reviewed in Thorium 3.5.1 without settings changes. RFL-06 ticked; compound/segmented border, print geometry and broader table/platform/reader acceptance stay open in R03. Phase remains 17/44; six slices; no GitHub write.

[Source record](../doc/epub-table-borders-2026-11-25.json)

### E25 — Semantic table fills, padding and vertical alignment

2026-11-25: Existing appearance opt-in now preserves solid table/cell fills and effective shades, per-side padding and top/middle/bottom alignment without flattening text or losing header/span/RTL semantics. Direct/grouped tables in all three anchor modes, inherited cell styles, opt-out, two SLA round trips, exact source-subtree preservation and malformed appearance checks pass. All-target build; final full Mac 113/113 in 298.57s, focused 3/3 in 32.16s and rebuilt local portable 26/26 in 1.42s. Six exact EPUBs pass EPUBCheck 5.4.0 without findings; exact group-2 proof visually/AX reviewed in Thorium 3.5.1 without changing settings. No speech/per-pixel colour certification. RFL-05 ticked; P7-R03 stays partial for borders/print effects and broader acceptance. Phase stays 17/44; fixed layout not started; no GitHub write.

[Source record](../doc/epub-table-appearance-2026-11-25.json)

### E24 — Grouped anchored text, images, rectangles and tables with local order

2026-11-25: Bounded anchored groups in isolated body paragraphs export a linear content sequence, preserving styled/linked text, meaningful/decorative images and captions/language, SVG rectangles and semantic table headers/RTL; no screenshot fallback or silently dropped included members. Nested groups and all three anchor modes tested. Inspector group-order Save/Cancel/Natural reset, undo/redo, Scripter atomic validation and existing SLA attributes provide local member ranks without changing global story order or grouping. Sixteen native hierarchy/content cases and production round trips pass. All-target build, full Mac 112/112 in 292.88s and rebuilt local portable 26/26 in 0.70s pass. Two exact EPUBs pass EPUBCheck; header proof visibly reviewed in Thorium 3.5.1. Direct reader drag selection was interrupted, not counted as a selection/speech pass. RFL-04 complete for stated matrix; parent R01, broader phase/platform cases and fixed layout remain open. No GitHub update.

[Source record](../doc/epub-anchored-groups-2026-11-25.json)

### E23 — Floating image/rectangle/table anchor semantics and granular slice ticks

2026-11-25: Custom/floating images and rectangles enter the logical text flow at their anchor; supported tables remain semantic tables in an isolated body paragraph. New source-located floating-anchor-reflow warnings identify print coordinates, overlap and wrap not reproduced. Existing native options/story text preserved. Updated production Scripter fixtures verify image resources, vector rectangle fill/border, table headers/RTL and exact reading order before/after SLA reopen, including nonzero offsets/wrap. Focused 8/8 (43.30s) plus strengthened offset/wrap pass 4/4 (9.63s); all three exact proofs pass EPUBCheck. All-target Mac rebuild, final full regression 111/111 (282.40s), local portable 26/26 (0.51s), checklist tests 7/7, scoped diff and generated-document consistency pass. Adds separate dated clickable RFL slice checks without changing 44 phase gates; parent R01 remains partial for grouped anchors/real-document/reader coverage. No application-source change followed full regression; no GitHub change.

[Source record](../doc/epub-floating-anchors-2026-11-25.json)

### E22 — Transformed frame-crop pixels, sRGB policy and native reader samples

2026-11-25: Explicit crops now preserve image flips, image rotation, nonuniform scaling, fractional offsets, image clips and transparent overhang using the existing page-image sampler. Actual path validation accepts IDML-style custom rectangles without accepting arbitrary frames. Ten pixel cases pass, including Display-P3 to sRGB and native full-resolution drawing comparison; unsupported masks/effects/frame rotation, malformed paths and output limits remain actionable. Focused Mac tests 6/6 in 36.48s; all ten production-writer proofs pass EPUBCheck 5.4.0 without findings. Rotation, fractional crop and image-clip proofs visibly reviewed in Thorium 3.5.1 with no reader/system preference change. Broader effects, frame rotations, format/platform/real-document matrix remain open; no phase completion or GitHub change.

[Source record](../doc/epub-image-crops-2026-11-25.json)

### E21 — Embedded raster sources and bounded BMP/static-GIF conversion

2026-11-25: Linked and embedded PNG/JPEG/BMP/single-frame GIF cases pass decoded-pixel checks without changing native path/cache/scale. Embedded sources survive deletion of test-owned originals, SLA reopen, anchored placement and production EPUB export. Animated GIF, unreadable input and oversized compressed source are rejected explicitly. App/plugin builds pass; focused Mac tests 4/4 in 32.61s. Exact raster proof passes EPUBCheck 5.4.0 without findings. Broader TIFF/PSD/vector/multipage conversion, transformations and native platform/reader coverage remain open; no whole-phase completion or GitHub change.

[Source record](../doc/epub-raster-conversion-2026-11-25.json)

### E20 — Explicit image-description language and successful Telugu speech

2026-11-25: Adds author-selected image alt language in Inspector, bulk review and Scripter; persists in SLA and follows ordinary/inline/above-line images through extraction. Validated image-local lang/xml:lang leave English stories/captions and decorative roles unchanged. Production proof 07f6693d passes EPUBCheck 5.4.0 with zero findings; user confirms all three descriptions speak Telugu correctly. VoiceOver baseline off restored off in native Settings. All-target build and final full Mac regression 111/111 (494.67s), focused tests 5/5 (39.12s), fresh local portable 26/26 (8.24s) pass. Existing macOS deployment-target warnings remain. No automatic language guessing/translation, installed app/font, version/dependency or GitHub update; fixed-layout and broader phase gates remain open.

[Source record](../doc/epub-alt-language-2026-11-25.json)

### E19 — Indic/RTL and actual VoiceOver follow-up

2026-11-22: Pinned unchanged official Noto Sans Telugu 2.005/Noto Naskh Arabic 2.021 static fonts and complete OFL notices; new opt-in production-writer proof checks font/hash/GSUB/GPOS/scalar/control/direction/note/licence preservation. Both exact imported packages pass EPUBCheck 5.4.0 with zero messages. User approves named Telugu/Arabic visual samples and actual VoiceOver speech/note return, plus OTF heading/call/popup/backlink, table/header context, English image descriptions and decorative skip. Mixed en-labelled Telugu alt pronunciation fails; tracked explicitly, not waived. VoiceOver restored off (native action plus user confirmation), caption preference unchanged. Build and focused 2/2 pass; final Mac Phase7/setup 45/45 in 168.00s. No production feature, installed font/app, version/dependency or GitHub change; broader platform/linguistic/accessibility gates remain open.

[Source record](../doc/epub-indic-screenreader-2026-11-22.json)

### E18 — Expanded Thorium reader matrix and granular subchecks

2026-11-22: Thorium 3.5.1: TTF/mixed face-table-note samples, 150% Sans/Night with Original/100%/Neutral restored and customisation off, nested contents targets, keyboard chapter movement/history, two rich footnotes/endnote with focused backlink return, nested lists, PNG cover/description, cropped inline/caption/above-line images, red SVG rectangles and a merged two-tier-header table reviewed. Ten exact proofs pass EPUBCheck 5.4.0 with zero findings; three focused exporter tests plus setup pass 4/4 (16.42s). Reader subchecks are separate from 44 phase gates: 10/12 complete including earlier OTF evidence, specialist/assistive-technology and fixed-layout checks remain open. No macOS/Books settings, user documents, installed Apscribe/fonts, dependencies/version or GitHub publication changed.

[Source record](../doc/epub-thorium-matrix-2026-11-22.json)

### E17 — Thorium keyboard-only footnote round trips verified

2026-11-22: With explicit approval, official stable Thorium 3.5.1 arm64 was downloaded to a temporary folder; completed SHA-256 matches the release digest, signature verifies as EDRLab and normal macOS assessment accepts its notarized Developer ID. Only the exact unchanged OTF synthetic proof was imported. Tab/Return used Skip to content, then Tab focused call 1 without a content click. Return opened the expected note; Tab/Return followed its backlink, restoring the same source page and call focus. Three consecutive round trips pass; two Escape dismissals restore call focus, and reopening after Escape works. Native focused elements/link targets and screenshots observed. This scoped keyboard subcheck passes in a second implementation; Books-specific keyboard acceptance and the full multi-reader/content/settings/fixed-layout matrix remain open. No preferences, Apscribe code, installed app, fonts, dependencies/version or GitHub changes. No new automated-regression/EPUBCheck pass claimed. Temporary reader/local data remain. Broad checkpoints partial, 15/44 verified.

[Source record](../doc/epub-thorium-keyboard-acceptance-2026-11-22.json)

### E16 — User-confirmed backlink and keyboard-setting verification

2026-11-22: User confirms that the requested repeated call-1/popup-backlink clicks return to the same page every time in the tested OTF proof. That pointer/backlink subcheck is accepted as user-reported sample evidence, not keyboard or all-reader acceptance. Fresh keyboard-only attempts using Tab/Option-Tab, active-window/toolbar focus shortcuts and window activation did not visibly reach the note. Command-F search focus and Escape closure worked, but do not prove note keyboard access. With separate approval, macOS Keyboard navigation was inspected off, temporarily enabled/confirmed on, and tested; a usable note focus path still was not observed. Setting restored to off and confirmed in the native tree. No Full Keyboard Access/VoiceOver or reading preferences changed. No source/new import/build/test/EPUBCheck/GitHub changes; earlier passes are not new runs. Keyboard and broader reader gates remain partial, 15/44 verified.

[Source record](../doc/epub-reader-acceptance-2026-11-22.json)

### E15 — OTF popup follow-up and remaining interaction blocker

2026-11-22: Rechecked the exact OTF proof hash and observed its note popup after pointer focus plus Option-Tab/Return/Space; expected styled text and return-arrow link are visible. Popup children remain absent from accessibility, and a later batched sequence advances the page instead. The source accessibility tree can omit the visible reference and retain text from a different page; direct reference coordinates return AXError.noValue. A session reacquisition showed Home, with no crash/cause inferred. Only the synthetic OTF book reopened and left at pages 2–3 for a precise manual call/backlink/repeat check. This is not a keyboard-only, repeatable or direct-backlink pass and does not establish a production defect. No preferences, new imports, source code, dependencies, installed app, version or GitHub changes. Verification/docs only; prior 44/26 test results were not rerun. No completion tick; Phase 7 remains 15/44 verified.

[Source record](../doc/epub-reader-acceptance-2026-11-22.json)

### E14 — Apple embedded-font metadata and bounded note verification

2026-11-22: Corrected the missing Apple Books specified-fonts declaration and vocabulary prefix only for validated embedded-font packages; appearance-on/no-font and default absence are tested. Exact TTF/CFF/mixed proof hashes pass EPUBCheck 5.4.0 with zero messages. Books 9.0 (6655) shows changed Original-font rendering; the TTF Font setting explicitly reads Original. Approved Avenir Next override visibly changes the book, restoring Original restores serif appearance; Dark/Light tested and Light restored. One footnote popup visibly shows expected styled content and return link; Escape returns to the reference spread. Direct backlink activation and repeatable keyboard navigation remain unverified; popup children inaccessible and a local-browser check was policy-blocked without workaround. Build/focused 3/3 in 2.92 seconds, Phase 7/setup 44/44 in 134.84 seconds, local Mac portable 26/26 in 3.11 seconds pass. Final stronger note-target/type assertions pass writer 1/1 in 3.03 seconds, with no later production change. Existing deployment-target warnings remain. No second reader, native Windows/Linux, specialist shaping or screen-reader certification; F02/F03/V03/V04 stay partial, 15/44 verified. Three new approved test books remain; no user documents, installed fonts/app, dependencies/version or GitHub changed.

[Source record](../doc/epub-reader-acceptance-2026-11-22.json)

### E13 — Unique reader proofs and limited Apple Books smoke review

2026-11-21: Fresh UUIDs/run-labelled titles prevent regenerated synthetic proofs from sharing earlier publication identities. Local rebuild and focused real-font test pass 1/1 in 0.89 seconds; exact TTF/CFF/mixed packages pass EPUBCheck 5.4.0 with zero findings. Books 9.0 (6655) imports/opens all three with readable four-style first-page samples; TTF/mixed page turns show table continuation and the licence chapter. Embedded-face identity is not established: Appearance controls could not be inspected. TTF footnote click did not give a verifiable note/backlink view; not a navigation pass. No settings matrix, second engine, specialist shaping or native cross-platform acceptance. Three approved synthetic library entries remain and may sync; no existing books/source documents edited or preferences deliberately changed. F02/F03/V03/V04 stay partial and 15/44 checkpoints verified. No wider regression rerun, version change or GitHub update.

[Source record](../doc/epub-reader-acceptance-2026-11-21.json)

### E01 — Recorded pre-font baseline regression

2026-11-03: 103/103 CTest checks passed in 272.71 seconds; 25/25 portable checks passed locally on Mac. This historical baseline is not native Windows/Linux certification.

[Source record](../doc/phase7-epub.md)

### E02 — Responsive export and verification partitions

2026-11-03: Light/Dark synthetic palettes, normal/doubled fonts, 760 × 480, 16 styles, keyboard scrolling and source nonmutation. Core/EPUB workspace checks passed in 63.29/25.51 seconds. Accessibility-enabled subset: 7/7 cases, not screen-reader acceptance.

[Source record](../doc/phase7-epub.md)

### E03 — Source and persistent automated coverage

2026-11-03: Feature scopes are backed by the document adapter, package writer, portable model tests and installed-application/Scripter fixtures. See the listed CTest names and chronological implementation journal for limitations.

[Source record](../scribus/tests/CMakeLists.txt)

### E04 — Historical package validation only

2026-11-02: Earlier synthetic and real-document proofs passed EPUBCheck 5.4.0. These do not close the final-package, reader or accessibility gates. Temporary proofs/logs may have been removed during the requested cleanup; regenerate final evidence before phase closure.

[Source record](../doc/phase7-epub.md)

### E05 — Font inspection and package-writing foundation

2026-11-04: Backend-only opt-in FontAsset/readFont support: bounded static SFNT inspection, conservative permission flags, explicit caller licence confirmation, FreeType outline-face validation and unchanged full-font resources with CSS/manifest bindings. Focused writer/model checks passed 3/3; full Mac regression passed 104/104 in 280.29 seconds; portable checks passed 26/26 locally on Mac. Selection/fallback UI, Python font options, actual font coverage and reader/EPUBCheck proofs remain open. Structural fixtures are not real-book or specialist shaping proofs.

[Source record](../doc/phase7-epub.md)

### E06 — Export-only font controls and shared preflight

2026-11-20: Fonts section: included CSS faces, explicit matching file snapshots and per-add permission, reader-fallback indications, rejection without losing existing choices, and no font/permission persistence. Shared asset validation now reports font-assets preflight errors. Initial full Mac regression: 104/106 passed in 730.73 seconds; both failures were the same stale six-section workflow assertion after adding the seventh Fonts section. Corrected to verify all seven, then 10/10 corrective/focused checks passed in 55.77 seconds, including both previously failing checks, the 11-case panel suite and the enabled Light/Dark/large-font dialog. Portable checks: 26/26 locally on Mac. No production logic changed after that full run. Python font options and real-font/reader/EPUBCheck proofs remain open; structural fixtures do not certify shaping or glyph coverage.

[Source record](../doc/phase7-epub.md)

### E07 — Scripter font options and complete local regression

2026-11-20: Both exporters and mixed preflight accept explicit per-call fonts with strict schema, consent and shared file/payload validation; no-font positional compatibility and source/SLA nonmutation are tested through the installed plugin. Final full Mac CTest run: 108/108 passed in 489.54 seconds. Portable: 26/26 locally on Mac in 4.03 seconds. An earlier 107-check run passed 106 but core workspace timed out at 90 seconds; isolated retry also timed out. Deterministic core-a/core-b partitions preserve all 42 core functions and all 24 EPUB functions, with unchanged 90-second limits; focused and final full runs pass. Authored structural fonts are not real-font, glyph-coverage, EPUBCheck, reader, native Windows/Linux or screen-reader acceptance. No GitHub updates or version change.

[Source record](../doc/phase7-epub.md)

### E08 — Real static-font packages and external validation

2026-11-20: Pinned Source Serif 4: eight unchanged TTF/OpenType-CFF files with four static faces. Opt-in native writer acceptance retains three packages with body/table/note bindings, exact original font bytes, correct CSS/manifest, full copyright/OFL chapter and no-overwrite guards. All three packages passed EPUBCheck 5.4.0 with zero findings. Phase-7-labelled run plus setup: 44/44 passed in 182.34 seconds; local portable 26/26 in 2.51 seconds; strengthened real-font rerun passed. Independent readers, real-font GUI/document-adapter, glyph fallback, Indic/RTL and native cross-platform acceptance remain open. No production export change, font installation or GitHub update.

[Source record](../doc/epub-real-font-acceptance-2026-11-20.json)

### E09 — Bounded font character-map and fallback diagnostics

2026-11-20: Shared FreeType Unicode character-map warnings identify selected-face missing codepoints, absent embedded faces and incomplete inspection; exposed in in-app/Python mixed preflight and both successful Python exports, without blocking export or changing source/default no-font behavior. Body/table/note scalars are deduplicated; supplementary characters, selected formatting/selector ranges, unavailable maps, text transformations and finite work bounds are tested. Focused 6/6 passed in 19.94 seconds; portable 26/26 locally on Mac in 3.06 seconds. All three regenerated real-font packages passed EPUBCheck 5.4.0 without findings. Final single whole-app Mac run: 109/109 passed in 502.34 seconds; all workspace groups remain within unchanged 90-second limits. Final build has no work remaining and scoped review passes. Per-face summaries are not complete shaping/variation/default-ignorable models or source-paragraph navigation. Reader, native platform and specialist Indic/RTL acceptance remain open; F03 stays partial.

[Source record](../doc/phase7-epub.md)

### E10 — Unicode default-ignorable and visible-format correction

2026-11-20: Uses the application's existing ICU derived property, replacing partial selector/category guesses. All 4,174 local default-ignorable members across the full codepoint search space avoid independent missing-glyph counts; representative visible format characters and real combining marks retain glyph checks. Advisory font-sequence-review warns that actual sequence effects still need reader review. Actual native writer, both installed Python exporters and source text preserve controls/font bytes; the dialog explicitly shows advisory findings while Export stays enabled. Focused 7/7 passed in 15.20 seconds, Phase 7 plus setup 44/44 in 139.33 seconds, portable 26/26 locally on Mac in 1.50 seconds; additional inspector/core-workspace/shaping/anchored-object run 6/6 including setup in 80.30 seconds. Setup overlaps between suites; not a new whole-app 109-check run. Final build, scoped review and checklist consistency pass. Three fresh real-font packages pass EPUBCheck 5.4.0 with zero findings. No package/library upgrade, font installation, native reader/platform acceptance, GitHub update or new completion tick.

[Source record](../doc/phase7-epub.md)

### E11 — Bounded run-local variation mapping and context review

2026-11-21: Selected snapshots use FreeType format-14 queries for adjacent VS1–VS256 pairs in one text run. Declared default/non-default BMP/supplementary mappings avoid false ordinary-base gaps for that pair without certifying an ordinary base elsewhere. Advisory font-variation-mapping does not diagnose invalid/unsupported text; font-variation-context does not guess across style/font/run/cell/note boundaries. Existing general sequence review remains. A 4096-pair/face cache and eight-example bounds are tested with authored empty-glyph fixtures, including ordinary-base independence and control boundaries. Installed Python preflight and both exports preserve text and remain non-blocking. Focused 7/7 in 14.23 seconds, Phase 7/setup 44/44 in 128.31 seconds and local Mac portable 26/26 in 1.73 seconds pass. Additional inspector/core-workspace/shaping/anchored-object checks pass 6/6 including setup in 76.02 seconds; limits unchanged. Setup overlaps between suites; not a new whole-app 109-check run. Final build, scoped review and checklist consistency pass. Three regenerated real-font packages pass EPUBCheck 5.4.0 without findings. Reader, actual sequence validity/rendering, cross-run and platform acceptance remain open; no extra completion tick or GitHub update.

[Source record](../doc/phase7-epub.md)

### E12 — Inline cached font findings and fully wrapping details

2026-11-21: Fonts section shows cached preflight font warnings/asset errors with grouped counts and keyboard-expandable, read-only plain-text details. No extra font scan/reread; stale/unavailable/off/no-snapshot states are explicit and no-findings is not reader approval. Long names wrap at character boundaries in a size-to-document view; tests assert full document height, rendered line widths, bottom-action reachability, keyboard Select All and exact text. Synthetic Light/Dark normal/doubled-font screenshots and actual offscreen export workflow reviewed. Initial component failures and a later 43/44 run are recorded: the latter was an old generic text-widget test selector, corrected to the named preflight report without relaxing its outcomes. Final corrected Phase 7/setup 44/44 passes in 140.34 seconds; additional workspace/inspector/shaping/anchored-object/setup 6/6 passes in 119.21 seconds, and local Mac portable 26/26 in 1.64 seconds. Setup overlaps between suites; not a new whole-app 109-check run. Final build/review/checklist consistency pass. Reader, screen-reader, normal native GUI and Windows/Linux acceptance remain open. No completion tick, source mutation, version bump or GitHub update.

[Source record](../doc/phase7-epub.md)

## Change log

- 2026-12-13: E126 implements source-anchor targeting in the fixed-layout writer: linked object IDs move from outer SVGs onto their existing anchors, while unlinked IDs, continuation-span IDs, paint and text grouping remain intact. Generated internal links to a coalesced linked continuation resolve to its shared source anchor; validation and native annotation scope are unchanged. Sixteen new model cases fail before the fix and pass afterward, with same/cross-page text,image,rectangle,clip,coalescing and unlinked-target checks. The 493-result writer suite,5/5 writer/UI CTests,106 native QtTest results and20/20 broader fixed-layout CTests pass; these CTest sets overlap.104 EPUBs pass EPUBCheck5.4.0 with zero findings,520 XML documents/1204 local references are checked,and52 SLA reopen pairs match excluding timestamps. A real native-text exact-return proof,exported after SLA reopening with explicitly test-authored model destinations,passes three Safari27.0.1 keyboard cycles with exact source5 focus and immediate Return reactivation. It is not a new native object-destination authoring feature: unmodified native annotations still target page tops. Books9.0 renders both unchanged proofs and follows links by pointer,but the tested Tab/Option-Tab/Control-Tab routes expose no usable link focus and Return has no effect. Books exact keyboard return and a visible SVG focus ring remain unverified. The last Books pointer action was interrupted and excluded. The full Mac build and final no-op audit pass after removing only this QA build's regenerable PCH files to recover about3GiB; deployment-floor and sandbox-blocked charpalette warnings are retained,not silently fixed. All work remains uncommitted and unpublished; no VoiceOver,TTS or reader/system setting changes. Prior statuses,IDs,evidence,history and personal ticks are preserved; X03-02/P7-X03 stay partial.
- 2026-12-13: E125 compares script-free reconstructed controls in Safari27.0.1 on macOS27.0.1, not byte-identical native EPUB output. Option-Tab reaches SVG links without setting changes. Three authored source5/return5 cycles restore exact anchor focus in the documented control. The current-writer-style wrapper-ID reconstruction instead returns focus to the document in two cycles; immediate Return does nothing until an extra Option-Tab reaches source5. Moving the same fragment ID onto the SVG anchor, without adding tabindex, restores exact source5 focus and immediate Return activation in three cycles with identical SVG paint geometry/styles. This isolates target placement as a candidate, not a production or Books fix. A visible SVG focus ring remains unverified. File-URL sibling loading failed with NSURLErrorDomain:-3001; loopback-only serving enabled the comparison without changing security settings. User clarifies the earlier Books barrier affects both menu bar and toolbar, item search cannot find EPUB links, and Full Keyboard Access was restored Off. Twelve synthetic XHTML documents and sixty local links pass structural checks; no app build, CTest or EPUBCheck rerun is claimed. Exporter source is unchanged. All prior statuses/IDs/evidence/history and personal-review storage remain intact; X03-02/P7-X03 stay partial. All work is local; no VoiceOver/TTS, reader/system settings, real documents, external target activation, GitHub, commits or releases.
- 2026-12-13: E124 records user-reported manual Books results, not a new automated run or shipped fix. For Native link link3-context1-master1-format1 the user says Tab and Control-Tab work and Space returns physical page2 to page1, while explicitly answering No to specific link focus and describing the outline only as surrounding Text. This supplies manual reverse-destination activation evidence beyond the prior automated no-effect attempts; it does not establish a specific link focus ring, exact source-link return, a measured three-pass activation rate or an exporter/reader root cause. For Apscribe Books Focus Controls cp75BM the user cannot reach source link5 or its return and clarifies that keyboard navigation did not get past the menu. The exact menu/toolbar is unspecified. TestB therefore stops before EPUB content; return/fragment/focus restoration was not executed, not observed to fail after activation. The reported repeated result is retained as repeated inability to reach the content, not three successful return cycles. Books/macOS versions, original/restored Full Keyboard Access state, immediate return focus and next Tab stop were not supplied. Do not copy the earlier automated setting-restoration or version data into this manual session. Prior negative automated observations remain historical and do not prove global Books incapability; manual evidence now supports a narrower keyboard activation path for the native sample. Both focus acceptance checks remain open, X03-02/P7-X03 stay partial and all stable IDs, statuses and personal-review storage remain unchanged. No app code, reader/system setting, document, GitHub, commit or release was changed by this recording step.
- 2026-12-09: E123 records an attempted focus fix, not a completed fix. A diagnostic-only self-contained scripted EPUB uses standard load/pageshow/hashchange focus calls and visible active-element/key-event telemetry. It does not intercept keys, access reader internals, use network/storage or change production output. Books9.0 runs the helper and reports focus=call1/dest1, but the tested Tab/Return routes still expose no usable link focus; its document key counter stays0. One Option-Tab/Return transition from destination to source did not repeat and is not a reliability pass. Pointer activation of link5 and its matching return restores physical pages but helper telemetry still reports the first links, not call5/dest5; this does not establish the cause or prove that Books globally drops fragments. The user then explicitly approved a temporary macOS Full Keyboard Access test, distinct from Keyboard Navigation and VoiceOver. Its switch was observed Off, enabled and verified On. A reopened unchanged native basic proof reaches page2 after Tab/Control-Tab/Space, but this is ambiguous with ordinary forward page navigation. An unchanged reverse-master control was imported: from page2 its link targets page1, yet Tab/Control-Tab/Space did not navigate or expose link focus. No supported keyboard route or exact-source return was verified. Full Keyboard Access was restored and verified Off; ordinary Keyboard Navigation was rechecked Off and Settings returned to General. The helper was rejected for production: adding scripted EPUB dependence without a verified keyboard/focus improvement would not fulfill the request. Apscribe source, staged binary and all four native EPUB archive hashes still match prior pins. The prototype passes EPUBCheck5.4.0 with zero findings and structural/safety checks for five XML documents,ten unique reciprocal fragments,manifest script declarations and no network/storage/key-trapping APIs. No app rebuild or CTest rerun is claimed. Books host behavior and automation/event delivery remain unresolved; a manual supported-keyboard trace is needed before diagnosing an exporter remedy. Both focus acceptance checks remain unticked; X03-02/P7-X03 stay partial with27/44 phase checkpoints,112/133 technical entries,14/22 fixed cases and2/5 fixed gates unchanged. Personal-review storage and stable IDs are preserved. No VoiceOver/TTS, external target activation, real user document, GitHub, commit, release or installed-main-app changes.
- 2026-12-09: E122 investigates the remaining Books keyboard-focus and exact-return checks without VoiceOver. The unchanged native basic proof still has no observable focused link or Return activation through Control-F6/Option-Tab, Return and reverse entry, including a fresh Keyboard Navigation On retry. Rich-link pointer activation reaches page2/TARGET, but Books Controls > Back remains disabled. A separate diagnostic-only fixed-layout EPUB compares plain XHTML, baseline SVG xlink, explicit tabindex=0, dual href and dual href plus tabindex links, with unique authored return fragments. With Keyboard Navigation both Off and On, the bounded Books traversal/Return routes expose no usable focus or blue focus outline; six Tab presses and reverse traversal do not establish activation. This narrows but does not diagnose reader/configuration/automation causality: there is no proven exporter-specific fix. Pointer activation of the diagnostic fifth SVG link and its authored return restores page1, but exact source fragment/focus is not observed. The identical control works by keyboard in Thorium3.5.1. Two fifth-link round trips reach page2#dest5 and return to page1#call5 with the orange target outline. Each return focuses the page container; next Tab reaches link1, not link5. Exact fragment navigation is therefore verified for this diagnostic only, not automatic exact source-link focus. Static inspection confirms the native basic proof has two page-top links and no authored backlink; reader history and authored returns are distinct. No production EPUB was patched and no app markup was changed from these inconclusive Books tests. Keyboard Navigation was restored Off after each of two temporary On intervals and Settings returned to General; no reader preferences changed. The diagnostic passes26 structural assertions; it and the unchanged native basic proof pass fresh EPUBCheck5.4.0 with zero findings. All four E121 native source hashes and E119 source/binary pins remain unchanged. X03-02/P7-X03 remain partial, with27/44 phase checkpoints,112/133 technical entries,14/22 fixed cases and2/5 fixed gates unchanged. Existing IDs and personal-review storage are preserved. No VoiceOver/TTS, external targets, real user documents, GitHub, commits, releases or installed-main-app changes.
- 2026-12-09: E121 completes the authorized bounded keyboard test without VoiceOver. macOS Keyboard Navigation was observed Off, temporarily enabled for Books 9.0, restored Off before Thorium, and rechecked Off at the end; Settings returned to General. Books still exposed no usable link focus or Return activation after reopening the basic proof, although Left/Right page turns worked. This is retained as unresolved reader/configuration/automation/exporter compatibility, not an exporter diagnosis or a pass. Official notarized Thorium 3.5.1 arm64 was run from a temporary folder after its published SHA256, disk image, code signature and normal Gatekeeper assessment passed. Three unchanged synthetic native EPUBs were imported. In Thorium, Skip to content and Tab produce focused native links with visible outlines; forward/reverse traversal and Return activation pass on basic and styled-master samples. Both basic paragraph links reach page2/TARGET; the styled master link reaches page2/TARGET; a rotated grouped master link on page2 returns to page1. Destination HTML content receives focus. Keyboard history restores the basic source page but leaves focus on the history button; Skip to content and Tab re-enter its first link. Automatic restoration to the original link is not certified. An early batched re-entry landed on reader navigation controls; single-step re-entry succeeded, so it is not counted as a clean all-attempts pass. Four source/copy archives remain SHA256-identical and pass fresh EPUBCheck 5.4.0 with zero findings. App source and staged binary still match E119 pins; no app code change, rebuild or CTest rerun is claimed. Self-page activation, external HTTP/mail activation, selected-text/hotspot contexts and wider reader/platform/accessibility gates remain open. X03-02/P7-X03 remain partial; counts stay 14/22 fixed cases, 2/5 fixed gates, 27/44 phase checkpoints and 112/133 technical entries. Stable IDs and personal-review storage are preserved. No VoiceOver/TTS, reader preference change, real user document, external target activation, GitHub, commit, release or installed-main-app change.
- 2026-12-09: E120 records a bounded Books9.0 reader check of the unchanged E119 fixed-layout link output. The ordinary native proof imports and renders;three clear activations of its two paragraph links reach physical page2 and display TARGET. These include an element-targeted first link,a direct coordinate click on its first paragraph and an element-targeted second link. Left/Right keyboard page turns work as an input-delivery control. Initial coordinate attempts in the toolbar/partially exposed view did not navigate,and one later coordinate attempt returned AXError.noValue;those attempts are retained,not counted as successes. Rich native accessibility states and inline screenshots confirm the successful destinations. A second rotated-group/self-page proof renders its text and separate CAPTION,but no self-link activation pass is inferred from a no-op page destination. Keyboard focus remains unverified:Tab then Return did not activate a link,Option-Tab produced no observed focus,and a Control-F6/Tab/Return reading-pane route also remained on page1. No reliable focus outline or focused link was reported. macOS Keyboard Navigation was observed Off and left Off;this does not establish whether the cause is reader,configuration,automation or exporter. The previous temporary Thorium path is absent. Optional approval requests for temporary Keyboard Navigation with restoration and replacement official temporary Thorium are pending;neither action was taken. Two source archives remain hash-identical and pass fresh EPUBCheck5.4.0 with zero findings. App source and staged binary match E119 pins;no code/build/46-target rerun is claimed. X03-02/P7-X03 stay partial,with14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints and112/133 technical entries unchanged. IDs,statuses and personal-review storage are preserved. No VoiceOver/TTS,external target activation,reader/keyboard preference change,real user document,GitHub,commit,release or installed-main-app change.
- 2026-12-08: E119 verifies bounded native text-frame links in fixed-layout EPUB. Extraction no longer rejects every annotation:standalone visible text can map native HTTP(S),simple mailto and existing physical-page top-left GoTo destinations into the existing FixedLink model. Only visible text runs receive links;native backgrounds,borders,whitespace and empty frame area do not become hotspots. A located preflight warning explains that scope and unperformed reader activation. Scripts,file/remote actions,extra action hooks,icons,PDF visibility/form flags,visible annotation/frame borders,empty/linked/anchored/cell content,fields,invalid URLs and unsupported coordinate/zoom targets remain errors. Internal Action parsing follows native Annota::SetValues x,page-height-y,0;only page top/default zoom is accepted,with0.001pt allowance for native six-significant-digit height serialization. Normal roots,rotated groups,styled runs and repeated master links through isolated per-page folio contexts pass.48 positive native171/compatibility170 rows,54 located rejection rows and lifecycle yield104 new QtTest results. Clearing only output link metadata reproduces exact unannotated SVG payloads;full native reopening retains exact linked payloads and authored URI/page targets. Source text,annotation data,layout identity,Undo and dirty state remain unchanged by extraction. All46 affected Mac CTests pass (442.81s;2939 QtTest results).96 EPUBs/48 exact native pairs pass EPUBCheck5.4.0 with zero findings;independent XML checks validate every linked text body and local page fragment. All480 older books/3626 resources remain timestamp-only exact. X03-02 moves pending→partial without a completion tick;P7-X03 stays partial.14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints and112/133 technical entries remain verified. Existing IDs and personal-review storage are unchanged. Native selected-text hyperlinks,image/box hotspots,arbitrary coordinates,linked/anchored/cell links,reader activation/focus,languages/alternatives and broader platform/accessibility gates remain open. No VoiceOver/TTS,Books/Thorium,external target activation,reader/system settings,real documents,GitHub,commits,releases or installed-main-app changes;all work is local.
- 2026-12-08: E118 verifies bounded zero-paint linked-story references in fixed-layout EPUB. A native frame can consume only a frame break,or have no text/paint at all,yet its call still belongs at its authored logical position. Extraction now carries transient frame-call/paint traces through native source-sorted object fragments,reviewed group members and logical table cells. Each page-local story expands once from that reference,including empty heads/tails,without hidden text,dummy SVGs,new paint stamps,rasterization or restacking. The original linked-table regression read OTHER before FLOW;the empty first-cell call now reads FLOW before OTHER.32 positive normal/master and native171/compatibility170 rows cover direct anchored heads,anchored text/caption groups,anchored tables,ordinary table cells,two anchored continuation calls,structural groups,empty tails and fully empty chains. Known source text/order,exact SVG payloads,Undo/Redo,dirty-state safety and complete native reopening pass. All45 affected Mac CTests pass (466.70s;2835 QtTest results,34 new including lifecycle).64 EPUBs preserve32 exact native pairs and pass EPUBCheck5.4.0 with zero findings;416 older packages/3178 resources remain timestamp-only exact. Existing cycle,depth,ownership,source-layout and emission-completeness guards remain;traces add unique-item and4Mi aggregate-event guards. Source overset is still blocked,not bypassed. Local structural/native evidence only:no Books,Thorium,keyboard,speech or other-platform certification. X03-01/P7-X03 stay partial;14/22 fixed cases,2/5 fixed gates,27/44 checkpoints and112/133 technical entries are unchanged. Cross-master templates,partial-import topology,wider semantics/accessibility,complex-script,performance and platform acceptance remain open. Stable IDs and personal-review storage are preserved. All changes local;no VoiceOver/TTS,reader/system settings,real documents,GitHub,commits,releases or installed-main-app changes.
- 2026-12-07: E117 verifies bounded normal-document cross-page anchor-host linked-story order. A lazy read-only source index resolves each anchor reference to the exact native ObjectBox in its laid-out host frame, recursively through owned groups/tables and nested anchors; neither source-story head, embedded OwnPage=-1 nor geometry guesses decide physical page ownership. Complete host-chain ranges and native object/reference identity must agree. Stale,missing,duplicate,overset,hidden,foreign,backwards-page or mixed-master contexts fail before metadata writes. Per-page connected units retain source-flow before/object/after order and exact native paint. Host chains can span three single or facing pages; both child-link directions,inline/above-line/page-relative anchors,grouped hosts,grouped image/text content,anchored tables,two anchored continuation frames and empty leading/trailing frames are qualified.40 positive rows include native171/compatibility170 reopening;24 fault rows,4 page-migration/undo/redo rows and the actual page-selector/editor test yield71 new QtTest results. Moving an anchor to another page invalidates incompatible saved units until explicit repair/reset;no silent publication-metadata rewrite. All44 affected Mac CTests pass (470.44s;2801 QtTest results).80 EPUBs preserve40 exact SLA pairs and pass EPUBCheck5.4.0 with zero findings. All336 older packages/2530 resources remain timestamp-only exact. Scoped source/binary pins,per-SVG paint comparisons,known source text/page oracles,dirty-state safety and readable offscreen UI capture are recorded. No new schema,stable IDs or personal-review storage. X03-01/P7-X03 remain partial:14/22 fixed cases,2/5 fixed gates,27/44 checkpoints and112/133 technical entries are unchanged. Cross-master template instances,zero-paint reference semantics,partial-import topology,wider table/reader accessibility,performance and platform acceptance are not certified. Local only;no VoiceOver/TTS,Books/Thorium,reader/system settings,real documents,GitHub,commits,releases or installed-main-app changes.
- 2026-12-07: E116 verifies bounded cross-anchor and table-cell linked-story fixed-layout order. Source-linked frames and their host/table owners form connected authoring units. Native paint is produced first; explicit frame/call events expand each page-local story once in source flow at its first emitted logical reference, preserving host before/object/after order, repeated-container chains and all original paint stamps. Ordinary structural-group order stays independent; source tables/text are not rasterized. Save/Cancel/Default uses the existing guarded Stories Across Groups editor and page JSON; incompatible or split connected orders fail before writes. A native persistence bug was reproduced: FrameObject master identity was lost before relinking. Full native loading now restores known saved inline-master identity, including nested groups, separately from clipboard/pattern import. Native171 and compatibility170 cells now save outgoing links and unique frame IDs, omit repeated continuation stories and reconnect through the existing identity map. Full-save cross-inventory predecessors no longer duplicate shared text. Invalid cell identities/targets reject safely, and missing generic source pointers no longer cause null dereferences. Isolated master snapshots allow validated linked cells and settle only invalid cloned chain layouts after final parent placement; source caches remain untouched. Reflowable linked-cell content fails explicitly rather than repeating a whole story in every cell.40 positive contexts span10 geometries,normal/master ownership and171/170 reopening:both anchor/cell link directions,nested groups,same-page linked hosts,within/across/revisited tables and an anchored table.24 model/corrupt-file guards plus the actual connected-unit editor yield67 new QtTest results. All43 affected Mac CTests pass (578.86s;2730 QtTest results).80 EPUBs preserve40 exact SLA pairs and pass EPUBCheck5.4.0 with zero findings. All256 older packages/1970 resources remain timestamp-only exact. Full per-SVG invariance,source-chain text/count checks,undo/redo,dirty-state safety,readable Qt offscreen capture and scoped source/binary pins are in E116. Cross-page anchor-host attribution,zero-paint reference semantics,partial-import/clipboard topology,broad complex-script/reader/platform acceptance and fixed table/header accessibility are not certified. Mixed/cross-master or backwards-spine graphs remain explicit blockers. X03-01/P7-X03 stay partial;14/22 fixed cases,2/5 fixed gates,27/44 checkpoints and112/133 technical entries are unchanged. Stable IDs and personal ticks are preserved. Local only;no VoiceOver/TTS,reader/system settings,real documents,GitHub,commits,releases or installed-main-app changes.
- 2026-12-07: E115 verifies an explicit physical-page Stories Across Groups override. Structural wrappers are flattened only for logical ordering; a linked story stays one source-flow unit even when it leaves and revisits groups, and multiple stories may share groups. Anchored images/tables remain with their host; anchored groups retain their own saved internal order. Page/structural-group ranks are retained but explicitly inactive under the override, with a visible scope label and preflight warning; Reset restores them and re-exposes any stale underlying metadata. Page-owned JSON and separate leaf UUIDs persist in native171/compatibility170 SLA and undo/redo, including page swaps, insertion, Delete Undo and Add Redo. Master-first duplicate-ID repair preserves another page's valid shared-master references. Save repairs stale/malformed complete orders explicitly; split/reversed/partial/foreign proposals fail before writes.16 normal/master fixtures cover revisited/shared/nested/transformed groups, two stories, native paint interleaving and anchored mixed content.24 guard rows, the real modal editor and5 lifecycle rows yield48 new QtTest results; all42 affected Mac CTests pass (422.86s;2663 QtTest results).32 EPUBs cover64 physical pages,16 exact SLA pairs and396 unchanged SVG paint payloads; EPUBCheck5.4.0 reports zero findings.224 older group/master/small-cap packages and1734 resources remain timestamp-only exact. The final all-target build, source/binary pins, readable Qt offscreen capture and scoped diff review are recorded in E115. Cross-anchor/table-cell linked chains, mixed/cross-master contexts, backwards spine flow and the broader reader/semantic/platform matrix remain unqualified or explicitly blocked. X03-01/P7-X03 remain partial;14/22 fixed cases,2/5 fixed gates,27/44 checkpoints and112/133 technical entries are unchanged. Stable IDs and personal ticks are untouched. Local only;no VoiceOver/TTS,reader/system settings,real documents,GitHub or release changes.
- 2026-12-07: E114 verifies per-level fixed-layout group member ordering without restacking. Group Contents lists source-referenced normal,nested and anchored groups; master sequences belong only to the selected physical page. Group-owned JSON UUID sequences and child identities persist through current native SLA and undo/redo,independent of page order,reflowable ranks and other page/group scopes. Linked member units remain contiguous in source flow; native paint,coordinates,transforms,clips,resources and grouping stay unchanged. Default follows native member order with internal linked units kept together; unsupported external/revisited/multiple cross-unit stories reject rather than guessing an article tree. Explicit Save repairs stale/malformed identity lists;Cancel is read-only and Default clears only the selected sequence. The final chooser retains the selected nested path after Save/Cancel/reset.20 normal/master contexts cover nested groups,all three anchor modes,linked/nested-linked groups,interleaved native stacking and transformed text/image/table content.26 guards and the real nested chooser/editor yield49 new focused QtTest results,alongside63 prior order results. A real native171 loader bug was reproduced and fixed: nested master frames/table cells now inherit owner identity recursively before relinking.40 EPUB proofs cover80 physical pages and20 exact native reopen pairs;EPUBCheck5.4.0 reports no findings and full SVG payload maps prove paint invariance.184 earlier small-cap/master packages and1448resources remain timestamp-only exact.41 broader Mac CTests pass before the final UI-only correction;the final all-target rebuild and5 UI/order/workflow targets pass afterward. Model/loader hashes are unchanged across that correction;exact chronology and final source/proof pins are in E114. Qt offscreen editor and scrolled Group Contents captures are readable;no new reader,keyboard,speech or Windows/Linux certification. This closes the stated internal group slice,not every cross-boundary ordering/semantic context. X03-01/P7-X03 remain partial;14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints and112/133 technical entries are unchanged. Personal ticks/IDs are untouched. Local only,no VoiceOver/TTS,settings,real-document,GitHub or release changes.
- 2026-12-07: E113 adds combined applied-master/normal-page order and atomic page-local linked-story units. Canonical physical-page UUIDs persist in current171 and compatibility170 SLA; page-scoped master rank attributes keep shared masters independent across pages and through swaps,insertion/reopen/deletion. A reproduced page-identity loss in Delete Undo and Add Redo is fixed using existing undo state;three repeated restore cases retain UUIDs and reconnect master ranks. Save/Default/undo/redo and no-op behavior preserve other pages,reflowable ranks and native paint. Linked frames stay contiguous in source flow,including reversed positions,grouped chains,cross-page continuation,empty tails,inline images and page-dependent folios/user marks. Stale/reversed/split/hidden/duplicate-identity or ambiguous ownership contexts are rejected without partial writes;nonprinting-layer roots are excluded.20 single/facing native contexts pass initial/reopen checks;9 guards,actual modal UI,identity and scope lifecycle checks give37 new QtTest results plus26 prior order results.40 exact native EPUB proofs cover80 pages and20 timestamp-only exact SLA pairs;all pass EPUBCheck5.4.0 with zero findings. Full per-SVG payloads retain paint,geometry and stacking;independent native/known-authored text verifies logical flow. All144 prior small-cap packages/1152resources remain timestamp-only exact. Final all-target build,37/37 affected Mac CTests (416.10s) and24 checklist checks pass after the page-undo fix. A166-target baseline passed before that last correction;it is not a final full-suite claim. Source/proof pins and chronology are in E113. Partial evidence links no longer display undefined completion dates. The Qt offscreen editor capture is readable;no new reader/keyboard/speech or Windows/Linux runtime certification. Whole groups/tables/anchors retain internal order;ambiguous interleaving,cross-master chains,backwards spine flow and broader semantics remain open. X03-01/P7-X03 remain partial;14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints and112/133 technical entries are unchanged. Personal ticks/IDs are preserved. Local only,no VoiceOver/TTS,settings,real-document,GitHub or release changes.
- 2026-12-07: E112 adds a physical-page selector and fixed-layout page-root reading-order editor. Separate Integer ranks persist in native object attributes through SLA and undo/redo,without changing reflowable ranks,print geometry or stacking. Save is explicit;Cancel is read-only;Use Default clears only fixed ranks and supports stale/master/linked-context recovery. Independent text,image,table,group and anchored-content roots stay whole. Complete contiguous ranks are required;malformed,duplicate,partial,non-printing-stale or unsupported custom contexts block with located preflight errors. Ownership is checked before reset writes,so a foreign-owned item in a corrupt inventory cannot be touched. Default y/x ties match native layer order.26 focused results cover7 positive contexts/16 guards plus the actual dialog,with7 complete SLA pairs and exact per-SVG paint payload invariance.14 EPUB proofs pass official EPUBCheck5.4.0 without findings and independent logical-text/z-stack checks;all144 previous small-cap packages/1152resources remain timestamp-only exact. Final build,regression and checklist results are in E112. Qt offscreen dialog capture is readable;no new reader,keyboard or spoken-accessibility certification. Master and linked-story authoring,internal group/table/anchor order and broader semantics remain open. X03-01 remains partial;14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints unchanged. Local only,no VoiceOver/TTS/user-settings/real-document/GitHub changes.
- 2026-12-07: E111 completes fixed-layout reusable page presets and the bounded native export workflow gate. Separate versioned fixed-layout preferences retain only progression,spread and orientation;publication fields,paths,fonts,licence/substitution permissions are excluded.32 names/80UTF16 units/64KiB and exact scalar ranges are bounded;malformed/unknown/cross-mode input rejects transactionally. Page Presets offers inert selection,explicit Apply,Save and No-default Replace/Delete confirmations. Stale preferences before actions or during confirmations cannot be clobbered;unusable-source callbacks refuse work. Actual isolated PrefsFile Unicode/XML save/reload and cross-document reuse pass. Save survives export Cancel;Apply preserves identity/path/consent and reruns preflight. Final all-target Mac build and31/31 affected CTests pass255.13s,including105 preset-codec,23 fixed-workflow,477 writer,106 all-caps and126 small-caps results plus existing reflowable session/preset checks. Final proof passes EPUBCheck5.4.0 with0findings and independent metadata/live-text checks;all144 prior small-cap packages/1152resources remain timestamp-only exact. Actual Qt850x650 offscreen panel capture is readable and unchanged between runs;no new Books/Thorium/native desktop or assistive certification. Persistence follows normal application-preference saves,not a new immediate-write/crash guarantee. E109+E111 close X04-02 and P7-X04:14/22 fixed cases,2/5 fixed gates,27/44 phase checkpoints;Phase7 stays incomplete. Local only,no VoiceOver/TTS/user-settings/real-document/GitHub/release changes.
- 2026-12-07: E110 separates technical verification from browser-personal ticks in the offline checklist. Current111/133 technically verified entries are shown independently of the26/44 main phase checkpoints;entry totals include overlapping gates,reader samples and implementation slices. Saved-review provenance and both unchecked-verified/ticked-unfinished counts explain differences without resetting user decisions. A controlled nine-false review reproduces102/133 while technical111/133 stays unchanged;the user's actual storage was not inspected because the prior local-file UI route is restricted. Ten new DOM/storage tests bring the checklist suite to23/23:initialization never writes storage,old overrides persist,opposite overrides remain visible,malformed/unavailable/quota cases report honestly,and import rejects invalid state transactionally. All personal ticks still cannot certify Phase7. Storage key/schema/item IDs and all technical statuses are unchanged. No C++/exporter/build/reader/platform claim or actual browser-preference/tick mutation. Persistent fixed-layout presets remain pending. Local only;no VoiceOver.
- 2026-12-07: E109 adds document-lifetime fixed-layout export setup memory for ordinary metadata,destination,progression,spread and orientation after export attempts or real Go to source. Cancel discards new edits;changed source metadata invalidates only its dependent remembered fields. Unknown schema/invalid choice indices are ignored. Font snapshots,licence consent and substitution approval are never recalled;reflowable setup stays separate.13 new lifecycle rows plus7 existing workflow rows pass (22 QTest results including lifecycle). Tests verify successful/failed exports,destination races,invalid metadata,missing parents,two-document isolation and synthetic SLA save/close/reopen without session serialization. Eight lifecycle output files of the same synthetic publication pass official EPUBCheck5.4.0 without findings and preserve requested metadata/live text. All144 E108 small-cap packages/1152 resources remain exact after OPF timestamps only. Build,regression and checklist details are recorded in E109. No new reader or spoken-accessibility claim;no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. Persistent fixed-layout presets and wider workflow/reader/platform gates remain open. X04-02 advances to partial,not complete;13/22 fixed cases,1/5 fixed gates,26/44 checkpoints. Local only.
- 2026-12-07: E108 groups compatible native small-cap size spans into a shared live SVG text parent, retaining every original Unicode run, measured position/advance/size, font feature, clip, transform and destination ID. Only explicit LTR native line identities with identical language/baseline/transform/clips/link, full opacity and consecutive unique paint order can join; tabs, drop caps and intervening artwork remain independent. Complete cross-size casing context is checked; Greek Ήταν now rejects safely instead of silently changing casing. 27 writer scenarios and 72 positive/52 native guard rows pass through SLA reopening. Final all-target build and 28/28 affected Mac CTests pass in 384.04s, including 477 writer,106 all-caps and126 small-caps results. All144 EPUBs pass official EPUBCheck5.4.0 without findings; independent comparison retains9472 native runs,144 exact fonts,72 exact SLA pairs and all10048 object keys in576 continuous parents. All128 earlier all-caps packages/1024 resources remain timestamp-only exact. Books9.0(6655) renders both physical pages of75percent TTF and60percent CFF master-cell samples; MINI is exposed without artificial internal spaces and full-word selection across sizes succeeds. Coordinate AXError.noValue failures recover using visible toolbar/fresh native AX targeting,not exporter changes. No VoiceOver/TTS/settings/clipboard/annotations/bookmarks; Home restored. Other word/assistive semantics,complex typography/readers/platforms remain open. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 checkpoints. Local only.
- 2026-12-07: E107 maps native synthesized small caps as original live Unicode with measured full/reduced glyph sizes and uppercase CSS,clearing font-variant small-caps to avoid double reader synthesis.72 TTF/CFF normal/static-master text/cell rows include60/75/90percent scaling,mixed normal text,French/Greek/Cyrillic/Turkish,inherited language and combined all-/small-caps flags through complete SLA reopening.48 guards retain source/context/normalization/expansion/missing-glyph protections and reject0/101percent cached-layout preferences. The newly supported small-caps rejection becomes an unsupported-shadow guard,not a weakened blocker. Final all-target build and28/28 affected Mac CTests pass364.77s,including450 writer,106 all-caps and122 small-caps results. All144 EPUBs pass official EPUBCheck without findings:288pages,9472 live-text elements,144 exact native fonts and72 timestamp-only exact SLA pairs. Sizes18/13.5/10.8/16.2px match native full/75/60/90percent paint;160 zero-advance trailing-whitespace runs retain source text. All128 earlier all-caps packages/1024resources remain exact after timestamps. Books9.0(6655) renders both physical pages of75percent ordinary TTF and60percent mixed-normal CFF master-cell proofs;IDENTITY visibly selects on Page2. AX exposes M/INI size fragments:full-word continuity,clipboard/search and actual assistive behavior remain open,not inferred from appearance. Offscreen/stale UI targets recover via visible coordinates/fresh View thumbnails;exact file imports and Home restoration confirmed. No VoiceOver/TTS/user settings/clipboard/annotations/bookmarks. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 checkpoints. Complex casing,semantics/readers/platforms remain open. Local only.
- 2026-12-06: E106 extends native fixed-layout all-caps to one-to-one NFC/precomposed BMP Latin,Greek,Cyrillic letters while retaining original Unicode and exact native metrics/features. Whole emitted runs must reproduce native casing:Greek άι/ήταν contextual differences now fail actionably. Missing all-caps font glyphs are rejected before the empty-glyph early return;the first regression exposed8 silent-omission failures,retained in evidence and fixed without weakening tests.64 TTF/CFF normal/static-master text/cell rows include French accents,Greek final sigma,Cyrillic diaeresis,Turkish dotted/dotless letters and inherited publication language through full SLA reopening.40 guards retain normalization/expansion/script/small-cap/language/context/font protections. Final all-target build and27/27 affected Mac CTests pass335.72s,including450 writer and106 all-caps results. All128 EPUBs pass official EPUBCheck without findings:256pages,800 live-text elements,704 all-caps runs,96 plain runs,128 exact native fonts and64 timestamp-only exact SLA pairs. All1024 resources match the earlier positive generation;all48 E105 packages/384 resources remain exact after timestamps. Books9.0(6655) renders both actual pages of Greek TTF and Cyrillic CFF master-cell samples,with visible Page2 word selection. Original XML remains unchanged;clipboard/search/speech and comprehensive linguistic review are not inferred. Exact single-file imports and Home restoration confirmed;no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 checkpoints. Expansions,combining sequences,other scripts,small caps and broader typography/semantics/readers/platforms remain open. Local only.
- 2026-12-06: E105 preserves original printable-ASCII text for native all-caps styling, using live SVG text-transform and exact native baselines/advances rather than replacing characters. Effective EPUB language must reproduce the native casing; non-ASCII/expanding source, small caps and mismatched language fail with located blockers.24 TTF/CFF normal/static-master text/cell rows cover English, adjacent normal runs and authored Turkish dotted-I casing through full SLA reopening;16 guards preserve source/layout/selection/undo/dirty state. Final all-target build and27/27 affected Mac CTests pass239.74s,including450 writer and42 all-caps results.48 final EPUBs pass official EPUBCheck without findings:96pages,320 live-text elements,224 all-caps runs,96 plain runs,48 exact native fonts and24 timestamp-only exact SLA pairs. All384 resources equal the reader-tested generation after OPF timestamps only. Books9.0(6655) renders both pages of English mixed-case TTF and Turkish CFF master-cell proofs;Page2 word selection is visible. Original XML case is retained;clipboard/search/speech precision is not certified. Import-key/temporary path-resolution failures are UI automation issues recovered with exact file selection and keypad Enter,not exporter fixes. Both QA windows closed and Home restored;no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 phase checkpoints. Broader Unicode casing,small caps,typography/semantics/readers/platforms remain open. Local only.
- 2026-12-06: E104 permits finite native drop-cap gaps from -1000 through1000points,retaining native glyph paint width and all body positions rather than shrinking the initial to its reserved span.48 TTF/CFF normal/static-master text/cell rows include16 new -8/-4point cases,with18point paragraph margin,-6point first-line indent and effect-indent enabled in one mode.40 guards retain both signed bounds,NaN and unsupported-initial rejection. Final all-target build and26/26 affected Mac CTests pass320.42s,including450 writer and90 native-cap results.96 EPUBs pass official EPUBCheck without findings:192pages,992 live-text elements,192 initials,96 exact native fonts and48 timestamp-only exact SLA pairs. All64 E103 fixture packages/512 resources remain exact after timestamps. Books9.0(6655) renders both actual pages of TTF negative-spacing and indented CFF master-cell samples;Page2 initial selection is visible. Tight authored spacing produces native overlap in these deliberate fixtures;export preserves it,not auto-corrects typography. Tall selection rectangles/copy precision remain uncertified. Fading toolbar target failure is recovered via fresh state/View thumbnails;Home restored,no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 checkpoints. RTL/complex initials,other typography/semantics/readers/platforms remain open. Local only.
- 2026-12-06: E103 maps bounded native single-letter LTR drop caps as live Unicode,with exact effective font size,offsets and painted glyph advance separate from paragraph gap/tracking.32 TTF/CFF normal/static-master text/cell rows include A/É/Ω/Ж,2–4 lines and an authored initial style;40 located guards protect unsupported initials/metadata/omission. Final all-target build and26/26 affected Mac CTests pass249.35s,including450 writer and74 native-cap results.64 regenerated EPUBs pass official EPUBCheck without findings:128pages,672 live-text elements,128 live initials,64 exact native fonts and32 timestamp-only exact SLA pairs. All512 resources equal Books-tested earlier output after timestamps. Books9.0(6655) renders both pages of TTF É and CFF named-style Ж master-cell samples;enlarged initials visibly select on Page2. Tall selection rectangles extend below initials;separate body-word/copy/range/search/speech precision is not certified. Explicit thumbnails confirm Page1 after arrow navigation only pans focused content. Home restored;no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. Initial fixture auto-type compile and snapshot-helper deselection failures are retained honestly;source selection/export behavior was not patched to hide them. Broader typography/RTL/complex initials/semantics/readers/platforms remain open. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 phase checkpoints. Local only.
- 2026-12-06: E102 adds native LTR dot,dash,underscore and middle-dot tab leaders as decorative live punctuation at exact native glyph origins;logical TAB and surrounding text remain selectable.80 TTF/CFF normal/static-master text/cell rows,including32 new leader rows,pass through full SLA reopening;20 located guards and19 typed writer cases cover unsupported/omitted/bounded paint. Final all-target build and96/96 Phase7 Mac CTests pass1222.32s,including450 writer results and102 native tab results. All160 EPUBs pass official EPUBCheck with zero findings:320pages,1600 logical live-text elements,672 tabs,256 leader groups/4800 marks,160 exact font assets and80 timestamp-only exact SLA pairs. Books9.0(6655) renders both pages of TTF dot and scaled CFF underscore master-cell samples;actual Item selection succeeds on Page1/2 respectively. Initial blank TTF view recovers after page navigation;collapsed CFF selection targets fail before a refreshed Page2 word target succeeds. Those observations remain recorded,not declared exporter fixes. Home restored;no VoiceOver/TTS/settings/clipboard/annotations/bookmarks. X02-01 stays partial:13/22 fixed cases,1/5 fixed gates,26/44 phase checkpoints. Other/RTL leaders,broader typography/semantics/readers/platforms remain open. Local only.
- 2026-12-06: E101 adds standalone positive-advance tab runs without merging or reconstructing reader tab stops.48 TTF/CFF normal/static-master text/cell rows cover auto,left,right,decimal,centred and leading/consecutive tabs through full SLA reopening.431 writer results,96 clean final EPUBs/192 pages/960 live-text elements/416 tab runs/48 exact SLA pairs pass. Full161 configured Mac CTests pass1397.15s before final diagnostic-only first-error preservation;after it,the all-target rebuild and9 focused targets pass82.04s,including62 native tab results and strict multi-tab leader error checks. All768 final resources equal earlier proofs apart from timestamps. Books9.0(6655) shows both pages of TTF decimal and CFF centred-master-cell samples;Page1 word selection succeeds in both after resolving transient UI automation failures. Home restored;no VoiceOver/settings changes. X02-01 remains partial:13/22 fixed cases,1/5 fixed gates,26/44 phase checkpoints. Leaders,nonpainting/nonpositive tabs,RTL/dynamic-field combinations,wider semantics/readers/platforms remain open. Local only.
- 2026-12-05: E100 verifies bounded explicit native OpenType feature maps with feature-aware run separation and actionable guard failures.160/160 configured Mac CTests,425 writer,42 native-feature results and64 clean exact-font EPUBs pass;Books renders both pages and word selection works for ordinary TTF and mixed CFF master-table samples. Optional Noto fixtures/current Thorium were not restored;no fresh Indic/RTL or cross-platform certification. X02-01 remains partial;13/22 fixed cases,1/5 fixed gates,26/44 phase checkpoints. Local only;no VoiceOver or settings changes.
- 2026-12-04: E99 verifies exact native static-font file/live-table identity with recoverable Qt font selection and located explicit-substitution warnings. Final160/160 Mac regressions,48 focused native results,64 clean EPUBs/32 exact SLA pairs and current Books/Thorium samples pass. X02-01 moves pending to partial,not complete;13/22 fixed cases,1/5 fixed gates,26/44 overall. Broader typography/semantics/reader/platform gates remain. No GitHub update,VoiceOver or settings changes.
- 2026-12-04: Verified/ticked X02-12 master tables: isolated page-resolved cells/styles and anchored graphs preserve live text,folios,variables/running headers,native paint/clips and source state. Mac159/159,120 focused native,415 writer,27 local portable;184 EPUBCheck-clean packages,552 pages,92 SLA pairs. Books/Thorium show every page of three declared samples;Thorium selection passes.13/22 fixed cases,1/5 fixed gates,overall26/44;Phase7 incomplete. Failures/fixes retained honestly. Local only,no VoiceOver/settings changes.
- 2026-12-04: X02-11 verifies grouped/nested normal-page tables, direct inline/above-line/custom tables, anchored table groups/nested groups and tables anchored in grouped text. Reuse validated native group/ObjectBox transforms, character scale/baseline adjustment, real ancestor crops, native solid/compound paint and live cell runs; effective RTL DOM order remains independent of z-order and before/table/caption/after prose. Handle inline OwnPage=-1/cell-cache differences without source relayout; top-level page and all structural/master guards remain strict, and cell fields stay blocked. Final all-target build and full Mac158/158 CTests pass in1244.29s;92 nested-native,55 normal-table,415 writer,27 local portable and12 checklist results pass. All144 current EPUBs pass EPUBCheck with zero messages:320 pages,3352 live-text elements,72 complete SLA pairs.44 pairs are timestamp-only exact;28 differ only in six-significant-digit native clip-bound dimensions (<0.000483) and transform representation (<7.05e-12); text/styles/colors/resources are exact. Native per-run baselines/advances,border endpoints,fill/clip corners and an independent convex active-crop oracle pass on both sides of reopening. Books/Thorium show inline-caption,grouped-owner above-line and reflected nested page-relative tables on all declared pages;actual Thorium cell-text selection passes. Authored clipping/reflections are retained,not removed to reveal hidden source content. Earlier native overset and Qt path-boolean fixture failures are retained honestly in E97.12/21 fixed cases,1/5 fixed gates;overall26/44,Phase7 incomplete. Local only,no VoiceOver.
- 2026-12-04: X02-10 verifies normal-page fixed-layout tables with live cell text, solid fills and native collapsed solid/compound borders, merged/interleaved spans, rotation, padding, alignment and effective-direction DOM order. Fixed a real native SLA loader bug that discarded explicit no-fill overrides on colored parent cell styles. Final all-target build and full Mac 157/157 CTests pass in 1208.39s; 54 native table results, 415 writer results, 27 local portable checks and 12 checklist tests pass. All 64 current EPUBs are EPUBCheck-clean: 128 pages, 1072 live-text elements, 32 complete SLA reopen pairs with all resources exact after timestamps only. Native baselines/advances and border endpoints/thickness/CSS colors match; stable native raster interiors allow only one RGB quantization step with exact alpha. Books/Thorium render rotated interleaved, compound and inherited/direct/no-fill samples on both pages; actual Thorium cell-text selection passes. Original fixture/frame mismatch and native None-fill failure are retained in E96. Nested tables, non-solid borders, semantic table/header navigation, native fonts/complex scripts and broad reader/platform gates remain open. 11/20 fixed cases, 1/5 fixed gates; overall 26/44, Phase 7 incomplete. Local only, no VoiceOver.
- 2026-12-04: X02-09 verifies native master-flow instances with non-printing obstacles/layers,bbox/frame/contour/image-clip and validated named-stroke geometry,linked/reversed/grouped/nested stories and combined anchored-image wrap.60 final native results compare exact text,world baselines/advances and active/no-wrap controls;44 complete native SLA pairs plus two runtime-only cache cases generate90 EPUBs/270pages. Real named PSD paths persist;bare missing-source clipping caches are explicitly runtime-only.42pairs are timestamp-only exact;two have numeric geometry differences below3e-13.24PNGs/1152exact pixels and4494live text elements pass.156/156Mac CTests pass1252.43s before the last incomplete-cubic guard/two rows;final all-target rebuild,13focused CTests and all90 regenerated validator/payload checks pass afterward. All90 match the reader-tested generation apart from timestamps. Thorium/Books render printed/hidden/named-path/anchored wrap and current9/10/11folios;Thorium continuation selection passes.415writer,27portable and12checklist checks pass.10/19fixedcases,1/5fixedgates;overall26/44,Phase7 incomplete. Local only,noVoiceOver.
- 2026-12-03: X02-08 verifies same-applied-master native shared-chain flow, current fields, empty tails, reversed physical order and grouped/nested page/spread anchors with scale/rotation/flips. Final155/155Mac CTests1082.17s,14focused,50linked-native,55prior-context,415writer,27portable and12checklist checks pass.76zero-message EPUBCheck packages cover228pages,38complete SLA reopenpairs,144PNGs and6912exact pixels.35pairs are timestamp-only exact;three differ solely in numeric SVG geometry below2.1e-13,with exact text/resources. Thorium/Books show complete current9/10/11folios andChapter0/1/2pluspage-right images;Thorium continuation/reversed-head text selection and transformed spread-spine navigation pass. Linked external-wrap/cross-master and broader table/font/reader/platform requirements remain open.9/18fixedcases,1/5fixedgates,overall26/44;Phase7 incomplete,local only,noVoiceOver.
- 2026-12-03: E93 verifies supported per-page master-context subcheck X02-07:8/17 fixed cases,1/5fixed gates;overall26/44 and Phase7 incomplete. Isolated snapshots preserve source state,selection/undo,font/watch ownership and current folio/header/anchor geometry. Native expanded-field text and master-shadow anchor cache bugs were fixed.40positive persisted contexts,12guards,208header-rule comparisons andfour runtime refresh exports pass;84zero-message EPUBCheck packages cover256pages,40complete reopenpairs,96PNGs and4608exact pixels.154/154Mac CTests pass1097.76s before the last narrow flow/context guards,source-target correction and wrapping fixtures;final all-target rebuild,13/13focused CTests,55native,415writer,27portable and12checklist tests pass afterward. Thorium/Books show the expected header/image page sequence;Thorium live-header selection passes. Unsupported linked/grouped-page-anchor/mark/table/typography cases and broader phase gates remain open. All work local;noVoiceOver or publication.
- 2026-12-03: E92 verifies static applied-master subcheck X02-06:7/17 fixed cases,1/5 fixed gates;overall26/44 and Phase7 incomplete. Added explicit pending X02-07 for per-page folios/counts/marks/running headers and non-inline master anchors; no broad master completion claim.191 native/regression,415 writer,27 portable and60 EPUBCheck-clean packages pass,with180 pages,28 complete persisted reopen pairs,96 PNGs and4608 exact pixels. Four ChangedMasterItem runtime proofs are not persistence passes. Source state and master-source navigation verified;1300-page instance budget rejects safely. Thorium/Books show A/B/A page sequence;Thorium master-caption selection works. Final153/153Mac CTests pass1097.37s after the final implementation;12 checklist tests and scoped diff review also pass. No VoiceOver,TTS,preferences,GitHub,CI,release,version/dependency,real-document or main installed-app changes.
- 2026-12-03: E91 verifies X02-05 native anchored/grouped fixed images and live text:6/15 fixed cases,1/5 fixed gates,overall26/44;Phase7 incomplete. Corrected native group NoPen and actual clip/frame mismatches. 67native,415writer,27portable,27sanitizer-portable and104 clean EPUBCheck packages pass;52 all-resource reopen comparisons include42 timestamp-only exact pairs and10 with measured native SVG numeric rounding below0.0004. Current Thorium/Books group/ellipse body views and Thorium caption selection pass;Books selection automation errors are not a pass. Final152/152Mac CTests pass1091.00s after the final implementation;12 checklist tests and scoped diff check pass. No VoiceOver,TTS,preferences,GitHub,CI,release,version/dependency,real-document or main installed-app changes.
- 2026-12-03: E90 verifies the ordinary native-image/cropping subcheck X02-04 under existing page-fidelity work:5/14 fixed acceptance cases,1/5 fixed gates;overall26/44 and Phase7 not complete. Initial85 native/UI and88 packages exposed downsampled-preview oracle and transient PNG imageClip fixture limits; preserved those failed controls. Reader testing then found low-DPI curved alpha softness, fixed with CSS-grid coverage while rectangular integer crops stay lossless; static SVG sampling respects physical size. Final396 native/image,414 writer,9 CTests,27 portable pass;92 EPUBCheck-zero packages,44 complete reopen pairs and2016 independent pixel probes. Full151-test baseline passes1052.40s before the final quality correction; do not claim it follows that correction. Current Thorium/Books final named proofs pass visual image checks; source text selectable in Thorium. No VoiceOver,TTS,preferences,commits,GitHub,release,version/dependency,main installed-app or real-document changes.
- 2026-12-03: E89 verifies the separate fixed-layout package foundation and initial explicit-mode/preflight subcase:1/5 fixed gates,4/13 finite cases; overall26/44 with Phase7 still incomplete and reflowable6/6 unchanged.414 writer,28 final native/UI,8 focused CTests,27 portable,408 sanitized neutral;46 zero-message official-validator packages,eight complete reopen pairs,30 PNG decodes,18 original font copies. Two full150-test Mac runs precede the last isolated round/bevel mapping; its all-target build and focused retest pass. Native ordinary text/solid frames only; images/anchors/groups/tables/masters and broader typography/settings/reader qualification stay open. Books mixed-size facing clipping and cross-reader pairing difference retained. Local only,no VoiceOver,TTS,preferences,commits,GitHub,release,version/dependency or real-document changes.
- 2026-12-03: E88 closes the last finite R06 gate and RFL23 visual/selectable-content slice after actual reader fixes and final147/147Mac regression(1057.13s),183focused native,345writer,408sanitized neutral,27portable,666zero-message EPUBCheck packages,250complete reopenpairs and82PNGdecodes. Six of six finite reflowable gates are now verified;59/59implementation slices,phase25/44. Thorium exact Unicode/tab selection and two fully observed keyboard backlinks pass; Books long list paginates through four pages, but its short initial proof reproduces ABK06 blankness. Books7/10 remains unchanged. Fixed-layout,broader reader/AT/native-platform and phase-closure gates remain open. No VoiceOver,TTS,preferences,GitHub,commits,versions/dependencies,installed-main-app or real-document changes.
- 2026-11-29: E58/RFL36 completes bounded native raster pattern masks, source-alpha composition and preview-offset repair.135Mac/26portable,108expanded native checks,384clean packages and192normalized reopenpairs; five scoped reader samples.35/36slices,phase19/44,Books7/10,six parents/RFL23partial. PSD conversion reviewed read-only and remains open; no GitHub/VoiceOver/preferences changes.
- 2026-11-29: E57/RFL35 verifies explicit bounded hatch artwork:134Mac/26portable tests,70focused checks,104clean packages,36exact reopenpairs,three scoped Thorium samples.34/35slices; six parentgates andRFL23partial,phase19/44,Books7/10. No GitHub/VoiceOver/preferences/user-document changes.
- 2026-11-29: E55/RFL33 and E56/RFL34 complete bounded intact-heading images and list-base/child-direction fixes. Final133Mac/26portable,216heading+406list/control packages clean;72+192exact reopenpairs and stated real Thorium sample acceptance.33/34narrow slices;phase19/44,Books7/10,six parents andRFL23partial. Localonly; noVoiceOver/preferences/GitHub changes.
- 2026-11-29: E54/RFL32 verifies authored paragraph font bases:132Mac/26portable tests,225clean packages,112exact XHTML reopenpairs and three stated native reader samples.31/32narrow slices; phase19/44,Books7/10,six reflowable parents and RFL23 remain partial. Keep all changes local; no VoiceOver or preferences changes.
- 2026-11-29: E53:11exact nativeThorium proof reviews,actual text selection and semanticAXroles;no preferences/VoiceOver/TTS/copy changes. NarrowRFL22/24/25/26/27complete;RFL23remains partial afterinitialvisual/AXselection mismatch,not a proven source/copy regression.30of31slices,phase19/44,Books7/10,six parent gatespartial. No phase completion or publication.
- 2026-11-29: E52: bounded process-CMYKmulti-tone conversion;2nativecurvefixes,311native/131fullMac/4focused/26portable pass.206validated packages,66reopenpairs,134unchanged priorassets;three nativeThoriumsamples keep realtext. NarrowRFL31complete,25of31slices;phase19/44,six parentspartial. No GitHub/settings/VoiceOver changes.
- 2026-11-29: E51: semantic list-hosted images/tables/groups,292validated final EPUBs,144reopen comparisons,native74/neutral163/writer68,fullMac130/130480.87s,portable26. Three native Thorium samples pass stated flow/selection checks after forbidden CSS and marker alignment repairs. RFL30complete (24of30slices);phase19/44,six parent gates partial. E52multi-tone work is separate,not included in this regression result. Local only.
- 2026-11-29: E50: final fullMac129/129416.86s,focused9/9,128styled note proofs clean. Fix preset-list leakage from excluded grouped note bodies. Fresh approved officialThorium checksum matches and normal launch restores reader QA, no security/deep/VoiceOver/settings changes. Footnote/endnote each three keyboard backlink/focus returns, live selection; three drop-cap block proofs verify one initial/shared shading/selection. First-letter AX summary omission stays AT/copy verification gap. Complete only narrowRFL28/29 (23of29slices); phase19/44,Books7/10,all six parent gates partial. Continue functional work locally.
- 2026-11-29: E49 closes native/export grouped-note core cases, not the whole R01gate:32contexts/128EPUBCheck and reciprocal-link proofs; fullMac129/129(445.68s),portable26/26. Native mark/group numbering/range/page repairs prevent zero/restoration/crash failures. Grouped-note preset style discovery/omission uncovered during next review and remains separate pending regression. RFL29partial; phase19/44,Books7/10; all six gates still partial. Local only, no VoiceOver/settings/push.
- 2026-11-29: Started requested uninterrupted local R01–R06 closure. E48 removes blanket drop-cap body-block rejection with first-only cap and source-order fragments;24context/72proof matrix passes. Native31,neutral65,writer67,portable26 and fullMac128/128(435.20s) pass. First-step source snapshot retained before separate next changes. Reader launch fails before any book opens; clean-room Craft diagnosis remains unknown, no permissions/security/preferences/VoiceOver changes. RFL28partial,21earlier slicescomplete,phase19/44. Continue functional work; do not declare all six gates closed.
- 2026-11-29: E47 adds nested bullets/local numbering in semantic table cells, validates exact labels and hierarchy, preserves rich text/header roles/source state and no-overwrite. Production exposes native ? labels: table layout now uses native per-cell local-counter refresh and width reflow.29native checks,4writer proofs/56negative checks and48production exports pass;63EPUBCheck packages and10source/63proof hashes/178lists/24reopened groups audited. Portable-on-Mac26/26. Initial fixture/compile issues corrected; interrupted full run130 excluded after correcting over-limit test300->513 for existing512limit. Final fullMac127/127(430.83s), checklist10/10 and generated consistency pass. Product frozen throughout full run; final test-only explicit mark-state review rebuild/native29/29 and fullwriter67/67 pass. Post-review integrity/scoped baseline diff/whitespace clean. RFL27partial,21prior slicescomplete,phase19/44 andBooks7/10 unchanged; all local, no spoken/reader/settings actions.
- 2026-11-28: E46 fixes camera JPEG EXIF crop coordinates, retaining original-byte opt-out. Pre-fix14 failures captured;32native checks and48initial/reopened production contexts pass, with264EPUBCheck-clean proofs. Final fullMac126/126(442.22s), portable-on-Mac26/26(1.18s), checklist10/10 and generated consistency pass.5source/264package hashes,216PNG/48originalJPEG assets,48stable production/44native asset groups audited after full regression; scoped baseline diff/whitespace clean. Scope includes all8orientation transforms and big-endian/native pixel controls, crops/flip/effect/source safety, semantic group text and SLA/no-overwrite. RFL26partial,21prior slicescomplete;phase19/44/Books7/10 unchanged. VoiceOver/readers/browser/settings untouched; all local.
- 2026-11-28: E45 implements named RGB process Colorize, preserving source swatches/raw settings and rejecting unsupported colour models/flags or invalid names/shades. Native integer probe found010native8/decimal10 mismatch; exporter now uses fully consumed native QTextStream semantics for effect integer fields. Initial full run interrupted130, and old brightness35-only test assumption corrected while retaining8/32goldens. Refreshed105native/48context checks,134EPUBCheck packages,3source/134proof hashes,16stable groups and103canonical asset comparisons pass; portable-on-Mac26/26. Final fullMac125/125(431.12s), checklist10/10, generated consistency and post-regression audit pass; scoped baseline diff/whitespace clean. RFL25partial along with22–24,21prior slicescomplete,phase19/44/Books7/10 unchanged. No VoiceOver/settings/remote changes.
- 2026-11-28: E44 adds validated export-local native RGB tone curves (2–32points, linear/spline, strict spacing/ranges/token/size flags), preserving source settings and native interpolation.68native checks and24effect/mask page/anchor/group contexts initial/SLA reopen pass, with70EPUBCheck packages,3source/70proof hashes and8stable asset groups. Portable-on-Mac26/26; final full/checklist outcomes recorded in report. RFL24partial pending visual reader review, RFL22/23stillpartial,21earlier slicescomplete;phase19/44 andBooks7/10 unchanged. No VoiceOver/reader/UI/settings actions or remote changes. Final fullMac125/125(415.25s), checklist10/10 and3source/70package/8stable-asset-group post-regression audit pass. Scoped baseline diff/whitespace clean; no reader or native Windows/Linux acceptance claim.
- 2026-11-28: E43 adds bounded drop-cap paragraphs with following inline images, retaining source Unicode/runs and cap CSS.31native/5focused tests, eight initial/opt-out/SLA layouts,25EPUBCheck-clean packages and36inline-resource checks pass;8source/25proof hashes audited. Native blanket preflight rejection caught and corrected; native heading fixture uses named mapping while retaining h1assertion. Portable-on-Mac26/26; final full regression in report. Browser local-file security denial respected without workaround; visual/reader review remains open. RFL23 andRFL22partial,21prior slicescomplete,phase19/44,Books7/10 unchanged. All local, VoiceOver/preferences untouched. Final fullMac125/125(399.52s), checklist10/10 and8source/25package/36inline-reference integrity audit pass. Scoped diff/whitespace reviewed; no native Windows/Linux or visual acceptance claim.
- 2026-11-28: E42 implements bounded export-local native sharpening and strengthens image-effect fixtures across page, anchored and grouped contexts, with/without masks before/after reopening.42 native checks,12 contexts/24production inputs plus13native proofs pass focused safety/pixel and EPUBCheck checks; portable-on-Mac26/26. Final regression in report. Thorium reader initialization times out for new proof and earlier control; ordinary restart/control service unavailable. No reader visual acceptance inferred, RFL22 stays partial and21 earlier bounded slices stay complete. VoiceOver remains Off, reader settings untouched, no GitHub/CI/release/dependency/version changes; phase19/44 and Books7/10 unchanged. Final fullMac125/125(396.30s), checklist10/10 and5source/37proof hashes pass; scoped diff/whitespace clean. All tests are local Mac, not current native Windows/Linux acceptance.
- 2026-11-28: E41 adds local author-language body/table/live-note export and equivalent table roles. Exact native te_IN alias canonicalization passes region/invalid-input/native Plain-CSS/SLA/no-overwrite tests. Bounded diagnostics pass role-only LTR headers2x and primary-te Telugu body/header/note plus Arabic speech; actual final native4 reader acceptance remains unverified after user requests VoiceOver stop. Original standalone Arabic failure remains open. Native VoiceOver Off and user confirms stopped; Books size restored/default reset disabled, caption/other preferences unchanged. No new ticks: ABK08 partial, Books7/10, phase19/44,21slices; no GitHub updates. Exact tests/hashes/controls and limitations in report. Final all Mac125/125(389.41s), portable-on-Mac26/26, native3/3, thirteen EPUBCheck inputs, nine source/thirteen proof hashes and checklist9/9 pass; scoped whitespace clean, unrelated global CRLF findings untouched.
- 2026-11-28: E40 tests remaining Books accessibility locally without product changes. Named selection/heading/image-language/decorative/Telugu/RTL-header passes recorded, alongside reproducible LTR-header failure, standalone Arabic speech failure and mixed Telugu-header speech gap. Independent unchanged official DAISY table also fails; that bounds the symptom beyond Apscribe-only markup, not a universal reader/root-cause diagnosis. User confirms VoiceOver active for final test then fully Off; other preferences unchanged. Build no work, focused6/6, Phase7Mac60/60(220.98s), six EPUBCheck-clean exact inputs and checklist9/9. ABK08 remains partial; no new ticks, Books7/10, phase19/44,21slices. No GitHub/app/XML changes.
- 2026-11-28: E39 completes ABK-05 for exact user-confirmed Books VoiceOver keyboard/actual-backlink/focus samples: three plain and six rich returns. ABK-08 advances only to partial for notes; table/description/language/selection work remains. Generic popup AX activation reproduces Books SIGABRT and is explicitly separate/unfixed. Keyboard Navigation and VoiceOver restored Off, caption preference unchanged, user confirms speech/caption stopped. Unchanged build, focused Mac6/6 (8.31s), two exact EPUBCheck-clean proofs and checklist9/9 pass; ten source/two proof hashes unchanged. Books7/10, phase19/44,21slices. No app/XML changes, GitHub updates or phase declaration.
- 2026-11-27: E38 adds local reader troubleshooting and two bounded Books checks (independent blank-view/workaround and current note/Escape returns). Books 6/10; ABK-05/06 remain partial for actual backlink/keyboard and default first-render reliability. Current settings approval recorded, baseline restored. Full Mac 125/125 (392.02 s), final focused 6/6, portable 26/26 on Mac, ten clean validation inputs and checklist 9/9 pass. No EPUB metadata/content rewrite, whole-phase sign-off or GitHub update; phase 19/44 and21 slices.
- 2026-11-27: E37 adds four scoped Books passes and four partial/pending ABK samples without changing THR IDs, phase counts or slice ticks. Blank short views, startup redraw and popup SIGABRT/keyboard unknown retained. Unchanged build, 8/8 focused Mac and eleven clean valid EPUBCheck inputs pass; failed nonlinear diagnostic excluded. No app behavior/preferences/GitHub change; window restored. Phase 19/44, 21 slices.
- 2026-11-27: Completed RFL-21 for whole-side border pagination: replace the absolute SVG branch with shared-track point gradients, preserving semantic cells/header spans and native seam/source contracts. Complex whole-side tables now explicitly require CSS Grid/display:contents; unsupported readers retain semantic text plus a notice. Reader QA rejected an absolute-div alternative and found/fixed captionless notice positioning and English language/direction; ordinary CSS tables and SVG illustrations remain unchanged. Rebuilt after final corrections and reran the full suite: 125/125 (483.99s), 321 EPUB workspace, 65 writer/64 neutral, portable 26/26 on Mac and 180 EPUBCheck-clean final packages. Twelve writer and 36 native/SLA contexts, 24 CSS/native paint probes, three exact final-source four-page Thorium books, real Telugu selection and both fallback controls pass. No app/test edits after final build/run start. Twenty-one bounded slices; phase still 19/44 and all R parents partial for broader reader/platform/accessibility and print-fidelity acceptance. Local only; no GitHub/CI/release changes.
- 2026-11-27: Completed RFL-20 for interleaved row/column merged borders on shared text-sized CSS Grid tracks. Reader-discovered offset and first-page-only SVG failures led to layered point-gradient paint, not print proportions or text rasterization. Full Mac 124/124 (448.81s), 321 EPUB workspace cases, local portable 26/26, 28 native production/SLA contexts and 34 EPUBCheck-clean packages pass. Thorium verifies five-page tall-cell continuation, RTL/group order, two-tier headers, actual Telugu selection and a forced-unsupported-CSS compatibility notice. Corrected a multi-tier test oracle and the test-only fallback ZIP entry order; production semantics/ZIP packaging unchanged. R03 and all other R parents remain partial; twenty bounded slices, phase still 19/44. Wider reader/native-platform/accessibility and prior whole-side SVG fragmentation work remain open. Local only; no GitHub update.
- 2026-11-27: Completed RFL-18/RFL-19 for compound/native-preset decorative borders on semantic tables and aligned merged-side ownership. Full Mac 123/123 (379.95s), 321 EPUB workspace cases, rebuilt portable 26/26, 143 EPUBCheck-clean packages and six scoped Thorium samples pass. Added all native presets, exact source/SLA/no-overwrite checks and actual-export interleaved rejection. Corrected the raw SVG Tiny oracle viewport fixture and restored warning wording required by the unchanged appearance test; complete final regression rerun passed. Interleaved spans with no semantic full-side cover, long-cell fragmentation and broader reader/platform/accessibility acceptance remain open. Phase 19/44; nineteen scoped completed slices; all R parents partial. Local only; no GitHub write.
- 2026-11-27: Completed RFL-13–RFL-17 for shared anchored-paragraph metrics, cross-scope paragraph references, relative fixed/grid leading, bounded native image effects and gradient image masks. Final all-target build, full Mac 123/123 (404.49s), 255 EPUB workspace cases, 64 neutral cases, rebuilt portable 26/26 and 52 EPUBCheck-clean packages pass. Five Thorium synthetic imports verify scoped selection/navigation/appearance without settings changes. Found and corrected ineffective old uppercase/empty native SLA snapshots; strengthened nonempty current-format snapshots now pass before/after export in initial/reopened sessions. All six R parents remain partial, 19/44 phase gates and seventeen bounded slices. No GitHub update.
- 2026-11-27: Request covers all P7-R01–R06 and related gaps; no acceptance criteria waived. RFL-11 and RFL-12 completed for mixed ordinary body anchors and rotated/closed-path image crops with source/SLA preservation, 24 EPUBCheck proofs and scoped Thorium samples. Final full Mac 120/120 and rebuilt portable 26/26 pass. A former frame-rotation rejection was deliberately updated and the complete suite rerun. All six R gates, advanced combinations, Books ambiguity and broader native-platform/reader acceptance remain open, explicitly itemized in E32. Phase 19/44, twelve slices; no GitHub write.
- 2026-11-27: Completed and ticked RFL-10 for explicit export-only non-text artwork conversion. Native paint/UI/API/SLA/source safety, six production contexts, semantic text/table retention, twenty exact EPUBCheck proofs and actual Thorium prose/table selection pass. Fixed grouped lookup, raster-grid rounding and duplicate ordinary-image diagnostics; final full Mac 119/119 and local portable 26/26. P7-R02 remains partial for advanced effects and broader acceptance; other R gates, Books ambiguity, fixed layout and release/platform validation remain open. Phase 19/44, ten scoped slices. No GitHub write.
- 2026-11-27: RFL-09 completed for bounded semantic solid text containers and promoted paragraph shading; R02 changes pending to partial, not complete. Added bounded single-directory TIFF/static WebP conversion and grayscale/alpha normalization with native/production writer tests; R04 stays partial. Thorium container actual text selection passes; Books blank/capture ambiguity remains open after authorised Avenir Next diagnostic and restoration to Original. All six requested reflowable gates remain partial, not waived; explicit non-text artwork conversion is approved but not yet implemented. Phase remains 19/44; nine scoped implementation slices. Local only; final verification details in E30.
- 2026-11-27: Completed and ticked RFL-08 for ordinary semantic drop caps. Reader QA improved pure em fallback with initial-letter sizing and fixed real Books table-cell clipping using scoped full-width columns. Full Mac 116/116 (341.30s), final focused 4/4 (10.18s), portable 26/26 (1.04s), five exact EPUBCheck-clean proofs and Books/Thorium sizing/cell/own-note-return checks pass. Advanced combinations remain R06 work; F02/F03 separately requested, not ticked. Phase 17/44, eight slices, fixed layout not started. No application/test-source change after final regression started; local only.
- 2026-11-25: Completed and ticked RFL-07 for semantic solid paragraph shading on text/headings/lists/cells/native notes. Corrected reader-discovered marker-only extra lines without shading nested children. Full Mac 115/115 (326.87s), focused 7/7 (39.40s), local portable 26/26 (1.08s), five exact EPUBCheck-clean packages and three named Thorium visual/AX samples pass, with native source/SLA preservation and note return. No application/test changes after final regression started. Parent R06 stays partial for drop caps/broader CSS/list/tab work; outer frame/container semantics remain separate. Phase 17/44, seven slices, fixed layout not started; local only.
- 2026-11-25: Completed and ticked RFL-06: native-resolved single-line solid/dashed/dotted table borders with explicit clears, zero/None handling, shared precedence, uniform spans and RTL edge ownership. Full Mac 114/114 (310.21s), local portable 26/26 (1.33s), fifteen EPUBCheck-clean exact packages and three named Thorium visual/AX samples pass. Source/native print/format preserved; no settings, user-document, installed-app, version or GitHub changes. Parent R03 remains partial for compound/segmented borders and wider acceptance; phase 17/44, six slices, fixed layout not started.
- 2026-11-25: Completed and ticked RFL-05: opt-in solid table/cell fills and effective shades, padding and vertical alignment with semantic headers/spans/RTL, inherited styles and all direct/grouped anchor modes. Full Mac 113/113 (298.57s), rebuilt local portable 26/26 (1.42s), six EPUBCheck-clean exact proofs and Thorium group-2 visual/AX review pass. Source/print format preserved; no settings/user-document/installed-app/version/GitHub change. Parent R03 remains partial for borders and broader acceptance; phase 17/44, five implementation slices, fixed layout not started.
- 2026-11-25: Completed and ticked RFL-04 for bounded grouped anchored text/image/rectangle/table content in isolated body paragraphs, with group-local Inspector/Python order and native source preservation. Full Mac 112/112 (292.88s), rebuilt local portable 26/26 (0.70s), two EPUBCheck proofs and named Thorium visual/AX review pass. Direct reader drag selection was interrupted and is not counted as passed. Required phase gates stay 17/44; four verified implementation slices, parent R01 still partial, fixed-layout not started. All changes local.
- 2026-11-25: Completed three bounded reflowable implementation slices: embedded/BMP/static-GIF conversion, transformed rectangular image crops with explicit sRGB policy and native reader samples, and floating object placement at text anchors. Added separate dated RFL-01–03 clickable ticks, each linked to its still-partial phase parent; required phase count stays 17/44 and fixed-layout has not started. Final all-target rebuild, full Mac 111/111 in 282.40s, local portable 26/26 and checklist 7/7 pass. Fourteen current exact EPUB proofs pass EPUBCheck; native crop reader scope remains three named proofs. Local only; no user-document, installed app, version/dependency or GitHub change.
- 2026-11-25: Implemented explicit image-frame description language across Inspector, bulk review, Python, SLA and ordinary/inline/above-line export. User confirms Telugu descriptions speak correctly within the new English proof; VoiceOver off restored. THR-20/THR-11 and scoped actual screen-reader checkpoint complete; 19/20 reader subchecks, 17/44 phase gates. All-target build, final full Mac 111/111 (494.67s), focused 5/5, local portable 26/26 and exact proof EPUBCheck pass. Fixed layout and remaining content/platform/release gates not waived; local only.
- 2026-11-22: Added pinned opt-in Telugu/Arabic production-writer proofs and granular THR-13–20 checks. Seven new sample checks complete: packaging, reader sequences, named user visual acceptance and actual VoiceOver heading/notes/table/image/te-ar speech. Mixed-language en/Telugu alt pronunciation remains open and prevents full accessibility/matrix sign-off. VoiceOver off restored with user confirmation; caption preferences unchanged. Build/focused 2/2 and final Mac Phase7/setup 45/45 pass; exact two EPUBs have zero validator findings. F04 complete for named full-font samples; phase 16/44, reader subchecks 17/20. Local only; no release or GitHub update.
- 2026-11-22: Expanded approved Thorium checks to ten additional exact synthetic packages. Added a separate 12-item clickable reader subcheck group; ten now complete including the earlier OTF check. Settings Original/100%/Neutral/customisation-off restored. Rich notes, contents/history, image/caption/artwork and merged-header table samples reviewed; ten EPUBCheck runs have zero findings, focused tests/setup pass 4/4. Specialist/assistive-technology and fixed-layout subchecks remain open; phase gates unchanged 15/44. Local only, no application changes or publication.
- 2026-11-22: Completed the exact OTF proof's keyboard-only footnote subcheck in approved temporary Thorium Desktop 3.5.1: three backlink round trips, two Escape returns and reactivation preserve call focus without a content click. Official artifact digest/signature/notarization verified. Added exact-proof reader evidence; no source change or new automated test claim. The full two-reader/content/mode matrix remains partial, 15/44 verified; no phase-completion declaration or GitHub publication.
- 2026-11-22: Accepted the user's repeated pointer/backlink return confirmation for the tested OTF sample. Keyboard-only navigation remains unverified: native focus routes and an approved temporary Keyboard navigation setting test did not visibly reach the note. Original off setting restored and confirmed. No speculative code change or new regression-pass claim; broader checkpoints remain partial, 15/44 verified. Documentation local only.
- 2026-11-22: Followed up the remaining Books backlink/keyboard checks on the exact OTF proof. Popup observed with pointer-assisted focus, but direct backlink and stable keyboard-only activation remain blocked by missing/stale accessibility targets and inconsistent results. Recorded a precise manual check; no speculative exporter fix, new test-pass claim or completion tick. Local documentation only, 15/44 verified.
- 2026-11-22: Fixed Apple Books original-font metadata only for embedded-font packages, preserving no-font defaults. Fresh package/reader checks and writer regression pass; font override/restore and Dark/Light restored. One note popup and Escape return observed, but direct backlink/repeatable keyboard checks remain open. Local browser verification was policy-blocked without workaround. No new completion tick or phase sign-off: 15/44 verified. Local only, version unchanged; three approved synthetic library entries added.
- 2026-11-21: Regenerated three uniquely identified font proofs and checked them in Books 9.0 (6655); focused real-font test and all EPUBCheck runs pass. Limited visible style/pagination checks do not certify embedded-font identity or note interaction. Durable exact-package reader record added; settings/second-reader/Indic-RTL/platform gates remain open. No additional tick: 15/44 verified, Phase 7 in progress. Local only; approved synthetic Books entries remain, existing books/settings unchanged deliberately.
- 2026-11-21: Added inline Font checks group using existing preflight results, no rescans. Fixed long-token detail clipping and strengthened scroll/text/keyboard/Light-Dark tests; corrected an old ambiguous text-widget test selector. New advisory UI does not change export eligibility, permissions or source. F03 stays partial and 15/44 checkpoints verified; no reader/platform/phase approval or GitHub publication.
- 2026-11-21: Added bounded run-local generic variation mapping and context diagnostics. Declared pair glyphs no longer cause false ordinary-base warnings; unknown mappings/boundaries remain advisory and text is preserved. Structural positive/negative cases and native Python exports pass. F03 stays partial, 15/44 verified; no reader, Unicode sequence-validity, specialist shaping or platform approval inferred. Local only, no version bump or GitHub publication.
- 2026-11-20: Corrected default-ignorable classification using existing ICU data: prevent false missing-glyph reports without concealing visible format characters or deleting shaping controls. Added advisory sequence-review and tested native/Python/XML preservation and the enabled Export button. F03 remains partial, 15/44 verified; complex-sequence/reader/platform acceptance still open. No library upgrade, GitHub publication or version change.
- 2026-11-20: Implemented bounded selected-font character-map and unembedded-face warnings across shared preflight and Python exports. Missing characters remain advisory, invalid assets still block, and native document fonts/layout remain unchanged. F03 advances from pending to partial, not complete; 15/44 checkpoints. Native reader, full Unicode/shaping/fallback and platform acceptance remain open. No GitHub publication or version bump.
- 2026-11-20: Added opt-in actual TTF/OpenType-CFF package proofs, pinned source/licence hashes and readable notices inside each EPUB. Three packages passed EPUBCheck with zero findings; 44 selected Phase 7/setup checks and 26 local portable checks pass. F02 remains partial because reader and real-font GUI/document-adapter acceptance are not done; 15/44 checkpoints, phase in progress. No production feature change, font installation, version bump or GitHub publication.
- 2026-11-04: Created the cross-check record from the existing source and recorded 3 November validation. Baseline feature checkpoints are verified locally; remaining functionality and final acceptance gates are still open. No new software feature was implemented or release published by this documentation step.
- 2026-11-04: Started F01/F02 with conservative font inspection and opt-in package-writer support. Both stay partial/unticked until end-to-end controls and verification are ready. No automatic font selection/embedding was added to existing exports.
- 2026-11-20: Added and locally verified the Fonts export controls, explicit permission/snapshots and shared preflight. Fixed the older workflow test's six-section assumption and verified all seven. F01/F02 remain partial/unticked: Python font options and real-font/reader verification still need work. No GitHub update, version bump or phase-completion declaration.
- 2026-11-20: Added strict per-call Python font options and summaries, preserving no-font/legacy calls. After complete 108/108 Mac and 26/26 local portable passes, F01 is verified/ticked: 15/44 checkpoints complete. All 66 workspace test functions are retained in bounded partitions after a recorded aggregate timeout. F02 and real-font, reader, glyph-coverage and cross-platform acceptance remain open. Local only; Phase 7 is not complete.

## Phase-completion announcement

The assistant will explicitly announce “Phase 7 — EPUB is complete” only after all required checkpoints and final review are verified. Manual browser ticks cannot trigger that declaration. No background monitoring or GitHub publication is created by this document.
