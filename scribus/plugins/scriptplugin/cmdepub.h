/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#ifndef CMDEPUB_H
#define CMDEPUB_H

#include "cmdvar.h"

PyDoc_STRVAR(scribus_setepubstylemappings__doc__,
QT_TR_NOOP("setEpubStyleMappings(paragraphStyles, characterStyles) -> None\n\
\n\
Atomically save export semantics on existing named document styles. Paragraph\n\
values are 0 (body) or 1-6 (heading); character values are 'plain', 'emphasis' or 'strong'.\n\
Plain adds no semantic emphasis. Supported visual CSS and font embedding are separate export options.\n\
None explicitly clears a mapping, including inherited semantics. Unlisted styles\n\
are unchanged. Invalid input changes nothing. This undoable operation marks the\n\
document changed; save it to persist mappings in SLA. Print formatting is unchanged.\n\
"));
PyObject* scribus_setepubstylemappings(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_getepubstylemappings__doc__,
QT_TR_NOOP("getEpubStyleMappings() -> dict\n\
\n\
Return effective saved paragraphStyles and characterStyles dictionaries, including\n\
inherited semantics. Invalid/unmapped styles are omitted. EPUB preflight/export\n\
use these defaults; explicit per-call dictionary entries override them without\n\
changing the document. Empty dictionaries do not clear saved mappings.\n\
"));
PyObject* scribus_getepubstylemappings(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_epubreadingorderpreflight__doc__,
QT_TR_NOOP("epubReadingOrderPreflight([paragraphStyles, characterStyles, chapterSplitLevel, cover]) -> dict\n\
\n\
Read the current document's saved EPUB story order without changing it.\n\
paragraphStyles maps named styles to 0 (paragraph) or 1-6 (heading level).\n\
characterStyles maps named styles to 'plain', 'emphasis' or 'strong'. Saved document\n\
mappings provide defaults; per-call entries override them. Unmapped named\n\
styles and unsupported list/drop-cap variants fail explicitly.\n\
Returns status, detail,\n\
ordered paragraphs, matching headingLevels, inlineRuns, blockKinds, and\n\
listStarts, listStartNumbers (zero except at ordered-list starts), and\n\
listTypes ('1', 'i', 'I', 'a', or 'A' at ordered-list starts; empty otherwise),\n\
listLevels (zero-based) and bulletSymbols (empty for reader-standard bullets\n\
or non-bullet paragraphs). Standard and single Unicode punctuation/symbol\n\
bullets and local decimal/Roman/A-Z lists can nest up to eight levels.\n\
Roman values must remain within 1-3999 and alphabetic values within 1-26.\n\
Multi-character/font-specific bullets, non-local counters and drop caps fail.\n\
This does not check full visual styling, images, accessibility, or complete\n\
EPUB export readiness.\n\
chapterSplitLevel defaults to 1; 0 keeps one content file and 1-6 split at headings\n\
through that level. Returns chapterSplitLevel and chapters (fileName, title,\n\
firstBlock, blockCount). This is a content-file plan, not reader pagination.\n\
cover optionally supplies {'path': absolute PNG/JPEG path, 'altText': description};\n\
None/omitted means no cover. Invalid cover options/files raise TypeError/ValueError.\n\
The returned cover summary is separate from chapters and does not alter body order.\n\
"));

