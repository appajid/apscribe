# Phase 7: EPUB export

Current cross-check (4 November 2026): [clickable checklist](PHASE_7_EPUB_CHECKLIST.html)
and [readable task list](PHASE_7_EPUB_CHECKLIST.md). The authoritative verification
record is [PHASE_7_EPUB_CHECKLIST.json](PHASE_7_EPUB_CHECKLIST.json). Update its
stable item IDs, dated evidence and statuses after each implementation slice,
then run `node ci/render-epub-checklist.mjs`. Partial work stays unchecked;
browser review ticks do not certify software. Announce phase completion only
after all required checkpoints and final review are verified. The entries below
are chronological evidence, not a claim that their old temporary artifacts or
earlier completion summaries are current release acceptance.

## Current completion status — 29 October 2026

Local version 2.0.1 has limited reflowable export, not general document parity.
The latest content batch adds multiple configured column-header tiers (including
horizontal/vertical merges wholly within the header), forced line breaks,
native superscript/subscript combined with mapped emphasis/strong, and explicit
pixel-aligned crops from linked JPEGs as decoded-pixel PNG assets. Existing
reading order, navigation/chapter splitting, limited nested lists, paragraph
distances, image descriptions/decorative choices/captions and supported anchored
text tables remain available. The text/list batch also adds optional resolved text-appearance
CSS, standard bullet/local-number lists up to eight levels including mixed
branches, and opt-in authored list distances relative to parent items. These
additions do **not** close all reflowable gaps. Explicit native URI annotations
on unlinked text frames now become HTTP(S) or restricted simple-email links;
named anchors and bounded paragraph-text cross-references also survive within
and across exported chapters. Arbitrary text-range/image links and remaining
reference/note semantics are still pending. Core native footnotes and endnotes
now export with calls, rich text, backlinks and explicit reflowable placement.
Standard and single-symbol Unicode story/note bullets and local numbered lists can
nest up to eight levels; multi-character/private-use bullets and non-local note lists,
richer note content, reader interaction and accessibility verification remain open.
Notes can also begin directly with a supported local numbered list, without a
dummy introductory paragraph; note labels and list markers remain separate.
Safe frame-wide URI annotations on note frames now link each nonblank note-body
paragraph, including notes sharing a frame; list labels and return links stay
outside the external link. Selected-text note hyperlinks remain unsupported.
Registered user variables, document title/author and legacy variable text now
export as read-only text snapshots in stories, notes and table cells, retaining
the mark's text formatting. Print-page variables and running headers remain
unsupported. Publisher, description, rights and subject now inherit Document
Information and can be overridden or cleared for an individual EPUB export.

The export workflow now has categorized settings and a document reading-order
shortcut. The latest local slice adds saved, inheritable paragraph/character EPUB
semantics with explicit export-only overrides and an undoable Save Mappings
action; validation evidence and remaining limits are recorded under slice 69.
Slice 70 adds an export-only chapter split-depth control and shared content-file
plan; the existing default remains Heading 1. This is not yet an Articles-style
publication structure/include/group authoring panel.
Slice 71 adds an explicit precomposed PNG/JPEG cover, descriptive alternative
text, thumbnail preview and separate cover packaging/navigation. Automatic
first-page compositing and implicit exclusion of print artwork are not added.
Slice 72 fixes ordinary tabs in imported body stories: export retains U+0009
as styled EPUB whitespace and warns that print tab stops/leaders are not mapped.
Slice 73 adds session-level live preflight before export, with separate document/
print-profile and reflowable EPUB content modes; final output checks still run.
Slice 74 adds an idempotent footer report opener, red/green status dots and
structured page/object/character navigation for located EPUB diagnostics.
Slice 75 makes reading-order assignments undoable as one action, with no-op
detection and rank-only restoration that preserves unrelated item metadata.
Slice 76 adds explicit EPUB-only inclusion/exclusion of whole stories and
independent page objects, saved with reading order as one undoable edit.
Slice 77 presents the built-in paragraph default as Body Paragraph (Default),
with automatic EPUB Body behavior and no repeated mapping selection. Newly
authored Style Manager paragraph styles also start with the Body role.

Remaining implementation checklist:

- Permitted font embedding and remaining typography/CSS: arbitrary baseline
  shifts, full font features/variations, print tab stops/leaders, backgrounds/effects and print-grid
  equivalents are not mapped. Supported appearance requests local font families
  and approximated RGB text colour; readers may substitute/override them.
- Multi-character/font-specific bullets and custom number prefixes/suffixes,
  non-local counters/restart scopes, nesting
  beyond eight levels, alphabetic values beyond Z and Roman values beyond 3999.
  Stories and notes support explicit single-symbol Unicode bullets; arbitrary
  bullet strings, font-specific private-use glyphs and complex emoji sequences
  remain unsupported.
- Row-header authoring, richer cell contents/styles, table-wide paragraph styles,
  totals, standalone tables and explicit placement rules for floating content.
  Header spans crossing into the body remain invalid, not a target for guessing.
- General image crop/transform/effect and colour handling beyond the explicit
  pixel-aligned, rectangular, unrotated PNG/JPEG subset.
- Text-range/image hyperlinks, remaining internal-reference semantics (including
  a deliberate policy for print-page references), richer note content/authoring,
  broader publication metadata/cover and additional publication navigation.
  The four optional metadata fields and a selected precomposed cover are implemented;
  automatic first-page cover compositing, multiple
  creators/subjects with refinements, collections and richer navigation remain.
- Exhaustive deep-content preflight, in-app correction/validation UX, real-reader
  and screen-reader verification, and native Windows/Linux runtime tests.

Fixed-layout EPUB remains a separate track. No source is rasterized as a fallback
for unsupported text/tables. Unsupported cases continue to block or disclose
fidelity omissions explicitly. Work remains local; no phase-completion claim or
GitHub publication is made by this batch.

## Architecture checkpoint

The fork had no EPUB exporter or EPUB File-menu command before this phase. `ScribusDoc` exposes document metadata through `documentInfo()`, and text frames contain `StoryText` plus paragraph styles. Those structures support an eventual reading-order extractor, but canvas z-order and page position are **not** a reliable ebook reading order. Linked text frames, groups, inline objects, master-page material, and repeated frame views need explicit handling. PDF and print export are separate paths and remain unchanged.

Scribus already includes a ZIP writer in `scribus/third_party/zip`. Phase 7's first slice reuses it through `EpubExport::writeBook()` in `scribus/epubexport.*`. The writer accepts an explicitly ordered `Book` of plain paragraphs and headings; it does not inspect a Scribus document yet. This keeps serialization independent of layout while reading-order rules are designed and tested.

## First slice and verification

The writer produces a reflowable EPUB 3.3 package with an uncompressed, first-position `mimetype` entry; `META-INF/container.xml`; an OPF package with identifier, title, language, optional creator, modified timestamp, manifest and spine; one XHTML content document; and an XHTML navigation document linked to heading IDs. It escapes XML through Qt's stream writer, rejects invalid XML characters and heading levels, and refuses to overwrite an existing output. Temporary content and the incomplete archive stay in a staging directory beside the requested output until the archive is closed successfully.

`epubexporttests` checks archive entry names, stored `mimetype` ZIP header, XML well-formedness, metadata, heading order, Telugu and special-character round-tripping, bad inputs, missing output directories, and preservation of an existing file. The exporter is compiled into Scribus but has no UI action yet. A standalone synthetic book is not evidence that arbitrary `.sla` files can be exported faithfully.

The synthetic EPUB was also checked with the official EPUBCheck 5.4.0 release: **0 errors and 0 warnings** (the checker reports EPUB 3.4 rules). This validates the sample package, not the future Scribus-document extraction or accessibility of arbitrary books. The checker was downloaded into a temporary directory; no validator binary or proprietary sample was added to the repository.

## Remaining slices

The second slice adds a read-only `EpubDocument::extractSingleStory()` adapter and a separately tested `EpubReadingOrder` policy. It reads the shared story from the first frame of a linked chain exactly once, regardless of document item order, and turns paragraph separators into plain EPUB paragraphs. It reads normal document items rather than master-page items. It refuses to guess across multiple unlinked stories or broken links and refuses grouped, image, table, inline-object, mark, and unsupported control-character content. No File-menu action exposes this partial path yet. This is deliberately narrow: an arbitrary `.sla` still cannot be exported faithfully, and style semantics are not yet mapped.

The third slice adds `EpubDocument::extractStories()` with a caller-supplied order of chain-root text frames. Each root must be present exactly once; missing, duplicate, unknown, or non-root choices fail instead of falling back to canvas order. The existing single-story call still works. The selected pointers are immediate-use API input, not persistent document metadata or a UI control. Tests cover reordering, repeated frame views, incomplete selections, malformed chains, and empty stories. Groups, tables, images, and semantic styling remain unsupported.

The fourth slice stores a 1-based rank as an existing SLA page-item attribute on each story's first text frame. In the Properties Inspector's Attributes section, select a chain-root text frame and set **EPUB reading order**; zero is “Unassigned.” The control is disabled for non-text items, non-root frames, and master-page items. `EpubDocument::extractSavedOrder()` reads the saved ranks and requires all story roots to have unique, contiguous ranks from 1; one unranked story still works. A rank on a non-root frame, malformed value, or incomplete order is an error. Renaming a frame does not affect its rank, because the value belongs to the item, not its name. A save/reopen integration test checks the existing SLA attribute serialization and preservation of an unrelated attribute. This does not yet expose EPUB export, and the inspector currently edits one rank at a time rather than showing a whole-document reorder list.

The fifth slice adds **Manage…** beside the inspector rank. Its modal list shows every printable, normal-page text-chain root with page, name, and a short text preview. Complete saved ranks determine the initial order; otherwise the dialog says clearly that its starting list is only document item order. Move Up/Down changes the preview without changing the document. Only **Assign Displayed Order** writes complete, contiguous ranks; Cancel writes nothing. Batch assignment validates the exact current root set before any write, preserves unrelated attributes, clears stale EPUB ranks from frames that became non-roots, and marks the document changed once. Focused offscreen UI tests cover the starting order, incomplete-rank warning, move buttons, and explicit acceptance. This editor does not claim to order grouped, image, or table content.

The sixth slice traverses nested text-only groups to find linked story roots. It snapshots the item hierarchy, visits each page item only once even if it appears through repeated references, and rejects cycles or missing child references. Master-page and non-printing subtrees stay excluded. The whole-document editor includes grouped text roots, and batch assignment clears stale EPUB ranks on any grouped non-root frames. This does **not** export visual grouping or layout: all non-text content, including images, tables, path text, symbols, and shapes, is now rejected rather than silently omitted. Group child-list order never becomes ebook reading order; saved ranks or an explicit root list still decide story order.

The seventh slice exposes a read-only Scripter `epubReadingOrderPreflight()` query. It reports a stable status, failure detail, and ordered plain-text paragraphs from the current document's saved ranks; it never writes an EPUB or changes the document. The save/reopen integration test now runs this extractor on actual ordinary and nested-grouped `.sla` documents and checks their text order, not only attribute persistence. That test exposed and fixed a recursive snapshot bug: appending to a parent node while `snapshot()` grew the node vector could lose nested children. An actual shape is also checked to fail as unsupported content. This is **not** a complete EPUB preflight: styling, images, accessibility, and navigation are still outside this slice.

The eighth slice begins semantic style mapping. `epubReadingOrderPreflight({"ChapterTitle": 1, "BodyCopy": 0})` now accepts an explicit map from named paragraph styles to paragraphs (0) or heading levels 1–6. The underlying extractor produces heading/paragraph blocks in the saved story order, so the existing EPUB writer can render mapped headings and navigation when export is later exposed. Named styles without a mapping, invalid levels, lists, drop caps, and named character styles fail with a diagnostic rather than silently flattening. The preflight returns `headingLevels` alongside `paragraphs`. Unit tests check the semantic map; an in-app save/reopen fixture checks a real named style, and separate fixtures reject bullets and named character styles. This preserves semantic intent only, **not** visual styling such as font metrics, spacing, colour, local character formatting, or linked assets. There is still no File-menu EPUB export action.

The ninth slice adds explicit named-character-style mappings to `emphasis` and `strong`, for example `epubReadingOrderPreflight({}, {"Emphasis": "emphasis"})`. The document adapter preserves character-style boundaries, the reading-order model coalesces adjacent characters into inline runs, and the writer emits `<em>`/`<strong>` within paragraphs or headings. The preflight result includes `inlineRuns` for inspection. Unmapped named character styles still fail. Mixed-content XHTML is written without pretty-print whitespace, which would otherwise change spaces around inline tags. Unit tests verify mixed runs, XML escaping, and text/run consistency; a save/reopen integration fixture verifies an actual Scribus character style. Direct formatting, nested simultaneous styles, full font/CSS fidelity, lists, and drop caps remain outside this slice. Export is still not exposed in the File menu.

The tenth slice supports flat unordered lists using Scribus's standard bullet character. The adapter recognizes the paragraph's bullet style and skips only Scribus's generated bullet/number mark at the start of that paragraph; EPUB `<ul>` supplies the visual marker instead. The reading-order model marks each list item and starts a new list after intervening prose or a story boundary. The writer emits `<ul><li>…</li></ul>` with inline semantics intact. The read-only preflight reports `blockKinds` and `listStarts`. Unit tests cover list grouping, splitting, escaping, and malformed list metadata; a saved/reopened Scribus fixture verifies two consecutive bullet paragraphs become one list. Numbering, nested lists, custom bullets, and drop caps still fail explicitly. This remains a narrow semantic path, not a general document export command.

The eleventh slice adds flat local-block decimal numbering. Only level-zero `Type_1_2_3` styles with no prefix, a `.` suffix, a positive start value, and no custom restart/other-numbering behavior are admitted; the adapter still rejects global counters, other numeral formats, nested levels, and custom decorations. Scribus-generated number marks are omitted only at the start of a qualifying paragraph. The writer emits `<ol>` and a `start` attribute when the first number is not 1, and the preflight reports `ordered-item` plus `listStartNumbers` on list starts only. Unit tests cover grouping, breaks, non-default starts, and invalid metadata. A generated SLA save/reopen fixture verifies real local numbering starting at 3 and a nested-level rejection. This does not claim complete Scribus numbering parity or expose EPUB export in the File menu.

The twelfth slice admits level-zero local Roman styles (`Type_i_ii_iii` and `Type_I_II_III`) under the same prefix, suffix, and restart restrictions. The writer uses XHTML `<ol type="i">` or `<ol type="I">`, splits adjacent lists when the Roman style changes, and limits each Roman run to values 1–3999, where Scribus and XHTML counters agree. Preflight adds `listTypes`: `1`, `i`, or `I` only on the first item of each ordered list, empty elsewhere. Unit tests cover Roman output, style transitions, and the bound; a saved/reopened SLA fixture checks both Roman styles and rejects an overflowing run. Alphabetic and locale-specific numerals, nested numbering, custom punctuation, and visual CSS remain unsupported.

The thirteenth slice connects the read-only document extractor to the EPUB writer through Scripter's `exportEpubTextOnly(outputPath, identifier, title, language, [paragraphStyles, characterStyles, author])`. Callers provide absolute output paths, publication metadata, and explicit semantic style mappings. The command returns `status` and `detail`; it rejects unsupported document content before writing, and the writer refuses to replace an existing file. This intentionally narrow API does not appear in File > Export and does not claim preservation of visual styling, images, tables, or linked assets. The saved/reopened SLA integration fixture now exports a two-story publication, reads its XHTML and OPF from the resulting ZIP, and checks first-position stored `mimetype`, no-overwrite behavior, missing metadata, explicit heading and Roman mappings, and rejection of an actual shape. The Mac integration test exposed a missing symbol export from the executable to the Scripter plugin; `writeBook()` is now marked with `SCRIBUS_API` for shared-module linkage. EPUB source and header entries were added to the three checked-in MSVC project versions and their filters; the portable project-list check passes. Windows and Linux runtime tests remain pending.

An EPUB copied from that in-app two-story fixture passed the locally available EPUBCheck 5.4.0 release with zero errors and zero warnings (checked against its EPUB 3.4 rule set). This validates the limited text-only sample, not arbitrary Scribus documents or EPUB Accessibility 1.1 conformance.

The fourteenth slice makes the XHTML navigation document follow explicit heading levels instead of flattening every entry into one list. A deeper heading becomes a child of the preceding heading; moving back to the same or a shallower level closes only the necessary lists. Skipped levels do not create empty entries, and a document with no headings still links to the generated book title. A writer test checks exact link order, nested-list depth, skipped levels, and unwinding to a new top-level chapter. A saved/reopened SLA with separate chapter and section styles verifies the in-app Scripter export path, and that EPUB passed EPUBCheck 5.4.0 with zero errors and warnings. This improves the table of contents only; it does not split the one content file into chapter files or solve image/accessibility gaps.

The fifteenth slice splits reflowable content into XHTML spine files at each level-one heading after the first. The initial file retains any pre-chapter text and the first chapter heading, so content is not stranded outside the reading order. Every later top-level chapter starts `chapter-2.xhtml`, `chapter-3.xhtml`, and so on; global heading IDs stay stable, the OPF manifest/spine follows content order, and nested navigation links point to the correct file. Documents with zero or one level-one heading still produce `chapter.xhtml` only. Unit tests cover preface retention, three-chapter boundaries, spine order, and cross-file links. The saved/reopened chapter/section SLA fixture exercises the Scripter path with two spine files; its EPUB passed EPUBCheck 5.4.0 with zero errors and warnings. File splitting does not imply visual layout parity or support for images and tables.

The sixteenth slice supports flat local alphabetic lists when every value stays within A–Z or a–z (1–26). It maps Scribus's `Type_a_b_c` and `Type_A_B_C` formats to XHTML `<ol type="a">` and `<ol type="A">`, preserving the starting value and separating adjacent lists of different types. The 1–26 bound is deliberate: Scribus's sequence algorithm after Z does not match the standard HTML alphabetic counter in all cases, so longer runs still fail preflight instead of changing labels silently. Writer and reading-order tests cover case, transitions, and the bound; saved/reopened SLA fixtures exercise both variants and reject an overflowing run. Nested lists, custom punctuation, and locale-specific numbering remain unsupported.

The seventeenth slice gives each generated XHTML content file a descriptive `<title>` from its first heading. A file with no heading keeps the publication title; the navigation document and OPF also retain the publication title. This helps assistive technology identify the current content document after the previous slice split chapters across files. Unit tests cover escaped headings, preface-plus-chapter files, a first heading below level one, and no-heading fallback; the saved/reopened two-chapter SLA fixture checks both content titles. It does not infer missing chapter semantics or claim full EPUB accessibility conformance.

The eighteenth slice carries each Scribus paragraph's base text direction into XHTML. Right-to-left paragraphs, headings, and list items receive `dir="rtl"`; a list beginning with an RTL item also marks its container, and RTL heading entries in the navigation document receive the direction. LTR remains the XHTML default. The Scripter preflight adds a `directions` array so the result can be inspected before export. Writer and reading-order tests cover mixed directions and invalid metadata; a saved/reopened Hebrew-heading SLA fixture verifies the in-app extraction and exported chapter/navigation markup. This preserves paragraph base direction, not inline bidi isolation, page progression, or all typographic style properties.

The nineteenth slice begins presentation preservation separately from semantic headings: Scribus left, center, right, and justified paragraph alignment become classes in a packaged UTF-8 `styles.css`. The stylesheet is declared in the OPF manifest and linked by each chapter XHTML file. Physical left alignment is made explicit for RTL blocks so it is not reversed by the direction attribute. `epubReadingOrderPreflight()` now reports an `alignments` array. Unit tests cover all four alignments, invalid metadata, CSS packaging, and RTL interaction; a saved/reopened SLA fixture checks centered section text and confirms that Scribus's Extended alignment still fails preflight because its last-line behavior is not reproduced. Fonts, spacing, indents, colours, and arbitrary local formatting remain outside this slice.

The twentieth slice adds an explicit image-block contract to the EPUB package writer. A caller provides already-ordered image blocks, non-empty alt text, and in-memory PNG/JPEG assets; the writer decodes and validates every referenced asset, rejects mismatched media types, bad indices, unused assets, and inline runs on image blocks, then packages generated image names in the OPF manifest. Repeated image references share one asset; images may appear across split chapters. `<figure><img alt="…"></figure>` keeps each image in the supplied flow, and CSS limits its width to the reader viewport. Unit tests exercise both formats, reuse, escaping, corrupt assets, and no-overwrite behavior. This slice does **not** extract Scribus image frames, infer image reading order, or replace the current strict rejection of non-text document content. Decorative images with empty alt text, captions, crop fidelity, colour profiles, and complex anchored positioning need separate semantics and remain unsupported.

The twenty-first slice adds a read-only adapter from one actual, printable, normal-page linked image frame to the writer's `ImageAsset` and image `Block` types. It requires caller-supplied non-empty XML-safe alt text, an available file, and a decodable PNG or JPEG; unsupported frame types, embedded/inline images, and missing files fail explicitly. The Scripter `epubImageFramePreflight(frameName, altText)` exposes status, media type, and byte size without writing the document or an EPUB. An in-app test creates a linked PNG, checks rejection cases, saves/reopens the SLA, and repeats the preflight. This establishes a validated asset boundary only: mixed text/image ranking, persistent alt text, frame crop/colour fidelity, and the actual export command still reject or omit no content silently. The existing `exportEpubTextOnly` remains text-only.

The twenty-second slice stores EPUB image descriptions as a reserved SLA object attribute on normal-page image frames. The Attributes inspector shows **EPUB image description** only for a single selected image frame; editing it saves the value, and clearing it removes the attribute. The new Scripter `setEpubImageAltText(frameName, altText)` provides the same setter, while `epubImageFramePreflight(frameName)` now reads saved alt text when no override is supplied. Invalid XML text and whitespace-only descriptions are rejected; unrelated attributes are preserved. The in-app test checks assignment, invalid edits, missing alt text, clearing, PNG/JPEG preflight, and save/reopen persistence. This is metadata and preflight only: image frames are still rejected by `exportEpubTextOnly`, and mixed-content ordering, image transformation fidelity, and decorative-image semantics are not implemented.

The twenty-third slice adds a neutral mixed-order model, `EpubReadingOrder::extractMixedSavedOrder()`. It treats each linked text chain as one rankable unit and each independent image as one unit. A complete, unique, contiguous rank sequence places images between *whole* text stories; one sole unranked unit remains allowed. The result carries ordered blocks and image assets with stable image indices for the package writer. It rejects ranks on non-root text frames, gaps, duplicates, broken chains, empty/invalid alt text, and missing or unsupported image asset metadata. Model tests cover two stories around an image, two images, image-only content, and failure cases. This does not yet read image ranks from SLA, expose image ranking in the inspector, or enable mixed document export; the existing text-only path remains unchanged. The writer still performs final image-byte decoding and archive validation.

The twenty-fourth slice reuses the existing `scribus:epub-reading-order` SLA attribute for independent, printable image frames. A single selected image frame can now receive a rank through the Attributes inspector's **EPUB reading order** control, or through `setEpubImageReadingOrder(frameName, rank)`; zero removes it. `epubImageFramePreflight()` reports the saved rank. The old text-only **Manage…** action refuses to renumber text stories when a ranked image is present, avoiding accidental rank collisions until a unified editor exists. PNG/JPEG integration tests cover rank assignment, invalid types/values, unrelated-attribute preservation, clearing, and SLA save/reopen. This stores metadata only: it does not infer visual order, resolve rank conflicts automatically, or enable mixed-content export. Users must assign unique contiguous ranks manually for the forthcoming adapter.

The twenty-fifth slice connects the shared rank model to real SLA documents through `EpubDocument::extractMixedSavedOrder()` and a read-only Scripter `epubMixedReadingOrderPreflight()`. Hierarchy scanning now recognizes ordinary image frames while still rejecting unsupported shapes, tables, and malformed groups; the existing text-only adapter explicitly rejects images. The mixed adapter reads each linked text story once, validates each linked PNG/JPEG and saved alt text, and returns ordered text/image blocks plus image assets. Preflight reports block kinds, texts/alt text, image indices, and media types without writing an EPUB. An in-app test verifies text–image–text order across save/reopen, image-only content, rank gaps and collisions, missing alt text, shape rejection, and continued text-only strictness. Mixed-content export and a unified rank editor remain disabled; frame crops, visual geometry, and colour transformations are still not represented in the reflowable output.

The twenty-sixth slice adds a limited Scripter `exportEpubTextAndImages(outputPath, identifier, title, language, [paragraphStyles, characterStyles, author])` command. It exports the saved mixed order using linked PNG/JPEG files and saved image descriptions; it fails on unsupported or incomplete document content and does not overwrite an existing file. The earlier `exportEpubTextOnly()` command remains unchanged. A save/reopen in-app test inspects the EPUB's image bytes, manifest, XHTML sequence and alt text, and covers image-only output plus refusal cases. Successful mixed export reports a fidelity warning: it uses original linked image pixels, not Scribus frame cropping, scaling, geometry or colour adjustments. There is no File-menu export action or unified rank editor yet; a Scripter command is not a claim of general-purpose EPUB export.

The twenty-seventh slice makes **Manage…** a unified reading-order editor. It lists rankable text-chain roots and independent image frames together, including grouped items, with type, page, name, and a short text or saved-image-description preview. A complete shared rank sequence determines the initial order; otherwise the dialog explicitly warns that it starts in document item order. Only **Assign Displayed Order** writes ranks. Assignment rechecks the exact current item set before changing anything, preserves unrelated attributes, and clears stale EPUB ranks from text frames that ceased to be roots or images that ceased to be independent. Dialog tests cover mixed saved order, image labels, moving images, and incomplete-rank fallback. This editor assigns metadata; unsupported shapes/tables, missing image descriptions or links, and image-fidelity limits still cause preflight or export refusal.

The twenty-eighth slice exposes image-fidelity diagnostics through `epubMixedReadingOrderPreflight()["imageFidelityWarnings"]`. Every rankable image frame is identified by name and reports that frame geometry and Scribus colour management are not preserved when the original linked bytes are packaged. Non-default image offset, scale, rotation, flip, and image effects add specific categories. An in-app test changes a linked image offset, saves/reopens the SLA, and confirms the warning remains attached to the same frame; the mixed EPUB export bytes and status remain unchanged. The test also exposed a missing cross-module symbol export on the new shared rankable-item helper; that symbol is now exported for Scripter. These warnings are diagnostic, not a claim that frame transformations have been implemented or that every visual difference can be inferred from frame properties.

The twenty-ninth slice adds optional visible captions to linked image frames without conflating them with required accessibility alt text. **EPUB image caption** in the Attributes inspector and `setEpubImageCaption(frameName, caption)` save a separate SLA attribute; an empty value clears it, and malformed XML text is rejected. `epubImageFramePreflight()` reports the saved caption. The mixed extractor carries captions through the shared reading-order model, and the writer emits an escaped `<figcaption>` after `<img>` only when one is present. Unit tests cover caption propagation, escaping, absent captions, and invalid input; an in-app test verifies save/reopen, clearing, and EPUB XHTML. EPUBCheck accepts the resulting book without warnings. This does not implement styled captions, caption positioning, or decorative-image semantics.

1. Extend other numbered/nested-list semantics only where Scribus counters can be reproduced exactly, then define CSS preservation separately from heading structure. Continue failing on constructs not yet mapped.
2. Define explicit handling for image crops, scaling, colour, styled/positioned captions, and decorative images; continue accessibility checks on representative output.
3. Add an application export dialog and full preflight report only after document extraction is reliable; validate output with EPUBCheck and representative reading systems.
4. Treat fixed-layout EPUB as a separate later track, not a fallback for incomplete reflowable export.

The stable target is the W3C EPUB 3.3 Recommendation and EPUB Accessibility 1.1. EPUB 3.4 is currently a Candidate Recommendation; track it without changing the first slice's conformance target.

The thirtieth slice adds **File > Export > Export Limited EPUB…** for the existing reflowable text-and-linked-image exporter. Its in-app dialog collects publication metadata and an absolute destination, shows the document adapter's blocking preflight result and explicit image-fidelity warnings, and disables export when the document is unsupported or the destination already exists. It rechecks the document before writing. An unsaved document defaults to a new EPUB path in the user's home directory. The File-menu action follows the same enabled state as PDF export when there is no active document. The existing Scripter commands remain available.

A generated mixed-order sample was imported into Apple Books on macOS. The reader's accessibility tree exposed its heading, text before and after the image, image description, and caption in the expected reading order. The reader surface was not capturable for a reliable visual layout comparison, so this is a semantic reader check, not visual fidelity validation. Automated EPUB packaging and extraction tests remain separate. No Windows/Linux reader test was performed in this slice.

This is **not completion of Phase 7**. The dialog presents the first blocking extractor error, not a complete issue-by-issue report. Nested numbering and broader CSS fidelity, image crops/scaling/colour, decorative-image semantics, styled captions, inline images and tables, and fixed-layout EPUB are still unsupported. A separate fixed-layout track must produce selectable text, meaningful reading order, and accessible alternatives, rather than silently rasterizing pages; it needs its own preflight and reader matrix.

The thirty-first slice supports one nested level of Scribus's standard bullet (`•`) within a single text story. The model carries paragraph list depth; the writer keeps the parent `<li>` open around the child `<ul>`, then resumes the outer list. Scripter's text-only preflight exposes `listLevels` alongside its existing list diagnostics. An orphan child, depth beyond one, custom bullet, and nested numbering still fail preflight. Writer and reading-order tests cover the nested structure and rejection cases. A real SLA fixture applies separate outer/inner bullet styles, saves and reopens, then verifies the preflight depths and exported XHTML tree. EPUBCheck 5.4.0 reports zero errors and warnings for that book. Apple Books imports it and exposes the parent, child, and next-parent bullet text in its accessibility tree; the captured reading surface is blank, so visual indentation is not verified there. This does not add nested local counters, deeper lists, visual CSS parity, or a full preflight report.

The thirty-second slice carries resolved paragraph left/right indents, first-line indent, and before/after gaps into reflowable XHTML `style` attributes on paragraphs and headings. Values use points; for RTL blocks, physical left and right margins are swapped to match Scribus's layout handling. Non-finite or extreme values are rejected, and list items with non-default metrics still fail rather than applying paragraph CSS to the wrong list box. Model and writer tests cover propagation, RTL mapping, and rejection. A saved/reopened SLA fixture created with a named paragraph style checks the emitted CSS, and EPUBCheck 5.4.0 reports zero errors and warnings. This preserves selected declared measurements, not pixel-identical appearance: reader styles can override CSS, and fonts, line spacing, colour, tabs, list-specific spacing, and pagination remain outside this slice.

The thirty-third slice makes line-spacing loss explicit rather than adding rigid point-based CSS leading to reflowable text. Baseline-grid paragraphs now block extraction because the page grid is not represented in reflowable EPUB; invalid fixed leading also blocks. A read-only `lineSpacingWarnings` field appears in text-only and mixed Scripter preflight, the limited in-app export dialog shows the same warning, and successful Scripter export details disclose it. Warnings are summarized by the number of printable text stories with fixed leading instead of repeating every paragraph. Saved/reopened SLA fixtures verify that fixed leading warns but exports without `line-height`, while a baseline-grid style rejects export without creating a file. This is an accessibility-conscious limitation, not line-spacing parity: reader-selected text size and spacing remain in control. The rationale follows the [W3C EPUB 3.3 reflowable layout model](https://www.w3.org/TR/epub-33/) and [EPUB Accessibility mapping](https://www.w3.org/TR/epub-a11y-eaa-mapping/).

The thirty-fourth slice adds a read-only, structured preflight report for the limited mixed-content export. The in-app dialog now presents independent metadata, destination, reading-order, linked-image, and line-spacing findings together, with stable issue codes and error/warning severity. It disables export for any error and rechecks immediately before writing. `epubMixedReadingOrderPreflight()` exposes the same document issues as an `issues` list while keeping its existing status and warning fields. An integration fixture confirms that two missing image descriptions and a duplicate rank are all reported in one pass, and that ready content reports fidelity warnings without blocking. This does not yet exhaustively enumerate every deep story-extraction problem: the underlying extractor can still stop at its first unsupported text/content condition. No EPUB package bytes changed in this slice.

The thirty-fifth slice continues the structured report through the text-frame adapter. When separate stories contain unsupported text semantics, preflight now adds a `story-unsupported` error for each affected story, identified by frame name, even though the underlying extraction status still stops at its first failure. The mixed-content integration fixture checks two independently unsupported bullet-style stories in one report. The existing export remains fail-closed and no package bytes change. The report is still not exhaustive within an individual story: multiple errors in one story may collapse to its last adapter diagnostic, and a failed document hierarchy scan may prevent story inspection altogether.

The thirty-sixth slice adds paragraph locations to those story diagnostics. Unsupported paragraph styling is now reported at each affected paragraph, and distinct problems in the same paragraph can appear separately. Inline objects, unsupported marks, and control characters also receive a location when encountered. A regression fixture checks two unsupported paragraphs in one story plus a third in another, while export status stays fail-closed. The extractor still stops scanning an individual story after its first unsupported inline token, and a failed hierarchy scan can still prevent story inspection; this is not an exhaustive whole-document preflight.

The thirty-seventh slice lets the read-only preflight scan continue past unsupported inline tokens to report later problems in the same story. Normal extraction still stops at the first such token and remains fail-closed; no EPUB bytes or accepted-content rules change. A Scribus-generated fixture with multiple line-break control characters in two paragraphs verifies that preflight reports all three with their paragraph locations. Invalid bullet/number marks also continue during diagnostics. A failed hierarchy scan can still prevent text-story inspection, and this does not add support for inline images or tables.

The thirty-eighth slice records each unsupported printable page object found by the hierarchy scan as an `object-unsupported` error with its object name. A read-only preflight can now continue inspecting text stories after ordinary unsupported shapes are found, while the normal extractor still returns the hierarchy error before generating content. A fixture with two shapes and a separately unsupported text story confirms all three findings appear together and export creates no file. Missing or cyclic group references remain invalid-chain errors and still stop traversal, since continuing from a malformed hierarchy could misidentify or duplicate content. No EPUB package bytes change.

The thirty-ninth slice exposes explicit text-style semantics in the in-app limited EPUB export dialog. It lists only named paragraph and character styles actually used by printable text stories. Each paragraph style can be assigned Body or Heading 1–6; each character style can be assigned Emphasis or Strong. Unmapped styles remain blocking, with no guessing from style names. Changing a choice reruns preflight, and export rechecks with the chosen maps immediately before writing. A compact list appears directly in the dialog; long lists scroll. Scripter's mixed preflight also reports the used style names, and saved-document tests confirm unused style definitions are excluded and explicit mappings make styled content ready. A macOS visual check confirmed that the named style appears and the Unmapped state blocks export; accessibility automation could not operate the Qt combo box, so a manual click-through of all choices and Windows/Linux UI testing remain pending. This maps semantics, not full typography or CSS fidelity.

The fortieth slice makes decorative linked images an explicit author choice. A single image frame can be marked **Decorative image** in the Attributes inspector or with Scripter's `setEpubImageDecorative(frameName, True)`; the Boolean flag persists in SLA. The flag requires both the EPUB image description and visible caption to be absent, and while set it prevents either from being added. Preflight reports the flag and accepts an otherwise valid image with no description only when it is marked decorative. The limited reflowable exporter writes an empty `alt` and `role="presentation"` for that image, while ordinary images still require non-empty alt text. Core tests and an in-app save/reopen fixture cover an image-only publication, the emitted XHTML, invalid combinations, and returning to the ordinary missing-alt error after clearing the flag. This is a semantic choice, not automated detection of decorative content. Image crop/colour fidelity, styled captions, inline images and tables, and broader accessibility conformance remain pending.

The forty-first slice adds an opt-in **EPUB image width** control to the Attributes inspector and Scripter's `setEpubImageWidthPercent(frameName, widthPercent)`. Zero (Auto) removes the saved SLA override and leaves existing EPUB output unchanged; 1–100 sets the figure's width as a percentage of the reader's available content area. The image and its optional visible caption remain in the same figure. Preflight reports `widthPercent`, rejects malformed saved values, and the writer validates the range before adding figure CSS. Unit and save/reopen integration tests cover output, clearing, and invalid inputs. This is a reflowable display preference, not a conversion of Scribus's absolute frame dimensions, image crop, rotation, effects, or colour management. Those limitations remain visible in the fidelity warnings.

The forty-second slice adds an opt-in **Use image frame crop in EPUB** choice for linked PNG image frames, also available as Scripter's `setEpubUseImageFrameCrop(frameName, enabled)`. The choice persists in SLA. For a default rectangular frame with positive uniform scale, no rotation, flip, image clipping path, mask, or effects, preflight accepts only a viewport that lands exactly on integer source-pixel boundaries and is fully covered by the PNG. The extractor copies those pixels into a new PNG asset; it never resamples, substitutes a preview image, or silently crops a JPEG. Invalid geometry, unsupported transformations, and malformed saved crop flags block export with an explanation. Unselected frames retain their original linked bytes. A save/reopen integration fixture checks the exact 2×2 exported pixel values from a patterned 4×4 source, unchanged behavior when disabled, and rejection of rotated and JPEG crop requests. This is intentionally narrower than arbitrary Scribus frame rendering: fractional-pixel crops, nonrectangular frames, embedded image effects, colour management, page placement, and other frame appearance remain unsupported.

The forty-third slice lets authors align a visible EPUB image caption independently of its image. **EPUB caption alignment** in the Attributes inspector and Scripter's `setEpubImageCaptionAlignment(frameName, alignment)` offer left (default), center, right, and justify. The choice is stored in SLA only for a frame with a saved caption; clearing that caption also clears its alignment. A non-default choice adds an alignment class to `<figcaption>` using the stylesheet already packaged with each reflowable EPUB. Preflight rejects malformed saved alignment and the writer rejects alignment on a missing caption. Unit and saved-document tests cover XHTML output, persistence, clearing, and invalid combinations. This slice styles caption alignment only; full Scribus paragraph-style fidelity remains future work.

The forty-fourth slice adds an EPUB-specific relative caption text size. **EPUB caption size** in the Attributes inspector and Scripter's `setEpubImageCaptionSizePercent(frameName, sizePercent)` accept 0 (reader default) or 50–200%. The size is stored only on an image with a visible caption, survives SLA save/reopen, and clears with the caption. The reflowable writer adds a percentage `font-size` to `<figcaption>`; invalid or orphaned values block preflight/export. The generated image-book sample passed EPUBCheck 5.4.0 with zero errors and warnings. This does not alter the Scribus print layout or reproduce the caption's font family, colour, spacing, or placement. Reader overrides may still change its appearance.

The forty-fifth slice supports one nested level of local decimal numbering, preserving Apscribe's compound labels rather than silently reducing them to ordinary child ordinals. A parent starting at 3 with children starting at 2 exports as `3.`, `3.2.`, `3.3.`, `4.`, `4.2.`. The XHTML contains genuinely nested ordered lists; explicit visual compound labels are hidden from assistive technology to avoid duplicate marker announcements, while the child list retains its semantic role and configured start. Returning to a parent continues its counter, and descending under a new parent resets the child counter. Nested LTR content beneath an RTL parent receives an explicit direction override. Counter bounds are checked without integer overflow. Orphan children, deeper nesting, mixed numeral formats, custom prefix/suffix and unsupported restarts remain blocking; flat decimal/Roman/A–Z lists and existing bullets retain their prior scope.

Core model/writer tests and a new installed Scripter fixture compare exported labels with actual native number marks, check preflight, no-overwrite/no-output failures, and repeat after SLA save/reopen. Reading-order tests now participate in the portable test target; a local Mac portable run passed 21/21 tests. The generated sample passed EPUBCheck 5.4.0 with zero errors or warnings (the validator reports its current EPUB 3.4 rule set; the exporter still targets EPUB 3.3). Apple Books opened the synthetic sample and its accessibility text exposed the expected compound labels and content, but the captured reading surface was blank, so visual fidelity and screen-reader behaviour are not certified. Native Windows/Linux execution and the wider EPUB reader matrix remain pending. No GitHub update or release accompanies this local slice. Broader nested/mixed numbering, inline images and tables, full text/image styling and colour fidelity, full export-dialog/preflight UX validation, and fixed-layout EPUB remain unfinished.

The forty-sixth slice extends that single nested level to every combination of decimal, lower/upper Roman, and lower/upper alphabetic local numbering. Both the child list's semantic `type` and the visible compound label preserve its format (for example `III.b.`). Native local numbering resets when descending, after non-numbered text, or when the immediately preceding paragraph uses a different numeral format; the export now follows that rule even when returning from child to parent. A child-format change reopens only the child list under its current parent. No change is made to Apscribe's print-layout numbering rules. Configured-start changes inside a continuing run, custom markers, non-default restart scopes, mixed bullet/number nesting, deeper levels, alphabetic values beyond Z and Roman values beyond 3999 remain unsupported and fail preflight rather than silently changing labels.

The model/writer suites exercise all 25 supported parent/child combinations, a child-format switch, counter boundaries and default starts. The installed Scripter fixture checks actual native marks against generated XHTML for those 25 combinations plus three child-format transitions, repeats each after SLA save/reopen, verifies restart flags, and checks rejection/no-output and no-overwrite behaviour. Its XHTML walker follows the semantic list structure as well as checking explicit child labels. The mixed-format sample passed EPUBCheck 5.4.0 with zero errors or warnings; the local Mac portable suite passed 21/21 tests. A test-only XPath error in the expanded fixture was corrected before the successful run. No new reader visual/screen-reader verification or Windows/Linux runtime check was completed in this slice. Those gaps and the remaining image/table, styling, export-dialog and fixed-layout tracks remain open. Changes remain local, with no version bump, commit, push or release.

The forty-seventh slice adds linked PNG/JPEG images at true inline anchors to the mixed text/image reflowable path. Their position comes from their UTF-16 text-story token, not from geometric placement or a separate image rank. A neutral U+FFFC placeholder keeps text/style offsets aligned during extraction; the writer replaces it with an actual `img`, never a literal object marker. Existing alt-text, explicit decorative status, optional reader-area width and opt-in exact PNG crop metadata apply. Inline images may occur in paragraphs, semantic headings and supported lists; heading navigation/title text uses the image description rather than leaking an object token. Named character semantics continue around images. A decorative-only heading with no readable label is rejected. Independent ranked images and linked text stories keep their own order, and inline asset indices are rebased when those stories are combined. Repeated occurrences are preserved; asset deduplication is not claimed.

The existing mixed EPUB preflight/export path (and the in-app dialog that uses it) accepts these inline images. Each occurrence produces a structured `inline-image-fidelity` warning with its story, paragraph and image name. Print size, offsets, wrapping, colour/effects and general transforms are not reproduced; only explicitly supported exact PNG crops are applied. Inline captions are blocked rather than silently dropped or put into invalid paragraph markup. Floating/above-line anchors, tables, other inline object types, embedded image-file data and invalid/missing links or descriptions remain blocking. Text-only export continues to reject images. No persisted SLA attribute or anchor/layout behaviour changes. Mixed Scripter preflight's `texts` can contain internal U+FFFC image placeholders; those are not exported text, and its existing `imageIndices` remains -1 for a text block even if it contains inline images. Inline fidelity issues describe the occurrences.

Model/writer tests cover image positions and style runs, mixed-order asset rebasing, headings/navigation, lists, decorative images, invalid tokens/metadata and PNG/JPEG packaging. A new installed Scripter fixture covers an emoji/Telugu prefix, a linked-frame story, repeated cropped PNG anchors, a decorative JPEG, independent image/story ranks, exact asset bytes, SLA save/reopen, unchanged text/anchor options, no-overwrite, and rejection without output for missing alt/link, captions, above-line/floating anchors and tables. The generated sample passed EPUBCheck 5.4.0 with zero errors/warnings; the validator still reports its current EPUB 3.4 rules while the exporter targets EPUB 3.3. Apple Books opened the sample and exposed text and descriptive images in its accessibility tree, with the decorative image absent as an image entry. Its captured page surface remained blank, so this does not certify visual or screen-reader fidelity. The synthetic sample was added to Books without modifying existing library items. Native Windows/Linux and wider reader tests remain pending. No GitHub update accompanies this local slice.

The forty-eighth slice adds visible inline image captions and a bounded above-line image mapping. An inline image with a caption remains phrasing content: a `span` with `role="figure"` wraps the image and a styled caption span. `aria-labelledby` links each occurrence to its own unique caption ID. CSS groups the pair as an inline block and displays the caption beneath the image; this avoids invalid `figure` elements inside a paragraph. Existing caption alignment, relative caption size and image-width metadata apply. The image keeps its separate alt text, and caption text is not substituted into heading navigation. Decorative images still cannot have a caption.

An above-line image is exported as a normal `figure`/`figcaption` only when its token is the sole content of an ordinary body paragraph with default spacing/indents and no character semantics. Paragraph direction/alignment and the existing image/caption settings are retained. Mixed prose, headings, lists or custom paragraph spacing remain blocking rather than being split, flattened or silently renumbered. Floating/custom or invalid anchor modes, tables and other unsupported objects remain blocked. The conversion leaves anchor and print-layout data untouched. Story offsets continue to use the original token length even after its export block becomes alt text; a later inline image is explicitly covered by regression tests. Reader visual behaviour, screen-reader announcements and native Windows/Linux verification remain pending.

Verification on 22 October 2026 used a fresh Qt 6.11.2 Mac application/plugins build because the previous temporary build directory was absent. All 67 CTest tests passed, including the expanded saved-document caption/above-line fixtures, and all 21 portable tests passed locally on Mac. Both generated samples passed EPUBCheck 5.4.0 with zero errors or warnings (current validator rules report EPUB 3.4; export target remains EPUB 3.3). No new reader visual/UI or screen-reader check was completed in this slice. Source and test changes remain local and uncommitted; Phase 7 is not complete.

The forty-ninth slice adds a bounded semantic export path for anchored rectangular text tables. A table must be the sole token in an ordinary body paragraph with default spacing/indents and no character semantics, in inline or above-line mode. It becomes an XHTML `table` with explicit rows and cells, never a raster image. Cells retain plain text, paragraph boundaries, direction, physical alignment and authored spaces. Table RTL direction follows the configured native table style. A configured first header row becomes `thead` with `th scope="col"`; no headers are inferred from fonts, colour or cell text. An optional explicit `scribus:epub-table-caption` String object attribute becomes the table's `caption`, using the existing SLA object-attribute mechanism. It can be set before anchoring through the existing Attributes/Scripter object-attribute facilities; this slice adds no dedicated caption editor or Scripter signature.

The initial grid scope is unmerged cells, at most 100 columns, 1000 rows and 10000 cells, with zero or one configured header row and no total-row classification. Named paragraph/character semantics, lists, drop caps, grids, non-default paragraph spacing, marks, controls and nested cell objects remain blocking. Standalone page tables, mixed-prose anchors, headings/list anchors, floating/invalid modes and merged/complex tables remain unsupported. Table borders, fills, padding, typography and print dimensions are explicitly reported as omitted by a structured `table-fidelity` warning. This is semantic text-table export, not layout or accessibility-conformance certification. Original table/cell text, anchors and SLA structure are read-only; images after the table retain their text offsets and asset references. Native Windows/Linux and reader visual/screen-reader checks remain pending; Phase 7 remains incomplete and changes stay local.

Verification on 22 October 2026: the Mac application/plugins build succeeded, all 68 installed CTest tests passed (147.36 seconds), and all 21 portable tests passed locally on Mac. The generated table sample passed EPUBCheck 5.4.0 with zero errors/warnings (current validator rules report EPUB 3.4; exporter target remains EPUB 3.3). Apple Books visibly rendered the caption, bold first-row headers, RTL columns, Unicode cell text and separate cell paragraphs, followed by the later image on the next page. Its accessibility tree exposed the table text as a combined text entry rather than individual table/cell roles, so screen-reader table navigation and accessibility conformance are not certified. One synthetic sample was imported without changing existing Books library items. Native Windows/Linux and broader reader testing remain pending. No commit or GitHub update was made.

The fiftieth slice preserves merged body cells in those same isolated anchored text tables. Body cells can span rows, columns or a rectangular combination, including whole later rows. The writer emits `rowspan`/`colspan` once at the native merged cell's origin and omits the covered positions; it does not duplicate the visible origin text or expose dormant underlying cell text. The neutral model retains a dense grid with explicit empty covered positions. Shared validation rejects out-of-bounds or negative/partial-zero spans, holes, overlapping origins/rectangles and hidden payloads in covered positions. Native grid limits remain unchanged. Merged header cells, including merges crossing the header/body boundary, remain blocking because explicit header-association semantics have not been implemented. Ordinary first-row column headers, caption and RTL metadata are unchanged. This does not add rich cell styles, floating/standalone tables or print-layout fidelity, and does not modify native table geometry, layout or SLA persistence.

Core tests cover span markup and malformed coverage; the installed Scripter fixture now covers horizontal, vertical and rectangular body merges, whole-table headerless merges, inline/above-line modes, save/reopen, following-image offsets and rejection without output for merged/crossing headers. Source/test changes remain local; Phase 7 is not complete.

Verification on 25 October 2026: application/plugins build succeeded, all 68 Mac CTest tests passed (148.40 seconds), and all 21 portable tests passed locally on Mac (1.35 seconds). A final installed table/image/mixed-content rerun passed 4/4 including install (8.36 seconds), using distinct publication identifiers/titles for the reader samples. Row-span, rectangular-span and whole-table headerless samples passed EPUBCheck 5.4.0 with zero errors or warnings (current EPUB 3.4 rules; export target remains 3.3). Apple Books visibly rendered the row-span sample's single origin text, caption, column headers and other body-cell paragraphs, with the following image on the next page. Its accessibility tree still combined the table into one text entry, so screen-reader cell navigation is unverified. One new synthetic book was imported without changing existing library items. Native Windows/Linux runtime and broader reader/accessibility testing remain pending. No commit, push or release was made.

The fifty-first slice adds explicit named character-style semantics within supported table cells. It uses the existing character-style map to emit `em`/`strong` around text-only cell runs; it does not infer semantics from font weight, slant or style names. Unmapped styles fail preflight with the cell coordinates and style name and prevent output. The shared used-style discovery now includes visible native table-cell origins, so these names feed the existing in-app export mapping controls as well as Scripter's `usedCharacterStyles`. Unused definitions and dormant covered cells do not add choices. Named paragraph/table paragraph styles remain unsupported in cells and are not offered as newly mappable paragraph semantics by this slice.

The neutral cell-paragraph model keeps optional text-only runs, strictly checked for valid text/kinds and exact concatenation to the paragraph text. Paragraph boundaries, spaces, Unicode, direction/alignment, body-cell spans, captions and ordinary header semantics are retained. Runs cannot contain nested images or raw object tokens. Native text/styles/anchors and SLA format remain unchanged; mappings remain per-export choices, not newly persisted native styles. Broader typography, cell lists/spacing, merged headers, nested content and floating/standalone tables still need separate implementation. Full font/colour/CSS fidelity and accessibility conformance are not claimed. Changes remain local at app version 2.0.1; Phase 7 is incomplete.

Verification on 25 October 2026: app/plugins build succeeded, core tests passed 2/2, all 69 Mac CTest tests passed (158.86 seconds), and all 22 portable tests passed locally on Mac (1.40 seconds). The expanded installed fixture covers used/unused/covered styles, unmapped/partial-map no-output rejection, save/reopen, merged cells, Unicode, multiple cell paragraphs and unchanged native text/anchors. The styled sample passed EPUBCheck 5.4.0 with zero errors/warnings (current EPUB 3.4 rules; export target remains 3.3). Apple Books visibly rendered the mapped italic/bold text in the table; its accessibility tree still combined cell text into one entry, so screen-reader navigation remains unverified. One synthetic book was imported without changing existing library items. Native Windows/Linux runtime, broader readers and native mapping-control click-through remain pending; the shared dialog style-discovery path is tested through Scripter, not a new UI click test. No commit, push or release was made.

The fifty-second slice accepts a cell's effective named paragraph style only when explicitly mapped to Body (0) through the existing paragraph-style map. Shared discovery now includes these names from visible table-cell paragraphs, including empty and final paragraphs, so the in-app export choices and Scripter's `usedParagraphStyles` use the same data. Missing/partial mappings and Heading 1–6 choices block export with the cell coordinates and style name. This does not infer table headers from paragraph styles or add cell headings to navigation; header roles remain controlled by the native table header-row setting. A style shared between normal stories and cells must use Body globally in this limited path, or use separate native styles for different semantic roles.

Existing supported paragraph direction/alignment and character semantics remain intact. Body mapping does not bypass the limits on indents, paragraph spacing, grids, lists, drop caps, nested objects or merged headers, and does not promise native typography/CSS fidelity. Table-wide `ParagraphStyleName` defaults remain blocked separately. Covered-cell styles and unused definitions do not add required mappings. The adapter is read-only; native text/styles/anchors, SLA schema and the neutral model/writer are unchanged. Work stays local at 2.0.1 and Phase 7 remains incomplete.

Verification on 25 October 2026: application/plugins build succeeded, core tests passed 2/2, all 69 Mac CTest tests passed (160.18 seconds), and all 22 portable tests passed locally on Mac (1.65 seconds). Installed fixtures verify mapping discovery, empty/final paragraphs, save/reopen, retained alignment/character semantics, unchanged native text/anchors, the following image, no-overwrite, covered-cell exclusion, and no-output rejection of missing/Heading mappings or mapped indents/grids. The generated sample passed EPUBCheck 5.4.0 with zero errors or warnings (current EPUB 3.4 rules; export target remains 3.3). No new reader visual, screen-reader or native mapping-control click-through test was performed; native Windows/Linux runtime and broader reader/accessibility verification remain pending. No commit, push or release was made.

The fifty-third slice preserves bounded paragraph distances inside supported cells: left/right (start/end) indents, first-line indents including hanging values, and space before/after. It reuses the ordinary text-paragraph CSS formatter and finite-distance validation, swapping physical left/right margins for RTL paragraphs. Non-default values are written in points; default cell paragraphs receive no new inline spacing style. Each of the five distances must be finite and within -10000 to 10000 points inclusive, matching the existing ordinary-paragraph limits. This is preservation of authored distances, not a promise of suitable values for every reader/screen or exact print-layout fidelity. Readers may override CSS. Native cell padding, font appearance, borders/fills and overall print dimensions remain omitted and disclosed in the updated table-fidelity warning. Fixed leading still uses the reader default; baseline grids, lists, drop caps, merged headers and nested/floating/standalone content remain unsupported.

The neutral cell paragraph carries those metrics, while the adapter reads effective native style values without changing text, styles, anchors, layout or SLA schema. Existing Body mappings, emphasis, alignment, paragraph boundaries, captions and body-cell spans remain supported. Tests cover both directions, empty/final paragraphs, negative first-line indents, spacing plus character semantics, no-overwrite, exact following-image bytes, SLA save/reopen and merged origins. Core tests reject NaN, infinity and out-of-range values for each distance without output, and retain boundary/default cases. Ordinary text/list validation remains unchanged.

Verification on 26 October 2026: Mac application/plugins build and follow-up build passed; core tests passed 2/2 (1.48 seconds), all 69 Mac CTest tests passed (155.71 seconds), and all 22 portable tests passed locally on Mac (1.31 seconds). The focused installed run passed 5/5 including install (13.36 seconds). Both generated samples passed EPUBCheck 5.4.0 with zero errors/warnings/fatal/informational messages (current EPUB 3.4 rules; exporter target remains 3.3). Apple Books visibly rendered the RTL spacing sample's cell text, caption, emphasis and separated columns, with the following image on the next page. Exact CSS distances were not measured, and the accessibility tree still combined cell text into one entry; this is not screen-reader navigation or cross-reader fidelity certification. One synthetic book was imported without changing existing library items. Native Windows/Linux runtime and broader reader/accessibility verification remain pending. Version stays 2.0.1; no commit, push or release was made.

The fifty-fourth slice supports horizontal merges in the single configured column-header row of an otherwise supported anchored text table. Each visible header in such a table receives a unique ID; every body-cell origin lists the applicable IDs in its `headers` attribute, once per header even when that cell spans several columns in the same group. A cell spanning different header groups references each group. IDs include the global block position so multiple tables, including tables in different chapter files, do not collide. Logical associations are the same for LTR and RTL tables. Unmerged headers retain `scope="col"`; merged headers use the explicit associations without inventing a column-group scope. Ordinary unmerged-header and headerless tables keep their previous markup.

The implementation follows the explicit ID/headers association mechanism described by [W3C WAI](https://www.w3.org/WAI/tutorials/tables/multi-level/) and the [HTML table model](https://html.spec.whatwg.org/multipage/tables.html#attr-tdth-headers). It implements only a single header tier, not the multi-level examples in that guidance. When a header merge activates explicit associations, all visible header origins must have non-whitespace text; blank group or adjacent header labels fail preflight/export without creating output. More than one configured header row and any header merge crossing into the body remain blocked. Headers are still configured in the native table style, never inferred from paragraph styles, type size or visual formatting. Existing grid bounds, covered-position validation, cell mappings/spacing, captions and body spans remain unchanged. Native text, table geometry, anchors and SLA schema remain read-only. This does not add row-header roles, broader CSS/layout fidelity, nested/floating tables or accessibility-conformance certification.

Verification on 26 October 2026: Mac application/plugins build and final no-op build passed; core tests passed 2/2 (1.30 seconds), all 69 Mac CTest tests passed (154.09 seconds), all 22 portable tests passed locally on Mac (1.31 seconds), and the focused installed run passed 5/5 including install (13.64 seconds). Tests include multi-table/chapter ID uniqueness, RTL/LTR, body spans across header groups, duplicate-reference suppression, blank-label rejection, native save/reopen, no-overwrite and unchanged native content/anchors. Both merged-header samples passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (current EPUB 3.4 rules; exporter target remains 3.3). Apple Books visibly rendered the RTL sample's merged header once, caption and body cells, with the following image on the next page. Its accessibility tree still combined table text into one entry; screen-reader cell/header announcements are not verified. One synthetic book was added without modifying existing library items. Native Windows/Linux runtime and other reader/accessibility testing remain pending. Version remains 2.0.1; Phase 7 is incomplete and no commit, push, CI dispatch or release was made.

The fifty-fifth slice is a reflowable content batch. Tables accept multiple
explicitly configured leading column-header rows within the existing bounded
grid. Header merges may span columns and/or rows only inside that header area.
Every complex header gets an origin-based unique ID; lower-tier headers reference
overlapping earlier tiers, and each body origin references all applicable tiers,
deduplicated in stable order. Associations never point to the same header or a
later tier. RTL uses the same logical grid. Header labels remain required in this
explicit path, and ordinary single unmerged headers keep their previous markup.
This follows the [W3C ID/headers mechanism](https://www.w3.org/WAI/tutorials/tables/multi-level/)
without inferring row headers, totals or header roles from typography. Validation
rejects a header/body-crossing merge, invalid header counts, holes/overlaps,
covered payloads and blank visible header labels. Duplicate suppression uses a
set to avoid quadratic searches in long header chains.

Native U+2028 forced line breaks now become XHTML `br` elements inside ordinary
text, headings, supported lists, cells and visible captions. They do not split
paragraphs or restart a list. Consecutive/trailing breaks are retained, named
character runs remain intact, and heading/navigation labels use spaces instead
of raw line separators. Paragraph separators still form separate paragraphs;
column/frame breaks, unsupported marks and unrelated controls remain rejected.

Resolved native superscript/subscript effects are carried separately from the
existing paragraph/character semantic maps. Text runs become `sup`/`sub`, nested
inside mapped `em`/`strong` when present, in normal stories and table cells.
Normal-position text keeps its old markup. Invalid position enums, mismatched
position snapshots, simultaneous super/sub effects and shifted anchored objects
are rejected. This preserves the authored script choice using reader typography,
not native custom script scaling, baseline offsets, font appearance or general
CSS parity. Existing Scripter `inlineRuns` tuples still describe kind/text, not
the additional position dimension; their signature is unchanged.

The explicit pixel-aligned frame-crop path now also accepts linked JPEGs under
the same rectangular/unrotated/unflipped, uniform positive scale, fully covered
integer-source-pixel viewport and size bounds. A genuine crop is encoded as PNG
with the matching asset media type/extension. JPEG samples preserve decoded Qt
pixels without a second JPEG compression, not original JPEG byte identity or
Scribus colour-management results. Cropping off restores exact original file
bytes; a full-image viewport need not re-encode the source. Fractional viewports,
rotations, masks, clipping paths, effects and general colour transformations are
still blocked or explicitly disclosed. No linked source, native geometry,
anchor, style or SLA schema is changed by export.

Verification on 26 October 2026: Mac application/plugins builds and the final
no-op build passed. The final focused run passed 10/10 (21.46 seconds), all 70
Mac CTest tests passed (161.07 seconds), and all 22 portable tests passed locally
on Mac (0.72 seconds). The workspace run includes exact decoded-pixel checks for
both PNG and JPEG crops. Version consistency and CRLF-aware diff whitespace
checks pass; existing deployment-target/linker, font-cache and offscreen warnings
remain. All ten fresh samples passed the official EPUBCheck 5.4.0 with zero
fatal/error/warning/info messages (current validator rules report EPUB 3.4;
exporter target remains 3.3). Samples/logs are in
`/private/tmp/apscribe-epub-content-reviewed-proof.v3kNGl`.

Apple Books exposed the text sample's heading, forced breaks, formula text,
list and cell text in its accessibility tree, but the captured reading page was
blank, so visual superscript/subscript fidelity was not certified. The RTL
multi-tier sample visibly rendered both header tiers, caption and body cells,
with the later image on page 2. Cell text was still a combined accessibility
entry; screen-reader header/cell navigation remains unverified. Two synthetic
books were added without modifying existing library items. Broader readers,
native Windows/Linux runtime and the remaining content checklist are pending.
Phase 7 and full reflowable content support remain incomplete. Version stays
2.0.1; no commit, push, CI dispatch or release publication was made.

The fifty-sixth slice extends text appearance and lists. The limited export
dialog has an unchecked-by-default **Preserve supported text appearance (CSS;
fonts not embedded)** option. It reads resolved font family, base size in points,
face bold/italic flags, RGB text colour including shade, tracking in em, underline,
strikethrough, all-caps and small-caps. These values become CSS spans inside the
existing explicit semantic roles; visual weight/slant and `em`/`strong` meaning
remain separate. Spans surround `sup`/`sub`, so their base size does not cancel
the reader's relative script scaling. Forced breaks and cell styling coexist.
Family strings are validated and CSS-escaped, colours must be canonical hex or
transparent, and numeric values must be finite and bounded. Reader overrides,
font substitution, colour differences and unsupported typography/effects are
disclosed; no font files are copied or embedded and print parity is not claimed.

Scripter's mixed preflight gains optional third Boolean `preserveTextAppearance`;
both export functions gain that Boolean after the existing optional author.
It defaults to false and rejects non-Booleans. Existing calls retain semantic
appearance. In-app toggling refreshes the same structured preflight warning.
The option is per-export, not a change to native text/styles or an SLA setting.

The list writer now uses a validated stack for eight levels (0–7), permitting
standard bullet/local-number mixtures and the existing decimal/Roman/A–Z formats.
Level jumps, orphan children, deeper nesting, malformed/overlong labels, invalid
starts, counter overflow and unsupported native formats/restarts still block.
Root and per-depth counters retain the native restart rules. Nested numbered
items preserve their native generated visual mark where present; mixed branches
require it rather than inventing a compound prefix from bullet ancestors.
Those labels are escaped plain text, never raw XHTML. The exporter does not
generate/update marks or alter print numbering. Supported all-number branches
can still derive their labels from validated counter metadata. Number labels
remain hidden from assistive technology to avoid duplicate semantic marker
announcements; screen-reader compound-label fidelity is not certified.

With the appearance option on, custom list paragraph distances are accepted.
List containers drop default browser padding and use inside markers. Item
left/right distances become physical margins relative to the parent item after
resolving each item's LTR/RTL direction; first-line and before/after distances
are retained. Default semantic export still rejects authored list distances.
Marker wrapping/alignment may differ from print. Compound-number marker CSS and
spacing share one valid style attribute with a declaration separator. Child
list direction follows its actual parent item, including a later RTL item in an
initially LTR list. Native text, style, anchor and SLA data remain read-only.

Verification on 26 October 2026: final Mac app/plugins build and no-op review
build passed; the focused run passed 9/9 (20.88 seconds). After the final
parent-direction correction, all 70 Mac CTest tests passed (162.00 seconds),
including workspace/UI tests (47.70 seconds); all 22 portable tests passed
locally on Mac (0.86 seconds). The modal UI test confirms initial-off, warning
refresh and unchanged text after Cancel. All seven samples generated by that
final full run passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages
(current EPUB 3.4 validator rules; exporter target remains 3.3). Proofs and
per-file validator logs are in
`/private/tmp/apscribe-epub-styled-lists-verified-proof.kB3T8G`.

Apple Books imported Reflowable Text Appearance with its own publication ID and
exposed the heading, formula, authored breaks, bullet and cell text in its
accessibility tree. The captured reading page was blank, so visual colour/font/
script fidelity is not certified. One synthetic book was added without modifying
existing library items. Other readers, screen-reader behaviour and native
Windows/Linux runtime remain pending. Existing deployment-target/linker,
sandbox font/charpalette and offscreen warnings remain. Version consistency and
CRLF-aware whitespace checks pass; no unrelated dirty work or GPL notices were
removed. No commit, push, CI dispatch or release was made. This is completion of
the bounded text/list batch, not all reflowable features or Phase 7.

The fifty-seventh slice preserves explicitly authored URI links on **unlinked
text frames**, including grouped frames with valid reading order. Existing native
URI annotations (also authored with `setURIAnnotation`) become one XHTML `a`
inside each non-empty paragraph, heading or list item. Blank paragraphs remain
unlinked; native print/PDF annotation geometry is not an EPUB text range.
Mapped emphasis, text appearance, script positions and hard breaks remain
inside the link; a parent list's link closes before a nested list starts.
Plain URL-looking text is not auto-linked. This works through the existing
in-app export/preflight and both Scripter export paths, without new native
document fields or changes to PDF output.

Only strict HTTP(S) targets with a host and a bounded simple ASCII `mailto`
address are accepted. Relative/internal targets, local files, scripts/data,
credentials, mail query headers/multiple recipients, malformed escapes,
literal spaces, control characters (including percent-encoded controls),
backslashes and overlong targets block export. URLs are fully encoded through
`QUrl` and XML attributes are escaped by the writer. No target is fetched,
checked for reachability or opened during export/testing. Additional annotation
actions also block rather than being silently discarded. The portable model and
writer independently validate link metadata. Native annotations with no target,
empty text, linked frames (root or continuation) or anchored objects cannot be
represented by this bounded whole-frame path and fail preflight. Ordinary
annotations/forms/page-coordinate links remain unsupported.

The structured `external-link` warning identifies the source frame and explains
paragraph mapping and reader/network/mail-client limitations. Export does not
alter the original text/annotation; existing SLA persistence stores the same
native annotation, and regression coverage checks save/reopen and both export
paths, no-overwrite, unsafe targets, additional actions and linked-frame
rejections. Internal anchors/cross-references/notes, arbitrary text-range links
and image links remain pending. Print page labels are not presented as ebook
page numbers. No reader activation or screen-reader behaviour is certified.

Implementation references: [W3C EPUB 3.3 XHTML requirements](https://www.w3.org/TR/epub-33/#sec-xhtml)
and [Qt QUrl strict parsing/encoding](https://doc.qt.io/qt-6/qurl.html).

Verification: Mac app/plugins rebuilt successfully after regenerating missing
Qt-generated UI headers in the existing temporary build tree; a no-op review
build also passed. All 71 Mac CTest tests passed (160.39 seconds), including
workspace/UI verification (44.76 seconds). All 22 portable C++17 tests passed
locally on Mac (6.75 seconds), using a freshly configured temporary tree because
the old tree no longer had its CMake cache. The focused EPUB run initially passed
12/12 (32.97 seconds); after two test-only assertions were tightened, the final
focused rerun also passed 12/12 (26.70 seconds).
The new synthetic link package from the full run passed EPUBCheck 5.4.0 with
zero fatal/error/warning/info messages (validator reports 3.4 rules; exporter
target remains 3.3). Proof:
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_links/external-links-epub-links-lnbj65or.epub`.
No reader was opened and no target activated; native Windows/Linux and broader
reader/accessibility verification remain pending. Version stays 2.0.1; no commit,
push, CI dispatch or release was made. This slice does not complete Phase 7.

The fifty-eighth slice adds named inline anchors and paragraph-text references.
Native `MARKAnchorType` marks become zero-text spans at their UTF-16 position;
native `MARK2MarkType` references using paragraph-text format become links with
current target paragraph text and the authored prefix/suffix. The target
paragraph is read live, without updating native mark caches. Reference-character
semantics, supported text CSS and script positions remain on the expanded text;
target typography and print pagination are not copied. Opaque user names are
never XHTML IDs: deterministic generated `epub-target-N` IDs and a publication-
wide chapter map resolve forward/backward and same-chapter links. Empty anchor
runs do not leak into heading/navigation labels or count as visible content.

Global validation handles independent ranked stories, linked-frame chains and
interleaved images without treating a destination in another story as missing.
Duplicate/missing exported targets, invalid names/offsets, surrogate-pair splits,
nested external/internal links, malformed metadata and anchor placement adjacent
to promoted image/table blocks are rejected. Anchors in ordinary list text are
supported, including before a native generated marker. Invisible anchors do not
require a character-style mapping. Per-character reference metadata is allocated
only for stories containing references; native story positions and styles are
not changed. Paragraph-level extraction preserves targets at paragraph/story
ends and adjacent targets at one text offset.

The source reference must resolve uniquely to an anchor in included text. Print-
page-number fields, item/page-coordinate references, excluded targets, recursive
display dependencies, target paragraphs containing objects/notes/variables/other
references, invalid text and excessive expansion fail with actionable preflight
errors. The supported bound is 4096 UTF-16 units for target paragraphs/resolved
labels and 1,000,000 expanded reference units per story. No print page number is
presented as a reflowable page number. The `internal-reference` warning explains
the mapping. Notes, arbitrary text-range links, image links and remaining
reference/metadata/navigation work are not completed by this slice.

The neutral/writer tests cover cross-story resolution, generated chapter hrefs,
opaque Unicode names, styled reference text, duplicate/missing targets, adjacent
anchors, paragraph/story ends and invalid/nested metadata. The new native
`epub_references` test exercises both export APIs (including appearance CSS),
forward/backward links, actual OPF spine order, linked stories, SLA reopen,
edited target text, unchanged source marks/text, no-overwrite, page/missing/
recursive-reference rejection and a same-chapter list target. Its first run
exposed a fixture assumption about ZIP entry order; the fixture now follows the
OPF spine rather than archive ordering. No source fallback was added for that
test mistake.

Apple Books imported one synthetic **Internal Paragraph References** book and
visibly rendered both chapters, Telugu labels, strong forward-reference text
and the backward-reference label. Keyboard page-turn navigation worked. Direct
link activation remains unverified: desktop coordinate control returned
`AXError.noValue`, and Tab did not expose a focused link. No settings or existing
library entries were changed; screen-reader operation, other readers and native
Windows/Linux runs remain pending.

Verification on 27 October 2026: Mac app/plugins and the no-op review build
passed. The final focused EPUB run passed 13/13 (28.46 seconds); all 72 Mac
CTest tests passed (163.42 seconds), including native references (2.24 seconds)
and workspace/UI verification (46.23 seconds). All 22 portable C++17 tests
passed locally on Mac (0.89 seconds). The full-run proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_references/internal-references-epub-references-s9gawy18.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (current 3.4
validator rules; exporter target remains 3.3). Version and CRLF-aware whitespace
checks pass. Existing deployment-target/linker, sandbox font/charpalette and
offscreen warnings remain. HEAD stays `96a2a32`, version 2.0.1; nothing was
staged, committed, pushed or published and no CI workflow was dispatched.

The fifty-ninth slice exports core native footnotes and endnotes. It reads live
text from validated note-frame spans, not the potentially stale serialized note
cache. Notes keep current labels (including style numbering/prefix/suffix and
restarts), multi-paragraph text, forced breaks, base direction/alignment,
bounded paragraph distances, mapped emphasis/strong and script positions, plus
supported appearance CSS when explicitly requested. Native superscript-on-call
is respected. Generated backlinks replace print note-label positioning; native
note-frame geometry, leading, rules and arbitrary note-mark appearance are not
print-parity features. Export does not update notes, caches, styles or layout.

Footnotes are appended to their referring exported chapter. Native endnotes are
collected in a final `notes.xhtml` spine resource and navigation entry; original
print section/story placement is not reproduced. Calls and return links use
deterministic generated IDs and retain exactly one caller per native note.
`note-placement` warnings identify each conversion and its reader/print limits.
The package contains the final endnotes resource, not merely its manifest entry.

Markup follows the current [EPUB note vocabulary](https://www.w3.org/TR/epub-ssv-11/#footnote)
and [DPUB-ARIA endnotes guidance](https://www.w3.org/TR/dpub-aria-1.1/#doc-endnotes):
calls use `noteref`/`doc-noteref`, chapter footnotes use `aside`/`doc-footnote`,
and the final `endnotes`/`doc-endnotes` section contains a real list. Its items
use the current `footnote` structural type, not deprecated singular `endnote`,
and do not redundantly carry `doc-footnote` roles. Backlinks use `doc-backlink`.
These annotations are not a screen-reader certification or a popup guarantee.

Printable note frames no longer masquerade as independent reading-order units.
Their text must belong to verified native notes referenced by included body
stories. Orphaned/duplicate/excluded calls or bodies, detached markers, ambiguous
membership, note-frame chains/ranks, empty text/labels, malformed metadata,
overlapping calls and nested link metadata block export. Empty frames without
notes may be ignored because they carry no content. Note bodies containing
objects, tables/images, nested notes, variables/anchors/references, headings,
lists, drop caps, grids or unsupported controls/leading remain unsupported and
are diagnosed rather than flattened. Named paragraph styles must explicitly map
to Body; named character styles need explicit semantics. Supported bounds are
1000 notes, 1000 paragraphs per note, 100,000 body UTF-16 units per note and
1,000,000 total body units. Calls need a materialized live body; no SAX fallback
is parsed to bypass missing layout data.

Unit/portable coverage verifies note-body/call consistency, rich text, resources,
spine/navigation and bidirectional href targets, missing/duplicate/orphan bodies,
call overlap and nested-link rejection. A native C++ fixture
tests deliberately stale caches, unchanged text/cache data after export, hidden
calls/bodies, controls, multiple footnotes in one physical frame, explicit native
save synchronization and SLA reopen. Its saved synthetic document feeds a
separate Scripter test exercising both public export APIs, optional appearance
CSS, all calls/backlinks, separate note spans, forced breaks, navigation and
no-overwrite. The first package test caught a missing endnotes ZIP entry; that
implementation omission was fixed and now has a direct regression assertion.

Apple Books visibly rendered the synthetic note calls and the final endnotes,
including live Telugu text, paragraph separation and forced breaks. Its popup
presentation hides footnote asides; the generated chapter-footnotes heading is
now hidden too, retaining the section's `aria-labelledby` relationship without
leaving an empty visible heading. The corrected sample was checked visually.
Popup and backlink activation remain unverified because individual link
accessibility IDs were transient. Two synthetic books were added to the library;
no existing entries, settings or user documents were changed. Screen-reader
operation, other readers and native Windows/Linux verification remain pending.

Final verification on 27 October 2026: all 74 Mac CTest tests passed (167.19
seconds), including workspace/UI verification (46.52 seconds). All 22 portable
C++17 tests passed locally on Mac (0.84 seconds), not on native Windows/Linux.
The final focused reader-fix run passed 4/4 (6.13 seconds). The full-run proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-97y53628.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (3.4 validator
rules; exporter target remains 3.3). This does not certify reader interaction or
accessibility. Version stays 2.0.1 and HEAD `96a2a32`; no staging, commit, push,
publication or CI dispatch occurred. Richer note content remains pending.

The sixtieth slice adds standard bulleted paragraphs inside native footnotes and
endnotes, including nested lists up to eight levels. Note-local list metadata is
separate from table-cell paragraphs. A list must start at level zero, descend
only one level at a time and contain nonblank items. An ordinary paragraph ends
the current list; a later list and each new note start independently. Malformed
hierarchies fail instead of receiving invented parent items. Native standard
U+2022 bullets are supported with or without one leading generated bullet mark;
misplaced/duplicate markers and numbered/custom lists remain unsupported.

XHTML uses real `ul`/`li` structures nested inside the appropriate note body,
not the endnotes collection's outer list. Each item retains paragraph direction,
alignment, rich runs, script positions and forced breaks. The appearance option
is required for custom list paragraph distances, consistent with body-story
lists; note-specific CSS keeps markers outside block paragraphs and avoids
default paragraph margins doubling list spacing. Print marker geometry is not
reproduced. The new mixed-content test exposed whitespace inserted by XML
pretty-printing in `notes.xhtml`; automatic formatting is now disabled there,
as it already was in chapters.

Native save preparation exposed an existing `StoryText::saxx()` crash when a
generated marker was serialized with no selected frame. LLDB located the null
selection dereference through `PageItem_NoteFrame::updateNotesText()`. Selection
filtering is now guarded while retaining its previous behavior when a selected
frame exists. Omitted generated markers also advance the pending text offset,
so an object placeholder cannot leak back into serialized text. Export itself
still does not synchronize note caches, change selection or mutate document
content. No SLA schema, PDF or application-version change was made.

Writer tests check both note kinds, exact rich mixed text, real list hierarchy,
siblings/restarts, eight-level bounds, empty/invalid items, appearance opt-in and
run consistency. Portable reading-order tests preserve note list metadata and
reject skipped parents. The native fixture now includes LTR/RTL nested bullets,
leading generated markers, ordinary text between lists, shared note frames,
malformed/custom/numbered-list rejection, explicit no-selection cache
synchronization and save/reopen. A fixture restoration initially left an
inherited indent behind because `applyStyle` merges properties; the test now
uses `setStyle` for full restoration. Both public export API tests verify that
lists remain separate from other notes and from the endnotes collection.

Final verification on 27 October 2026: app/plugins builds and the no-op review
build passed. All 74 Mac CTest tests passed (159.98 seconds), including native
notes (1.77 seconds), both public APIs (1.79 seconds) and workspace/UI verification
(46.69 seconds). All 22 portable C++17 tests passed locally on Mac (0.77 seconds).
The final generated proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-rk1eop9j.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (3.4 rules;
exporter target remains 3.3). Apple Books imported one additional synthetic
Footnotes and Endnotes book and visibly rendered the nested RTL endnote bullets,
siblings, paragraphs between lists, a later list, Telugu body text and forced
breaks. Existing entries and settings were not changed. A backlink attempt did
not demonstrate navigation; footnote popup activation, screen-reader operation,
other readers and native Windows/Linux runs remain unverified. Version and
CRLF-aware whitespace checks pass. Existing build/sandbox/offscreen warnings
remain. Version stays 2.0.1 and HEAD `96a2a32`; nothing was staged, committed,
pushed or published, and no CI workflow was dispatched.

The sixty-first slice adds native local numbered paragraphs to footnotes and
endnotes. Decimal, lower/upper Roman and lower/upper Latin-alphabetic styles
supported by the existing local-list policy are recognized. Complete live
generated labels are preserved as literal text, including configured starts,
compound labels such as `3.2.`, mixed formats and native resets. The exporter
does not simulate counters or restart them at note boundaries. Nested ordered
and bullet branches use real `ol`/`ul`/`li` structures within each note, with the
same eight-level/no-skipped-parent rules. Ordinary paragraphs end a list.

The ordered list's browser markers are suppressed; native labels are real text
inside the item paragraph, not CSS-generated content. This avoids replacing
compound labels with browser-local counters. Supported Latin/digit labels are
LTR-isolated with HTML `bdi` inside RTL paragraphs: a reader check caught punctuation
reordering before this isolation was added. The separator is outside the isolated
label so it separates the body on either visual side. Reader font/marker appearance, print geometry
and behavior when readers override authored CSS are not guaranteed. The
`note-numbering` preflight warning explains that labels are static exported text
and asks authors to refresh native numbering before export. This is not
screen-reader certification or automatic renumbering of an edited EPUB.

Numbered paragraphs require one leading live generated marker with a valid,
nonblank label of at most 512 UTF-16 units. Missing/empty/misplaced labels,
custom punctuation, non-local numbering, unsupported restart policies and
invalid structures block export. In particular, a numbered first note-body
paragraph for which the native engine has not generated a separate list mark
is still unsupported; no label is inferred from the note-call marker. Expanded
number labels and their separating spaces now count toward the existing
100,000-unit per-note and 1,000,000-unit publication body limits.

Save/reopen testing found that generated local number marks were omitted from
the native SAX cache, then left absent when note frames were rebuilt. An explicit
Update Document was insufficient because another rebuild could discard them.
`PageItem_NoteFrame::updateNotes()` now restores local numbers once after the
complete frame is rebuilt, using the existing native numbering engine. This is
native note maintenance, not an exporter mutation. Native local-number handling
also skips corrupt negative or over-1000 depths before indexing/expanding its
counter arrays. No SLA schema, PDF or application-version change is required.

Tests cover both note kinds, labels/escaping/bounds, rich mixed text, ordered/
bullet switches, nesting and missing-label rejection. Portable extraction
preserves full number labels. The native fixture includes all five supported
format families, compound decimal values, non-default starts, restarts, RTL and
shared note frames, unchanged source text/cache/mark strings after export,
custom/non-local/missing/empty-marker rejection and corrupt-depth safety.
Reopened SLA is exported without an extra Update Document in both public API
tests. A Python assertion initially assumed direct paragraph text; it now reads
the full text of appearance-styled spans, as the other rich-content checks do.

Reader QA imported three synthetic Footnotes and Endnotes entries (initial,
intermediate isolation, final HTML isolation). Apple Books visibly rendered
compound decimal, lower/upper Roman and lower/upper alphabetic labels, mixed
bullet branches, RTL content, resets, Telugu text and forced breaks. The final
sample corrected the initially reversed punctuation and glued label/body spacing.
Keyboard page turns worked. Existing library entries/settings/user documents
were not changed; no entries were deleted. Footnote popup/backlink activation,
screen-reader operation, other readers and native Windows/Linux remain unverified.

An intermediate CSS `unicode-bidi` rule failed EPUBCheck (`CSS-001`: the property
must not appear in an EPUB stylesheet). It was removed, not suppressed. The final
writer uses HTML `bdi dir="ltr"`; tests assert both the element and the absence
of the forbidden property. The corrected focused run passed 5/5 (5.60 seconds,
including installation). Its proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-37rvq7el.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (3.4 validator
rules; exporter target remains 3.3). Reader rendering is not accessibility or
interaction certification. No-op review build, version consistency and CRLF-aware
whitespace checks pass; local app version remains 2.0.1, HEAD `96a2a32`.

Final post-fix full Mac CTest run passed all 74 tests (158.68 seconds), including
native notes (1.76 seconds), public note APIs (1.70 seconds) and workspace/UI
verification (46.25 seconds). All 22 portable C++17 tests passed locally on Mac
(1.23 seconds), not natively on Windows/Linux. The final full-run proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-h3dz15kp.epub`
also passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages. Existing
deployment-target, offscreen and sandbox font/cache/charpalette warnings remain.
No files were staged or committed, no push/publication occurred and no CI
workflow was dispatched. Phase 7 and richer-note work are not declared complete.

The sixty-second slice closes the leading-numbered-note limitation described in
slice 61. Native note labels retain the first paragraph position, and a generated
list marker follows immediately after that note label. `updateLocalNums()` now
recognizes this prefix instead of treating the note label as a competing list
marker. A leading local numbered list starts from its own configured value in
each note, including separate notes sharing one physical frame. Missing or
duplicate live list markers still block EPUB export; the exporter never uses
the note-call number as a list number or manufactures a missing label.

The native layout marker-maintenance path now recognizes the position after a
paragraph-leading note label. It does not insert list markers before that label,
and can add/remove/change a generated marker when the first paragraph changes
between plain text, a standard bullet and local numbering. This preserves the
note marker's identity and pointer association. Regular text-frame paragraph
starts keep their existing behavior. The EPUB neutral model, package writer,
SLA schema, PDF exporter and application version did not need changes.

The synthetic native fixture now begins both footnote and endnote bodies with
`5.`, and puts another leading list (`5.`, `5.2.`, `6.`) in a second footnote
sharing the first frame. A final numbered paragraph in the preceding note makes
the independent restart check meaningful. Tests exercise actual text-frame
layout, assert that text was laid out, toggle the first paragraph through plain,
bullet and numbered forms, preserve the native note marker, repeat layout
without accumulating markers, reject missing/duplicate leading markers, and
save/reopen before exporting through both public APIs. Existing source-cache,
text/label snapshots, mixed formatting, RTL and rejection checks remain.

The initial toggle check did not reach marker maintenance: the synthetic note
frames overlapped and their default text wrap left the lower frame no layout
area. The fixture now disables wrap only on those test-owned overlapping frames,
updates their clip after sizing and checks that layout consumed text. No app
wrap behavior was changed to accommodate the fixture. This is native layout/
export regression coverage, not a mouse-driven editing or undo/redo certification.

Verification on 27 October 2026: app/plugins builds and the no-op review build
passed. Final focused CTest passed 5/5 (5.32 seconds, including installation);
all 74 Mac CTest tests passed (152.57 seconds), including native notes (1.68
seconds), both public APIs (1.79 seconds) and workspace/UI verification (45.16
seconds). All 22 portable C++17 regression tests passed locally on Mac (0.98
seconds); native Windows/Linux runtime remains unverified. The focused proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-5ubarm0l.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (3.4 rules;
exporter target stays 3.3). No new reader-library entries or settings were changed
in this slice. Popup/backlink activation, screen-reader behavior, other readers,
custom/non-local numbering and remaining richer note content are still pending.
Version remains 2.0.1, HEAD `96a2a32`; no staging, commits, pushes, publication or
CI dispatch. Existing deployment-target, sandbox font/cache/charpalette and
offscreen warnings remain.

The final full-run proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-brx1ro_w.epub`
also passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages. Its log
is `/private/tmp/apscribe-epub-note-leading-full-epubcheck.log`.

The sixty-third slice preserves explicit native URI annotations on note frames.
Note frames bypass ordinary story-frame annotation extraction, so their links
previously had no representation in the EPUB note model. A safe frame-wide URI
now applies to every nonblank body paragraph of every note in that physical
frame. It does not imply a selected-text range or automatic URL detection.
Rich text, hard breaks, direction, list hierarchy and native list labels remain
intact. List number labels and note return/backlinks stay outside external links;
blank paragraphs are not linked and anchors are never nested.

The existing HTTP(S)/restricted simple-mailto policy is reused. Scripts, forms,
files, credentials, mail headers, unsafe/control-bearing URIs and additional
annotation actions block export rather than silently disappearing. An annotated
empty note frame also blocks export because it has no body to map. Repeated
paragraph hrefs count toward the existing 100,000-unit per-note and 1,000,000-unit
aggregate limits. The `note-external-link` preflight warning explains frame-wide
scope, excluded labels/backlinks and reader/network/mail-client dependencies.
Export never contacts or verifies a destination.

Production changes are confined to `epubexport.h`, `epubexport.cpp` and
`epubdocument.cpp`. Existing URI-annotation authoring, SLA persistence and
Scripter APIs are reused; no schema, editing UI, PDF or version change is needed.
Writer tests cover styled RTL text, superscript/subscript machinery, hard breaks,
footnotes/endnotes, URI escaping, no nested links, blank paragraphs and bounded
href expansion. Portable reading-order tests preserve the URI and reject unsafe
targets. Native tests exercise shared-frame scope, invalid annotation types and
actions, empty-frame handling, source snapshots and save/reopen. Both public
export APIs check the resulting structure; the existing Scripter annotation API
also proves that an unsafe note URI fails preflight/export without creating an
archive, then restores the original safe URI.

Verification on 27 October 2026: app/plugins builds passed; focused CTest passed
5/5 (5.80 seconds, including installation), and all 74 Mac CTest tests passed
(160.18 seconds), including native notes (1.85 seconds), public note APIs (1.83
seconds) and workspace/UI verification (45.55 seconds). All 22 portable C++17
tests passed locally on Mac (1.48 seconds), not on native Windows/Linux. The
focused proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-bzmit15s.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (3.4 validator
rules; exporter target remains 3.3).

No fresh reader interaction/visual check was performed for this slice and no
reader-library entries/settings were changed. External-link activation,
footnote popup/backlink interaction, screen readers, other readers and native
Windows/Linux remain unverified. Selected-text links and richer note content
remain pending; Phase 7 is not declared complete. GPL notices and unrelated
dirty work are preserved. Version remains 2.0.1, HEAD `96a2a32`; no staging,
commit, push, publication or CI dispatch.

The final full-run proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-m_h8comd.epub`
also passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages. No-op
review build, version consistency and CRLF-aware whitespace checks passed. Logs:
`/private/tmp/apscribe-epub-note-links-{full-epubcheck,review-build}.log`.

The sixty-fourth slice adds explicit single-symbol Unicode bullets in native
note bodies. A square, circle, star or supplementary-plane Unicode symbol can
now survive export instead of failing the standard-disc-only rule. The existing
native bullet style and generated marker are used, not a new authoring field.
The generated marker must match the configured symbol; stale/missing markers
block export without triggering native layout or changing the source. Standard
round bullets retain their previous reader-disc behavior. Main-story and table
bullet support is unchanged by this note-specific slice.

`NoteParagraph::bulletLabel` carries a bounded optional symbol independently of
numbered-list labels and body text. The validator permits one Unicode scalar
in punctuation/symbol categories, including supplementary-plane symbols, but
rejects words/digits, whitespace, controls, bidi formatting, combining marks,
private-use/unassigned characters, multi-scalar strings/emoji sequences,
object/replacement characters and the blank Braille cell. Explicit bullet labels
also count toward the existing note expansion budgets and are invalid on plain
or numbered paragraphs. This is Unicode text preservation, not font embedding
or a promise of the original font's glyph shape.

The XHTML still uses semantic nested `ul`/`li` lists. Only custom-symbol items
suppress the browser's disc, so a standard-disc sibling keeps its native list
marker. Each explicit symbol is a `bdi dir="ltr"` label followed by a separator
outside the isolate and outside any body link. Rich styles, hard breaks, RTL,
mixed ordered/unordered nesting and ordinary-paragraph list boundaries stay
intact. The `note-bullet-symbol` preflight warning discloses reader-font
substitution and omitted print-marker positioning. Return/backlinks and native
note-call labels remain separate.

Writer and portable tests cover explicit symbols, standard siblings, nesting,
RTL and rich text, linked bodies, invalid symbols and conflicting metadata.
The native fixture includes square and supplementary-plane bullets in both
footnotes and endnotes, checks leading custom bullets immediately after a note
prefix through actual layout, rejects stale/missing markers, and verifies
save/reopen. Both public export APIs check the generated labels/list structure,
link isolation and warnings. Existing read-only text/cache/label snapshots and
unsafe-link tests remain in place. No native editing, SLA schema, Scripter API,
PDF or version implementation changes were needed.

App/plugins and no-op review builds passed. After the final symbol guards,
focused CTest passed 5/5 (6.02 seconds including installation); all 22 portable
C++17 tests passed locally on Mac (1.11 seconds). The focused proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-1dxg_hua.epub`
is the final-guard regression sample. No new reader-library entries or settings
were changed. Reader glyph fidelity, marker announcements/interaction, screen
readers, other readers and native Windows/Linux runtime are still unverified.
Phase 7 is not declared complete. Version remains 2.0.1, HEAD `96a2a32`; no
staging, commit, push, publication or CI dispatch.

Final slice-64 regression: all 74 Mac CTest tests passed (161.44 seconds),
including native notes (1.92 seconds), both public APIs (1.86 seconds) and
workspace/UI verification (46.03 seconds). Both the final focused proof above
and the full-run proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-_glm4l2n.epub`
passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (3.4 validator
rules; exporter target remains 3.3). Version consistency and CRLF-aware whitespace
checks pass. Existing deployment-target, offscreen and sandbox font/cache/
charpalette warnings remain. No new reader rendering/interaction check was
performed. Final logs are recorded in `ci/README.md`.

The sixty-fifth slice adds read-only variable-text expansion across stories,
native note bodies and supported anchored table cells. Registered user-defined
variables and built-in document title/author are resolved from the document,
not a mark's potentially stale cached string. Legacy variable-text marks with
no registry ID use their explicitly authored current text. Missing/unknown IDs,
unrecognized variable types, filename/date fields, print page/count fields and
running headers still reject export; there is no fallback to stale text or
layout-sensitive resolution. No variables are evaluated as code or URLs.

Each expansion inherits the native mark's semantic character mapping,
superscript/subscript and optional appearance CSS. Empty values omit their token
without creating empty styled runs. U+2028 forced breaks become `br`; paragraph
separators, controls, object tokens and malformed Unicode are rejected. One value
is bounded at 4096 UTF-16 units, with at most 10,000 occurrences and 1,000,000
expanded units publication-wide across notes, table cells and stories. Empty
values count toward the occurrence limit. Existing per-note/list bounds apply
after expansion. Preflight reports `variable-text-snapshot`: values are static
inside the EPUB, and the native source/cache is not refreshed or changed.

This batch exposed a native persistence defect: `StoryText::saxx()` emitted a
mark before applying that token's changed character style. Styled variable marks
at the end of a note therefore lost their own superscript/subscript span on
save/reopen. The mark serialization branch now writes the correct span before
the mark, without changing the generated-marker omission rules or rewriting
ordinary text/special-character handling. The native fixture checks the live
formatted value and its style after actual SLA save/reopen, as well as stale
cache preservation before save preparation. The public tests also distinguish
the note-body paragraph from its separate return/backlink paragraph.

Native/public fixtures cover all three containers, live updates between exports,
empty values, Unicode and escaping, markup treated as text, forced breaks,
source snapshots, character mapping, external-link interaction, expansion bounds,
bad registry IDs/running headers/page fields and no-archive rejection. Both
public export APIs are covered. A text-only synthetic source is explicitly saved
before checking `getInfo()`, whose existing behavior returns an empty value for
an unnamed document; that unrelated API behavior was not changed.

The sixty-sixth slice adds optional publication publisher, description, rights
and subject fields. These serialize as plain-text Dublin Core elements in the
OPF, following [EPUB 3.3 optional metadata](https://www.w3.org/TR/epub-33/#sec-opf-dcmes-optional).
Description defaults to document comments; subject is one authored string, not
an inferred split of keywords. Rights are descriptive text, not verified license
permissions or DRM. Empty/whitespace-only fields are omitted. Publisher, rights
and subject are bounded at 4096 UTF-16 units each; description at 16,384. Invalid
Unicode, prohibited controls and object tokens block export rather than being
silently removed or truncated.

`Book::details` distinguishes inherited defaults from an explicitly empty set.
The writer remains independent of Scribus documents. Native extraction inherits
document information only when no explicit details were supplied. The export
dialog's **Publication details…** editor reviews those defaults without making
the main dialog taller; Cancel discards edits and OK applies them only to this
EPUB export. Invalid fields disable OK and produce a preflight error. Editing
does not modify or persist changes to Document Information.
Preflight's `publication-metadata` warning explicitly discloses included fields
and the default use of document comments, so authors can review or clear them
before sharing. Clearing all four fields removes that inclusion warning.

Both Scripter export APIs append a backward-compatible optional
`publicationDetails` dict after `preserveTextAppearance`; mixed preflight accepts
it as a fourth optional argument. Supported keys are `publisher`, `description`,
`rights` and `subject`. Omitted keys inherit source values, while explicit empty
strings clear fields for that export. Unknown keys, non-string data and invalid/
overlong text raise an error before writing. Mixed preflight now returns
`invalid-input` when content extraction succeeded but independent preflight
errors remain, rather than reporting a misleading `ready` status.

Writer tests check namespaced metadata, Unicode/XML round trips, optional-field
omission, bounds and no output for invalid input. Native tests verify inheritance,
explicit clearing, unchanged source information and structured metadata errors.
Both public APIs verify default/partial/cleared metadata and invalid inputs.
Offscreen UI tests exercise default values, Cancel, accepted edits retained within
the export dialog, invalid-field gating and source-document nonmutation. Covers,
advanced metadata/refinements and reader catalogue presentation remain pending.

Builds for both batches, the no-op review build, version consistency and the
CRLF-aware whitespace check passed. The combined focused run passed 11/11
(26.44 seconds, including installation). All 22 portable C++17 tests passed
locally on Mac (1.54 seconds); these are not native Windows/Linux runtime checks.
The focused mixed proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_variables/variables-epub-variables-bj_lr2fl.epub`
and text-only proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_variables/plain-epub-plain-variables-2qom_rh6.epub`
both passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (3.4
validator rules; exporter target remains 3.3). A broader Mac run passed 77/77
(171.78 seconds) before the final metadata-inclusion warning was added; the
final results including that warning are recorded below.

Only synthetic documents and isolated test preferences were used for automated
testing. The subsequent user-approved Books reader check is recorded below;
screen-reader behavior and native Windows/Linux runtime remain unverified.
GPL notices and unrelated dirty work are
preserved. Version remains 2.0.1, HEAD `96a2a32`; no staging, commits, push,
publication or CI dispatch. Phase 7 is not declared complete.

Final verification for slices 65–66: the metadata-disclosure focused run passed
6/6 (8.40 seconds), and the repeated complete Mac CTest suite passed 77/77
(171.47 seconds). Publication-dialog tests took 1.72 seconds, native variable/
persistence tests 2.65 seconds, public API tests 2.03 seconds and workspace/UI
verification 47.74 seconds. The final full-run mixed proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_variables/variables-epub-variables-di7_krlp.epub`
and text-only proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_variables/plain-epub-plain-variables-azxmys0c.epub`
both passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages. Final
no-op build, version consistency and CRLF-aware whitespace checks passed; HEAD
and the empty staging area are unchanged. Existing deployment-target, offscreen
and sandbox font/cache/charpalette warnings remain. This is package/native/API
verification, not reader interaction, accessibility or cross-platform runtime
certification.

### Apple Books follow-up — 28 October 2026 (local verification)

After explicit approval of possible iCloud library sync, imported the two
full-run variable proofs listed above and the custom-note proof
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_notes/notes-epub-notes-_glm4l2n.epub`.
Three additional synthetic library entries appeared. Books kept the mixed and
text-only variable proofs as separate entries despite their identical test
title and publication identifier; this observation is not an identity/deduping
guarantee for other readers. No existing book was edited or removed, reader
settings were not changed and external HTTP/mailto destinations were not opened.

Both variable books opened. The accessibility tree exposed the current user
value, document title/author, legacy value and table text in the mixed book, and
`Before Edition <two> & తెలుగు` followed by the forced break and `next after`
in the text-only book. The latter was exposed as a link, without activating it.
The mixed call was `1)`, matching the generated XHTML. Books showed the title
and **Unknown Author**, consistent with the deliberately omitted EPUB creator;
publisher, description, rights and subject were not independently verified in
the catalogue. The captured reading surfaces remained blank even after a
bounded reopen. Therefore these are opening/text-exposure checks, not visual
super/subscript, Telugu shaping, table layout or variable-note popup passes.
The flattened accessibility text repeated some content; package inspection
confirmed only one corresponding authored run, so no exporter duplication fix
was made on that evidence alone.

The custom-note book's Endnotes pages were visibly rendered. They showed the
square `▪` and supplementary `🔹` custom bullets, standard bullets, nested
decimal labels (`3.2.`, `3.3.`), Roman/alphabetic labels and the authored line
break. These synthetic note paragraphs are RTL: their list labels appeared at
the right of the text, with the compound labels internally LTR. This verifies
that bounded sample, not general bidirectional punctuation or glyph fidelity.
Activating the explicitly exposed internal `[7] ↩` link navigated from Endnotes
to the main paragraph containing `(3)`, `[7]` and `(4)`, with page 1 visibly
shown. The first click exposed a detailed link tree; the second activated the
`chapter.xhtml#epub-noteref-2` destination. External note-body links remained
untouched. Footnote-call activation could not be completed reliably: a native
coordinate action returned `AXError.noValue` and text/keyboard attempts did not
demonstrate a popup. Footnote popup/backlink interaction remains unverified.

Only this verification record changed in the follow-up; no production code was
changed and no new build/test-suite result is claimed. The 77/77 Mac, 22/22
local portable and EPUBCheck results above remain the automated baseline.
VoiceOver announcements, broader readers, native Windows/Linux and the remaining
Phase 7 content/fixed-layout work are still open. Version 2.0.1 and HEAD
`96a2a32` are unchanged; nothing staged, committed, pushed or published.

## Slice 67 — story Unicode bullets and zero-width-prefix regression (28 October 2026)

The unchanged mixed and text-only variable proof XHTML was extracted into an
isolated temporary directory and served on loopback only for a second rendering
check. Both visibly rendered in the in-app browser, including forced breaks,
escaped characters, Telugu, superscript/subscript and mixed table/note text.
The mixed footnote call and return link navigated to their respective local
fragment targets. This is browser XHTML behavior, **not** Books footnote-popup
certification. Resizing Books still gave blank captures; no exporter defect was
established by that symptom alone. No user book was edited or removed, appearance
preferences unchanged, no external HTTP/mailto destination opened.

Main stories now accept the same bounded single-Unicode-punctuation/symbol
bullets already supported in notes. `▪`, `*`, `<` and supplementary `🔹` are
examples; words/digits, invisible controls, private-use glyphs, replacement or
object tokens, variation sequences and multi-character markers remain invalid.
The neutral `Frame` optionally carries one `bulletSymbols` value per paragraph;
`Block::bulletLabel` carries the resolved symbol. Both the reading-order model
and package writer reject symbols on non-bullet blocks, invalid values and
mismatched metadata lengths. New fields are appended so existing aggregate
initializers retain their meaning. The shared validator is now named
`validBulletSymbol`; the note policy itself has not widened.

Native extraction requires an existing generated custom marker matching the
configured symbol, including after leading named anchors. It never lays out,
repairs or edits the source during export. Standard `•` still uses the reader's
marker. Custom symbols become escaped text in a `bdi dir="ltr"` before the body
runs, outside external links; only the custom item suppresses its reader disc.
Alignment classes coexist with the custom-marker class. Main unordered lists
now explicitly carry `role="list"`, including lists mixing standard and custom
items; nested/mixed list structure, RTL direction and opt-in authored list
distances remain in place. Mixed preflight/the in-app dialog report
`bullet-symbol` warnings about font substitution and print positioning. The
read-only text Scripter query exposes `bulletSymbols` (empty for standard/non-list
items); both existing export APIs use the new path without new arguments.

The save/reopen regression exposed a real native bug in
`PageItem_TextFrame::updateBulletsNum()`: leading zero-width anchor/index marks
were skipped, but the first visible content was no longer recognized as a bullet
paragraph start. Layout after reload therefore failed to recreate the generated
bullet. The narrow fix recognizes a bullet start after such a prefix; numbering
and note-prefix rules are not broadened. The native fixture verifies two leading
anchors, repeated layout without duplicate markers and a complete SLA round trip.
Missing/stale/misplaced markers still fail read-only EPUB extraction.

Writer tests cover escaping, supplementary symbols, nested strong text, RTL
alignment, external-link separation, standard-disc preservation, invalid values,
wrong block kinds and no overwrite. Reading-order tests cover propagation,
directions and malformed paragraph metadata. `epubCustomBullets()` checks native
layout, invalid symbols, current markers, source nonmutation and persistence;
`test_epub_bullets.py` exercises both public APIs, appearance CSS and another SLA
round trip. Retained reader proofs get unique identifiers/titles per API/run.
The initial shared-validator rename left two test references, caught by the
first build and corrected. A later appearance-test assertion assumed direct
paragraph text instead of styled spans; it now compares complete text content.

The focused final run passed 10/10 (19.89 seconds, install included), and the
portable C++17 suite passed 22/22 locally on Mac (1.31 seconds). These are not
native Windows/Linux runs. Both focused proofs passed EPUBCheck 5.4.0 with zero
fatal/error/warning/info messages (3.4 validator rules, exporter target 3.3):

- `/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_bullets/mixed-epub-story-bullets-9nw07hnp.epub`
- `/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_bullets/text-epub-story-bullets-9nw07hnp.epub`

One additional synthetic mixed proof was imported into Books under the prior
approval of possible iCloud sync. Books exposed the square/diamond/standard
bullets and some story text, but the reading capture was blank and its flattened
tree did not independently expose the RTL-star paragraph. All expected items,
including RTL star/Arabic text, were visibly rendered from the unchanged XHTML
in the browser. Neither observation certifies Books visual output, VoiceOver
announcements, general bidi shaping or full reader compatibility. Existing
books/settings and external targets were untouched.

Modified implementation/test files: `scribus/epubexport.h/.cpp`,
`scribus/epubreadingorder.h/.cpp`, `scribus/epubdocument.cpp`,
`scribus/pageitem_textframe.cpp`, `scribus/plugins/scriptplugin/cmdepub.h/.cpp`,
`scribus/tests/epubexporttests.cpp`, `scribus/tests/epubreadingordertests.cpp`,
`scribus/tests/testWorkspaceVerification.h/.cpp`, `scribus/tests/CMakeLists.txt`
and new `scribus/tests/scripts/test_epub_bullets.py`. Documentation:
`doc/phase7-epub.md`, `ci/README.md`. Existing unrelated dirty work and GPL notices
are preserved. Suggested later commits (not made): `EPUB: preserve single-symbol
Unicode bullets in stories` and `Text: retain bullets after leading zero-width
anchors`. Version remains 2.0.1; no staging, commit, push, CI or release.

The complete Mac CTest run passed **79/79** (174.95 seconds), including native
bullets 1.78 seconds, public bullets 1.84 seconds and workspace/UI 46.66 seconds.
This also exercises the existing note/list/anchor/undo/layout tests after the
native marker fix. The full run retained distinct proofs
`output-epub_bullets/{text,mixed}-epub-story-bullets-5w4yjfun.epub` under the native
build's `scribus/tests` directory. Existing deployment-target, offscreen and
sandbox font/cache/charpalette warnings remain; no platform warning was hidden.

Both full-run story-bullet proofs also passed EPUBCheck with zero messages.
After final review, the installed-app/unit smoke run passed 5/5 (5.78 seconds);
the final build was a no-op, scoped diff whitespace checks passed and the staging
area remained empty at HEAD `96a2a32`. The temporary diagnostic tab was closed
and its loopback server stopped; no service was left running by this check.
Final logs: `/private/tmp/apscribe-epub-story-bullets-{full-epubcheck,full-text-epubcheck,final-review-build,final-smoke,noop-build}.log`.

### Slice 68 — InDesign workflow study and categorized EPUB export

On 28 October 2026, studied Adobe's documented export workflow and the installed
InDesign 2026 interface, then made the first bounded workflow adaptation in
Apscribe. This is not feature parity or a claim that Phase 7 is complete.

Reference findings:

- Adobe distinguishes reflowable and fixed-layout publication, and organizes
  export settings into categories. Its options cover reading order, text,
  objects, image conversion, CSS, metadata and reader applications. See
  [EPUB export](https://helpx.adobe.com/indesign/desktop/save-export-and-publish/export-to-epub/export-to-epub.html)
  and [export options](https://helpx.adobe.com/ph_fil/indesign/desktop/save-export-and-publish/export-to-epub/epub-export-options.html).
- [Articles](https://helpx.adobe.com/indesign/desktop/save-export-and-publish/export-to-html-and-web/create-and-manage-articles.html)
  author inclusion and order independently of the printed page composition.
  [Style export tags](https://helpx.adobe.com/indesign/desktop/format-and-style-text/text-styles/map-styles-to-export-tags.html)
  attach export semantics to document styles rather than requiring every mapping
  to be recreated during each export. These were documentation findings, not
  tested Articles/style-authoring operations on the user's document.
- [Accessibility settings](https://helpx.adobe.com/indesign/desktop/save-export-and-publish/export-to-epub/epub-accessibility-features.html)
  and [support limitations](https://helpx.adobe.com/indesign/desktop/save-export-and-publish/export-to-epub/epub-export-support-limitations.html)
  must be considered separately from package validity. Apscribe must not infer
  accessibility certification merely from a successful export or validator run.

Direct observation used the user's open 33-page `Balabhiramam.indd`, with their
permission. The observed settings were EPUB 3.0, rasterized first-page cover,
page-layout content order, filename-based TOC, page navigation, no document
splitting, fixed CSS object sizing, 300 ppi conversion, local CSS overrides and
embeddable fonts enabled. Metadata title/creator were blank. These are the
observed document settings, not a claim about every InDesign default.

The first export reported 42 missing linked resources. After the user relinked
and saved, InDesign showed no preflight errors and the second export completed
without the missing-resource warning. Both packages passed EPUBCheck 5.4.0
with zero errors/warnings and two informational notices about obfuscated fonts
whose contents were not checked. This demonstrates why ZIP/schema validation
cannot certify source-asset completeness, rendering or shaping fidelity.

With explicit permission including possible iCloud sync, imported only the
relinked real-book proof into Apple Books. It showed the illustrated cover and
visibly rendered Telugu and English text. However, interior reading pages split
the large red cover background and oversized artwork into separate flowing
objects. The TOC had one main filename-based entry; navigation language was
`en-GB` despite Telugu content. These observations motivate deliberate sizing,
grouping, language and navigation decisions; copying these export settings would
not itself produce a satisfactory book. This was a bounded reader inspection,
not a whole-book, VoiceOver or general Indic/RTL certification. No external link
was activated and no existing Books item/settings were edited or removed.

Study artifacts are local:

- `/private/tmp/apscribe-indesign-epub-study-MhzZR6/Balabhiramam-reflowable-study.epub`
- `/private/tmp/apscribe-indesign-epub-study-MhzZR6/Balabhiramam-relinked-study.epub`
- `epubcheck.log` and `relinked-epubcheck.log` in the same directory.

The first save dialog interpreted an absolute filename as colon-separated text;
the generated proof was moved from the document directory into the intended
temporary directory, with no original overwritten. The second used a verified
temporary-folder destination and was subsequently moved within `/private/tmp`.
InDesign marks its source document dirty when export settings are accepted.
We did not save, close or revert the user's INDD; its in-memory dirty state after
the second export is not evidence of a source save by us. Private book content
has not been copied into this repository or GitHub.

Implemented locally:

- File > Export EPUB now has General, Text & Styles, Metadata and Preflight
  sections, with a persistent error/warning summary and Review Preflight action.
  Native Qt palette/layout is retained; no Adobe artwork or hardcoded theme
  colors were copied. Only supported reflowable export is offered, explicitly
  described as limited; no nonfunctional fixed-layout selector was added.
- General exposes the existing document reading-order editor. Cancelling that
  editor preserves ranks; accepting explicitly saves ranks and refreshes
  preflight. The UI warns that cancelling export does not undo that separate
  document-authoring action. This is not an Articles inclusion/grouping model.
- Existing style mappings, text appearance, metadata details, validation,
  no-overwrite behavior and final revalidation remain. Ordinary export-only
  edits/cancellation do not modify document metadata or source stories.
- Corrected the reading-order dialog's stale description of inline image/table
  support. Unsupported content still blocks rather than disappearing silently.

New `epubWorkflowDialog()` integration coverage checks category navigation,
retained values, blocked/ready status, nested reading-order cancel/accept,
explicit document changes surviving export cancellation, successful export and
source text/metadata preservation. A missing preferences fixture directory
caused the first focused run to fail; the CMake fixture setup was corrected.
The final focused run passed **4/4** (11.89 seconds, install included).
Portable tests passed **22/22** locally on Mac (0.24 seconds); this is not native
Windows/Linux verification. Native builds passed.

Next authored-workflow work, not implemented in this slice: persistent style
export mappings with SLA/undo/API coverage; an explicit include/group/order
model; responsive object/cover policies and meaningful chapter navigation;
accessible metadata/font policy and reader selection without silent cloud
imports. Fixed-layout remains a separate track with live-text and reader-fidelity
requirements. The study does not change the status of native INDD import.

Changed files for this slice: `scribus/scribus.cpp`,
`scribus/ui/epubreadingorderdialog.cpp`,
`scribus/tests/testWorkspaceVerification.h/.cpp`, `scribus/tests/CMakeLists.txt`,
`doc/phase7-epub.md` and `ci/README.md`. Suggested later commit:
`EPUB: organize export workflow and expose document reading order`.
No staging, commits, push, CI, release or version change; 2.0.1 remains local.

Final regression passed **80/80** on Mac (180.49 seconds), including the new
workflow test and the complete workspace/UI suite. Final build was a no-op.
Scoped whitespace checks passed; existing CRLF-related warnings in unrelated
dirty files were not normalized. Staging stayed empty at HEAD `96a2a32`.
Native Windows/Linux and a manual visual review of the new dialog are not
claimed by these offscreen Mac integration checks.

### Slice 69 — persistent style semantics and explicit export overrides

EPUB paragraph semantics are now export-only style attributes: `EpubHeadingLevel`
uses -1 for Unmapped, 0 for Body and 1-6 for headings. Character `EpubSemantic`
uses -1 for Unmapped, 1 for Emphasis and 2 for Strong. Both participate in the
existing style inheritance/copy/equivalence machinery; character semantics do
not break shaping. These are not arbitrary HTML tags, CSS class names, ARIA
roles or per-style chapter-split settings. Existing heading-1 chapter splitting
and heading navigation remain, rather than being newly implemented here.

The current SLA writer/reader persists only explicitly set attributes, preserving
inheritance. Files without the attributes retain unmapped named styles. Malformed
or out-of-range values are retained as invalid, not guessed as Body/Emphasis;
used unmapped/invalid named styles continue to block export. Opening and saving
with older applications that do not understand these attributes may discard them.

The document patch operation validates all names/values before changing either
namespace. It records only touched export attributes and their inherited flags
as one undo action; it does not snapshot/restore entire styles or change print
formatting. Unlisted styles survive, identical explicit assignments are no-ops,
and undo never resurrects deleted styles. A normal style-copy/rename retains
these attributes; references continue through the existing resource-renaming
path. This does not retrofit undo into unrelated legacy style-manager operations.

Style Manager application also preserves newer export metadata when applying an
older cached typography edit, following a pending rename back to its source where
necessary. Only export attributes are synchronized; pending font/spacing edits
are retained, not discarded through a full editor reload. Newly created/cloned
styles retain their copied semantics. A native regression covers both namespaces.

The categorized export dialog starts from saved effective values. Changing a
combo is export-only. `Save Style Mappings to Document` explicitly patches all
visible used-style choices and marks the document changed; cancelling export
does not undo that separate operation. Selecting Unmapped explicitly masks a
saved/inherited mapping for this export, and saving it stores the mask. Undoing
the Save action restores inheritance where applicable. Save/reopen persists
the metadata only after the user saves the SLA document.

All document extractors now use saved defaults, with supplied per-call entries
overlaid. Empty dictionaries inherit defaults; they are not a clear-all command.
The adapter remains read-only. Supported table-cell and note semantics use the
same resolved maps and retain their existing restrictions (for example, named
cell paragraphs still require Body). Two Scripter functions are added:

```python
scribus.setEpubStyleMappings({"Chapter": 1, "Body": 0}, {"Emphasis": "emphasis"})
saved = scribus.getEpubStyleMappings()
scribus.setEpubStyleMappings({"Chapter": None}, {})  # Explicitly Unmapped.
```

The setter patches existing names atomically and is undoable; it accepts `None`
only for explicit clears. The getter returns effective mapped defaults, including
inherited values, under `paragraphStyles` and `characterStyles`. Invalid/unmapped
values are omitted. Both existing preflight/export APIs inherit these defaults;
explicit per-call entries remain temporary and override only their named keys.

`epubStyleMappings()` exercises inheritance, clearing, no-op and atomic failure,
undo/redo, non-shaping metadata, unchanged native text/font size/leading,
temporary dialog edits versus explicit Save, normal rename, current SLA round
trip and malformed/legacy loads. `test_epub_style_mappings.py` exercises the public
setter/getter, invalid inputs, inherited defaults, temporary overrides, both
EPUB exporters, generated heading/strong markup, no-overwrite, explicit clear
round trips, restoration and no-document errors. Proofs are synthetic and local.

Changed implementation/test files: `scribus/styles/{paragraphstyle,charstyle}.attrdefs.cxx`,
`scribus/scribusdoc.h/.cpp`, `scribus/epubdocument.h/.cpp`, `scribus/scribus.cpp`,
`scribus/plugins/fileloader/scribus171format/scribus171format.cpp`,
`scribus/plugins/fileloader/scribus171format/scribus171format_save.cpp`,
`scribus/plugins/scriptplugin/cmdepub.h/.cpp`,
`scribus/plugins/scriptplugin/scriptplugin.cpp`,
`scribus/ui/smtextstyles.cpp`,
`scribus/tests/testWorkspaceVerification.h/.cpp`, `scribus/tests/CMakeLists.txt`
and new `scribus/tests/scripts/test_epub_style_mappings.py`.
Documentation: this file and `ci/README.md`. Suggested later commits:
`EPUB: persist inheritable style semantics with undo`,
`EPUB: expose saved mappings in export workflow and Scripter`, and
`Tests: verify EPUB style mapping persistence and overrides`.

No staging, commits, push, CI, release or version change. Unrelated dirty work
and GPL notices are preserved; local version remains 2.0.1. Broader publication
structure/include/group authoring, object/cover policies, font permissions,
accessibility metadata/verification and fixed layout remain pending.

Initial verification caught an overly permissive Python setter accepting numeric
-1; the public API now requires None for a clear, while numeric levels stay 0-6.
Focused tests passed **7/7** (9.15 seconds, install included) after repair and the
cached-editor integration. Portable tests passed **22/22** locally on Mac
(0.30 seconds); this is not native Windows/Linux verification. Both retained
synthetic EPUB proofs passed EPUBCheck 5.4.0 with zero fatals/errors/warnings/infos
(validator 3.4 rules; exporter target remains 3.3):
`output-epub_style_mappings/{text,mixed}-epub-style-mappings-s08ehysz.epub` under
the native build's `scribus/tests` directory. Native application/plugin builds
passed, with existing Homebrew deployment-target warnings unchanged.

Complete Mac regression passed **82/82** (186.60 seconds), including the full
workspace suite (50.03 seconds). A final assertion-only extension verifies that
mapping undo leaves later typography edits intact, including a subsequent cached
Style Manager Apply; rebuilt and reran focused tests **7/7** (8.86 seconds).
No production behavior changed after the full-suite run. The final installed
synthetic proofs use suffix `6oiu0zh8`. Scoped whitespace checks passed and
staging remained empty at HEAD `96a2a32`. These offscreen Mac checks do not claim
new native Windows/Linux execution, manual visual review or reader/assistive-
technology certification. The rebuilt test app remains at
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`.

### Slice 70 — configurable chapter boundaries and shared section plan

General > Split content at now offers Single content file, Heading 1 (the
unchanged default) and Headings 1–2 through 1–6. A nonzero depth splits at headings
up to that level, not only headings of that exact level. Leading content stays
with the first qualifying section, preserving the previous default behavior.
Consecutive headings do not create empty content files; no qualifying headings
still produces one content file. These export-only settings do not change the
SLA document, print pagination, style mappings or reading-order ranks. They are
not saved publication presets or per-style split flags.

Preflight now lists the planned content filenames, titles and block counts.
The shared `EpubExport::chapterOutline()` uses the same boundary/name/title logic
as the writer, so the UI does not independently guess the spine structure.
This is a content-file plan, not reader pagination or a rendered preview;
endnotes may add a separate `notes.xhtml`. Heading navigation stays semantic
even when all content is in one file. Internal targets, note calls/returns and
endnote backlinks are resolved against the configured final boundaries.

`Book::chapterSplitLevel` accepts integers 0–6 and defaults to 1. Invalid options
are rejected before output by the writer and document extractor; full preflight
also reports a structured `chapter-split` error. Unsupported content still blocks
export rather than being hidden by a successful-looking plan. The core outline
helper is for already-extracted content, not a replacement for validation.

Both Scripter preflight and both exporter functions accept an optional trailing
`chapterSplitLevel` argument. Preflight returns that choice and `chapters`, each
with `fileName`, `title`, zero-based `firstBlock` and `blockCount`. Per-call
integer validation rejects bools, out-of-range values and nonintegers. Existing
positional calls retain their meaning and Heading 1 behavior. For example:

```python
report = scribus.epubMixedReadingOrderPreflight({}, {}, False, {}, 2)
result = scribus.exportEpubTextAndImages(
    "/absolute/new-book.epub", "urn:example:book", "Book", "te",
    {}, {}, "Author", False, {}, 2)
```

Preflight APIs without publication metadata can have an empty fallback title for
an all-body section; export uses the supplied book title. Actual file names and
block ranges are independent of that title. Export-dialog preflight uses its
current publication fields, so its titles match those written.

New core tests cover all seven depths, Unicode/escaped titles, contiguous ranges,
actual files and manifest/navigation targets, leading content, consecutive
headings, no-heading/empty plans, invalid options/no output and no-overwrite.
Additional link/note checks resolve every generated internal fragment across
several depths, including single-file output and separate endnotes. The native
`epubChapterPlanning()` fixture checks live plan updates, all choices, cancellation,
unchanged document modified/text/mapping state, invalid preflight settings and
an actual export using the chosen depth. The new Python test independently
computes ranges and compares both preflight APIs with both exported packages at
every depth, validates navigation targets, rejects invalid values without files,
checks unsupported-content gating and verifies SLA reopening returns the default
split choice without losing saved style semantics.

Application/plugins build passed. Focused tests passed **9/9** (25.85 seconds,
install and note fixture included). Portable C++17 tests passed **22/22** locally
on Mac (0.39 seconds), not native Windows/Linux. No new reader, manual visual,
screen-reader or shaping certification is claimed. Proofs are synthetic/local;
no user book was edited or imported into a reader in this slice.

Changed files: `scribus/epubexport.h/.cpp`, `scribus/epubdocument.cpp`,
`scribus/scribus.cpp`, `scribus/plugins/scriptplugin/cmdepub.h/.cpp`,
`scribus/tests/epubexporttests.cpp`, `scribus/tests/testWorkspaceVerification.h/.cpp`,
`scribus/tests/CMakeLists.txt`, new `scribus/tests/scripts/test_epub_chapter_plan.py`,
`doc/phase7-epub.md` and `ci/README.md`. Suggested later commits:
`EPUB: configure chapter depth and share section planning`,
`EPUB: expose chapter planning in export workflow and Scripter`, and
`Tests: verify configured EPUB spines and link resolution`.
Unrelated dirty work and GPL notices remain intact. No staging, commit, push,
CI, release or version change; 2.0.1 stays local and Phase 7 remains incomplete.

All four retained focused proofs passed EPUBCheck 5.4.0 with zero fatal/error/
warning/info messages (validator 3.4 rules; exporter target remains 3.3):
`output-epub_chapter_plan/{text,mixed}-depth-{0,3}-epub-chapter-plan-exa8l_5i.epub`
under the native build's `scribus/tests` directory. Final build was a no-op;
scoped whitespace checks passed and staging remained empty at HEAD `96a2a32`.
Existing deployment-target/offscreen/cache warnings were not hidden.

Complete Mac regression passed **84/84** (189.51 seconds), including the full
workspace/UI suite (48.50 seconds), native chapter dialog (1.74 seconds) and
public chapter plan (2.07 seconds). The full run retained new synthetic proofs
with suffix `7n0rov9r`; all four also passed EPUBCheck with zero messages.
The rebuilt test app is installed at
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`. Manual visual/reader
review and native Windows/Linux runtime validation remain separate open checks.

### Slice 71 — explicit precomposed cover and non-destructive authoring

On 29 October 2026, added an export-only Cover category. Users explicitly enable
a precomposed PNG/JPEG, choose its file and provide a description of relevant
cover text/artwork. The dialog displays a thumbnail, media type, dimensions and
byte size. Disabling the cover retains the dialog fields but excludes the asset;
cancelling or reopening export does not save cover preferences to the SLA file.
The source document, print layout, body image frames, links and ranks are not
modified. Existing artwork is never automatically removed, even if it uses the
same bytes as the selected cover; preflight warns to review duplication.

Implementation follows the [EPUB 3.3 cover-image property](https://www.w3.org/TR/epub-33/#sec-cover-image)
and [landmarks navigation](https://www.w3.org/TR/epub-33/#sec-nav-landmarks), with
description guidance from [DAISY's cover recommendations](https://kb.daisy.org/publishing/docs/epub/cover).
The package gets one `cover-image` manifest resource, a separate `cover.xhtml`
first in the linear spine, and a Cover landmark. Its image has `role="doc-cover"`
and the explicit description in `alt`. The existing table of contents and content
chapter plan are not repurposed as cover entries. Chapter counts exclude this
separate cover and continue to describe content files, not reader pagination.
Cover CSS requests aspect-preserving width/viewport-height containment and avoids
splitting; reader overrides and support differences remain possible.

The read-only cover loader detects PNG/JPEG from bytes, not the filename. It
requires an absolute existing local file, no more than 32 MiB encoded, at most
16384 pixels on either side and no more than 40 million decoded pixels. It checks
dimensions before decoding. Description must be nonblank valid XML text, at most
4096 UTF-16 units, with no object token. Missing, unreadable, corrupt, unsupported,
oversized or mismatched-media covers are rejected, not silently omitted.
File bytes and embedded metadata are copied unchanged, without print transforms,
orientation correction, colour normalization or recompression. The UI/preflight
explicitly warns about these limits and metadata before sharing. This is not
automatic first-page rendering, image-editing/colour parity, extended-description
authoring, a decorative-cover option or fixed-layout export.

GUI preflight adds `cover-source` errors for invalid selected files and
`cover-fidelity` warnings for valid covers. Invalid in-memory model covers produce
`cover-invalid` errors. Final GUI acceptance reloads/revalidates the file so a
cover that disappeared after preview cannot become a silent no-cover export.
The writer independently validates model covers before creating output and
preserves existing no-overwrite/staging behavior.

Both preflight and both export Scripter APIs accept an optional trailing `cover`
argument after `chapterSplitLevel`: None/omitted means no cover, otherwise the
dictionary must contain exactly `path` and `altText` strings. Preflight returns
`cover` as None or a summary (`fileName`, `mediaType`, `byteSize`, `altText`), separate
from the content `chapters`. Invalid option types raise TypeError; invalid file,
description or dictionary contents raise ValueError (malformed Python Unicode
can raise UnicodeError). No output is created on these failures. The text-only
body API may use this explicit publication-level cover; it still does not accept
general body images. No image bytes or original filesystem path are returned
in the summary or used as archive filenames.

```python
cover = {"path": "/absolute/finished-cover.png", "altText": "Title, author and relevant cover artwork"}
report = scribus.epubMixedReadingOrderPreflight({}, {}, False, {}, 1, cover)
result = scribus.exportEpubTextAndImages(
    "/absolute/new-book.epub", "urn:example:book", "Book", "te",
    {}, {}, "Author", False, {}, 1, cover)
```

Core tests verify PNG/JPEG detection and exact bytes, coexistence with a body
image using the same bytes, one cover property, spine order, described cover
markup, landmark, aspect-preserving CSS, multiple chapter modes, no-cover output
and no-overwrite. Negative tests include invalid descriptions/Unicode, MIME
mismatches, corrupt/truncated bytes, encoded-size limits and CRC-valid oversized
PNG headers rejected before pixel allocation. Native UI tests cover opt-in,
required descriptions, thumbnail, disabling/reopening/cancelling, source
nonmutation, export and a file disappearing immediately before final acceptance.
Python tests cover both public paths, strict invalid options/no output, source
and original-file nonmutation, unsupported-body gating, no-cover SLA reopening
and retaining an independently authored body image. PNG proof art is synthetic;
JPEG tests reuse the repository's existing template image fixture.

The initial focused UI run assumed a native warning dialog. Document-test mode
instead logs ScMessageBox warnings; the test was corrected to verify the actual
no-output invariant, without a dangling queued callback. Production rejection
was already working. The final focused run passed **8/8** (13.12 seconds, install
and style fixture included). Portable C++17 checks passed **22/22** locally on Mac
(0.35 seconds), not native Windows/Linux runtime checks. Application/plugin builds
passed; existing Homebrew deployment-target warnings remain visible.

All four first focused proofs (`{text,mixed}-{png,jpeg}-epub-cover-peyjwjzr.epub`
in the native build's `scribus/tests/output-epub_cover`) passed EPUBCheck 5.4.0
with zero fatal/error/warning/info messages (3.4 rules; exporter target 3.3).
The offscreen light-dialog capture `output-epub_cover/cover-dialog.png` was
visually checked for readable controls, thumbnail and no clipping. This is not
a manual native Mac/dark/high-DPI or all-platform UI sign-off.

Under prior approval including possible iCloud sync, imported just
`mixed-png-epub-cover-peyjwjzr.epub` into Apple Books. The library recognized its
blue/gold thumbnail. Initial reading capture was blank; after keyboard navigation,
Page 1 visibly showed the entire unsplit cover and exposed the full description
in accessibility text, and Page 2 visibly showed live English/Telugu body text.
This bounded sample check is not VoiceOver speech, specialist shaping, colour or
general reader-compatibility certification. Existing Books entries/settings were
not edited/removed, no external link was activated and no user book was exported
or modified during this slice. The added synthetic entry remains in Books.

Modified files for this slice: `scribus/epubexport.h/.cpp`,
`scribus/epubdocument.cpp`, `scribus/scribus.cpp`,
`scribus/plugins/scriptplugin/cmdepub.h/.cpp`, `scribus/tests/epubexporttests.cpp`,
`scribus/tests/testWorkspaceVerification.h/.cpp`, `scribus/tests/CMakeLists.txt`,
new `scribus/tests/scripts/test_epub_cover.py`, `doc/phase7-epub.md` and
`ci/README.md`. Suggested later commits: `EPUB: package explicit described covers`,
`EPUB: add cover selection and scripting options`, and
`Tests: verify cover validation, packaging and nonmutation`.
No staging, commit, push, CI, release or version change. GPL notices and unrelated
dirty work remain intact; the local version remains 2.0.1 and Phase 7 remains
incomplete.

Complete Mac regression passed **86/86** (191.90 seconds). All four full-run
synthetic cover proofs (suffix `fpk9e6g0`) also passed EPUBCheck 5.4.0 with zero
fatal/error/warning/info messages. Final application build was a no-op.

### Slice 72 — imported prose tabs and actionable control errors

On 29 October 2026, investigated the user's IDML reflowable preflight failures.
Read-only XML inspection found literal U+0009 tabs in the reported paragraphs,
not inline objects or marks. The main story adapter incorrectly treated ordinary
tabs as unsupported C0 controls. It now preserves them at the same UTF-16 offsets
and emits one `tab-spacing` warning per affected story. The shared XHTML text
writer wraps each tab in a `scribus-tab` span with scoped `white-space: pre-wrap`;
it does not apply preformatted whitespace to the whole paragraph or replace tabs
with arbitrary authored spaces. Leading, consecutive and trailing tabs remain
text, including inside character semantics, appearance spans and superscripts.
This is whitespace preservation, not print tab-stop/leader/right-alignment parity;
reader behavior can differ and tabular data should use semantic tables.

Both Scripter exporters disclose the tab-spacing limitation in successful export
details. The existing text-only preflight remains an extraction query without
structured issues; the full mixed/GUI preflight supplies the warning. No new
setting or document mutation is introduced. Unrelated native controls, objects,
marks and U+2029 remain rejected. Such main-story diagnostics now name the
one-based UTF-16 character position and hexadecimal code instead of only saying
"inline object, mark, or control character"; the first extraction failure no
longer has to fall back to the generic document error. Native table cells, notes,
variable expansions and reference-label tab policies were not broadened here.

Regression additions to `epub_content_text` check Telugu/supplementary text,
heading/body tabs, consecutive/leading/trailing tabs, forced breaks, styled
superscript tabs, text-only/mixed exporters with and without appearance CSS,
exact text and tab spans, warning, no-overwrite, nonmutation and SLA reopening.
They also verify that U+2029 still blocks with a precise error. A new core
`preservesTabsAsWhitespace` case covers the writer and scoped CSS directly.
Focused checks passed **4/4** (6.62 seconds, including install); portable C++17
checks passed **22/22** locally on Mac (1.21 seconds), not native Windows/Linux.
Initial build iterations caught and corrected an explicit numeric cast needed by
Qt's QString::arg and a test initializer using the wrong InlineRun member order.

A separate offscreen process opened the actual user-provided IDML read-only,
using paragraph-to-Body mappings for the export check. Its imported story `ufe`
contained 19 tabs; preflight became ready with only `tab-spacing` and
`line-spacing` warnings, export succeeded and the archive retained all 19 tabs.
Source IDML SHA-256 and imported story text were unchanged. No source save,
editing of the user's already-open document or reader-library import was done.
The local proof is `/private/tmp/apscribe-epub-tabs-real-check/konaseema-tabs.epub`;
it passed EPUBCheck 5.4.0 with zero fatal/error/warning/info messages (3.4 rules;
exporter target remains 3.3). This is not a visual reader/shaping certification.
The headless process logged an existing blocked charpalette preferences write;
its isolated test preferences and the source nonmutation assertions were retained.

Source changes: `scribus/epubdocument.cpp`, `scribus/epubexport.cpp`,
`scribus/plugins/scriptplugin/cmdepub.cpp`, `scribus/tests/epubexporttests.cpp`,
`scribus/tests/scripts/test_epub_content_text.py`, this document and `ci/README.md`.
Suggested later commit: `EPUB: preserve imported prose tabs and identify rejected controls`.
Local version remains 2.0.1; no staging, commit, push, CI or release. GPL notices
and unrelated dirty work remain intact. Phase 7 remains incomplete.

Final Mac regression passed **86/86** (180.65 seconds). The rebuilt app is at
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; an already-running
instance must be saved/quit/relaunched to use the change. Final build was a no-op,
scoped whitespace checks passed and staging stayed empty at HEAD `96a2a32`.
Existing Homebrew deployment-target warnings were not suppressed.

### Slice 73 — live document and EPUB content preflight

On 29 October 2026, added default-on Live preflight to the existing verifier,
reachable through Windows > Preflight Verifier or the status-bar indicator.
The indicator shows pending/paused/no-document/current results, not a stale green
state after edits. Native profiles report an issue total; EPUB content reports
separate error/warning totals. Selecting the target does not convert the document
or imply that one format's restrictions apply to another. The choice and pause
control are session-level, not new SLA data or persisted preferences.

Document changes coalesce into a single-shot check after 750 ms of inactivity.
Expensive checks increase the next debounce up to five seconds. Checks also
refresh on application reactivation and document binding. The current document
is guarded by QPointer; switching/unbinding/destruction disconnects old change
signals, clears old object mappings and stops its pending timer. Loading,
undo/redo, held mouse buttons, scripts and modal editors defer scans. Automatic
checks skip the native engine's explicit updateMarks/notes-change consumption;
normal text layout caches may be refreshed for accurate diagnostics. A
synchronous-run guard prevents layout signals from scheduling a scan loop.
This is debounced GUI-thread work, not a parallel/background-thread engine or a
large-document performance certification; Pause and Check again remain available.

The document target reuses the current checker profile and existing page/object/
layer/style diagnostics and navigation. Fixed two checker gaps: a linked image
file that disappeared was missed while its decoded preview remained available,
and overflow/underflow could use stale layout when glyph checking was disabled.
Checks now probe linked file presence/readability (not embedded-image storage)
and ensure requested text layout checks precede overflow tests. They do not
relink/reload images, rewrite styles or automatically fix content. External file
changes refresh on the next document edit, reactivation or manual check; this
does not install a continuous filesystem watcher.

The EPUB target uses the shared full content preflight with saved reading order,
image descriptions and style mappings, without requiring an output path or
publication identifier/title/language. Temporary export overrides, cover,
appearance choices, destination and publication metadata remain in Export EPUB.
EPUB restrictions do not become print errors. Details are selectable in a full
description pane, with warnings distinct from errors; explicitly associated
story/image rows retain object navigation. Generic style/document diagnostics
do not guess an object or silently infer Body/Heading semantics. It is not
EPUBCheck, screen-reader testing, fixed-layout verification or output validation.

Existing output/print decisions are protected: automatic checks cannot overwrite
their reports or activate Ignore. Their native profile is temporarily displayed,
live controls are disabled and the previous live target resumes afterward.
Explicit Check again retains the existing mark-update behavior for native manual
scans, including while live checking is paused. Final exporters keep their
existing verification; no new bypass or automatic export was introduced.

New `live_preflight` CTest runs native workspace cases `liveDocumentPreflight`
and `liveEpubPreflight` (also included in the full workspace suite). Coverage:
debouncing, pause/manual/resume, loading/modal/output deferral, close/unbind,
diagnostic caches, missing/restored link despite cached pixels, overflow becoming
resolved with glyph checks off, saved EPUB mapping through undo/redo, Unicode
and tabs, report/details/status controls, and unchanged native text/modified/
notes flags for automatic checks. No user document was edited or saved, and no
EPUB was imported into a reader in this slice. The user's earlier reader check
confirmed that the mapped/tab-preserving export looked fine; that is bounded
sample feedback, not universal EPUB fidelity approval.

Modified sources: `scribus/documentchecker.h/.cpp`,
`scribus/ui/checkDocument.h/.cpp`, `scribus/scribus.cpp`,
`scribus/tests/testWorkspaceVerification.h/.cpp`, `scribus/tests/CMakeLists.txt`,
this document and `ci/README.md`. Suggested later commits: `Preflight: add safe
live scheduling and status`, `Preflight: add EPUB content target and details`,
`Preflight: refresh links and overflow diagnostics`, and `Tests: cover live
preflight lifecycle and nonmutation`.
Local version stays 2.0.1; no staging, commit, push, CI, release or version change.
GPL notices and unrelated dirty work are retained. Phase 7 remains incomplete.

Verification: application/plugins rebuilt successfully. Final focused checks
passed **4/4** (22.33 seconds, install included). Complete Mac CTest passed
**87/87** (214.84 seconds); portable checks passed **22/22** locally on Mac
(0.88 seconds), not native Windows/Linux runtime tests. The offscreen light
capture `output-live_preflight/epub-content.png` was inspected: mode/pause/summary,
issue rows and the full selectable description were readable without clipped
controls. This is not native dark/high-DPI or assistive-technology certification.
The final application build was a no-op; scoped whitespace checks passed,
staging remained empty and HEAD stayed `96a2a32`. Existing Homebrew deployment-
target warnings remain visible. Logs use `/private/tmp/apscribe-live-preflight-*.log`.
The rebuilt test app is `/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`;
the older `/Applications/Apscribe.app` was not replaced. Save/quit/relaunch the
test copy to use the new code.

## Slice 74 — footer status and located preflight reports (29 October 2026)

The footer opens the verifier on a click or double-click; repeated clicks leave
it open rather than toggling it closed. Its high-DPI-aware dot is red for errors,
green when no errors remain (warnings can remain), and neutral for pending,
paused or no-document states. The text and accessible name retain the summary.
Native profiles now count errors and warnings separately; text overflow is an
error, while an empty image frame is a warning and a broken linked path an error.
Checks still depend on the selected target/profile, not every possible output.

EPUB diagnostics can carry guarded source-item pointers, original UTF-16 story
offsets and paragraph numbers, rather than parsing English message prefixes.
The report groups located issues as Page → Object → Issue and resolves linked
story offsets to the actual frame/page. Selecting a located issue navigates to
the object and, for text, its character. Document-wide issues remain explicitly
unlocated. Aggregate tab warnings navigate to the first occurrence and explain
that they are story-wide, not diagnostics for every affected page. Native
multi-error child rows now retain their own positions; native overset text
navigates to the first overset character rather than character zero. Authored
text and EPUB output content are unchanged by this diagnostic metadata.

The new `preflight_navigation` CTest exercises a two-page linked story, a located
unsupported control, repeated footer clicks/double-clicks, exact page/frame/text
navigation, red/green/pending states, document-wide warnings, and native overflow
navigation. It also runs within the workspace suite. An initial focused run
caught a startup null-action access: the footer exists before action creation.
Action-state wiring was moved to palette initialization, after action creation;
the rebuilt app then passed the focused checks. Existing Homebrew deployment-
target warnings remain; native Windows/Linux, manual dark/high-DPI and assistive-
technology checks are not certified by these offscreen Mac tests.

At the user's request, obsolete temporary build/test material was removed:
the superseded `/private/tmp/apscribe-epub-2026-10-22-portable` build and three
temporary Python cache directories (`apscribe-cover-pycache`,
`apscribe-style-mappings-pycache`, `apscribe-chapter-plan-pycache`), about 16 MB.
Earlier, approximately 31 MB of reproducible CMYK batch-test output was removed
from the active build's `output-image-cmyk-export/cmyk-batch` directory during a
disk-full build interruption. These deleted artifacts are regenerable, not
trashed. The active build, staged app, newer portable checks, EPUBCheck, source,
user documents and document/reader proofs were preserved. Disk availability
changes beyond these measured artifacts are not attributed to this cleanup.

Sources: `scribus/scribus.h/.cpp`, `scribus/epubdocument.h/.cpp`,
`scribus/ui/checkDocument.cpp`, `scribus/tests/testWorkspaceVerification.h/.cpp`,
`scribus/tests/CMakeLists.txt`, this document and `ci/README.md`.
Suggested later commits: `Preflight: open report from footer with status dots`,
`Preflight: locate EPUB diagnostics by page and story position`, and
`Tests: cover footer navigation and native overset selection`.
Local only at 2.0.1; no staging, commit, push, CI, release or version bump.
GPL notices and unrelated dirty work remain intact. Phase 7 is still incomplete.

Final slice-74 verification: application/plugins rebuilt successfully; focused
checks passed **4/4** (21.46 seconds, including install), full Mac regression
passed **88/88** (217.13 seconds), and portable checks passed **22/22** locally
on Mac (0.84 seconds), not native Windows/Linux runtime. The updated offscreen
light capture was inspected for page/object grouping and complete readable
selected-issue details. The final build was a no-op, scoped whitespace checks
passed, staging stayed empty and HEAD remained `96a2a32`. Logs use
`/private/tmp/apscribe-preflight-navigation-*.log`. The rebuilt test app remains
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; the older installed
`/Applications/Apscribe.app` was not replaced. Save/quit/relaunch the test copy
to use the new code.

## Slice 75 — undoable reading-order authoring (29 October 2026)

Review found that the document reading-order editor wrote saved ranks directly,
without an undo action. Text-only and mixed text/image assignments now group
all affected item ranks, including stale ranks cleared from linked continuation
frames, into one transaction. Validation still finishes before any mutation.
Repeating an identical assignment does not dirty the document, emit its change
signal or add an undo step. The individual rank setter used by the Python image
API is also undoable when undo tracking is enabled; zero still clears a rank.
Loading/undo-disabled operations do not record new undo actions.

The existing SLA rank attribute and export format are unchanged. Undo state
stores only the reserved rank attributes, including malformed/duplicate legacy
values for exact restoration, not a whole object or attribute-list snapshot.
Unrelated attributes subsequently edited on the item therefore survive undo/
redo. Item-backed undo targets use the existing application undo infrastructure.
Authored text, geometry, alt text/captions and print settings are not rewritten.
Document change notifications refresh live preflight after undo/redo. The dialog
explains that assigning is a saved document change and can be undone afterward;
cancelling export still does not implicitly roll that explicit change back.

New `epub_order_undo` installed CTest runs text-only and mixed-content data rows,
also included in the workspace suite. It covers atomic rejection of incomplete,
duplicate and non-root selections; one-step transaction restoration; stale
continuation-rank cleanup; exact legacy attribute recovery; no-op dirty/signal/
history behavior; unrelated attribute preservation; live preflight transitions;
unchanged text/geometry; SLA save/reopen; individual rank clear/undo/redo; and
undo-disabled assignment. The existing export-workflow test now undoes/redoes
the assignment made through the actual nested dialog after export cancellation.
The Python mixed-content fixture exercises public image-rank clear/undo/redo
and proves a repeated identical rank adds no spurious history step.

Application/plugin builds passed. Focused verification passed **8/8** (35.59
seconds, including install); the portable build was current and its checks
passed **22/22** locally on Mac (0.86 seconds), not native Windows/Linux runtime.
No new EPUB syntax or content capability was added, so this slice does not
claim new EPUBCheck, reader, visual or screen-reader certification. Existing
Homebrew deployment-target warnings remain. Full regression results follow.

Modified sources: `scribus/epubdocument.cpp`, `scribus/pageitem.cpp`,
`scribus/scribus.cpp`, `scribus/ui/epubreadingorderdialog.cpp`,
`scribus/tests/testWorkspaceVerification.h/.cpp`, `scribus/tests/CMakeLists.txt`,
`scribus/tests/scripts/test_epub_mixed_reading_order.py`, this document and
`ci/README.md`. Suggested later commits: `EPUB: make reading-order assignments
undoable and no-op safe`, `EPUB: explain reading-order document edits`, and
`Tests: cover reading-order undo, persistence and preflight`.

This is a foundation for a future explicit publication include/group/order
editor, not an implementation of that editor or fixed-layout EPUB. Phase 7
remains incomplete. Version stays 2.0.1 locally; no staging, commit, push, CI,
release or version bump. GPL notices and unrelated dirty work are preserved.

Final slice-75 regression passed **89/89** on Mac (243.59 seconds), including
the full workspace suite (68.39 seconds). The final application build was a
no-op. Scoped whitespace checks passed, staging stayed empty and HEAD remained
`96a2a32`. The rebuilt test app remains
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; save/quit/relaunch that
copy to load the code. The older `/Applications/Apscribe.app` was not replaced.
Logs use `/private/tmp/apscribe-epub-order-undo-*.log`.

## Slice 76 — explicit EPUB content inclusion (29 October 2026)

General > Manage EPUB Content and Order now lists whole text stories and
independent page objects, including grouped children and unsupported artwork.
Native checkboxes include or exclude each unit; the summary counts both choices
and warns when everything is excluded. Checked text/image units are ordered by
the move controls; unchecked units receive no rank. Save Content and Order
commits a complete plan as one undoable document edit, independently of export
cancellation. Cancelling the content editor changes nothing. Saving unchanged
choices leaves document history, the dirty flag and change signals untouched.

The reserved SLA object attribute `scribus:epub-excluded` stores a Boolean.
Missing metadata and explicit Boolean `false` retain the existing inclusion
behavior; `true` explicitly omits the unit. Invalid types, values, duplicates
or unsupported placement produce blocking diagnostics, never an implicit
omission. No SLA schema/version change was needed. Undo snapshots touch only
the edited reserved attributes and preserve unrelated attributes. Existing
individual image-rank setters reject positive ranks on excluded objects.

Exclusion does not change print visibility, source text, geometry, links, styles
or assets. Existing eligibility still applies: master/non-printing content is
not offered, and this slice cannot force it into EPUB. Story-root exclusion
omits every linked continuation and its anchored images/tables. Individual
continuations, anchors, notes and groups are not separate checkbox units.
Grouped leaves can be selected individually; group-level omission/grouping and
partial-story authoring remain future work. An excluded independent object
subsequently anchored with stale inclusion metadata blocks export until that
metadata is corrected, rather than silently applying an unsupported policy.

Preflight lists a located `publication-excluded` warning for each explicitly
omitted unit. Included unsupported artwork, missing included images, an empty
publication and included references to excluded targets remain blocking.
Verified native note calls in an omitted story omit their corresponding bodies,
even when a physical footnote frame is shared with included calls. Detached,
duplicate or malformed native note structures still fail validation. No native
notes are deleted or rewritten. Style discovery for preflight uses included
content, while the export dialog offers candidate styles from excluded stories
too, so re-inclusion does not require closing/reopening to map a named style.

New `epub_publication_inclusion` CTest also runs in the workspace suite. Coverage
includes incomplete/duplicate/non-root selection rejection without mutation,
grouped artwork, missing excluded images, contiguous included ranks and stale
continuation-rank removal, no-op behavior including explicit Boolean false,
one-step undo/redo, malformed/partial/group flag rejection, references to
excluded anchors, all-excluded rejection, the real nested editor's Save/Cancel,
candidate style availability, unchanged source text/print flags, SLA save/reopen
and a synthetic EPUB proof. The native-notes fixture additionally moves a call
to a second story, excludes the original story, verifies only the retained note
exports from the shared frame and undoes back to all three notes. Dialog unit
tests cover checkboxes, ordering, artwork labels and count/empty summaries.

Review added a per-scan linked-story exclusion cache to avoid repeated backward
walks for every page. A 64-frame test reverses document stacking order so that
continuations are encountered before their root and verifies the whole story
is omitted as one choice. This proves behavior, not a large-document latency
benchmark; broader GUI-thread preflight performance remains unverified.

Application/plugins built successfully. Final focused tests passed **10/10**
(38.07 seconds, install included); current portable checks passed **22/22**
locally on Mac (0.80 seconds). The offscreen light capture
`/private/tmp/apscribe-epub-inclusion-dialog.png` was inspected: checkbox rows,
counts, limits, move and Save/Cancel controls were readable without clipping.
The synthetic `publication.epub` in
`/private/var/folders/h7/wywglrt53t10pwjm2x1j5s0h0000gn/T/apscribe-epub-inclusion-proof-yVzjzM`
passed EPUBCheck 5.4.0 with zero errors/warnings (validator reports its EPUB 3.4
rules; exporter target remains 3.3). No new Books import, reader/screen-reader,
native dark/high-DPI or Windows/Linux runtime certification is claimed. Existing
Homebrew deployment-target warnings remain. Full regression results follow.

Modified files: `scribus/epubdocument.h/.cpp`, `scribus/scribus.cpp`,
`scribus/ui/epubreadingorderdialog.h/.cpp`,
`scribus/tests/epubreadingorderdialogtests.cpp`,
`scribus/tests/testWorkspaceVerification.h/.cpp`, `scribus/tests/CMakeLists.txt`,
this document and `ci/README.md`. Suggested later commits: `EPUB: persist and
validate explicit content exclusions`, `EPUB: add content and order checkboxes`,
`EPUB: filter verified notes with their story calls`, and
`Tests: cover publication inclusion, persistence and undo`.
All changes remain local at 2.0.1; no staging, commit, push, CI, release or
version bump. GPL notices and unrelated dirty work are preserved. Phase 7 is
not complete: publication grouping, wider content/reader/accessibility support,
font policy and fixed-layout work remain separate unfinished tracks.

Final slice-76 full Mac regression passed **90/90** (238.23 seconds), including
the workspace suite and the reverse-order linked-story cache case. Final build
was a no-op, scoped whitespace checks passed, staging stayed empty and HEAD
stayed `96a2a32`. The proof's XHTML contains only the retained Telugu paragraph,
with no omitted-story content or excluded image assets. Logs use
`/private/tmp/apscribe-epub-inclusion-*.log`. The rebuilt Mac test app remains
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; the older installed
`/Applications/Apscribe.app` was not replaced. Save/quit/relaunch the test copy
to use these local changes.

## Slice 77 — Body Paragraph default and automatic EPUB role (29 October 2026)

The single built-in paragraph style is now displayed as **Body Paragraph
(Default)**. Its stored `Default Paragraph Style` identity stays unchanged for
SLA, import and Scripter compatibility; this is a UI label, not a file-format
migration. The qualifier distinguishes it from an imported custom style named
Body Paragraph. New documents already contained only one paragraph style, so
no document styles were deleted. Required character, object, table and cell
defaults remain in their separate families. Existing/imported paragraph styles
and their typography are preserved.

The built-in default already exports as EPUB Body text, and requires no role
selection in the export dialog. The dialog now explains that behavior. New
paragraph styles authored in Style Manager and copies of the built-in default
receive an explicit Body role (0); copying another style preserves its role.
Body copies receive distinct names rather than duplicating the translated
default label. The frame-inheritance entry now says Inherit frame style (or
Inherit: followed by a named frame style), rather than looking like a second
default paragraph style. Selecting it still means inheritance, not applying a
different style.

The built-in style's stored semantic inheritance was deliberately not changed:
otherwise arbitrary imported named children could silently inherit Body and
lose the explicit mapping requirement for intentional headings. Existing
NormalParagraphStyle or other named styles are not guessed or flattened. Apply
the built-in Body style, or save an explicit role for an existing named style;
newly authored styles do not need that extra Body selection. Custom headings
still need their intended heading level. Other content/preflight blockers
remain enforced, so automatic Body is not a bypass for unsupported content.

New `body_paragraph_default` CTest also runs in the workspace suite. It checks
the one-style default, stable stored ID, editable Body typography, distinct
inheritance action, imported-name collision safety, new/copy role defaults,
SLA save/reopen and preservation of imported styles. It exports three synthetic
EPUBs through the actual export dialog without changing any role selections:
built-in Body (no mapping row), a newly authored style and a Body copy (already
mapped). The initial full regression exposed a temporary test editor left
subscribed to a closed document; the fixture now detaches its local editors
before closing, matching the real Style Manager controller lifecycle. The
repaired focused test passed three consecutive runs.

Application/plugins built successfully. Current portable checks passed **22/22**
locally on Mac (0.91 seconds). All three synthetic EPUBs passed EPUBCheck 5.4.0
with zero errors/warnings (validator's current 3.4 rules; exporter target stays
3.3). Full regression and final scoped results follow. Existing Homebrew
deployment-target/font warnings remain. No new native Windows/Linux, dark/
high-DPI, reader or screen-reader certification is claimed.

Modified files for this slice: `scribus/commonstrings.cpp`,
`scribus/ui/stylecombos.cpp`, `scribus/ui/smtextstyles.cpp`,
`scribus/scribus.cpp`, `scribus/tests/testWorkspaceVerification.h/.cpp`,
`scribus/tests/CMakeLists.txt`, this document and `ci/README.md`.
Suggested later commits: `Styles: present Body Paragraph as the default`,
`EPUB: initialize authored paragraph styles as Body`, and
`Tests: verify automatic Body export and persistence`.
Logs use `/private/tmp/apscribe-body-paragraph-*.log`. Changes remain local at
2.0.1; no staging, commit, push, CI, release or version bump. GPL notices and
unrelated dirty work are preserved. This closes the default-style workflow
request, not the remaining Phase 7 tracks.

Final slice-77 full Mac regression passed **91/91** (236.71 seconds), including
the workspace suite (70.79 seconds). A final portable rerun passed **22/22**
(0.88 seconds), and the final focused rerun passed **7/7** (13.10 seconds,
including install). The final application build was a no-op. Scoped whitespace
checks passed, staging stayed empty and HEAD stayed `96a2a32`. Test app:
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; save/quit/relaunch that
copy to load the change. The older `/Applications/Apscribe.app` was not replaced.

### Optional image descriptions (2026-10-31)

Image descriptions no longer block EPUB creation merely because they are
absent. For ordinary linked images, including anchored images, export uses the
saved description first, otherwise the linked basename (with extension, never
its folder path). Explicit decorative roles still export empty alt text with
their presentation role. This fallback is export-only and does not create SLA
attributes. A generated temporary filename for embedded image data is not used
as a description; unsupported embedded image data remains a separate limitation.

Mixed-content preflight reports missing/replaced-by-filename descriptions as
accessibility warnings. The writer accepts empty image descriptions too,
without automatically marking them decorative. Separately selected cover files
also use their basename when the optional description field is blank. Invalid
XML/Unicode, broken links, inconsistent decorative metadata and unsupported
content still fail validation. Successful export is not accessibility
certification: meaningful descriptions remain strongly recommended.

An image-description review dialog is available from the image manager and EPUB
export General section. It lists normal, anchored and grouped images, supports
search and draft cancellation, and saves changed descriptions/roles as one
undoable edit. It does not guess reading order, remove captions, exclude page
artwork or silently flatten rectangles. These remain separate decisions.

Regression coverage exercises filename fallback, unchanged saved attributes,
decorative precedence, explicit empty descriptions, XML escaping, exported
XHTML, cover fallback, malformed metadata rejection, review cancellation and
bulk undo/redo. Changes remain local; no GitHub update or release is made.

Validation: rebuilt and installed the Mac test app successfully; focused export
checks passed 8/8, full CTest regression passed 93/93 (252.41 seconds), including
425 workspace cases, and portable contracts passed 22/22 on this Mac (not native
Windows/Linux certification). The final build was a no-op; scoped whitespace
checks passed. Existing deployment-target/font and sandbox preference-write
warnings remain. Logs: `/private/tmp/apscribe-optional-description-*.log`.

Read-only reimport of saved `Balabhiramam.idml` confirms all 44 missing image
descriptions are warnings rather than errors. The remaining errors are separate:
unsupported rectangle `u11c` and missing contiguous reading-order ranks. No source
document was saved, artwork omitted, roles invented, or successful real-document
EPUB claimed. The staged app is
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; relaunch that copy to
load the change. Suggested later commits: `EPUB: optional image descriptions and
linked filename fallback`, `UI: review EPUB image descriptions and roles`, and
`Tests: verify optional descriptions, fallback and undo`.

## Plain coloured rectangles and natural reading order (31 October 2026)

Plain independent rectangles are now supported in mixed reflowable EPUB,
including IDML rectangles represented by custom paths. Their actual path must
match a rectangle: other polygons are not silently converted. Solid fill, shade,
fill/stroke opacity, border width/join and proportions are retained as vector SVG;
zero border width produces no stroke. Colour is converted to RGB using the same
shade conversion as the text exporter. Complex gradients, masks, shadows,
rotations and custom/dashed strokes remain explicit unsupported-content errors.
Anchored shapes and general vector artwork are not included in this slice.

Only canonical SVG generated from validated typed rectangle data is accepted by
the package writer. Arbitrary SVG XML, scripts and references are not admitted.
The SVG asset is declared in the manifest and referring XHTML chapters carry
the SVG property. This follows the external SVG image mechanism in
[EPUB 3.3](https://www.w3.org/TR/epub-33/). No rasterized cover workaround or
automatic artwork exclusion is required. Reflow warnings state that independent
objects do not retain print-page coordinates/overlap; this is not fixed layout.

With no saved ranks, extraction now uses natural page order, then top-to-bottom
and left-to-right for independent same-page objects. Linked frames remain one
story; anchored content stays at its story anchor. This is an export-only
default: preflight/export never write inferred ranks. Complete saved custom
orders still override it, and malformed, duplicate or partial custom ranks are
not silently repaired. Review multi-column/RTL layouts with the order editor.
The editor shows natural order for unranked content, labels rectangles correctly,
and offers Propose Page Order without saving until the user confirms.

A non-saving export proof of `Balabhiramam.idml` succeeded using the export
dialog's initial Body mappings for its otherwise unmapped paragraph styles.
The package retains all 44 original images plus `u11c` as a vector rectangle:
SVG fill `#fe1913`, stroke width `1`. The original IDML SHA-256 remained
`647c30b144696f54c552aad20b482cb2c9029ff6bf81cecff6d32855dd862d72`.
EPUBCheck 5.4.0 accepted the real proof with zero errors/warnings using its
current 3.4 rules; the application's export target remains 3.3. This is package
validation, not reader fidelity or accessibility certification. The proof uses
default Body semantics; author-specific heading mappings remain reviewable.

Focused writer/reading-order/Scripter checks passed 6/6 and focused native
workspace checks passed 6/6, covering rectangle colour/border/opacity, zero-width
strokes, default/custom order, atomic inclusion and undo/redo. Portable contracts
passed 22/22 on Mac, not new native Windows/Linux certification. Full regression
results follow. Logs use `/private/tmp/apscribe-rectangles-*.log`. Changes remain
local; no commit, push, release or version bump was made.

Final regression passed **93/93** (251.97 seconds), including **426 workspace
cases**. An initial full run exposed the export-workflow test's obsolete
expectation that two unranked stories must be blocked; it now checks automatic
readiness plus the natural-order warning, and its focused rerun and full rerun
both pass. No production error was hidden or validation bypassed. Scoped
whitespace checks passed, staging stayed empty, and the final build was a no-op.
The rebuilt test app remains
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`.

The real-file proof is
`output/balabhiramam-epub-attempt-2026-10-31/Balabhiramam-natural-73042894.epub`
under the outer task workspace. Its source IDML was not saved or overwritten.
Suggested later commits: `EPUB: preserve plain coloured rectangles as safe vector
assets`, `EPUB: default unranked documents to natural page order`, and
`Tests: cover SVG safety, natural order and custom-order compatibility`.

## Anchored coloured rectangles (31 October 2026)

The plain rectangular-vector adapter now also accepts rectangles at ordinary
inline text anchors and isolated above-line body paragraphs. Inline rectangles
remain between their surrounding text runs; above-line rectangles become a
figure at that same story position. They are not separate page-order units.
Solid RGB-converted fill/shade, opacity, border width/join and proportions use
the same canonical, typed SVG path as independent rectangles. No bitmap
flattening, inferred decorative role or mandatory description was introduced.
Referring XHTML chapters declare SVG even when the artwork is inside a text run.

Preflight gives a located `inline-rectangle-fidelity` warning for each rectangle.
Print offsets, text wrapping and page geometry are not reproduced. Floating
rectangles, unsupported effects/geometry and independent inclusion/rank metadata
on an anchored rectangle still fail explicitly. The order API cannot assign
independent ranks to anchored rectangles, including children of embedded groups.
Anchored groups, arbitrary shapes and coloured text-box/container semantics are
not implemented by this slice. Existing images and semantic tables keep their
own adapters and limitations.

New `epub_anchored_rectangles` integration coverage verifies inline and above-line
positions, non-BMP/Telugu text around anchors, fill colour/opacity, zero-width
borders, SVG resources and manifest flags, unchanged text/anchor settings,
save/reopen, rejected floating placement and no overwrite. Writer tests cover
an inline canonical SVG asset; native workspace coverage also checks that an
embedded rectangle remains extractable but cannot acquire a page-order rank.
The fixture uses the legacy Scripter setter's opacity convention (1 = opaque),
not the inverse C++ transparency convention, without changing that existing API.

Application/plugins rebuilt and installed successfully. Focused checks passed
6/6; portable contracts passed 22/22 locally on Mac (not native Windows/Linux
certification). A synthetic proof at
`output/epub-anchored-rectangles-2026-10-31/anchored-rectangles.epub` in the outer
task workspace passed EPUBCheck 5.4.0 with zero errors/warnings using its current
3.4 rules; export target remains 3.3. This does not certify reader fidelity or
screen-reader accessibility. Full regression results follow.

Modified files: `scribus/epubdocument.cpp`, `scribus/epubreadingorder.cpp`,
`scribus/epubexport.cpp`, `scribus/tests/epubexporttests.cpp`,
`scribus/tests/testWorkspaceVerification.cpp`, `scribus/tests/CMakeLists.txt`,
`scribus/tests/scripts/test_epub_anchored_rectangles.py`, and this document.
Logs use `/private/tmp/apscribe-anchored-rectangles-*.log`. Changes remain local;
no commit/push/release/version bump, user-source-document save or native UI setting
change was made. Suggested later commits: `EPUB: preserve anchored rectangles as
vector artwork` and `Tests: verify anchored vector persistence and placement`.

Review also caught an ancestor-cycle hazard in the newly shared rankability
check. Geometry/hierarchy validation now runs before the embedded-ancestor walk;
a native regression temporarily supplies a self-parenting rectangle and verifies
rejection without looping. The first full regression passed 94/94 (257.40
seconds); final verification after this defensive fix follows.

The stronger cycle fixture also exposed that the existing `isMasterItem()` call
walked parents before the EPUB helper could detect a cycle. The shared EPUB
ancestor validator now proves the complete parent chain acyclic before making
that lookup. The isolated test was stopped and rebuilt; its corrected rerun
passed in 77 ms. This is a targeted EPUB-validation guard, not a claim that all
malformed document hierarchies throughout the application are now supported.

Final corrected-build regression passed **94/94** (311.49 seconds), including
the full workspace suite and the new anchored-rectangle test. The final build
was a no-op; scoped whitespace checks passed and staging remained empty. The
rebuilt Mac test app is still
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`. Existing Homebrew
deployment-target/font and sandbox preference-write warnings remain; no native
Windows/Linux or reader/screen-reader acceptance is newly claimed.

## EPUB export completion and safe reader hand-off (1 November 2026)

Successful GUI exports now show a modeless saved-file receipt, rather than
silently closing. The full path is selectable/copyable with the keyboard; its
filename stays visible on long paths. Open EPUB and Open Folder are explicit
local-file actions through Qt's desktop service, not shell commands. No reader
or library is opened automatically. The message discloses possible reader-library
sync and distinguishes a saved package from EPUBCheck, reader or accessibility
verification. Existing preflight warnings and export restrictions still apply.

Close is the default Return action; Escape closes the receipt. The document
remains editable and the receipt does not retain a document pointer. Only the
latest successful export receipt is retained. Cancelled or failed exports never
create a success receipt, and existing no-overwrite behavior is unchanged.
Missing/empty output files and missing folders produce inline feedback. Desktop
service refusal also leaves the path available for manual opening; dispatching
an open request is not claimed as successful reader rendering.

The first visual proof exposed clipped enlarged-font messages. A scrollable
message area and minimum-height wrapped labels fix that while keeping the
action row visible; new feedback is scrolled into view. Dedicated Qt tests cover
Light/Dark palettes at normal/doubled fonts, message geometry, keyboard defaults,
Unicode/spaces/hash signs in local paths, explicit open requests and moved/empty
outputs. Desktop requests are intercepted in tests, so no Books import, library
sync or external file-manager launch is performed. Native workspace coverage
checks successful export, cancellation, final cover revalidation failure and
receipt lifetime after closing its source document.

The new source/test targets are wired into CMake and the portable harness.
VS2019/2022/2026 project/filter lists and the Windows source contract include the
receipt too. Portable checks passed 23/23 locally on Mac; this is not native
Windows/Linux or reader certification. Full application verification follows.

The temporary build's CMake cache was missing when this slice started. It was
reconfigured in the same test-build directory with Release/C++20, tests enabled,
PCH/OSG/PoDoFo/Boost disabled as in the prior test configuration, and Homebrew's
ICU/libxml2/libffi pkg-config directories. No dependency or product version was
upgraded. Logs use `/private/tmp/apscribe-epub-receipt-*.log`.

Modified files for this slice: new `scribus/ui/epubexportresultdialog.{h,cpp}`
and `scribus/tests/epubexportresultdialogtests.cpp`; integration in
`scribus/scribus.cpp` and `scribus/tests/testWorkspaceVerification.cpp`;
`scribus/CMakeLists_Sources.txt`, `scribus/tests/CMakeLists.txt`,
`ci/portable/CMakeLists.txt`, `ci/portable/check_windows_projects.cmake`,
the three Windows main-project/filter pairs, `ci/README.md` and this document.
Suggested later commits: `EPUB: show saved-file receipt with explicit reader actions`
and `Tests: verify EPUB receipt safety, layout and document lifetime`.
Changes remain local; no user source document, installed application, native
appearance setting, GitHub state or version number was changed.

Final verification: application/plugins rebuilt and installed into the existing
Mac test stage. Focused CTest checks passed 5/5; the accessibility-enabled export
workflow subset passed 6/6 internal QtTest cases, and the receipt UI tests passed
8/8 cases. Full regression passed **95/95 CTest checks in 259.32 seconds**;
workspace verification passed in 82.46 seconds within its unchanged 90-second
timeout. Portable checks passed **23/23** locally. Reviewed offscreen screenshot
proofs are in `/private/tmp/apscribe-epub-receipt-reviewed.iDcCri`.

Scoped whitespace review passed and the final build reports no work to do.
Existing newer-macOS Homebrew deployment warnings, offscreen-plugin/font notices
and the sandbox-denied charpalette preference write remain; no new native reader,
screen-reader, Windows or Linux acceptance is claimed. The rebuilt app is
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`, not the older
`/Applications/Apscribe.app`. Phase 7's other pending tracks are not declared
complete by this workflow slice.

## Reusable export setup within an open document (1 November 2026)

The GUI now remembers the last **successful** EPUB export's setup for that
document's current session: output path, metadata/publication details, chapter
split, supported text appearance, cover enable/source/description and paragraph
and character mapping choices. Opening another document never inherits it.
Cancelled/failed exports leave the previous successful setup intact. The remembered
destination is still checked for existing files; no suffix guessing, overwrite or
validation bypass was introduced.

Reset Export Setup restores the draft's document defaults without modifying the
document or the remembered setup until a successful export. An automatically
generated publication UUID stays stable through reopen and Reset. Changes to
document metadata or saved style semantics take precedence over remembered
values whose source baselines no longer match. Explicit Save Style Mappings and
reading-order/content edits retain their existing document/undo behavior.

The cache is a versioned, value-only QObject property owned by the ScribusDoc
lifetime. It contains no document/item pointers, image bytes or raster previews.
It does not mark the document modified, add an undo transaction, save application
preferences or enter SLA serialization. Closing/reopening the document clears
this session state. This is not persistent named presets or a cross-session
document-export profile.

The new native workspace case and dedicated `epub_session_setup` CTest exercise
metadata/details/UUID restoration, paragraph and character overrides, source
changes, Reset/Cancel, no-overwrite revalidation, simultaneous document isolation,
unchanged story text and dirty state, and explicit SLA save/reopen. Existing cover
workflow coverage now expects the remembered cover after successful export and
still rejects a cover removed before final validation. A first test assertion
mistook an absent character-style mapping's default enum value for the explicit
unmapped sentinel; the assertion was corrected without loosening export rules.

Modified files: `scribus/scribus.cpp`, `scribus/tests/testWorkspaceVerification.h`,
`scribus/tests/testWorkspaceVerification.cpp`, `scribus/tests/CMakeLists.txt`,
`ci/README.md` and this document. Suggested later commits:
`EPUB: retain successful export setup per document session` and
`Tests: verify export setup ownership, reset and no-overwrite safety`.
Local version stays 2.0.1. No commit, push, release, installed-app replacement,
user-source-document save or native theme change was made. Persistent presets,
actionable export-report navigation and the other Phase 7 tracks remain pending.
Final verification follows; logs use `/private/tmp/apscribe-epub-setup-*.log`.

Final verification: application/plugins rebuilt and installed successfully.
The accessibility-enabled export/style/inclusion subset passed **11/11 internal
QtTest cases**; focused CTest checks passed **7/7**, including the new standalone
session-setup fixture. The full Mac regression passed **96/96 CTest checks in
257.02 seconds**, with workspace verification completing in 84.92 seconds within
its unchanged 90-second timeout. Portable checks passed **23/23** locally on Mac;
this is not native Windows/Linux certification.

Reviewed offscreen General/Cover proofs are
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_session_setup/general.png`
and `/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_cover/cover-dialog.png`.
Reset and export controls remain visible, and the new session hint is readable.
The final build reports no work to do; scoped whitespace checks pass and staging
remains empty. Existing deployment-target/font/offscreen and sandbox-denied
charpalette preference-write warnings remain. No real publication was imported
into a reader or saved over during this slice. The current rebuilt test app is
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`.

## Actionable export preflight and source-edit drafts (2 November 2026)

The export report is now a read-only QTextBrowser with explicit Go to Source
links, accessible by mouse and Tab/Return, and a Refresh Preflight button.
Locations show the source page/frame and paragraph when known. Shared-story
offsets resolve to their actual linked frame; story-wide warnings are labelled
as first-occurrence locations, not exhaustive page coverage. Findings without a
source stay document-wide. Report details and object names are HTML-escaped;
only generated, current-generation source links are handled. External/file/
script URLs are never dispatched.

Go to Source closes the modal dialog so normal editing is possible. It stores
a separate, value-only, document-session draft and returns to the affected
source. Reopening EPUB export restores that draft and its report section.
Source metadata/style changes still supersede stale baselines. Explicit Cancel
discards the temporary draft without changing the last successful setup;
successful export clears the draft and remembers the successful choices.
These drafts are neither persistent presets nor document edits, contain no
object pointers/image data, and disappear with their source document.

Targets use weak object references and current normal-document membership,
including grouped children. Deleted objects, live-but-removed Undo objects,
changed/closed source documents, stale report generations, invalid page/layer
references and cyclic/inconsistent parent/story chains cannot trigger selection.
The entire linked chain is checked before layout. Locked or hidden objects and
layers are not unlocked or revealed; locked text is selected without entering
text-edit mode. Overset offsets fall back to the final linked frame, not a
fictional reader page. Master-page sources are not inferred.

The new regression caught a real dirty-state bug in the shared text-location
navigation helper: PageItem::update() is a content-change notification, not just
a repaint. Caret navigation now refreshes its typography controls and requests
a canvas-region redraw without marking clean content edited. The existing live
preflight navigation regression now verifies that invariant too. No dirty flag
is forcibly cleared in production.

The new native `epubSourceNavigation` case and dedicated
`epub_source_navigation` CTest exercise mouse/keyboard activation, linked text
positions, removed/deleted/cyclic/foreign-context targets, stale generations,
escaped object names, document-wide errors, frame/layer locks, draft cancellation
and resumption, successful export after source fixes, unchanged native source
bytes and clean-state navigation. Diagnostic development also corrected fixture
assumptions: document-wide errors are explicitly supplied, Tab traverses to the
desired link, and fixed leading keeps the lock-test offset in its intended frame.
The intentional fixture lock restoration is not mistaken for a navigation edit.

Modified files: `scribus/scribus.cpp`, `scribus/tests/testWorkspaceVerification.h`,
`scribus/tests/testWorkspaceVerification.cpp`, `scribus/tests/CMakeLists.txt`,
`ci/README.md` and this document. Suggested later commits:
`EPUB: navigate preflight sources with resumable export drafts` and
`UI: keep text-location navigation read-only and verify stale targets`.
Version remains 2.0.1; changes remain local, with no commit/push/release, installed
application replacement, user-source save or native-theme change. This does not
complete Phase 7 or add fixed layout, persistent presets or reader certification.
Logs use `/private/tmp/apscribe-epub-source-*.log`; final verification follows.

Final verification: application/plugins rebuilt and installed successfully.
Focused CTest passed **7/7**; the final accessibility-enabled source/live-preflight
subset passed **4/4 internal QtTest cases**, including keyboard text selection
(without touching the clipboard) and Tab/Return link activation. The full Mac
regression passed **97/97 CTest checks in 262.81 seconds**; workspace verification
passed in 84.79 seconds within its unchanged 90-second timeout. Portable checks
passed **23/23** locally on Mac. A preliminary full run was stopped to add the
keyboard-selection guard; the complete final result is recorded in
`/private/tmp/apscribe-epub-source-regression-final.log`.

Reviewed offscreen report proof:
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_source_navigation/preflight.png`.
The final build reports no work to do, scoped whitespace checks pass, staging
remains empty and temporary diagnostic logging is removed. Existing Homebrew
deployment-target/font/offscreen and sandbox-denied charpalette preference-write
warnings remain. This is not a native Windows/Linux, reader or screen-reader
certification. The rebuilt Mac test app remains
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`; no installed application
or real source document was replaced or saved.

## Neutral character-style mappings (2 November 2026)

Named font/colour styles can now explicitly map to Neutral (no emphasis), rather
than being forced to Emphasis/Strong or blocked as Unmapped. The stored value is
`EpubSemantic=0`; `-1` still explicitly masks/unmaps a named style, while 1/2
remain Emphasis/Strong. Existing UI data/index values for those choices are
preserved. There is no guessing from a style name or automatic neutral assignment
to unknown styles.

Neutral adds no `em` or `strong` tag. Without Preserve supported text appearance,
ordinary text is allowed to collapse without redundant spans. With that existing
option enabled, supported font/size/colour/tracking CSS uses neutral spans.
Font embedding, print layout fidelity and arbitrary custom CSS classes are not
introduced. The UI hint/tooltip explains that semantic role and visual CSS are
separate choices.

The document setter/getter, SLA loader and Scripter now recognize neutral zero.
The existing serializer already writes explicit style values; neutral metadata
therefore persists with inheritance and undo/redo. Scripter accepts/returns
`'plain'` for named character mappings in the setter, preflight and both exporters.
`None` remains the setter's explicit clear; numeric zero/booleans and unknown
strings are not silently coerced. Malformed/absent metadata remains unmapped.

Native regression covers Cancel versus explicit Save, mapping inheritance and
clear masks, undo/redo, cached Style Manager edits, shaping/print-format
nonmutation, save/reopen, malformed/legacy attributes, unchanged text and DOM/CSS
output with and without appearance preservation. A first shaping assertion used
an unresolved inherited-style snapshot; the fixture now resolves it before
comparing cached shaping properties, without changing shaping implementation.
The portable reading-order test covers explicit Plain versus missing/invalid
mappings and neutral runs carrying visual appearance.

Expanded Scripter integration checks per-call neutral overrides, saved/getter
round-trips, atomic invalid inputs, SLA zero persistence, both public export paths,
text/metadata nonmutation, no font resources and existing-file refusal. The
dedicated `epub_neutral_character_mapping` CTest adds UI/persistence coverage.

Focused checks passed 7/7 and portable checks 23/23 locally on Mac. Synthetic
plain/CSS EPUBs produced by the mixed Scripter exporter passed EPUBCheck 5.4.0
with zero fatal/error/warning/info messages. Export target stays EPUB 3.3; this
is not reader, accessibility or native Windows/Linux certification. The reviewed
offscreen UI proof is
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_neutral_mapping/styles.png`.

Modified files: `scribus/scribusdoc.cpp`, `scribus/epubdocument.cpp`,
`scribus/epubreadingorder.h`, `scribus/scribus.cpp`,
`scribus/plugins/fileloader/scribus171format/scribus171format.cpp`,
`scribus/plugins/scriptplugin/cmdepub.{h,cpp}`,
`scribus/tests/epubreadingordertests.cpp`,
`scribus/tests/testWorkspaceVerification.{h,cpp}`,
`scribus/tests/scripts/test_epub_style_mappings.py`,
`scribus/tests/CMakeLists.txt`, `ci/README.md` and this document.
Suggested later commits: `EPUB: support explicit neutral character semantics`
and `Tests: verify neutral style persistence, scripting and CSS fidelity`.
Changes remain local at 2.0.1 with GPL notices/unrelated work retained; no commit,
push, release, installed-app replacement, native theme change or user-source
document save. Other Phase 7 tracks remain pending. Logs use
`/private/tmp/apscribe-epub-neutral-*.log`; full regression results follow.

Final verification: application/plugins rebuilt and installed successfully;
the accessibility-enabled neutral/style/session subset passed **5/5 internal
QtTest cases**. Focused CTest passed **7/7**, including both native and Scripter
style fixtures. Full Mac regression passed **98/98 CTest checks in 267.82
seconds**, with workspace verification passing in 85.28 seconds within its
unchanged 90-second timeout. Portable checks passed **23/23** locally.
The final build reports no work to do, scoped whitespace checks pass and staging
remains empty.

Validated synthetic proof files are
`/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_style_mappings/neutral-mixed-False-epub-style-mappings-1bmexihu.epub`
and `/private/tmp/apscribe-epub-2026-10-22-build/scribus/tests/output-epub_style_mappings/neutral-mixed-True-epub-style-mappings-1bmexihu.epub`;
EPUBCheck logs are `/private/tmp/apscribe-epub-neutral-{plain,css}-epubcheck.log`.
These are package checks, not reader/screen-reader or native Windows/Linux
acceptance. Existing Homebrew deployment-target/font/offscreen and sandbox-denied
charpalette preference-write warnings remain. No real book was opened in a
reader or saved over. The rebuilt Mac test app remains
`/private/tmp/apscribe-epub-2026-10-22-stage/Apscribe.app`.

## Reusable named export presets (3 November 2026)

After the requested local cleanup, a fresh build/stage was created under
`/private/tmp/apscribe-epub-2026-11-03-{build,stage}`; no old test artifacts were
restored. The new Presets section explicitly saves and applies chapter splitting,
supported text appearance and paragraph/character mappings. Selection is inert.
Application is export-only and matches style names exactly; missing preset names
are counted, while current choices absent from the preset are retained. No
paragraph/character styles, print formatting, reading order or metadata are
silently modified. Ordinary preflight and existing-file protection still apply.

Presets use application preferences, not source SLA data or document-session
properties. They survive document closure and the normal application preference
save/reload lifecycle. Explicit Save/Delete remain effective after export Cancel;
replacement/deletion require confirmation defaulting to No. Reset Export Setup
restores current document defaults without deleting presets. No preset is
automatically selected or applied when opening a document/export dialog.

Reusable data excludes publication titles, authors, identifiers, language,
publication details, output/cover paths, descriptions, image bytes, content and
object pointers/IDs. Named style mappings necessarily include their style names.
Versioned JSON is bounded to 32 presets, 256 styles of each kind and 1 MiB;
semantic ranges, types and names are validated. Malformed data is left untouched
with preset actions disabled; ordinary export remains available. Decoding is
transactional and unknown fields are not reserialized. Storage validation lives
in the Qt-only `epubexportpresets.h`, shared by native and portable tests.

New workflow regression covers Unicode/literal markup names, inert selection,
save cancellation, replacement refusal/acceptance, invalid names, explicit
application, nonmatching/missing mappings, Reset, clean source state, original
text/style preservation, actual EPUB output, document-close reuse, deletion
confirmation and malformed preferences. A temporary PrefsFile verifies the
actual XML preference serializer/reloader without writing normal user settings.
The existing workflow test now expects six sections; existing section indexes
are preserved and source-navigation drafts can resume the added Presets page.
All three maintained MSVC projects/filter lists register the new header.

Focused CTest passed 7/7, including the new model/workflow checks and existing
workflow, session, source-navigation and neutral-style checks. Portable checks
passed 24/24 locally on Mac. A fresh application/plugin build and install passed,
and the subsequent build reports no work to do. Reviewed offscreen proof:
`/private/tmp/apscribe-epub-2026-11-03-build/scribus/tests/output-epub_export_presets/presets.png`.
Full regression results follow. These are not native Windows/Linux, normal
desktop, reader or screen-reader acceptance; no new EPUBCheck claim is made for
this workflow-only slice.

Modified files: `scribus/epubexportpresets.h`, `scribus/scribus.cpp`,
`scribus/tests/epubexportpresetstests.cpp`,
`scribus/tests/testWorkspaceVerification.{h,cpp}`, `scribus/tests/CMakeLists.txt`,
`ci/portable/CMakeLists.txt`, `ci/portable/check_windows_projects.cmake`, the
2019/2022/2026 MSVC `Scribus.vcxproj`/`.filters` pairs, `ci/README.md` and this
document. Suggested later commits: `EPUB: add explicitly applied reusable export
presets` and `Tests: cover preset persistence, privacy and cancellation`.
Version remains 2.0.1. No commit/push/release, installed-app replacement, native
theme change or real publication save was made. Fixed layout, font embedding,
remaining content gaps and reader/platform acceptance are still separate tracks.

Final verification: the fresh application/plugins rebuilt and installed
successfully, and the final full Mac regression passed **100/100 CTest checks in
435.54 seconds**. Workspace verification passed in **89.80 seconds**, very close
to its unchanged 90-second timeout; its scheduling/coverage distribution needs
attention before further expanding that combined test. No timeout was raised and
no cases were disabled to obtain this result. Portable checks passed **24/24**
locally on Mac. Final review tightened name validation to also reject Unicode C1
controls and added regression cases; the preliminary full run was stopped so
this final run could cover that final code. Existing deployment-target/font/
offscreen and sandbox charpalette preference-write warnings remain.

Final logs are `/private/tmp/apscribe-epub-presets-final-{build,install,regression,portable}.log`.
The rebuilt local test app is
`/private/tmp/apscribe-epub-2026-11-03-stage/Apscribe.app`.

The final accessibility-enabled preset/session subset passed **4/4 internal
QtTest cases** (`/private/tmp/apscribe-epub-presets-accessibility.log`). This is
not screen-reader acceptance. The final build reports no work to do, reviewed
diffs/scoped whitespace checks pass and staging remains empty. No GitHub changes
were made.

## Reachable export controls and bounded workspace verification (3 November 2026)

All six EPUB export sections now scroll independently, while the section list,
status, Reset, Export and Cancel stay outside the scrolling body. Text & Styles
uses one section scrollbar instead of a short nested style-list scroller. Form
labels sit above their fields; action buttons keep readable size hints and
preset actions stack rather than forcing an oversized horizontal row. The
appearance toggle has a concise label and wrapping CSS/font-policy help text.
No option, session/preset ownership rule, semantic mapping or export writer was
removed or changed by this presentation-only slice.

The new four-row `epubResponsiveDialog` fixture tests 760 x 480, 16 paragraph
styles, synthetic Light/Dark palettes and normal/doubled font sizes. It checks
all six sections, ensures named enabled controls can be brought fully into view,
keeps footer actions inside the dialog, and traverses Tab to the last style
mapping and document-save button with automatic scrolling. It cancels instead
of exporting/saving and asserts unchanged native text, mappings and dirty state.
The fixture does not imply reader, system-theme or screen-reader approval; its
synthetic preflight findings are independent of the layout assertions.

The expanded matrix exposed actual wide-content clipping. Long unwrappable
controls, side-by-side form fields and stretched buttons were corrected. Geometry
diagnostics also showed a 524-pixel content widget retaining a 542-pixel layout
after the vertical scrollbar appeared. An EPUB-section-local resize override
now synchronizes the layout rectangle with the final widget rectangle, without
altering QWidget or layout behaviour elsewhere. The test waits boundedly for
layout/resize events and includes input frame/focus borders when ensuring
visibility, instead of treating one event-loop frame or a borderless focus
rectangle as a finished layout. Early failing runs remain diagnostic evidence,
not acceptance results.

The previous combined workspace check took 89.80 seconds of a 90-second budget.
It is now split into `workspace_verification` (core) and
`workspace_verification_epub`, using separate temporary preferences and the same
90-second limit each. Test functions are discovered from Qt metadata; `_data`
and lifecycle slots are left for QtTest to invoke normally. Core and EPUB are
complementary selections, with portable coverage tests for their disjoint union.
New functions are automatically included. The original unpartitioned command
still accepts ordinary QtTest functions/options; partition mode deliberately
owns its function list and rejects extra arguments, invalid/empty names or
duplicate selectors. The Linux runtime workflow regex includes both groups;
no remote workflow was run.

Focused CTest passed **8/8**, including both new partitions, the responsive UI,
workflow, preset and source-navigation checks. Core completed in **63.41 seconds**
and EPUB in **25.53 seconds**, without extending timeouts or disabling cases.
Portable checks passed **25/25** locally on Mac. Reviewed synthetic proofs are
`/private/tmp/apscribe-epub-2026-11-03-build/scribus/tests/output-epub_responsive_dialog/{light,dark,light-large,dark-large}.png`.
Full regression results follow. This does not add fixed layout, font embedding,
new reflowable content types, reader certification or native Windows/Linux
acceptance.

Modified files: `scribus/scribus.cpp`,
`scribus/tests/testWorkspaceVerification.{h,cpp}`, `scribus/tests/runtests.cpp`,
`scribus/tests/workspacepartition.h`, `scribus/tests/workspacepartitiontests.cpp`,
`scribus/tests/CMakeLists.txt`, `ci/portable/CMakeLists.txt`,
`.github/workflows/phase5-linux-runtime.yml`, `ci/README.md` and this document.
Suggested later commits: `UI: keep EPUB export controls reachable at large fonts`
and `Tests: partition workspace coverage without extending timeouts`.
Version remains 2.0.1; no commit, push, release, installed-app replacement,
native theme/preference change or real source-publication save was made.

Final verification: application/plugins rebuilt and installed successfully;
**103/103 CTest checks passed in 272.71 seconds**. The final core workspace run
passed in **63.29 seconds**, EPUB in **25.51 seconds**, both under the unchanged
90-second limits. **25/25 portable checks** passed locally on Mac. The separate
accessibility-enabled responsive/preset subset passed **7/7 internal QtTest
cases**, with no skips; this is not screen-reader acceptance.

The actual unpartitioned QtTest `-functions` inventory lists 65 functions,
matching the real core/EPUB selections of 42 + 23. Manual unknown, empty,
duplicate and extra-argument selector checks all failed with the expected
diagnostic and normal application failure exit, not a silently successful
reduced suite. Ordinary unpartitioned inventory/function selection still works.

Final build reports no work to do. Reviewed diffs/scoped whitespace checks pass,
staging remains empty, and no GitHub changes were made. Logs use
`/private/tmp/apscribe-epub-responsive-{final-focused,regression,portable,accessibility,functions,selector-*}.log`.
Existing deployment-target/font/offscreen and sandbox-denied charpalette
preference-write warnings remain. The current local test app is still
`/private/tmp/apscribe-epub-2026-11-03-stage/Apscribe.app`.

## Clickable phase cross-check record (4 November 2026)

Added [the clickable checklist](PHASE_7_EPUB_CHECKLIST.html),
[generated Markdown copy](PHASE_7_EPUB_CHECKLIST.md) and
[authoritative JSON verification record](PHASE_7_EPUB_CHECKLIST.json).
There are 44 stable checkpoints: 14 verified baseline scopes and 30 partial or
pending checkpoints. The remaining tracks cover fonts, reflowable content gaps,
fixed layout, accessibility, package/reader checks, platforms and final sign-off.
Every item has a scope/acceptance criterion; verified baseline rows cite existing
test names and dated evidence. This is not a claim that Phase 7 is complete.

Update JSON status/date/evidence after each implementation slice and regenerate
with `node ci/render-epub-checklist.mjs`; `--check` verifies generated documents
match the record. Partial work stays unchecked and regressions reopen items.
Do not silently waive scope to finish the checklist. Only after all required
items and final review are verified should `declaredComplete` be set and phase
completion explicitly announced. GitHub publication remains separately governed
by the user's phase/publication instructions.

The standalone document has clickable personal cross-checks, progress counts,
evidence disclosure, saved-review JSON download/import and print expansion.
Browser review state is separate from official verification and cannot declare
phase completion. Storage unavailability is disclosed with a save-copy fallback.
There are no external resources or data uploads. The generator validates stable
IDs, evidence references, current CTest names and completion prerequisites; it
escapes embedded data so JSON cannot close the script element.

Validation: generator consistency, missing-evidence/incomplete-phase rejection,
duplicate-ID/unknown-test rejection, script escaping and the 14 checked/30 open
Markdown rows passed. An isolated headless Chrome check passed at 320/736 pixels
in Light/Dark: row/keyboard ticks, reload persistence, save/load, rejected invalid
reviews, all-review-ticked remaining officially incomplete, print group expansion,
blocked-storage fallback, no horizontal overflow, no script errors and no external
page requests. An initial narrow file-picker overflow was fixed before that pass.
The normal user browser/profile was not used. Browser launch required sandbox
escalation for the separate temporary test profile. Reviewed wide-Light and
narrow-Dark screenshots are temporary QA artifacts, not publication proofs.

This was documentation/tooling only: no C++ feature change, app rebuild, new
103-test software-regression claim, commit, push or release. The checklist clearly
labels the last software-regression record as 3 November 2026. The HTML, Markdown,
JSON and generator are local; the implementation journal and CI guide link the
record so subsequent phase work can maintain it.

## Font inspection and full-font package foundation (4 November 2026)

Checklist F01/F02 now have implemented backend work but remain **partial and
unchecked**. There is no new font selector, Python font parameter, automatic
document-font discovery or blanket permission saved in presets. Existing GUI and
Python exports continue supplying no font assets; the existing UI's unembedded-
font disclosure is still accurate. Font controls, actual source-face selection,
glyph/fallback coverage and reader/package acceptance are separate unfinished
work. No phase-completion announcement is justified by this slice.

The opt-in C++ `Book::fonts` / `FontAsset` model and `readFont` snapshot helper
can package explicitly supplied full-font bytes. Licence confirmation defaults
to false and is required; it is a caller attestation, not automated legal proof.
The conservative first policy accepts only installable usage flags, optionally
No Subsetting, and rejects restricted, preview/print, editable-only, bitmap-only,
reserved/conflicting or unknown cases. It does not rewrite permission bits or
override restrictions. Other valid font-policy cases require separate support;
their rejection here is not a declaration that they can never be embedded.

References checked against primary documentation:
[OpenType OS/2 metadata](https://learn.microsoft.com/en-us/typography/opentype/spec/os2),
[font containers](https://learn.microsoft.com/en-us/typography/opentype/spec/otff),
[naming tables](https://learn.microsoft.com/en-us/typography/opentype/spec/name)
and [EPUB core media types](https://www.w3.org/TR/epub-33/#sec-core-media-types).
Technical flags do not replace the vendor's licence terms or required notices.

The Qt-only `epubfont.h` inspector bounds file size, table counts/offsets/lengths,
duplicates/overlaps, core table lengths, glyph-location arrays and Unicode name
records. The first supported subset is standalone static TTF/OpenType-CFF,
normal width, 400/700 normal/italic, naming format 0 with supported Unicode
family aliases. Collections, variable instances, older/other containers and
unhandled face/name formats are refused instead of guessed. This is a bounded
metadata/structure candidate check, **not a complete font sanitizer**. Writer
validation additionally opens one scalable memory face using the existing
FreeType dependency, then releases it; no font is installed or rewritten.

Assets must match their internal Unicode family/static style metadata and an
actual emitted text-appearance reference in body runs, table cells or notes.
Duplicate bindings/payloads and unrelated assets are rejected. Font assets
require the current appearance-preservation path; unsupported bindings fail
instead of silently adding unused fonts. Bounds are 32 MiB per font, 32 assets
and 128 MiB total. Only controlled `fonts/font-N.ttf|otf` paths enter the archive;
original filesystem paths do not. Original font bytes, including metadata,
remain unchanged. CSS uses escaped family names and explicit face descriptors;
OPF uses `font/ttf` / `font/otf`. No subsetting, conversion, obfuscation or DRM is
claimed. Temporary staging and existing-file protection remain in force.

New authored structural fixtures contain an empty .notdef outline, not a
redistributed third-party font or real text/shaping proof. Portable inspection
tests cover four face combinations, permission flags, malformed/truncated and
overlapping tables, invalid Unicode, unsupported containers/variants and 1000
deterministic mutation probes. A header-only CFF candidate is deliberately
rejected by full FreeType validation; positive real-CFF/reader proof is still
pending. New writer cases check opt-in/licence gating, unchanged source/asset
bytes (including No Subsetting), controlled ZIP names, CSS/manifest references,
no fonts by default, all four static styles, table/note references, wrong/missing
bindings, unsupported/restricted assets, bounds, no staging residue on invalid
input and existing-output refusal. No original publication or installed font
was modified or copied into the repository.

Verification: application/plugins rebuilt and installed successfully. Focused
writer/font/reading-order CTest passed **3/3**. The writer suite passed **49/49
internal QtTest cases**, including three new font cases; the dedicated inspector
passed **7/7 internal cases**, including setup/cleanup. Portable checks passed
**26/26** locally on Mac. Full Mac regression passed **104/104 CTest checks in
280.29 seconds**; core and EPUB workspace checks passed in **64.39 / 25.58
seconds** under their unchanged 90-second limits. The final build reports no
work to do. Existing deployment-target/font/offscreen/sandbox charpalette
warnings remain. These are not native Windows/Linux, reader, screen-reader,
EPUBCheck-font-package or Indic visual acceptance results.

The checklist now records partial progress and a dated evidence entry, without
adding a verified tick (still 14/44). Its latest-validation date is record-driven
instead of hardcoded, so later updates remain honest. Generator consistency and
the standalone checklist interaction/Light-Dark/narrow-layout browser checks
were rerun after the update. Software logs use
`/private/tmp/apscribe-epub-font-{package-focused,portable,regression,final-build,final-install,noop-build}.log`.

Modified files: `scribus/epubfont.h`, `scribus/epubexport.{h,cpp}`,
`scribus/tests/epubfontfixture.h`, `scribus/tests/epubfonttests.cpp`,
`scribus/tests/epubexporttests.cpp`, `scribus/tests/CMakeLists.txt`,
`ci/portable/{CMakeLists.txt,check_windows_projects.cmake}`, the 2019/2022/2026
MSVC project/filter header registrations, `ci/README.md`, this journal,
`ci/render-epub-checklist.mjs` and the JSON/generated HTML/Markdown checklist.
Suggested later commits: `EPUB: validate opt-in full-font assets and package CSS
resources` and `Tests: cover font metadata, permission bounds and package safety`.
Version stays 2.0.1. Changes remain local; no commit/push/release, installed-app
replacement, native theme change or real document save was made. The rebuilt
test app remains `/private/tmp/apscribe-epub-2026-11-03-stage/Apscribe.app`.

### Export-dialog font snapshots and shared preflight (20 November 2026)

The new **Fonts** section exposes the existing opt-in full-font backend. It
lists the CSS family/static-face bindings actually emitted by included body,
table and note runs, not every installed or document font. Each face indicates
whether a snapshot is selected or reader fallback is expected. Enable Preserve
supported text appearance, choose a matching standalone file, review its vendor
licence/notices, explicitly confirm permission, then Add Font Snapshot. The
existing conservative metadata/permission/FreeType checks still apply; the UI
does not promise a licence grant, glyph coverage or correct specialist shaping.
Collections, variable fonts and unsupported weights/styles remain out of scope.

Rejected additions leave existing snapshots intact. Changing the selected face
or path clears permission; each Add attempt consumes confirmation. Remove and
Remove All affect only this dialog, never installed fonts or source documents.
Turning appearance off omits all snapshots without losing the in-dialog list;
turning it back on revalidates them against current content. Explicit Reset
clears snapshots/path/permission. They are never retained in session setup,
Go-to-Source drafts, presets, SLA or preferences, and Cancel/reopening discards
them. The UI explains this separately from other remembered export settings.
Add captures original bytes: later disk changes do not silently replace them.

`usedFontFaces` and `fontAssetsValidationError` now share emitted-face and asset
validation between the writer, dialog and document preflight. Unused/duplicate
bindings, bad permissions and invalid assets surface as `font-assets` errors
before export. Preflight no longer incorrectly says no fonts are embedded when
explicit snapshots are present. Missing unselected faces remain fallback, not a
new mandatory-embedding blocker. Existing no-font exports and Python signatures
remain unchanged; Python font-selection options are still pending.

The header-only Qt Widgets panel has native CMake tests and registrations in
all three MSVC project/filter pairs, checked by the portable contract. New tests
cover body/table/note bindings, permission gating/reset, malformed/restricted and
mismatched fonts, duplicate rejection, source-file replacement after Add,
original ZIP bytes/CSS/manifest, changing publication bindings and clearing
snapshots, plus keyboard and synthetic Light/Dark/large-font layouts. Authored
empty-.notdef fixtures are not real-font or reader proofs. A full-application
case exercises document preflight, export through the actual dialog, reopening,
Reset/Cancel and source nonmutation; the responsive dialog case now includes
the enabled Fonts page. No user document or normal application theme is changed.

Initial verification: the isolated panel suite passed 10/10 internal QtTest
cases, and portable checks passed 26/26 locally on Mac. Fresh full application
build/integration/regression results are recorded below when available; these
initial results do not close F01/F02 or the phase. Configure needed the existing
Homebrew ICU pkg-config directory supplied explicitly; no dependency was
installed or upgraded. An initial body/table run-type compile mismatch was
corrected by using shared appearance bindings rather than conflating run types.
Qt remains 6.11.2 and app version 2.0.1. No commits, pushes, releases or installed
application replacement was made by this slice.

Final verification: the application/plugins rebuilt and installed in the new
temporary stage. The first focused run passed 8/8 in 36.50 seconds. The initial
full regression ran all 106 CTest checks in 730.73 seconds: 104 passed; the
standalone `epub_workflow_dialog` and its copy in `workspace_verification_epub`
failed the same older assertion requiring six sections. It was corrected to
require and visit **all seven** sections, with individual assertions for the
other workflow outcomes; those outcomes were not relaxed. After rebuilding,
all 10 targeted/corrective checks passed in 55.77 seconds, including both failed
checks, font inspection/writing/panel, session/preset and responsive cases. This
is full-run coverage plus corrective reruns, **not a new single 106/106 full run**.
No production logic changed after the full run; the subsequent changes tightened
the tests. Core workspace passed in 70.19 seconds and the corrected EPUB
workspace in 28.79 seconds, under their unchanged 90-second limits.

The final panel suite passed 11/11 internal cases, including an additional
scroll-container test. Settled-layout checks confirm no horizontal scrollbar
on the font page; the earlier immediate capture was transient layout state,
not masked by hiding a scrollbar. The settled font screenshot and Light/Dark,
normal/doubled-font 760 × 480 proofs were generated and the font-page capture
visually reviewed. Accessibility-enabled offscreen font/responsive checks passed
7/7 internal cases; these are not native desktop or screen-reader acceptance.
Portable checks passed 26/26 locally on Mac in 13.52 seconds. The final build
reports `ninja: no work to do.` Existing deployment-target/font/offscreen and
sandbox charpalette warnings remain; no native Windows/Linux runtime,
EPUBCheck font package, real-font shaping or independent-reader acceptance was
performed. No user document, installed font or installed application was altered.

The checklist records the verified GUI substep while keeping F01/F02 partial:
Python font options and real-font/reader proofs remain open. It still has 14/44
verified checkpoints; generator consistency passes. Logs are
`/private/tmp/apscribe-epub-font-ui-{build-verified,regression,layout-focused,corrective,portable,accessibility,noop}.log`.
Screenshots are under the build's `scribus/tests/output-epub_font_dialog` and
`output-epub_responsive_dialog`. The current local test app is
`/private/tmp/apscribe-epub-2026-11-20-stage/Apscribe.app`. The old 3 November build
was removed during the requested cleanup. Initial configuration also needed
the staging **parent** as CMake's install prefix for the existing app-test
harness; the first nested-bundle test paths were corrected by reconfiguration,
not by copying binaries into an incorrect layout.

Modified files for this slice: `scribus/epubexport.{h,cpp}`,
`scribus/epubdocument.cpp`, `scribus/scribus.cpp`, new
`scribus/ui/epubfontpanel.h` and `scribus/tests/epubfontpaneltests.cpp`,
`scribus/tests/testWorkspaceVerification.{h,cpp}`,
`scribus/tests/CMakeLists.txt`, `ci/portable/check_windows_projects.cmake`,
the 2019/2022/2026 MSVC project/filter header registrations, this journal,
`ci/README.md`, and the JSON/generated HTML/Markdown checklist.
Suggested later commits: `EPUB: expose explicit font snapshots and shared
preflight validation`, `Tests: verify font controls, package bytes and export
lifecycle`, and `Docs: update EPUB verification evidence and remaining gates`.
The user worktree's unrelated changes are preserved. No commit, push, release
or version bump was made; Phase 7 is still in progress.

### Python font options and per-call permission (20 November 2026)

`epubMixedReadingOrderPreflight`, `exportEpubTextOnly` and
`exportEpubTextAndImages` now accept a final optional `fonts` argument. Their
existing positional ordering is unchanged; these three functions also accept
their documented argument names as keywords. The text-story-order-only probe
retains its old limited role/signature; use mixed preflight for font bindings.
Omitted/None/empty fonts means no assets, and successful no-font export result
dictionaries retain their original status/detail shape.

Each entry must contain exactly `path` (absolute string), `family` (an exact
supported internal Unicode name), `bold` and `italic` (actual bools), and
`licenceConfirmed` (actual True for this intended distribution). Nonempty fonts
requires `preserveTextAppearance=True`. The bounded list/tuple and all entry
shapes, types, Unicode, bindings and consents are validated before any font is
read. Dictionary traversal does not invoke custom key equality, general
iterators or truth conversion. Duplicate option bindings fail before reading;
each file then goes through the shared read/permission/structure/FreeType
validation. The existing 32-asset / 32-MiB-per-file / 128-MiB-publication bounds
remain in force. No permission is inferred from technical flags or stored in
application preferences, SLA, style metadata or session setup.

Mixed preflight returns `fontFaces` (family, bold, italic, embedded) for included
CSS text, and `fontAssets` (family, bold, italic, controlled relative fileName,
mediaType and byteSize). They contain no source path or raw font bytes. These
are plans: callers must check status/issues before export; neither a selected
binding nor a ready plan certifies glyph coverage or rendering. Successful
font exports include the same summaries. Unsupported/restricted files and
invalid options raise TypeError/ValueError (including Unicode errors).
Unused assets or duplicate payloads are publication `font-assets` errors in
mixed preflight and invalid-input export results, before output is created.

For example, after choosing a candidate file and reviewing its licence/notices
for this distribution, an automation can explicitly supply:

```python
faces = scribus.epubMixedReadingOrderPreflight(
    preserveTextAppearance=True)["fontFaces"]
# Choose the actual intended face, not necessarily the first in a real book.
face = faces[0]
fonts = [{"path": absolute_font_path, "family": face["family"],
          "bold": face["bold"], "italic": face["italic"],
          "licenceConfirmed": permission_for_this_distribution}]
report = scribus.epubMixedReadingOrderPreflight(
    preserveTextAppearance=True, fonts=fonts)
# Inspect report['status'] and issues first; no preflight byte/permission cache.
```

The caller supplies both the absolute path and the explicit permission bool;
the example does not discover or approve fonts. Each invocation snapshots and
validates the file afresh. A later export does not reuse preflight's old bytes
if a file is removed/replaced. This differs intentionally from a single GUI
dialog's explicit Add snapshot, which remains fixed until removed or closed.
The original full bytes, including font metadata, are preserved; no font is
installed, renamed internally, subsetted, converted or obfuscated. Unselected
faces/missing glyphs may fall back, and reader overrides remain possible.

The new installed-plugin `epub_font_api` test covers both exporters, named and
legacy positional calls, default/None/empty no-font compatibility, strict types
and field sets, per-call permission, no-document guards, missing/oversize and
malformed/restricted/mismatched files, duplicate bindings/payloads, unused fonts,
exact font ZIP bytes/CSS/manifest, no overwrite, fresh re-read, no held input
dictionary references, source text/font/attributes/styles and SLA reopening.
It also checks the mixed image-plus-font result branch. All font fixtures are
authored structural empty-.notdef files, not real typography or reader proofs.
No third-party font was installed or copied into the repository. Full-run,
isolated rerun and supplemental results are recorded below.

Verification-harness follow-up: the initial 107-check run passed 106 checks in
471.58 seconds; the non-EPUB core workspace aggregate hit its existing
90-second wall-clock limit while continuing through clipboard data rows, with
no reported assertion failure. An isolated rerun also hit the same limit.
This is recorded rather than presented as a passing full run. It does not
establish a font-API causality or an application-performance diagnosis.

The bounded test-run structure now divides the automatically discovered core
functions into deterministic alternating `core-a` / `core-b` halves. CTest's
existing `workspace_verification` runs core-a; new
`workspace_verification_core_b` runs core-b, with independent preferences.
Both retain the original 90-second per-process limit; EPUB's limit remains
90 seconds. All QtTest data rows, providers and lifecycle hooks remain active.
No case-name allowlist or skip was introduced. The original unsharded `core`
selector remains available as a manual diagnostic, not a timed CTest aggregate.
This is not a performance improvement to the application, nor long-session
memory certification. A local Linux workflow regex update includes the new
group and font API check; no workflow was launched or GitHub state changed.

Portable partition tests assert complete, disjoint coverage, balanced odd-sized
halves, and lifecycle/non-test exclusion. The installed app's focused run
passed 6/6 checks in 154.84 seconds: core-a 43.38 seconds, core-b 59.14 seconds,
EPUB 30.99 seconds, font API 20.53 seconds plus setup/partition unit checks.
Log inventories confirm **21 + 21 + 24 = 66 unique** functions across the three
groups, exactly matching the former 42-core / 24-EPUB inventory. Actual selector
guards reject extra QtTest arguments with a partition, duplicate selectors,
unknown `core-c` and internal `all`, with normal exit status 1 and no test cases
run. Portable checks passed 26/26 locally in 4.03 seconds. The added supplemental
image-plus-font and exact NoDocOpenError assertions passed through the real
plugin. The test script's initial case-sensitive warning-text expectation was
corrected to check the same warning semantics independent of capitalization.

Modified files for this slice: `scribus/plugins/scriptplugin/cmdepub.{h,cpp}`,
`scriptplugin.cpp` method registrations, new
`scribus/tests/scripts/test_epub_fonts.py`, `scribus/tests/CMakeLists.txt`,
`scribus/tests/workspacepartition.h`, `scribus/tests/workspacepartitiontests.cpp`,
`scribus/tests/runtests.cpp`, `.github/workflows/phase5-linux-runtime.yml`,
`ci/README.md`, this journal and the checklist verification record/generated
documents. Suggested later commits: `EPUB: expose per-call font options and
face summaries in Scripter`, `Tests: cover font API validation and preserve
complete bounded workspace coverage`, and `Docs: record font-controls
verification and remaining real-font acceptance gates`.

Final verification: **108/108** checks passed in the single complete Mac CTest
run, in 489.54 seconds. Core-a/core-b/EPUB workspace checks passed in
49.60/58.62/29.98 seconds and the installed-plugin font API check in 2.76 seconds.
The final rebuild reports `ninja: no work to do.` Scoped whitespace review is
clean. Logs: `/private/tmp/apscribe-epub-font-api-final-regression.log`,
`/private/tmp/apscribe-epub-font-api-partition-focused.log` and
`/private/tmp/apscribe-epub-font-api-partition-portable.log`.

The checklist now marks F01 (controls and permission policy) verified, **15/44**
checkpoints. F02 remains partial: real TTF/OTF packages, EPUBCheck and independent
reader proofs are next, followed by actual face/glyph-coverage and Indic/RTL
acceptance. Structural empty-.notdef fixtures cannot close those gates. No
normal native Mac GUI, Windows/Linux runtime or screen-reader acceptance was
performed here. Existing deployment-target/font/offscreen and charpalette
warnings remain. App version 2.0.1, Qt 6.11.2 and Python 3.14.7 are unchanged.
No installed app/font or user document was changed. No commit, push, release,
GitHub workflow or version bump was performed; Phase 7 remains in progress.

### Actual static fonts and external package validation (20 November 2026)

Added the opt-in `epub_real_fonts` acceptance test around the shared production
writer. This slice changes test infrastructure/documentation, not application
export logic. Ordinary test builds have no external-font download/dependency or
silently skipped real-font case. Explicit `APSCRIBE_EPUB_REAL_FONT_DIR` enables
the separate target/test; absent/altered assets or licence fail. Preparation and
cross-platform CMake invocation are documented in `ci/README.md`.

The actual fixtures are eight unchanged files (Regular, Bold, It and BoldIt in
both TTF and OpenType-CFF) from Adobe's open-source
[Source Serif repository at pinned commit 80d3f889](https://github.com/adobe-fonts/source-serif/tree/80d3f8894c09c937bebfa9011247d2e1c79fd6f4).
The test checks SHA-256 for all fonts and the complete upstream
[copyright/SIL OFL 1.1 licence](https://github.com/adobe-fonts/source-serif/blob/80d3f8894c09c937bebfa9011247d2e1c79fd6f4/LICENSE.md),
then checks scalable outlines and charmap entries for the selected
Latin/Greek/Cyrillic sample. This is not general character coverage or shaping
acceptance. No font is installed or added to the source repository.

Three retained publications cover all-TTF, all-OpenType-CFF and mixed formats.
Each uses all four family/400-or-700/normal-or-italic bindings in body text and
semantic table cells, and bold italic in a footnote. All four packaged payloads
are compared with source bytes, exact manifest media types and CSS references;
no additional font resource or obfuscation is present. Source bytes and existing
output remain unchanged, and CSS has no private font-source path. The complete
copyright/licence is retained as a readable Font licence chapter **inside each
EPUB**, not merely abbreviated in rights metadata or supplied as an external
sidecar. The source font files/naming metadata are never rewritten.

All three initial proof packages passed
[EPUBCheck 5.4.0](https://github.com/w3c/epubcheck/releases/tag/v5.4.0) with
**0 fatals, 0 errors, 0 warnings and 0 infos**. JSON reports detect all four
embedded faces. The official validator ZIP matches its published SHA-256;
it is used only in the temporary test area with existing OpenJDK 26.0.2.1, not
installed or integrated into the app. This validation does not claim a new EPUB
format target or final all-content conformance certification.

The [durable acceptance record](epub-real-font-acceptance-2026-11-20.json)
identifies upstream/validator versions, exact proof hashes, retained directory
and unverified scope. Initial packages and validator JSON/logs are at
`/private/tmp/apscribe-epub-2026-11-20-build/scribus/tests/output-epub_real_fonts/source-serif-TYbtOU`.
Fixture/validator downloads are under
`/private/tmp/apscribe-epub-real-fonts-r2GHwx`. Each subsequent test invocation
retains a new unique proof directory, never overwriting the recorded validated
set. Removing temporary proofs later leaves this historical record, not a
claim of final-package acceptance; regenerate before final phase closure.

Verification so far: the app/test targets rebuilt and installed to the existing
temporary stage. The first opt-in run passed all three data rows (5 internal
QtTest cases including setup/cleanup) in 1.22 seconds. Eight focused checks
passed in 12.62 seconds, including the installed Scripter and actual dialog
font paths and responsive workflow. A final strengthened proof test also passed
in 1.32 seconds, now explicitly checking the exact number of font ZIP resources
and no source path in CSS. A negative invocation with the correct licence but
missing fonts exited 1, with a hash assertion and **0 skipped** cases before any
proof output; no implicit system-font substitution. Portable checks passed
26/26 locally on Mac in 2.51 seconds. Final build reports no work remaining.

Independent reader appearance/settings/navigation, real-font source-document/
normal GUI acceptance, further families and fallback/Indic-RTL/screen-reader
proofs remain open. F02 therefore stays partial/unticked and the checklist
remains **15/44**, with no scope removed. There was no native reader/Books
operation, font installation, user-document change or installed-app replacement.
Existing deployment-target/font/offscreen warnings remain. Version 2.0.1,
Qt 6.11.2 and dependencies are unchanged; no commit, push, workflow or release.

Modified files for this slice: new `scribus/tests/epubrealfonttests.cpp`, opt-in
registration in `scribus/tests/CMakeLists.txt`, `ci/README.md`, this journal,
new `doc/epub-real-font-acceptance-2026-11-20.json`, and the checklist
JSON/generated HTML/Markdown. Suggested later commits:
`Tests: add opt-in pinned real-font EPUB package proofs` and
`Docs: record real-font EPUBCheck results and remaining reader gates`.

Final Phase 7 regression: **44/44** selected checks passed in 182.34 seconds
(43 phase-labelled tests plus required installed-app setup). This includes the
EPUB workspace aggregate and all current phase-labelled export paths. The
preceding slice's 108/108 whole-app run remains separate evidence; this is not
a new 109/109 whole-app run. Logs are
`/private/tmp/apscribe-epub-real-font-{configure,build,review-build,install,focused,regression,final-focused,phase7,portable,missing-fixture}.log`.
Scoped diff/whitespace review passes and regenerated checklist documents match
their JSON record. No phase-completion or additional checkpoint tick is claimed.

### Bounded character-map coverage and actionable fallback (20 November 2026)

The shared writer model now provides `fontCoverageWarnings` for explicitly
selected valid snapshots, and mixed preflight surfaces those findings in the
export dialog/Python report. Both Python exporters append the same warnings to
successful result details without changing default/no-font shapes. This is a
diagnostic addition, not new automatic font selection or document mutation.
Invalid assets retain their existing blocking `font-assets` handling; coverage
findings are **non-blocking warnings**. The exporter's package/content/CSS policy
is unchanged. No missing-font substitution or glyph replacement is invented.

`font-missing-glyphs` names the exact family/static weight/style and counts
distinct missing Unicode character-map entries across body, table and note
runs, with at most eight `U+` examples. `font-reader-fallback` names examples of
included authored faces lacking a selected matching snapshot; it does not infer
which reader font will be used or promise successful fallback.
`font-coverage-incomplete` covers unavailable Unicode maps, transformed/small-caps
text and bounded inspection. No source path or raw font byte is added to these
reports, preferences or SLA metadata.

Inspection explicitly selects a Unicode charmap through FreeType rather than
mistaking a non-Unicode map for coverage. Supplementary characters are treated
as complete scalars, not surrogate halves. Controls, joiners/format characters
and the U+FE00–FE0F / U+E0100–E01EF selector ranges are not independent glyph
requirements; sequence/shaping behavior and other default-ignorable/variation
cases remain unverified. CSS uppercase/small-caps runs are reported
incomplete rather than checked only against untransformed source characters.
There is a 1,048,576-scalar inspection budget and 16,384 distinct scalars per
selected face. The remaining text is explicitly unverified when a bound is hit;
at most 32 selected assets are inspected and no installed fonts are scanned.
The relevant primary references are the
[FreeType character-mapping API](https://freetype.org/freetype2/docs/reference/ft2-character_mapping.html)
and [CSS font fallback model](https://www.w3.org/TR/css-fonts-4/).

No-warning output is **not** proof of complete glyph/outline coverage, correct
shaping, generated list/note labels, captions/reader defaults, locale-dependent
case transformations, variation sequences, missing-mark placement or reader
behavior. Original generic appearance warnings remain conservative. The initial
scope is static 400/700 normal/italic fonts; other weights/formats/instances and
broader fallback authoring remain separate work. Source text, native fonts and
print layout are unchanged. Findings are per-face publication summaries, not
source-paragraph navigation or a complete default-ignorable/variation model.

Tests add supplementary/repeated/control/format and Telugu examples, shared
body/table/note deduplication, missing face, transformed text, both work bounds,
absent Unicode map, invalid assets and no-font guards. The actual installed
Scripter tests assert warning severity/code/examples, continued successful
export through both entry points and existing source/SLA nonmutation. Actual
Source Serif TTF/CFF/mixed proofs have no false missing-character warnings for
the chosen four-face sample, while a deliberately added Telugu character yields
`U+0C15` under the Latin face. This is a controlled gap test, not Telugu shaping
acceptance or a recommendation to use that Latin font for Telugu.

The first build exposed a Qt overload ambiguity in a two-literal warning append;
it was corrected with the explicit warning type, then rebuilt successfully.
The six focused checks passed in 19.94 seconds. A subsequent test-only adjustment
keeps the deliberately modified real-font run and block text consistent; that
test was rebuilt before the whole-app regression. Portable checks passed 26/26
locally on Mac in 3.06 seconds. Final whole-app results follow below.

Calibre/Thorium reader executables were not found in the inspected Applications/
command inventory; no reader was installed or launched and no Books library was
changed. This is not a claim that no reader exists elsewhere. Reader engines,
normal GUI/platform and specialist Indic/RTL acceptance remain open. F03 now
records this partial diagnostics substep; no checkpoint or phase is closed.

Modified files for this slice: `scribus/epubexport.{h,cpp}`,
`scribus/epubdocument.cpp`, `scribus/plugins/scriptplugin/cmdepub.{h,cpp}`,
`scribus/tests/epubexporttests.cpp`, `scribus/tests/epubrealfonttests.cpp`,
`scribus/tests/scripts/test_epub_fonts.py`, `ci/README.md`, this journal, and
the checklist JSON/generated documents. Suggested later commits:
`EPUB: report bounded character-map gaps and unembedded face warnings`,
`Tests: verify coverage diagnostics and preserve non-blocking export`, and
`Docs: record coverage scope and outstanding reader acceptance`.
App version 2.0.1/Qt 6.11.2 are unchanged. Work remains local; no commit, push,
GitHub workflow, release, installed-app/font change or user-document edit.

The whole-app run regenerated its real-font proofs under
`/private/tmp/apscribe-epub-2026-11-20-build/scribus/tests/output-epub_real_fonts/source-serif-eqIEmu`.
All three passed external EPUBCheck 5.4.0 again with 0 fatals/errors/warnings/infos.
Each file has its unchanged-font receipt and full validator JSON/log alongside it.
SHA-256 identities for this exact post-diagnostics proof set:

- `static-ttf.epub`: `2e52d76611db301fc1322c417cdcf4781c24150c7073ae4040bcd3745c7265b2`
- `static-cff-otf.epub`: `a192093993907ea638f55f66709c32c044b01f0ad462ba0243e54e7f73229be4`
- `mixed-formats.epub`: `14de557a26605b42481ebd9247f295265fd580b0f014ea8d04c86234585f23d6`

These are package validation, not independent-reader, normal GUI or specialist
shaping approval. No font-rendering installation or reader-library sync occurred.

Final verification: the rebuilt/staged Mac app passed **109/109** CTest checks
in a single complete run, 502.34 seconds. Core-a/core-b/EPUB workspace groups
passed in 38.06/53.15/28.42 seconds under unchanged 90-second limits. The expanded
native writer unit and real-font cases and installed Scripter warning assertions
all passed. Portable checks: **26/26 locally on Mac**, 3.06 seconds. The final
build reports `ninja: no work to do.` Scoped whitespace/diff review is clean and
the generated checklist matches its authoritative record. Existing deployment-
target/font/offscreen/charpalette warnings remain; this is not a warning-free
release or native Windows/Linux, reader/screen-reader or Indic/RTL certification.

Logs are `/private/tmp/apscribe-epub-coverage-{build,build2,build3,final-build,install,final-install,focused,full-regression,portable-build,portable}.log`.
The failed initial compile is retained in the first build log; final binaries
are from the successful subsequent rebuilds. F03 is partial and verified
checkpoint count remains **15/44**. Phase 7 remains in progress; no requirement
or final acceptance gate was removed to obtain this result.

### Unicode default-ignorable classification and preservation (20 November 2026)

Corrected two gaps in the new charmap diagnostics: the partial selector-range
test incorrectly treated some nonspacing/default-ignorable characters as missing
standalone glyphs; blanket exclusion of category Cf also missed visible format
characters. The shared inspector now calls the application's existing ICU binary
property API for `Default_Ignorable_Code_Point`. It no longer reconstructs that
property from categories or hand-maintained ranges. See
[UAX #44](https://www.unicode.org/reports/tr44/) and the
[ICU property API](https://unicode-org.github.io/icu-docs/apidoc/released/icu4c/uchar_8h.html).

Default-ignorable characters (for example U+034F, Mongolian/standard/supplementary
selectors, joiners, bidi controls and certain fillers) are not independent
missing-glyph requirements. They are not removed or normalized: source and
exported XHTML retain their exact scalars. A new **non-blocking**
`font-sequence-review` finding names the selected face and up to eight examples,
explaining that shaping, joining, bidi, variation or other layout effects still
need reader review. No sequence support, correct mark placement or fallback
behavior is inferred from property membership or character-map coverage.
Visible format characters and real combining marks are not blanket-excluded.
All existing asset restrictions, per-call permissions and work/example bounds
remain unchanged; no new font substitution or installation is performed.

ICU was already required and linked by the app. Its headers are now explicitly
included in the application CMake include path; an interface dependency links
the existing ICU headers/library into the three isolated writer-based test
targets. No package upgrade/new runtime library is introduced. The inspected
MSVC main project already includes/links ICU; no new project source file is
needed. Native Windows/Linux compile/runtime evidence remains outstanding.
The library's own existing Unicode data governs classification; this slice
does not add a separate versioned range table or claim identical data versions
on untested platforms.

Native tests exercise known default-ignorable representatives across categories,
all 1,114,112 Unicode codepoint positions as the property search domain, and the 4,174 members
reported by local ICU. They assert there is one bounded sequence-review warning,
not thousands of false missing-glyph findings. Twelve visible-format/space/
combining-mark counterexamples remain missing under the empty-glyph fixture,
including U+0600, U+06DD, U+070F and Telugu virama U+0C4D. Source/font bytes and
the actual writer's XHTML are checked unchanged. The earlier missing-character
tests still assert scalar handling, deduplication, work bounds and invalid/no-font
guards. Supplementary-selector text is also preserved through the installed
Python preflight and **both** exporters, with advisory severity and just the
real missing letter in that structural-font sample. The actual export-dialog
test explicitly checks the finding text and enabled Export button.

The unit check passed in 2.32 seconds, followed by **7/7** focused checks in
15.20 seconds (including setup, writer, real fonts, panel, installed Python and
responsive/native dialog paths). Portable checks passed **26/26 locally on Mac**
in 1.50 seconds. All three regenerated real-font sample packages again passed
EPUBCheck 5.4.0 with zero fatals/errors/warnings/infos. They are retained under
`/private/tmp/apscribe-epub-2026-11-20-build/scribus/tests/output-epub_real_fonts/source-serif-AzFLvM`,
with per-file font/package receipts and validator JSON/logs. These samples do
not become reader/shaping proofs because they pass package validation.

The app and tests rebuilt and installed only in the temporary test stage.
No ordinary reader was operated/installed, no Books library changed, and no
user document or installed application/font was touched. Version 2.0.1,
Qt 6.11.2 and existing ICU 78.3 are unchanged. No commit, push, workflow or
release occurred. F03 remains partial, and verified checkpoint count stays
15/44: actual sequences, broader face/fallback authoring, source navigation,
normal GUI/readers, specialist Indic/RTL and platform acceptance remain open.

Modified files for this slice: `scribus/epubexport.cpp`,
`scribus/CMakeLists.txt`, `scribus/tests/CMakeLists.txt`,
`scribus/tests/epubexporttests.cpp`, `scribus/tests/testWorkspaceVerification.cpp`,
`scribus/tests/scripts/test_epub_fonts.py`, `ci/README.md`, this journal and
the checklist JSON/generated documents. Suggested later commits:
`EPUB: classify default-ignorable text using existing ICU data`,
`Tests: retain controls while checking visible formats and advisory export`,
and `Docs: record Unicode classification scope and acceptance evidence`.

Final regression: **44/44** Phase 7-labelled checks plus required setup passed
in 139.33 seconds. The additional inspector, core-a/core-b workspace, shaping
and anchored-object run passed **6/6** including its required setup, in
80.30 seconds. All workspace groups retain their original 90-second limits.
Portable checks: **26/26 locally on Mac**, 1.50 seconds. The two CTest runs share
setup; they are not presented as 50 unique tests, nor as a new whole-app 109-check
run. The preceding slice's 109/109 full result remains separate historical
evidence. No production logic changed after these runs. Final build reports
`ninja: no work to do.` Scoped diff/whitespace review and generated-checklist
consistency pass; existing deployment-target/font/offscreen/charpalette warnings
remain and do not establish a warning-free release.

Logs: `/private/tmp/apscribe-epub-unicode-controls-{build,build2,install,unit,focused,phase7,workspace,portable-build,portable}.log`.
Exact real-font proof-set SHA-256 values (validator JSON/logs alongside):

- `static-ttf.epub`: `ab71bbf1a10c7eb28539ee5a8acc17c79b7a71790abe2148f1d5e34354586afd`
- `static-cff-otf.epub`: `260e290e2fd877c3877d5dbce90c1344842a67b3a9346e9f5e353218d00373d6`
- `mixed-formats.epub`: `b72fa03c41bed0e9a8174ce2befeeb70e50693097169c8348ca3b5be8a00a57b`

The authoritative checklist records E10 and the narrower verified substep;
F03 remains partial and Phase 7 remains in progress. No completion gate was
waived or user/specialist/native reader approval inferred from these passes.

### Bounded run-local variation mapping (21 November 2026)

Added optional Unicode variation-mapping inspection to explicit selected-font
diagnostics. Generic VS1–VS256 selectors are queried against the selected
snapshot using FreeType's existing format-14 API when their base is adjacent
within the **same** source text run. The returned glyph must be nonzero and
within the face's glyph count. This checks a font declaration, not outline
appearance, registered-sequence validity, glyph shaping or reader behavior.
The primary references are the
[FreeType variation API](https://freetype.org/freetype2/docs/reference/ft2-glyph_variants.html)
and [OpenType cmap format 14](https://learn.microsoft.com/en-us/typography/opentype/spec/cmap#format-14-unicode-variation-sequences).

`font-variation-mapping` warns when an inspected local pair has no usable
explicit mapping, with up to eight pair examples and the selected face. Its
text explicitly permits export and does not diagnose unsupported/invalid text:
ordinary glyphs, shaping rules or fallback may still be used. A declared
default or non-default mapping avoids a false ordinary-base missing warning
for that pair, even when the ordinary base entry is absent. Crucially, the base
is not cached as independently covered; an ordinary occurrence elsewhere still
gets its normal character-map check.

`font-variation-context` warns about generic selectors without an eligible
adjacent base in the same run. Style/font boundaries are **not** treated as proof
of orphaned or invalid text. Control/default-ignorable characters, repeated
selectors and malformed Unicode break local eligibility. Context is not guessed
across runs, paragraphs, table cells or notes. Mongolian/contextual selector
behavior remains under the generic sequence-review policy, not classified from
the absence of a queried generic mapping. Small-caps/uppercase cases retain
their incomplete-inspection handling. All source and XHTML scalars are preserved.

A per-face cache bounds mapping queries to 4,096 distinct pairs, in addition to
the existing 1,048,576-scalar scan and 16,384 ordinary-scalar bounds. Hitting a
bound reports `font-coverage-incomplete`; it does not falsely certify the rest.
Eight example pairs and eight context-selector examples keep report size bounded.
Every new finding is **non-blocking**. Existing `font-sequence-review` remains
even for declared pairs; no font installation, fallback substitution, permission
inference, source typography/layout change or new format support is added.

The authored fixture helper can now construct three empty glyphs with a format-12
ordinary map and format-14 default/non-default maps for BMP and supplementary
pairs. Existing fixture defaults remain unchanged. These are deliberately
structural, not a real font, registered-variation sample or shaping/reader proof.
Tests verify all mapping branches, base independence, repeats, absent maps,
control/run/table/note boundaries and the new pair bound. They retain the
earlier full runtime-ICU property sweep and visible-format/combining-mark cases.
Installed Python preflight and **both** exporters verify the new advisory codes,
continued export and unchanged Unicode text; source/font/SLA preservation guards
still run. Python API documentation now identifies the new advisory codes.

Initial build/install and all **7/7 focused checks** passed in 14.23 seconds,
including native writer, real fonts, panel, actual Scripter, font dialog and
responsive workflow plus setup. The same temporary 20 November build/stage
directories are reused for the 21 November source; their names are not a version
or freshness guarantee. The installed application was not replaced. Broader
regression/portable and package results are recorded below when finished.

Modified files for this slice: `scribus/epubexport.cpp`,
`scribus/plugins/scriptplugin/cmdepub.h`, `scribus/tests/epubfontfixture.h`,
`scribus/tests/epubexporttests.cpp`, `scribus/tests/scripts/test_epub_fonts.py`,
`ci/README.md`, this journal and the checklist JSON/generated documents.
Suggested later commits: `EPUB: inspect bounded run-local variation mappings`,
`Tests: cover declared variants, uncertain context and base independence`, and
`Docs: record advisory mapping scope and remaining reader acceptance`.

F03 remains partial and the checkpoint count stays 15/44. Actual reader output,
cross-run mapping/fallback authoring, broader faces and specialist Indic/RTL,
normal native GUI/platform/screen-reader acceptance remain open. Version 2.0.1,
Qt 6.11.2 and dependencies are unchanged. No commit, push, workflow, release,
installed app/font change, Books operation or user-document edit occurred.

Final verification: **44/44** Phase 7/setup checks passed in 128.31 seconds;
the additional inspector/core-a/core-b/shaping/anchored-object run passed **6/6**
including setup in 76.02 seconds. Core-a/core-b took 32.36/34.54 seconds under
unchanged 90-second limits; the EPUB workspace group also passed within its
unchanged limit. Portable checks passed **26/26 locally on Mac**, 1.73 seconds.
Setup overlaps between suites; this is not 50 unique checks or a new whole-app
109-check run. No production code changed after those runs. The final build
reports `ninja: no work to do.` Scoped diff/whitespace review and regenerated
checklist consistency pass. Existing deployment-target/font/offscreen/charpalette
warnings remain; no warning-free release or native Windows/Linux certification.

Three fresh real-font sample packages again passed EPUBCheck 5.4.0 with zero
fatals/errors/warnings/infos. They are in
`/private/tmp/apscribe-epub-2026-11-20-build/scribus/tests/output-epub_real_fonts/source-serif-BiXvMf`,
with exact-font receipts and validator JSON/logs. These are real-font package
proofs, **not** actual-reader or positive real-font variation-rendering proofs.
The format-14 positive cases are authored structural fixtures only.
SHA-256 values for the validated sample set:

- `static-ttf.epub`: `7d03c6950645fdf7cb31d8b62135a20c737ec21c73f9a900a7bdbdf3ecc52ee1`
- `static-cff-otf.epub`: `d9b15768ef91ca0aa96c3291b5a030066413d28199482d2fa156f3277c2838aa`
- `mixed-formats.epub`: `057306644c5ad037ceec6004b5f22a069d613090825b10b0c5a0ab59af4e39cc`

Logs: `/private/tmp/apscribe-epub-variants-2026-11-21-{build,build2,install,focused,phase7,workspace,portable-build,portable}.log`.
Checklist E11 records this verified substep. F03 stays partial and Phase 7 is
still in progress; no reader, Unicode sequence-validity, specialist shaping or
final platform acceptance gate was waived or inferred from these results.

### Font-check findings where fonts are selected (21 November 2026)

The export dialog's Fonts section now includes a grouped **Font checks** summary
and expandable, copyable details. `scribus.cpp` forwards existing preflight
font-prefixed warnings and the font asset error to `EpubFontPanel`; no second
file read or coverage analysis is done for expansion/display. The authoritative
Preflight section remains available and its ready/error policy is unchanged.

The summary distinguishes appearance off, unavailable extraction, no selected
snapshots, stale/unrefreshed results, actual error/warning counts and no current
font-specific findings. No-findings is explicitly not reader/fallback/shaping
approval. Findings are cleared on source/publication or font-selection changes;
disabling appearance and clearing snapshots collapse/hide details, while a
normal current-source refresh preserves the disclosure choice. If the original
document becomes inactive, its old font controls/findings are also invalidated.
No old finding is presented as current for another document.

The read-only plain-text detail view does not parse HTML or activate URLs.
It grows to its document height and wraps long font names/codes at character
boundaries. The existing outer export page owns scrolling; inner scrollbars
are disabled only with explicit full-height/full-line-width assertions, not as
an overflow workaround. Keyboard disclosure, focus, Select All, selection text
and bottom-control reachability are tested. Default font permission, ownership,
no-font defaults and export eligibility are unchanged; nothing is written to
source stories, native styles, preferences, presets or reader libraries.

Initial testing caught two useful layout problems. The original standalone
500 × 1800 component harness compressed wrapped labels at doubled fonts; it
was replaced with the same fixed-width, small scrolling viewport used by the
actual feature, with **stronger** assertions for wrapped-text height and reachability.
Visual review then caught a genuine long-token limitation in the new QLabel
details: the widgets fitted but a long unbroken name was clipped. The final
size-to-document QTextEdit uses explicit boundary-or-anywhere wrapping, remains
read-only/plain-text, and checks each rendered line against viewport width.
The label-based screenshots and earlier passing rectangle-only checks are not
treated as final visual acceptance. New captures show the complete long token.

The first focused run passed 4/5 checks (the component suite had two large-font
rectangle failures); those are retained in its log. Later focused/corrective
runs passed, including the actual native offscreen dialog and existing workflow.
Final validation uses the new scroll/text geometry and keyboard assertions.
The standalone suite has 12 internal cases, including Light/Dark and doubled
fonts, cached asset errors/advisories, source-file replacement without rereading,
appearance/extraction/reset transitions and literal HTML safety. This is not
normal native GUI, screen-reader or EPUB-reader acceptance.

Captures are under `/private/tmp/apscribe-epub-font-checks-ui-2026-11-21-captures`;
the final Light/Dark large-font text wrapping was visually inspected. These are
synthetic palettes/offscreen proofs; they do not certify every native theme,
placeholder style, HiDPI setup or assistive technology. The existing font-dialog
proof is at the build's `scribus/tests/output-epub_font_dialog/font-dialog.png`.
The temporary 20 November-named build/stage is reused for today's source; the
installed application is not replaced.

Modified files: `scribus/ui/epubfontpanel.h`, `scribus/scribus.cpp`,
`scribus/tests/epubfontpaneltests.cpp`, `scribus/tests/testWorkspaceVerification.cpp`,
`ci/README.md`, this journal and checklist JSON/generated documents.
Suggested later commits: `EPUB UI: show cached font findings beside selection`,
`Tests: verify full plain-text wrapping, keyboard access and stale-result guards`,
and `Docs: record font findings UI verification and remaining acceptance gates`.
No commit, push, workflow, release, dependency/version bump, installed app/font
change, Books operation or user-document edit. Version 2.0.1/Qt 6.11.2 remain.
F03 stays partial, 15/44 checkpoints verified; Phase 7 remains in progress.

A subsequent complete Phase 7 selection passed 43/44 in 134.69 seconds; the
EPUB workspace aggregate exposed an older `epubAppearanceDialog` test using
unnamed `findChild<QTextEdit*>()`. With the new details view, that selected the
wrong widget. It now targets the existing named `epubPreflightReport` browser;
all initial-off, warning-before/after and unchanged-source assertions remain.
This is a corrected test selector, not relaxation of the expected appearance
warning or a passing full run. The final rerun below uses the corrected selector
and the final text view/keyboard/line-width tests together.

Final corrected verification: **44/44** Phase 7/setup checks passed in
140.34 seconds. The related inspector/core workspace/shaping/anchored-object
selection passed **6/6** including setup in 119.21 seconds, with both core
groups within their unchanged 90-second limits. Portable checks passed
**26/26 locally on Mac** in 1.64 seconds. Setup overlaps between suites; these
are not 50 unique tests or a new whole-app 109-check run. No production logic
changed after the final corrected build. The final build has no work remaining;
scoped diff/whitespace and generated-checklist consistency pass. Existing
deployment-target/font/offscreen/charpalette warnings remain. No normal native
desktop, Windows/Linux runtime, screen-reader or independent EPUB-reader
acceptance is inferred from these local tests.

Final logs: `/private/tmp/apscribe-epub-font-checks-ui-2026-11-21-{selector-build,selector-install,verified-phase7,verified-workspace,verified-portable,panel-delivery}.log`.
Earlier build/focused/panel/final-phase7 logs retain the initial failures and
intermediate results; only the `verified-*` results above cover the corrected
final UI and selector together. Native component capture files were regenerated
from that final test. This UI-only slice did not change the package writer or
rerun EPUBCheck/reader acceptance; current package-model/Scripter/real-font
tests still ran in the complete Phase 7 selection.

Checklist E12 records the verified UI substep. F03 remains partial, 15/44
checkpoints verified and Phase 7 in progress. No requirement or final sign-off
gate was waived to obtain this result. Everything remains local.

## 21 November 2026 — first real-font reader smoke review

The opt-in proof generator now emits a fresh publication UUID for each package
and a run-labelled title, with both fields in the hash receipt. Unique output
directories alone did not prevent a regenerated book from sharing a reader
identity. These are synthetic-fixture metadata changes only; no production
export code, source document, dependency, installed app or default is changed.
The writer itself emits the new metadata, without ZIP rewriting.

After a successful local rebuild, `epub_real_fonts` passed **1/1** in 0.89 seconds.
Run `90f85428` generated three new Source Serif TTF, OpenType-CFF and mixed-font
packages. Each passed EPUBCheck 5.4.0 with **zero findings**. This focused run
does not replace or rerun the prior wider regression recorded above.

Using the previously approved synthetic import, Apple Books **9.0 (6655)**
listed all three as separate local entries and opened each. Native screenshots
and accessibility text showed a readable first-page heading, all four visible
style variants, accents, Greek, Cyrillic and digits, with no obvious tofu or
clipping in those samples. TTF and mixed-font page turning showed the table's
remaining styled rows and the beginning of the readable Font licence chapter.
TTF left-arrow navigation returned to page 1. No second engine was tested.

This review exposed **unresolved checks**, not reasons to tick the reader gate:

- The TTF footnote call click did not produce a verifiable note/backlink view;
  its left-hand content disappeared temporarily. The package contains the note,
  matching target and backlink, but valid markup/EPUBCheck does not establish
  reader interaction. Reproduce through an inspectable reader before deciding
  whether this is a Books, automation or exporter defect.
- The Controls menu left stale accessibility indices until its exposed Cancel
  action was used. The Appearance button was exposed, but index/coordinate
  attempts did not yield an inspectable panel. Publisher/original-font status
  is therefore unknown. Similar-looking style samples are not evidence that
  the embedded faces were selected rather than reader overrides/fallback.
- Contents-menu navigation, settings changes, full licence pagination,
  specialist Indic/RTL and assistive-technology review remain unverified.

No Books reading preferences were deliberately changed. Only the three new
synthetic entries were opened; existing books and source documents were not
edited. The entries remain in the library and may sync through the user's
Books account, as covered by the earlier approval. Books was left at the
run-filtered search results. Native images were inspected inline, not retained
as repository assets. Exact package identifiers/hashes and per-package scope
are in `doc/epub-reader-acceptance-2026-11-21.json`; validator sidecars remain
beside the temporary proofs. Logs:
`/private/tmp/apscribe-epub-reader-2026-11-21-{build,proofs}.log`.

Modified files in this slice: `scribus/tests/epubrealfonttests.cpp`,
`ci/README.md`, this journal, the new reader record and checklist source/generated
documents. Suggested later commits: `Tests: give EPUB reader proofs unique
publication identities` and `Docs: record limited Books smoke review and open
reader gates`. F02/F03/V03/V04 remain partial, **15/44** checkpoints verified;
Phase 7 remains in progress. No commit, push, release or version change.

## 22 November 2026 — Apple original-font metadata and footnote follow-up

The source/package review found a real interoperability omission: approved
embedded fonts were declared in CSS and OPF resources, but the OPF did not
declare `ibooks:specified-fonts`. Apple's
[Fonts Overview](https://help.apple.com/itc/booksassetguide/en.lproj/itc74d42b31e.html)
and [layout metadata guidance](https://help.apple.com/itc/booksassetguide/en.lproj/itc2cf4d26eb.html)
require this property for embedded fonts. The shared writer now emits the Apple
vocabulary prefix and one true metadata value **only when `book.fonts` is
nonempty** after the existing asset validation. No-font exports, including
appearance-on exports with no embedded assets, do not get this declaration.
Reader overrides remain possible; there is no forced font policy, new font
permission or document/preset mutation.

Tests assert the prefix and exactly one property, absence for both no-font
cases, unchanged original payloads and correct CSS/manifest bindings. Real-font
proofs also assert their actual generated identifiers/titles in the OPF. Existing
footnote/endnote checks now explicitly verify call/target IDs and EPUB semantic
types alongside existing forward/back hrefs. These are structural tests, not
claims that a real reader's backlink was clicked.

The first build invocation used the obsolete lowercase `scribus` target and
was rejected before building. The actual `Apscribe` target and affected test
targets then rebuilt successfully; only existing deployment-target/library
warnings remain. The temporary stage was updated, **not the installed app**.
Focused checks passed **3/3 in 2.92 seconds**. The complete selected Phase 7/setup
run passed **44/44 in 134.84 seconds**, and portable checks passed **26/26 locally
on Mac in 3.11 seconds**. Those suites overlap setup and are not a new whole-app
run or native Windows/Linux certification. Additional note assertions were added
after that full selection; the final focused rerun below covers them. Production
code did not change after the 44-check run.

Run `a8a7dd6a`, retained in `source-serif-DduOgC`, is the exact Books-reviewed
proof set. All three exact packages passed EPUBCheck 5.4.0 with **zero messages**;
receipts, hashes and validator sidecars agree. A later regression invocation
generates its own unique proof set, not a replacement for the imported set.

Apple Books **9.0 (6655)** imported/opened all three fresh packages. They show
readable four-style samples, table content and a six-page layout instead of the
baseline seven pages. In the TTF book, the Original theme and **Font: Original**
were explicitly observed. With the user's approval, applying Avenir Next changed
the preview and full book to sans-serif with different wrapping; applying Original
restored the serif appearance. Dark mode showed readable white text and a blue
note link on black, then **Light was restored and confirmed visually**. No font
size change was made. The baseline Bold Text/layout-customisation switches were
off and were not changed. A filename-only search of normal font directories found
no Source Serif filename; this is not an exhaustive activation inventory. The
metadata fix and visible original/override behaviour are confirmed for these
samples, not native per-glyph tracing, all-face fidelity or general shaping.

A **single footnote popup was visibly confirmed** in the new TTF proof, containing
number 1, the visible return-arrow link and expected bold-italic sample text.
Escape closed it and returned to the unchanged pages 2–3/reference. Pointer/index
activation and later keyboard attempts were inconsistent; a subsequent Space
advanced the book instead of reopening the note. Do not advertise a repeatable
keyboard/screen-reader pass from this observation. The popup exposed an empty
accessibility web area, and attempts to click its visible backlink returned
`AXError.noValue`. **The explicit backlink-click check remains open**; matching
IDs/hrefs and passing EPUBCheck do not establish that interaction.

An independent browser check of the extracted chapter was attempted, but the
browser URL policy rejected the local file before opening it. No local server,
alternate browser, raw browser protocol or other workaround was used. This is
a recorded verification limit, not an exporter failure or an independent EPUB
reader pass. Apple's [popup guidance](https://help.apple.com/itc/booksassetguide/en.lproj/itccf8ecf5c8.html)
matches the existing noteref/aside semantics; no speculative footnote rewrite
was made. Follow up with direct manual backlink confirmation or an accessible
reader, and keep the broader navigation/settings matrix open meanwhile.

The three new approved synthetic entries remain in Books and may sync; existing
books and user documents were not opened/edited. Original font and Light appearance
were restored; Books was left at this run's filtered library list. No font
installation, package upgrade, version change, commit, push or release. Exact
observations/hashes are in `doc/epub-reader-acceptance-2026-11-22.json`.
Logs: `/private/tmp/apscribe-epub-reader-2026-11-22-{build,install,focused,phase7,portable,final-build}.log`.

Modified files for this slice: `scribus/epubexport.cpp`,
`scribus/tests/epubexporttests.cpp`, `scribus/tests/epubrealfonttests.cpp`,
`ci/README.md`, this journal, the new reader record, and checklist source/generated
documents. Suggested later commits: `EPUB: declare embedded original fonts for
Apple Books`, `Tests: cover reader metadata defaults and note targets`, and
`Docs: record font override/restore and bounded footnote verification`.
F02/F03/V03/V04 remain partial; **15/44** checkpoints verified, Phase 7 in progress.

Final stronger note assertions: writer test **1/1 passed in 3.03 seconds**
(`/private/tmp/apscribe-epub-reader-2026-11-22-final-writer.log`). Final build,
scoped review and generated checklist consistency are checked after this result.
No production code changed after the 44-check run; no completion gate was waived.

### Remaining backlink/keyboard review — 22 November follow-up

Rechecked the OTF proof's exact SHA-256 and reopened only
`Apscribe Font QA a8a7dd6a — static-cff-otf`. Right-arrow page navigation reached
the call on pages 2–3. After a fresh reference-index click established the reading
area's focus, Option-Tab visibly outlined call 1. Return alone showed no popup;
the following Space did show the expected native popup, styled note text and
return-arrow link. This corroborates popup rendering in OTF as well as the earlier
TTF observation; it **does not certify a keyboard-only workflow** because initial
focus used a pointer/index action.

The popup still exposed an empty accessibility web area. Clicking that area
dismissed it instead of focusing a backlink. A later batched replay advanced to
pages 4–5 rather than opening a popup. Returning Left visibly restored the note
spread, but the accessibility tree omitted the visible call and retained licence
text from another page. A direct click at the screenshot's call location returned
`AXError.noValue`; the screenshot dimensions were checked as 1024 × 768, not assumed
to be a scaled desktop capture. These are concrete verification limits, not proof
of defective exported markup. The session also lost its active Books binding;
reacquiring it showed Home, from which only the named synthetic proof was reopened.
No crash or cause is inferred from that change.

Direct backlink activation and consistent keyboard activation/return stay **open**.
No speculative writer/UI change is justified by this evidence. Native focus
shortcuts were consulted in [Apple's keyboard reference](https://support.apple.com/en-gb/102650),
but no system settings, full-keyboard-access or screen-reader settings were changed.
The earlier browser policy rejection was not retried or worked around.

Books is left at this synthetic OTF book's pages 2–3 with call 1 visible. The next
manual check is: click 1, click the popup's **1 ↩** link and confirm return to the
same reference spread; repeat three times. Then separately check keyboard-only
focus, activation and return, recording the keys and visible focus. A single popup
or Escape dismissal does not close the explicit backlink/keyboard requirements.

The existing reader JSON now contains this follow-up and exact manual procedure;
checklist E15 records the limitation. Only documentation/generated checklist files
changed in this follow-up. No new imports, preferences, source code, packages,
installed app, version, commit, push or release changed. No build/tests/EPUBCheck
rerun was needed or claimed; earlier results remain historical. Checklist remains
**15/44**, Phase 7 in progress. Suggested later documentation commit:
`Docs: record OTF note popup review and explicit interaction blocker`.

### User backlink acceptance and keyboard-only review — 22 November

The user confirmed the preceding three-repeat pointer/backlink procedure:
“Yes, it returns to the same page every time.” The direct backlink subcheck is
therefore **passed for the user-reported OTF sample**. This supersedes that
sample's earlier unknown; it does not retroactively turn unsuccessful automated
clicks into passes or establish keyboard/all-reader acceptance.

Reopened only the named synthetic OTF book at pages 2–3. Without a reference or
reading-content click, Control-F4, Tab, Option-Tab and Control-F5 did not visibly
focus call 1. A raised reader window and title activation followed by Tab/Option-Tab
also did not provide a usable focus path. Command-F did open the book-search field
with keyboard focus. Two Escape presses closed that transient panel and returned
to the visible spread; Option-Tab still did not visibly focus the note. Working
search keys are not evidence that note activation/return works.

After separate explicit approval, inspected System Settings > Keyboard >
**Keyboard navigation** as **off**, enabled it and confirmed **on**. Returning to
Books, Tab, Control-F5 and title/window activation followed by Tab still did not
produce a usable note focus target in this limited retry. The setting was then
restored to **off**, explicitly confirmed in the native settings tree. No
Full Keyboard Access/VoiceOver settings, key repeat, input sources, dictation or
Books reading preferences were changed. This setting is distinct from Full
Keyboard Access, as explained in [Apple's navigation guidance](https://support.apple.com/en-in/guide/mac-help/mchlc06d1059/mac).

**Keyboard-only note focus, activation, return and repeatability remain unverified.**
The observations do not isolate Books from the desktop-control/focus environment,
and do not establish an exporter bug. No speculative tabindex, scripting or note
semantic rewrite was made. A native manual keyboard review or a separately
approved inspectable-reader/accessibility test remains the next way to close it.

The reader record now separately records the user-confirmed backlink result and
the keyboard/settings attempts. E16 updates the clickable checklist; the broad
reader checkpoints still remain partial, **15/44**, Phase 7 in progress. Only
documentation and generated checklist files changed. No new imports, source code,
builds, automated tests/EPUBCheck reruns, dependencies, installed app, version or
GitHub changes. Earlier test passes remain historical, not new results.
Suggested later commit: `Docs: accept manual backlink result and record restored keyboard test`.

### Thorium keyboard-only note verification — 22 November

The user requested a second EPUB reader and explicitly approved a temporary
Thorium download/run with synthetic proofs only. No dedicated alternative reader
was found in the standard system/user Applications listings (not an exhaustive
disk inventory). The [official stable 3.5.1 release](https://github.com/edrlab/thorium-reader/releases/tag/v3.5.1)
provided an arm64 DMG. Its completed SHA-256 matches the official release API
digest, and disk-image verification passed. The copied app's strict/deep signature
check passed as **European Digital Reading Lab**, team `327YA3JNGT`, with a stapled
ticket. Normal macOS execution assessment accepted it as **Notarized Developer ID**
before launch. Restricted-context mount/security checks initially failed; narrowly
approved read-only mount/assessment succeeded. No protection was disabled or warning
bypassed. The app was copied into the task-specific temporary directory, not
Applications. The bundle reports 3.5.1/arm64 and Electron Framework CFBundleVersion
41.10.7; exact Chromium version was not queried. Thorium is a Readium Desktop
implementation, not another Books window or a browser preview.

Only the exact unchanged **OTF proof** from run `a8a7dd6a` was imported through
Thorium's normal dialog. The empty initial bookshelf, import completion, matching
publication title and runtime version were observed. The reader displayed readable
four-style Latin/accented/Greek/Cyrillic samples, digits and table rows. Its own
pagination differs from Books, as expected for reflowable content; this is not
per-glyph font tracing or full visual-fidelity acceptance.

The following **keyboard-only reading-view test passed**, with no pointer/index
click in the reading content after opening the book:

1. Tab focused **Skip to content**; Return focused the publication heading.
2. Tab focused exported call **1** and automatically brought its page into view.
   Both visible focus and the native target `chapter.xhtml#epub-note-1` were observed.
3. Return opened the expected styled note popup, with focus in its container.
4. Tab focused **1 ↩**, targeting `chapter.xhtml#epub-noteref-1`; Return closed the
   popup and returned to the same source page with focus explicitly on call **1**.
5. Two further Return → Tab → Return cycles repeated that result: **3/3** consecutive
   keyboard backlink round trips, preserving the reference and visible location.
6. Return → Escape closed another popup with call focus restored; Return reopened
   it successfully, and another Escape restored call focus again: **2/2** Escape
   dismissals and successful reactivation after dismissal.

Fresh native accessibility states after each step expose the focused heading,
reference, popup container and backlink, with inline screenshots confirming the
view. No hidden browser protocol, DOM changes or shell UI automation was used.
Thorium was left open at call **1**, focused, with the popup closed. This is a
verified keyboard subcheck for this **exact proof/reader**, not a screen-reader
pass or a diagnosis of Books' still-unverified keyboard route. No exporter bug
was found or speculative source fix needed. Thorium's
[official reading guide](https://support.thoriumreader.com/hc/en-us/articles/26749951794460-Reading-Desktop)
was consulted; the actual Tab/Return/Escape outcomes above are direct observations.

Exact artifact identities, source/signature checks, sequence and scope are in
`doc/epub-thorium-keyboard-acceptance-2026-11-22.json`. The original OTF EPUB's
SHA-256 was rechecked after testing and remains unchanged. The source DMG was no
longer present at the post-test check (no deliberate deletion command was issued);
the mount directory is empty and a detach attempt found no mounted image. No forced
unmount or broad cleanup was performed. The approved temporary app remains at
`/private/tmp/apscribe-thorium-2026-11-22-IlxKUN/Thorium.app` (about 311 MiB), with
its own local reader data and one imported synthetic book. No account sign-in,
catalog/cloud import, reader/system preference change or new privileged reader
permission was requested; default reader network behaviour was not audited.

E17 records the passed subcheck. The broad two-reader/content/settings/mode matrix
remains partial: other Thorium font-format proofs, real documents, endnotes,
cross-chapter notes, font-size/theme/orientation, Indic/RTL, assistive technology,
Windows/Linux and fixed layout are not certified by this short test. No completion
requirement was waived; checklist **15/44**, Phase 7 in progress.

Changes are documentation only: the new Thorium record, the earlier reader record's
current summary, this journal, `ci/README.md`, and checklist JSON/generated files.
No application code, installed Apscribe/fonts, dependencies/version, builds,
automated-regression/EPUBCheck reruns, commits, pushes or releases. Earlier 44/26
passes are not counted as new results. Suggested later commit:
`Docs: verify three keyboard footnote round trips in Thorium 3.5.1`.

### Expanded Thorium reader samples — 22 November

Continued in the same approved temporary Thorium 3.5.1 arm64 installation.
The user separately approved temporary text-size/font/theme changes with restoration.
Five existing synthetic packages were copied without changing their bytes; five
more were retained through the existing production-export test hooks. Exact
paths, hashes, observations and limitations are in
`doc/epub-thorium-matrix-2026-11-22.json` (E18). No real user book was opened.

The clickable checklist now has a **separate twelve-item Thorium sample group**.
Each completed check was updated and regenerated immediately. Ten are complete,
including the earlier OTF keyboard sample; these do not inflate the original
44 phase checkpoints or declare the phase complete.

- TTF and mixed-format four-face body/table samples are readable; each passes
  a keyboard note/backlink round trip with focus restored to its call.
- Recorded Neutral, Original font, 100%, custom text formatting off. Reviewed
  150% Sans in light and Night views, then restored and explicitly confirmed
  Original/100%/Neutral/customisation-off and the original serif appearance.
  Paginated/default alignment/default columns were unchanged. No Books or
  macOS preferences changed.
- Depth-3 contents visibly nests parts, chapters and sections. Top-level Part Two,
  Chapter One and Section A links display their corresponding headings.
  Ctrl+Shift+Left/Right moves Part Two → Chapter Two → Part Two. Reader history
  Back/Forward restores Chapter One/Section A after contents jumps.
- Both rich footnotes and the separate endnote open their distinct bodies;
  each backlink restores its own source call and explicit focus. Long note
  popups scroll. Nested bullets, restarted/compound numbering, Roman/alpha labels
  and the full Endnotes collection continue without merging their list boundaries.
  Rich-note activation/history used pointer controls; font-note cycles used keys.
  External HTTP/mailto annotations were not activated.
- The complete blue/gold PNG cover and authored description are exposed. Reader
  buttons move cover → body → cover. The initial unfocused Right key did not
  advance; no cover keyboard-navigation pass is claimed.
- Fresh image proofs show cropped inline image/text order and ordinary line
  wrapping, two centred enlarged captions, an above-line 60%-width image with
  right-aligned 150% caption, then later text/image content. Tiny uncropped source
  images remain tiny as authored. Three proofs share their fixture title/ID;
  actual opened content and file hashes, not title alone, identify the variants.
- SVG rectangles visibly show the red inline border and borderless above-line
  fill. A two-tier table displays its spanning header, second-tier headers,
  multi-paragraph body cell and following cyclist image. Native accessibility
  exposes the table/column-header span and image descriptions. This is not a
  screen-reader header-association test or colourimetric comparison.

Fresh local results: **4/4** CTests (three exporter integration tests plus their
setup) in **16.42 seconds**; **10/10** exact numbered EPUBs pass EPUBCheck 5.4.0
with **0 fatal/error/warning/info** messages. No production code change or new
whole-suite, native Windows/Linux, orientation or specialist shaping pass is
claimed. Existing floating-object rejection is not reclassified as print-wrap
fidelity. THR-11 specialist/assistive-technology and THR-12 fixed-layout acceptance
remain open; the latter awaits the separate exporter track.

The generator supports the optional reader group while maintaining the original
phase counts, sign-off guard and old personal-review files. Generated HTML and
Markdown remain derived from the JSON record. Broad P7-V03/V04 remain partial;
**15/44 phase gates verified, phase in progress**. Thorium is left at its bookshelf
with eleven synthetic entries including the earlier OTF sample. Temporary
proofs/app/local reader data remain for reproducibility. No installed Apscribe,
fonts, dependencies/version, GitHub writes or releases changed.

Suggested later commits:
`Docs: record expanded Thorium content and restored-settings acceptance`;
`Checklist: track reader samples separately from phase completion gates`.

Final checks: all ten staged hashes match the record, the original five source
copies and selected merged-header copy remain byte-identical, and all ten
EPUBCheck JSON reports contain zero messages. Checklist `--check` passes. Static
JavaScript compilation and a DOM-model harness pass count separation, manual-tick
isolation, old phase-only review restoration, invalid/duplicate IDs, completion-date
guards, storage fallback and safe JSON embedding. These are model/static checks,
not a browser visual pass; the previous local-browser restriction was not retried
or bypassed. Scoped documentation whitespace review is clean. No new build is
needed for these documentation/generator-only changes; the targeted application
tests above used the existing Mac build. Thorium's popup exposes the endnote's
mailto target differently from the full Endnotes section; external handlers were
deliberately not tested or diagnosed, and no related exporter fix is inferred.

### Telugu/Arabic and actual VoiceOver follow-up — 22 November

The user requested the remaining Indic/RTL and screen-reader verification and
explicitly approved temporary VoiceOver/caption-panel changes with restoration.
Results and exact identities are recorded in
`doc/epub-indic-screenreader-2026-11-22.json` (E19). The clickable checklist now
splits that work into granular THR-13–20 subchecks; completed subchecks were
updated/regenerated as evidence arrived, not retrospectively inferred from AX.

Added an **opt-in test only**, `epubscriptreadertests.cpp`, selected through
`APSCRIBE_EPUB_SCRIPT_FONT_DIR` in `scribus/tests/CMakeLists.txt`. It uses the
production EPUB writer with external pinned static Noto Sans Telugu 2.005 and
Noto Naskh Arabic 2.021 Regular fonts, checks exact licence/font hashes, GSUB/GPOS
presence and visible-scalar coverage, and retains uniquely identified books.
Original full fonts and notices stay unchanged; no font installation, source
document change, subsetting, obfuscation or binary added to Git. The entire OFL
notice is human-readable inside each EPUB. Telugu's official release provides
no API asset digest, so its recorded SHA pins the downloaded artifact only;
Arabic's archive digest matches the official API. See `ci/README.md` for source
links, directory layout and opt-in cross-platform commands. No new dependencies
or platform-specific production paths were introduced.

The exact imported samples are **Apscribe Script QA telugu 16479d36** and
**Apscribe Script QA arabic 1cea8e01**. Reader screenshots and native text show
the conjuncts/marks, ZWJ/ZWNJ variants and mixed ABC/digits. Writer tests assert
unchanged font/text bytes, paragraph direction, footnote semantics, complete
licence text and no-overwrite/source-font nonmutation. Both exact original and
staged-copy hashes match receipts and pass EPUBCheck 5.4.0 with zero messages.
Font tables and character coverage alone are explicitly not a shaping pass.

Actual **user-reported VoiceOver evidence**, Thorium 3.5.1 / VoiceOver 10 (993),
macOS 27.0.1 (26A434):

- User confirms VoiceOver was active and speaking. The OTF proof heading,
  reaching note call 1, reading its popup and backlink to the same call all work.
- The merged two-tier table can be entered with useful Name/Alpha-or-12 header
  context when moving through the Arabic and multi-paragraph One/Two cells.
- English image descriptions are spoken; the decorative cyclist is skipped
  (separately and explicitly confirmed).
- User approves visual Telugu conjunct/vowel/joiner variants, actual Telugu
  speech and note return in the `te`-labelled book.
- User approves visual Arabic joining/marks/mixed-number order, actual Arabic
  speech and note return in the `ar`-labelled book.

Those are accepted only for the named samples. No automated audio capture,
independent linguistic audit, every-script/voice/font certification or Windows/
Linux screen-reader run is claimed. The screen-reader TTS button was not used
as a substitute for VoiceOver.

**Open finding:** in the English-labelled inline-image fixture, VoiceOver reads
the English descriptions but fails to pronounce their Telugu portion. Inspection
confirms the authored Telugu survives in `alt`, with book-level `lang=en` and no
image-local language annotation. The separate `te` book speaks Telugu correctly.
This narrows the case but does not prove a font or speech-engine defect, nor does
it justify automatic language guessing. Per-content language authoring/export
and renewed speech verification remain THR-20; no production fix was implemented
in this verification step. THR-11 and P7-A04 remain partial, not waived. User
visual acceptance of the two full-font samples closes P7-F04 within that stated
scope; other scripts/styles/adapters remain distinct work.

Restoration was deliberately verified: baseline VoiceOver was off; caption-panel
preference was already on at 22pt, Braille Automatic, keyboard navigation off.
App inventory, native toggle and automation session reports disagreed during
startup, and binding the VoiceOver app timed out; that is not evidence of a
screen-reader/exporter failure. A shortcut restoration attempt was inconclusive.
The final direct System Settings action showed **Off**, and the user explicitly
confirmed speech stopped and the caption panel disappeared. Caption preference,
22pt and Braille Automatic remained unchanged. No extra toggle after confirmation,
no VoiceOver scripting/security permission changes. Apple's
[VoiceOver control guide](https://support.apple.com/en-mide/guide/voiceover/vo2682/mac)
was consulted; actual acceptance rests on observed state and the user reports.

Fresh validation: new proof/writer targets and the Apscribe target build succeed;
focused tests **2/2 in 2.47s**; final local Mac Phase 7/setup suite **45/45 in
168.00s**. Existing macOS deployment-target/dependency warnings remain and are not
new platform certification. No whole-app test-suite or native Windows/Linux pass
is inferred. Checklist **16/44 phase gates**, **17/20 reader subchecks**; fixed
layout and mixed-language alt speech remain open. Two synthetic books were added
to the approved temporary Thorium (13 entries); fonts/proofs/app/local reader data
remain for reproduction. Version 2.0.1/Qt 6.11.2 unchanged. No installed app/font,
user documents, GitHub push/commit/release or unrelated refactor.

Suggested later commit:
`Tests: add pinned Telugu Arabic EPUB proofs and scoped VoiceOver acceptance`.

### Explicit image-description language — 25 November

Closed the English-book/Telugu-image-description speech case with explicit
authoring, not automatic script/language inference. A normal-page image stores
`scribus:epub-image-alt-language` in existing SLA object attributes. Blank means
inherit. A bounded, Qt-only BCP 47 syntax validator accepts script/region,
variant, extension/private-use and grandfathered forms, rejects malformed or
duplicate variants/extensions, and rejects non-ASCII lookalikes. It does not
claim language-registry membership or availability of a reader voice.

The metadata follows ordinary, inline and isolated above-line images through
document extraction and neutral reading order. The writer emits matching `lang`
and `xml:lang` on the meaningful `img`, not its paragraph, figure/caption or
decorative image. Old documents with no override keep their previous output.
The implementation follows XHTML's local language inheritance approach described
in the [EPUB language guidance](https://idpf.github.io/a11y-guidelines/content/xhtml/lang.html);
image alternative text remains plain authored text as described in
[W3C H37](https://www.w3.org/WAI/WCAG22/Techniques/html/H37.html).

The setting is exposed in the image Inspector and as an editable column in
the bulk image-description review. Bulk changes validate atomically, preserve
unchanged rows, cancel drafts and share the existing undoable metadata mechanism.
The direct language setter is also undoable and preserves unrelated attributes.
Scripter provides `setEpubImageAltLanguage(frameName, language)`; empty clears.
Missing descriptions still warn without blocking, filename fallback remains,
and decorative roles remain explicit. No source text/font/anchor changes or
layout invalidation are needed for export-only metadata.

New `test_epub_image_language.py` uses the installed plugin and production writer,
tests all three image placements plus decorative images, default inheritance,
clearing, malformed values/types, SLA reopen, unchanged text/anchors and language
isolation from English captions/story. Writer unit tests cover paired XHTML
attributes, safe rejection and default absence. Neutral extraction tests cover
inline, above-line and ordinary propagation plus invalid tags. Existing Light/
Dark image-review tests now verify language draft cancellation, save and undo/
redo alongside descriptions/roles. This is automated GUI/model evidence, not a
fresh native screenshot pass for every Inspector layout.

Native Thorium 3.5.1 imported and opened **Apscribe Alt Language QA 07f6693d**,
an English publication with three `te` image descriptions **తెలుగు చిత్రం**.
Its exact hash/identifier, validator results and source trace are in
`doc/epub-alt-language-2026-11-25.json` (E20). The native screenshot/AX content
shows English text/captions and Telugu descriptions. With explicit approval,
VoiceOver 10 (993) was enabled from a confirmed off baseline. The user confirms
all three image placements pronounce Telugu correctly, in response to the
English-context and decorative-skip check. This is actual user-reported speech,
not automated audio capture or a TTS-button substitute. Final native Settings
show VoiceOver off again; no language/voice/theme/font/security preference changed.

This labels the whole description. It is not per-word mixed-language markup,
translation, universal reader/voice certification, or a custom file-only cover
language control. Those are not silently claimed by this focused fix.
THR-20 and the named Thorium Indic/RTL sample parent now complete; P7-A04 closes
for the recorded representative VoiceOver navigation/table/note/image/Indic-RTL
scope. Broader final content/platform/mode matrices remain separate. Checklist
**19/20 reader subchecks, 17/44 phase gates**; Phase 7 is not complete. The remaining
module is larger than the reader checklist: richer reflowable content, the
separate fixed-layout exporter/workflow and final platform/release acceptance
must still be implemented or verified under their existing acceptance criteria.

Build notes: an initial regeneration failure identified the removed optional
Source Serif fixture directory. The original payloads were recovered unchanged
from retained own real-font EPUB proofs, with the original licence notice;
the existing pinned test verifies all hashes before accepting them. A compile
failure caught a new field placed in the wrong struct; corrected before successful
rebuilds. All app/plugin/test targets built; existing minimum-macOS/dependency
warnings remain. Focused writer/model/Scripter/workspace tests **5/5 in 39.12s**;
fresh portable **26/26 in 8.24s**, locally on Mac only. The exact speech proof
passes EPUBCheck 5.4.0 with zero messages. A new official validator copy was
needed because its earlier temporary folder was removed; its ZIP SHA matches
the official release API. Final full local Mac regression passes **111/111 in
494.67s**, including the 46 configured Phase 7/setup tests and both real-font
opt-in tests. No native Windows/Linux pass is inferred. Final task-scoped
whitespace/diff review, checksum/validator JSON review and checklist generation
consistency checks pass. No later production change followed this full run.

Changed sections: `epubexport.h/.cpp`, `epubreadingorder.h/.cpp`,
`epubdocument.h/.cpp`, Inspector attributes UI/slots, `picstatus.cpp` bulk review,
Scripter declaration/implementation/registration, writer/model/workspace tests,
the new integration test/CMake registration, this journal, CI guidance and
checklist record/generated copies. Existing unrelated dirty changes are preserved;
review is scoped to this slice, not attributed wholesale to the current task.
GPL notices preserved; version 2.0.1/Qt 6.11.2 unchanged. No GitHub write, installed
app replacement, font installation or user-document edit.

Suggested later commit:
`EPUB: preserve explicit image-description language and verify Telugu speech`.

## 25 November 2026 — reflowable raster, crop and floating-anchor slices

Three bounded implementation slices are now complete and separately ticked as
**RFL-01–03** in the clickable checklist. They do not close their larger parent
gates. Phase status remains **17/44 required gates, in progress**; the separate
Thorium sample list remains 19/20. Fixed layout has not started while required
reflowable work remains. Evidence: E21, E22 and E23, with exact fixture locations,
validator results and source-preservation scope in their JSON records.

### RFL-01 — embedded sources and additional raster inputs

The document adapter now accepts linked or embedded PNG/JPEG/BMP/single-frame
GIF. PNG/JPEG without selected frame crop retain original bytes/profile;
BMP/static GIF become reader-safe PNG. Embedded sources remain usable after
test-owned original links are removed, including native SLA reopen and an
anchored instance. Temporary embedded filenames are still not used as alt text.
Animated/indeterminate GIF is rejected rather than silently reduced to a still.
Compressed input and dimensions are bounded before decode; the global Qt image
allocation limit is unchanged. Eight native format/embedding rows compare every
decoded pixel and unchanged native path/cache/scale. Production Scripter export
checks all four embedded types and resource formats. TIFF/PSD/vector/multipage
conversion and broader reader/platform coverage remain parent R04 work.

### RFL-02 — transformed rectangular image crops

The existing opt-in crop metadata now supports image offsets, positive
nonuniform scales, image rotation, H/V flips, image clipping and transparent
uncovered areas. Actual frame geometry admits IDML-style custom rectangular
paths; nonrectangular paths, frame rotation, masks and image effects still fail
with an actionable message. Output is bounded to 8192 px per side / 16 million
pixels at source-resolution density. Integer source-aligned crops retain exact
samples. Other transforms use the existing native ScPainter/Cairo image sampler,
with the same frame-local transform order as page-image drawing, not the
low-resolution screen cache. Generated resources use sRGB PNG: file profiles
are converted, untagged sources explicitly assumed sRGB. Native assigned/print
profiles, proofing, frame decorations and page coordinates are not reproduced.
Inspector tooltips, preflight and Python fidelity summaries reflect this scope.

Tests exposed fractional rounding/flip interpolation in the initial Qt painting
path; it was replaced before acceptance. A native comparison initially used
the downsampled editor preview and was corrected to full-resolution source
before accepting results. Ten final pixel cases, negative-path tests, native
state preservation, production export and all ten exact EPUBCheck proofs pass.
Side-by-side source/native/export images were reviewed. Thorium 3.5.1 visibly
renders the exact quarter-turn, fractional-offset and image-clip proofs. The
portrait rotation image is on the following reader page, reachable with Go
forward. No reader/system/VoiceOver setting changed. These are three named
reader samples, not general physical colour or every-platform acceptance.

### RFL-03 — floating anchors enter logical reading flow

Custom/floating supported images and rectangles now enter text flow at their
object token; tables retain semantic rows/cells/header associations/RTL at an
isolated body-paragraph token. `floating-anchor-reflow` warnings identify the
source story, position and paragraph, explaining loss of print coordinates,
overlap and text wrap. Native anchor settings and source text are not altered.
Production scripts compare content/order, descriptions/assets, rectangle
fill/opacity/border and table semantics before/after SLA reopen, with nonzero
x/y offsets and bounding-box wrap margins. Grouped anchors and unsupported
object kinds remain blocked; no group member is discarded or silently flattened.
Broader real-document/native-reader/platform cases remain parent R01 work.

### Verification and handoff

All app/plugin/test targets build. Final configured Mac CTest run passes
**111/111 in 282.40s**, including real-font opt-ins and current native EPUB cases.
The local portable build is up to date and passes **26/26 in 0.51s**. Focused
checks pass 4/4 for initial raster work, 6/6 for final crops, 8/8 for floating
semantics and a strengthened offset/wrap subset 4/4. Setup overlaps; these are
not additive unique-test counts. Fourteen final exact generated EPUBs (one
raster, ten crops, three floating-content proofs) pass EPUBCheck 5.4.0 with zero
findings. No new application-source change followed the full run.
Test-only strengthening afterward explicitly checks each reopened floating
x/y offset, wrap mode and left/right margin; all three affected scripts plus
their install fixture pass **4/4 in 9.68s**.
The embedded-raster proof was regenerated after all production changes so the
final 14-package set uses the current sRGB conversion path. Its targeted test
and fixture pass **2/2 in 2.94s** and its exact package passes EPUBCheck; the
earlier initial-slice proof/hash remain labelled as history in E21's record.

Checklist generation now supports separate dated `RFL-*` slice ticks tied to
`P7-R*` parents. They do not inflate or override the 44 required phase gates;
browser ticks remain personal review only. Seven Node checks cover evidence,
parents, invalid dates/IDs, premature declaration, phase counts and offline
script syntax. Generated HTML/Markdown consistency and scoped diff/whitespace
review pass. Existing unrelated dirty changes are preserved, not attributed to
these slices. Existing macOS deployment-target/Homebrew and unused-capture
warnings remain; no Windows/Linux runtime certification is inferred.

Changed sections in this task: `epubdocument.cpp/.h` conversion/ranking/crop/
anchor adapters; Python EPUB API docs/fidelity categories; Inspector crop/width
tooltips; native workspace test slots/fixtures; image-frame, mixed-order,
inline-image, anchored-rectangle and anchored-table script tests; checklist
generator and new `ci/epub-checklist-tests.mjs`; evidence/checklist records,
generated documents, CI guidance and this journal. No GPL notice removal,
dependency/version bump, user-document edit, installed-app replacement, GitHub
write or release. Staged test app stays in its existing private temporary path.

Suggested later granular commits:

1. `EPUB: export embedded rasters and convert bounded BMP/static GIF inputs`
2. `EPUB: render transformed rectangular crops using native image sampling`
3. `EPUB: reflow floating images, rectangles and tables at text anchors`
4. `Docs: record verified EPUB slices without closing broader phase gates`

Next implementation order remains grouped-anchor content/semantics, coloured
text containers and agreed artwork conversion, table appearance, remaining
format/transform cases, and typography/CSS/list fidelity. Close and review those
reflowable gates before the separate fixed-layout page-model/export track.

## 25 November 2026 — RFL-04 grouped anchored content

Completed the bounded grouped-anchor content/order slice, recorded as **E24**
and ticked **RFL-04**. Larger P7-R01 remains partial for the limitations below and
broader real-document/platform acceptance. Required phase count remains 17/44;
four implementation slices are now verified. This does not start fixed layout
or declare the EPUB phase complete.

An anchored group occupying an isolated ordinary body paragraph now exports
its supported members as a logical content sequence. Text, mapped paragraph/
character styles, linked stories and optional appearance CSS remain text;
images retain resource bytes/conversion, alt language, captions and decorative
roles; plain rectangles retain typed SVG fill/border; tables retain existing
semantic grids, explicit column headers and RTL. Nested groups are traversed
without turning their contents into a screenshot. Included unsupported content,
unavailable image sources and malformed hierarchy block export rather than
being silently dropped. Nonprinting members are omitted with an explicit warning.

Member ranks are group-local, not publication story ranks. Without ranks, the
reported default is top-to-bottom/left-to-right member positions, independent
of source page ownership. Preflight lists member units and explains that native
coordinates, transformations, overlap and wrap are not recreated in reflow.
No caption role is inferred from nearby group text. Authors must review columns,
RTL layouts and overlapping artwork rather than assume print geometry is order.

Select the anchored group or a member and open **Properties → Attributes →
EPUB order → Manage**. This opens the group-specific dialog, with Move Up/Down,
Propose Member Order, Save Member Order and Use Natural Order. All listed
members remain included in this ordering-only view. Save and reset use existing
undoable SLA object attributes; Cancel changes nothing. Group wrapper and stale
continuation ranks are cleared when saving a complete group order. Normal
document-order dialogs keep their existing behaviour. Table members are labelled
as tables, and the Inspector rank tooltip identifies local rather than global order.

Python provides `setEpubGroupReadingOrder(groupName, memberNames)`. The complete
unique included leaf sequence is validated before mutation; linked stories count
once at their root. An empty list clears member ranks and restores natural order.
Unknown/repeated/foreign/ambiguous names or wrong types are rejected atomically.
The group stays grouped and anchored. No file-format migration or new external
dependency was introduced. The neutral reading-order implementation stays QtCore-
only; an initial attempted writer-helper dependency was caught by its link test
and removed rather than expanding the portable layer's dependencies.

The document adapter reuses existing story/style/image/table extraction over a
validated group scope. It checks active anchored-group recursion separately from
the structural member graph, parents, repeated references and nesting bounds.
Group fragments are promoted at their paragraph tokens; local image indices are
rebased when joining parent content. Notes/references must be self-contained and
remain subject to final publication uniqueness checks. Bounds cover eight levels,
256 occurrences, 4096 inspected members, 10000 blocks, one million member-body/
table text units and 128 MiB expanded image data, alongside existing validators.

### Verification

- Native model tests cover expansion/repeated groups, earlier-image index
  offsets, 600-unit text/RTL, input nonmutation, bad/conflicting positions and
  assets, invalid text and inappropriate paragraph placement.
- Sixteen native document cases cover supported text, unsupported artwork,
  empty image, structural/anchor cycles, shared members, wrong parents, partial
  ranks, masks, mixed prose, nonprinting content, escaping linked stories,
  repeated groups, empty group and accepted/rejected nesting boundaries.
- Order tests cover atomic failure, undo/redo, unchanged-order no-op, natural
  reset and unrelated attribute preservation. The actual Inspector modal route
  is exercised for Save, Cancel and Reset, not only a standalone dialog.
- Production Scripter tests build styled/linked text, an embedded meaningful
  image, vector rectangle, table and nested text/decorative-image group. All
  three anchor modes, nonzero offsets/wrap across SLA reopen, custom order
  persistence, invalid API input, natural reset, appearance CSS, explicit table
  headers/RTL and another native round trip pass. Content/assets/style/alt
  assertions, source preservation and no-overwrite checks are retained.
- All app/plugin/test targets rebuild. Final full Mac regression passes
  **112/112 in 292.88s**, with no application-source change afterward. The
  rebuilt local portable suite passes **26/26 in 0.70s**, including new neutral
  group cases. Native Windows/Linux runtime acceptance is not inferred.
- Both final exact group EPUBs pass EPUBCheck 5.4.0 without findings. Paths,
  SHA256 hashes and evidence are in `doc/epub-anchored-groups-2026-11-25.json`.
  Thorium 3.5.1 visibly renders the exact header proof's saved sequence, styled
  Telugu, blue rectangle and RTL table/header roles. The attempted drag selection
  was interrupted by a reader-state change; a fresh snapshot showed active TTS.
  No direct selection, speech or VoiceOver pass is claimed. No reader/system
  preference was changed by the agent.

Tests caught a real rectangle eligibility error (anchored group rectangles were
being treated as independent page objects) and missing source location for
mixed-prose group errors. Both were corrected before acceptance. Fixture build/
call errors were corrected too, without weakening assertions. Existing macOS
deployment-target/Homebrew and unused-capture warnings remain. Final scoped
diff/whitespace, exact hash/validator JSON and generated-checklist reviews pass.

### Remaining scope and suggested commits

Groups must currently occupy their own body paragraph; mixed prose, heading/list
placements, complex group masks/opacity/blends/shadows and cross-scope link/note
cases still fail actionably. Broader user IDML/SLA books, assistive technology,
native platform and remaining reflowable/fixed-layout acceptance stay open.

Changed sections: `epubreadingorder.h/.cpp` group snapshots/validation/promotion;
`epubdocument.h/.cpp` scoped extraction, hierarchy/order APIs and style discovery;
the existing order dialog and Properties Attributes route; Scripter declarations,
implementation/registration; native/model/dialog tests; new
`test_epub_anchored_groups.py` and CMake registration; this journal, CI guidance,
evidence and generated checklist. Unrelated dirty changes and GPL notices are
preserved. No version/dependency change, installed-app replacement, user-document
edit, GitHub update or release.

Suggested later reviewable commits (stage their matching test hunks together):

1. `EPUB: preserve grouped anchored content as validated reflowable members`
2. `EPUB: add undoable group-local Inspector and Scripter reading order`
3. `Tests: verify grouped anchor modes, persistence, safety and reader proof`
4. `Docs: tick grouped-content slice and record remaining EPUB limits`

## 25 November 2026 — RFL-05 semantic table fills, padding and alignment

Next reflowable slice: table appearance under the existing **Preserve supported
text appearance** option in Text & Styles (or `preserveTextAppearance=True` in
Python). The option now retains solid table/cell fill colours and shades,
physical top/right/bottom/left cell padding, and top/middle/bottom vertical
alignment. It does not force print widths/heights or reproduce native borders.
The hint, tooltip, Scripter help and table/group-table preflight warnings explain
both the enabled scope and appearance-off omissions. No new mandatory authoring
step or source-style mapping is needed for this appearance.

Effective native styles are read without changing the table. Named cell-style
inheritance works; transparent cells expose the table fill. Colours use the
existing document shade-to-RGB conversion, not arbitrary CSS strings. This is
not CMYK/spot/print-proof equivalence in a reader. Export-only snapshots validate
canonical RGB/transparent colour, finite 0–1000 pt padding, shade 0–100 and three
alignment values. Invalid selected appearance is source-located/actionable;
turning appearance off omits it without changing the source. Covered span slots
cannot hide appearance payloads. Existing semantic grids, paragraphs, spans,
header scopes/associations and RTL remain intact. Text stays text, not a bitmap.

Tests include writer rejection/no-output cases for malformed colours/CSS,
NaN/infinity/negative/oversized padding on each side, invalid alignments and
covered-cell metadata, plus upper bounds, defaults and transparent fills.
Portable reading-order tests retain and validate appearances through table and
group promotion. Fourteen native cases cover direct/inherited fills, shades,
padding/alignment errors, appearance-off and nonmutation. Production Scripter
fixtures verify direct/grouped tables in all three anchor modes, exact CSS,
RTL/header/merged-cell content, inherited header style, export opt-out, two SLA
round trips, source table subtrees, outer anchor offsets/wrap and no overwrite.

The first new test builds exposed an ambiguous enum name and a missing Python
stdout flush; both fixture problems were corrected. A test also incorrectly
assumed document CMYK black was pure RGB black. It now checks the document's
native shade conversion. Legacy cell scripting lookup cannot address group
descendants, so saved native table subtrees are compared instead of dropping
the grouped-table preservation checks. Initial failed runs are not passes.

All-target rebuild, final focused native/integration/setup 3/3 (32.16s) and
rebuilt local portable 26/26 (1.42s) pass. Six retained direct/grouped proofs pass
EPUBCheck 5.4.0 with zero findings. The exact grouped floating proof was visibly
reviewed in Thorium 3.5.1: blue/green headers, cream table background, pink merged
cell, padding, multilingual text and semantic AX header/merged-cell roles.
No reader/system preference changed, and no VoiceOver/speech or universal
linguistic/colour-match claim is made. Final full configured Mac regression passes
**113/113 in 298.57s**, with no application/test-source change after it started.
Evidence E25 records exact hashes and the tested scope. RFL-05 is ticked; parent
P7-R03 stays partial for borders, wider content/reader/real-document/platform
acceptance. Required phase gates stay 17/44; five implementation slices verified.
The EPUB phase is not complete, and fixed layout has not started.

Changed areas: neutral `epubexport.h` table snapshot/validation and writer CSS;
`epubdocument.cpp/.h` native extraction/warnings; the EPUB appearance hint in
`scribus.cpp` and Scripter docstrings; model/writer/native tests; new
`test_epub_table_appearance.py` with CMake registration; CI guidance and evidence.
Native SLA format, grouping, print/PDF output, dependencies and version are not
changed. Existing unrelated dirty changes and GPL notices are preserved. All
work is local; installed Apscribe and user documents are untouched.

Suggested later commits (not created here):

1. `EPUB: retain semantic table fills, padding and cell alignment`
2. `Tests: cover table appearance validation, anchors and native round trips`
3. `Docs: record verified table-appearance slice and remaining border gaps`

## 25 November 2026 — RFL-06 resolved semantic table borders

The existing appearance option now exports supported single solid, dashed and
dotted table borders, including effective width/colour/shade and absent edges.
Before CSS is generated, the native `TableUtils` resolvers decide each shared
edge/perimeter. This preserves explicit null clears, inherited/direct ties,
widths and table-area/header priority that browser CSS would otherwise resolve
differently. No native border resolver or print/PDF implementation is changed.
The legacy resolver signature takes a non-const table pointer; the adapter uses
it read-only, and source snapshots/modified-state tests cover nonmutation.

Both adjacent cells receive the same canonical resolved edge; output uses a
collapsed table and no extra table-level border. Merged interiors have no seam.
RTL mirrors left/right edge ownership with the exported column progression,
keeping a shared border on its logical neighbours. Origin-cell sides must be
uniform along spans. Different resolved segments on one merged side, compound
strokes and dash-dot/custom patterns fail with specific advice instead of being
silently simplified. Zero width, None colour, explicit clears and selected
NoPen become `none`, not CSS hairlines. Widths must be finite 0–1000 pt, shades
0–100 and candidate border stacks at most 16 lines. Strict neutral validation
also rejects arbitrary CSS, partial snapshots, inconsistent neighbouring edges
and hidden covered-cell metadata. Native SLA format is unchanged.

Text, explicit headers/associations, direction, row/column spans, fills and
padding stay semantic. Appearance-off still omits selected appearance without
changing native borders, including unsupported ones. The export hint, tooltip,
Python help and table preflight explain the retained scope and remaining print/
reader differences. CSS dash lengths, corner intersections, pagination, exact
table dimensions, print effects and proof/spot colour are not guaranteed.

Writer/model tests cover all edge types, invalid fields on each side, bounds,
covered slots, partial/inconsistent grids in both directions, immutable snapshots
and no overwrite. Twenty-nine native rows cover wider/equal/inherited/explicit
and area-priority contests, perimeter fallbacks/clears, zero/None/NoPen,
compound/pattern/missing-colour/width/shade errors, uniform/segmented rowspans,
RTL, shade conversion and source preservation. Production fixtures cover twelve
direct/grouped × LTR/RTL × three-anchor-mode combinations with row/column spans,
clear gaps, asymmetric perimeter, header priority, exact CSS/text/roles and SLA
round trips. Three unsupported-border exports leave no output and do not edit
source. Three invisible-edge fixtures have no visible-cell borders. Native zero
width is injected into a synthetic SLA because legacy border Scripter setters
require a positive width; no unrelated API was changed to satisfy the test.

Corrected new-fixture errors: an RTL invalid-grid case accidentally moved its
test edge to a valid perimeter; one helper call omitted its direction argument;
the zero fixture initially tried the existing positive-width-only scripting API.
These failures were corrected with no weakened production/negative assertions.
Earlier focused writer/model 2/2 (1.50s), native EPUB workspace (28.84s) and
existing appearance/table/group tests pass. Final strengthened production border
fixture plus setup passes 2/2 (5.62s); rebuilt local portable 26/26 (1.33s) passes.
All targets build, with existing Homebrew/deployment-target warnings. Final full
configured Mac regression passes **114/114 in 310.21s**, with no application/test
source change after it started. Native EPUB workspace passes 29.11s. E26 records
the exact scope/proofs. RFL-06 is ticked, while parent P7-R03 stays partial for
compound/segmented borders and broader table/reader/platform acceptance. Phase
gates stay 17/44, with six verified implementation slices; no phase completion.

All fifteen retained exact packages pass EPUBCheck 5.4.0 with zero findings.
Thorium 3.5.1 native screenshots/AX were reviewed for `group-rtl-2`,
`table-ltr-2` and `invisible-zero`: coloured solid/dashed/dotted shared edges,
explicit top gap, correct mirrored column/edge ownership, retained merged cells
and no visible zero-width border. Headers and merged-cell AX ranges remain.
No reader/system setting changed; three synthetic library entries were added.
No VoiceOver/speech, per-pixel print-match or universal shaping acceptance is
inferred. Exact paths/hashes and limits are in the dated border evidence record.

Changed areas: neutral edge structs/table validation in `epubexport.h`; native
read-only extraction in `epubdocument.cpp` and its header; writer CSS; existing
export hint/Scripter docstrings; writer/model/native tests; new production
`test_epub_table_borders.py` and CMake registration; appearance-test expectations
for the newly appended CSS; CI guidance and evidence. All unrelated dirty work
and GPL notices are preserved. No GitHub, installed-app, user-document,
dependency or version changes; fixed layout is not started.

Suggested later commits (not created here):

1. `EPUB: resolve native shared table edges before CSS border collapse`
2. `Tests: verify table border precedence, spans, RTL and source preservation`
3. `Docs: record the verified simple-border slice and remaining table limits`

### Reflowable slice RFL-07 — paragraph shading (25 November 2026)

The existing **Preserve supported text appearance** option now retains effective
solid paragraph backgrounds/shades in body text, mapped headings, semantic lists,
table-cell paragraphs and native foot/endnotes. Named-style inheritance and
native RGB/CMYK shade conversion produce export-local canonical RGB snapshots;
native styles, print/PDF rendering and SLA serialization are unchanged. Empty/
None backgrounds keep the reader default. Unsafe CSS and missing/infinite/
out-of-range native values are rejected before output when appearance is on.
With appearance off, shading is explicitly omitted with a warning, not removed
from the source document.

These are CSS reader-paragraph backgrounds, not print-column rectangles, merged
native shading areas or text-frame fills/padding. Shaded blanks use a reader-
relative 1em minimum height. Lists shade only their own paragraph, excluding
nested child lists. Reader testing found that the new block wrapper made an
inside bullet occupy a separate line; outside positioning only on shaded items
fixes that real defect. The corrected proof visibly keeps bullets alongside
their text. Exact native marker geometry and reader theme/contrast are not
promised. Shaded outer paragraphs containing promoted tables, groups or
above-line/floating images fail with container-specific advice; supported shaded
member/cell paragraphs and ordinary inline-image paragraphs are distinct cases.
Frame-container semantics remain separate P7-R02 work.

Writer/model tests cover headings/chapter splitting, paragraph distances, blank
minimum height, nested-list isolation, RTL cells, notes/backlinks, metadata
length/root validation, safe colours, group propagation, no overwrite and
immutable inputs. Twenty native rows cover solid/zero/half/None shading, invalid
values, inherited names, headings/bullets, linked/grouped stories, cell and blank
paragraphs, CMYK and shaded promoted-block rejection. Native notes explicitly
check first/nested footnote and endnote backgrounds after SLA reopen.

The new `epub_paragraph_shading` production test covers standalone, linked,
grouped and floating anchored-group stories, two semantic chapter headings,
nested parent/child/sibling lists, Arabic direction, blanks, table header-cell
paragraphs and native notes. Appearance on/off, two SLA round trips, saved source
style/object-subtree equality, no overwrite and no-output failures pass.
Corrected test-development failures rather than accepting missing colours: an
old note mutation restored a pre-shading style; the new fixture created parent
styles in nondeterministic order. Persisted unknown colour names are repaired
by the existing SLA loader, so native in-memory missing-colour rejection is
tested separately instead of asserting that repaired input is still invalid.

All configured app/plugin/test targets build; final incremental build is clean.
Focused suite passes **7/7 in 39.40s** (native EPUB workspace 29.78s); final local
portable passes **26/26 in 1.08s**. Final full configured Mac regression passes
**115/115 in 326.87s**, including native EPUB workspace in 29.85s. No application/
test-source change followed the start of that final run. RFL-07 is ticked with
E27; parent P7-R06 stays partial for drop caps and broader CSS/list/tab work.
Phase gates remain 17/44, with seven verified implementation slices.
Existing Homebrew/newer-macOS deployment-target warnings remain.

All five exact retained packages pass EPUBCheck 5.4.0 with zero messages.
Corrected standalone, anchored-group and note proofs were visually/AX reviewed
in approved temporary Thorium 3.5.1 arm64. Same-line markers, separate child
backgrounds, blank shading, RTL/cell paragraphs, chapter movement and the group
tail/After order are visible. The footnote popup keeps first/nested blue
paragraphs and unshaded neighbours; internal backlink AX activation returns to
`#epub-noteref-1`. An earlier unsuccessful coordinate attempt is not a return
pass. No reader/system preferences changed and VoiceOver/TTS stayed off. Four
synthetic library entries include the pre-fix diagnostic proof. No general
speech, linguistic, two-reader, exact print-colour or platform acceptance is
inferred. Exact hashes, limits and results are in E27's dated evidence record.

Changed areas: neutral paragraph background fields/validation; read-only native
extraction/preflight and root metadata; writer CSS/list handling; existing export
hint and Python docstrings; writer/model/native/note tests; new production script
and CMake registration; CI guidance and checklist/evidence. All unrelated dirty
work and GPL notices are preserved. No commit/push, installed-app, user-document,
dependency or version change; fixed-layout work is not started.

Generated HTML/Markdown consistency and all **7/7 checklist tests** pass after
the RFL-07 tick. Exact proof hashes/zero-message validator reports were checked
independently. Source/whitespace review passes for this slice.

Suggested later commits (not created here):

1. `EPUB: retain semantic paragraph shading without colouring nested lists`
2. `Tests: cover paragraph shading, native notes and source-preserving round trips`
3. `Docs: record paragraph-shading reader evidence and remaining typography gaps`

### Reflowable slice RFL-08 — ordinary drop caps (27 November 2026)

Existing appearance opt-in now reads effective native drop-cap line count and
paragraph-effect gap into safe export-only snapshots. Body/headings, cell text
and native foot/endnotes retain unchanged Unicode text and inline semantics.
CSS first-letter initials request standard/prefixed initial-letter sizing, with
relative float fallback for older readers. RTL swaps float/gap sides. No manual
Unicode slicing, duplicate initial, raster glyph or generated spoken label.
The first-letter/initial-letter approach follows the W3C specifications linked
in the dated evidence record; it does not promise exact print glyph metrics,
punctuation selection, line height, shaping or pagination in every reader.

Reader QA found and fixed two defects: pure em fallback wrapped a three-line
initial across about two lines, so supported readers now get initial-letter
sizing; Books auto-sized a drop-cap table cell too narrowly and clipped text,
so only tables containing initials use full reading-area width/fixed columns.
Preflight reports that width choice. Existing non-drop-cap table markup stays
unchanged. Clearing after-pseudo-elements keep fallback initials out of following
paragraphs; actual short heading/note samples also clear correctly.

Finite gaps 0–1000 pt and 2–99 lines are accepted; the only disabled snapshot is
{0,0}. Negative/nonfinite/oversize values fail before output. Separate effect
character styles/indentation, list combinations and drop-cap paragraphs with
anchored objects remain actionable errors when appearance is on. Off omits the
effect with a warning and does not change source, including unsupported settings.
Advanced combinations remain parent R06 work, not silently waived requirements.

Twenty native rows, writer/model tests and four production story contexts cover
inheritance, heading/RTL/combining/Indic/supplementary/quoted text, cells, blanks,
linked/grouped/floating anchored groups, bounds/invalid settings, notes/backlinks,
two SLA round trips, source preservation and no overwrite. Three persisted
unsupported cases leave no output. Corrected a test overload and inherited-style
fixture overrides; no weakened production validation. Removed temporary Noto
fixtures were restored from retained synthetic packages only after their font
and complete OFL hashes matched the original pins; no installation/download or
test disabling.

All app/plugin/test targets build. Final writer/production/setup **4/4 in 10.18s**
pass after the width fix; earlier expanded focused suite **8/8 in 44.49s** passes.
Rebuilt local portable **26/26 in 1.04s** passes. Final full configured Mac
regression **116/116 in 341.30s** passes, with native EPUB workspace in 32.09s and
no subsequent application/test-source change. Existing deployment-target/
Homebrew and unused-lambda warnings remain. Five final exact packages pass
EPUBCheck 5.4.0 with zero findings; their hashes/reports were independently checked.

Corrected standalone proof is reviewed in Books and temporary Thorium 3.5.1:
three-line Latin/combining initials, quotes, RTL side, later prose, full table
text and chapter movement. Final Thorium foot/endnote proof shows a large
second-paragraph initial with the following bullet below it; each backlink
returns focus to its own call. The endnote popup has a horizontal scrollbar,
so no general overflow-free claim is made. Indic/RTL text is preserved, not
linguistically/speech-certified by these screenshots. The agent changed no
reader/system preferences or VoiceOver setting. User activated TTS on the
diagnostic proof; playback was stopped after explicit approval to resume testing.
Synthetic diagnostic/final imports remain in the readers; prior permission covers
Books library/iCloud import. No existing user book or document was edited.

E28/RFL-08 record this scope. Parent R06 stays partial; required phase gates remain
17/44, now eight verified implementation slices. F02/F03 have been requested
separately and are not completed by this slice. Changed areas: neutral cap fields/
validation, native extraction/preflight, scoped writer CSS/table layout, existing
UI/API help, writer/model/native/note tests, new production script/CMake and
documentation. All GPL notices/unrelated dirty work preserved; local only.

Suggested later commits (not created here):

1. `EPUB: preserve ordinary drop caps with progressive initial-letter CSS`
2. `Tests: verify drop-cap inheritance, source safety and reader-discovered fixes`
3. `Docs: record drop-cap evidence and retain advanced typography gaps`

## F02/F03 — native static-font workflow completion (27 November 2026)

User requested both checkpoints alongside the already completed RFL-08 ordinary
drop-cap slice. **P7-F02 and P7-F03 are now verified for the existing supported
static-face contract**, not arbitrary font/shaping certification. The original
acceptance criteria are unchanged. Final reader, normal desktop and Windows/Linux
gates stay separate and open. Exact evidence and proof hashes are in
`doc/epub-font-workflow-2026-11-27.json` (E29).

Production changes are deliberately small:

- `scribus/epubexport.cpp/.h`: bounded compatible-run variation inspection,
  rather than an artificial boundary at every otherwise identical run; native
  LINEBREAK U+2028 is emitted as HTML br and no longer falsely needs a font glyph.
  Internal per-face findings retain bounded scalar samples for source lookup.
  Text, font bytes, scan/example limits and advisory/blocking policy are preserved.
- `scribus/epubdocument.cpp`: one independently bounded, read-only lookup supplies
  a matching story/note offset or table owner for font findings. It follows
  included native content, avoids omitted notes and does not invent locations for
  expanded/unmatched/aggregate findings. Existing guarded report navigation is
  reused; the message explains this is one sample, not every occurrence.
- `scribus/tests/epubexporttests.cpp`: compatible body/cell/note spans, different
  size/position boundaries, ordinary-base independence and the line-break
  regression extend the existing Unicode/variation/resource tests.
- New `scribus/tests/testEpubRealWorkflow.cpp/.h`, routed in `runtests.cpp` and
  `tests/CMakeLists.txt`: opt-in actual initialized-application export dialog
  workflow with TTF, OpenType-CFF, mixed formats, Telugu and Arabic. Explicit
  prepared fonts are registered only in that isolated process, not installed.

The native suite exercises actual body/cell/live-note faces, explicit selected
snapshots and permission, full original copyright/OFL notices, missing characters
with all three source-location types, missing-face fallback, wrong-face rejection,
real guarded report navigation, styled-text/frame/font-file preservation, modified
state, no overwrite and export after SLA reopening. Existing independent tests
pin the same eight Source Serif and two Noto payloads/licences. No application
font-directory preference or OS font installation is changed.

Development failures were resolved rather than waived: native StoryText requires
LINEBREAK, not raw LF, in the licence fixture; that exposed the real production
U+2028 false warning. The initial synthetic 481 pt table could not fit inside its
480 pt story, leaving the note call unmaterialized. The fixture now sizes the
table below the source width, disables overlapping note/notice wrap and asserts
native call layout. Production live-note validation was not weakened.

All app/plugin/test targets build, with final `ninja: no work to do`. Final whole
Mac regression **117/117 in 382.60s** passes; real-font native workflow **6.34s**,
EPUB workspace **31.05s**, existing shaping tests also pass. Rebuilt portable
checks pass **26/26 in 1.45s** on Mac. Focused writer/native/setup **3/3 in 8.29s**
and strengthened source-action/setup **2/2 in 8.20s** passed before the full run;
setup overlaps and these are not additional unique full-suite cases. No
application/test-source change followed that full run. Existing Homebrew target/
unused-lambda and isolated offscreen cache/charpalette diagnostics are retained.

Ten exact GUI/reopened proof packages pass EPUBCheck 5.4.0 with zero findings.
Independent ZIP inspection verifies original font payloads, deterministic font-N
resource names, correct font/ttf and font/otf manifest references, CSS bindings,
Apple specified-fonts, notices and no private paths/encryption/unrelated fonts.
GUI/reopened content/font resources are identical; one pair differs only in its
normal dcterms:modified timestamp. Byte-identical EPUB archives across time are
not claimed.

The native mixed-format proof was visually reviewed in Books 9.0 (6655) and
temporary Thorium 3.5.1: four distinct body/cell faces, complete styled note popup
and readable notices. Thorium backlink returns to its call; native Telugu and
Arabic body/cell/note samples also display, and both backlinks restore call
focus. These are bounded agent visual reviews, not new specialist/speech passes;
named user-approved linguistic/VoiceOver evidence remains E19. A Books backlink
pointer attempt produced AXError.noValue with no visible return, so it is **not**
counted as a new pass; Escape restored the reading pages. No reader preferences,
system settings or VoiceOver state were changed. Three new synthetic native
proofs remain in temporary Thorium and one in Books under prior import permission.
No existing user book/document was edited.

E29 ticks F02/F03. Checklist is **19/44 phase gates**, eight implementation slices,
with declaredComplete false. Fallback outcome, arbitrary shaping/variation,
generated/transformed text, broader readers/platforms, remaining content and
fixed-layout/final acceptance remain honestly open. All GPL notices and unrelated
dirty work are preserved; no commit, push, CI, release/version/dependency change
or installed-app replacement was made.

Suggested later granular commits (not created):

1. `EPUB: inspect compatible font spans and locate bounded font findings`
2. `Tests: exercise real native font selection, GUI export and SLA reopening`
3. `Docs: verify F02/F03 and retain separate reader/platform phase gates`

## 27 November 2026 — RFL-09 containers and additional raster formats

The existing **Preserve supported text appearance** option now exports solid
rectangular/rounded text-frame fills, effective shades, independent fill/stroke
opacity, single solid/dashed/dotted borders, corner radius and four insets as
semantic nested XHTML containers. Text and tables remain text and tables. This
works with standalone stories, uniformly styled linked frames, ordinary groups
and supported isolated anchored groups. Shading around promoted groups, tables
and above-line images now uses an outer paragraph container. Print coordinates,
columns and wrap are not reconstructed; a located warning explains that change.

The neutral model validates finite safe CSS, consistent internal identities,
closed boundaries and bounded nesting. Writer/model tests cover list and chapter
boundaries. Seventeen native rows and four installed Scripter contexts verify
source/SLA preservation, rounded-path serialization, opt-out, malformed metadata,
no partial output and no overwrite. An empty-story snapshot exposed a legacy
`getItemTextSaxed` out-of-range crash; a narrow range guard fixes it while retaining
the legacy valid zero-length selection behavior.

Installed Qt codecs can also convert **single-directory TIFF** and **static
WebP** sources to sRGB PNG, linked or embedded, through the existing bounded
decode/crop path. TIFF directory/layer selections cannot safely be treated as
page one: native TIFF import may composite directories. They and animated WebP
remain explicit failures, not guessed still images. New alpha, grayscale and
Display-P3 tests exposed incompatible RGB ICC tagging on grayscale PNG and the
need to normalize premultiplied alpha before encoding. The shared conversion
now normalizes RGB/ARGB pixels; original uncropped PNG/JPEG bytes stay unchanged.
The implementation retains the declared Qt 6.5 API baseline without a dependency
bump. Missing optional codecs are actionable runtime failures, not a platform
verification pass.

Four exact container proofs and six format proofs pass EPUBCheck 5.4.0 without
findings. The exact anchored-group proof visibly shows its box and semantic
table in Thorium, preserves before/after order and supports actual mouse text
selection. Tiny TIFF/WebP resources also resolve visibly; their colour/profile
acceptance comes from native pixel tests, not thumbnail inspection. Current
build, full/focused/portable test results and proof details are in
`doc/epub-containers-formats-2026-11-27.json` (E30).

Books exposes the container content in AX but its captured page remains blank,
including after removing box styling and reducing a valid package to plain
English. A known-good embedded-font proof visibly renders. The approved temporary
Avenir Next diagnostic did not resolve this; **Original was restored and verified**.
The cause and user visual cross-check remain open. This is not a Books visual
pass, proof of a font bug or evidence that box CSS is at fault.

RFL-09 is ticked only for its bounded container contract. The checklist remains
**19/44 phase gates, nine implementation slices**, with all six R01–R06 gates
partial and Phase 7 not complete. Explicit non-text-artwork conversion was
approved, but its safe isolated renderer, authoring controls and verification are
still pending; no story text is flattened. Mixed-prose/cross-scope group content,
compound/segmented table borders, PSD/vector/multipage conversion, frame
masks/effects and advanced typography remain open, as do fixed-layout and final
native-platform/reader acceptance. All changes remain local.

Suggested later granular commits (not created):

1. `EPUB: preserve semantic text containers and promoted paragraph shading`
2. `Fix: reject empty and invalid legacy text snapshot ranges`
3. `EPUB: convert bounded static TIFF and WebP with RGB normalization`
4. `Tests: cover container safety, raster profiles and unchanged native source`
5. `Docs: record RFL-09 and retain unresolved reader and reflowable gates`

## 2026-11-27 — Explicit non-text artwork conversion (RFL-10)

Select a supported closed shape and use **Attributes → EPUB artwork → Convert
this artwork to an image**. Set its description (and optional language), or
explicitly mark it decorative. Choose 72–600 DPI (default 144) and Auto/1–100%
reader width. Conversion is export-only and opt-in: source shapes, print/PDF
appearance, neighboring story text and tables are not replaced. Missing image
descriptions warn rather than block. Settings persist in existing SLA object
attributes and support undo/redo; Python exposes `setEpubArtworkOptions` and
read-only `epubArtworkPreflight`.

The isolated renderer snapshots validated paint values rather than invoking
source `PageItem::DrawObj`. It supports polygon/ellipse/custom closed paths,
regular polygons and arcs, rotation, solid/linear/radial paints, supported gradient
masks, opacity and bounded single/compound/dashed borders. Zero-width borders
are absent. Output is an sRGB PNG with transparent bounds and explicit pixel,
path, gradient, stroke and encoded-size limits. Text frames, tables, images and
whole groups cannot be converted by this control; an eligible non-text shape
inside a mixed group can be converted independently. Patterns, mesh/hatch,
shadows, non-normal blend modes and unsupported effects remain located errors,
not silent substitutions. Reflow does not preserve arbitrary print coordinates,
overlaps or wrapping.

Twenty-two native positive/negative paint cases compare native/export alpha and
appearance over black and white backgrounds, and verify source nonmutation.
Native Inspector tests cover undo/redo, invalid/no-op edits, long escaped
descriptions, decorative alternatives, disabled-conversion SVG alternatives and
72/300/600 DPI sizes. Six installed Scripter contexts cover standalone, grouped,
inline, above-line, floating and anchored-group conversion, actual semantic
prose/table retention, source-subtree preservation, SLA reopen, invalid API and
saved metadata, unsupported paint, and no overwrite. Development tests found and
fixed grouped name lookup, a floating-point extra raster column and an ordinary
image diagnostic duplication; exact results and limits are recorded in E31,
`doc/epub-artwork-conversion-2026-11-27.json`.

All twenty retained packages pass EPUBCheck 5.4.0 without findings. In temporary
Thorium 3.5.1, actual mouse drags select the real native story text and table cell
beside the converted anchored-group shapes. Meaningful Telugu alt text is exposed
in accessibility, while the decorative shape has no image stop; the alpha-mask
proof visibly retains its transparent fade and unaffected border. No speech or
all-reader acceptance is inferred. No reader/system setting was changed. The
separate Books blank/capture ambiguity remains open.

RFL-10 is a bounded implementation slice, not completion of P7-R02 or Phase 7.
The all-target Mac build and final **119/119 CTest tests** pass (326.14 seconds
summed individual test time, not a captured wall-clock total), including all 200
EPUB workspace cases. Local portable checks pass 26/26 on Mac; checklist tests
pass 7/7 and generated documents are consistent. The checklist remains **19/44
phase gates, ten completed implementation slices**.
Advanced effects, differing linked text containers and broader reader/native
platform acceptance remain open. All changes stay local; no commit, push,
release, version/dependency change or user-document modification.

Suggested later granular commits (not created):

1. `EPUB: add explicit non-text artwork metadata and immutable paint conversion`
2. `UI/Scripter: author accessible artwork conversion and locate grouped objects`
3. `Tests: cover native paint parity, semantic text retention and SLA safety`
4. `Docs: record RFL-10 evidence and retain remaining Phase 7 gates`

## 2026-11-27 — Mixed anchored prose and transformed frame clips

The request covers **all P7-R01–P7-R06**, plus related defects. Those parent gates
are not complete merely because the next two bounded slices work; their original
acceptance criteria remain authoritative. E32 records both verified improvements
and the exact remaining work by gate in
`doc/epub-mixed-anchors-crops-2026-11-27.json`.

RFL-11 splits the **exported** ordinary body paragraph around supported anchored
groups, tables and above-line images. Prose before/after stays XHTML in source
order, including multiple adjacent objects. Character runs/positions, references,
bookmarks, shared paragraph shading and enclosing frame containers survive;
meaningful group text and table cells are not flattened. A located warning
explains the new block boundaries and loss of print line continuity. Native story
characters/anchor settings are untouched. Heading/list/drop-cap/non-default-metric
paragraphs still need additional semantics, as do cross-scope group references.

RFL-12 extends **Use image frame crop** to rotated and bounded closed custom
frames (including ellipse/triangle). Transparent output bounds preserve frame
rotation as well as image-local scale, flip, offset, rotation and clip. Existing
integer rectangular crops retain their exact sampling fast path. Per-input/path/
decode/output limits and sRGB conversion remain; nonfinite rotation/bounds,
out-of-frame paths, masks and image effects fail explicitly. This is not a print
colour-proof or frame-decoration conversion.

Twenty neutral mixed-placement cases and fifteen native image-transform cases
cover the new matrix. Nine installed Scripter contexts verify initial/SLA-reopened
semantic output, native object subtrees, source text and no-overwrite safety.
Existing isolated, malformed, hierarchy, ordering, effect and size checks remain.
The old mixed-prose/frame-rotation rejection assertions are deliberately replaced
by positive behavior tests, not deleted to conceal a regression.

Thorium 3.5.1 visibly preserves the combined before/group/image/between/table/after
sequence, including next-page Arabic continuation. Actual mouse selection returns
the exact Unicode prefix. The rotated pixel proof displays its transparent oblique
image; native/export comparison imagery and pixel oracle agree. No reader/system
setting changed. Books visual/capture ambiguity remains open and is not counted
as a pass. Final build, regression, validator hashes and checklist results are
recorded in E32 before slice completion.

Final all-target Mac rebuild and **120/120 tests (342.82 s)** pass, including
all **205 EPUB workspace cases** and **63 neutral reading-order cases**. Rebuilt
portable checks pass **26/26 on Mac (1.41 s)**. All **24 retained EPUBs** pass
EPUBCheck 5.4.0 without findings; exact hashes are in E32. The two reader samples'
non-OPF resources match final retained output byte for byte. RFL-11/RFL-12 are
ticked for the stated scopes only: **19/44 phase gates, twelve completed slices**.
All six R01–R06 parents remain partial; there is no reflowable/phase closure claim.

Remaining work is explicit rather than waived:

| Gate | Remaining implementation/acceptance |
| --- | --- |
| R01 | Non-default metrics, heading/list/drop-cap promoted anchors, cross-scope links/notes, group effects, broader acceptance |
| R02 | Differing linked containers, advanced pattern/mesh/hatch/shadow/blend/group composition without flattening text |
| R03 | Compound/custom/segmented table edges while retaining semantic cells and headers |
| R04 | Explicit PSD/vector/multipage/TIFF-layer conversion and codec deployment/round-trip matrix |
| R05 | Image masks/effects, assigned print-colour policy and broader content/platform matrix |
| R06 | Advanced cap style/indent/list/anchor combinations and broader typography/list/tab CSS |

Current native Windows/Linux acceptance, final macOS GUI/reader/accessibility
review and user sign-off also remain open. The fixture exposed the legacy general
`rotateObjectAbs` name lookup restriction on anchored items; it configures page
rotation before anchoring rather than making an unrelated global lookup change.
All changes remain local; GPL notices and unrelated dirty work are preserved.

Suggested later granular commits (not created):

1. `EPUB: split body prose at semantic anchored block tokens`
2. `EPUB: preserve rotated and closed-path image frame crops`
3. `Tests: verify mixed anchor semantics, native crop parity and SLA safety`
4. `Docs: record RFL-11/RFL-12 and retain the six parent closure gates`

## 2026-11-27 — Flow metrics, cross-scope references, leading and image effects

Continued all six reflowable parent tasks locally; five additional independently
verified slices are ticked as **RFL-13–RFL-17**, not as closure of their parents.
Evidence, proof hashes, exact test logs and remaining-by-gate work are in
[E33](epub-flow-references-leading-effects-2026-11-27.json).

- RFL-13 promotes ordinary-body outer margins/spacing once around split group,
  table and above-line image tokens, respecting RTL physical sides and applying
  the first-line indent only to an actual prefix. Child fragments do not repeat
  paragraph gaps, and opt-out does not accidentally enable background painting.
- RFL-14 resolves paragraph references through direct/nested anchored groups
  and outer/separate stories using a bounded read-only native-item inventory.
  Fragment assembly may defer target existence; final publication validation
  remains strict for missing/duplicate/malformed/excluded destinations. This does
  not implement cross-scope note-body/call semantics.
- RFL-15 converts fixed leading or baseline-grid step into opt-in unitless,
  font-relative CSS in semantic prose, cells and notes. Automatic leading remains
  reader-controlled; fixed baseline/grid alignment is explicitly not reproduced.
  Original styles, guide settings and paragraph data remain unchanged.
- RFL-16 applies bounded native invert, grayscale, brightness, contrast,
  posterize and blur kernels to an export-local sRGB image only when frame crop
  is enabled. Count/parameter validation precedes legacy parsing; original
  source-byte behavior is unchanged when cropping is off.
- RFL-17 snapshots local/named linear/radial alpha/luminance gradient masks
  without invoking native drawing on source items. Tests compare exact alpha and
  bounded RGB against native rendering for explicit RGB mask colours. Pattern
  masks and process-colour soft-proof luminance equivalence remain open.

The audit also found a real **test-evidence defect**: E32's mixed-anchor fixture
looked for obsolete uppercase SLA object tags and could compare empty snapshots.
Its earlier exact native-subtree assertion was therefore not established.
All four current fixtures now use actual `PageObject`/`FrameObject`/`Mark` and
`ItemType` names, assert nonempty captures and compare full snapshots before and
after preflight/export within each opened session. `ItemID` pointer hashes are
not expected to remain identical across reopening. The original nine plus three
spaced mixed contexts pass the strengthened checks. E32 now carries the audit
correction; earlier native pixel/content/reader evidence is not retroactively
counted as source-subtree verification.

Final all-target Mac build and **123/123 CTest checks (404.49 s)** pass, including
**255 EPUB workspace cases** and **64 neutral reading-order cases**. Rebuilt
portable checks pass **26/26 on Mac (1.50 s)**, not Windows/Linux runtime
certification. All **52 retained EPUBs** pass EPUBCheck 5.4.0 without findings.
Twenty-five native effect rows, fifteen native mask rows and ten leading rows
cover the new native cases; production fixtures verify twelve mixed, six
cross-scope, six leading and six effect/mask contexts before and after SLA reopen.
Their no-overwrite assertions preserve existing destination bytes.

Five synthetic Thorium 3.5.1 imports visibly verify actual grouped-prose drag
selection, references into and out of a group, relative leading, an alpha ramp
and ordered/flipped effects. No reader/theme/font/TTS/VoiceOver or system setting
changed. These samples are not all-reader, screen-reader or linguistic approval;
the existing Books blank/capture ambiguity remains open.

Checklist remains **19/44 phase gates**, now **seventeen completed bounded
slices**. Every R01–R06 parent is still partial. Remaining implementation includes
heading/list/drop-cap anchors and cross-scope notes; differing linked containers
and advanced artwork/group effects; compound/custom/segmented semantic table
edges; PSD/vector/multipage/TIFF-layer conversion and codec deployment; remaining
image effects/masks and assigned-colour policy; advanced typography/list/tab
fidelity. Broader reader, real-document, native-platform and final user acceptance
are separate unwaived requirements. Fixed layout is not started by this batch.

Suggested later granular commits (not created):

1. `EPUB: preserve shared spacing around semantic anchored blocks`
2. `EPUB: resolve paragraph references across anchored group scopes`
3. `EPUB: export fixed and grid leading as relative CSS`
4. `EPUB: render bounded image effects and gradient masks locally`
5. `Tests: require nonempty native SLA snapshots and record E33 verification`

All source/tests/documentation remain local. No commits, push, CI, release,
version/dependency change, installed-app replacement or user-document edit.
GPL notices and unrelated changes in the dirty worktree are preserved.

## 2026-11-27 — Native-preset vector borders and aligned merged-side coverage

Completed and ticked **RFL-18/RFL-19** for the stated table-border scopes.
[E34](epub-vector-table-borders-2026-11-27.json) records implementation, tests,
reader evidence, retained proof hashes and unclosed requirements. The P7-R03
parent is still partial; these are not a whole-table or phase-completion claim.

The exporter reuses native shared-seam resolution, explicit-clear/inheritance,
header/area priority and width/tie rules. Ordinary uniform solid/dashed/dotted
edges keep the existing CSS path. Compound layers and additional native presets
use bounded decorative inline SVG over actual semantic HTML cell sides. Native
point dash arrays and widest-first opaque colour layering are retained, including
white painted centres rather than an invented transparent CSS-double gap.
The full native **1–37 preset range** is accepted; all presets are exercised in
the native matrix, not all individually certified visually. Simple CSS borders
still use reader-defined dash spacing. Zero/None/NoPen edges do not become
hairlines. Source border/style/anchor/text/layout state and document format are
unchanged; the existing appearance option controls the new path.

For nonuniform merged sides, interval coverage chooses complete semantic cell
sides whose shared seams do not overlap. Neighboring cells therefore supply
their actual reflowed heights/widths. No print-row percentages, reader scripts,
whole-table images or flattened text are used. Half the widest incident stroke
is added to original cell padding for clearance. Vectors are noninteractive and
decorative; real headers, spans, text and associations remain in the HTML table.
Chapters containing these vectors receive the required manifest SVG property.
Genuinely interleaved nonuniform spans without a whole-side cover still block
with actionable errors; turning appearance off explicitly omits the artwork.

Verification includes **63 native border rows**, eight aligned/interleaved
row/column/LTR/RTL cases, and **24 native primitive pixel comparisons**. Qt SVG
Tiny does not resolve browser percentage/point viewport attributes equivalently;
the pixel-oracle fixture expands those units at 96 CSS px/in before comparing
native strokes (alpha tolerance two levels, fully opaque RGB exact). Unmodified
EPUB SVG units and actual responsive cell geometry are separately reviewed in
Thorium. The initial raw-Tiny probe failures were not hidden as reader passes.

Seven advanced cases across twelve direct/grouped, LTR/RTL and anchor-mode
contexts produce **84 initial/SLA-reopened scenarios**, plus ordinary CSS,
invisible-edge and actual-export interleaved rejection checks. Native subtrees,
story/anchor options and no-overwrite bytes are checked. Legacy scripting border
setters do not find grouped descendants after reopening; those synthetic borders
are configured through native SLA rather than claiming a general scripting fix.
Strict writer/model tests reject invalid origin/side, duplicate/double paint,
bad stroke/dash data and inconsistent clearance snapshots without output files.

The first full run found one warning-contract regression: the new diagnostic
omitted “borders,” required by the unchanged appearance test. Corrected the
production wording, distinguished vector point arrays from reader CSS spacing,
rebuilt and reran the complete suite. Final **123/123 CTest checks pass in
379.95 s**, including **321 EPUB workspace**, **64 neutral reading-order** and
**63 writer** cases. Rebuilt portable checks pass **26/26 on Mac (1.51 s)**,
not native Windows/Linux acceptance. All **143 retained EPUBs** pass EPUBCheck
5.4.0 without findings; exact hashes are in E34. Checklist tests pass **7/7** and
generated HTML/Markdown consistency checks pass.

Six Thorium 3.5.1 samples visibly verify compound/preset borders, horizontal and
vertical merged-side alignment, unequal neighboring row heights, RTL grouped
order and continuation. Accessibility exposes table headers and spanned cells;
actual drag selection returns `Merged selectable తెలుగు`. Decorative borders
add no graphic nodes to those observed tables. No screen-reader speech or
all-reader approval is inferred. A resize drag produced no observed width
change, so narrower-viewport acceptance is not counted. Reader/system settings
were not changed. Five earlier reader packages match the final retained
non-OPF resources exactly; the sixth was read directly from the final proof root.

Checklist: **19/44 phase gates**, now **nineteen verified bounded slices**.
Interleaved runs without coverage, long-cell fragmentation, broader real-document
and multi-reader/native-platform/accessibility acceptance remain open. Exact
print dash continuity, corner joins, print dimensions/effects and colour proofing
are not promised. Other reflowable gates and fixed layout remain separate work.

Suggested later granular commits (not created):

1. `EPUB: validate bounded decorative table-border snapshots`
2. `EPUB: preserve compound and native-preset border strokes as vectors`
3. `EPUB: cover aligned merged seams with semantic-cell-side paint`
4. `Tests: verify native border pixels, presets and SLA round trips`
5. `Docs: record RFL-18/RFL-19 and remaining table acceptance gaps`

Everything remains local. No commit, push, CI, release, version/dependency change,
installed-app replacement or user-document edit; GPL notices and unrelated dirty
changes are preserved.

## 2026-11-27 — Interleaved merged-cell border tracks (RFL-20 / E35)

Implemented the next bounded P7-R03 slice locally. When native resolved seams
cannot be covered by complete origin-cell sides, export coalesced logical
offset/span fragments on shared CSS Grid tracks sized from real cell text.
Keep the existing native precedence, explicit clears, stroke layers, canonical
colours and point dash arrays. Strict model validation rejects off-span or
overlapping fragments and inconsistent source-clearance reservations.

Reader testing materially changed the implementation. Absolute SVG descendants
were displaced outside the table in Thorium; a real grid-item wrapper fixed
short-table alignment, but SVG paint disappeared after page one of a tall row.
The interleaved path now uses layered CSS background gradients on normal-flow
grid items. Widths and dash stops stay in points, and the widest stroke is
centred with a half-width margin. No reader scripting, print-height percentages
or text/table rasterization. Ordinary CSS and whole-side SVG tables retain the
previous path; SVG-only chapter metadata is not emitted for gradient tables.

Native HTML/ARIA tables, row groups, headers/cells, spans and multi-tier header
associations remain. Feature queries expose grid styling only where supported;
otherwise a visible compatibility caption explains the missing border artwork
while semantic table text remains. A located preflight warning asks for reader
navigation/pagination review. The fallback was verified with a deliberately
unsupported-CSS test-only package, not claimed as an actual old-reader test.

Testing: **124/124 full Mac CTest checks pass (448.81 s)**, including **321 EPUB
workspace**, **64 writer** and **64 neutral** cases; rebuilt portable checks
pass **26/26 on Mac (1.45 s)**. The new production test covers 28 contexts:
row/column interleaving, LTR/RTL, direct/grouped, anchor modes 0/1/2 and two
header tiers. Initial/appearance-opt-out/SLA-reopened exports preserve nonempty
native table subtrees, story text and anchor settings, reject overwrite and
retain each origin cell's text and headers. Four writer variants, malformed
segment negatives and eight native merged-side rows pass. All **34 retained
packages** pass EPUBCheck 5.4.0 without findings; E35 records exact hashes.

The first multi-tier test oracle wrongly required `scope=col` rather than the
existing explicit `id`/`headers` association contract; fixed the fixture checks,
not production semantics. The first fallback-control repack had wrong ZIP entry
order; fixed the test-only generator, preserving every resource byte. Actual
exporter packages were clean. A proof-retention failure was a missing temporary
destination directory and was rerun with the directory created.

Thorium verifies mirrored compound/interleaved seams; all five pages of a
320-word tall merged cell with red, dash-dot and green continuation; grouped
horizontal RTL order/continuation; two header tiers; and real drag selection of
`Cell 2,0 తెలుగు`. Decorative paint adds no graphic accessibility nodes in
those observations. Final long-proof table/CSS resources match the observed
prototype exactly. No reader/system preference changed. A resize drag produced
no observed width change, so narrow-viewport acceptance is not counted.

Craft Anything was used for bounded investigation memory. Its Clean-room
surface exposed no internal browser inspection tool; no Deep mode or
instrumentation was enabled, and no internal engine cause is asserted. The
implementation decision above comes from external CUA comparisons.

The clickable checklist now ticks **RFL-20**: **twenty bounded slices**, still
**19/44 phase gates**. P7-R03 and all six R parents remain partial. Broader
real-document/Books/second-reader, keyboard/screen-reader, viewport and native
Windows/Linux verification remain open. The previous whole-side SVG path's
long-cell fragmentation is still separate, unverified work. Exact print dash
phase, corner joins, geometry and effects are not promised.

Modified for this slice: `epubexport.h`, `epubexport.cpp`, `epubdocument.cpp`,
writer/neutral/workspace tests, tests CMake, updated `test_epub_table_borders.py`
and new `test_epub_interleaved_borders.py`; E35, this journal and generated
JSON/HTML/Markdown checklist. Existing unrelated dirty changes are preserved.
No executable implementation/test changes after the final full-run start; one
header documentation comment was corrected and then rebuilt/retested.
Final all-target build-10 and **5/5 focused checks (53.00 s)** pass afterward;
checklist tests pass **7/7** and generated document consistency passes. No later
application/test edits.

Suggested later granular commits (not created):

1. `EPUB: resolve interleaved merged seams into bounded logical segments`
2. `EPUB: paint responsive table tracks without losing semantic cells`
3. `Tests: cover interleaved anchors, RTL, headers and source persistence`
4. `Docs: record RFL-20 reader evidence and remaining acceptance gaps`

Everything remains local. No commit, push, CI/release/version/dependency change,
installed-app replacement or user-document edit. GPL notices remain intact.

## 2026-11-27 — Whole-side border pagination (RFL-21 / E36)

Closed the next bounded table-rendering gap locally. Whole-side decorative
borders no longer rely on absolute SVG viewports that can disappear after the
first reader page. They use the shared text-sized tracks and layered point
gradients already introduced for interleaved sides. Native seam precedence,
full-side ownership, widths/dashes, half-width text clearance, source state and
semantic text/header/span structure remain. Ordinary CSS borders stay on their
previous path; actual SVG illustrations retain their assets/manifest flags.

Compatibility is explicit: complex whole-side tables now require a reader with
CSS Grid and `display:contents`. Unsupported readers retain semantic table
text/headers and a visible notice, not guaranteed decorative border styling.
Preflight reports this capability boundary. This is not a promise that the old
short-table SVG appearance works unchanged in every older reader.

Reader QA rejected a native-cell absolute-div alternative: its side backgrounds
continued, but a rowspan's bottom border ended early while the table continued
on another page. Shared tracks fixed that geometry. QA then found an inherited
fallback bug: `display:block` on a compatibility-only caption turned its notice
into an anonymous table body cell. Restored native `display:table-caption`
outside the feature query, hid it explicitly inside, and tagged generated
English text `en`/`xml:lang=en`/`dir=ltr`. Authored captions/content keep their
own language and direction. Both exact final-source negative controls now show
the notice above the table; the modern reader hides it correctly.

Testing: final all-target build-8 succeeds; **125/125 full Mac CTest checks pass
in 483.99 s**, including **321 EPUB workspace**, **65 writer** and **64 neutral**
cases. Portable checks rebuilt on Mac pass **26/26 (1.35 s)**, not native
Windows/Linux acceptance. Final build check reports `ninja: no work to do`.
No app/test source changes after final build/run start. The earlier **125/125
(451.47 s)** pre-caption run was not treated as final; the entire suite was
rerun after the reader-discovered correction.

New writer fixtures cover twelve LTR/RTL ordinary-row/rowspan/colspan short/long
packages, authored/no-caption cases and a 200-word origin plus 90-word neighbor.
The new native production matrix covers **36** direct/grouped, LTR/RTL, all
three anchor modes and ordinary-row/rowspan/colspan contexts. Initial,
appearance-opt-out and SLA-reopened exports preserve nonempty table/story/anchor
snapshots, exact origin text, header scopes/spans and no-overwrite behavior.
The original 84 advanced contexts, ordinary/invisible cases, all native presets
and strict model negatives rerun. The old SVG-only kernel oracle is replaced
with **24** independently interpreted CSS-strip/native-ScPainter pixel probes,
retaining alpha tolerance two and exact opaque RGB. This is kernel evidence,
not a browser-layout or universal-reader pixel approval. The migrated test's
initial blue-only assumption was corrected to the existing green dash-dot-dot
fixture, without changing production colour.

All **180 final packages** pass EPUBCheck 5.4.0 without findings: twelve writer,
36 long native, 99 ordinary/advanced/invisible-edge, 31 individual native-preset
and two explicitly labelled unsupported-CSS negative controls. E36 records
their hashes and the eight relevant source hashes. Earlier-source packages and
rejected prototypes are excluded from this acceptance set.

Thorium 3.5.1 final-source acceptance: all four pages of an LTR rowspan, an RTL
colspan and a real grouped RTL custom-anchor table retain compound, dashed and
dotted borders through their true final rows. The anchored group's tail and
`After` remain after the table. Table/header/cell AX nodes are exposed and
actual drag selection returns `Left origin తెలుగు`; decorative paint adds no
graphic nodes in these observations. Both unsupported-CSS controls retain
caption/header/span/text semantics and display their notices above the table.
No reader/system preferences changed, no screen-reader speech approval inferred,
and no existing user publication was used or edited.

Checklist: **RFL-21 checked**, **twenty-one bounded slices**, still **19/44 phase
gates** and all R parents partial. Wider real-document, second-reader/Books,
viewport/font/theme, keyboard/screen-reader and native-platform acceptance
remains open, alongside print-exact phase/joins/geometry/effects. Fixed layout
is not started by this task. Checklist tests pass **7/7** and generated HTML/
Markdown consistency passes.

Modified for this slice: `epubexport.cpp`, `epubdocument.cpp`, the export-model
comment in `epubexport.h`, writer/workspace tests, tests CMake, migrated
`test_epub_table_borders.py`, new `test_epub_whole_side_borders.py`, E36, this
journal and generated checklist sources/artifacts. Unrelated dirty changes and
GPL notices are preserved.

Suggested later granular commits (not created):

1. `EPUB: paginate whole-side table borders on shared semantic tracks`
2. `EPUB: fix compatibility caption placement and generated text language`
3. `Tests: verify long table anchors, RTL spans and point-gradient kernels`
4. `Docs: record RFL-21 verification and reader capability limits`

Everything remains local. No commit, push, GitHub/CI/release/version/dependency
change, installed-app replacement or user-document edit.

## 2026-11-27 — Apple Books compatibility follow-up (E37)

Books **9.0 (6655)** on macOS 27.0.1 ARM64 was tested with exact retained
production packages. Added separately scoped **ABK-01–08** reader checks;
**ABK-01–04 are checked**, while the others remain partial/pending. The stable
Thorium IDs and personal-review format remain intact. The generated checklist
now counts Books and Thorium samples separately, never as extra phase gates.

Verified samples: all five pages of the current long LTR rowspan and native
SLA-reopened grouped RTL anchor retain their compound/dashed seams, final text,
dotted bottom and following group prose. Books' expanded table view shows text,
fill and the compatibility notice without advanced border paint; Escape returns
to the paginated view. This is not a successful table-selection or screen-reader
test. Three-level Contents hierarchy, Section A/Part Two targets and Left/Right
chapter-spread navigation pass. Actual blue/gold cover, full AX description and
cover/body navigation pass **after redraw**, not unconditional first opening.

Open findings remain explicit. The one-page table exposes AX text but has a
blank captured body after loading. Fresh UUID-only, publisher-font-metadata-only
and valid linked-nonlinear-navigation controls do not remedy it. A diagnostic
second linear resource makes the unchanged first chapter visible, but no dummy
chapter is added to exports. The long single-spine book renders, so a general
single-spine defect is not established. Reopening, Contents jump and native
window zoom did not fix the short proof; the window was restored. The cover's
initial blank body did recover after a normal page turn. User visual cross-check
and root cause remain open; no internal reader diagnosis is claimed.

The current rich note popup displays styled nested/restarted lists. A following
popup accessibility interaction coincided with Books closing. Its new native
crash report confirms **Books SIGABRT**, with UIKit presentation frames; it is
not an Apscribe Signal 11 crash, and no exporter/control/reader root cause is
assigned. Reopened Tab/Return did not visibly activate a note. Current-proof
keyboard/backlink repeatability stays open; historical user-confirmed pointer
returns and Thorium keyboard samples are not substituted for it. Full private
crash data is not copied into the repository.

All-target build reports **no work to do**; all eight E36 relevant source hashes
still match. Fresh focused Mac CTest **8/8 (23.73 s)** passes, including install/
native-note dependencies, 65 writer cases and 64 neutral cases. **Eleven exact
valid inputs** (six production, five diagnostic) pass EPUBCheck 5.4.0 with zero
findings and unchanged hashes. An earlier unreachable-nonlinear control E fails
OPF-096 and is explicitly excluded, not concealed as a passing package or blamed
on the source exporter. E36's full 125/125 and portable-on-Mac results remain
unchanged-source historical evidence, not a new full/native-platform run.

No font/size/theme, VoiceOver/TTS, system or security preference was changed;
the current asynchronous settings permission had no reply during this pass.
Only approved synthetic books were imported; they may sync to iCloud. Books was
left at its All library. Craft Anything Clean-room tracked external hypotheses;
no internal-reader access or unsupported formal evidence findings were created.

The detailed observations, exact hashes, failed controls and bounds are in
[E37](epub-books-compatibility-2026-11-27.json). Phase remains **19/44**, with
**twenty-one reflowable slices**, all R parents partial and fixed layout still
separate. Wider settings, Books selection/VoiceOver, Indic/RTL specialist review,
real-document and native-platform checks remain open. No application behavior,
identifier/font/spine workaround, dependency/version, GitHub or release change.

## 2026-11-27 — Books independent control and reader workarounds (E38)

This is a **partial resolution**, not a fix to Apple's renderer or completion of
the EPUB module. The user confirms the original one-page proof is visibly blank.
An independent W3C `nav-access` test reproduces a blank page with its expected
sentence present in AX. Its five unmodified resource bytes match pinned upstream
Git hashes at commit `7239bc4bc286f2392f1b7100ee8d5aa1b24c8274`; it has no
Apscribe-generated CSS, fonts or chapter markup. Credits/rights remain in its
metadata; no W3C test code is incorporated into the product.

Four more valid center-placement, bodymatter/landmark, DOCTYPE and global
`rendition:spread=none` diagnostic controls remain blank. They are rejected as
remedies. On the unchanged original short table, four real text-size increases
make the whole heading/table visible in a full-width single-page view. Default
size controls remain blank. This establishes a bounded **reader workaround**, not
a durable recovery or diagnosed internal cause. No dummy content, scripts, extra
chapters, silently changed identifiers/fonts or spread metadata are shipped.

With current approval, Books text size/Quiet theme and temporary Customise were
tested. The current Columns/Auto Set picker could not be operated reliably by
automation; its manual test received no result and was explicitly parked. The
panel was canceled. Original theme/font, default size (disabled Reset Font Size),
Bold off and Customise off were confirmed restored. Column/spacing/justify values
were not changed. No VoiceOver/TTS, OS keyboard-navigation or security setting
was changed. The independent control and owned synthetic imports may sync through
Books, as approved; existing books and user documents were not edited/deleted.

All three exact current note references have valid target and return graphs.
Activating actual `(3)`, `(4)` and `[7]` source links opens their distinct expected
footnote/endnote bodies; Escape returns to the original source page 1 in each
case without an observed crash. This does **not** prove backlink activation or
keyboard-only entry/focus restoration. Direct return-link/scroll automation gives
`AXError.noValue`, Option-Tab gives no usable visible focus, and the requested
manual return check received no result before being parked. Generic popup-area
clicks are avoided: this fixture intentionally has external annotations across
its blue body text. Those annotations were not activated. The earlier Books
SIGABRT root cause remains unresolved, not declared fixed by avoiding that path.

Added an initially collapsed **Reader troubleshooting** section in the saved-EPUB
receipt. Plain, selectable, wrapping text explains the observed Books workaround,
preference restoration, return-arrow/Escape use, external-link caution and the
limits of successful export/validation. It does not open a reader, change settings
or alter EPUB data. Keyboard Space expands/collapses it; heading/focus and the
first instructions are brought into view while bottom actions remain usable.
Return still defaults to Close, with the existing explicit file/folder guards.

The final product UI build passes. Full Mac CTest **125/125 (392.02 s)** passes;
an extra final scroll-position test assertion added after the full run's GUI slot
was separately rebuilt/rerun, including the final focused **6/6 (6.32 s)** suite.
Final all-target build reports no work. Four final expanded Light/Dark × normal/
doubled-font views are inspected; eight final initial/expanded PNGs retained.
Transient earlier captures were not treated as final scroll-position acceptance.
Fresh real-font writer tests pass **5/5**; their three packages are not new Books
font acceptance. Rebuilt portable tests pass **26/26 (1.54 s)** on Mac, not native
Windows/Linux. Ten exact production/control inputs pass EPUBCheck 5.4.0 with zero
findings; every package hash remains unchanged by validation. All eight E36
exporter/model/test source hashes still match; only receipt UI/tests changed.

Detailed inputs, observations, source hashes and scope are recorded in
[E38](epub-books-workarounds-2026-11-27.json). **ABK-09/10** tick only the bounded
independent diagnosis/workaround and current activation/Escape samples. Books now
has **6/10** scoped checks complete, while **ABK-05/06 stay partial** for actual
backlinks/keyboard acceptance and reliable default first opening. ABK-07 advances
to partial; broader settings, selection/assistive/Indic-RTL and native-platform
checks remain open. Phase stays **19/44**, twenty-one reflowable slices, all R
parents partial, fixed layout separate. No phase-completion announcement.

Everything stays local. No commit, push, CI/release, dependency/version change,
installed-app replacement or unrelated refactor. GPL notices are preserved.

## 2026-11-28 — Books keyboard backlinks and same-call focus (E39)

**ABK-05 is complete for two exact named user-verified proofs.** In Books 9.0
(6655), the user confirms three keyboard-only VoiceOver open/actual-backlink
cycles for note `1` in `Apscribe Font QA 5cafe723 — static-cff-otf`, each returning
to the same call on page 2 with focus restored. In `Footnotes and Endnotes`, the
user confirms each of `(3)`, `[7]`, `(4)` twice: all six actual return-arrow
activations restore page 1 and focus to the correct original call without a
crash. These are actual backlinks, not Escape dismissals. CUA observes the
corresponding source pages after the reports, but cannot independently capture
VoiceOver audio/cursor; repeatability and focus acceptance are explicitly
**user-reported**, scoped to these unchanged packages.

The automation limitation remains separate and unresolved. One settled generic
plain-popup accessibility-area activation reproduces a Books **SIGABRT**, even
though the note has no external body links. Minimal native diagnostics show
UIKit presentation/accessibility frames; no internal cause is assigned and the
failed route is not repeated. Direct return-arrow CUA activation gives
`AXError.noValue`; temporary Keyboard Navigation On does not expose usable
Tab/Shift-Tab link focus through this control service. VoiceOver app access times
out and its rotor is not captured, while the user confirms it actually active
and successfully performs the named keyboard tests. Do not infer a broken EPUB
backlink, a fixed automation crash or unassisted Tab/all-pointer acceptance.

Current explicit permission covers temporary Keyboard Navigation and VoiceOver
with restoration. Both switches are finally confirmed **Off** in native settings;
the user confirms speech stopped and the caption panel disappeared. The caption
preference was already checked and was never changed. VoiceOver Utility returns
to its original General view and closes normally; System Settings returns to
VoiceOver and Books to All. No Full Keyboard Access, dictation/input/audio/security
or Books appearance preference is changed. Only synthetic proofs are used; no
user documents or personal library items are edited/deleted.

All-target build reports no work. Fresh focused Mac tests pass **6/6 (8.31 s)**,
including 65 writer cases, 64 neutral cases, receipt UI and both native/rich note
integrations. Both exact retained proofs pass EPUBCheck 5.4.0 with **zero
findings**; ten recorded application/test source hashes and both proof hashes
still match. Checklist tests pass **9/9** and generated HTML/Markdown consistency
is checked after the E39 update. E38's full 125/125 and portable-on-Mac results
remain historical unchanged-source evidence, not fresh native-platform runs.

The [detailed E39 report](epub-books-navigation-2026-11-28.json) retains the exact
proofs, user reports, control failures, source hashes and restoration. Books now
has **7/10** bounded samples complete. **ABK-08 is partial**, not complete: only
actual note-navigation advances; table selection/header context, other screen-
reader semantics/descriptions and competent Indic/RTL visual/speech review remain
open. Default short-book rendering also remains open. Phase stays **19/44**, with
**21 reflowable slices**; fixed layout and wider platform/reader gates are not
closed. No exporter/XML/source changes, commits, push, CI/releases or version/
dependency changes. Everything remains local and GPL notices are preserved.

## 2026-11-28 — Remaining Books accessibility matrix (E40)

The requested checks have been exercised, but **ABK-08 remains partial** because
actual reader failures were found. Correct package XML, AX text and passing
automated tests are not substituted for spoken reader behavior. Books is still
**7/10**, Phase 7 **19/44**, with **21 reflowable slices**; no new completion tick
or phase declaration is made.

Five fresh proofs were generated through the unchanged current production writer
and native test hooks. The user confirms these bounded positives:

- Text selection of `One` in `Header Tiers — horizontalFalse`; the native
  paginated screenshot also shows that word selected after leaving enlarged view.
- Heading announcement/navigation in that named proof.
- All three Telugu image descriptions in English book `78f7c34d`, with English
  surrounding text/captions and the decorative cyclist skipped. Both pages were
  reviewed; actual speech/skip acceptance is user-reported.
- Telugu proof `5f29ea58`: named conjunct/vowel/joiner visuals, Telugu speech,
  note text and return to its call.
- Mirrored table `Header Tiers — horizontalTrue`: individual cell navigation and
  correct `Name` plus `Alpha`/`12` header context.

Three distinct gaps remain, without speculative product fixes:

1. **LTR table/header navigation fails.** The user reports a single text block
   in both paginated and enlarged views. After RTL-table success, the exact LTR
   book was reopened and tested twice with the same approach; both still fail.
   The source has three unique header IDs and correct explicit two-tier `headers`
   references in both direction variants.
2. **Standalone Arabic speech fails.** Book `e5ee2a47` visibly renders Arabic,
   but Books' sample text in AX contains only numbers/Latin text. The user
   explicitly confirms VoiceOver does not read the Arabic words. Original Arabic
   Unicode, publication `ar`, paragraph `rtl` and pinned font/licence bytes are
   retained. No separate specialist visual or successful Arabic-note return is
   claimed. The working Arabic cell in the RTL table is a different sample, not
   a reversal of this failure or proof of a missing/working voice in every context.
3. **Mixed-text Telugu table speech fails.** The user clarifies that Arabic is
   spoken but Telugu is not in the RTL table. That table inherits English and
   has no text-local Telugu tags. Current export language handling covers the
   publication and image descriptions, not per-run mixed text. Author-selected
   language-of-parts export/review is a follow-up candidate; automatic script
   guesses or a claimed sole cause/remedy are not justified by this test.

For an independent comparison, the official, unchanged DAISY Consortium
`fundamental-2.0` **Non-Visual Reading** book was downloaded only to the temporary
QA folder. Original title, authorship, metadata/notices and package bytes were
retained; no third-party content or code was incorporated into Apscribe. Its
`reading-610` simple table uses scoped column headers, not Apscribe's table CSS
or multi-tier markup. On pages 14–15 the user reports that this table also fails
cell/header navigation. This bounds the symptom beyond Apscribe-only markup,
but does not establish an internal Books cause or universal table failure: the
named RTL Apscribe table does work. Release byte size matches the official API;
the local SHA-256 is recorded, but that API supplies no independent publisher
digest. All six imported packages are unmodified after export/download.

VoiceOver was enabled with current explicit test/restore permission. At the
restoration check its native switch already showed **Off**, so no redundant
toggle was issued. The user confirms it was active during the DAISY test and is
now fully off with speech/caption gone. Caption preference, Keyboard Navigation,
Full Keyboard Access, reader appearance and input/voice/security settings were
not changed. Books was returned to All. No personal book/document was edited or
deleted, no annotation created by the controls, and no generic note-popup-area
activation or external link was used. Synthetic test imports may sync under the
existing permission; default network behavior is not audited.

The build reports **no work**; focused Mac tests pass **6/6 (9.33 s)** and all
current Phase 7 tests plus setup pass **60/60 (220.98 s)**. These are not a new
whole-application or native Windows/Linux run. The five fresh Apscribe inputs and
unchanged independent control pass EPUBCheck 5.4.0 with **zero findings**. Ten
recorded product/test source hashes remain unchanged; all six exact reader-input
hashes are verified. An initial ad-hoc audit incorrectly demanded optional
`aria-hidden` on the decorative image; the audit was corrected to the existing
empty-alt/`role=presentation` contract, not by changing product output. Checklist
tests pass **9/9** and generated HTML/Markdown consistency is rechecked.

[E40](epub-books-accessibility-2026-11-28.json) records exact files, user reports,
scope, repeatability, independent control, original source hashes and restoration.
Primary W3C table-association/language-of-parts guidance and the official DAISY
release are linked there. Those are standards/control references, not runtime
evidence for a root cause. Further targeted diagnosis/fixes and reader retests are
required before ABK-08 can be ticked. Default short rendering, wider settings,
the earlier generic-popup AX abort, fixed layout and native-platform gates remain
open. All changes are local documentation/checklist updates; no application/XML/
test-source changes, commits, push, CI/releases, version/dependency changes or
unrelated refactors. GPL notices and the existing dirty worktree are preserved.

### 2026-11-28 — Authored text language and native table semantics (E41)

Body, table and live-note text now retain explicit direct/named-style language
choices independently of appearance CSS. Unspecified/default dictionary text
continues to inherit the publication language. Exact native aliases are resolved
before separator normalization: `te_IN` becomes its registered primary `te`,
while distinct native `en_US`/`en_GB` and explicitly authored `te-IN` remain
regional. Unknown strings are not truncated or guessed. Unicode boundaries,
note-call consistency, invalid tags and non-text exclusions are validated.
Source text/languages and modified state are preserved across initial and
SLA-reopened Plain/CSS export, including no-overwrite checks.

Ordinary tables now carry equivalent native table/rowgroup/row/columnheader/cell
roles, as complex grids already did. Header IDs/associations, spans, native
elements, direction, CSS and selectable text are retained. An isolated role-only
Books control passed both user cell/header attempts. However, the combined
pre-canonical native proof reached only its heading/Name; that remains a failed
acceptance, not superseded by a control.

The exact primary-`te` diagnostic passed user-reported Telugu body/header/note
speech; the user subsequently confirmed Arabic speech too. This is not approval
of its table navigation or backlink, nor final reader acceptance of the rebuilt
app. Native4 Plain/CSS output is generated from the rebuilt app after SLA reopening
and passes EPUBCheck. The Plain book was opened, but spoken acceptance stopped at
the user's request. The separate Arabic-only span/style/font/direction controls
remain unsuccessful. A paragraph-language control is validator-clean but was
not imported or reader-tested. No font substitution, script guessing, forced
direction, duplicated spoken labels, dummy content or text rasterization was
shipped.

VoiceOver was turned Off immediately when requested; the user confirms it
stopped. Books text size was reset to its original default and its Reset action
is again disabled. Caption, voices, theme/font, keyboard and security preferences
were not changed. Further spoken testing needs renewed consent. Default short
Books rendering, final LTR navigation and standalone Arabic speech remain open.

[E41](epub-text-language-table-semantics-2026-11-28.json) records exact controls,
source/proof hashes, build/regression/validator results, user observations and
restoration. ABK-08 remains partial; no checkpoint is newly ticked and Phase 7 is
not declared complete. All changes stay local; no commit, push, CI/release,
dependency/version change or installed main-app replacement.

Final post-alias all-target build/stage installation succeeds; full Mac CTest
passes **125/125 (389.41 s)** and rebuilt portable-on-Mac tests **26/26 (0.32 s)**.
The focused native language case passes **3/3** lifecycle/case checks; checklist
tests pass **9/9** and generated documents are consistent. All **13** retained
EPUB inputs have zero EPUBCheck findings, with **nine source** and **13 proof**
hashes verified after regression. No native Windows/Linux run is claimed. Scoped
whitespace checks are clean; the broader dirty tree's unrelated CRLF/whitespace
findings were left untouched. A read-only ZIP audit initially used central-entry
order instead of physical local-header order; that audit was corrected, not
product output. None of these checks substitutes for pending reader acceptance.

### 2026-11-28 — Bounded image sharpening without spoken checks (E42)

The existing opt-in image crop/effect export now accepts bounded native
sharpening. It uses the same ScImage kernel on export-local pixels, retaining
the original-byte opt-out and leaving native image previews/effects untouched.
Explicit finite radius must be above zero and at most eight; sigma is zero
(the native no-op) or 0.25 through eight. Source size is limited to one million
pixels for sharpening, with at most 64 million cumulative kernel samples across
the effect chain. Invalid/adaptive radii, singular parameters and excess work
are rejected before any native effect runs. Other effect support is unchanged.

The focused native suite passes **42/42**: pixel/alpha comparisons, fractional
parameters, ordered effects/flip, native no-ops, a one-row image, large-source
rejection and cumulative-chain work limits. Production fixtures cover **12**
page/inline-anchor/anchored-group, mask and invert/sharpen contexts, each before
and after SLA reopening. Original inversion assertions remain; the new pattern
must visibly change in the generated pixels and match across placement/reopen
contexts. Nonempty native object snapshots, prose, group members and
no-overwrite checks are preserved. All **37** retained exact EPUBs pass
EPUBCheck; final full regression and integrity hashes are recorded in
[E42](epub-image-sharpening-2026-11-28.json).

Silent reader testing is not accepted as complete: Thorium imports the new
grouped mask/sharpen proof but its reading window times out during initialization.
A previously imported older control reaches the same timeout; ordinary Quit
and reopening then encounters a computer-use service timeout. Its library bytes
were not inspected, and this comparison does not establish an internal reader
or exporter root cause. No image appearance, text selection or screen-reader
success is inferred. VoiceOver stayed Off, TTS was not activated, and reader
preferences were not changed. No publications were deleted or annotated.

RFL-22 remains partial/unticked pending actual reader visual and selectable-text
verification. Checklist tests no longer assume every listed slice is complete;
they enforce dated evidence on completed slices, status-correct ticks and an
explicit partial-to-undated-completion rejection. All **10/10** pass with
generated-document consistency. The previous 21 slices remain complete, all six
reflowable parent gates remain partial, and the phase remains **19/44**. This is
not completion of the remaining EPUB module. Changes stay local; GPL notices,
the dirty tree, installed main app, user documents and settings are preserved.

Final all-target rebuild/stage installation succeeds and the post-sharpening
Mac CTest run passes **125/125 (396.30 s)**. Rebuilt portable-on-Mac tests pass
**26/26 (0.30 s)**. Final integrity checks verify **five source/test files** and
**37 exact EPUBs** against their recorded hashes and zero-finding validator logs.
The scoped baseline diff is reviewed and whitespace checks are clean. No native
Windows/Linux runtime or fresh reader visual acceptance is claimed.

### 2026-11-28 — Drop caps with following inline images (E43)

Drop-cap body and heading paragraphs can now retain following inline images in
the same semantic paragraph. Shared model/writer/group validation requires an
opening letter or number before the first image. Native preflight allows only
Inline image frames; promoted/above-line/custom images, tables and groups still
require separate paragraph semantics. Lists and advanced effect-style/indent
cases remain outside this slice. Leading images and whitespace-, punctuation-
or format-only prefixes remain actionable rejections; disabling supported text
appearance retains the existing plain-export alternative.

The initial is not removed, split into a new span, duplicated or rasterized.
Original full Unicode text/runs and existing CSS first-letter/initial-letter
fallback remain in use. No print anchor geometry or reader shaping/wrapping
equivalence is claimed. Native settings, source text and anchor/group objects
are preserved, and image descriptions/resources remain separate from prose.

Focused checks pass **31 native cases** and **5/5 CTests** covering complete
writer/neutral suites, native-note setup and production drop caps. Eight story
layouts (standalone, linked, grouped and anchored-group, each with/without three
inline images in heading/body/RTL) pass initial appearance-on, appearance-off
and SLA-reopened export. Nonempty snapshots must include the three image objects
where present. Full original paragraphs, CSS/classes, direction, image count,
source snapshots and no-overwrite checks pass. The **25** retained EPUBs pass
EPUBCheck with zero findings. An integrity audit verifies **eight source/test
files**, **25 package hashes** and **36 inline references**, including image PNG
pixels and semantic paragraph/heading placement. Rebuilt portable-on-Mac tests
pass **26/26 (0.45 s)**; these are not native Windows/Linux runtime results.

The first native/production runs caught a remaining blanket rejection in native
document preflight; it was corrected without allowing promoted/custom/table/
group cases. A heading fixture was corrected to use the existing named-style
mapping, retaining its h1 assertion. Intermediate failures/build-only fixture
typos are not counted as final acceptance. Exact final build, regression logs,
source/proof hashes and boundaries are in
[E43](epub-inline-dropcaps-2026-11-28.json).

An optional browser-only CSS sanity check could not open the extracted local
XHTML because the browser policy disallowed file URLs. No local HTTP/data/blob,
alternate-browser or native-app workaround was attempted. No rendering, text
selection, EPUB-reader or VoiceOver acceptance is inferred. VoiceOver and all
reader/browser/security settings were untouched. RFL-23 remains partial and
unticked pending actual reader/visual review; all six reflowable parent gates
remain partial, the prior 21 slices remain complete and the phase is **19/44**.
Everything stays local, with GPL notices, user documents and unrelated changes
preserved; no GitHub, release, version or dependency changes.

Final all-target Mac build/stage installation succeeds. The full configured
CTest run passes **125/125 (399.52 s)** on final unchanged app/test source;
checklist tests pass **10/10** and generated HTML/Markdown consistency passes.
The final post-regression audit again verifies all eight source and 25 package
hashes plus 36 inline-image references. The scoped baseline diff and whitespace
checks are clean. These checks do not close the pending visual/reader gate or
certify native Windows/Linux runtime compatibility.

### 2026-11-28 — Bounded native RGB tone curves (E44)

The existing opt-in image-frame conversion path now preserves native RGB tone
curves instead of rejecting every EF_GRADUATE effect. It accepts 2–32 finite
normalized points, with increasing x coordinates separated by at least 0.000001,
and explicit native spline (0) or linear (1) interpolation. Authored y reversals,
endpoint holding and native spline clamping remain intact. The exporter does
not resample the curve or rewrite source parameters: only a local effect copy
is serialized canonically before passing it to the existing ScImage processor.

The entire effect list is checked before any native kernel runs. Count/token/
flag/range/spacing/nonfinite and 4096-unit curve-input bounds protect the legacy
parser and interpolation denominators. Other effects retain their 128-unit
parameter limit, and the existing effect-count, pixel, blur and sharpening work
limits remain in force. Original-byte opt-out, preview/cache/effect parameters,
source state and existing sRGB conversion policy are unchanged. Coloured tones,
one-point/oversized/near-coincident curves and assigned/print-CMYK equivalence
are not enabled by this slice. This is not app-wide hardening of every native
document-load or authoring parser.

Focused native tests pass **68/68** (65 data rows, the existing sharpening-limit
method and two lifecycle cases), including nine accepted and 17 rejected new
curve rows. Pixel/alpha comparison with the native kernel is supplemented by
independent inverted, constant and chained-invert/flip goldens. Identity,
nonmonotonic spline, endpoint holding, scientific/whitespace normalization,
32-point parameters above the old size limit and strict malformed negatives
are covered. Existing effect and source-preservation checks remain intact.

Production fixtures pass **24** page/anchor/group × effect × mask contexts,
each initially and after SLA reopening, retaining **48** EPUBs. Native object
snapshots, before/after prose, grouped text, dimensions/alpha and no-overwrite
checks pass. Linear curves have an independent per-pixel inversion oracle;
spline output uses native-pixel and non-noop/cross-context checks. Together
with 22 native accepted-effect proofs, all **70** retained EPUBs pass EPUBCheck.
The integrity audit verifies three source files and all 70 package hashes;
eight effect/mask asset groups each have identical PNG bytes across six
placement/reopen outputs. Rebuilt portable-on-Mac tests pass **26/26 (0.31 s)**.

[E44](epub-image-curves-2026-11-28.json) records exact build/test/validator logs,
source/proof hashes and final regression results. No reader, browser, VoiceOver,
TTS or settings action was performed this pass. Earlier reader-initialization
and local-file browser-policy failures remain historical unresolved constraints,
not newly retested failures. Native pixels/package checks do not certify fresh
visual flow or actual reader text selection. RFL-24 stays partial/unticked,
alongside RFL-22/23; the prior 21 slices remain complete and the phase remains
**19/44**. All changes are local, with GPL notices, unrelated changes and user
documents preserved. No commit/push/CI/release/version/dependency change.

Final all-target Mac build/stage installation succeeds and the full configured
CTest suite passes **125/125 (415.25 s)** on unchanged final app/test source.
Checklist tests pass **10/10** with generated-document consistency; the final
post-regression integrity audit passes all three source and 70 package hashes
plus eight stable asset groups. Scoped baseline diff and whitespace checks are
clean. These results do not certify fresh reader/visual or native Windows/Linux
runtime acceptance.

### 2026-11-28 — RGB process Colorize and integer fidelity (E45)

The existing opt-in image-frame conversion path now accepts single-colour
Colorize effects using exact named RGB process swatches and shades from 0 to
100. Unicode and long names are retained, not trimmed or case-normalized.
Parameter/name/delimiter/shade/range/process-model checks precede any native
kernel call. Missing/None, CMYK, Lab, spot and registration swatches stay explicit
rejections with targeted guidance. RGB component checks are defensive; no
colour-model/profile conversion is inferred. The native RGB effect uses the
existing export sRGB domain, not a claim of assigned-profile/print equivalence.

Only a local effect copy is normalized. Raw effect strings, source swatches and
flags, image/cache/alpha, source objects and original-byte opt-out are retained.
Native unit tests now compare the entire colour map; production snapshots also
require actual Color nodes, the RGB Unicode swatch/process flags where used,
and exact source object/colour definitions across export and SLA reopening.

Compatibility checks found a real numeric mismatch: ScTextStream delegates
integer reads to QTextStream, which interprets `010` as 8, whereas decimal
QString::toInt yields 10. A small local Qt probe confirmed this and native
hexadecimal handling. The export helper now matches fully consumed native
integer tokens for Colorize shade, brightness/contrast and curve count/mode;
other SLA attribute parsing is untouched. Partial/fractional/trailing garbage
remains rejected. Canonical decimal inputs retain their output.

Refreshed native tests pass **105/105** (102 data rows, the sharpening-limit
method and two lifecycle cases), with independent red/black/white, chain/flip,
brightness-8/32 and full native-pixel/alpha comparisons. Source-cache/effect/
palette/state and opt-out checks pass, including malformed models/flags/names/
shades, Unicode/255-unit names and native numeric formats. Production fixtures
cover **48** page/anchor/group × effect × mask contexts, each initially and after
SLA reopening, retaining **96** EPUBs. Colour/object snapshots, prose/group text,
image dimensions/alpha, no-overwrite and native hexadecimal shade equivalence
to decimal 50 pass. Full-red production pixels have an independent formula.

All **134** regenerated EPUBs (38 native plus 96 production) pass EPUBCheck.
The integrity audit verifies three source and 134 package hashes, 16 asset groups
with six identical placement/reopen outputs each, and **103** canonical image
assets unchanged from the pre-parser-fix baseline. Rebuilt portable-on-Mac tests
pass **26/26 (0.30 s)**; no native Windows/Linux runtime claim is made.

The initial full run was interrupted with exit 130 when the parser discrepancy
was found; earlier results are not final acceptance. Two new brightness rows
also reached an old assertion that assumed every brightness value was 35. It
was scoped to the original value, retaining the new independent 8/32 goldens;
the app was rebuilt and focused tests/proofs regenerated. Exact final logs,
source/package hashes and regression results are in
[E45](epub-image-colorize-2026-11-28.json).

No reader, browser, VoiceOver, TTS or settings action was performed. Reader
visual/selection review remains open; older reader/browser limitations are not
newly retested or bypassed. RFL-25 remains partial alongside RFL-22/23/24, with
21 prior slices complete and the phase still **19/44**. All changes are local,
preserving GPL notices, user documents and unrelated changes. No commit, push,
CI/release, version/dependency or installed main-app change.

Final all-target Mac build/stage installation succeeds. The full configured
CTest suite passes **125/125 (431.12 s)** on unchanged final source; checklist
tests pass **10/10** with generated-document consistency. The post-regression
read-only audit passes all three source and 134 package hashes, 16 stable
asset groups and 103 unchanged canonical image assets. Scoped task-baseline
diff and whitespace checks are clean. Fresh reader visual/selection and native
Windows/Linux runtime acceptance remain open; no phase-completion claim.

### 2026-11-28 — Camera JPEG orientation before EPUB crop (E46)

Repository inspection found that native JPEG import applies camera EXIF
orientation while EPUB frame-crop decoding used the raw, unrotated coordinates.
Independent pixel-permutation tests reproduced **14 failures**: all seven
non-default orientations, linked and embedded. Ordinary, absent and invalid
orientation controls passed. This is an actual crop-fidelity defect, not a
reader-only symptom.

The crop conversion path now enables JPEG decoder auto-transform after the
existing size limits and before sRGB normalization, effects and native frame
crop. Rotations and mirrors therefore use the same upright pixel coordinates
as native import. Original-byte JPEG export when conversion is off, other image
codecs, source metadata, separate covers and existing work limits are unchanged.
No cached native item drawing or source-file rewrite is introduced.

The final native checks pass **32/32** (30 data rows plus two lifecycle cases).
They cover all eight orientations linked/embedded, all eight big-endian controls,
absent/invalid tags and four variants: full image, partial crop, mirrored partial
crop and inverted partial crop. Independent coordinate mapping agrees with
native importer pixels/geometry. Exact source bytes, embedded-original removal,
cache/path/offset/scale/flip/effect-count/modified state and original-byte opt-out
are checked. These cases retain **120** native EPUBs.

Production export passes **48** orientation × page/inline-anchor/above-line-group
× linked/embedded contexts, initially and after SLA reopening. Pixel coordinates,
crop/flip/invert order, dimensions, descriptions, ordinary and grouped prose,
nonempty exact source-object snapshots, original-byte opt-out and no-overwrite
are checked, retaining **144** EPUBs. The production pixel oracle permutes the
ordinary orientation-1 decode; native tests separately validate those mappings.
The first production attempt reached a named anchored-image lookup limitation
while preparing opt-out. The final fixture instead removes the saved crop
attribute in SLA and reopens it for every context; no unrelated lookup API
change or earlier partial-run acceptance is claimed.

Rebuilt portable-on-Mac checks pass **26/26 (1.18 s)**. Full Mac and exact-package
EPUBCheck results are recorded in
[E46](epub-jpeg-orientation-2026-11-28.json). The initial test-only mixed-type
declaration compile error was corrected before reproduction and is excluded
from acceptance.

No VoiceOver, TTS, reader, browser or settings action was performed. Fresh reader
visual/selection and native Windows/Linux runtime acceptance remain open.
RFL-26 is partial/unticked; 21 earlier slices remain complete and the phase
stays **19/44** (Books **7/10**). All changes stay local, preserving GPL notices,
unrelated dirty-tree changes, user documents and the installed main app.
No commit/push, CI/release, dependency/font or version change.

Final all-target Mac build/stage installation succeeds, and all **126/126**
configured CTests pass in **442.22 s**, including the new 48-context production
test in **20.88 s**. All **264** exact retained EPUBs pass EPUBCheck 5.4.0
without findings. The read-only post-regression audit checks five source and
264 package hashes, 216 PNG and 48 original JPEG assets, 48 stable production
asset groups and 44 stable native groups. Absent/invalid tags agree with ordinary
orientation 1. Checklist tests pass **10/10**, generated documents are consistent
and scoped baseline diff/whitespace checks are clean. These are synthetic RGB
JPEG/export checks, not all colour models/profiles, fresh reader visual or
native Windows/Linux runtime acceptance. The slice and phase stay partial.

### 2026-11-29 — Semantic lists in table cells (E47)

Table paragraphs now retain cell-local list level, ordered/bullet kind and exact
native/configured marker. The validated writer emits real nested ul/ol/li inside
the original semantic cells; it never rasterizes text or guesses numbering.
Existing rich text, run languages, direction, relative leading, shading, native
paragraph metrics and column-header roles remain available. The rich list writer
is reused in a cell mode without creating note IDs/roles; ordinary table and note
branches retain their prior behavior. Cell-list CSS is conditional and scoped.

Native format/depth/marker validation runs before serialization. Lists reset at
cell boundaries, cannot invent missing parents, and reject empty items, missing,
misplaced, invalid or placeholder number marks. Separate marker styles, offsets
and effect indentation, unsupported global/restarted/custom-prefix numbering,
list drop caps and appearance-off custom metrics remain actionable failures.
The table/cell warning explains reader-controlled marker geometry, font and
hanging-indent differences from print.

Production tests found a genuine native bug: table numbers stayed as question
marks because document numbering visits DocItems text frames, not cell stories.
Table layout now invokes the existing native local-counter engine per origin
cell and reflows changed label widths once. This is not an exporter counter
substitute or a rewrite of global numbering. Independent cell counters and
actual nested 1., 1.3., 1.4. labels are verified.

The native slot passes **29/29** (27 data rows plus lifecycle), including eleven
accepted cases and sixteen negative cases. The writer slot passes with four
LTR/RTL × appearance packages, 56 invalid-model/writer checks, appearance-off
metric negatives and no-overwrite safety. Production passes twelve direct/grouped
× three anchor modes × LTR/RTL contexts, each initially and after SLA reopening,
with appearance on and off: **48** retained EPUBs. Exact nonempty source-object/
style snapshots, header roles, list nesting/labels, text/group content and
no-overwrite are checked. SLA intentionally omits generated list marks; explicit
position/type/string snapshots supplement the native read-only checks.

All **63** retained packages (eleven native, four writer, 48 production) pass
EPUBCheck 5.4.0 without findings. The semantic audit checks package/source hashes,
physical mimetype ordering, depth/list parents, header roles/labels/text and no
fake notes, including 178 semantic lists and 24 unchanged reopened-table groups.
Rebuilt portable-on-Mac tests pass **26/26 (1.46 s)**. Exact logs/hashes and final
regression/review outcomes are recorded in
[E47](epub-table-lists-2026-11-29.json).

Initial fixture/compile errors and the interrupted full run are excluded from
acceptance. The over-limit fixture was corrected from 300 to 513 for the existing
512-unit label bound; one-row header assertions use the existing scope=col
contract. The obsolete blanket cell-list rejection now tests unsupported marker
offsets, with positive list coverage provided by the new matrix. Product C++
stays unchanged during final full regression; final additional mark-state
assertions pass the post-regression all-target rebuild/stage install and
focused run (**29/29, 0.888 s**); the full writer regression also passes
**67/67 (0.848 s)**. No new product changes were made during that review.

No VoiceOver, TTS, reader, browser or settings actions are performed. Fresh
reader visual/selection/flow, advanced border/list combinations and wider
native-platform/format acceptance remain open. RFL-27 stays partial/unticked;
21 prior slices remain complete and the phase is still **19/44**, Books **7/10**.
All changes are local; GPL notices, unrelated changes, user documents and the
main installed app are preserved. No commit/push, CI/release, version/dependency
or font installation.

Final Mac regression: **127/127 (430.83 s)**, including the new production
test (**9.83 s**) and updated legacy anchored-table contract (**4.92 s**).
Checklist tests pass **10/10** with generated-document consistency. The final
post-review audit verifies all ten source and 63 package hashes, 178 semantic
lists and 24 identical reopened-table groups. Scoped baseline diff/whitespace
checks are clean. Reader visual/selection and native Windows/Linux acceptance
remain open; no phase-completion claim.

### 2026-11-29 — E48: drop caps across promoted body-paragraph blocks

Reflowable body paragraphs now retain their opening drop cap exactly once
before promoted images, tables and anchored groups. Continuation fragments and
promoted objects do not repeat the initial; group members retain their own
independent typography. The opening must still contain actual letter/number
text before the object. Paragraph shading and outer spacing remain shared,
and the warning explains that the initial clears before the block rather than
reproducing print wrapping. Custom-position images retain the existing inline
anchor policy and are not incorrectly reported as promoted blocks.

The exact compiled first-step sources are retained separately before further
closure work. Native **31/31**, neutral **65/65**, writer **67/67**, portable on
Mac **26/26**, and full Mac **128/128 (435.20 seconds)** pass. The production
matrix covers 24 contexts, appearance on/off and SLA reopening: **72 EPUBs**,
all clean in EPUBCheck 5.4.0. Source/style/object snapshots, no-overwrite,
Unicode order, strong prefixes, semantic table/group text, image bytes and the
single initial are checked. See [E48](epub-dropcap-blocks-2026-11-29.json).

Fresh reader acceptance is not claimed: the existing temporary Thorium fails
to launch before opening a proof (Cocoa 256 / launchd 163). Craft Anything's
clean-room session exposes no permitted target-inspection tools; no target
bytes, security settings or analysis permissions are bypassed, and no reader
root cause is asserted. The earlier browser-local-file restriction is not
worked around. VoiceOver and reader preferences remain unchanged.

RFL-28, P7-R01 and P7-R06 remain partial. Heading/list block placement, advanced
cap styles and the remaining reader/native-platform matrix are still required;
the phase remains **19/44**, Books **7/10**. All changes remain local; no
commit/push, release, version/dependency/font installation or user-document edit.

### 2026-11-29 — E49: grouped native notes and save/reopen integrity

The assembled publication now shares a bounded catalog of reachable live note
bodies and a used-call set across anchored-group scopes. Calls may precede the
group containing their materialized body. Native mark/style/membership checks,
duplicate calls/bodies, orphan detection and body/count bounds remain strict;
cached strings are not substituted for missing live bodies. Explicit omissions
follow grouped/anchored source scopes without silently omitting included calls.

Initial tests exposed native SLA restoration problems: grouped calls retained
zero numbers or endnotes lacked a body. Expanded story-range tests also exposed
a crash during inline-palette preview while reopening. Mark/note inventories,
deterministic reachable frame numbering, endnote aggregation, correct
story-range registration and checked host-page resolution repair these paths.
Missing document pages are checked before dereferencing. The native numbering
policy remains frame-based; arbitrary note formats/table-cell notes/nested
note-body objects are not newly claimed.

Thirty-two contexts cover direct/nested groups, all three anchor modes,
footnotes/endnotes and document/story numbering ranges, with call/body inside
or outside a group. Native **34/34** (including lifecycle) passes; initial and
SLA-reopened appearance on/off output gives **128 EPUBs**, all clean in
EPUBCheck 5.4.0 with one matched call/body/backlink and resolved reciprocal IDs.
Source SAX, body/cache/label/modified state, exact live text, one note frame,
mark lookup, page-less embedded sources, omissions and duplicate-call
rejection are checked. Full Mac **129/129 (445.68 seconds)** and portable on
Mac **26/26** pass. Exact core sources are retained before the next style-UI
review; see [E49](epub-grouped-notes-2026-11-29.json).

Further testing reproduced a separate style-discovery issue for excluded
grouped note bodies; that follow-up is not certified by E49's core snapshot.
New visual/keyboard/reader and native Windows/Linux acceptance remain open.
RFL-29/P7-R01 remain partial, phase **19/44**, Books **7/10**. No VoiceOver or
reader/settings changes; stopped only identified synthetic debugger/crash
children. Existing user charpalette timestamp remains unchanged. All work is
local, with no installed-app replacement, user-document edit or publication.

### 2026-11-29 — E50: note presets and restored native reader verification

The follow-up reproducer confirms that an excluded note body inside an anchored
group leaked its presets into the active EPUB style list. Grouped and ordinary
note frames now share the same omission-aware style collector. Named body and
strong presets are tested in all 32 contexts, including SLA reopening;
include-excluded discovery retains them deliberately. Actual mapped strong
runs are asserted, not just the presence of a style name.

All-target build/staged install, focused **9/9 (70.29 s)**, and final full Mac
**129/129 (416.86 s)** pass. All **128** styled-note packages pass EPUBCheck
5.4.0 and reciprocal-link/text/strong-markup checks. Two final source snapshots
and the earlier six-file core snapshot identify the exact tested revisions.
See [E50](epub-grouped-note-styles-reader-2026-11-29.json).

A fresh copy of the previously approved official Thorium 3.5.1 ARM64 artifact
matches its published checksum and launches normally from a new temporary
folder. The image was mounted read-only, copied and detached. This restores
reader QA without diagnosing the old bundle, changing clean-room access,
altering security settings or bypassing the earlier browser restriction.
Five exact synthetic EPUBs were imported into Thorium's local library, not
Books/iCloud. No voice, reader preference, annotation or external-link action.

The nested grouped endnote and grouped-body footnote each pass **three** real
Tab/Enter call/backlink round trips, restoring the same call and keyboard focus
without a crash or Escape/history substitute. Group prose and the complete
live Telugu note body are selected by native drag. Reopened image/table/group
drop-cap samples show one initial, shared shading, correct clear-before-block
flow and normal continuations. Table/row/cell structure is exposed; cell,
group and continuation text select exactly. Double-clicking the RTL initial
visibly highlights its O and the remaining word. AX summaries omit that
first-letter glyph, so speech, copy fidelity and assistive-technology behavior
are **not** certified. No unsupported specialist language claim is inferred.

RFL-28 and RFL-29 are complete for these stated narrow criteria: **23/29**
implementation slices. P7-R01–R06 all remain partial and the phase remains
**19/44**, Books **7/10**. Heading/list-hosted blocks, other unsupported note
forms, effects/compositing, formats, advanced typography and the broader
reader/native-platform matrix remain in the closure queue. Work continues
locally; no whole-phase announcement, publication or version change.

### 2026-11-29 — E51: semantic list-hosted anchored blocks

Promoted images, semantic tables and group members can now remain inside
their original ordered/bulleted list item. Text fragments retain one native
label/counter, shared spacing/shading, relative physical indents and only the
first fragment's first-line indent. Eight-level hierarchy is bounded; explicit
native labels win over the existing generic hierarchical fallback. Other
stories retain the established list writer. Member headings inside a list item
remain headings but do not split their owning item into different chapters.
Source-located warnings distinguish semantic flow from print coordinates.

The 72 native anchor/list/direction contexts pass both initial/reopened and
appearance on/off extraction, exact source/mark/geometry/anchor state and
no-overwrite checks. They yield 288 final EPUBs, plus four writer proofs.
All 292 are EPUBCheck-clean; 144 reopened chapter/CSS pairs match exactly.
Neutral tests pass 163/163, writer 68/68, native 74/74 and portable 26/26.
The final E51 Mac suite passes **130/130 in 480.87 seconds**. This result
refers to the retained E51 source snapshot, not subsequent multi-tone work.

Initial CSS used two EPUB-forbidden bidi properties, and actual reader review
showed a continuation aligned differently after its table. Replaced these with
`bdi dir=ltr` and outside-marker positioning, regenerated every accepted proof
and reran validation. Earlier proof folders are not acceptance evidence.
Three exact final native Thorium samples show correct ordered/RTL group flow,
semantic table/cell structure and real selection of table/group/continuation
text. VoiceOver, TTS and reader preferences remain unchanged; no Books import.

Evidence: `epub-list-anchored-blocks-2026-11-29.json`. Narrow RFL-30 is complete:
**24/30** slices. All six parent gates remain partial, phase **19/44**, Books
**7/10**. Heading-hosted blocks, other note/group appearance, broader effects,
formats, typography and reader/native-platform acceptance remain open. Changes
stay local; no version, release, GitHub or installed-user-application change.

### 2026-11-29 — E52: bounded multi-tone image conversion

Independent RGB/raw-CMYK goldens reproduced ten failures: the second cyan
duotone contribution used the first ink's curve, and tritone's third curve
table sampled its second ink. The two-line native fix also corrects ordinary
image-effect rendering, not just EPUB. Existing GPL notices are retained.

Opt-in frame-appearance conversion now accepts bounded process-CMYK
duotone/tritone/quadtone inks, exact Unicode names, shades and independent
linear/spline curves. Parameters are validated before legacy kernels run.
A source-located warning explains the clipped additive RGB approximation;
it is not ICC print/spot-ink proofing. The first production run exposed a
missing group-member warning; recursive extraction now propagates it with
the host anchor location. That failure was fixed, not waived.

Expanded native tests pass **311/311**: 84 independent kernel cases,
225 effect cases and two lifecycle checks, including mixed inks and saturation.
All **206 EPUBs** validate, 66 reopened pairs match, and all 134 previous effect
asset sets remain byte-identical. The full Mac suite passes **131/131 in
513.70 seconds** before the test-only mixed/clipping supplement; product/script/
CMake hashes are unchanged afterward. The expanded kernel, full EPUB workspace,
production effect script and setup then pass **4/4 in 84.71 seconds**. Portable
tests pass 26/26. Three exact Thorium proofs resolve with live text selection;
no reader settings, VoiceOver or TTS changed.

Evidence: `epub-image-multitone-2026-11-29.json`. Narrow RFL-31 is complete.
Other inks/profiles, pattern masks and wider reader/platform acceptance remain
open; this does not complete P7-R05 or the phase. Changes remain local.

### 2026-11-29 — E53: remaining non-spoken reader checks

Eleven exact proof hashes were checked against their existing validation
records, then reviewed in the fresh temporary Thorium. Sharpening, linear/
spline curves, half/full Colorize, orientation-6/8 image resources and LTR/RTL
table-cell lists now have stated visual/flow and actual text-selection evidence.
The tables expose table/row/column-header/nested-list AX structures; that is
not speech or keyboard/header-announcement approval. Tiny effect/camera assets
are not a perceptual print-colour or natural-photograph certification.

Standalone and anchored-group inline-cap proofs show header/body initials and
following images; ordinary continuations remain selectable through pagination.
However, a double-click visibly highlighted the heading word `Opening` while
the selected-text AX summary reported `Openin`. Clipboard/AT and specialist
complex-script approval were not obtained or inferred. **RFL-23 stays partial**;
this observation alone does not establish a source/copy regression or its cause.

Evidence: `epub-reflowable-reader-followup-2026-11-29.json`. Complete only narrow
RFL-22/24/25/26/27. The implementation sublist is **30/31**, the phase remains
**19/44**, Books **7/10**, and all six P7-R01–R06 parent gates stay partial.
No application source, reader preferences, speech controls, personal books,
installed app, version or Git state changed in this reader-only step. The reader
was returned to its bookshelf; checklist JSON/HTML/Markdown are consistent.

### 2026-11-29 — Authored paragraph font-size bases (E54 / RFL-32)

Reader controls separated two issues. Wrapping the initial or its word did not
fix selection summaries; isolating the initial also removed it from the exposed
heading, so neither wrapper ships. A font-size-only control instead revealed
that relative heading initials used the reader heading base: the authored size
was present only on child character spans. The new bounded paragraph base is
written on the actual text block, independently of local run overrides.

The native adapter, neutral model and writer now retain 0.1–1000pt paragraph
bases for body/headings, split/grouped text, table cells and live notes when
preserving supported appearance. Zero retains reader defaults; opt-out exports
no authored base. Invalid bounds/counts/follower ownership/non-text fields are
rejected. Source SAX, styles, geometry, note state, save/reopen and no-overwrite
behavior remain covered. No text was rasterized or rewritten in user documents.

Verified: **163 neutral**, **69 writer**, **58 focused native** checks; **225
EPUBCheck-clean packages** and **112 byte-identical complete XHTML reopen
pairs**; full Mac **132/132 (648.54s)** and portable-on-Mac **26/26**. The expanded
workspace matrix passed in 88.67s under validator load, near its old 90s limit;
its bounded test timeout is now 180s, with assertions unchanged. The final
configuration repeat passed **3/3 (70.42s)**, including fixture install, all
font-base rows and the full EPUB workspace (65.23s). This is not a native
Windows/Linux runtime certification.

Three exact native Thorium proofs show authored heading12pt, anchored-group24pt
and table-cell8pt initials/text with correct surrounding flow. Reader settings,
VoiceOver/TTS and clipboard were unchanged; the reader returned to its bookshelf.
The appearance-off import reused an existing identifier/title and is **not**
counted as opt-out reader acceptance. Native/DOM opt-out checks pass. A normal
continuation word also highlights fully while its AX selection summary truncates
a boundary; this does not establish source/copy corruption or resolve RFL-23.

Evidence: `epub-paragraph-font-bases-2026-11-29.json` and the separate initial
controls report. Only **RFL-32** is completed here. The implementation sublist is
**31/32**, phase **19/44**, Books **7/10**, and all six **P7-R01–R06 remain
partial**. Broader content/compositing/format/marker, reader/AT and native-platform
gaps are retained in the closure work document. Everything stays local; no
GitHub, commit, version, dependency, installed main app or user-document changes.

### 2026-11-29 — Intact heading images and list typography (E55/E56)

Own-line image anchors and supported rectangular artwork can now remain in one
semantic heading, using phrasing spans displayed on their own line. Text stays
selectable and in source order; no heading text or table is rasterized. Caption,
description/language, decorative role and supported width remain attached to the
image. Reader QA exposed concatenated image descriptions in the TOC; the final
writer uses actual heading text, with an alternative-text fallback only for
image-only headings. Heading-hosted tables/groups remain open work.

The next fix retains native paragraph font bases on semantic list-item wrappers
as well as child text. Parent/nested/sibling markers no longer inherit an
unrelated reader font size. It also fixes authored LTR group text inheriting RTL
from an owning list item, without changing source characters or RTL owner
markers. Font bounds, role ownership, independent child bases and appearance
opt-out are validated. Native counters, source/anchor/geometry/modified state,
SLA reopening and no-overwrite checks remain enforced.

Final combined verification: **211 neutral**, **95 writer**, **134 focused
native**, full Mac **133/133 (684.01s)** and portable-on-Mac **26/26 (0.54s)**.
The heading matrix has **216 EPUBCheck-clean packages**, **36 native contexts**
and **72 exact reopen pairs**. The list matrix has **406 clean packages**
(384 native,20 writer,2 diagnostic controls), **96 native contexts** and **192
exact complete XHTML/CSS/resource reopen pairs**. All216 heading payload sets
are unchanged after the list fix. EPUBCheck5.4.0 reports no findings.

Five final heading proofs in Thorium verify leading/multiple/grouped/RTL,
appearance-off and canonical SVG cases, actual continuation selections, and a
single intact text-only TOC target. Five list/control proofs reproduce the old
marker-size/direction defects and confirm the corrected native24/8pt bases,
LTR group isolation, actual text selections and distinct-ID appearance opt-out.
Reader defaults stayed unchanged; VoiceOver/TTS and clipboard were untouched.
Returned to bookshelf. No first-initial/copy, specialist-script/speech, Apple
Books or native Windows/Linux approval is inferred.

Evidence: `epub-heading-images-2026-11-29.json` and
`epub-list-typography-2026-11-29.json`. Complete **RFL-33/RFL-34** only:
implementation **33/34**, phase **19/44**, Books **7/10**. All six P7-R01–R06
and RFL-23 remain partial; no requirements waived. Incremental source/test
diff checks are clean; unrelated dirty changes and GPL headers are preserved.
Everything remains local, with no commits/pushes or installed-app replacement.

### 2026-11-29 — Explicit bounded hatch artwork (E57 / RFL-35)

The existing opt-in artwork converter now accepts single, cross and triple
hatches, with named colours, optional background, angle/spacing, rotation,
opacity and supported gradient masks. It snapshots values and uses the existing
native hatch kernel; it does not call mutable native item drawing in production.
Story text, tables and whole groups are never flattened. The inspector tooltip
explains support and remediation for dense hatches. Pattern/mesh/shadow/blend
and whole-group compositing requirements remain open.

Validate positive finite spacing, mode, colours and angle before rendering, and
bound estimated hatch work to32768lines as well as existing path/pixel limits.
Zero/negative/nonfinite/overdense/missing-colour inputs fail actionably. Native
full-item drawing remains an independent test oracle. Initial masked-hatch
comparisons exposed raster-grid-sensitive quantization; rendering that oracle
on the fixture's matching grid passes exact alpha and the existing one-level
black/white composited-channel bound. No tolerance was relaxed in final tests;
failed intermediate logs are retained.

Final verification: **70 focused native/inspector checks**, **18 production
contexts**, **104 EPUBCheck-clean packages**, **36 byte-identical complete
XHTML/CSS/image reopen pairs**, full Mac **134/134 (523.54s)**, portable-on-Mac
**26/26 (1.19s)**. Source text/path/geometry/masks/options/item counts and modified
state remain checked; SLA hatch data and no-overwrite behavior persist. The ZIP
validator checks physical local-header order, not central-directory iteration
order. No product packaging change was required.

Three exact reopened native Thorium samples visibly resolve a transparent
single hatch, a rotated semitransparent grouped cross hatch and a masked
decorative triple hatch. Exact **After** and **Selectable group tail** selections
confirm surrounding/group text remains live. Decorative artwork is absent from
AX image nodes, not speech certification. Reader settings, VoiceOver/TTS and
clipboard remain untouched; the reader returned to its bookshelf.

Evidence: `epub-hatch-artwork-2026-11-29.json`. Complete **RFL-35** only:
implementation **34/35**, phase **19/44**, Books **7/10**, all six parents and
RFL-23 still partial. Five incremental source/test/UI files have clean scoped
whitespace review; GPL notices and unrelated dirty work are preserved. No
commit, push, CI, release, dependency/version or installed-main-app change.

### 2026-11-29 — Native raster pattern masks and preview stability (E58 / RFL-36)

Selected image-frame crops now retain bounded native cached pattern masks in
alpha, luminance and both inverted modes. Export owns a copy of tile pixels and
dimensions, not source pattern items. Validate tile availability/32-bit format,
finite dimensions,8192px/side and16million pixels, bounded transforms and a
nonsingular matrix before painting. Native mirror/rotation/skew/offset behavior
and full-resolution image-scale compensation are retained. Crop-off controls
still preserve exact original PNG bytes. Located preflight warnings explain
cached tile resolution, vector members not being re-rendered, native luminance
policy and absent print-profile proofing.

Independent comparison found a real native preview bug: a16x12 source has a
12x9 preview cache (lowResScale1.33333). Pattern scale was compensated but its
offset was not, shifting fractional/skewed masks. Native drawing now divides
its temporary mask offsets by the preview scale, leaving authored values and
full-resolution values unchanged. Export uses native full-resolution image
scale compensation. Exact alpha and the existing one-level black/white
composited-channel bound are unchanged. Both preview and full-resolution
native drawing now agree with export.

The final fixture has **96 positive RGB/RGBA contexts**, ten malformed cases
and two lifecycle checks: **108/108 (14.278s)**. It covers four mask modes, six
RGB transform variants, ordinary/anchored/grouped placement, and24additional
semi-transparent-source cases for fractional/skew and nonuniform scaling.
Source-alpha128 bounds combined output alpha to128. Source caches/path/text,
pattern pixels, transforms, modified state, SLA reopening and no-overwrite
remain checked. Small ordinary-image fixtures were moved inside actual page
origins and now assert ownership: the earlier pasteboard placement changed
OwnPage on reopen, not the exporter's reading-order algorithm.

**384 packages pass EPUBCheck5.4.0 without findings**:288original RGB plus96new
RGBA packages. The expanded384outputs have **192 complete archive/OPF graph
reopen comparisons** after omitting only valid UTC modified timestamps; all
XHTML/CSS/image bytes remain exact. The288expanded RGB payload sets match their
previous validated counterparts, and192earlier image payload sets remain
unchanged. Full Mac **135/135 (565.40s)** ran on identical product code before
the RGBA-only data expansion; the exact earlier test-source snapshot/hash is
retained and the expanded108-case fixture separately passes after rebuilding.
Existing focused masks/crops/hatch tests pass50/50; portable-on-Mac26/26 passes.

Five exact Thorium proofs resolve fractional alpha, nonuniform inverted
luminance, portrait inverted alpha, rotated-content appearance-off luminance,
and combined transparent-source alpha. Before/After and group flow remain
visible across pages; exact After and group word selections pass. A longer
group-tail drag selected only a prefix, so whole-tail selection is not claimed.
Tiny synthetic rasters deliberately enlarge for inspection; this is not
high-resolution colour proofing. Reader defaults, VoiceOver/TTS, clipboard and
annotations remain untouched; returned to bookshelf. No Books, speech or
native Windows/Linux acceptance is inferred.

Evidence: `epub-pattern-masks-2026-11-29.json`. Complete **RFL-36** only:
implementation **35/36**, phase **19/44**, Books **7/10**, all six P7-R01–R06
and RFL-23 still partial. PSD source conversion was reviewed read-only and
remains open for bounded full-resolution/layer/profile handling. Five scoped
source/test files have clean incremental whitespace review; GPL notices and
unrelated dirty changes are preserved. All work stays local, without commit,
push, CI, release, version/dependency change or installed-main-app replacement.

## 2026-11-30 — E59: named drop-cap character appearance (P7-R06)

Named effect styles now request supported font face, RGB fill/shade, tracking
and default decorations without rasterizing or generating duplicate initial
text. Resolution uses a copy of the leading native character style and retains
direct overrides. Inherited presets and existing semantic mappings remain
separate; no inferred roles or source-style cleanup is introduced.

Style/host-base-specific CSS prevents one initial from borrowing another's
colour or size. Native effect runs can already have a large point size, so the
fallback uses the actual paragraph base rather than multiplying that run size
again. Normal case/tracking values are explicit. Initial-only font faces enter
asset discovery, but their reader-selected typographic-unit coverage is not
certified. Native automatic decoration metrics are **-1**, not zero; custom
metrics and unsupported effects still receive source-located findings.

Final verification: **136/136 Mac CTest** (649.25 s), **26/26 portable targets**
on Mac, **56 focused native checks**, **96 writer** and **211 neutral** QtTest
results. Twenty-four body/heading/cell/group contexts cover named, inherited
shaded and direct-colour overrides, LTR/RTL, appearance off/on and SLA reopening.
Fifteen malformed-effect cases and existing drop-cap guards pass. All **98 EPUB
packages** pass EPUBCheck 5.4.0 without messages; **48 complete resource-payload
reopen pairs** match after normalizing only OPF modification time. Native SAX
text/styles, geometry, dirty state and no-overwrite assertions pass.

Five exact Thorium proofs verify the stated red/tinted/blue underlined initials,
heading/cell/group placement, ordinary continuation/tail word selection and
plain appearance opt-out. Reader settings, clipboard, annotations, TTS and
VoiceOver are untouched; returned to bookshelf. AX summaries still omit the
visually present initial. No initial-word copy/speech/accessibility, exact print
line-fit, specialist script, native named-note, Books or native Windows/Linux
acceptance is inferred. Those requirements stay open.

Missing prepared static font fixtures were restored from retained local proofs
with all existing pinned hashes and licence intact. The same official validator
was restored to a temporary QA folder and checksum-verified; nothing was
installed or added as a repository binary. Evidence and source snapshots:
`epub-dropcap-styles-2026-11-30.json` and
`/private/tmp/apscribe-epub-dropcap-styles-2026-11-30-xlbbtL`.

Complete **RFL-37** only: implementation **36/37**, phase **19/44**, Books
**7/10**. All six P7-R01–R06 and RFL-23 remain partial. Eight source/test files
passed incremental whitespace/header review; unrelated dirty changes and GPL
notices are preserved. No commit, push, CI, release, version change or main
installed-app replacement. Keep the remaining reflowable work local.

## 2026-11-30 — E60: flattened RGB PSD source conversion (P7-R04)

Flattened three-channel 8-bit RGB PSD v1 images with raw or PackBits/RLE
composite pixels now export as sRGB PNG, using full source bytes rather than
editor previews. A bounded export-local helper leaves the existing layered PSD
importer unchanged and needs no optional PSD codec or new linked dependency.
One valid RGB ICC resource is retained for conversion; untagged RGB uses the
existing declared sRGB assumption. Duplicate/conflicting/invalid profiles,
malformed sections/rows and active custom layer requests receive findings.

Bounds are 128 MiB compressed input, 16 million pixels, 30000 px per side,
4 MiB/4096 resource records and 1 MiB ICC data. Each RLE scan line must produce
exactly its declared width within bounded packet work. Empty layer/mask data
is required; layered/extra-channel/high-depth/other-mode/ZIP/PSB conversion is
still pending, not waived. Print colour/profile policy and other PSD metadata
are not reproduced. Source text/tables are never flattened for this feature.

Final checks: **138/138 Mac CTest** (646.59 s), **27/27 portable targets** on Mac,
**43 decoder cases** and **51 focused native checks**. The decoder also passes
the same suite with Clang address/undefined-behaviour instrumentation, including
all truncation points and **4000 deterministic mutations**. No sanitizer
diagnostics; Qt itself is not instrumented and leak checking is disabled. This
is not exhaustive fuzzing or a security certification.

The **48 native contexts** cover raw/RLE, linked/embedded, standalone/inline/
anchored-group, untagged/Display-P3 and full-source/crop output, with SLA reopen.
All **96 EPUBs** pass EPUBCheck 5.4.0 without messages. **48 complete package
payload pairs** match after normalizing only OPF modification time. Pixel,
source-byte/cache/path/attribute/geometry/text/dirty-state and no-overwrite
checks pass; untagged native editor pixels provide an independent plane oracle.
Tagged output uses the original QImage's sRGB conversion as its oracle, not an
independent colour proof. Ten malformed/custom-selection assertions pass too.

Three exact Thorium samples resolve raster/crop/caption content and preserve
ordinary selectable text; grouped After continues visibly and selectably on
the next page. Small synthetic rasters deliberately enlarge for inspection,
not resolution proofing. Reader settings, TTS, VoiceOver, clipboard and
annotations remain untouched; returned to bookshelf. No Books, screen-reader,
production PSD corpus, cross-monitor colour or native Windows/Linux approval.

Evidence: `epub-psd-sources-2026-11-30.json`; retained source/proofs/logs in
`/private/tmp/apscribe-epub-psd-2026-11-30-PtmcPi`. Complete **RFL-38** only:
implementation **37/38**, phase **19/44**, Books **7/10**; all six P7-R01–R06
and RFL-23 remain partial. GPL notices/unrelated dirty work are preserved.
Everything stays local: no commit/push, GitHub write, CI, release, version or
dependency change, system font install or installed-main-app replacement.

## 2026-11-30 — E61: untagged grayscale PSD sources (P7-R04)

Flattened one-channel 8-bit untagged grayscale PSD v1 raw/PackBits-RLE
sources now convert to neutral RGB PNG using the declared sRGB assumption.
The source-located `psd-gray-assumption` warning states explicitly that this
is not Gray ICC, print dot-gain or document soft-proof conversion. Profile-tagged
gray is rejected rather than silently relabelled. All previous resource, input,
dimension and row-work bounds remain; native import and source files are unchanged.
Warning classification follows inspected source bytes even when the editor preview
is stale. Both RGB-to-gray and gray-to-RGB link replacement directions pass.

Final verification: **138/138 Mac CTest** (752.48 s), **27/27 portable**
targets on Mac, **56 decoder results** (including 8000 deterministic mutations
and all truncations) and **76 focused native results / 72 contexts**. The decoder
also passes ASan/UBSan with no diagnostics (Qt uninstrumented, leak checks off;
not exhaustive fuzzing/security certification). The gray matrix adds raw/RLE,
linked/embedded, standalone/inline/group and full/crop coverage with SLA reopen.
All **144 EPUBs** pass EPUBCheck 5.4.0 without messages; **72 complete normalized
payload pairs** match after changing only OPF modification time. All **96 prior
RGB normalized package payloads** are unchanged. Exact pixels and source/cache/
geometry/owner-text/dirty-state/no-overwrite assertions pass.

Three actual Thorium samples show full/cropped/grouped gray images, captions
and ordinary selectable continuation/group text; the grouped After continuation
is selectable on the next page. Returned to bookshelf, settings unchanged.
No VoiceOver, TTS, clipboard, annotations, user books or Apple Books checks.
Synthetic enlarged tiny rasters are structural evidence, not colour proofing.

Evidence: `epub-grayscale-psd-2026-11-30.json`; retained proofs/source/logs at
`/private/tmp/apscribe-epub-gray-psd-2026-11-30-N1mzLE`. Complete **RFL-39 only**:
implementation **38/39**, phase **19/44**, Books **7/10**; all six P7-R01–R06
and RFL-23 remain partial. Gray ICC/dot-gain, other modes/extra-alpha/high-depth/
ZIP/PSB/layers, vector/multipage and broader reader/platform work remain pending.
GPL notices/unrelated dirty work preserved. Local only: no commit/push, GitHub,
CI, release, version/dependency change or installed-main-app replacement.

## 2026-11-30 — E62: indexed PSD palettes and transparency (P7-R04)

Flattened one-channel 8-bit indexed PSD v1 raw/PackBits-RLE source pixels
now expand through exactly 768 planar RGB palette bytes and export as sRGB PNG.
A valid optional RGB ICC profile feeds the existing colour pipeline; untagged
palettes use the declared sRGB assumption. Defined-count metadata accepts 1–256
entries, absent count means 256, and undefined pixel references are errors.
One declared transparent index is preserved as alpha; malformed/duplicate/out-of-
range metadata (including ambiguous 65535) is rejected, not guessed. This is
palette transparency, not support for extra alpha/spot channels. Source bounds,
layer/custom-selection guards and source/editor-cache preservation are unchanged.

Final checks: **138 unique Mac checks passed after targeted rerun** (824.8 s), **27/27 portable** targets on Mac,
**165 decoder results** (108 indexed rows plus retained checks and palette guards),
**173 focused native results / 168 contexts**, and **165 ASan/UBSan results**
without diagnostics. All truncations and **12000 deterministic mutations** run;
Qt itself is uninstrumented, leak checks off, not exhaustive fuzzing/security
certification. The indexed matrix adds 96 contexts: raw/RLE, linked/embedded,
standalone/inline/group, untagged/Display-P3, full/crop, opaque/transparent.
All **336 EPUBs** pass EPUBCheck 5.4.0 without messages; **168 complete normalized
payload pairs** match after changing only OPF modification time. Prior **144 RGB/
gray payloads** remain unchanged. Exact visible RGBA and source/state checks pass;
crop may canonicalize hidden RGB behind zero alpha. Independent native opaque
palette pixels match, but the legacy editor ignores palette transparency and is
not an alpha oracle; authored alpha/pixel fixtures provide that check.

Three actual Thorium proofs show palette colours/transparent bands, crops,
caption/description and selectable ordinary/group/next-page continuation text.
Returned to bookshelf; reader settings, VoiceOver, TTS, clipboard and annotations
untouched. Tiny enlarged rasters are structural checks, not colour proofing. No
Books, speech/AT, production PSD corpus, older-macOS or native Windows/Linux
approval. Existing Qt deployment/deprecation/offscreen/font and denied global
character-palette cache warnings remain; no permission expansion was made.

Evidence: `epub-indexed-psd-2026-11-30.json`; source/proofs/logs retained at
`/private/tmp/apscribe-epub-indexed-psd-2026-11-30-wsmfSu`. Complete **RFL-40 only**:
implementation **39/40**, phase **19/44**, Books **7/10**. All six P7-R01–R06
and RFL-23 remain partial. Other PSD modes/profiles/extra-channels/high-depth/
ZIP/PSB/layers, vector/multipage and broader readers/platforms remain pending.
GPL notices/unrelated dirty work preserved; local only, no commit/push, GitHub,
CI, release, dependency/version change or installed-main-app replacement.

Initial full run:137 passed and one combined EPUB test timed out at180.03s,
without an assertion failure, while package validation also ran. The unchanged
source passed the same combined test under its original180-second limit in
133.6s after other work ended. Both logs are retained; this is not
a clean first pass, and no timeout/assertion/coverage setting was weakened.

## 2026-11-30 — E63: embedded Gray ICC PSD conversion (P7-R04)

Bounded flattened one-channel8bit PSD raw/RLE Gray sources with embedded v2/v4
tone-curve ICC profiles now convert to sRGB instead of being blocked or relabelled.
The decoder retains the Gray profile separately, checks its directory bounds,
unique signatures and aligned payloads, then the native adapter validates/converts
with the existing LittleCMS2 dependency. A separate export-local context fixes
relative-colorimetric intent and no black-point compensation; no document/CMM
strategy or description-keyed transform cache is modified. Require interpretable
Gray tone curve/white point, permitted class/PCS and a valid transform; malformed
profiles stay source-located errors. No inferred untagged print dot-gain or soft
proof. The psd-gray-profile notice replaces the untagged-assumption warning only
when actual inspected source bytes carry a valid profile, including stale previews.

Final checks: **138/138 Mac CTest** (601.09 s), run after package validation;
**27/27 portable** targets on Mac, **238 decoder results** with **16000 mutations**
and all truncations, **238 ASan/UBSan results** without diagnostics, and **198
focused native results /192 contexts**. Native positive guards cover64 class/
version/curve/source-replacement combinations and12 malformed profiles inside
one method, not extra counted QtTest rows. Main24new matrix contexts use a
linear D50 Gray v2 profile with raw/RLE, linked/embedded, standalone/inline/group
and full/crop, each after SLA reopen. Analytic sRGB and actual sampled-table
interpolation provide independent pixel references within1code/channel. An
initial reference incorrectly treated sampled curves as continuous gamma near
black; corrected interpolation and tighter tolerance pass without changing CMM
output to satisfy that assertion. Qt/CMM themselves are uninstrumented; leak
checks off, not exhaustive fuzzing/security/production colour certification.

All **384 EPUBs** pass EPUBCheck5.4.0 without messages; **192 complete normalized
payload pairs** match after changing only OPF modification time. All **336 prior
RGB/untagged-gray/indexed payloads** remain unchanged. Source/profile/cache/
geometry/attributes/owner text/dirty-state/no-overwrite checks pass. Three actual
Thorium v2-linear proofs show full/cropped/grouped Gray conversion, captions
and selectable ordinary/group/next-page continuation text. Returned to bookshelf;
no VoiceOver, TTS, clipboard, settings or annotations. Tiny enlarged rasters are
structural reader checks, not monitor/print calibration. No Apple Books, AT,
older-macOS or native Windows/Linux certification. Existing deployment/font/
offscreen/denied global character-palette cache warnings remain.

Evidence: `epub-gray-icc-2026-11-30.json`; source/proofs/logs at
`/private/tmp/apscribe-epub-gray-icc-2026-11-30-KvDn7u`. Complete **RFL-41 only**:
implementation **40/41**, phase **19/44**, Books **7/10**. All six P7-R01–R06
and RFL-23 remain partial; broader Gray/profile/print/PSD/vector/multipage and
reader/platform work remains pending. GPL notices/unrelated dirty work preserved.
Local only: no commit/push, GitHub, CI, release, dependency/version change, system
font install or installed-main-app replacement.

## 2026-11-30 — E64: tagged CMYK PSD conversion (P7-R04)

Bounded flattened four-channel8bit PSD v1 raw/PackBits-RLE sources with a valid
embedded CMYK ICC profile now export as sRGB PNG. Composite plane polarity
normalizes to C/M/Y/K ink bytes, not fake RGB pixels; source size/profile/samples
stay separate until native LittleCMS conversion. No Qt6.8 CMYK-image API or new
dependency. Require matching bounded v2/v4 ICC storage and a valid native CMM
class/PCS/white point/forward transform. No guessed document/default print
profile or arithmetic ink-to-RGB fallback. Separate context fixes relative intent/
noBPC/no optimization; source-linked psd-cmyk-profile notices explain loss of
print separations/soft-proof overrides. RGB/CMYK source replacement without
preview refresh is classified from actual bytes. Existing bounds and source/
cache/attributes/geometry/owner-text/dirty-state/no-overwrite guarantees persist.

Final checks: **138/138 Mac CTest** (630.47 s), after package validation;
**27/27 portable** targets on Mac, **251 decoder results** and **251 ASan/UBSan
results** without diagnostics, all truncations and **20000 deterministic mutations**.
CMYK fuzz uses an explicitly non-transformable ICC scaffold to bound storage
work, not as a colour oracle. Qt/CMM themselves uninstrumented, leak checks off;
not exhaustive fuzzing/security certification. **223 native results/216 contexts**
include24new CMYK raw/RLE, linked/embedded, standalone/inline/group and full/crop
cases with SLA reopen. Independent legacy PSD raw ink bytes match exactly; a
separate original-sample CMYK16/RGB16 path agrees within1code/channel. That path
uses the same CMM library, not independent colour science or press calibration.
Fifteen malformed/profile cases and changed-source/stale-preview controls pass.

All **432 EPUBs** pass EPUBCheck5.4.0 without messages; **216 complete normalized
payload pairs** match after changing only OPF modification time. All **384 prior
RGB/gray/indexed payloads** remain unchanged. Three actual Thorium proofs show
full/cropped/grouped colour output, caption/description and selectable ordinary/
group/next-page continuation text. Returned to bookshelf; no VoiceOver/TTS,
clipboard, settings or annotations. No Books/AT/production press-profile corpus,
older-macOS or native Windows/Linux certification. Existing deployment/font/
offscreen/denied character-palette cache warnings remain.

The positive CMYK corpus is the existing GenericCMYK.icm (225824bytes), credited
to Graeme Gill/Argyll CMS and documented as public domain by its unchanged
GenericCMYK.txt. Repository guidance says generic profiles are not for exacting
colour precision. The1MiB profile cap remains: bundled ISOcoated1052612bytes
is still outside it. Untagged/larger/broader CMYK/press cases need prepared
colour-managed copies or further work; no blanket CMYK/PSD completion claim.

Evidence: `epub-cmyk-psd-2026-11-30.json`; source/proofs/logs at
`/private/tmp/apscribe-epub-cmyk-psd-2026-11-30-F6dcnJ`. Complete **RFL-42 only**:
implementation **41/42**, phase **19/44**, Books **7/10**. All six P7-R01–R06
and RFL-23 remain partial. GPL notices/unrelated dirty work preserved. Local only:
no commit/push, GitHub, CI, release, dependency/version change, system-font
install or installed-main-app replacement.

## 2026-11-30 — E65: bounded larger CMYK press profiles (P7-R04)

Raised only the embedded CMYK ICC resource ceiling to **2 MiB**. This enables
the already-bundled **ISOcoated_v2_300_bas.icc (1052612 bytes)**, previously
rejected by the 1 MiB ceiling. RGB/indexed/Gray retain **1 MiB**; the total
resource limit remains **4 MiB**, with all source/pixel/directory/RLE bounds
unchanged. Reuse the existing isolated profile-required LittleCMS conversion;
no guessed/default print profile, native-import rewrite, new dependency or
text rasterization. Existing source/cache/geometry/attribute/owner-text/dirty
state guarantees persist. Only four source files changed in this slice.

Final verification: **264 decoder results** (176 ms), **264 ASan/UBSan results**
(643 ms), all truncations/20000 deterministic mutations retained; **247 native
results/240 contexts**, including24new ISO raw/RLE, linked/embedded, standalone/
inline/group and full/crop cases before/after SLA reopen. Native real ISO and
marked padding-only exact2MiB QA derivative produce identical PNGs and match
the separate original-ink16bit reference within1code/channel. Above-cap
2MiB+1/+2 fail with located errors and unchanged stale-preview/cache/document.
RGB/indexed/Gray oversize and global4MiB resource boundaries remain tested.
The smaller storage boundary scaffold is not a colour oracle; no real profile
is truncated. Derivatives are marked ApsQ in memory, zero-padded and have their
profile ID cleared. Original profile and notice files remain byte-identical.

**480 EPUBs** pass EPUBCheck5.4.0 without messages; **240 complete normalized
reopen pairs** match, normalizing only OPF modification time. All **432 prior
E64 payloads** remain unchanged. **138/138 full Mac CTest** (620.1 s), run
after package validation, and **27/27 portable** targets on Mac pass. Three
actual Thorium ISO full/cropped/group proofs preserve image/caption/reading
flow and exact ordinary/group/next-page text selection. Reader returned to
bookshelf; no VoiceOver/TTS/preferences/clipboard/annotations used or changed.

The bundled basICColor 2007–2010 zlib/libpng notice and GenericCMYK/Graeme Gill
credit are preserved; no new third-party asset imported. Legacy PSD raw ink
oracle is independent of the decoder; RGB16 reference uses the same LittleCMS
library, not independent colour science or calibrated press/monitor proofing.
ASan covers the decoder, not Qt/CMM internals; leaks off, not exhaustive fuzzing.
Existing deployment/deprecation/font/offscreen/denied cache warnings remain.
No Books/AT/older macOS/native Windows/Linux certification. Above2MiB, untagged
and broader profile/PSD/codec/reader/platform cases remain pending.

Evidence: `epub-press-icc-2026-11-30.json`; logs/proofs/source snapshot:
`/private/tmp/apscribe-epub-press-icc-2026-11-30-SbcDnL`. Tick **RFL-43 only**: implementation **42/43**,
phase **19/44**, Books **7/10**. All six P7-R01–R06 and RFL-23 remain partial;
declaredComplete=false. GPL notices/unrelated dirty work preserved. Local only:
no commit/push/GitHub/CI/release/version/dependency/system-font change or
installed-main-app replacement.

## 2026-12-02 — Finite R01–R06 closure contract and semantic note bodies

`EPUB_REFLOWABLE_ACCEPTANCE.json` now defines finite, evidence-backed cases for
each of the six existing gates. The clickable checklist renders these beneath
the stable parent IDs; personal browser ticks cannot change verification status.
No new endless series of format micro-slices is being substituted for closure.

R01-02 (heading-hosted tables/groups), R01-03 (live table-cell foot/endnote
calls) and R01-04 (semantic objects in note bodies) are verified. Evidence files
record actual package/native/reader checks, discovered failures and exact
limits. Note-body extraction retains images, captions, descriptions/languages,
decorative roles, tables and direct/nested groups without rasterizing text or
cells. A shared scoped block writer prevents duplicate IDs/resources and keeps
exact reciprocal note links. A persistent inner wrapper fixes Thorium popup
list-marker clipping and inline-caption spacing. Native SAX caches retain
registered document-owned objects; foreign/missing ownership fails safely,
and the native loader rebinds caches only during full document loading.

Final note-body results: 147 native, 268 writer, 405 neutral and 405 sanitizer
passes; 136 fresh clean EPUBCheck packages and 48 complete reopen pairs. Final
native Thorium proofs verify table/image/nested-group flow and actual text
selection; three fully observed keyboard table-note cycles restore original
call focus. Full Mac 141/141 passed before final wrapper/ownership adjustments;
the subsequent final staged EPUB 10/10 regression passes in 225.78 seconds.
Those runs are not misrepresented as coverage of later group-compositing work.
Portable 27/27 passes. E82 links the finite evidence. The three remaining R01
cases and the R02–R06 gates stay open; Phase 7 is **not complete**.

Whole-subtree group compositing is now under test separately. Its scope and
limitations remain visible in R01-05; no verification tick is granted for code
alone. Local only: no commits, pushes, GitHub/CI, releases, version/dependency,
main-installed-app, VoiceOver, TTS or reader-preference changes.

## 2026-12-02 — E81: bounded16-bit Lab PSD ZIP (P7-R04)

Flattened three-channel 16-bit-per-channel Lab PSD ZIP (with or without prediction) now imports and exports. Original BE full-range unsigned words become interleaved host-endian Lab16 codes, with all bits retained through LittleCMS conversion before final 8-bit sRGB PNG output. Standard untagged D50 Lab and the existing matching bounded v2/v4 Lab ICC pipeline policy are retained; no signed-chroma or ICC v2 PCS encoding is guessed. Native Lab16 preview is colour-managed from original words in an isolated CMM context, labelled sRGB after conversion rather than attaching a Lab ICC to RGB bytes. Existing 8-bit paths remain unchanged. The 4-million-pixel/1 MiB Lab ICC bounds remain. 32-bit Lab is explicitly rejected because Adobe documents Lab8/16,not32. Verification: 1,864 decoder/sanitizer results and 120,000 deterministic mutations; 534 legacy plus147 focused native results across672 unique contexts,including24 new crop/linked/embedded/anchor/group save-reopen contexts,24 plain-vs-prediction comparisons,22 direct profile/ZIP cases and18 native/export invalid-source cases. Neutral ramps match an analytic D50 reference;alternate Lab-double/RGB16 colour reference and explicit early-quantization negative control pass. All48 new EPUBs pass EPUBCheck;1296 prior complete normalized payloads are unchanged,with672 matching reopenpairs. Independent psd-tools decoding recovers exact words from24 Lab sources. Three Thorium full/crop/group proofs render with selectable continuation/group text. Mac141/141 and portable27/27 pass. Broader profile/raw-RLE/layer/real-file/colour/reader/platform gaps remain open. Local only;no VoiceOver.

Lab16 PSD image codes are full-range unsigned BE words. Neutral a*/b*=0 maps to0x8080;L*=0–100 maps0–65535. This is not signed chroma or legacy ICC v2 PCS0xff00 storage. Primary-source references are recorded in doc/epub-psd-lab-depth-2026-12-02.json;no vendor implementation was copied. TYPE_Lab_16 consumes host words and independently applies the selected profile pipeline;physical Lab-double/RGB16 reference and analytic neutral-ramp checks verify the mapping. A premature8-bit conversion negative control differs in all22 direct cases. Adobe permits Lab8/16,not32;32-bit Lab remains an explicit unsupported mode/depth combination,not invented future float support.

Native Lab16 now uses an isolated original-word CMM transform for preview and labels the resulting RGB preview sRGB;the source PSD/ICC is untouched. Existing8-bit Lab behavior remains unchanged. The first native run caught the built-in untagged Lab profile class distinction and also output collisions from copying old QA proofs;the class check was corrected and the clean-folder final run passed. Attempt1 logs are retained locally,not counted as successful verification.

48fresh EPUBCheck5.4.0 passes plus1296unchanged recursively validated complete normalized payloads,not1344fresh validator runs.672complete reopenpairs.24psd-tools1.27.0 exact raw-word comparisons;existing QA environment reused,no dependency installation. Three Thorium full/crop/group proofs render with captions/descriptions and selectable After/grouped text,including next-page continuation. Chooser animation/state and selection retries were resolved through fresh state and a stable reader folder. Returned to bookshelf;no settings,TTS,VoiceOver,clipboard,annotations or user-document changes.

Mac141/141 pass in 754.13s.62EPUB functions remain covered by3disjoint metadata-driven partitions with original90/180second limits.534legacy+147focused results include672unique contexts,not duplicate lifecycle rows. Portable27/27 and1864ASan+UBSan results run on Mac,not native Windows/Linux certification. Existing deployment/deprecation/font/offscreen/denied-cache warnings remain. Initial full-run timeout/interruption under host load is retained in attempt1 logs;declaration-order rebalance keeps every case/limit and the final141target run passes.

Tested15-file snapshot/logs/proofs:/private/tmp/apscribe-epub-lab-depth-2026-12-02-3oZkrp. GPL headers and bundled profile credits/notices remain unchanged. No new package,platform-specific API,workflow,test target/slot/timeout or app version. Suggested review commits are recorded in the evidence JSON;none created or pushed.

Tick RFL-59 only:implementation58/59,phase19/44,Books7/10. All P7-R01–R06/RFL-23 remain partial;declaredComplete=false. Lab16 raw-RLE/layers/extra channels/PSB,broader ICC/numeric/PCSXYZ/real-file/measured-colour/reader/platform work remain pending. Local only;main-installed app untouched.

## 2026-12-02 — E80: bounded16-bit CMYK PSD ZIP (P7-R04)

Flattened four-channel 16-bit-per-channel CMYK PSD ZIP (with or without prediction) now imports and exports. Stored ink complements are normalized once at full precision into native-endian ink words, then converted using the matching embedded CMYK ICC and LittleCMS TYPE_CMYK_16; reduction to 8-bit sRGB PNG happens after colour conversion. No RGB/alpha reinterpretation or default print profile is guessed. Native preview remains 8-bit. The 4-million-pixel and 2 MiB CMYK-profile bounds remain. 32-bit CMYK is explicitly rejected: Adobe documents CMYK at 8/16 bpc, not 32-bpc HDR. Verification: 1,755 decoder/sanitizer cases and 114,000 deterministic mutations; 535 legacy plus 123 focused native results across 648 contexts, including 24 new CMYK crop/linked/embedded/anchor/group save-reopen cases, 24 native plain-vs-prediction comparisons, six direct ICC cases (generic, press and exact-2-MiB padding-only QA derivative), 19 new export rejection sources and 18 native rejection checks. All 48 new EPUBs pass EPUBCheck; 1,248 prior complete normalized payloads are unchanged, with 648 matching reopen pairs. The independent psd-tools reader recovers exact stored words and ink amounts from all 24 CMYK sources. Three Thorium full/crop/group proofs retain selectable text and next-page continuation. Mac 141/141 and portable 27/27 pass. Broader CMYK/profile/raw-RLE/layer/real-file/reader/platform verification remains open. Local only; no VoiceOver.

CMYK is supported at16 bits per channel (64bits of CMYK colour data per pixel). Adobe mode/depth documentation explicitly permits CMYK8/16,not32-bpc HDR.32-bit CMYK stays an explicit error,not a synthetic float format or invented pending requirement. See the primary-source links in the evidence JSON.

Original BE stored complement words become native-endian full-range ink words exactly once;TYPE_CMYK_16 consumes those words before final8-bit PNG output. Native preview stays8bit through the existing raw-CMYK inverse path,with explicit checks for each ink channel. The K channel is never treated as alpha. Existing8-bit/RGB/Gray/Lab/ICC policies are retained.

24new CMYK persistence contexts use the two bundled generic/press profiles;24direct native plain-vs-prediction comparisons and six source-replacement cases cover generic,real press and exact2MiB padding-only QA derivative,each ZIP2/3. Alternate CMYK-double-percent/RGB16 reference agrees within1code/channel;the reference shares LittleCMS and is not measured independent colour/ICC-conformance/press proof.19new bad exports and18native rejects preserve cache/path/source/dirty state and located preflight errors. The structural non-transformable CMYK fuzz scaffold is an export-only negative control.

48fresh EPUBCheck5.4.0 passes plus1248unchanged recursively validated complete normalized payloads,not1296fresh validator runs.648complete reopenpairs.24psd-tools1.27.0 raw comparisons recover exact stored words and ink amounts. Reuse existing QA venv only;no package/dependency install. Three Thorium press-profile full/crop/group proofs render and preserve exact continuation/group text selection and next-page After. A chooser action was retried after fresh state and a pointer selection after page animation;final state/selection verified. Returned to bookshelf;no settings,TTS,VoiceOver,clipboard,annotations or user-document changes.

All141Mac targets pass in 783.61s;62EPUB functions remain fully covered by three disjoint metadata-driven partitions. Existing90/180second limits retained. Portable27/27 and1755ASan+UBSan cases run on Mac,not Windows/Linux certification. No assertion failure or timeout retry in this slice;existing deployment/deprecation/font/offscreen/denied-cache warnings remain.

GPL headers and bundled profile credits/notices remain unchanged;no vendor implementation copied. Only independently authored format/algorithm handling is added. Evidence:doc/epub-psd-cmyk-depth-2026-12-02.json;logs/proofs/15-file tested snapshot:/private/tmp/apscribe-epub-cmyk-depth-2026-12-02-RcAeUG.

Tick RFL-58 only:implementation57/58,phase19/44,Books7/10. All six P7-R01–R06/RFL-23 remain partial;declaredComplete=false. CMYK raw-RLE/layer/spot/other-profile/real-file/colour/reader/platform gaps and higher-depth Lab/other modes remain.32-bit CMYK is intentionally unsupported,not a pending standard-format feature. Local only:no commit,push,GitHub,CI,release,version or main-installed-app change.

## 2026-12-02 — E79: bounded higher-depth grayscale PSD ZIP (P7-R04)

Flattened one-channel 16-bit integer and finite SDR 32-bit float grayscale PSD ZIP (with or without prediction) now imports and exports. Original grayscale precision is retained through Gray ICC-to-sRGB conversion, then encoded as the existing 8-bit PNG output. Untagged 16-bit assumes encoded sRGB; untagged 32-bit assumes linear sRGB. Tagged 32-bit requires an explicit identity Gray kTRC in an XYZ input/display/output ICC profile. Nonlinear/LUT/ambiguous float profiles, HDR/negative/non-finite samples and higher-depth raw/RLE remain explicit errors. The 4-million-pixel bound is retained. Verification: 1,682 decoder and sanitizer cases, 108,000 deterministic mutations; 535 legacy plus 99 focused native results across 624 contexts, including 48 new grayscale persistence/crop/linked/embedded/anchor/group cases, 48 native plain-vs-prediction comparisons, 24 direct higher-depth Gray ICC conversions and 28 new bad-source checks. All 96 new EPUBs pass EPUBCheck; 1,152 earlier complete normalized payloads are unchanged, with 624 matching reopen pairs. The independent psd-tools reader recovers exact source samples from all 48 new grayscale files. Three Thorium full/crop/group proofs retain selectable text and next-page continuation. Mac 141/141 and portable 27/27 pass. Broader Gray ICC, PSD, real-file, reader and platform work remains open. Local only; no VoiceOver.

16-bit Gray ICC accepts the existing bounded tone-curve,parametric and explicit A2B1 lut16 XYZ/Lab paths at original sample precision.32-bit requires explicit linear identity kTRC and finite SDR[0,1],never an inferred LUT transfer or HDR clipping. Untagged16 maps encoded-sRGB neutral levels;untagged32 maps linear sRGB. Original Gray ICC is never attached to RGB-labelled pixels. Native preview remains8bit;original file/profile/cache are not rewritten.

24direct ZIP2/3 ICC cases cover8tagged16-bit and4tagged32-bit variants,using alternate DBL-to-RGB16 CMM input/output. Analytic gamma1/gamma2 neutral references also pass;not independent measured colour or a general ICC-conformance/press proof.48new native plain-vs-prediction comparisons and28bad-source controls retain located errors and stale-RGB-preview safety.

96fresh EPUBCheck5.4.0 passes plus1152unchanged recursively validated complete normalized payloads,not1248fresh validator runs.624complete reopenpairs.48psd-tools1.27.0 exact one-channel word/float comparisons use the existing temporary QA venv;no install,system package or application dependency change. Three exact Thorium grayscale full/crop/group proofs retain selectable continuation/group text and next-page After;returned to bookshelf without settings/TTS/VoiceOver/clipboard/annotation/user-document changes.

All141Mac targets pass in 808.79s;62EPUB functions remain completely covered by three disjoint metadata-driven partitions. Existing90/180second limits retained;no assertion failure/timeout retry in this slice. Portable27/27 and1682ASan+UBSan results run on Mac,not Windows/Linux certification. Existing deployment/deprecation/font/offscreen/denied-cache warnings remain.

Algorithm/sample facts checked against Adobe PSD specification,maintainer psd-tools and existing LittleCMS format API (links in evidence JSON). No vendor implementation copied;GPL and existing profile/credit notices preserved.

Evidence:doc/epub-psd-gray-depth-2026-12-02.json;logs/proofs/15-file tested snapshot:/private/tmp/apscribe-epub-gray-depth-2026-12-02-WpcJVl.

Tick RFL-57 only:implementation56/57,phase19/44,Books7/10. All six P7-R01–R06/RFL-23 remain partial;declaredComplete=false.32-bit Gray nonlinear/sampled/LUT/other classes/PCS,HDR,other higher-depth modes/raw-RLE/layers/alpha/PSB and broader real/reader/platform verification remain pending. Local only:no commit,push,GitHub,CI,release,version or main-installed-app changes.

## 2026-12-02 — E78: bounded higher-depth RGB PSD ZIP (P7-R04)

Flattened three-channel16-bit integer and finite SDR32-bit floating RGB PSD ZIP, with/without prediction, now imports and exports using depth-specific row reconstruction.16-bit word accumulation is modulo65536;32-bit accumulates shuffled byte planes before interleaving BE floats. Higher precision survives until export-local sRGB conversion,then8-bit PNG.32-bit requires explicit linear RGB ICC or untagged linear sRGB;reject HDR/negative/non-finite/nonlinear/ambiguous data,no silent tone mapping.4million-pixel bound.1537decoder/ASan+UBSan results and102000deterministic mutations;535legacy plus51focused native results across576contexts,including48new linked/embedded/inline/group/crop save-reopen cases and19new rejection sources.96new current EPUBCheck passes,1056prior complete normalized payloads unchanged,576complete reopenpairs.48independent psd-tools comparisons recover exact16-bit words/32-bit float bytes.Three Thorium full/crop/group proofs retain selectable text and next-page continuation. Mac141/141 and portable27/27 pass. Higher-depth non-RGB,raw/RLE,HDR/layers/alpha/PSB and broader real/reader/platform validation remain open. Local only,no VoiceOver.

Native preview remains8bit;source/profile precision is not overwritten. Colour oracle uses the same Qt CMM,not measured independent colour. Independent psd-tools checks source sample bytes only. Existing warnings for deployment target/deprecation/fonts/offscreen/denied caches remain. A new test literal compile ambiguity was fixed before verification;no assertion failure. Initial140-target run hit shardA180s,was cancelled,and is retained separately. Three complete disjoint shards fix test-process sizing under unchanged180s limits;final run is post-fix,not a clean first pass.

All141Mac targets pass in 735.8s;original limits retained.62EPUB functions have complete disjoint shard coverage. Portable27/27 and1537sanitizer results run on Mac,not Windows/Linux certification.96fresh EPUBCheck runs plus1056unchanged recursively validated payloads,not1152fresh validator runs.

Facts verified against Adobe PSD specification,maintainer psd-tools compression/sample interpretation and Qt QColorSpace documentation (links in evidence JSON). No vendor implementation copied;GPL and existing credits unchanged. No new app/system package installed;reuse temporary pinned QA-only psd-tools venv.

Evidence:doc/epub-psd-higher-depth-2026-12-02.json. Logs,proofs and15-file tested snapshot:/private/tmp/apscribe-epub-psd-depth-2026-12-02-QIpWEz.

Tick RFL-56 only:implementation55/56,phase19/44,Books7/10. All six P7-R01–R06/RFL-23 remain partial;declaredComplete=false. Higher-depth non-RGB,raw/RLE,HDR/layers/alpha/PSB,broader real-file/ICC/reader/platform checks remain pending. Local only:no commit,push,GitHub,CI,release,version or main-installed-app change. No VoiceOver/TTS/settings/clipboard/annotations/user-document changes.

## 2026-12-02 — E77: bounded8bit PSD ZIP prediction (P7-R04)

ZIP prediction now restores bounded 8-bit RGB/Gray/indexed/CMYK/Lab channel scan lines using modulo-256 horizontal accumulation,reset at every row and plane. Exact checksum-valid zlib storage/profile/length limits remain.1391decoder and1391sanitizer results,96000deterministic mutations,535native results/528contexts,30new direct prediction comparisons(60ZIP total),12new bad-prediction cases(26bad sources total).48new current EPUBCheck passes,1008prior complete normalized payloads unchanged,528complete reopenpairs. 24independent psd-tools1.27.0 RGB comparisons match authored source planes byte-for-byte;three Thorium prediction full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass.16/32bit/layer/extra-alpha/PSB and broader real/reader/platform verification remain open;local only,no VoiceOver.

Compression3 expands through the existing checksum/length-bounded zlib helper,
then restores each8bit channel scan line with unsigned modulo256 cumulative
addition. First samples remain unchanged;never carry into the next row/plane.
Shared helper validates positive width<=30000,rows and division-first product
<=64000000bytes before mutation;exact64million boundary,COW aliases and
bad dimensions/overflow are tested. Native/export retain source,profile,
colour/alpha/depth/layer policies. No16/32bit byte shuffling is inferred.

1391decoder/1391ASan+UBSan checks,96000mutations;198new predicted rows
plus manual hand-authored wraparound/reset/width-one vectors and guards.
535native results/528contexts include24new RGB source/profile/crop/anchor/
embedded/SLA cases,30new direct mode/profile/level controls(60ZIP total),
and12new malformed-source cases(26total). Native ZIP/raw previews match all
channels;exported PNGs identical. Existing unsupported-code negatives now
use4/5 rather than valid compression3;positive prediction fixtures added.
Raw data merely labelled3 is still invalid unless it is a valid zlib stream;
no content guessing or fallback. Qt/zlib/CMM libraries uninstrumented,leaks
off;not exhaustive security or measured-colour/conformance certification.

Twenty-four synthetic RGB composites match authored source planes and prior
ZIP controls byte-for-byte in isolated psd-tools1.27.0. ImageMagick cannot
read either ZIP mode;its failed diagnostic is retained,not an app failure.
QA-only venv/package versions recorded;no app/system package changes.
Independent decoder only;not broad real-file/colour proof.
48new current EPUBCheck5.4.0 passes;1008prior normalized complete payloads
unchanged with recursive provenance. Not1056fresh validator executions.
528complete reopenpairs match;only OPF modification timestamp normalized.
Three Thorium RGB prediction full/crop/group proofs render;exact After/
selectable/next-page After selected. Returned to bookshelf;DEFAULT100%,
neutral/paginated unchanged,TTS inactive;no VoiceOver/settings/clipboard/
annotations/user-document changes.

All139Mac targets pass in 748.08s;shards {"workspace_verification_epub":165.78,"workspace_verification_epub_b":39.58}.
Original180s limits and complete disjoint EPUB coverage retained. Portable
27/27 on Mac. No workflow/app-dependency/version changes,CI run or native
Windows/Linux certification. Main installed app untouched.

Facts checked against [Adobe PSD Image Data](https://www.adobe.com/devnet-apps/photoshop/fileformatashtml/)
and maintainer-owned [prediction source](https://raw.githubusercontent.com/psd-tools/psd-tools/main/src/psd_tools/compression/__init__.py)
/ [composite row count](https://raw.githubusercontent.com/psd-tools/psd-tools/main/src/psd_tools/psd/image_data.py).
Algorithm facts only,no vendor implementation copied/app dependency;GPL/
bundled credits unchanged. No feature assertion failure or timeout retry;
existing deployment/deprecation/font/offscreen/denied-cache warnings remain.

Evidence:doc/epub-psd-prediction-2026-12-02.json;logs/proofs/source snapshot:
/private/tmp/apscribe-epub-psd-prediction-2026-12-02-TI2Ouh.
Tick RFL-55 only:implementation54/55,phase19/44,Books7/10. All six
P7-R01–R06/RFL-23 remain partial;declaredComplete=false.16/32bit prediction,
layer/high-depth/extra-alpha/bitmap/PSB and broader real/ICC/readers/platforms
remain open. Local only:no commit/push/GitHub/CI/release/version/main-app change.

## 2026-12-02 — E76: bounded PSD ZIP composites (P7-R04)

Bounded 8-bit RGB/Gray/indexed/CMYK/Lab PSD ZIP without prediction now uses one complete checksum-valid zlib stream with exact declared planar length. Preserve source profiles, palette transparency and existing colour policy; reject truncated/trailing/concatenated/dictionary/raw-deflate/gzip/overlong streams. Native composite preview/import uses the same bounded expansion and propagates decoding failures rather than reporting damaged files successful. 1191 decoder and 1191 sanitizer results,90000 deterministic mutations,511 native results/504 contexts,30 direct native raw-vs-ZIP comparisons and14 bad-source checks.48 new current EPUBCheck passes,960 prior complete normalized payloads unchanged,504 complete reopen pairs. Three Thorium RGB full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass. ZIP prediction,layers/high depths/extra channels and broader real/reader/platform coverage remain open;local only,no VoiceOver.

The shared helper expands one zlib-wrapped stream into declared planar bytes
plus1sentinel under64million bytes. Require checksum-valid stream end,zero
remaining input and exact output. Existing resource/profile/channel/dimension
and empty-layer export policies remain;no guessed alpha/prediction/layers.

Native composite loading reuses its raw-plane interpretation after bounded
expansion. Propagate failed loadLayer and raw stream status;previous code
could report damaged flattened sources successful. No editor-cache export.
Thirty direct native cases compare all preview channels and exact exported
PNG against raw sources;fourteen bad sources cover12ZIP and raw/RLE truncation.

1191decoder/1191ASan+UBSan results,90000mutations;198new rows cover5modes,
6widths,3compression levels,profiles and palette transparency. Prefixes,
checksum/wrapper/dictionary/trailing/short/long data,128MiB input,64million
output boundary and expansion bombs checked. System zlib1.2.12 reused;
Qt/zlib/CMM library internals uninstrumented,leaks off,no exhaustive security
or measured-colour/conformance certification.511native results/504contexts
include24new RGB linked/embedded/ordinary/inline/group/crop/SLA cases.

48new current EPUBCheck5.4.0 passes,960prior complete normalized payloads
unchanged with recursive provenance. Not1008fresh validator runs.504complete
reopenpairs match,only OPF modification timestamp normalized. Thorium3.5.1
RGB full/crop/group proofs render;After/selectable/next-page After selected.
Returned to bookshelf;DEFAULT100%,neutral/paginated unchanged,TTS inactive.
No VoiceOver/settings/clipboard/annotations/user-document changes.

All139Mac targets pass in 700.24s;shards {"workspace_verification_epub":133.52,"workspace_verification_epub_b":43.94}.
Original180s limits and complete disjoint EPUB coverage retained. Portable
27/27 on Mac. Local portable CI definitions declare existing zlib explicitly:
Linux package and Windows runner vcpkg/toolchain/bin path. YAML parses;
no CI dispatched,Windows/Linux native run,local install or dependency upgrade.

Primary facts: [Adobe PSD Image Data](https://www.adobe.com/devnet-apps/photoshop/fileformatashtml/),
[zlib API](https://zlib.net/manual.html),and official
[Windows runner environment](https://github.com/actions/runner-images/blob/main/images/windows/Windows2022-Readme.md).
No implementation copied;GPL and bundled credits unchanged.

Development records:54initial new positive failures were expected-image
colour-profile metadata omissions;raw-vs-ZIP comparisons already passed.
Added authored DisplayP3 metadata to oracle. First focused launch aborted
before tests due absent temporary preference directory;created QA-only dirs.
Both logs retained. Existing deployment/deprecation/font/offscreen/denied-cache
warnings remain;no final failed assertion or timeout retry.

Evidence:doc/epub-psd-zip-2026-12-02.json;logs/proofs/source snapshot:
/private/tmp/apscribe-epub-psd-zip-2026-12-02-oWU28t.
Tick RFL-54 only:implementation53/54,phase19/44,Books7/10. All six
P7-R01–R06/RFL-23 remain partial;declaredComplete=false. ZIP prediction,
layer/high-depth/extra-alpha/bitmap/PSB and broader real/ICC/readers/platforms
remain open. Local only:no commit/push/GitHub/CI/release/version/main-app change.

## 2026-12-02 — E75: ICC Lab pass-through placeholders (P7-R04)

ICC v4 Lab DToB1 now accepts exact16-byte bACS/eACS placeholders as channel pass-through,irrespective of opaque signature,pairing or order;no colour-appearance model inferred. Keep reserved/channel/alignment/storage/overlap/count checks and bounds through neighboring stages.992decoder and992sanitizer results,84000deterministic mutations,487native results/480contexts,96direct profiles,144raw input cases x3channels,12invalid selected-profile cases.48new current EPUBCheck passes,912prior complete normalized payloads unchanged,480complete reopenpairs. Three exact Thorium full/crop/group proofs retain selectable text. Mac139/139,portable27/27 pass. Wider numeric/CMM-reader/real/PCS/PSD/reader/platform gaps remain;local only,no VoiceOver.

ICC10.16.2.5/Tables64–65 require bACS/eACS channel pass-through,including
opaque payloads and unpaired/reversed sequences. Validate exact16-byte storage
and common reserved/channel/alignment/bounds/overlap/32element checks;carry
neighboring range envelopes unchanged. No colour-appearance model inferred.
Unknown/unsafe/malformed profiles still block;source/editor cache unchanged.

Facts checked in [ICC specification](https://archive.color.org/specifications/ICC.1-2022-05.pdf)
and matching official [LittleCMS2.19 MPE dispatcher](https://raw.githubusercontent.com/mm2/Little-CMS/lcms2.19/src/cmstypes.c).
No implementation copied,new dependency or GPL/credit changes.

992decoder and992ASan/UBSan results,84000mutations;Qt/CMM internals
uninstrumented,leaks off,not exhaustive security/conformance certification.
487native results/480contexts include24new main cases,96direct profiles,
144raw inputs x3channels and12invalid selected-profile cases. Identity-only
pipelines preserve values and signed zero with0stages;other variants match
placeholder-free float outputs/stage counts. Authored Lab-double/RGB16 oracle
agrees within1code/channel,not measured colour. Raw beyond-Lab8 controls
diagnose engine pass-through,not broader source export-range acceptance.

48new current EPUBCheck5.4.0 passes,912prior complete normalized payloads
unchanged with recursive provenance checks;not960fresh validator runs.
480complete reopenpairs match. Three Thorium full/crop/group proofs render
with selected After/selectable/next-page After. Returned to bookshelf;
DEFAULT100%,neutral/paginated unchanged,TTS inactive;no VoiceOver/settings/
clipboard/annotations/user-document changes.

All139Mac CTest targets pass in 711.08s;shards {"workspace_verification_epub":137.7,"workspace_verification_epub_b":39.67}.
Complete disjoint EPUB coverage and180s limits retained;portable27/27 on Mac.
Not native Windows/Linux/Books/accessibility or broad real-profile acceptance.

Build recovery:missing generated CMake autogen metadata and two temporary
pinned OFL notices. Restored exact notices from original pinned official Noto
release archives,verified ZIP/font/notice hashes,9configuration values and
3optional cache-key absences. Fixed scratch audit regex to require real keys.
No tests/pins weakened,font install/upgrade,dependency/version/main-app change.
No feature assertion failure or timeout retry;existing Qt/deployment/font/
offscreen/denied-cache warnings remain. Configuration evidence and logs:
/private/tmp/apscribe-epub-lab-acs-2026-12-02-0vYiCc/config-verification.json.

Evidence:doc/epub-lab-acs-2026-12-02.json;logs/proofs/source snapshot:
/private/tmp/apscribe-epub-lab-acs-2026-12-02-0vYiCc.
Tick RFL-53 only:implementation52/53,phase19/44,Books7/10. All six
P7-R01–R06/RFL-23 remain partial;declaredComplete=false. Wider numeric/
CMM-reader/real/PCSXYZ/PSD/readers/platforms remain open. Local only:
no commit/push/GitHub/CI/release/version/dependency/main-app replacement.

## 2026-12-01 — E74: repeated floating Lab curve breakpoints (P7-R04)

Bounded floating Lab curves now accept non-decreasing repeated breakpoints. Empty formula/sample segments retain storage,signature,count,finite-parameter checks but own no input or interpolation endpoint. Preserve the last non-empty boundary owner across empty runs;fix isolated sampled-right-endpoint bounds.943decoder and943sanitizer results,78000deterministic mutations,463native results/456contexts,84direct repeated-curve cases,112raw boundary inputs across3channels with no invalid/divide-by-zero/overflow flags and restored floating environment.9invalid-profile preflight cases retain source/cache/dirty safety.48new current EPUBCheck passes,864prior normalized complete payloads unchanged,456complete reopenpairs. Three exact Thorium full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass. Existing CMM numeric file-reader restrictions and broader profile/PCS/reader/platform gaps remain;local only,no VoiceOver.

Equal finite adjacent breakpoints are accepted without sorting/merging or
rewriting source curves. Empty formula and sampled segments are fully parsed
and bounded as data,but own no functional input or implicit endpoint. Keep
the last non-empty endpoint across empty runs;following samples interpolate
from that owner. An isolated sampled-right-endpoint query now uses its exact
stored value. Positive-width interval envelopes and domain checks remain
conservative;decreasing/NaN/Inf/invalid storage still reject explicitly.

Facts checked in [ICC10.16.2.2](https://archive.color.org/specifications/ICC.1-2022-05.pdf)
and matching official CMM2.19 [curve behavior](https://raw.githubusercontent.com/mm2/Little-CMS/lcms2.19/src/cmsgamma.c)
/ [implicit endpoints](https://raw.githubusercontent.com/mm2/Little-CMS/lcms2.19/src/cmstypes.c)
/ [numeric reader limits](https://raw.githubusercontent.com/mm2/Little-CMS/lcms2.19/src/cmsplugin.c).
No implementation/dependency copied or patched;GPL/bundled credits retained.

943decoder and943ASan/UBSan results,78000deterministic mutations;Qt/CMM
internals uninstrumented,leaks off,not exhaustive fuzz/security certification.
463native results/456contexts include24new mixed repeated-curve raw/RLE,
linked/embedded,standalone/inline/group,full/crop SLA-reopen cases.84direct
profiles cover four class headers,single/4096sample,32segment repeated runs,
formula/sample transitions,consecutive empties and signed-zero boundaries.
112raw inputs x3channels match independent piecewise/interpolation equations;
no invalid/divide-by-zero/overflow flags during native read/evaluation and
previous floating environment restored. Native Lab-double/RGB16 equations
match export within1code/channel;not measured colour/conformance proof.
9invalid selected profiles block with located errors despite integer tables.

48new current EPUBCheck5.4.0 runs have no messages;864previous complete
normalized payloads unchanged with recursive archive/report/provenance checks.
Not912fresh validator executions.456complete reopenpairs match,only OPF
modification timestamp normalized. Three Thorium full/crop/group proofs
render with exact ordinary/group/next-page text selection. Returned to
bookshelf;DEFAULT100%/neutral/paginated unchanged,TTS inactive. No VoiceOver,
preferences,clipboard,annotations or user books used/changed.

All139Mac CTest targets pass in 661.2s;EPUB shard times {"workspace_verification_epub":128.65,"workspace_verification_epub_b":39.09}.
Original complete disjoint coverage and180s limits retained;portable27/27
on Mac. Not native Windows/Linux/Books/AT or broad real-profile acceptance.

Development evidence retained:2initial isolated sampled-endpoint failures
fixed in bounds logic,not assertions;2initial native failures traced by a
standalone probe to1e20f diagnostic samples rounding beyond the installed
CMM reader limit. Supported-scope fixtures use1e19,still far outside reachable
engineering bounds. CMM limit NOT bypassed;1e30empty-sample negative test
keeps explicit failure/no fallback. Existing deployment/deprecation/font/
offscreen/denied-cache warnings remain. No final failed assertion,timeout
retry or permission/dependency expansion.

Evidence:doc/epub-lab-repeats-2026-12-01.json;logs/proofs/source snapshot:
/private/tmp/apscribe-epub-lab-repeats-2026-12-01-rBGMa3.
Tick RFL-52 only:implementation51/52,phase19/44,Books7/10. All six
P7-R01–R06/RFL-23 remain partial;declaredComplete=false. Wider numeric/
CMM-reader/real/PCSXYZ/PSD/readers/platforms remain open. Local only:
no commit/push/GitHub/CI/release/version/dependency/main-app replacement.

## 2026-12-01 — E73: floating Lab segmented curve sets (P7-R04)

Bounded floating Lab DToB1 curve sets now support formula types0–2 (power/log/exp) and interior float samples,including the implicit left endpoint. Validate whole declared finite formula domains,storage,reserved fields,strict breakpoints,first/last formulas,shared versus overlapping curve data and conservative reachable envelopes;never invent clipping or fall back from a broken selected transform. 906decoder and906sanitizer results,72000deterministic mutations,439native results/432contexts,64direct curve profile cases,72raw boundary inputs plus6discontinuity inputs and12invalid-curve preflight cases.48new current EPUBCheck passes,816prior complete normalized payloads unchanged,432complete reopen pairs. Three Thorium full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass;local only,no VoiceOver. Wider numeric/real-profile/PCS/reader/platform corpus remains pending.

Selected DToB1 now accepts bounded cvst/curf/parf/samf curves with all three
standard formula families and sampled interiors. Whole closed finite formula
domains are validated,not just current pixels. Undefined/CMM-clamped power/
log domains and non-finite arithmetic are explicit errors. First/last segments
are formulas;sampled interiors include the implicit previous-segment value
and every interior extremum in conservative bounds. Exact breakpoint and
adjacent-float ownership are checked against the native colour engine.

Bounds are engineering policy,NOT full ICC conformance:32segments,strict
finite breakpoints,4096stored samples/interior segment,absolute gamma32,
parameter/breakpoint magnitude1e10,reachable-envelope1e10. Whole closed-
segment checks may reject excluded-left singularities. Repeated breakpoints
and subnormal sampled widths remain unsupported;the latter avoids platform-
dependent flush-to-zero division. Shared curve storage accepted,partial
overlap/unequal aliases rejected;reserved/offset/size/count checks retained.
No clipping/guessed functions/default-profile or integer-table substitution.

Facts/equations checked in [ICC10.16.2.2](https://archive.color.org/specifications/ICC.1-2022-05.pdf)
and official [CMM parser](https://raw.githubusercontent.com/mm2/Little-CMS/master/src/cmstypes.c)
/ [formula behavior](https://raw.githubusercontent.com/mm2/Little-CMS/master/src/cmsgamma.c).
No implementation/profile/dependency copied;GPL and bundled credits unchanged.

906decoder and906ASan/UBSan results,72000deterministic mutations;Qt/CMM
internals uninstrumented,leaks off,not exhaustive fuzz/security certification.
439native results/432contexts include24new mixed-channel power/log/exp
raw/RLE,linked/embedded,standalone/inline/group,full/crop SLA-reopen cases.
64direct curve combinations cover linear/formula/non-monotonic sampled,
single/4096sample and shared curves across four class-header derivatives.
72raw boundary inputs plus6discontinuity inputs each check3channels.
12invalid-curve profiles block despite valid alternate integer tables.
Independent equations/interpolation feed standard Lab-double/RGB16 and
agree within1code/channel;not measured colour or device-conformance proof.

48new current EPUBCheck5.4.0 runs have no messages;816previous complete
normalized payloads unchanged with recursive archive/report/provenance checks.
Not864fresh validator executions.432complete reopen pairs match,normalizing
only OPF modification time;all current archives check XML,unique names,
first/stored mimetype and valid UTC time. Three Thorium mixed-curve full/
crop/group proofs render with exact ordinary/group/next-page selections.
Returned to bookshelf;DEFAULT100%/neutral/paginated unchanged,TTS inactive.
No VoiceOver/preferences/clipboard/annotations/user books changed.

All139Mac CTest targets pass in 704.18s;shard times {"workspace_verification_epub":134.25,"workspace_verification_epub_b":41.81}.
Disjoint complete EPUB coverage and180s limits retained;portable27/27 on Mac.
Not native Windows/Linux,Books,AT,real-profile or measured-colour acceptance.
Development fixed mixed-auto test declaration and missing direct decoder
header include before final verification. Existing Qt deployment/deprecation/
font/offscreen/denied-cache warnings remain;no final failed assertion,
timeout retry or permission/dependency expansion.

Evidence:doc/epub-lab-curves-2026-12-01.json;logs/proofs/source snapshot:
/private/tmp/apscribe-epub-lab-curves-2026-12-01-ZiJBou.
Tick RFL-51 only:implementation50/51,phase19/44,Books7/10. All six
P7-R01–R06/RFL-23 remain partial;declaredComplete=false. Wider domains/
elements,real/PCSXYZ/PSD/readers/platforms remain open. Local only:no commit/
push/GitHub/CI/release/version/dependency or installed-main-app replacement.

## 2026-12-01 — E72: floating Lab ICC matrix/CLUT support (P7-R04)

Bounded ICC v4 relative-intent DToB1 mpet matrix/float-CLUT pipelines now convert embedded Lab PSD samples to sRGB. Physical Lab units and negative intermediate values retained; CLUT input clipping only, no element-output clipping or selected-transform substitution. DToB1 precedes AToB1/A2B0; DToB0 is not a relative fallback. Strict storage/channel/finite/arithmetic bounds and located rejection remain. 883 decoder and sanitizer results,66000 deterministic source/policy mutations,415 native results/408 contexts,48 direct float combinations plus 2 other-intent controls and 8 float rejection cases. 48 new current EPUBCheck passes,768 prior validated complete normalized payloads unchanged,408 complete reopen pairs. Three exact Thorium full/crop/group proofs retain selectable text. Mac139/139 and portable27/27 pass. Curves/other float elements,broader profiles/PCS/readers/platforms remain open;local only,no VoiceOver.

Selected v4 DToB1 uses bounded mpet matf/clut elements:1–32 elements,three
channels,2–33 CLUT grids/axis,exact aligned storage/zero reserved fields,
finite IEEE32 values and conservative absolute arithmetic bounds1e10.
This numeric bound is an export safety policy,not an ICC domain limit.
Physical Lab values and negative intermediate outputs survive;no element-
output clipping or normalization is inserted. Only CLUT inputs clip0–1.
Malformed/unsupported selected DToB1 never silently substitutes integer
tables;other-intent DToB0 is not a relative fallback. Curves/other elements
remain explicit errors pending separate verification.

Facts checked against [ICC10.16](https://archive.color.org/specifications/ICC.1-2022-05.pdf)
and [official CMM selection/normalization](https://raw.githubusercontent.com/mm2/Little-CMS/master/src/cmsio1.c).
No implementation/profile/artwork/dependency copied. GPL and bundled real
profiles/credits unchanged. Native runtime fixtures are synthetic forward
models;class-header derivatives are not profile-conformance certificates.
Independent authored Lab equations feed standard Lab-double/RGB16,within
one code/channel of production;same final sRGB CMM,not measured-colour proof.

Full Mac139/139 in 690.93s;EPUB shard runtimes {"workspace_verification_epub":124.86,"workspace_verification_epub_b":42.4}.
Original disjoint complete coverage and180s limits preserved.883 decoder
and ASan/UBSan results,66000 deterministic mutations;Qt/CMM internals not
instrumented,leaks off,not exhaustive fuzz/security certification.
415native results/408contexts;48direct float cases include matrix/CLUT
grids2/3/33,four class headers,float-only forward profiles,negative
intermediates and CLUT clipping.48new EPUBCheck5.4.0 runs have no messages;
768previous complete normalized payloads unchanged with recursive
archive/report/provenance checks. Not816fresh validator executions.
408complete SLA-reopen payload pairs match;only OPF modification time
normalized. Portable27/27 on Mac,not Windows/Linux runtime certification.

Three Thorium3.5.1 native float-profile full/crop/group proofs preserve
patterns,captions,order and ordinary/group/next-page selectable text.
Returned to bookshelf;no VoiceOver/TTS/preferences/clipboard/annotations
or user books used/changed. No calibrated/Books/AT/wider-reader acceptance.
Existing Qt deployment/deprecation/font/offscreen/denied-cache warnings
remain;no failed final assertion,timeout retry or permission expansion.

Evidence:doc/epub-lab-float-2026-12-01.json;logs/proofs/source snapshot:
/private/tmp/apscribe-epub-lab-float-2026-12-01-C4PW9k.
Tick RFL-50 only:implementation49/50,phase19/44,Books7/10. All six
P7-R01–R06/RFL-23 remain partial;declaredComplete=false. Keep broader
float curves/elements,numeric domains,real/PCSXYZ/PSD/readers/platforms open.
Local only:no commit/push/GitHub/CI/release/version/dependency/system-font
change or installed-main-app replacement;unrelated dirty work preserved.

## 2026-11-30 — E71: embeddable Lab ICC source conversion (P7-R04)

Flattened8bit PSD Lab raw/RLE now retains matching bounded ICCv2/v4 source
profiles and uses their real forward transform instead of replacing it with
standard Lab4. Check Lab data,Lab/XYZ PCS,embeddable input/display/output/
colour-space class,finite positive media white,and selected3→3 pipeline.
AToB1 takes precedence;AToB0 fallback is permitted by ICC when AToB1 absent.
A broken selected AToB1 cannot be concealed by valid AToB0. Abstract/DeviceLink/
named/unknown classes,float DToB,mismatched/conflicting/truncated/oversized
profiles remain explicit located errors,not ignored. Relative intent,noBPC,
isolated CMM/noOptimization;source/profile/cache/text/attributes/geometry/dirty/
no-overwrite invariants and untagged path preserved. Refined preflight wording.

Facts checked against [ICC8.7/8.8/8.10.2](https://archive.color.org/specifications/ICC.1-2022-05.pdf)
and [official CMM intent-query behaviour](https://raw.githubusercontent.com/mm2/Little-CMS/master/src/cmsio1.c).
No copied implementation/profile/artwork;existing dependency retained,GPL and
bundled real profiles/credits unchanged. Runtime diagnostic profiles are
bidirectional colour-space models,not embedded abstract profiles or measured
device/conformance certificates. Common name,distinct identity/brightness/hue/
chroma transforms,v2 lut16/v4 mAB with identity shapers. Header-only device-
class derivatives exercise forward plumbing,not full device conformance.

**858 decoder** (535ms),**858 ASan/UBSan** (1977ms),
**60000 deterministic mutations**,selected tagged raw/RLE prefixes,15storage/
conflict/floating faults and exact1MiB/above-cap guards pass. Structural portable
Lab scaffold is not a valid CMM transform. Qt/CMM internals uninstrumented,
leaks off;not exhaustive fuzzing/security certification.

**391 native results/384 contexts** include24new nonidentityv4 taggedLab
raw/RLE,linked/embedded,standalone/inline/group,full/crop before/after SLA reopen.
80direct profile/version/relative-fallback/raw-RLE/class assertions and18bad
profile assertions reside inside existing guard. Original physical Lab-double
toRGB16 reference agrees with Lab8→RGB8 within1code/channel. Same CMM,not
independent measured colour science. Identity models match untagged;changed
models change output despite same path/name/stale preview. Main/direct models
use Lab PCS;broader real/PCSXYZ corpus remains pending.

All **48new EPUBs** pass current EPUBCheck5.4.0 without messages;**720prior
validated normalized complete payloads** unchanged,with recursive archive/
report/provenance checks. **Not768fresh validator executions.** All768archives
check unique names,physical-first stored mimetype,XML,current UTC time;
**384complete reopenpairs** match normalizing only OPF modification timestamp.
Three actual Thorium tagged nonidentity full/crop/group proofs preserve colour
patterns/captions/order and exact ordinary/group/next-page text selection.
No calibrated colour/Books/AT/olderOS/native Windows/Linux certification.

**139/139 Mac CTest** (662.44s),**27/27 portable** targets on Mac pass.
One new CTest target splits prior combined EPUB coverage into discovery-based
disjoint epub-a/epub-b halves,retaining all functions/data/lifecycle,prefs/
serial fixtures and180s limits. Portable sets and actual QtTest metadata
compared with executed CTest case sets prove complete disjoint coverage.
Shard runtimes: {"workspace_verification_epub":117.39,"workspace_verification_epub_b":42.32}.
Original unpartitioned epub mode remains available. No omitted tests,timeout/
assertion weakening or hidden final retry.

Development corrections: mixed-auto fixture declaration;CLUT-onlyv4 fixture
could not serialize until identity shapers added;intent-query API rejected
valid fallback until selected-pipeline/actual-transform checks replaced it.
All corrected before final full verification. Existing deployment/font/
offscreen/denied-cache warnings remain. Returned Thorium to bookshelf;no
VoiceOver/TTS/preferences/clipboard/annotations/user books used or changed.

Evidence: epub-lab-icc-2026-11-30.json;logs/proofs/eleven-file source snapshot:
/private/tmp/apscribe-epub-lab-icc-2026-11-30-f3vORc. Tick **RFL-49 only**: implementation **48/49**,
phase **19/44**,Books **7/10**. All six P7-R01–R06/RFL-23 remain partial;
declaredComplete=false. Broader Lab/PSD/profiles/measured/codec/readers/platforms
remain open. Local only:no commit/push/GitHub/CI/release/version/dependency/
system-font change or installed-main-app replacement;unrelated dirty work kept.

## 2026-11-30 — E70: bounded untagged Lab-mode PSD (P7-R04)

Added bounded source-byte conversion for flattened PSD v1 mode9, three-channel
8bit untagged Lab, raw/PackBits RLE. Retain original L/a/b bytes separately,
never label them RGB. Standard D50 Lab8 → sRGB RGB8 uses the existing isolated
LittleCMS context,relative intent,noBPC/noOptimization and RAII cleanup.
Out-of-sRGB colours are gamut-clipped by that transform,not a document soft
proof or print simulation. Add located psd-lab-conversion notices at page,
inline and grouped anchors; retain caption/alt/crop/effect/semantic handling.
Any embedded Lab ICC remains explicitly blocked,including a valid matching
CMM-generated Lab profile,not silently discarded. Existing source/profile/
resource/pixel/row/layer bounds unchanged; no dependency/schema/version change.

Primary facts: [Adobe PSD specification](https://www.adobe.com/devnet-apps/photoshop/fileformatashtml/),
[Adobe colour modes](https://helpx.adobe.com/photoshop/desktop/adjust-color/choose-colors/color-modes-in-photoshop.html),
[LittleCMS packing](https://raw.githubusercontent.com/mm2/Little-CMS/master/src/cmspack.c).
Existing native importer uses standard Lab too. No external implementation/
profile/artwork copied; installed CMM retained,GPL/profile/credit files intact.

**833 decoder** (454ms) and **833 ASan/UBSan** (1679ms)
results pass.12new width/raw-RLE rows plus one policy method retain exact Lab
samples,dimensions and source bytes; selected raw/RLE prefix truncations,
channels/depths/profiles/layers/trailing data are guarded. **56000 deterministic
mutations** include4000newLab cases. Qt/CMM internals uninstrumented,leaks off;
not exhaustive fuzzing/security certification.

**367 native results/360 contexts** include24new raw/RLE,linked/embedded,
standalone/inline/group,full/crop contexts before/after SLA reopen. Six direct
same-file source-replacement/chroma-extreme assertions compare original physical
Lab doubles toRGB16 within1code/channel. Same CMM,not independent colour science.
Neutral samples also match independent L*→Y→sRGB math within1code/channel.
Raw/RLE match; source replacement updates output without refreshing preview.
Valid taggedLab and six malformedLab cases give located preflight errors;
source/cache/text/geometry/attributes/dirty/no-overwrite invariants pass.

All **48new EPUBs** pass current EPUBCheck5.4.0 without messages; **672prior
validated normalized complete payloads** unchanged,with recursive archive/
report/provenance checks. **Not720fresh validator executions.** All720current
archives check unique names,physical-first stored mimetype,XML,current UTC time.
**360complete reopenpairs** match normalizing only OPF modification timestamp.
**138/138 Mac CTest** (689.6s) passes with original limits/assertions after
Java validation; **27/27 portable** targets pass on Mac. Three actual Thorium
Lab full/crop/group proofs render colour patterns/captions/order and preserve
exact ordinary/group/continuation text selection. Synthetic19x11/full and10x7/
crop structure,not calibrated/measured colour or full reader/platform proof.

Returned Thorium to bookshelf; no VoiceOver/TTS/preferences/clipboard/annotations/
user books used or changed. Existing deployment/font/offscreen/denied-cache
warnings remain; no Books/AT/older-macOS/native Windows/Linux certification.
Combined workspace_verification_epub passed first run in174.56s under the
original180s limit. Small headroom warrants reviewed scheduling/sharding for
future coverage growth; no timeout/assertion weakening or hidden retry.
Evidence: epub-lab-mode-2026-11-30.json; logs/proofs/source snapshot:
/private/tmp/apscribe-epub-lab-mode-2026-11-30-yAR1lm. Tick **RFL-48 only**: implementation **47/48**,
phase **19/44**, Books **7/10**. All six P7-R01–R06/RFL-23 remain partial;
declaredComplete=false. TaggedLab/otherPSD/measured-colour/codec/readers/platforms
remain open. Unrelated dirty work preserved. Local only:no commit/push/GitHub/
CI/release/version/dependency/system-font changes or main-app replacement.

## 2026-11-30 — E69: standard parametric Gray curves (P7-R04)

Established fidelity evidence for existing LittleCMS standard Gray kTRC functions
0–4, and added a pre-CMM storage/domain guard. This is verification/hardening,
not a newly implemented CMM. Exact function/count/reserved/signed16.16 checks,
positive gamma/a and defined power branches use bounded64bit arithmetic.
Ordinary curv/LUT paths remain unchanged. Parametric results retain ICC-mandated
clipping to0..1; this is distinct from legacy Lab final-lightness rejection.
No guessed parameters, global CMS/cache/editor importer/dependency/version change.

Encoding and curve facts checked against [ICC.1:2022 section10.18/Table67–68](https://archive.color.org/specifications/ICC.1-2022-05.pdf). Authored dyadic
diagnostic profiles are not measured/inverse device or ICC-conformance proof.
No third-party code/artwork/profile copied; GPL and real profiles/credits unchanged.

Verified **820 decoder** (402ms) and **820 ASan/UBSan** (1487ms)
results, every prefix of selected source/profile fixtures and **52000 deterministic mutations**.
120new width/raw-RLE/type/variant rows and one guard method; malformed types,
counts,reserved fields,gamma/a,domain equality/one-LSB failures are covered.
Qt/CMM internals uninstrumented, leaks off; not exhaustive fuzzing/security proof.

**343 native results/336 contexts** include24new v4 function4 variant0
raw/RLE,linked/embedded,standalone/inline/group,full/crop before/after SLA reopen.
80direct type/variant/raw-RLE/class combinations inside the existing Gray guard
method agree with independent original-sample analytic formulas and standard
sRGB transfer within1code/channel.11bad profiles reject with located preflight.
Prior699decoder/312native-context behaviours retained; no source/cache/text/
geometry/attributes/dirty-state mutation or existing-output overwrite.

All **48new EPUBs** pass current EPUBCheck5.4.0 without messages; **624prior
validated normalized complete payloads** remain unchanged with recursive archive/
report/provenance checks. **Not672fresh validator executions.** All672current
archives check unique names,stored physical-first mimetype,XML,current UTC time;
**336complete reopenpairs** match normalizing OPF modification timestamp only.
**138/138 Mac CTest** (643.04s) passes with original limits/assertions after
Java validation; **27/27 portable** targets pass on Mac. Three actual Thorium
function4 full/crop/group proofs render image/caption/reading order and retain
exact ordinary/group/continuation text selection. Other functions/variants/classes
are native-only,not a complete reader or measured-colour corpus.

Returned Thorium to bookshelf; no VoiceOver/TTS/preferences/clipboard/annotations/
user books used or changed. No Books/AT/older-macOS/native Windows/Linux proof.
Existing deployment/font/offscreen/denied-cache warnings remain.

Evidence: epub-gray-parametric-2026-11-30.json; logs/proofs/source snapshot:
/private/tmp/apscribe-epub-gray-parametric-2026-11-30-Usd29x. Tick **RFL-47 only**: implementation **46/47**,
phase **19/44**, Books **7/10**. All six P7-R01–R06/RFL-23 remain partial;
declaredComplete=false. Broader measured/profile/PSD/codec/readers/platforms open.
Unrelated dirty work preserved. Local only:no commit/push/GitHub/CI/release/
version/dependency/system-font changes or main-installed-app replacement.

## 2026-11-30 — E68: bounded non-identity Lab output curves (P7-R04)

Removed the identity-output-only restriction from explicit Gray colour-space
A2B1/mft2 Lab PCS conversion. Raw CLUT entries index output tables, not final
Lab values. Exact64bit checks now bound final legacy L*0–100 over the entire
conservative CLUT L min/max interval, including interior knots, interpolated
endpoints and constant intervals. Internal indices can span0..65535 when an
output curve maps them into0..65280. Retain authored squared/reversed/
non-monotone lightness and chroma curves without clipping/sorting/normalizing.
A narrower input curve may not reach an unsafe CLUT region; inferring that
exception remains unsupported. Other class/intent/D2B/format/profile/source/
resource/pixel/RLE bounds and native isolated LittleCMS code remain unchanged.

Facts checked against [ICC.1:2022](https://www.color.org/specifications/ICC.1-2022-05.pdf)
and [official default1D interpolation](https://raw.githubusercontent.com/mm2/Little-CMS/master/src/cmsintrp.c).
No external implementation/profile/artwork copied. Authored forward-only QA
profiles are not measured device/inverse profiles or ICC-conformance proof.

Verified **699 decoder** (360 ms) and **699 ASan/UBSan** (1278 ms) results,
all source/profile truncations and **44000 deterministic mutations**. New288
width/raw-RLE/mode/entries/v2-v4 rows plus one range method cover2/17/4096
entries, interior peaks, reached/unreached knots, endpoint interpolation and
constant ranges. Two early fixture expectations were corrected: a supposed
interpolated overshoot was safe, while a tiny endpoint perturbation was truly
overrange. Final tests pass; not concealed final-suite retries. Qt/CMM
internals uninstrumented, leaks off; not exhaustive fuzzing/security certification.

**319 native results/312 contexts** include24new v2 17-entry squared-lightness
raw/RLE, linked/embedded, standalone/inline/group and full/crop cases before/
after SLA reopen.48additional direct CMM cases cover squared/reversed/
triangular/tinted profiles,2/17/4096entries,v2/v4,raw/RLE; retained24XYZ/Lab
cases also pass. Neutral expected pixels use independent original-sample/
quantized curve and Lab→Y→sRGB math. Tint uses separately built physical Lab
double→RGB16 reference: same LittleCMS2.19, not independent colour science.
All agree within1code/channel. Unsafe curves are item-located errors; source/
cache/text/geometry/attributes/dirty state and no-overwrite guarantees remain.

All **48new EPUBs** pass current EPUBCheck5.4.0 without messages. All **576prior
validated normalized complete payloads** remain unchanged; recursive baseline
archive/report/provenance checks pass. **Not624fresh validator executions.**
All624current archives check unique names, stored physical-first mimetype,
XML and valid UTC timestamp. **312 complete reopenpairs** match after normalizing
only OPF modification time. **138/138 Mac CTest** (632.72 s) passes after
current Java validation; **27/27 portable** targets pass on Mac. Three actual
Thorium squared-lightness full/crop/group proofs retain images/captions/flow
and exact ordinary/group/next-page text selection. Returned to bookshelf; no
VoiceOver/TTS/preferences/clipboard/annotations/user books used or changed.
Reversed/non-monotone/tinted/v4 cases are native checks, not a new complete
reader corpus. No Books/AT/older-macOS/native Windows/Linux/measured press/
monitor certification. Existing deployment/font/offscreen/denied-cache warnings
remain; GPL and real profile/credit files unchanged.

Evidence: `epub-lab-output-curves-2026-11-30.json`; proofs/logs/source snapshot:
`/private/tmp/apscribe-epub-lab-curves-2026-11-30-SgCfSV`. Tick **RFL-46 only**: implementation **45/46**,
phase **19/44**, Books **7/10**. All six P7-R01–R06/RFL-23 remain partial;
declaredComplete=false. Broader profiles/LUT/PSD/codec/measured corpus/readers/
platforms remain open. Unrelated dirty work preserved. Local only: no commit/
push/GitHub/CI/release/version/dependency/system-font change or installed-main-
app replacement.

## 2026-11-30 — E67: bounded Gray lut16 Lab PCS (P7-R04)

Explicit Gray colour-space A2B1/mft2 forward profiles can now use **Lab PCS**
as well as XYZ. This is **not three-channel Lab-mode PSD support**. Keep the
new Lab path bounded to two-entry identity output tables and CLUT L*0–100;
reject larger values/non-identity outputs instead of silent clipping. Preserve
existing class/relative-intent/D2B/directory/table/source/resource/pixel/RLE
limits and native isolated LittleCMS conversion. No CMM formula, fallback,
new dependency, attribute, importer, version or global settings change.

Checked [ICC.1:2022](https://www.color.org/specifications/ICC.1-2022-05.pdf)
legacy lut16 Lab encoding: L*=100 is0xff00, neutral a*/b* is0x8000 in both
v2/v4 mft2. Authored forward-only fixtures are synthetic diagnostics, not
measured/invertible device profiles or ICC-conformance certification. Their
deliberately different perceptual table detects alternate-intent substitution.

Verified **410 decoder results** (265 ms), **410 ASan/UBSan** (994 ms), every
source/profile truncation and **36000 deterministic mutations**. Lab-policy
checks include exact0/100, overrange values, each identity-table endpoint,
input-table2/4096 and CLUT-grid2/255 bounds. Qt/CMM internals uninstrumented,
leaks off; not exhaustive fuzzing/security certification. **295 native results/
288 contexts** include24new v2linear Lab raw/RLE, linked/embedded, standalone/
inline/group and full/crop cases before/after SLA reopen.24direct XYZ/Lab x
v2/v4 x3gamma xraw/RLE combinations and18retained XYZ/10new Lab invalid cases
are assertions within existing methods, not additional QtTest rows. Independent
original-sample/quantized-table Lab L*→D50 luminance→sRGB references agree
within1code/channel. Source/cache/text/geometry/attributes/dirty-state preserved.

All **48new EPUBs** pass current EPUBCheck5.4.0 without messages. All **528 prior
validated normalized complete payloads** remain unchanged, with recursively
verified baseline archive hashes/reports/provenance; **not576fresh validator
executions**. All576current archives check unique names, stored physical-first
mimetype, XML and valid UTC modification timestamp. **288 complete reopenpairs**
match, normalizing only OPF modification time. **138/138 Mac CTest** (642.6 s)
passes after current Java validation; **27/27 portable** targets pass on Mac.
Three actual Thorium full/crop/group v2linear proofs retain image/caption/flow
and exact ordinary/group/next-page text selection. Returned to bookshelf; no
VoiceOver/TTS/preferences/clipboard/annotations/user books used or changed.
No Books/AT/v4reader/older macOS/native Windows/Linux/production press or
monitor certification. Existing deployment/font/offscreen/denied-cache warnings
remain. Real profile/credit files and GPL notices unchanged.

Evidence: `epub-gray-lab-2026-11-30.json`; proofs/logs/source snapshot at
`/private/tmp/apscribe-epub-gray-lab-2026-11-30-WfvJeU`. Tick **RFL-45 only**: implementation **44/45**,
phase **19/44**, Books **7/10**. All six P7-R01–R06/RFL-23 remain partial;
declaredComplete=false. Non-identity Lab output curves, nonneutral/measured
corpus, broader profiles/LUT/PSD/codec/readers/platforms remain open. Unrelated
dirty work preserved. Local only: no commit/push/GitHub/CI/release/version/
dependency/system-font change or installed-main-app replacement.

## 2026-11-30 — E66: bounded Gray colour-space lut16 (P7-R04)

Added a narrow forward-transform path for embedded Gray colour-space profiles
without usable kTRC: explicit **A2B1/mft2, one Gray input to XYZ**, identity
matrix, zero reserved fields,2–255CLUT points and2–4096input/output entries,
exact table length and bounded ICC directory. Reject D2B overrides or missing
relative intent rather than choosing A2B0/another curve. Require native CMM to
read the explicit pipeline/channels and valid white point before conversion.
Existing usable tone-curve path, relative/noBPC/isolated context and all
source/profile/resource/pixel bounds remain unchanged. No dependency, native
import rewrite, new attribute, global CMS cache/settings or text rasterization.

Facts checked against [ICC.1:2022](https://www.color.org/specifications/ICC.1-2022-05.pdf),
AToB1/lut16/XYZ encodings; no external implementation/profile/artwork copied.
Fixtures are **authored forward-only v2/v4 conversion diagnostics**, not measured
device characterizations, complete inverse profiles or ICC-conformance proof.
Their perceptual table is deliberately different from the relative table, so
accidental intent fallback fails the independent analytic luminance/sRGB oracle.

Verified **337 decoder** (216 ms) and **337 ASan/UBSan** (807 ms) results,
**28000 deterministic mutations**, all source/profile truncations,23storage/
policy guard assertions. Qt/CMM internals uninstrumented, leaks off; not
exhaustive fuzzing/security certification. **271 native results/264 contexts**
include24new v2linear LUT raw/RLE, linked/embedded, standalone/inline/group and
full/crop cases before/after SLA reopen. Additional12v2/v4/gamma/raw-RLE direct
CMM combinations and18invalid LUT assertions reside in the existing Gray guard
method. Analytic original-sample/quantized-table references agree within1code/
channel; same-name changed profiles change output without refreshing preview.
Source/cache/text/geometry/attributes/dirty state and no-overwrite remain safe.

All **48 new EPUBs** pass current EPUBCheck5.4.0 without messages. All **480 prior
validated normalized complete payloads** remain unchanged, with baseline archive
hashes/empty reports verified; this is **not528fresh EPUBCheck executions**.
All528current archives check unique names, stored physical-first mimetype, XML
and modification timestamp format/calendar. **264 complete reopenpairs** match
normalizing only OPF modification time. Full **138/138 Mac CTest** (640.09 s)
passes after Java validation; **27/27 portable** tests pass on Mac. Three actual
Thorium v2linear full/cropped/grouped proofs retain image/caption/flow and exact
ordinary/group/next-page text selection. Returned to bookshelf; no VoiceOver/
TTS/preferences/clipboard/annotations/user books. No new Books/AT/v4reader/
older-macOS/native Windows/Linux/production press or monitor certification.

Existing deployment/deprecation/font/offscreen/denied character-palette cache
warnings persist. First focused launch stopped for a missing new temporary
prefs directory; it was created, final rebuild/retest passed. No source/test
assertion failure concealed. Real profile/credit files and GPL notices unchanged.

Evidence: `epub-gray-lut-2026-11-30.json`; logs/proofs/source snapshot at
`/private/tmp/apscribe-epub-gray-lut-2026-11-30-IKwAXL`. Tick **RFL-44 only**: implementation **43/44**,
phase **19/44**, Books **7/10**. All six P7-R01–R06/RFL-23 remain partial;
declaredComplete=false. Other LUT/PCS/classes/intent/floating/profile/PSD/codec/
reader/platform cases remain open. Unrelated dirty work preserved. Local only:
no commit/push/GitHub/CI/release/version/dependency/system-font change or
installed-main-app replacement.

### 2026-12-02 — R01 finite acceptance verified (E83)

The six R01 acceptance cases in `EPUB_REFLOWABLE_ACCEPTANCE.json` are now
verified. The generated checklist reports **20/44 phase gates**, **1/6
reflowable gates**; R02–R06 remain pending and declaredComplete=false.
Heading-hosted blocks, native table note calls, semantic note-body objects and
bounded whole-group compositing retain text/table semantics through SLA reopen.
The final Mac regression passed **141/141** CTest targets and local portable
checks passed **27/27**. A pattern preview refresh/reopen discrepancy exposed
by the full run was repaired without weakening pixel assertions: the original
PSD-before-pattern order passes **637** results, and **384** canonical-pattern
packages pass EPUBCheck with **192** complete normalized reopen pairs.

Evidence and exact reader/source-safety results are in
`epub-r01-closure-2026-12-02.json` and its linked case records. This does not
close RFL-23's reader-selection ambiguity, broader unsupported group effects,
source-resolution pattern quality, Books/AT or native Windows/Linux deployment.
Those remain in R02/R05/R06 and the cross-cutting qualification gates. No
VoiceOver, TTS, preferences, clipboard, annotations, user documents, commits or
remote services were changed. The local-file browser policy prevented a fresh
in-app reload of the HTML; its generated contents and consistency tests pass.

### 2026-12-02 — R02 finite contract verified (E84)

All four R02 acceptance cases are verified. Distinct linked-frame paint ranges
retain semantic text, and explicit non-text conversion covers the bounded mesh,
pattern, gradient, hatch, mask, shadow and blend matrix without flattening groups.
Final review reproduced and repaired compound-border shadow cropping and a
malformed shadow-pen guard. Final all-target build/install and254focused native
results pass;540unique packages validate without EPUBCheck messages and264whole
normalized native reopen pairs match. Independent144final composite pixel pairs
stay within one premultiplied code. Thorium renders the corrected shadow and
selects its independent group paragraph completely. The141-test full Mac suite
passed before the final localized guard/bounds/help edits;the254focused final
checks cover those edits.27portable,407neutral sanitized and341writer pass.

R02 is ticked,not Phase7. Original-source pattern quality belongs to R05;
reader/AT/Books/deployment limitations remain explicit. Failed regression and
fixture-generation logs are retained. No VoiceOver,preferences,clipboard,user
documents,commits or remote publication. Continuing directly to R03.

### 2026-12-02 — R03 finite table contract verified (E85)

All four R03 acceptance cases are verified. Added explicit row-header-column
authoring in the Attributes inspector, with undoable native metadata, merged
ownership, RTL order and deduplicated header associations. No print layout is
changed and no table/text is rasterized. Header/data-crossing merges and invalid
metadata fail with an action rather than being guessed or silently rewritten.

Final all-target build/install,211native,342writer,407neutral,27portable and six
targeted table CTests pass. The strengthened whole-side regression compares
complete normalized EPUB resources across native save/reopen.189final packages
are verified:48new clean EPUBCheck results and141regenerated packages identical
to pinned clean baseline payloads.76complete native reopen comparisons pass.

Current long tables retain their endings,borders and following prose in Thorium
and Books at1024x768 and3440x1395,using unchanged reading defaults. Window sizes
were restored. The actual native row-header proof exposes correct row-header
roles and exact selectable Telugu/Arabic cell strings plus group prose. Prior
Books short-view and actual AT failures remain separate and unticked;this is not
a whole-phase or cross-platform release declaration. No VoiceOver or publication.
Continuing directly to R04 image formats and original-source conversion.

## R04 finite acceptance verified — 2026-12-02

R04 is now ticked under [the declared image-source contract](EPUB_IMAGE_FORMAT_CONTRACT.json).
Higher-depth raw/PackBits PSD works in both the native importer and export-local
decoder. Original static SVG artwork is freshly sampled, with logical display
width kept separate; the first reader proof exposed intrinsic-thumbnail blur,
which was fixed and rechecked with fresh publication identifiers.

Final verification: 1003 native results, 39 sharp-SVG results, 343 writer,
407 neutral, 27 portable CTests and 1997 ASan/UBSan PSD results pass. 954 current
packages validate cleanly, with 468 complete normalized save/reopen pairs and
independent source/PNG checks. Actual Thorium full/crop/group samples preserve
sharp artwork and selectable prose. Exact scope, failed controls and limitations
are retained in [E86](epub-r04-closure-2026-12-02.json). Checklist generation and
all 11 checklist tests pass: 23/44 phase tasks, 4/6 finite reflowable gates.
No VoiceOver, GitHub, dependency/version or main installed-app changes.
Continuing directly to R05 source-resolution masks and effects, then R06.

## R05 finite acceptance verified — 2026-12-02

R05 is ticked under [the image-rendering contract](EPUB_IMAGE_RENDERING_CONTRACT.json).
Pattern masks and artwork fills now rebuild original image/vector/group members
at output sampling density, including nested scale and bounded source effects.
They no longer enlarge a cached preview. A deliberate five-pixel preview cannot
erase the tested 1001-pixel source stripes. Raster-only resources need adequate
authoritative pixels; unsupported or cyclic content gets actionable preflight.

The mixed-member regression exposed a real mask-state leak: ScPainter's Cairo
save/restore did not reset its paint fields. The alpha-zero/alpha-255 red test
now passes with per-member paint-state isolation. Working RGB swatches also
convert through the selected valid RGB profile before sRGB output tagging.

Final post-sampling verification: 645 native results, 343 writer, 407 neutral,
27 portable CTests; 792 zero-message EPUBCheck packages, 396 complete normalized
reopen pairs and independent RGBA/ICC/source-detail checks. Actual Thorium full
source-group and transformed translucent crop samples preserve before/after flow
and exact selectable English/Telugu/Arabic group text. Source/profile/cache and
no-overwrite checks remain strict. No VoiceOver or reader preferences changed.
Failed controls and exact boundaries remain in [E87](epub-r05-closure-2026-12-02.json).
All 11 checklist tests pass: 24/44 phase tasks, 5/6 finite reflowable gates.
Proceeding directly to R06; no GitHub or main installed-app changes.

## R06 verified; finite R01–R06 implementation checklist closed

All six finite reflowable gates are now verified under the
[acceptance matrix](EPUB_REFLOWABLE_ACCEPTANCE.json). R06's exact supported
effects, local-list semantics, Unicode-unit bounds and tab authoring workflow
are stated in the [typography contract](EPUB_TYPOGRAPHY_CONTRACT.json).

Reader testing exposed actual Telugu initial splitting, an oversized in-flow
font strut that raised the body baseline, and a CSS-off language boundary inside
the conjunct. Complete export-local initial units, outer floats and authored
paragraph-language fallback fix these without changing source text or overriding
an explicitly empty character-language choice. Unhinted local font metrics also
remove save/reopen rounding drift. Native local marker caches now refresh inside
anchored/grouped stories and table cells; separate marker typography, current
hierarchical labels and semantic body/image/table/group content are retained.
Tabs remain real tabs with located warnings, not fictitious print tab alignment.

Final current-build Mac regression: **147/147**, no failures/skips, 1057.13s.
Focused native: 183/183; writer: 345/345; neutral ASan/UBSan: 408/408 (leaks
disabled); local portable CTest: 27/27. The fresh 666-package matrix passes
EPUBCheck with zero messages, independent XML/resource/Unicode/CSS/image checks,
250 complete all-resource normalized SLA reopen pairs and 82 PNG decodes.
Seven complete discovery-based EPUB partitions retain every QtTest data and
lifecycle slot and the existing 180-second timeout. Scoped whitespace review
passes; unrelated existing whole-worktree CRLF findings were left untouched.

Actual Thorium proofs retain complete selectable Telugu/Arabic initials,
inline/grouped image flow and exact tab text. Two fully observed keyboard
backlink cycles restore the original note call's focus. Books renders all four
pages of the new long nested-list proof, but its one-page native initial proof
still reproduces the separately recorded blank view. Both readers were returned
to their libraries without preference changes. No VoiceOver or TTS was used.
AX may normalize selection whitespace around floats/images; exact clipboard
behavior and speech are not certified by these visual/selection checks.

[E88](epub-r06-closure-2026-12-03.json) records fixes, failed controls, final
counts, source hashes, modified files and suggested commits; no commits were
created. The [clickable checklist](PHASE_7_EPUB_CHECKLIST.html) now shows **6/6
reflowable gates**, 59/59 implementation slices and 25/44 phase checkpoints.
All 11 checklist tests pass. **Phase 7 itself is not complete**: fixed-layout,
Books short-view reliability, remaining actual accessibility/reader tests,
native-platform qualification and final closure remain open. Changes stay local;
no GitHub, release, version/dependency, main installed-app or real-document edits.

## Fixed-layout EPUB foundation — 2026-12-03 (E89)

The separate pre-paginated track now has a typed page model and safe writer:
one XHTML resource per physical page, explicit CSS-pixel viewport/body size,
rendition/progression/spread/orientation metadata, live Unicode SVG text,
separate logical order and paint stacking, original licensed font snapshots,
typed images/rectangles, cross-page links and TOC/page-list navigation. Blank
and mixed-size pages are retained; text is not replaced by page screenshots.
Validation bounds metadata, Unicode, affine geometry, counts, resources and
references before writing. Existing files, directories and symlinks are never
replaced. A single-page export omits conflicting facing-page slot hints.

File > Export > Export Limited EPUB > General > **Switch to Fixed-Layout EPUB**
opens the separate **Initial Native Support** dialog. It has page/font settings,
explicit substitution consent, source-located preflight and destination guards.
The first native adapter supports current laid-out ordinary text and solid
rectangular frame paint. Stale/overset content and unmapped native images,
anchors, groups, tables, masters and effects block export instead of disappearing.
Settings persistence, full native typography/object fidelity and authoring/review
of fixed-page logical order are not finished.

The 414-test writer suite and 28 focused native/workflow checks pass. Independent
checks cover 46 fresh packages, eight complete normalized native SLA reopen
pairs, 30 PNG decodes and 18 original font copies. All 46 packages pass official
EPUBCheck 5.4.0 with zero messages. Portable CTest passes 27/27; neutral ASan/UBSan
passes 408/408 with leaks disabled, not a native/fixed-writer sanitizer claim.
Two full Mac runs pass 150/150 in 1020.62s and 1045.22s. After the final isolated
native stroke-join correction, the all-target rebuild/install, 414 writer tests,
28 native/workflow results and eight selected CTests pass. Fresh final native
packages preserve bevel/round joins through SLA reopening and pass official and
independent validation. Neither full run is described as being after that final
small correction; broader final fixed-layout qualification remains open.

Actual Thorium and Books show the corrected rotated native text/frame borders.
The final v3 round-join native proof retains exact full-line selection in Thorium;
the current v4 single-page font proof renders and returns between pages in Books.
Both readers render the licensed
Unicode proofs. English/Telugu selection, script search, page/return navigation
and deliberate blank-page observations are separately scoped in E89. Precise
script word hit-testing, keyboard-only origin focus, specialist shaping and
actual speech are not certified. A temporary synthetic Thorium bookmark was
immediately removed; the Add/off state was confirmed. Both readers returned to
their libraries; no reading/system preferences, VoiceOver or TTS were changed.

Books clips the landscape page in the mixed-size facing control. Its
[consistent-dimensions requirement](https://help.apple.com/itc/booksassetguide/en.lproj/itc250e186b9.html)
is now called out in native preflight; choosing
Single pages keeps the authored dimensions. A separate uniform-size facing
control renders all text in both readers, but their page pairings differ, so the
broader facing/reader gate stays open. No silent resize, dummy text or validation
waiver was used. The prior reflowable Books short-view finding is unchanged.

[E89](epub-fixed-layout-foundation-2026-12-03.json) records exact scope, failures,
tests and suggested commits. The clickable checklist has a separate five-gate,
13-case fixed-layout matrix: P7-X01 and the explicit-mode/preflight subcase are
verified; P7-X02–X05 remain partial. Phase progress is 26/44, not completion.
CTest entries `epub_fixed_layout`, `epub_fixed_native` and `epub_fixed_workflow`
retain reproducible source fixtures. Original GPL notices are preserved. All
work remains local: no commit, push, CI, release, version/dependency change,
main installed-app replacement or real-document edit.

## Native fixed-layout images and cropping — 2026-12-03 (E90)

Ordinary normal-page image frames now export at their native page position with
automatic frame-local cropping. No reflowable crop toggle or source edit is
needed. Source-aware decoding retains offsets, scale, flips, internal image
rotation and bounded clipping; frame rotation remains a separate page transform,
not a second baked rotation. Native rectangular fill, image and border paint in
that order. PNG alpha, existing guarded sRGB/ICC conversion, image effects and
static SVG sampling are reused; text remains live. Missing/invalid sources and
unsupported effects remain located preflight errors. Descriptions are optional
warnings with the existing linked-basename fallback and authored language/role.

Reader inspection caught a low-DPI curved-boundary weakness: baking coverage at
the source's tiny dimensions produced a soft outline when enlarged. Native fixed
crops now sample curved/image-clipped alpha at least on the CSS-pixel grid,
without inventing source detail. Ordinary rectangular integer crops keep their
exact source samples. Static vectors also honor the physical sampling minimum.
Native frame-local clipping matches the image drawing entry point's even-odd
policy; the existing reflowable policy is unchanged.

Final current-build results: **396 native/image results and 414 writer tests**,
zero failures/skips; **9/9 focused CTests**, **27/27 local portable checks**.
The complete **151/151 Mac regression** passes in 1052.40s before the final
reader-driven coverage/SVG correction. That correction has its own all-target
rebuild/install, final native/shared-image/writer retests and actual reader
checks; the full run is not described as following the final correction.

All **92 current EPUBs** pass official EPUBCheck 5.4.0 with zero messages.
Independent checks decode 92 PNGs and verify page/asset geometry, matrix/paint
order, metadata, 2016 pixel probes and **44 complete normalized SLA reopen
pairs**. Four manually assigned runtime PNG imageClip proofs are tested once,
not recreated after loading or falsely counted as persistent source paths.
The failed initial oracle controls remain recorded: SLA reloads a downsampled
editing preview. Export uses original source bytes without refreshing that cache;
the separate native drawing oracle temporarily uses full source samples and
restores its synthetic cache. Actual export source/cache/geometry/metadata/dirty
state and file bytes are checked before and after.

Thorium shows the corrected ellipse, camera orientation, border/alpha layering
and exact selectable heading. Books shows the final ellipse, embedded frame
rotation and fill-image-border composition after actual body loading. Both
readers returned to their libraries; no VoiceOver, TTS, preferences, clipboard,
bookmarks or annotations were changed. These are scoped visual/structural checks,
not specialist colour, speech, arbitrary-zoom or all-reader qualification.

[E90](epub-fixed-native-images-2026-12-03.json) records source hashes, failures,
commands and suggested commits. `epub_fixed_images` retains the reproducible
matrix. **X02-04 is ticked**, decomposing the existing native-content requirement:
5/14 fixed acceptance cases, 1/5 fixed gates; overall 26/44 with Phase 7 still
incomplete. Grouped/anchored/master images, tables, native nonrectangular frame
paint, opacity/blending/masks/shadows, real named source clipping-path persistence
and broader native typography/reader/platform qualification remain open and
unsupported cases do not export silently. GPL notices and unrelated dirty work
are preserved. All work stays local; no commits, GitHub, CI, releases, version or
dependency changes, main app replacement or real-document edits.

### 2026-12-03 — native fixed-layout anchored/grouped images (E91)

The read-only fixed-page adapter now recursively maps inline, above-line and
custom-positioned images; page/anchored/nested groups of images, live text and
solid rectangles; and images anchored inside grouped text. Actual ObjectBox
placement and character scale/baseline offsets feed the scene transform. Group
offsets, rotation, nonuniform scale and flips follow native painting order.
Rectangular ancestor clips use the actual native path bounds, not guessed frame
dimensions, and remain nested SVG clips around live content. Logical text/object
order is separate from painter stacking; no group text is rasterized.

The new matrix exposed two real mapping errors: native groups' inactive NoPen
setting was rejected by the primitive pen gate, and resized group clips need not
match the frame rectangle. Both are corrected. Missing/stale references, invalid
geometry, duplicate ownership, cyclic graphs, unsupported clips/effects and
cross-page nested content produce located findings rather than lost content.
Existing reflowable crops/settings and all source/cache/dirty state remain intact.

All **67 native**, **415 writer**, **27 portable** and **27 sanitizer-portable**
checks pass. The **104 current EPUBs** have zero official EPUBCheck findings.
Independent XML/resource/order/matrix/clip/PNG checks cover 324 live text nodes,
280 ancestor clips and 936 exact crop pixels. All resources are compared in
**52 SLA reopen pairs**:42 are timestamp-only exact;10 differ only in native SVG
numeric geometry by at most0.00038594, within the declared0.001 tolerance caused
by existing native SLA path serialization. Text and image bytes remain exact;
each side also matches its independently obtained native canvas geometry. Do not
describe all52 as byte-identical geometry or silently alter the SLA format.

Thorium displays the transformed nested proof and allows exact selection of
“Group caption stays selectable.” Books displays the same nested proof and a
custom-positioned elliptical crop after actual body loading. Books selection
automation returned offscreen/AX errors; no selection/search pass is inferred.
Readers returned to their libraries; no VoiceOver,TTS,preferences,clipboard,
bookmarks or annotations were changed.

**X02-05 is ticked**,6/15 fixed acceptance cases,1/5 fixed gates; overall26/44.
The final **152/152 Mac CTest run passes in1091.00s**, after the final
implementation,including the new anchored-image test and existing native,
workflow,Scripter,reflowable,PSD and utility regressions. The12 checklist tests
and scoped diff check also pass. Phase7 remains incomplete. Masters,
tables,nonrectangular group clips,advanced compositing/effects,full native fonts
and typography,wider reading-order/reader/platform/accessibility qualification
remain open. [E91](epub-fixed-native-anchors-2026-12-03.json) records commands,
source hashes,failed controls and suggested commits only. GPL notices and
unrelated dirty work are preserved; everything remains local with no release,
GitHub,CI,version/dependency or main installed-application changes.

### 2026-12-03 — static applied masters in fixed-layout EPUB (E92)

Static master text,linked/embedded images,groups and inline images now repeat on
their applied physical pages using the native master-origin translation. Master
objects paint before local objects within each layer,not below every local
object regardless of layer. Logical order uses page-relative positions separately
from stacking. Text remains live; source coordinates,OwnPage,savedOwnPage,stories,
caches,current page,applied-master lists,total-item count and dirty state are not
temporarily changed to draw a master. The reflowable image path still excludes
master items; only the fixed-frame extraction policy admits them.

Master reference integrity and publication-wide repeated-instance budgets are
checked before output. A1300-page/80-master-object test rejects excess instances
without changing the document. Located findings can open the proper master
editor and select their source; that navigation is tested and returns to normal
page editing. Native folios/counts,dynamic marks/running headers and non-inline
master anchors remain explicit **fixed-master-context** errors. They need per-page
text/anchor snapshots; repeating another page's cached result is not acceptable.

The final focused run passes **191 native/regression checks**,including32 positive
master contexts,nine negative cases,source navigation and instance limits.
**415 writer** and **27 portable** checks pass. **60 current packages** have zero
official EPUBCheck findings; independent checks verify180 physical pages,
28 complete timestamp-normalized SLA reopen pairs,96 decoded PNGs,4608 exact
pixel samples and384 live-text elements. Four runtime ChangedMasterItem proofs
are separate from persistence: the native SLA format does not retain that flag.
Early fixture failures,including a master-mode cleanup crash,are recorded in
[E92](epub-fixed-static-masters-2026-12-03.json),not hidden or called exporter passes.

Actual Thorium and Books body pages show the expected **A → B → A** assignment,
rotated master text/grouped images,local body text and upper-layer blue master
paint above local green. Thorium permits exact selection of the master group
caption. Normal page navigation works in both readers; no Books selection,
font-identity,accessibility or all-reader certification is inferred. Both return
to their libraries. No VoiceOver,TTS,preferences,clipboard,bookmarks or annotations
were used or changed.

**X02-06 is ticked for static masters only**. New pending **X02-07** makes the
remaining page-dependent master work explicit,without closing the original broad
native-content requirements:7/17 fixed cases,1/5 fixed gates,overall26/44. The
final **153/153 Mac CTest run passes in1097.37s**,after the final implementation.
The12 checklist checks and scoped diff review also pass. Phase7 remains
incomplete. Dynamic
masters,tables,nonrectangular group clips,advanced effects,full native font/text
fidelity and wider reader/platform qualification remain open. GPL notices and
unrelated dirty work remain intact;no commits,GitHub,CI,releases,version/dependency,
real-document or main installed-app changes.

## 2026-12-03 — E93: per-page master folios, headers and anchors

X02-07 is verified for the supported per-page master snapshot contract. Native
layout now runs in an isolated destination-owned document, not on shared source
master shadows. Padded decimal/Roman folios, native section page counts, variable
text, running headers and above-line/custom master images receive the actual
physical-page context. Grouped master field text and multiline variable expansion
are covered. Existing layer/master placement and live-text extraction remain in
use; no text is flattened and no source layout is refreshed by export.

The work caught and fixed substantive bugs: destination inline identities were
queried before registration; expanded field clusters were mistaken for duplicate
story ranges; TextShaper used story offsets instead of expanded-buffer offsets
for accessible/copied text; master anchor rectangles survived physical-page
shadow changes; and isolated image destructors could unregister borrowed source
file watches. Snapshot constructors/resource ownership and explicit teardown now
avoid source selection, undo, temporary-file, font-registration and watcher side
effects. Running-header resolution bypasses mutable source caches and refuses
stale body layout rather than relaying out the document.

Final verification: **55 native results**, including 40 persisted positive
contexts, 12 rejection cases and the header/refresh fixture; **208** page-level
mode/case/fallback comparisons; **415 writer results**, **27 portable CTests**,
**13 final focused CTests**, and **12 checklist tests** pass. The full Mac suite
passes **154/154 in 1097.76s** before the final fail-closed grouped-reference
guards (including non-printing wrap obstacles), exact failing-source navigation correction and four additional wrapping
fixtures; those receive the final all-target rebuild and focused checks afterward.
This is not reported as a second final-guard
full-suite run. Existing deployment-target/Qt warnings and denied offscreen
charpalette writes remain recorded, without changing permissions or preferences.

All **84 final EPUBs** validate with zero official EPUBCheck messages. Independent
ZIP/XML/native-value/geometry/image checks cover **256 physical pages**, **40
complete timestamp-normalized SLA reopen pairs**, **96 PNGs / 4608 exact pixels**
and **783 live text elements**. Four edit/repagination/renumbering/master-reassignment
exports are runtime tests, not persistence claims. All 76 earlier packages match
final regenerated resources apart from modified timestamps, including the reader
samples. Source stories, mark caches, layout-box identity, coordinates, ownership,
selection/cursor, undo, dirty state, font map and watch state are checked unchanged.

Actual Thorium and Books pages show folios **9 → 10 → 11**, running headers
**Chapter 0 → Chapter 0 → Chapter 2**, and the page-relative orange master image
with the matching local body text. Thorium selects the exact expanded header.
Books' generated-cover/loading transition and transient toolbar overlay are not
mistaken for document content. Both readers return to their libraries. No
VoiceOver, TTS, settings changes, clipboard copy, annotations or bookmarks.

Checklist: **8/17 fixed cases**, **1/5 fixed gates**, overall **26/44**; Phase 7
remains incomplete. Linked master chains, page/spread-relative anchors inside
grouped master text, non-printing master wrap obstacles, nested master anchored-text/table layouts, unsupported marks,
advanced effects/typography and broader reader/platform qualification remain
explicitly open or preflight-blocked. No existing acceptance text was removed or
weakened. Evidence, modified-file groups and suggested commits are recorded in
`epub-fixed-master-context-2026-12-03.json`. All changes remain local; GPL notices,
unrelated dirty work, real documents and the main installed app are preserved.

## 2026-12-03 — E94: linked master chains and grouped page anchors

**X02-08 is verified.** Same-applied-master native text chains now share one
isolated story per physical page. All roots are posed before flowing the chain;
contiguous frame ranges and complete story coverage are required. Two/three-frame
stories, empty tails, reversed physical positions and grouped chains retain
current folios, variables and headers without duplicated or lost characters.
Logical DOM story order is separate from the original paint z-order.

Page/spread-relative images inside grouped and nested master text now use the
composed native ancestor transform, including nonuniform scaling, rotation and
group/text flips. This also corrects ordinary native grouped reference geometry.
Existing frame-local axis-aligned reference-envelope semantics are retained;
this is not a world-axis anchoring redesign. Text remains live and selectable.
No source linking, story serialization, shadow refresh or undo action is used.

The integration fixture compares ordinary normal-page native chain flow and
ObjectBox geometry with export output, independently composes ancestor/reference
matrices, checks all six affine coefficients and repeats through complete SLA
reopening. Source links, text, cursor/selection, first/maxChar, cold invalid state,
layout-box identity, positions, page, item count, undo/dirty state, fonts and file
watches are preserved. Broken/cross-master/omitted/non-printing/cyclic/divergent
or overset chains and linked stories with external master wrap obstacles fail
preflight. The export-only linker explicitly rejects ordinary documents.

After the final implementation, the all-target Mac rebuild and **155/155 full
CTest run pass in1082.17s**, alongside **14 focused CTests,50 linked-native
results,55 prior-context results,415 writer results,27 portable checks and12
checklist tests**. All **76 current EPUBs** have zero official EPUBCheck messages.
Independent checks cover **228 physical pages,38 complete SLA reopen pairs,144
decoded PNGs/6912 exact pixels and1416 live-text elements**. Thirty-five pairs
match every resource after timestamp normalization; three differ only in SVG
numeric geometry by at most2.0073e-13. Text/styles/image resources remain exact;
do not call all38 byte-identical geometry.

Thorium and Books display all three pages of the complete linked story with
folios9/10/11,Edition Alpha,Chapter0/1/2 and matching body text; nested page-right
green images and after-anchor text also render correctly. Thorium exactly selects
continued text and the lower-positioned head of a reversed chain. Its AX/DOM
order starts at that head while paint retains the authored tail-above-head order.
A further nested mirrored/scaled spread-spine proof renders and navigates across
all three pages. These are named scoped reader checks, not unperformed Books
selection/search or accessibility certification. Both readers return to their
libraries, with no VoiceOver,TTS,preferences,clipboard,bookmarks or annotations.

Early Qt slots-macro naming, oracle reentrant header-layout and overbroad test
text-filter failures are retained in [E94](epub-fixed-linked-masters-2026-12-03.json),
along with final commands/hashes and suggested commits only. The source and
current-turn diff review pass; GPL and unrelated dirty work remain intact.
Checklist: **9/18 fixed cases,1/5 fixed gates,overall26/44**. Phase7 remains
incomplete. External/non-printing wrap contexts,cross-master stories,nested master
text/table layouts,unsupported marks/tables/nonrectangular clips/effects,full
native font/complex-script fidelity and broader reader/platform acceptance remain
open or blocked. All changes stay local: no Git commits/push,CI,releases,version
or dependency changes,main installed-app replacement or real-document edits.

## 2026-12-04 — E95: complete master text-wrap instances

**X02-09 is verified** for the declared native master-flow matrix. Isolated
master clones are materialized together on each physical page for normal native
flow calculation. Non-printing object/layer geometry remains in that instance,
without painting or resolving hidden marks/resources. Native sibling/stacking
and layer-flow rules preserve bbox,frame-shape,contour,image-clip and validated
named-stroke exclusions across linked/reversed/grouped/nested stories and
combined anchored-image wrap. Source page items and unrelated masters do not
enter the flow graph. Clones alone change pose/identity; the source is untouched.

Independent ordinary native page graphs compare every emitted text run's exact
text,world baseline and advance. Active-region assertions prove the obstacle
actually removes space,while higher-layer-flow-off,lower-layer and behind-frame
controls retain the full region. Source text/links,selection/cursor,layout-box
identity,first/maxChar,invalid/print flags,positions,paths,undo/dirty state,fonts
and file watches remain unchanged. Malformed/excessive/nonfinite/partial paths,
invalid named strokes,missing layers,stale obstacles and overset fail preflight.

A whole-resource reopen comparison caught a real fixture limitation: arbitrary
imageClip cache geometry with a missing source is not retained by native SLA.
Those two fixtures are now explicitly runtime-only. A real synthetic PSD with a
named Photoshop path is loaded,selected,saved and correctly reconstructed after
reopening. No native file-format change or cache-persistence claim is made.

Verification: **156/156 full Mac CTests pass in1252.43s**, before the last narrow
incomplete-cubic guard and two added negative rows. After that guard,the final
all-target rebuild,**13 focused CTests,60 native wrap results** and all regenerated
payload/validator checks pass. This is not claimed as a second final-guard full
run. **415 writer results,27 local portable checks and12 checklist tests** pass.
Existing library deployment-target/Qt warnings and denied offscreen charpalette
writes remain recorded; native Windows/Linux or older-macOS support is not inferred.

All **90 current EPUBs** have zero official EPUBCheck messages. Independent checks
cover **270 physical pages,4494 live-text elements,24 PNGs/1152 exact pixels,44
complete SLA reopen pairs and two runtime-only cache proofs**. Forty-two pairs
match all resources after timestamp normalization; two have numeric SVG geometry
differences of at most2.9843e-13,with exact text/styles/image resources. Every final
archive also matches the reader-tested generation apart from modified timestamps.

Thorium displays the printed rectangle's two-sided wrap and complete linked
continuation on folios9/10/11,with exact continued-text selection. Its transformed
nested-group and combined page-right anchored-image proofs also render/navigate
all three pages. Books displays the printed obstacle,the persisted named-path
wrap gap and combined anchored-image wrap on all three actual pages after its
generated-cover/loading transition. These are scoped rendering/navigation proofs,
not Books selection/search,speech,semantic word-navigation or font certification.
Both readers return to their libraries. No VoiceOver,TTS,settings,clipboard,
annotations or bookmarks were used or changed.

[E95](epub-fixed-master-wrap-2026-12-04.json) retains commands,source/proof hashes,
early fixture/build-order controls,the cache-persistence failure and suggested
commits only. Checklist: **10/19 fixed cases,1/5 fixed gates,overall26/44**;
Phase7 remains incomplete. Unsupported painted effects/nonrectangular artwork,
tables,nested visibility/text layouts,unmapped typography/marks,cross-master
stories,authoritative fonts/complex scripts and broader reader/platform/release
qualification remain open. GPL and unrelated dirty work are preserved. Everything
stays local: no Git commits/push,CI,releases,version/dependency changes,real-document
edits or main installed-application replacement.

## 2026-12-04 — E96: live normal-page fixed-layout tables

**X02-10 is verified** for normal-page tables with live positioned cell text,
solid table/cell fills and native collapsed solid borders. The exporter reuses
the existing native vertical/horizontal collapse and join traversal verbatim,
without painting, relaying out or changing source selection. A read-only native
cell geometry helper detects stale content frames. Border segments become
clipped SVG rectangles with exact native endpoints, thickness and compound
overlay order; text is not flattened. Merged/interleaved spans, grid offsets,
padding, vertical alignment, root rotation and effective-direction cell DOM
order remain independent of paint stacking.

Whole-archive reopening checks found two important problems. The original test
resized its grid without fitting its outer frame, so native SLA loading refitted
it; the fixture now uses the normal native fit-frame operation before saving,
never during export. Then the inherited-style profile exposed a real loader
defect: an explicit `FillColor=None` override was ignored, revealing its colored
parent style after reopening. The narrow native SLA 1.7.1 loader fix retains
that override while absent attributes still inherit. Regression assertions now
cover inherited blue, direct gold and explicit no-fill cells and their flags.
No file-format/schema change was needed.

Final all-target Mac build and **157/157 full CTests pass in 1208.39s** after all
production and fixture changes. **54 native table results**, **415 writer
results**, **27 local portable checks** and **12 checklist tests** pass. The full
run includes previous native images/anchors/masters/wrap, ordinary table/style,
SLA, reflowable borders/tables, workspace/undo, Scripter and shaping regressions.
Two interrupted exploratory runs are retained but are not counted as full passes.
Existing dependency deployment-target and offscreen cache/preference warnings
remain recorded; this is not older-macOS or native Windows/Linux qualification.

Every emitted cell run matches exact native text, world baseline and advance
within 1e-7; every border matches native endpoints, thickness and emitted integer
CSS color. Direct native Cairo decoration versus output-rectangle raster checks
compare more than 5000 stable interior pixels per physical page: alpha is exact,
RGB differs by at most one quantization level. That measured backend allowance
does not waive exact edge geometry or constitute font/print-profile proof.
Located malformed/stale/overset/ownership/clip/budget/control guards preserve
source text/layout/selection, undo/dirty state, fonts and file watches.

All **64 final EPUBs** have zero official EPUBCheck findings. Independent archive,
manifest/spine/navigation/clip-ID and exact logical-cell-text checks cover **128
physical pages, 1072 live-text elements and 32 complete SLA reopening pairs**.
Every archive resource matches after `dcterms:modified` normalization only: no
geometry, text, style, color or resource tolerance is needed, and no raster table
images are present. The earlier merged-table reader generation also matches the
final generation resource-for-resource apart from timestamps.

Thorium and Books display both physical pages of the rotated interleaved-merge,
compound-border and inherited/direct/no-fill proofs. Thorium actual cell-text
selection succeeds in all three samples. Books is checked after its generated
cover/loading transition; no Books text-selection or speech claim is made. Both
readers return to their libraries. No VoiceOver, TTS, settings, clipboard,
annotations or bookmarks were used or changed; only authorized synthetic proofs
were imported, not user documents.

[E96](epub-fixed-native-tables-2026-12-04.json) records acceptance criteria,
commands, failures/fixes, source/proof hashes and suggested commits only.
Checklist: **11/20 fixed cases, 1/5 fixed gates, overall 26/44**. Phase 7 remains
incomplete. The in-app warning is explicit: these are positioned live cells, not
yet semantic HTML tables with certified header associations or cell keyboard/
screen-reader navigation. Master/grouped/anchored tables, cell objects/fields/
marks/lists/drop caps, non-solid borders, authoritative fonts/complex scripts,
additional artwork and broad reader/platform/release gates remain separate.
GPL notices and unrelated dirty work are preserved. All changes stay local:
no Git commits/push, CI, releases, version/dependency changes, real-document edits
or main installed-application replacement.

## 2026-12-04 — E97: grouped and anchored fixed-layout tables

**X02-11 is verified** for six normal-page source topologies: grouped and nested
grouped tables, directly anchored tables, anchored table groups/nested groups,
and tables anchored in grouped text. Inline, above-line and custom anchors reuse
native ObjectBox placement, including character scale/baseline shifts, composed
group rotation/reflections/nonuniform scale and all rectangular ancestor/table
clips. Live cell runs, merged/interleaved spans, solid fills and native solid/
compound borders remain separate from logical before/table/caption/after and effective
LTR/RTL cell order. No table text is rasterized and no source layout is refreshed.

The initial tests exposed an important native contract: `StoryText::insertObject`
sets an inline root's `OwnPage` to -1 without cascading that value into cell
caches. Nested placement now uses its validated containing story/group transform,
not those non-authoritative caches. Ordinary top-level page identity and all
document/parent/inventory/link/master checks remain strict. Cell objects, fields,
marks, generated lists/drop caps and master tables still require separate mapping;
no page-dependent cell content is resolved against an ignored cache.

Final all-target Mac build and **158/158 full CTests pass in 1244.29s** after all
production and fixture changes. **92 nested-table results**, **55 normal-table
results**, **415 writer results**, **27 local portable checks** and **12 checklist
tests** pass. The complete run includes reflowable tables/borders, images,
anchors/masters/wrap, workspace/undo, Scripter, IDML styles and shaping regressions.
Existing dependency deployment-target, offscreen font-cache and denied preference
write warnings remain recorded, not mistaken for older-macOS or Windows/Linux
runtime qualification.

Independent native canvas/ObjectBox APIs compare every cell run's exact text,
world baseline and advance, every border endpoint/thickness/color, all fill
corners and every exported clip's bounds/four transformed corners within 1e-7.
An independent table-local convex-polygon oracle proves transformed group cases
retain real visible area and genuinely crop the table. This replaced a test-only
Qt path-boolean cancellation along coincident rotated edges; crop criteria were
not waived. Earlier largest custom-wrap fixtures were genuinely native overset
and had no ObjectBox; leaving adequate source-frame room fixes the fixture, while
explicit stale/overset/ownership/clip/field/cross-page rejection tests remain.
Positive snapshots preserve source graph/text/geometry/layout/selection, anchor
options, paths, DocItems/FrameItems inventories, current page/item count, fonts,
file watches, undo and dirty state. Each repeated destination write rejects and
retains every existing archive byte.

All **144 final EPUBs** pass official EPUBCheck without messages. Independent
payload checks cover **320 physical pages, 3352 live-text elements and 72 complete
SLA reopen pairs**. Forty-four pairs match every resource after timestamp
normalization only. Twenty-eight differ solely in existing native clip-rectangle
width/height rounding to exactly six significant digits (maximum 0.000482411 in
recorded geometry attributes) and transform-number representation below 7.05e-12.
The verifier restricts these changes to clip bounds and sub-1e-9 transforms;
text, styles, colors, resources and all other attributes remain exact. Native
geometry is independently compared on each side of reopening. No SLA format or
precision change was introduced by this slice.

Thorium and Books display both pages of the inline table/caption/prose proof and
the transformed above-line table in grouped text. They also navigate all three
physical pages of the nested page-relative RTL table proof with authored
rotation/reflections and clipping intact. The grouped-owner clip deliberately
cuts the upper table edge; export does not reveal hidden source content to make
the test look better. Actual visible cell-text selection succeeds in all three
Thorium samples. Books is checked after its generated-cover/loading transition;
no Books selection, semantic cell/header keyboard or speech claim is made.
Both readers return to their libraries. No VoiceOver, TTS, settings, clipboard,
annotations or bookmarks were used/changed, and only authorized synthetic books
were imported, not user documents.

[E97](epub-fixed-grouped-anchored-tables-2026-12-04.json) retains commands,
failures/fixes, source/proof hashes, actual reader samples and suggested commits.
Checklist: **12/21 fixed cases, 1/5 fixed gates, overall 26/44**. Phase 7 remains
incomplete. Master tables, cell objects/fields/non-solid borders, authoritative
font/complex-script fidelity, semantic table/header accessibility and broader
reader/platform/release gates remain separate. GPL notices and unrelated work
are preserved. Everything stays local: no Git commit/push, CI, release,
version/dependency change, real-document edit or installed-app replacement.

### 2026-12-04 — E98: live master tables in fixed-layout EPUB

Applied master tables now receive independent, export-only cell stories and
native layouts for each physical page. The bounded deep copy preserves merged
cell identities, named/conditional styles and saved geometry without sharing
source selection or invoking normal table-edit/undo APIs. Snapshot teardown
respects table-owned cells, including partial failures. Anchored object graphs
and grouped captions are prepared before their native owner frames.

Section folios/counts, supported user variables and running headers resolve in
the destination page context. Static/direct, grouped/nested, inline, above-line,
custom page-relative and grouped-owner tables retain live positioned text,
native solid/compound collapsed borders, fills, affine/character transforms,
rectangular clips and effective LTR/RTL cell order independently of paint order.
Unsupported cell objects, normal-page fields/marks, generated lists/drop caps,
non-solid borders and additional typography still produce located findings.
Positioned SVG cells do not certify semantic table/header navigation.

Final all-target build and **159/159 local Mac CTests** pass (1351.56 seconds),
after all production/test-source edits. The new native suite passes **120 Qt
results**: 92 positive rows, 26 guards/API controls and two lifecycle checks.
Independent ordinary-page literal tables verify world baselines/advances,
border endpoints, fill/clip corners and physical-page field values. Native SLA
reopening and source story/style/selection/layout/mark/graph/undo/resource safety
pass. Writer **415**, local portable **27** and checklist **12** tests pass.

All **184 final EPUBs** pass official EPUBCheck with zero findings: **552 pages,
6192 live-text elements and 92 complete SLA pairs**, with no rasterized tables.
Thirty-eight pairs match all resources after timestamp normalization only.
Fifty-four differ solely in measured native clip-bound rounding to six
significant digits (less than 0.000453) and affine representation below
2.05e-12. Text, styles, colours, resources and all other attributes remain exact;
native geometry is also checked separately on both sides of reopening.

Books 9.0 (6655) and Thorium 3.5.1 show all three physical pages of direct,
inline-group and transformed page-relative RTL/running-header proofs. A/B/A
masters, 009/010/011 folios and chapter values follow the physical page; actual
Thorium cell-text selection succeeds in all three. Authored clipping/reflections
remain, including intentionally mirrored surrounding prose. Generated Books
covers/loading views were not counted as body rendering. Both readers returned
to their libraries; no Books selection, semantic table/header, keyboard or
speech claim is inferred. No VoiceOver, TTS, settings, clipboard, annotations or
bookmarks were used or changed. Only approved synthetic books were imported.

Failed probes are retained: the legacy SAX text-inspection helper itself clears
selection, so the new test uses nonmutating text/style snapshots. Anchored cell
layouts initially required explicit isolated graph preparation. Six genuine
native custom-group overset fixtures were corrected by matching the table and
caption footprint and raising the wrapped object; width-only attempts were
insufficient. Overset rejection was not relaxed. Disk-full build/install stops
required removing an obsolete incomplete temporary reader copy and accumulated
regenerable test outputs, not documents/source. The Mac still needs disk space.
Homebrew minimum-macOS linker warnings remain a release-compatibility concern.

[E98](epub-fixed-master-tables-2026-12-04.json) records exact source/binary/proof
hashes, logs, failures/fixes, reader observations and suggested granular commits.
**X02-12 is verified/ticked: 13/22 fixed cases, 1/5 fixed gates, 26/44 phase
gates. Phase 7 remains incomplete.** Authoritative fonts/complex-script fidelity,
cell semantics and broader reader/platform/workflow/release gates remain open.
GPL notices and unrelated changes are preserved. Everything stays local: no Git
commit/push, CI, release, version/dependency change, real-document edit or main
installed-app replacement.

## 2026-12-04 — Exact native fixed-layout font identity (E99)

Fixed export now verifies that a supplied standalone static TTF/OpenType-CFF
font is the actual native source: bounded file bytes and SHA-256 must match,
then every non-empty validated SFNT table must match the live HarfBuzz face
used for layout. Family/style names alone are insufficient. A synthetic atomic
font replacement proves that a stale cached face is rejected even when the
current file and supplied snapshot match. Native fonts are never overwritten,
installed or refreshed by export. Existing embedding permission and shared
package validation remain mandatory.

Strict errors retain diagnostic live text and the font face plan, so the user
can select the correct file with fresh embedding consent instead of losing the
font selector. Explicit substitution permits only otherwise-valid assets and
produces a warning; normal/master cell findings navigate to the inventory root.
The fixed-mode UI explains both exact-file checks and substitution risk.

The final all-target Mac build and **160/160 CTests pass in 1343.73 seconds**.
The focused native matrix passes **48 results**, covering eight static
format/style faces in normal/master text/cell contexts before and after SLA
reopening, source-state preservation, wrong/mutated snapshots, stale cached
faces, permission/count/size/duplicate guards, warning navigation and actual
Qt font-picker recovery. The existing writer has 415 passing results and local
portable contracts have 27. No Windows/Linux runtime claim is made.

All **64 final EPUBs** pass official EPUBCheck with zero findings: 128 physical
pages, 128 live-text elements, 64 byte-identical native font assets and 32 exact
SLA reopen pairs after timestamps only. Independent package checks confirm no
rasterized text. All 512 resources match the reader-tested generation apart
from OPF modification timestamps. Books 9.0 (6655) and Thorium 3.5.1 display
both pages of Regular TTF normal text and BoldItalic CFF master-cell samples;
Thorium authored-text selection succeeds in both. Reader-engine identity or
pixel-perfect complex-script fidelity is not inferred from visual inspection.
Both readers returned to their libraries. No VoiceOver, TTS, settings,
clipboard, annotations or bookmarks were used or changed.

Recorded corrections include a fixture-only master section range, ambiguous
test literal, root warning locations and the rejected-font recovery defect.
Two earlier broad runs were interrupted for corrections, not counted as
passes. The checklist test's hard-coded fake E99 became a real evidence ID;
it now chooses a genuinely absent numeric ID. All 12 checklist checks pass.
Existing sandbox/offscreen font-cache/charpalette warnings and Homebrew
minimum-macOS linker warnings remain environment/release concerns.

[E99](epub-fixed-native-font-identity-2026-12-04.json) records source/binary
hashes, logs, proof checks and reader observations. **X02-01 is partial, not
complete**: exact identity is verified, but comprehensive glyph positioning,
complex scripts, cell semantics and broader reader/platform/workflow/release
gates remain. Counts stay **13/22 fixed cases, 1/5 fixed gates and 26/44 phase
gates. Phase 7 remains incomplete.** GPL notices and unrelated edits are
preserved. Everything stays local, with no Git commit/push, CI, release,
version/dependency change, user-document edit or main installed-app replacement.

## 2026-12-05 — Bounded native OpenType settings in fixed layout (E100)

Fixed-layout export now preserves explicit native character-style OpenType
overrides as safe per-run CSS `font-feature-settings`, following the
[CSS Fonts property](https://www.w3.org/TR/css-fonts-3/#font-feature-settings-prop).
The fixed-only typed map is separate from reflowable appearance. Both native
fragment grouping stages now compare the feature map, so adjacent otherwise
identical text with different ligature/number settings is not merged.

This supports a bounded subset: at most 32 case-sensitive four-ASCII-letter/digit
tags per style, values 0–65535, source strings up to 2048 UTF16 units and 256
distinct nonempty setting strings per native text painter. Existing HarfBuzz
parsing resolves the native syntax. Malformed/empty tokens, repeated tags,
explicit character ranges and excessive settings produce located preflight
errors, not silent omissions. Exact native-font identity and embedding consent
remain mandatory; no fonts are installed or replaced automatically.

The fresh all-target Mac build with existing Qt 6.11.2 passes. **160/160
configured CTests pass in 1882.13 seconds**, with **425 writer results**,
**42 focused native-feature results** and the prior **48 native-font identity
results** passing without skips. The new 32 positive cases combine TTF/CFF
Regular fonts, normal/master text/cells and four settings patterns, including
an adjacent in-line change. Actual native glyph counts verify ligature on/off
shaping; independent native probes match Unicode, feature boundaries, baselines
and advances within 1e-7 before/after full SLA reopening. Eight negative native
controls and ten typed writer cases cover the declared syntax/budget boundaries.
Source stories/layouts, selection/cursor, undo, resource inventories and dirty
state remain unchanged.

All **64 EPUB proofs** pass official EPUBCheck 5.4.0 with zero messages:
128 physical pages, 160 live-text elements, 64 exact native font payloads and
32 complete SLA pairs. Every archive resource is identical through reopening
after OPF timestamps only; no text is rasterized. Books 9.0 (6655) renders
both actual body pages of a normal TTF sample and a CFF master-table sample
with adjacent settings. Actual word selection succeeds in both. Generated
covers/loading states are not counted as body pages. Thumbnail/page-chooser
controls confirm page identity. The original Home view is restored; no
VoiceOver, TTS, reader settings, clipboard, annotations or bookmarks were changed.
Two already-approved synthetic imports may sync through iCloud.

This test configuration is explicit: Source Serif fixtures were restored and
all nine pinned font/licence hashes pass. The optional Noto script-reader
fixtures and former temporary Thorium app were not restored. Thus the 160
configured target count is not the identical optional set used in E99: the
new feature target replaces the absent optional script-reader target, and two
optional Telugu/Arabic workflow data rows are not registered. No fresh
Indic/RTL, Thorium or cross-platform acceptance is inferred. Existing native
complex-script/style-boundary guards stay in place.

Temporary build cleanup required a new isolated configure/build. Initial
HarfBuzz-ICU discovery needed the existing Homebrew pkg-config path, not a
source/dependency change. Timed-out official font/validator downloads were
recovered; segment lengths/ranges, complete ZIP CRC and the validator archive's
previously pinned official SHA-256 match. Existing linker platform-floor and
sandbox/offscreen cache/charpalette warnings remain release/environment concerns.
Reader automation initially used unsettled/stale AX targets; refreshing the
settled tree resolved the selection checks without changing the EPUB.

Adding E100 exposed a two-digit evidence-ID restriction in the checklist
validator. Numeric IDs now support further digits while malformed IDs still
fail. A new regression verifies rendering and unchanged completion counts;
all **13 checklist checks** pass and generated HTML/Markdown are consistent.
This tooling-only correction followed the native suite; its C++ inputs/binary
remain hash-identical to the tested build.

[E100](epub-fixed-font-features-2026-12-05.json) records exact source/binary/proof
hashes, commands/logs, limits and reader observations. **X02-01 remains partial:
13/22 fixed cases, 1/5 fixed gates and 26/44 phase checkpoints remain verified.
Phase 7 is not complete.** Comprehensive glyph/complex-script/feature-engine
fidelity, other blocked native typography, table semantics and wider
reader/platform/workflow/release gates remain separate. GPL notices and
unrelated changes are preserved. Everything stays local: no Git commit/push,
CI, release, version/dependency change, real-document edit or installed-app
replacement.

## 2026-12-06 — Native nonleader tab placement in fixed layout (E101)

Fixed export now retains positive-advance nonleader tabs as separate live
whitespace runs. The XML keeps U0009, with `white-space:pre`,
`xml:space=preserve` and the native advance; independently positioned following
text retains the native tab placement. No reader-side print tab-stop
reconstruction or raster text is introduced. See
[SVG whitespace handling](https://www.w3.org/TR/SVG2/text.html#WhiteSpace).
Clipboard/reader whitespace normalization is not certified.

Cached glyph-box tab identities must match the painted tabs. Missing,
duplicated, stale, nonpainting or non-positive tabs fail explicitly; leaders
remain unsupported. Tabs cannot merge into adjacent text or share one typed
run with other characters. Marks, drop caps and other generated typography
retain their existing guards. A review correction preserves the first painter
error, so a leader followed by another tab does not replace its real error with
a misleading omission message.

The native matrix has 48 positive rows: TTF/CFF fonts, normal/static-master
text/cells, automatic/left/right/period-decimal/centred and leading/consecutive
tabs, including existing OpenType overrides. Independent native probes match
Unicode, tab boundaries, baselines and advances within 1e-7 before/after full
SLA reopening. Source text/layout-box identity, selection/cursor, undo, fonts,
watches, item counts and dirty state remain unchanged. Twelve final guards
cover leaders, omission and multi-tab error specificity across all four
contexts. Six typed cases reject mixed/multiple tabs and invalid advances.

**161/161 configured Mac CTests pass in 1397.15 seconds before the final
diagnostic-only guard correction.** After that correction and four extra
negative rows, the all-target rebuild and **9/9 focused CTests pass in
82.04 seconds**, including **62 native tab results**, 120 master-table,
55 master-context, 48 font-identity and 42 OpenType results. The full 161 was
not repeated after this final diagnostic change. The final writer suite
passes **431 results**, and the 96 positive EPUBs were regenerated.

All **96 final EPUBs** pass official EPUBCheck 5.4.0 with zero messages:
192 physical pages, 960 live-text elements, 416 standalone tab runs, 96 exact
native font assets and 48 complete SLA pairs. Every archive resource is exact
through reopening after OPF timestamps only. All 768 final resources also
match the first/reader-tested generation after timestamps; no text is flattened.

Books 9.0 (6655) shows both actual body pages of TTF decimal tabs and CFF
centred tabs in a static master cell. The word Item visibly selects on Page 1
of each sample. Covers/loading views are not counted. An inactive menu/focus
change paused the first check; after the automated tests, restoring the QA
window allowed navigation. Collapsed CFF AX targets initially failed selection;
an explicit first-page word target succeeded. This is recorded as an automation
observation, not an invented reader/export fix or an all-pages selection claim.
The original Home view is restored. No VoiceOver, TTS, reader settings,
clipboard, annotations, bookmarks or existing-book edits were used. Two
previously approved synthetic imports may sync via iCloud.

The first focused run found a legacy negative that expected every plain tab
to fail. Three native/master/cell negatives now use real unsupported leaders
instead; their rejection intent is retained. Source Serif fixtures and the
verified validator were reused locally. Optional Noto fixtures/Thorium remain
absent as in E100, so no fresh Indic/RTL, other-reader or Windows/Linux runtime
certification is claimed. Existing linker platform-floor and sandbox/offscreen
cache/charpalette warnings remain separate environment/release concerns.

[E101](epub-fixed-native-tabs-2026-12-06.json) records exact source/binary/proof
hashes, both regression generations, failures/corrections and reader scope.
**X02-01 remains partial: 13/22 fixed cases, 1/5 fixed gates and 26/44 phase
checkpoints. Phase 7 remains incomplete.** Leaders, nonpainting/non-positive
tabs, RTL/dynamic-field combinations, broader typography and semantics,
reader/platform/workflow/release gates remain separate. GPL notices and
unrelated edits are preserved. All work remains local: no commit/push, CI,
release, version/dependency change, user-document edit or main-app replacement.

## 2026-12-06 — Native punctuation tab leaders in fixed layout (E102)

Fixed export now preserves native LTR dot, dash, underscore and middle-dot tab
leaders. A separate bounded paint record retains every cached glyph origin and
horizontal advance. The actual story still contains its original single TAB;
following words retain their native positions. Generated marks are live SVG
punctuation in an `aria-hidden` presentation group, with pointer interaction and
selection disabled, rather than extra meaningful story text or flattened paths.
Each mark uses the verified native font, explicit placement and unshaped cmap
appearance. No source text, paragraph style, SLA field or reflowable export is
rewritten. This is structural markup, not a screen-reader certification.

Limits are 1024 marks per tab and 100000 per publication. Require a matching
supported source stop/glyph, positive finite LTR geometry and strictly increasing
origins inside the tab. Other characters, RTL leaders, omission, malformed paint
and existing unsupported generated typography remain located blockers. Three
legacy negative fixtures now use genuinely unsupported letter leaders instead
of newly supported dots; their rejection intent is unchanged.

The final all-target Mac build and **96/96 configured Phase-7 CTests pass in
1222.32 seconds**, including **450 writer results** and **102 native tab results**.
The latter comprise 80 positive rows (32 new leader rows), 20 guards and two
lifecycle results. TTF/CFF normal/static-master text/cells cover all four marks,
left/right/decimal/centred placement, horizontal/vertical scale, baseline shift
and explicit feature overrides. Independent native probes compare exact logical
Unicode, baselines, advances and each generated mark through full SLA reopening;
source layout identity, selection/cursor, undo, resources and dirty state stay
unchanged. Nineteen typed writer rows exercise valid marks and size/geometry,
direction, ownership and aggregate-budget rejection.

All **160 EPUBs pass official EPUBCheck 5.4.0 without findings**: 320 physical
pages, 1600 logical live-text elements, 672 tabs, 256 decorative leader groups
and 4800 live marks. All 160 fonts are byte-identical native assets; all 80 SLA
pairs retain every archive resource after modification timestamps only. No text
is rasterized. This is the configured EPUB-labelled regression set, not a fresh
whole-application 161-target or Windows/Linux runtime run.

Books 9.0 (6655) renders both actual body pages of TTF dot leaders and scaled CFF
underscore leaders in a static master cell. Item visibly selects on Page 1 of
the TTF sample and Page 2 of the CFF sample, without selecting generated marks.
The early TTF first-page view became blank after coordinate interaction; page
navigation restored it. Collapsed CFF Page-1 targets failed with no-value/offscreen
errors before a fresh Page-2 word target selected correctly. These are recorded
reader/automation observations, not an invented exporter fix or all-pages
selection claim. Import dialogs were checked for the exact selected file; no
folder was imported. Both QA windows are closed and the original Home view is
restored. Two authorized synthetic imports may sync through iCloud. No VoiceOver,
TTS, settings, clipboard, annotations, bookmarks or existing-book edits were used.

[E102](epub-fixed-native-leaders-2026-12-06.json) records commands, source/binary
and all proof hashes, tests and reader limitations. Optional Noto/Thorium assets
remain absent; existing linker platform-floor and sandbox cache/charpalette
warnings remain separate environment/release concerns. **X02-01 stays partial:
13/22 fixed cases, 1/5 fixed gates and 26/44 phase checkpoints. Phase 7 is not
complete.** Broader native typography, other/RTL leaders, semantic and reader,
workflow, platform and release gates remain open. GPL notices and unrelated
changes are preserved. Everything remains local: no commit/push, CI, release,
version/dependency change, user-document edit or main-app replacement.

## 2026-12-06 — Native live drop caps in fixed layout (E103)

Fixed export now retains bounded native single-letter drop caps as isolated live
Unicode runs. Capture the actual glyph offset, effective font size and painted
horizontal advance, not the wider slot reserved for paragraph spacing/tracking.
Clear CSS tracking on the initial only; do not stretch the enlarged letter to
fill its gap or merge it into body text. Following lines retain their existing
native positions and return to the normal margin after the cap band. No native
layout, source text/style, SLA format, reflowable export or public API is changed.

The supported subset is a complete directly mapped Latin, Greek or Cyrillic
letter in LTR paragraphs, 2–10 cap lines and finite non-negative gaps up to
1000 points. Complex/multi-glyph/RTL initials, combining sequences, leading
punctuation/whitespace, objects/marks/lists and unsupported font effects remain
explicit blockers. Validate expected versus painted initials, glyph identity,
cache flags and positive finite geometry; never discard or flatten an initial.
Normal/static-master text and table cells use the same mapping. Existing master
size checks precede the new style scan; other ownership, mark/list, overset,
font-consent, clipping, transformation and destination guards remain intact.

The final all-target Mac build and **26/26 affected CTests pass in 249.35 seconds**,
including **450 writer results** and **74 native-cap results**. The native matrix
contains 32 positive TTF/CFF normal/static-master text/cell rows, 40 rejection
rows and two lifecycle results. A, É, Ω and Ж cover 2–4 lines, varying gaps and
an authored initial style whose 180-unit font size and 200 tracking are asserted
before and after complete SLA reopening. Independent native probes compare exact
logical Unicode, initial/body baselines, effective sizes and paint advances;
source text/styles, layout-box identity, selection/cursor, undo, resources and
dirty state are preserved. This is the affected fixed/native/reflowable/UI set,
not a fresh whole-application 162-target or all-97-Phase-7 run.

All **64 regenerated EPUBs pass official EPUBCheck 5.4.0 without findings**:
128 physical pages, 672 live-text elements, 128 live initials, 64 exact native
font assets and 32 archive-identical SLA pairs after timestamps only. All 512
resources also match the earlier Books-tested generation after timestamps;
no text is rasterized. The final code remains frozen throughout these checks.

Books 9.0 (6655) shows both actual body pages of a TTF accented É and a CFF
named-style Ж inside a static master-table cell, with the expected native wrap
and return to the full margin. Enlarged initials visibly select on Page 2 of
both samples. Their tall selection rectangles overlap the region below the
initial, so exact range/copy behavior is not certified. A separate body-word
selection attempt was not visually unambiguous and is not counted. Left Arrow
with text focus panned rather than proving a page change; explicit thumbnails,
Page-1 chooser/URL and body rendering establish first-page navigation. Exact
single-file import selection was confirmed before each import; no folder was
imported. Both QA windows are closed and the original Home view is restored.
Two authorized synthetic imports may sync via iCloud. No VoiceOver, TTS, reader
settings, clipboard, annotations, bookmarks or existing-book edits were used.

Retained failures are honest: an initial fixture build mixed two different
auto-deduced types; a first native run failed 72 state assertions because the
legacy getItemTextSaxed snapshot helper itself deselects text. Snapshot before
selecting, assert the selection/cursor before export, and inspect post-export
selection before using that helper. Production selection behavior was not
patched to hide these failures. The corrected matrix passes; a later size-guard
ordering review, clearer diagnostic and stronger style assertions received a
fresh all-target rebuild, native rerun and the final 26-target regression run.

[E103](epub-fixed-native-dropcaps-2026-12-06.json) records commands, source/binary
and all proof hashes, failures/corrections and reader scope. **X02-01 remains
partial: 13/22 fixed cases, 1/5 fixed gates and 26/44 phase checkpoints. Phase 7
is not complete.** Complex/RTL initials, hanging gaps, broader typography,
semantics, reader/workflow and native platform/release gates remain open. Optional
Noto/Thorium assets remain absent; existing linker platform-floor, sandbox cache/
charpalette warnings and generic-fixture font substitutions remain separately
tracked, not equivalent to the proof fonts. GPL notices and unrelated changes
are preserved. Everything remains local: no commit/push, CI, release, version/
dependency change, user-document edit or main-app replacement.

## 2026-12-06 — Signed drop-cap spacing and paragraph indents (E104)

Native fixed-layout export now accepts finite drop-cap gaps from -1000 through
1000 points. The mapping still uses the initial's actual painted glyph advance,
not its reserved spacing span, so negative spacing does not shrink the letter.
Preserve the native body baselines and declared paragraph/first-line/effect
indents rather than re-laying out text. Existing source text/styles, caches,
selection/cursor, undo, resources and dirty state remain unchanged. No native
layout, reflowable writer, public API, SLA format or user-document change.

The matrix now has 48 TTF/CFF normal/static-master text/cell positive rows,
including 16 new cases: -8-point spacing and -4-point spacing with an 18-point
paragraph margin, -6-point first-line indent and paragraph-effect indent enabled.
Assert those settings after full SLA reopening and prove that the reserved span
is smaller than the painted initial while its glyph width stays native. Keep
the existing 40 rejection rows; the old -1 negative fixture is now legitimately
supported, so the negative-bound rejection uses -1001. NaN, positive-bound,
unsupported/complex/RTL/nonpainting initial and cache guards are retained.

The final all-target Mac build and **26/26 affected CTests pass in 320.42 seconds**,
including **450 writer results** and **90 native-cap results** (48 positive,
40 guards and two lifecycle results). All **96 EPUBs pass official EPUBCheck
5.4.0 without findings**: 192 physical pages, 992 live-text elements, 192 live
initials, 96 exact native fonts and 48 timestamp-only exact SLA pairs. Every
resource of the 64 prior E103 packages also remains unchanged after timestamps:
512 exact resources. No text is rasterized and C++ inputs stay frozen during
the final verification. This is the affected set, not a fresh whole-application
162-target/all-97-Phase-7 or native Windows/Linux run.

Books 9.0 (6655) renders both actual body pages of TTF -8-point spacing and a
CFF -4-point indented master-table cell. Initials visibly select on Page 2 of
both samples. These deliberately tight authored gaps cause native ink/text
overlap; faithful export retains that overlap rather than silently changing
the design. This is not a recommendation to use overlapping typography. Tall
selection rectangles still extend below initials; copy/range/search/speech
precision remains unverified. A fading toolbar target failed before fresh
state and View > Show Thumbnails established Page 1 identity and body rendering.
Exact single-file import selection was confirmed; no folder was imported.
Both QA windows are closed and the original Home view restored. Two authorized
synthetic imports may sync via iCloud. No VoiceOver, TTS, reader settings,
clipboard, annotations, bookmarks or existing-book edits were used.

[E104](epub-fixed-cap-spacing-2026-12-06.json) records inputs/proof hashes,
commands, comparisons and reader scope. **X02-01 stays partial: 13/22 fixed
cases, 1/5 fixed gates and 26/44 phase checkpoints. Phase 7 is not complete.**
Other hanging/optical-margin effects, complex/RTL initials, broader typography,
semantics, reader/workflow and platform/release gates remain open. Optional
Noto/Thorium assets remain absent; existing linker platform-floor and sandbox
cache/charpalette warnings remain separate. GPL notices and unrelated changes
are preserved. All work remains local: no commit/push, CI, release, version/
dependency change, user-document edit or main-app replacement.

### 2026-12-06 — E105: native all-caps text without changing source characters

Fixed-layout EPUB now accepts a bounded native all-caps subset. Original
printable-ASCII characters stay in live SVG text; the existing uppercase CSS
provides the visual appearance. Native baselines, advances, sizes, fonts and
OpenType feature boundaries remain authoritative. The effective EPUB language
must reproduce the actual native casing. Non-ASCII or expanding source casing,
small caps, marks/expansions and language mismatches remain located blockers;
the exporter never silently substitutes uppercase Unicode or invents language.

The final all-target Mac rebuild and **27/27 affected CTests pass in 239.74
seconds**, including **450 writer results** and **42 all-caps results**.
Twenty-four TTF/CFF normal/static-master text/cell rows verify English, adjacent
normal text and authored Turkish dotted-I casing through full SLA reopening.
Sixteen guards verify rejection and unchanged source/layout/selection/undo/
dirty state. The affected set is not a fresh whole-application or full-Phase-7
run, nor Windows/Linux runtime qualification.

All **48 final EPUBs pass official EPUBCheck 5.4.0 without findings**. Independent
inspection verifies 96 pages, 320 live-text elements, 224 all-caps runs, 96 plain
runs, 48 exact native font assets and 24 timestamp-only exact SLA reopen pairs.
All 384 resources match the reader-tested generation after OPF modification
timestamps only; no text is rasterized.

Books 9.0 (6655) displays both actual body pages of an English mixed-case TTF
sample and a Turkish CFF static-master table cell. The latter correctly renders
MİNİ İDENTİTY with dotted uppercase İ. Page-2 word selection is visibly present
in both samples. XML retains the original case; clipboard, search and speech
precision are not certified. Initial path/key and command-close attempts did
not reliably act; exact single-file selection, keypad Enter and File > Close
resolved the UI automation issues. They are not claimed as exporter fixes.
Both synthetic windows are closed and Home restored. Two authorized synthetic
imports may sync through iCloud; no VoiceOver, TTS, settings, clipboard,
annotations, bookmarks or existing-book edits were used.

[E105](epub-fixed-native-allcaps-2026-12-06.json) records reproducible commands,
source/binary/proof hashes and bounded acceptance. **X02-01 stays partial:
13/22 fixed cases, 1/5 fixed gates, 26/44 phase checkpoints. Phase 7 is not
complete.** Broader Unicode casing, small caps, typography, semantics, readers
and platforms remain open. GPL and unrelated changes are preserved. Everything
remains local: no commits, pushes, CI, releases, version/dependency changes,
user-document edits or main-app replacement.

### 2026-12-06 — E106: precomposed Unicode casing and missing-glyph safety

The native fixed-layout all-caps mapping now accepts one-to-one NFC/precomposed
BMP Latin, Greek and Cyrillic letters as well as printable ASCII. Original
Unicode remains unchanged in live SVG text. Combining sequences, expansions,
other scripts and small caps still need their own mapping and proofs.

Two safety issues receive explicit regression coverage. First, native per-letter
Greek casing can differ from contextual reader casing: άι becomes ΑΙ natively
but ΑΪ when uppercased as a whole word; ήταν also differs in its initial tonos.
The exporter now retains observed casing while coalescing fragments and checks
the complete emitted run, rejecting these mismatches rather than painting
different letters. Second, the first guard run exposed **8 silent-omission
failures**: missing Armenian/star glyphs were skipped by the existing early
return, leaving export ready. Missing native all-caps glyphs now produce a
located error before that return. The initial failing log is retained; tests
were not weakened. This does not certify every non-all-caps missing-glyph path.

The final all-target Mac build and **27/27 affected CTests pass in 335.72
seconds**, including **450 writer results** and **106 all-caps results**.
The native matrix has 64 positive and 40 guard rows across TTF/CFF normal and
static-master text/table cells, before and after complete SLA reopening.
French accents, Greek final sigma, Cyrillic diaeresis, Turkish dotted/dotless
letters and inherited publication language are included. Original story XML,
layout identity, selection/cursor, undo, fonts, watches, inventories and dirty
state remain unchanged. This is not a fresh whole-application/all-Phase-7 run
or Windows/Linux runtime qualification.

All **128 EPUBs pass official EPUBCheck 5.4.0 without findings**. Independent
inspection verifies 256 pages, 800 live-text elements, 704 all-caps runs, 96
plain runs, 128 exact native font assets and 64 timestamp-only exact SLA pairs.
All 1,024 resources equal the earlier positive generation; all 48 prior E105
packages/384 resources also remain exact after OPF timestamps only. No text is
rasterized.

Books 9.0 (6655) renders both physical pages of ordinary TTF Greek and a CFF
static-master Cyrillic table cell. Expected ΑΒΓ … ΠΡΣ … Ω and ЁЖИК … appear;
Page-2 words ΠΡΣ and ТЕКСТ visibly select. Original XML retains lowercase
letters. No clipboard, search, speech or comprehensive linguistic certification
is inferred. Cover/loading animation was not counted as body rendering.
The first Greek GoTo attempt reached only the directory; repeating the exact
path selected one named EPUB before import. No directory was imported.
Both QA windows are closed and the original Home view restored. Two authorized
synthetic imports may sync through iCloud. No VoiceOver, TTS, settings,
clipboard, annotations, bookmarks or existing-book edits were used.

[E106](epub-fixed-unicode-caps-2026-12-06.json) records input/proof hashes,
commands, initial failures and bounded acceptance. **X02-01 stays partial:
13/22 fixed cases, 1/5 fixed gates, 26/44 phase checkpoints. Phase 7 is not
complete.** Broader Unicode/complex casing, small caps, typography, semantics,
reader/workflow and platform/release gates remain open. GPL and unrelated
changes are preserved. All work stays local: no commits, pushes, CI, releases,
version/dependency changes, user-document edits or main-app replacement.

### 2026-12-06–07 — E107: native small-caps appearance and custom scaling

Fixed-layout extraction now maps native synthesized small caps for the existing
one-to-one NFC ASCII/precomposed Latin, Greek and Cyrillic subset. Original
Unicode stays live. Actual native sizes distinguish original capitals from
reduced uppercase glyphs; clearing reader font-variant small-caps avoids a
second synthesis or different font feature. Uppercase CSS provides visual
casing at those measured sizes. Scaling must be 1–100 percent with positive
finite glyph size. Missing small-cap glyphs fail before the empty-glyph return;
normalization, expansion, source-language and contextual-casing guards remain.

The final all-target Mac build and **28/28 affected CTests pass in 364.77
seconds**, including **450 writer**, **106 all-caps** and **122 small-caps
results**. The small-caps matrix has 72 positive and 48 guard rows across TTF/CFF
normal/static-master text/table cells. Full SLA reopening verifies 60/75/90%
ratios, mixed normal text, French/Greek/Cyrillic/Turkish source, inherited
publication language and combined all-/small-caps effects. Native baselines,
advances, sizes, feature maps, story XML, selections/cursor, layout, undo,
fonts, watches, inventories and dirty state remain unchanged. Test helpers
share this oracle; the old small-caps rejection becomes an unsupported-shadow
guard because small caps are now supported. This is not a fresh whole-164-test,
full-Phase-7 or Windows/Linux runtime run.

All **144 small-caps EPUBs pass official EPUBCheck 5.4.0 without findings**.
Independent inspection verifies 288 pages, 9,472 live-text elements, 144 exact
native font assets and 72 timestamp-only exact SLA pairs. Native font sizes
18/13.5/10.8/16.2px match full/75/60/90-percent paint. The initial independent
script incorrectly required textLength on every run; existing zero-advance
trailing whitespace has no such attribute. The corrected assertion permits
that only for whitespace, retaining native advance and exact source checks.
All 160 such runs preserve their source characters; no non-whitespace geometry
check was relaxed. All 128 prior all-caps packages/1,024 resources remain exact
after OPF timestamps only. No text is rasterized.

Books 9.0 (6655) displays both physical pages of ordinary 75% TTF and a 60% CFF
static-master table cell beside normal-size body text. Full-size capitals and
reduced letters are visibly distinct; IDENTITY selects on Page 2 in both.
**Word continuity remains open:** AX exposes size fragments such as M / INI.
Original XML and a selected single-size word do not certify full-word
selection across size boundaries, clipboard/search or actual assistive speech.
No VoiceOver or TTS was used. An offscreen AX action was recovered using a
screenshot-grounded visible coordinate; a faded toolbar ID required fresh
View/thumbnails navigation. Neither is claimed as an exporter fix.

Exact single-file imports were confirmed after the first GoTo reached only
the directory. Cover/loading animation was not counted as body rendering.
Both synthetic windows are closed and Home restored. Two authorized imports
may sync through iCloud. No user settings, clipboard, annotations, bookmarks
or existing-book edits were used; only synthetic document preferences changed.

[E107](epub-fixed-native-smallcaps-2026-12-06.json) records exact inputs/proofs,
commands, native/package comparisons and reader limits. **X02-01 stays partial:
13/22 fixed cases, 1/5 fixed gates, 26/44 phase checkpoints. Phase 7 is not
complete.** Complex casing, word/semantic continuity, wider typography,
reader/workflow and platform/release gates remain open. GPL and unrelated
changes are preserved. Everything remains local: no commits, pushes, CI,
releases, version/dependency changes, real-document edits or main-app replacement.

### E108 — mixed-size native word continuity (7 December 2026)

Compatible native small-cap size runs now share one live SVG text parent with
positioned spans. Original Unicode, measured sizes/advances, font features,
transforms/clips and all original destination IDs remain intact. Joining requires
an explicit native LTR line identity, equal language/baseline/transform/clip/link,
full opacity and consecutive unique paint order. Tabs, drop caps, RTL and
intervening artwork remain independent. Complete cross-size casing is checked;
Greek `Ήταν` now produces a located error where separate size chunks could hide
contextual differences. There is no source replacement or text rasterization.

All-target build and 28/28 affected Mac test targets passed (384.04 seconds):
477 writer results, 106 all-caps results and 126 small-caps results. The latter
include 72 positive rows and 52 guards through complete SLA reopening. All 144
current EPUBs pass EPUBCheck 5.4.0 without findings. Independent comparison
retains all 9,472 native runs, 144 exact font assets, 72 exact SLA package pairs
and 10,048 original object keys. There are 576 continuous text parents plus 32
unchanged standalone parents. All 128 prior all-caps packages/1,024 resources
remain exact after modification timestamps only.

Books 9.0 (6655) renders both physical pages of the current 75% TTF and 60% CFF
master-cell proofs. Whole `MINI` selection crosses the full/reduced-size boundary,
and aggregate text has no artificial `M / INI` spaces. Detailed AX can still
expose only the first span, so this does not certify actual assistive behavior.
Coordinate AX targeting failures were recovered through fresh visible toolbar,
thumbnail and native text targets; they are not attributed to the exporter.
Both exact synthetic imports are closed and Home restored. No VoiceOver, TTS,
reader/system settings, clipboard, annotations or bookmarks were used.

[E108](epub-fixed-text-continuity-2026-12-07.json) records exact inputs/proofs and
limits. **X02-01 remains partial: 13/22 fixed cases, 1/5 fixed gates and 26/44
phase checkpoints; Phase 7 is not complete.** Excluded word contexts,
clipboard/search/assistive semantics, complex typography, broader readers and
Windows/Linux runtime acceptance remain open. GPL/unrelated work is preserved;
all changes stay local with no commit, push, CI, release or version change.

### E109 — fixed-layout dialog session lifecycle (7 December 2026)

Fixed-layout export now remembers ordinary metadata, destination, progression,
spread and orientation for the current document session after export attempts
or a real **Go to source** preflight action. Cancel discards this dialog's edits
without replacing a previously remembered setup. Source metadata changes
invalidate only the corresponding remembered fields. Unknown schemas and
invalid combo indices fall back safely. An in-dialog explanation describes
these boundaries. State is kept on the document QObject, not in global
preferences or the SLA file; closing the document discards it.

Font snapshots, licence consent and reader-font substitution approval are
deliberately never restored. Reopening still requires explicit permission and
fresh font choices. Reflowable setup remains separate and unchanged. Final
preflight and output validation still run after acceptance, so stale enabled
buttons cannot overwrite a file created after the earlier preflight.

Thirteen new lifecycle scenarios plus the seven existing workflow scenarios
pass (22 QtTest results including lifecycle). They cover cancellation,
source-link navigation, successful export, destination races, invalid metadata,
missing output parents, metadata changes, two-document isolation, unknown
schema/invalid indices, ignored permission keys and synthetic SLA save/reopen.
The source text/layout, valid selection/cursor, undo, fonts, watches, item count,
dirty state and unrelated reflowable setup are checked. Intentional source
navigation is allowed to change selection. The test's own SAX snapshot clears
temporary text selection, so the fixture captures it before establishing the
selection and inspects selection before taking the next SAX snapshot.

All-target Mac rebuild and all 30 affected test targets pass (253.27 seconds),
including 477 writer, 106 all-caps, 126 small-caps and 22 fixed-workflow results,
plus existing reflowable session/preset controls. Eight successful lifecycle
EPUB files of the same synthetic publication pass official EPUBCheck 5.4.0
without findings. Independent archive checks verify metadata, RTL progression,
landscape/facing settings and original live text without font/session leakage.
All 144 regenerated E108 small-cap packages/1,152 resources remain exact after
OPF modification timestamps only. This is not a new Books/Thorium reader claim.

[E109](epub-fixed-session-lifecycle-2026-12-07.json) records the evidence and
initial fixture/oracle failures. **X04-02 is partial, not complete:** persistent
fixed-layout presets/settings across document/application reopening remain
unimplemented. Counts stay 13/22 fixed cases, 1/5 fixed gates and 26/44 phase
checkpoints; **Phase 7 is not complete**. No VoiceOver/TTS, reader/system
settings, clipboard, annotations, bookmarks, real-document edits, version or
dependency changes were used. GPL and unrelated work are preserved; everything
stays local with no commit, push, CI, release or main-app replacement.

### E110 — technical progress versus saved personal ticks (7 December 2026)

The checklist now has separate panels for technically verified entries and
personal cross-checks, alongside the unchanged main phase-gate progress. At
this revision those totals are 111/133 entries and 26/44 phase checkpoints.
Entry totals combine overlapping gates, reader samples and implementation
slices; they are not an overall development-completion percentage.

Personal-review provenance and two discrepancy counts explain which kind of
difference exists: technically verified entries left unchecked by the review,
and unfinished entries personally ticked. A controlled nine-false saved review
reproduces 102/133 personal ticks without changing 111/133 technical entries.
This does not identify the user's actual nine entries: the direct local-file
browser route was policy-restricted and its actual storage remains uninspected.
No alternative route, automatic reset or personal-state mutation was used.

The actual rendered offline script passes 23 isolated Node VM DOM/storage tests,
including ten new regressions for differing counts, old saved overrides,
opposite differences with equal net totals, write-free initialization,
reload, malformed/blocked/quota-limited storage, review-copy import and invalid
import rejection. All personal ticks still cannot certify an unfinished phase.
The storage key, schema, item IDs and review-copy format are unchanged. Users
must explicitly change ticks or import a review copy before state is persisted.

[E110](epub-checklist-review-counts-2026-12-07.json) records the scope. No C++ or
export implementation changed, so this step claims no new native build,
reader, spoken-accessibility or platform qualification. **Phase 7 is still
incomplete: 13/22 fixed cases, 1/5 fixed gates, 26/44 phase checkpoints.**
Persistent fixed-layout presets remain the next pending workflow task after
this intervening checklist clarification. Everything remains local, with no
VoiceOver, user settings changes, real-document edits, commit, push or release.

### E111 — persistent fixed-layout page presets (7 December 2026)

The fixed-layout dialog now has a separate **Page Presets** tab. Presets persist
page progression, spread and orientation through the existing application
preference lifecycle. Publication identity/details, language, destinations,
fonts and licence/substitution permissions are deliberately excluded; those
remain document defaults, export-session state or fresh explicit permissions.
Presets use their own versioned fixed-layout preference context, not the
reflowable preset schema or source SLA. Persistence follows normal application
preference saves; this is not a new immediate-write or crash-recovery guarantee.

Selection is inert until **Apply Preset** is clicked. Applying changes only
the three page choices and reruns preflight. Save/Delete explicitly modify
preferences even if export is later cancelled, as explained in the panel.
Replace and Delete confirmations default to No. A strict, transactional codec
bounds 32 presets, 80-UTF16-unit names and 64 KiB JSON; it rejects wrong mode,
version, types/ranges and unknown fields rather than accepting publication,
path or permission inputs. Stale data before an action or during its confirmation
is not overwritten; unusable-source guards refuse callbacks.

All-target builds and 31/31 affected Mac test targets pass (255.13 seconds),
including 105 preset-codec, 23 fixed-workflow, 477 writer, 106 all-caps and 126
small-caps results, plus the existing reflowable session/preset tests. The
codec covers all 24 page-setting combinations and 74 malformed rows. The Qt
workflow covers actual isolated Unicode/XML preference-file save/reload,
cross-document reuse, cancelled export, invalid names, replacement/deletion
No/Yes, stale confirmation races, a 32-preset limit and guarded source callbacks.
Source story/layout/undo/font/watch/dirty state and reflowable preferences stay
unchanged. Identity, paths and font consent are not restored from presets.

The final generated EPUB passes official EPUBCheck 5.4.0 without findings;
independent checks confirm the requested RTL/landscape settings and live source
text. Its six resources match the first generation after OPF timestamps only.
All 144 regenerated prior small-cap packages/1,152 resources remain exact after
timestamps. The actual 850×650 Qt offscreen Page Presets capture was visually
reviewed with no clipped controls/text, and the final image is byte-identical.
This is not a new Books/Thorium, Cocoa keyboard, Dark-theme, VoiceOver or
Windows/Linux runtime claim. No reader/system settings were changed.

[E111](epub-fixed-presets-2026-12-07.json), together with E109's cancellation,
revalidation and destination-safety evidence, **completes X04-02 and P7-X04**.
Counts now stand at **14/22 fixed cases, 2/5 fixed gates and 27/44 phase
checkpoints** (112/133 technically verified checklist entries). Browser personal
ticks remain separate and are never reset. **Phase 7 is not complete**: broader
native typography, meaningful reading-order/semantics, reader/platform and
release gates remain open. GPL and unrelated work are preserved. All changes
remain local, with no commit, push, CI, release, dependency/version change,
main-app replacement, real-document edit, VoiceOver or TTS.

### E112 — independent fixed-page root reading order (7 December 2026)

Pages & Metadata now offers a physical-page selector and **Review Fixed-Layout
Page Reading Order**. The editor moves whole page objects in logical EPUB order
without moving or re-stacking them. Text, images, tables, groups and anchored
content stay included; groups/tables/anchors retain their current internal order.
The list has no checkbox capability. Save is an explicit undoable document edit
even if export is later cancelled; Cancel changes no ranks. Use Default removes
only fixed-layout ranks and remains a recovery path for unsupported contexts.

Fixed ranks use the separate `scribus:epub-fixed-reading-order` object attribute,
persisted through normal SLA serialization. Reflowable ranks and unrelated
attributes are untouched. Complete contiguous page permutations are required:
partial/duplicate/malformed/stale ranks cause a located `fixed-page-order`
preflight error, not mixed automatic ordering. With no fixed ranks, existing
complete unique EPUB ranks or default y/x order remain unchanged. Coincident
y/x positions use the native layer tie order in both the proposal and export.
Ownership is validated before *any* reset write, including a corrupt inventory
containing another open document's object. Invalid assignments are atomic.

This slice covers independent normal-page roots. Linked text stories, applied
master content, shared/cyclic graphs, more than 8,192 nodes/16 levels or more
than 65,536 text units per node require additional mapping. These restrictions
do not affect existing exports without fixed ranks. Source print geometry,
native object inventory and SVG z-order stay separate from reading order.

Final all-target Mac build and 32/32 affected CTests passed (252.92 seconds),
including 26 page-order, 477 writer, 105 preset, 106 all-caps and 126 small-caps
results. Seven positive contexts cover text, image, table, group, anchored image,
coincident layers and unchanged existing reflowable ranks. Sixteen guards and
the actual modal workflow verify malformed/partial ranks, unsupported contexts,
foreign ownership, undo/redo, no-op Save, Cancel, explicit Save and Default reset.
Before/custom/after SLA reopening, every SVG object's full serialized paint
payload matches by stable ID: transforms, clipping, text, metrics and stacking
are unchanged, while only logical root sequence changes.

All 14 final EPUBs pass official EPUBCheck 5.4.0 with no findings. Independent
checks verify logical text/image order and nonmonotonic native stacking, all
seven complete SLA archive pairs and 88 resources. Twelve earlier-generation
proofs remain timestamp-only exact; the two extra proofs add the layer-tie case.
All 144 prior small-cap packages/1,152 resources remain timestamp-only exact.
The actual Qt offscreen editor capture was reviewed for readable controls and
scope text; the verified image is identical to that inspected capture.

[E112](epub-fixed-page-order-2026-12-07.json) retains the initial checkbox-flag
failure and the ownership/tie-order fixes without weakening tests. No new
Books/Thorium, native desktop keyboard, spoken-accessibility or Windows/Linux
runtime claim is made. **X03-01 remains partial** until master/linked and broader
authoring/semantics contexts are verified. Counts remain **14/22 fixed cases,
2/5 fixed gates and 27/44 phase checkpoints** (112/133 technical entries).
**Phase 7 is not complete.** Personal review ticks are not reset. All changes
remain local, preserving GPL and unrelated edits, with no VoiceOver/TTS,
user-settings changes, real-document edits, commit, push, CI, release, dependency
or version change, or main-app replacement.

### E113 — page-scoped masters and linked-story reading units (7 December 2026)

The fixed-layout page-order editor now combines normal content and applied
master content. Shared master objects have separate ranks for each physical
page, keyed by a persistent canonical page UUID rather than a shifting page
index. Current 171 and compatibility 170 SLA saves preserve `EPUBORDERID`;
old files without it receive fresh page identities. Copying page dimensions
does not copy identity.

Verified subchecks for this step:

- [x] Keep master ranks independent on different pages using the same master.
- [x] Move page-local linked frames as one unit in original source flow order,
  including reversed frame positions, grouped chains and cross-page continuation.
- [x] Preserve native paint/geometry/stacking while changing logical DOM order.
- [x] Preserve complete current-native SLA identity/rank round trips and 170 page
  identity round trips; support undo/redo, no-op saves and selected-page reset.
- [x] Retain surviving page scopes through swap/undo, insertion/reopen/deletion;
  restore the same UUID through Delete Undo and one/two-page Add Redo, keeping
  master ranks connected; detect old-master ranks instead of reusing them.
- [x] Reject reversed/split/hidden/stale/duplicate-identity contexts without
  partial writes; exclude nonprinting-layer roots and preserve other page keys.

Twenty single/facing-page contexts cover static/linked/grouped master text,
normal linked frames, inline images, empty tails and dynamic 9/10 folios plus
a user-variable mark. They yield 40 native EPUB proofs, 80 physical pages and
20 complete SLA pairs. All packages pass official EPUBCheck 5.4.0 without
findings; all resources match after normalizing only the modification timestamp.
Exact per-SVG payload maps before/custom/reopen prove paint invariance, while
independent native glyph traversal and known authored master text prove the
requested logical flow. Thirty-seven new focused QtTest results and 26 prior
page-order results pass. The actual export-to-order modal moves the two-root
master story as one labelled row; its inspected Qt offscreen capture is readable.

The final all-target build and 37 affected CTests (416.10 seconds) pass after
the reproduced page-identity undo fix, including native core/core-b, SLA load
validation and live preflight. All 166 configured Mac targets passed across
the earlier 33 + 135 runs before that last correction; that baseline is not
claimed as a post-correction full-suite rerun. All 144 previous small-cap
packages / 1,152 resources remain timestamp-only exact, as do all 40 new order
proofs versus the pre-correction packages. All 24 checklist tests pass;
partial-evidence links now avoid undefined completion dates without inventing
a completion date or writing personal review storage.
[E113](epub-fixed-master-story-order-2026-12-07.json) retains the expanded native
regression results, proof/source hashes, initial fixture/compiler failures and
the active-171 persistence omission found and fixed by reopening tests.

This does not invent an article tree or split groups/tables/anchors. Their
internal order remains unchanged. Multiple cross-root stories sharing a root,
interleaved/revisited roots, cross-master chains and backwards physical spine
flow need further mapping and are rejected rather than guessed. Deleted-page
scope keys are retained unused, not automatically garbage-collected. Earlier
native export formats, fresh Books/Thorium rendering, native-desktop keyboard,
spoken accessibility and Windows/Linux runtime behavior are not newly qualified.

**X03-01 and P7-X03 remain partial** for broader internal-member ordering and
semantics. No requirement or denominator is removed: **14/22 fixed cases,
2/5 fixed gates, 27/44 phase checkpoints, 112/133 technical entries** remain.
The checked subchecks above do not close those gates or reset personal review
ticks. **Phase 7 is not complete.** Everything stays local, with no VoiceOver,
TTS, user-settings changes, real-document edits, commits, pushes, CI, releases,
dependency/version changes or installed/main-app replacement.

### E114 — internal fixed-layout group reading order (7 December 2026)

Fixed-layout export's **Pages · Metadata → Group Contents** chooser now lists
groups referenced by the selected page and its stories, including nested paths
and anchored groups. Review Group Order edits immediate members with Move
Up/Down and explicit Save/Cancel/Default. Nested groups and tables stay whole at
that level; select a nested group to edit its own contents. Linked frames stay
together in source flow. Normal group order follows the source object, while
master group sequences belong only to the selected physical page.

Verified subchecks for this step:

- [x] Persist group-owned UUID sequences and child member identities in existing
  native object attributes; do not reuse page or reflowable ranks.
- [x] Edit normal, nested and all three anchored-mode group contexts, including
  physical-page-specific shared master groups.
- [x] Keep linked member units contiguous, including a source paint list that
  interleaves the tail, independent prose and head; do not guess RTL direction.
- [x] Preserve native geometry, transforms, clips, resources and paint stamps;
  reorder only completed DOM blocks, never the source child/stacking list.
- [x] Verify native save/reopen, first-save identity undo/redo, no-op Save,
  selected-sequence Default, independent page scopes and explicit stale repair.
- [x] Reject split/reversed/external/ambiguous story units, malformed identity
  arrays, hidden/non-finite members and foreign/duplicate ownership before writes.
- [x] Verify the actual nested chooser/editor's Save/Cancel/Default behavior and
  retain the selected nested path after refresh. Inspect readable Qt offscreen
  editor and scrolled Group Contents captures without changing system settings.

Twenty normal/master document contexts and 26 guards plus the actual dialog
give 49 new QtTest results. They cover nested groups, inline/above-line/custom
anchors, linked and nested-linked frames, transformed mixed text/image/table
content and interleaved native paint order. The 40 EPUB proofs retain 80 physical
pages (20 intentionally blank), 20 complete SLA pairs and exact archive resources
after normalizing only the OPF modification timestamp. Official EPUBCheck 5.4.0
reports zero findings. Full serialized SVG payload maps before/custom/reopen
match exactly, while authored text checks verify the requested DOM flow.

The reopen matrix reproduced an existing native171 loader bug: only immediate
wrapper fields inherited the master identity. Deeper linked frames lost their
links and table cells acquired inconsistent owner names. Calling the existing
recursive `setMasterPage` during group restoration fixes both before relinking;
no guard was weakened or source text flattened. Static source layouts are
prepared before the read-only export; stale/overset content remains blocked.

The all-target build and 41 broader Mac CTests pass (478.48 seconds), including
native core/core-b, SLA validation, live preflight, anchored objects, IDML styles
and object-style import. That run precedes the final chooser-retention/UI-only
correction. The final all-target rebuild and five order/workflow UI targets pass
afterward; model/exporter/loader hashes remain unchanged. All 184 prior
small-cap/master packages and 1,448 resources remain timestamp-only exact.
Final proof/source/binary hashes, UI checks, validator reports and exact
chronology are retained in [E114](epub-fixed-group-order-2026-12-07.json).

Chains leaving the selected group, revisited nested units and multiple
cross-unit stories sharing a member require broader mapping and are rejected
for custom internal order rather than guessed. Tables/anchors keep their own
native content semantics. Master/member identities are retained on Default;
there is no new all-copy/import or automatic identity garbage-collection claim.
Fresh Books/Thorium, native-desktop keyboard, spoken accessibility and native
Windows/Linux qualification are not inferred from these checks.

**X03-01/P7-X03 remain partial** for still-unverified broader order/semantics
contexts. The internal group slice above is verified, but no requirement or
denominator is removed: **14/22 fixed cases, 2/5 fixed gates, 27/44 phase
checkpoints and 112/133 technical entries** remain. Personal review IDs/ticks
are preserved. **Phase 7 is not complete.** All changes remain local, preserving
GPL and unrelated work, without VoiceOver/TTS, reader/system settings changes,
real-document edits, commits, pushes, CI, releases, dependency/version changes
or installed/main-app replacement.

### E115 — cross-group linked-story reading order (2026-12-07)

This local slice is verified. The broader X03-01/P7-X03 acceptance stays partial; this is not a Phase7 completion announcement.

- [x] Add **Review Stories Across Groups…** for the selected physical page in fixed-layout export.
- [x] Keep each linked story as one source-flow unit across revisited/shared/nested groups, independent of native paint stacking.
- [x] Retain anchored image/table ownership and anchored groups' own internal reading orders; do not flatten text or tables.
- [x] Store page JSON plus independent leaf UUIDs in native171/compatibility170 SLA. Preserve page scope, undo/redo, swaps, insertion and deletion restoration.
- [x] Protect shared master identities during normal-page clone repair; preserve unrelated page/group/reflowable metadata.
- [x] Require complete source-safe permutations. Block malformed/stale orders until explicit Save/Reset; show override precedence instead of silently ignoring saved ranks.
- [x] Verify16 normal/master positive contexts,24 guards,5 lifecycle rows and the real modal editor:48 new QtTest results.
- [x] Complete final all-target Mac build and42/42 affected CTests (422.86s;2663 QtTest results). No full168-target or Windows/Linux runtime claim.
- [x] Validate32 new EPUBs with official EPUBCheck5.4.0:zero findings,64 physical pages,16 exact native SLA pairs. Full per-SVG maps preserve396 paint payloads,360 live text elements and12 image occurrences.
- [x] Retain224 previous group/master/small-cap EPUBs and1734 resources exactly after OPF modification timestamps only.
- [x] Review scoped source diffs and preserve GPL notices, stable checklist IDs and personal review storage.

Still open: linked chains crossing anchor/table-cell contexts, mixed/cross-master chains, backwards physical spine flow and the broader fixed-layout semantic/reader/platform matrix. Source tables/anchors remain whole at this page level. No VoiceOver/TTS or reader/system settings were used or changed; no real documents,GitHub,commits,releases or installed main app were changed.

Evidence: [epub-fixed-cross-group-order-2026-12-07.json](epub-fixed-cross-group-order-2026-12-07.json). Changes remain local. Suggested future commit boundaries and exact file/source/binary pins are in that record.

### E116 — cross-anchor and table-cell linked-story order (2026-12-07)

The declared local slice is verified. Broader X03-01/P7-X03 acceptance remains partial;Phase7 is not complete.

- [x] Discover linked native anchor/cell frames through real containment and keep their connected host/table units together in the existing story-order editor.
- [x] Expand each page-local story once in source order at its first emitted reference, retaining nested host before/object/after order and original native paint.
- [x] Verify both anchor/cell link directions,nested groups,same-page linked hosts,within/across/revisited tables and an anchored table.
- [x] Preserve outgoing cell links,identities and once-only shared story text in full native171/compatibility170 saves. Restore inline-master context before relinking.
- [x] Reject split/hidden/foreign/corrupt link contexts without unsafe writes or null dereferences. Reflowable linked cells reject rather than duplicate whole stories.
- [x] Use opt-in isolated linked-cell snapshots and settle invalid cloned frames only;source layouts remain unchanged by export.
- [x] Pass40 positive rows,24 guards and the actual modal editor:67 new QtTest results,including complete save/reopen and Undo/Redo.
- [x] Complete all-target Mac build and43/43 affected CTests (578.86s;2730 QtTest results). No full169-target or other-platform runtime claim.
- [x] Pass official EPUBCheck5.4.0 on80 packages with zero findings and40 exact native reopen pairs. Per-SVG payload maps prove unchanged paint across reordering and persistence.
- [x] Preserve all256 earlier cross-group/group/master/small-cap packages and1970 resources after modification timestamps only.
- [x] Review scoped source diffs,GPL notices and generated checklist consistency;preserve stable IDs and personal-review storage.

Still open: cross-page anchor-host attribution,zero-paint call semantics,partial import/clipboard topology and wider fixed-layout semantics,reader,complex-script and platform acceptance. Tables retain live positioned text,not newly certified table/header navigation. No VoiceOver/TTS or reader/system settings were used or changed;no real documents,GitHub,commits,releases or installed main application were changed.

Evidence: [epub-fixed-linked-contexts-2026-12-07.json](epub-fixed-linked-contexts-2026-12-07.json). Changes remain local;exact source/binary pins and suggested future commit boundaries are in that record.

### E117 — cross-page anchor-host linked-story order (2026-12-07)

This bounded local slice is verified. X03-01/P7-X03 remain partial;Phase7 is not complete.

- [x] Attribute anchors to exact native ObjectBox host frames across physical pages,not the story head or embedded OwnPage.
- [x] Validate complete source ownership,host ranges,object identities,visibility and monotonic spine order without reflowing or mutating the source.
- [x] Verify three-page single/facing documents,both child-link directions,inline/above-line/page-relative anchors,grouped hosts,image/text groups,anchored tables,two anchored chain frames and empty leading/trailing frames.
- [x] Preserve exact native SVG payloads and once-only known source text/page order through full native171/compatibility170 save/reopen.
- [x] Reject24 stale,missing,duplicate,foreign,hidden,master-contaminated and backwards-page contexts transactionally.
- [x] Verify page2-to-page3 anchor migration in4 native/layout variants,explicit stale-order repair,Undo/Redo and no-op saves.
- [x] Test actual page selector and atomic connected editor rows,Cancel,Save surviving outer Cancel and page-scoped Default;inspect readable Qt offscreen capture.
- [x] Complete all-target local Mac build and44/44 affected CTests (470.44s;2801 QtTest results,71 new). No full170-target or Windows/Linux runtime claim.
- [x] Pass official EPUBCheck5.4.0 on80 packages with zero findings and40 exact native reopen pairs;independently inspect240 physical pages.
- [x] Preserve all336 earlier context/group/master/small-cap packages and2530 resources after OPF modification timestamps only.
- [x] Review scoped diffs,GPL notices,source/binary hashes and generated checklist consistency;preserve stable IDs,statuses and personal-review storage.

Still open:cross-master instance links,zero-paint reference semantics,partial-import topology and wider semantics,reader,complex-script,performance and platform acceptance. Stale/unplaced hosts require native layout refresh;they are not silently guessed. No VoiceOver/TTS,Books/Thorium,reader/system settings,real documents,GitHub,commits,releases or installed main app changes.

Evidence:[epub-fixed-cross-page-hosts-2026-12-07.json](epub-fixed-cross-page-hosts-2026-12-07.json). Changes remain local;source/binary pins and suggested future commit boundaries are in that record.

### E118 — zero-paint linked-story references (2026-12-08)

This bounded slice is verified. X03-01/P7-X03 and Phase7 remain incomplete.

- [x] Reproduce a valid linked-table order failure:OTHER incorrectly precedes FLOW when its first linked cell has no ink.
- [x] Carry explicit transient frame-call traces through native source-position object fragments,reviewed groups and logical table cells,without adding hidden text,dummy SVGs or paint stamps.
- [x] Preserve once-only linked flow,host before/object/after order and all original native paint through empty heads/tails and fully empty chains.
- [x] Verify32 normal/master × native171/compatibility170 rows across8 geometries,including two anchored calls,group captions and independent cells.
- [x] Assert native source ranges,known authored text/order,exact per-SVG invariance,full native reopening,Undo/Redo and read-only dirty-state behavior.
- [x] Complete all-target local Mac build and45/45 affected CTests (466.70s;2835 QtTest results,34 new). No full171-target or other-platform runtime claim.
- [x] Pass official EPUBCheck5.4.0 on64 packages with zero findings;verify32 exact native pairs and128 physical pages independently.
- [x] Preserve all416 earlier proof packages/3178 resources after OPF modification timestamps only.
- [x] Review scoped source diffs,GPL prefixes,source/binary hashes and generated checklist consistency;preserve IDs,statuses and personal-review storage.

Still open:cross-master templates,partial-import topology and wider fixed-layout semantics,reader accessibility,complex-script,performance and platform acceptance. Native overset/stale layout remain blockers. This step uses no VoiceOver/TTS,Books/Thorium or reader/system changes;no real documents,GitHub,commits,releases or installed main app changes.

Evidence:[epub-fixed-empty-calls-2026-12-08.json](epub-fixed-empty-calls-2026-12-08.json). Changes remain local.

### E119 — native fixed-layout text links (2026-12-08)

This bounded native mapping slice is verified. X03-02 moves to partial;P7-X03 and Phase7 remain incomplete.

- [x] Reproduce48 valid native link cases blocked by annotation rejection,with valid unannotated native paint baselines.
- [x] Map HTTP(S),simple email and validated self/cross physical page-top GoTo annotations through the existing FixedLink model.
- [x] Keep links on visible text only;warn that empty frame area,background and border do not become PDF-style hotspots. Do not execute or contact any target.
- [x] Verify ordinary text,rotated groups,styled runs and repeated master instances with independent native folios in48 native171/compatibility170 cases.
- [x] Reject54 malformed/unsupported action,ownership,content,visibility,border and destination cases with located findings and unchanged source state.
- [x] Compare exact linked payloads through native reopening,and exact native SVG paint after clearing only output link metadata.
- [x] Complete all-target local Mac build and46/46 affected CTests (442.81s;2939 QtTest results,104 new). No full172-target or Windows/Linux runtime claim.
- [x] Pass official EPUBCheck5.4.0 on96 books/48 exact native pairs;independently check192 pages,all authored URI targets,linked body text and local page fragments.
- [x] Preserve480 earlier proof books/3626 resources after OPF modification timestamps only.
- [x] Review source diffs,GPL prefixes,binary/source hashes and checklist consistency;preserve existing IDs and personal-review storage.

Still open:selected-text/imported hyperlink metadata,image/box hotspots,arbitrary coordinates,linked/anchored/cell links,actual reader activation and focus,run languages,image alternatives and wider accessibility/platform gates. No VoiceOver/TTS,Books/Thorium,target activation,reader/system settings,real documents,GitHub,commits,releases or installed main app changes.

Evidence:[epub-fixed-native-links-2026-12-08.json](epub-fixed-native-links-2026-12-08.json). All changes remain local.

### E120 — fixed-link reader activation and keyboard investigation (2026-12-09)

This is partial reader evidence,not a completed focus/reader/Phase7 gate. No app code changed.

- [x] Import only the exact basic and rotated-group synthetic native proofs into Books9.0;preserve and recheck their source archive hashes.
- [x] Observe three clear basic-proof internal-link activations reaching page2/TARGET,including both paragraph links and a direct pointer activation. Retain earlier no-effect/transient attempts;do not call this a3/3 reliability result.
- [x] Verify Left/Right page navigation as a keyboard-delivery control,not as link-focus or backlink-restoration evidence.
- [x] Inspect rotated grouped text and its separate caption without claiming that a no-op self-page destination proves activation.
- [x] Record unsuccessful/unobservable Tab,Option-Tab and Control-F6/Tab/Return focus attempts. Keep cause unresolved.
- [x] Observe macOS Keyboard Navigation Off and leave it Off;restore Settings navigation to General. Do not invoke VoiceOver or change reader preferences.
- [x] Re-run EPUBCheck5.4.0 on both unchanged books with zero findings;check generated target fragments and source/binary pins.
- [ ] Verify keyboard link entry,visible focus,forward/reverse traversal,Return activation and focus/history return in an authorized configuration.
- [ ] Run an independent Thorium check if its temporary re-download is approved;the earlier temporary path is absent.
- [ ] Finish master/styled,reverse-page and self-page reader activation checks.

Optional approvals for temporary Keyboard Navigation with restoration and official temporary Thorium are pending. No changes were made under those requests. Existing personal-review IDs/ticks and phase counts remain unchanged;X03-02/P7-X03 stay partial. Two synthetic Books library entries/reading progress remain and may follow unchanged library sync settings under the prior synthetic-proof approval. No real user document,external link/mail action,GitHub,commit,release or installed main app change.

Evidence:[epub-fixed-link-reader-checks-2026-12-09.json](epub-fixed-link-reader-checks-2026-12-09.json). Repository changes remain local.

### E121 — authorized fixed-link keyboard checks and restoration (2026-12-09)

The bounded Thorium checks below are verified. X03-02/P7-X03 remain partial; this is not a Phase7 completion announcement. E120 is historical; its pending approval/testing items are superseded only to the extent recorded here.

- [x] Temporarily enable macOS Keyboard Navigation under explicit approval, retry Books basic-proof focus before and after reopening, and retain the unresolved focus/Return result rather than marking it passed.
- [x] Restore Keyboard Navigation to its original Off state before Thorium; recheck Off at the end and return Settings to General.
- [x] Obtain official Thorium 3.5.1 arm64 in a temporary QA folder; verify its published SHA256, disk image, code signature and normal notarized Gatekeeper acceptance. Detach the read-only disk image without force or security bypass.
- [x] Import only three unchanged synthetic internal-link proofs into the existing Thorium library, preserving all existing preferences and books.
- [x] Verify basic native-link keyboard entry, visible outline, Tab/Shift-Tab traversal and Return activation on both paragraph links to page2/TARGET, with destination HTML focus.
- [x] Verify keyboard history returns to the basic source page; history retains focus on its own button. Verify subsequent Skip to content and Tab re-entry, without claiming automatic exact source-link focus restoration.
- [x] Verify styled-master link forward/reverse traversal and Return activation to page2/TARGET with destination HTML focus.
- [x] Verify a rotated grouped master link on page2 receives visible keyboard focus and Return navigates back to page1, retaining native text/caption/folio layout.
- [x] Revalidate all four unchanged QA/source proofs with EPUBCheck5.4.0, zero findings; preserve source/binary pins, stable checklist IDs, statuses and personal-review storage.
- [ ] Resolve/qualify Books keyboard link focus and activation; no supported route was verified by these tests.
- [ ] Verify automatic exact source-link focus restoration, observable self-page activation and the broader links/readers/platform matrix. External HTTP/mail activation was intentionally not attempted.

Retained non-pass: one early batched history re-entry landed on reader navigation controls; later single-step re-entry worked. This is not an all-attempts reliability certification. No VoiceOver/TTS, reader preference changes, real user documents, source changes, GitHub updates, commits or releases. The temporary reader and three synthetic library entries/reading progress remain for reproducible local QA. No app rebuild or CTest rerun was necessary for this documentation-only slice.

Evidence:[epub-fixed-link-keyboard-checks-2026-12-09.json](epub-fixed-link-keyboard-checks-2026-12-09.json). All changes remain local.

### E122 — Books keyboard focus and exact-return controls (2026-12-09)

The investigation is recorded; the two requested focus acceptance checks are not passed. X03-02/P7-X03 and Phase7 remain incomplete.

- [x] Retry native Books keyboard entry with Control-F6/Option-Tab/Return and reverse entry, including Keyboard Navigation On; retain no-observable-focus results.
- [x] Verify rich native pointer activation reaches page2/TARGET, while the observed Books Controls > Back command remains disabled. Do not call ordinary Left page-turns history returns.
- [x] Compare a diagnostic-only plain XHTML anchor and four SVG href/tabindex variants, with distinct source/return fragments and separate focus/target indicators.
- [x] Retain the Books control traversal result with Keyboard Navigation Off and On: no usable link focus/activation through the tested routes. This is not an exhaustive Books or exporter diagnosis.
- [x] Verify the identical diagnostic in Thorium: two keyboard round trips resolve dest5/call5 with a visible fragment target, but focus stays on the page container and the next Tab reaches link1.
- [x] Distinguish authored fragment return from automatic source-link focus and reader history. Static inspection confirms the native basic proof has no authored backlink.
- [x] Restore Keyboard Navigation Off after both temporary On intervals and return Settings to General. Keep reader preferences unchanged; do not use VoiceOver/TTS.
- [x] Pass26 structural assertions and EPUBCheck5.4.0 with zero findings for the diagnostic and unchanged basic native proof; preserve all four native source hashes and E119 source/binary pins.
- [ ] Verify Books keyboard-only link focus/Return activation through a usable supported route.
- [ ] Verify automatic exact source-link keyboard-focus restoration. A page/fragment return or orange :target outline does not pass it.

No speculative tabindex/href rewrite was applied to Apscribe: the independent control does not demonstrate an exporter-specific remedy. Diagnostic controls are not native-exporter acceptance evidence. One synthetic test publication/reading progress was added to each reader under the existing approval; Books may sync it under unchanged settings. All repository changes remain local and documentation-only; no app rebuild, CTest rerun, user document, external target, GitHub update, commit or release.

Evidence:[epub-fixed-books-focus-return-2026-12-09.json](epub-fixed-books-focus-return-2026-12-09.json).

### E123 — attempted focus fix, not shipped (2026-12-09)

The requested fix is not complete. A diagnostic-only implementation was tested and rejected for production; the two focus acceptance checks remain unticked.

- [x] Test a self-contained focus helper with load/pageshow/hashchange handling, reciprocal source IDs and visible active-element/key-event telemetry. No network, storage, key interception or reader internals.
- [x] Observe Books running the helper without a repeatable keyboard link-focus route. Preserve the non-repeating page2-to-page1 transition separately from verified activation.
- [x] Test explicitly approved Full Keyboard Access (not VoiceOver): verify Off→On, use the documented Tab/Control-Tab/Space controls, and retain the ambiguous basic forward page movement.
- [x] Use an unchanged reverse-master native proof to disambiguate activation: its page2 link targets page1, but the tested keyboard sequence stays on page2 without usable focus.
- [x] Restore Full Keyboard Access Off, recheck ordinary Keyboard Navigation Off, and return Settings to General; no reader preferences changed.
- [x] Validate the prototype with EPUBCheck5.4.0 (zero findings), XML/manifest/fragment/safety assertions and source/binary/native-archive hash pins. Do not ship an unverified helper or claim a new app build.
- [ ] Verify a usable supported Books keyboard-focus/activation route and distinguish reader-host behavior from automation limitations with a manual keyboard trace.
- [ ] Implement and verify an exact source-link focus remedy in native exported output, with fallback/reader regressions—not merely page/fragment or DOM active-element evidence.

The current prototype is not an Apscribe feature. Source, staged application and production/native EPUBs remain unchanged; no unsupported reader patch, keyboard trap, VoiceOver/TTS, external target, real document, GitHub update, commit or release. Both new Books entries are synthetic and may sync under unchanged library settings. Phase7 and X03-02/P7-X03 remain incomplete; all existing statuses, IDs and personal ticks are retained.

Evidence:[epub-fixed-focus-helper-attempt-2026-12-09.json](epub-fixed-focus-helper-attempt-2026-12-09.json). All changes remain local.

### E124 — manual Books report (2026-12-13)

User-reported evidence, not a new automated run or an application fix.

- [x] Record working Tab/Control-Tab and Space page2→page1 activation for the named native reverse-master proof, with specific link focus explicitly reported No. No three-pass rate was supplied for A.
- [x] Record TestB as blocked at the menu/toolbar before EPUB content; the source5/return5 test was not reached. Its repeated result does not certify return cycles.
- [x] Retain prior automated observations with their original provenance; do not infer a universal Books restriction from the difference.
- [ ] Identify the exact TestB menu/toolbar barrier and reach content through a supported keyboard route.
- [ ] Verify specific link focus and automatic exact source-link return.
- [ ] Confirm original/restored Full Keyboard Access state; Books/macOS versions were left blank.

All prior statuses, IDs and personal-review storage remain preserved. No VoiceOver, reader/system setting, app source, document, GitHub, commit or release change was made by the assistant. Phase7 and X03-02/P7-X03 remain incomplete.

Evidence:[epub-books-manual-report-2026-12-13.json](epub-books-manual-report-2026-12-13.json).

### E125 — Safari keyboard/source-target comparison (2026-12-13)

This is a bounded diagnostic comparison, not a native EPUB or Books fix.
The earlier native packages are unavailable; these controls reconstruct the
documented link cases and the current writer's SVG/CSS pattern using synthetic
text/geometry/fonts. Safari and macOS report 27.0.1.

- [x] Record the user's clarification: both macOS menus and Books toolbar retain focus; item search finds no EPUB link. Full Keyboard Access was restored Off. E124 remains historical.
- [x] Reconstruct twelve script-free XHTML controls, validate sixty local link targets/unique IDs and prove target-ID variants preserve SVG paint, geometry and CSS.
- [x] Separate local-file access restrictions from content behavior: inline styles render, but sibling file navigation returns NSURLErrorDomain:-3001. Use loopback-only synthetic serving, without changing browser security settings.
- [x] Reach source5 using Option-Tab and complete three control round trips with exact source5 accessibility focus and immediate Return reactivation.
- [x] Reproduce the writer-style wrapper-ID target returning document focus in two cycles; immediate Return does nothing until an extra Option-Tab reaches source5.
- [x] Test the anchor-ID-only variant without tabindex: three round trips restore exact source5 accessibility focus and immediate Return activation.
- [x] Keep target outlines distinct from focus in diagnostic CSS. Observe a visible HTML destination focus outline, but do not count an unobserved SVG focus outline as passed.
- [x] Stop both loopback servers, close only the test tab/window, preserve the original Safari Start Page window and keep all work local. No VoiceOver, TTS or reader/system setting change.
- [ ] Integrate a stable source-anchor target remedy into the exporter with native regression coverage; this comparison changes no app source.
- [ ] Verify actual native EPUB keyboard activation and exact source-link return in Books and other readers.
- [ ] Verify a visible SVG keyboard-focus indicator independently of fragment targeting and accessibility focus.

The target-placement difference is a concrete candidate, not proof that Books
will behave identically. The generated anchor-plus-tabindex variant was only
structurally checked, not runtime-tested. No app build, CTest or EPUBCheck run
is claimed for this diagnostic-only slice. All stable IDs, technical statuses,
prior evidence/history and personal-review storage are preserved; X03-02 and
P7-X03 remain partial and Phase7 is not complete.

Reproduce the structural controls (new absolute output directory required):

```sh
python3 ci/epub-safari-focus-fixtures.py --output /private/tmp/apscribe-safari-new-controls
python3 ci/epub-safari-focus-fixtures.py --output /private/tmp/apscribe-safari-new-controls --verify-only
```

Evidence: [epub-safari-focus-comparison-2026-12-13.json](epub-safari-focus-comparison-2026-12-13.json).

### E126 — source-anchor writer fix and native reader checks (2026-12-13)

The writer fix is implemented locally. Books keyboard acceptance remains open;
this is not a Phase7 completion announcement.

- [x] Put linked objects' existing stable IDs on their SVG anchors, not on non-focusable outer SVG wrappers. Keep unlinked object and continuation-span IDs.
- [x] Resolve generated links to coalesced linked continuations to their shared anchor without splitting text or altering native paint, clips, transforms, stacking or font appearance.
- [x] Reproduce all sixteen new model cases before the fix; pass them afterward, including same/cross-page text, images, rectangles, clips, coalesced head/middle/tail and unlinked targets.
- [x] Pass the full 493-result writer suite, five writer/UI CTests and the 106-result native link/guard/source-anchor suite after correcting a test-helper DOM traversal mistake.
- [x] Pass all twenty broader fixed-layout regression CTests (334.03 seconds), including native pages, workflow, reading order, groups, linked contexts, anchors, master contexts/wrap and tables. These sets overlap; do not add them as twenty-seven distinct tests.
- [x] Verify 104 EPUBs with EPUBCheck5.4.0: zero findings. Check 520 XML documents, 1204 local references, 416 source anchors and 52 timestamp-only-exact native reopen pairs. Four native-text exact-return/page-top pairs retain identical SVG paint and CSS.
- [x] Use actual native-extracted text after SLA save/reopen for reader proofs. Keep untouched page-top annotation output separate from the explicitly test-authored model object destinations; no new native destination-authoring UI is claimed.
- [x] In Safari27.0.1, use Option-Tab to reach source5; complete three Return-only source5/return5 cycles with exact source5 focus restored. Immediate Return reactivates it without Tab re-entry; Shift-Option-Tab/Option-Tab traverse source4/source5.
- [x] In Books9.0, inspect both unchanged exports, verify readable pages and pointer link destinations, and attempt Tab/Option-Tab/Control-Tab/Return without changing settings. Return does not activate a usable keyboard-focused link; do not tick the keyboard acceptance checks.
- [x] Exclude the interrupted final Books pointer action. Leave that synthetic native-page-top proof open for inspection; close only the Safari QA window and preserve the original Safari window.
- [x] Complete the fresh all-target Mac build and final no-op audit. Remove only this QA build's regenerable PCH files to recover about3GiB after a disk-space failure; other files/documents remain preserved.
- [x] Stop the loopback-only proof server. Use no VoiceOver, TTS, scripts/focus helpers, system/reader setting changes, real documents, GitHub updates, commits or releases.
- [ ] Verify usable Books keyboard link entry/activation and exact source-link focus restoration in the user's unchanged configuration.
- [ ] Verify a visible SVG keyboard focus indicator separately from URL targeting and keyboard reactivation.
- [ ] Qualify broader native destination authoring, other readers/platforms and the remaining X03/Phase7 acceptance requirements separately.

The test app logged sandbox-blocked charpalette cache writes; no access was
expanded to bypass them. Homebrew deployment-floor linker warnings remain, so
this local macOS27.0.1 build is not an older-macOS or public-release qualification.
Books received two synthetic library entries; their reading progress may sync
under existing, unchanged settings and the earlier synthetic-proof approval.
No existing books were removed.

All stable checklist IDs, completion statuses, prior evidence/history and
personal-review storage are preserved. X03-02/P7-X03 remain partial; the phase
counts remain27/44, with112/133 technical entries,14/22 fixed cases and2/5 fixed
gates verified.

Evidence: [epub-source-anchor-fix-2026-12-13.json](epub-source-anchor-fix-2026-12-13.json).

### Fixed-layout vector shapes — progress note (2026-12-30)

Fixed-layout export now writes native ellipses, rounded boxes, polygons,
regular polygons, arcs, lines, polylines and spirals as SVG paths. Curves stay
curves; shapes are never turned into pictures. Fill rule, plain fill/line
opacity, caps, joins, the native miter limit, preset and custom dashes, named
compound line styles and arrowheads are kept. Text and image frames may also
have nonrectangular outlines and the same line styles.

The rows in `epub_fixed_shapes` compare the exported drawing with the native
page before and after an SLA save/reopen, for page, rotated, scaled-group,
inline and applied-master placement. A saved EPUB artwork description becomes
the accessible name; an undescribed closed shape stays decorative and gives a
warning.

Still blocked with a located message: gradients, patterns, hatches, masks,
shadows, blend modes, layer transparency, opacity on text/image frames,
zero-width hairlines and nonrectangular group/table clips. X02-02 and P7-X02
therefore remain open, and no checklist status or count changes. Apple Books
and Safari have not been checked for these shapes.