PyObject* scribus_epubreadingorderpreflight(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_epubmixedreadingorderpreflight__doc__,
QT_TR_NOOP("epubMixedReadingOrderPreflight([paragraphStyles, characterStyles, preserveTextAppearance, publicationDetails, chapterSplitLevel, cover, fonts]) -> dict\n\
\n\
Read whole text stories, linked/embedded raster images and plain vector rectangles.\n\
Natural page order is used when all ranks are unset; complete saved ranks override it.\n\
Floating image/rectangle/table content follows its text anchor, with a warning\n\
that print coordinates, overlap and text wrap are not reproduced.\n\
Returns status, detail, ordered blockKinds and texts (image text is alt text),\n\
imageIndices (-1 for text), imageMediaTypes, imageFidelityWarnings, structured\n\
issues, and usedParagraphStyles/usedCharacterStyles. Each fidelity warning\n\
identifies a frame and settings omitted from reflowable output.\n\
Named style mappings use\n\
the same rules as epubReadingOrderPreflight. This does not write an EPUB or\n\
preserve general image-frame transforms, page layout, or colour management;\n\
explicit transformed rectangular-frame crops are reported when applied.\n\
preserveTextAppearance defaults to False. True also retains solid table/cell fills,\n\
padding, vertical alignment and resolved single solid/dashed/dotted borders, and validates text CSS\n\
values, retains supported paragraph shading and drop caps, and reports appearance limitations.\n\
Shading uses reader paragraph backgrounds, not print-column geometry or text-frame fills.\n\
Fonts are not embedded by default.\n\
publicationDetails optionally overrides publisher, description, rights and subject\n\
using a string dict. Omitted keys inherit Document Information; empty strings clear fields.\n\
Invalid inherited publication details return invalid-input and structured errors.\n\
Supported variable text is snapshotted as current text, not live EPUB fields.\n\
Saved document style mappings provide defaults; per-call entries override them.\n\
chapterSplitLevel defaults to 1; 0 keeps one content file and 1-6 split through\n\
that heading level. Returns chapterSplitLevel and chapters with fileName, title,\n\
firstBlock and blockCount; endnotes may add a separate notes file.\n\
cover optionally supplies {'path': absolute PNG/JPEG path, 'altText': description};\n\
None/omitted means no cover. Invalid cover options/files raise TypeError/ValueError.\n\
A valid cover adds a cover summary and fidelity warning, without excluding artwork.\n\
fonts is None/omitted or a list/tuple of dictionaries with exactly: path (absolute\n\
string), family (exact internal Unicode name), bold (bool), italic (bool),\n\
licenceConfirmed (bool, must be True for this distribution). Nonempty fonts\n\
requires preserveTextAppearance=True. All descriptions/consents are checked before\n\
any font is read. Unsupported/restricted/mismatched files or invalid options raise\n\
TypeError/ValueError; invalid publication bindings return a font-assets issue.\n\
Returns fontFaces (family, bold, italic, embedded) for included CSS text and\n\
fontAssets (family, bold, italic, fileName, mediaType, byteSize), never raw bytes\n\
or source paths. These are plans, not confirmation of a written file or glyph\n\
coverage. No font lookup/installation, subsetting or obfuscation is performed.\n\
Only eligible standalone static TTF/OTF 400/700 normal/italic faces are supported,\n\
up to 32 MiB each, 32 assets and 128 MiB total. Technical flags do not grant a licence.\n\
Each call reads a fresh full-file snapshot including metadata; no permission is\n\
remembered. Glyph coverage and Indic/RTL rendering need reader verification.\n\
With selected fonts, issues may include non-blocking font-missing-glyphs,\n\
font-reader-fallback and font-coverage-incomplete warnings from bounded Unicode\n\
character-map inspection. No warning is not a shaping/complete-coverage certificate.\n\
font-sequence-review, font-variation-mapping and font-variation-context are also\n\
advisory: font-declared run-local mappings are not reader/rendering certification,\n\
and style-boundary context is not labelled an invalid sequence.\n\
Optional arguments also accept their documented names as keywords.\n\
"));

PyObject* scribus_epubmixedreadingorderpreflight(PyObject* self, PyObject* args, PyObject* kw);

PyDoc_STRVAR(scribus_epubimageframepreflight__doc__,
QT_TR_NOOP("epubImageFramePreflight(frameName, [altText]) -> dict\n\
\n\
Read and validate one linked/embedded image frame without changing the document.\n\
PNG/JPEG are retained; BMP, static GIF/WebP and single-image TIFF convert to sRGB PNG.\n\
TIFF directory/layer selections and animation require an explicit export copy.\n\
Omitting altText uses the saved description, then the linked filename. Returns status,\n\
detail, mediaType, byteSize, readingOrder, decorative, widthPercent,\n\
frameCropApplied, optional caption, captionAlignment, and captionSizePercent.\n\
Descriptions are optional; malformed text is still rejected. This does\n\
not establish mixed text/image reading order, preserve general frame or colour\n\
transforms, or export the image; explicit rectangular-frame image crops support\n\
offsets, scaling, flips, image rotation and image clips, encoded as sRGB PNG.\n\
Untagged sources are assumed sRGB. Frame rotation, masks and effects are rejected.\n\
"));

PyObject* scribus_epubimageframepreflight(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_setepubartworkoptions__doc__,
QT_TR_NOOP("setEpubArtworkOptions(itemName, options) -> None\n\
Explicit export-only closed-shape conversion. options is a dict with enabled\n\
(bool), description (str), decorative (bool), language (str), resolution\n\
(72-600 DPI) and widthPercent (0=Auto, or 1-100). Omitted fields retain saved\n\
values. Text, tables, image frames and whole groups are never converted.\n\
A shape within a mixed group can be converted independently. Unsupported\n\
patterns/effects remain preflight errors, never automatic fallbacks.\n\
Native artwork, grouping and print output are unchanged. Settings persist in\n\
SLA and are undoable as one atomic metadata edit. Decorative requires empty\n\
description/language. Disabling retains descriptions and export settings.\n\
"));
PyObject* scribus_setepubartworkoptions(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_epubartworkpreflight__doc__,
QT_TR_NOOP("epubArtworkPreflight(itemName) -> dict\n\
Read-only bounded conversion check. Returns status, detail, settings,\n\
mediaType, byteSize, pixelWidth and pixelHeight. No image or EPUB is written.\n\
Explicitly enabled closed shapes use sRGB PNG; text remains semantic.\n\
"));
PyObject* scribus_epubartworkpreflight(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_setepubimagealttext__doc__,
QT_TR_NOOP("setEpubImageAltText(frameName, altText) -> None\n\
\n\
Save an EPUB image description on a normal-page image frame. An empty string\n\
clears it. This does not change the image link or its visible caption.\n\
"));

PyObject* scribus_setepubimagealttext(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_setepubimagealtlanguage__doc__,
QT_TR_NOOP("setEpubImageAltLanguage(frameName, language) -> None\n\
Save an explicit BCP 47 language tag for an image description (te, ar, en-US).\n\
Empty clears the override and inherits the publication language. It does not\n\
translate the description or relabel the surrounding text or caption.\n\
"));
PyObject* scribus_setepubimagealtlanguage(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_setepubimagedecorative__doc__,
QT_TR_NOOP("setEpubImageDecorative(frameName, decorative) -> None\n\
\n\
Save an explicit decorative-image flag. Clear the EPUB image description and\n\
visible caption first. Decorative images export with empty alt text and a\n\
presentation role; other images use a linked filename if no description is saved.\n\
"));

PyObject* scribus_setepubimagedecorative(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_setepubimagecaption__doc__,
QT_TR_NOOP("setEpubImageCaption(frameName, caption) -> None\n\
\n\
Save an optional visible EPUB figure caption on a normal-page image frame.\n\
Pass an empty string to clear it. Captions are separate from optional alt text;\n\
decorative images cannot have captions.\n\
"));

PyObject* scribus_setepubimagecaption(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_setepubimagecaptionalignment__doc__,
QT_TR_NOOP("setEpubImageCaptionAlignment(frameName, alignment) -> None\n\
\n\
Align a saved visible EPUB caption without moving its image. alignment is\n\
one of 'left', 'center', 'right', or 'justify'. Left is the default. The image\n\
must already have a caption; clearing that caption also clears this override.\n\
"));

PyObject* scribus_setepubimagecaptionalignment(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_setepubimagecaptionsizepercent__doc__,
QT_TR_NOOP("setEpubImageCaptionSizePercent(frameName, sizePercent) -> None\n\
\n\
Set a visible EPUB caption's size relative to reader text. Use 50-200 percent,\n\
or 0 to restore the reader default. A saved caption is required. Clearing the\n\
caption also clears this override; Scribus print typography is unchanged.\n\
"));

PyObject* scribus_setepubimagecaptionsizepercent(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_setepubimagewidthpercent__doc__,
QT_TR_NOOP("setEpubImageWidthPercent(frameName, widthPercent) -> None\n\
\n\
Set a reflowable EPUB figure width from 1 to 100 percent of the reading area.\n\
Zero clears the override and keeps the reader default. This does not reproduce\n\
the Scribus image frame crop, rotation, effects, or colour management.\n\
"));

PyObject* scribus_setepubimagewidthpercent(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_setepubuseimageframecrop__doc__,
QT_TR_NOOP("setEpubUseImageFrameCrop(frameName, enabled) -> None\n\
\n\
Opt in to a rectangular-frame crop from a supported linked or embedded raster.\n\
Image offsets, scaling, rotation, flips and image clips are rendered to sRGB PNG;\n\
fractional transforms resample, uncovered areas are transparent. Untagged input\n\
is assumed sRGB. Frame rotation, masks and effects require an export image.\n\
Disabling keeps PNG/JPEG bytes or BMP/static GIF/WebP/single-image TIFF converted to PNG.\n\
"));

PyObject* scribus_setepubuseimageframecrop(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_setepubimagereadingorder__doc__,
QT_TR_NOOP("setEpubImageReadingOrder(frameName, rank) -> None\n\
\n\
Store a 1-based EPUB rank on a printable normal-page image frame.\n\
Zero clears the rank. With no saved ranks, natural page order is used. Custom\n\
ranks must be complete, unique and contiguous across stories, images and rectangles.\n\
"));

PyObject* scribus_setepubimagereadingorder(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_setepubgroupreadingorder__doc__,
QT_TR_NOOP("setEpubGroupReadingOrder(groupName, memberNames) -> None\n\
\n\
Save a complete, unique order of included leaf members within an anchored group.\n\
Linked text chains count once at their root. This order is local to the group\n\
and does not change page positions, native grouping or global story ranks.\n\
Pass an empty list to clear member ranks and restore natural member order.\n\
Invalid/missing/duplicate/foreign members are rejected before any edit.\n\
"));
PyObject* scribus_setepubgroupreadingorder(PyObject* self, PyObject* args);

PyDoc_STRVAR(scribus_exportepubtextonly__doc__,
QT_TR_NOOP("exportEpubTextOnly(outputPath, identifier, title, language, [paragraphStyles, characterStyles, author, preserveTextAppearance, publicationDetails, chapterSplitLevel, cover, fonts]) -> dict\n\
\n\
Write a limited reflowable EPUB from the current document's saved text-story order.\n\
outputPath must be absolute and must not already exist. Metadata is explicit;\n\
paragraphStyles and characterStyles use epubReadingOrderPreflight mappings.\n\
Returns status ('exported' on success) and detail. Unsupported content is\n\
rejected before writing. This text-only API does not preserve full visual\n\
styling or linked assets and is not a general-purpose EPUB export command.\n\
preserveTextAppearance defaults to False. True includes supported text CSS,\n\
without a guarantee of reader/print typography parity. Fonts are not embedded by default.\n\
publicationDetails is an optional string dict: publisher, description, rights, subject.\n\
Defaults use Document Information (comments become description); omitted keys inherit,\n\
empty strings clear fields for this export. Source metadata is never changed.\n\
User variables, document title/author and legacy variable text are frozen as\n\
current text; print-page fields and running headers remain unsupported.\n\
Saved document style mappings provide defaults; per-call entries override them.\n\
chapterSplitLevel defaults to 1; 0 keeps one content file and 1-6 split through\n\
that heading level. This export-only choice is not saved in the source document.\n\
cover optionally supplies {'path': absolute PNG/JPEG path, 'altText': description};\n\
None/omitted means no cover. The image is separate from the text-only body and\n\
included as original bytes/metadata. Invalid options/files raise TypeError/ValueError.\n\
fonts uses the explicit per-call file/face/permission dictionaries documented by\n\
epubMixedReadingOrderPreflight and requires preserveTextAppearance=True. Used-face\n\
validation also applies to this text-only extraction; unrelated assets are rejected\n\
as invalid-input before writing. Successful font exports add fontFaces/fontAssets\n\
summaries; default/no-font result dictionaries keep their existing shape.\n\
Font snapshots and permission are never saved in the source document. Preflight\n\
does not cache bytes for later export: this call reads and validates them again.\n\
Required/optional arguments accept their documented names as keywords; existing\n\
positional calls keep their order. Reader and real-font verification remain required.\n\
"));

PyObject* scribus_exportepubtextonly(PyObject* self, PyObject* args, PyObject* kw);

PyDoc_STRVAR(scribus_exportepubtextandimages__doc__,
QT_TR_NOOP("exportEpubTextAndImages(outputPath, identifier, title, language, [paragraphStyles, characterStyles, author, preserveTextAppearance, publicationDetails, chapterSplitLevel, cover, fonts]) -> dict\n\
\n\
Write a limited reflowable EPUB from complete text stories, linked/embedded raster\n\
images and plain vector rectangles. Descriptions and captions are optional.\n\
Natural page order is the default when no custom ranks are saved.\n\
The output path must be\n\
absolute and new. Unsupported content is rejected before writing. Images\n\
use PNG/JPEG bytes, or BMP/static GIF/WebP/single-image TIFF converted to PNG, unless a frame\n\
crop is selected. Crops include image transforms and are encoded as sRGB PNG.\n\
Untagged sources are assumed sRGB; fractional transforms are resampled.\n\
Page placement, effects, and colour adjustments are not reproduced. This is\n\
not a general EPUB export. preserveTextAppearance defaults to False; True adds\n\
supported text CSS, paragraph shading and drop caps and solid table/cell fills, padding and vertical alignment,\n\
plus native-resolved single solid/dashed/dotted table borders, not compound/segmented\n\
merged borders or print dimensions. Fonts are not embedded by default. Reader substitution/overrides and\n\
print-colour/typography differences remain possible.\n\
publicationDetails optionally overrides publisher, description, rights and subject\n\
using a string dict. Defaults use Document Information, with comments as description.\n\
Omitted keys inherit and empty strings clear fields without changing the source.\n\
Supported variable text is frozen as current text, not live EPUB fields.\n\
Saved document style mappings provide defaults; per-call entries override them.\n\
chapterSplitLevel defaults to 1; 0 keeps one content file and 1-6 split through\n\
that heading level. This export-only choice is not saved in the source document.\n\
cover optionally supplies {'path': absolute PNG/JPEG path, 'altText': description};\n\
None/omitted means no cover. Original bytes/metadata are preserved, without\n\
excluding existing artwork. Invalid options/files raise TypeError/ValueError.\n\
fonts uses the explicit per-call file/face/permission dictionaries documented by\n\
epubMixedReadingOrderPreflight and requires preserveTextAppearance=True. Unused\n\
assets or duplicate payloads return invalid-input before writing; duplicate option\n\
bindings raise ValueError before reading. Successful\n\
font exports add fontFaces/fontAssets summaries, not source paths or raw bytes.\n\
Default/no-font calls retain their result shape. Each call re-reads full original\n\
font snapshots; nothing is installed, subsetted or remembered in the document.\n\
Preflight is not a cache for export. Use documented argument names as keywords\n\
or keep existing positional order; fonts is the new final optional argument.\n\
"));

PyObject* scribus_exportepubtextandimages(PyObject* self, PyObject* args, PyObject* kw);

#endif
