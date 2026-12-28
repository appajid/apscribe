/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#ifndef EPUBDOCUMENT_H
#define EPUBDOCUMENT_H

#include "epubreadingorder.h"
#include "scribusapi.h"

#include <QStringList>
#include <QPointer>

class ScribusDoc;
class PageItem;
class ScPage;

namespace EpubDocument
{

// Read-only adapter. The caller provides validated publication metadata;
// this does not register an export command or alter document layout.
// Extraction uses effective saved style mappings, overlaid by per-call entries.
// Empty maps inherit saved defaults. Internal -1 entries explicitly unmap a style
// for this export; they do not clear document metadata.
struct Result
{
	EpubReadingOrder::Status status { EpubReadingOrder::Status::Empty };
	QString detail;
	EpubExport::Book book;

	bool ready() const { return status == EpubReadingOrder::Status::Ready; }
};

enum class PreflightSeverity { Error, Warning };

// Locations refer to the source document, never to reader pagination. A missing
// source is deliberately document-wide rather than an inferred page/object.
struct PreflightLocation
{
	QPointer<const PageItem> item;
	int textPosition {-1}; // Original story UTF-16 offset, when known.
	int paragraph {0};
	bool storyWide {false};
};

struct PreflightIssue
{
	PreflightSeverity severity { PreflightSeverity::Error };
	QString code;
	QString detail;
	PreflightLocation location;
};

struct PreflightReport
{
	Result extraction;
	QVector<PreflightIssue> issues;

	bool ready() const
	{
		if (!extraction.ready())
			return false;
		for (const PreflightIssue& issue : issues)
		{
			if (issue.severity == PreflightSeverity::Error)
				return false;
		}
		return true;
	}
};

struct StyleNames
{
	QStringList paragraph;
	QStringList character;
};

// Read-only conversion of one printable linked or embedded image frame. The caller
// supplies descriptive alt text and still decides its position in the book.
// PNG/JPEG pixels are retained; BMP, static GIF/WebP and single-directory TIFF
// are converted to sRGB PNG using installed codecs. Multi-directory/custom-layer
// TIFF and animated/indeterminate GIF/WebP require an explicit export copy.
// Flattened 8-bit RGB, indexed-colour and untagged grayscale PSD raw/RLE planes
// use a bounded source decoder, not an optional codec or editor cache. RGB ICC
// profiles feed the shared sRGB conversion; untagged gray levels expand to
// neutral RGB with the declared sRGB assumption. Embedded Gray ICC profiles
// use a separate LittleCMS context with relative intent and no BPC; untagged
// print dot-gain, other modes/layers and document soft proofs are not guessed.
// Indexed palettes use planar RGB entries and
// an optional declared transparent index; undefined palette entries are errors.
// Four-channel CMYK PSD requires a matching embedded ICC profile; inverted
// source planes normalize to ink samples and use an isolated sRGB CMM transform.
// Untagged CMYK never guesses a document/default print profile.
// Embedded CMYK ICC is bounded at 2 MiB; RGB/indexed/Gray retain 1 MiB.
// Gray colour-space profiles without kTRC require an explicit bounded A2B1
// lut16, one Gray input to XYZ or legacy-encoded Lab whose output curves keep
// reachable L* within0–100; other LUT/PCS/intent variants are not guessed.
// Standard parametric Gray kTRC functions0–4 use exact bounded parameters and
// reject undefined power domains; ICC-defined curve output clipping is retained.
// Flattened three-channel8bit Lab PSD uses standard D50 Lab when untagged, or
// its matching embeddable ICC transform: bounded v4 DToB1 matrix/float CLUT/
// segmented curve sets (formula0–2, sampled interiors, repeated breakpoints),
// preserving the non-empty boundary owner across empty segment runs,
// plus exact bACS/eACS pass-through placeholders (no colour-appearance model),
// then AToB1/AToB0. No selected-profile replacement or float-output clipping.
// Flattened 8-bit supported modes accept raw/RLE or one checksum-valid zlib
// stream (PSD ZIP with/without 8-bit horizontal prediction), with exact bounded
// plane length and a prediction reset at every channel scan line.
// Higher-depth raw/RLE/ZIP RGB/grayscale supports 16-bit integer and finite SDR [0,1] 32-bit
// floating samples, limited to 4 million pixels. 32-bit profiles must be
// explicitly linear; untagged 32-bit assumes linear sRGB. Precision survives
// until export-local colour conversion, then the existing 8-bit sRGB PNG
// output is used. Gray ICC conversion consumes original 16-bit/float samples
// in LittleCMS rather than an 8-bit replicated preview. 32-bit Gray requires
// an explicit identity kTRC in an XYZ input/display/output profile; untagged
// float Gray assumes linear sRGB. No HDR tone mapping or higher-depth
// Lab32/other modes are inferred. Profile-tagged16-bit CMYK retains original
// full-range ink words through TYPE_CMYK_16 colour conversion, then sRGB PNG.
// Stored PSD words are complemented once into native-endian interleaved inks.
// CMYK profiles keep the2MiB cap;untagged CMYK and32-bit CMYK are not inferred.
// Explicit rectangular-frame crops apply image offsets, scales, rotation, flips
// and image clipping paths, using sRGB PNG (untagged input assumed sRGB).
// Frame rotation, masks/effects, print colour settings and page placement are
// not reproduced. All conversion is export-local, without mutating the item.
struct ImageFrameResult
{
	EpubReadingOrder::Status status { EpubReadingOrder::Status::UnsupportedContent };
	QString detail;
	EpubExport::Block block;
	EpubExport::ImageAsset asset;
	bool cropped { false }; // True when an explicit frame crop was applied.
	bool grayscaleAssumption { false }; // Source-byte policy, independent of cached preview metadata.
	bool grayProfileConverted { false }; // A valid embedded Gray ICC was converted, not relabelled.
	bool cmykProfileConverted { false }; // Actual CMYK source bytes, independent of cached preview.
	bool labConverted { false }; // Standard/embedded-profile Lab source, not RGB relabelling.
	bool svgConverted { false }; // Original static vectors sampled sharply; logical display width stays separate.

	bool ready() const { return status == EpubReadingOrder::Status::Ready; }
};

SCRIBUS_API ImageFrameResult extractLinkedImageFrame(const PageItem* item, const QString& altText);
SCRIBUS_API ImageFrameResult extractLinkedImageFrame(const PageItem* item);

// Stored in the existing SLA object-attribute format. Empty text clears it;
// non-empty text must be valid XML and is not inferred from the file name.
SCRIBUS_API QString savedImageAltText(const PageItem* item);
// Export-only fallback: saved description, then linked basename, otherwise
// empty. Does not change SLA metadata or declare an image decorative.
SCRIBUS_API QString effectiveImageAltText(const PageItem* item);
SCRIBUS_API bool setSavedImageAltText(PageItem* item, const QString& altText);
// Empty inherits the publication; explicit BCP 47 language applies only to alt.
SCRIBUS_API QString savedImageAltLanguage(const PageItem* item);
SCRIBUS_API bool setSavedImageAltLanguage(PageItem* item, const QString& language);
// An explicit, saved accessibility choice. Decorative images require empty
// description and caption. Missing ordinary descriptions are warnings only.
SCRIBUS_API bool savedImageDecorative(const PageItem* item);
SCRIBUS_API bool setSavedImageDecorative(PageItem* item, bool decorative);
// All normal-page and registered anchored image frames, including grouped
// children, once each. This is a review list, not implicit EPUB inclusion.
SCRIBUS_API QVector<PageItem*> imageAccessibilityItems(const ScribusDoc& document);
struct ImageAccessibilityEdit
{
	QPointer<PageItem> image;
	QString description;
	bool decorative {false};
	std::optional<QString> language; // Omitted edits preserve the existing override.
};
// Validate every edit before changing any attribute. Applies one undoable
// batch, preserves captions/unrelated metadata and permits partial review.
SCRIBUS_API bool applyImageAccessibility(ScribusDoc& document,
	const QVector<ImageAccessibilityEdit>& edits, QString* error = nullptr);
// Optional visible caption, stored separately from accessibility alt text.
SCRIBUS_API QString savedImageCaption(const PageItem* item);
SCRIBUS_API bool setSavedImageCaption(PageItem* item, const QString& caption);
// Caption-only alignment: 0 left (default), 1 center, 2 right, 3 justify.
// -1 indicates malformed saved metadata and blocks export.
SCRIBUS_API int savedImageCaptionAlignment(const PageItem* item);
SCRIBUS_API bool setSavedImageCaptionAlignment(PageItem* item, int alignment);
// Relative EPUB caption text size: 0 uses the reader default; 50-200 is explicit.
// -1 indicates malformed saved metadata and blocks export.
SCRIBUS_API int savedImageCaptionSizePercent(const PageItem* item);
SCRIBUS_API bool setSavedImageCaptionSizePercent(PageItem* item, int sizePercent);
// Reflowable figure width, independent of Scribus frame geometry. Zero
// removes the override; malformed stored values fail image preflight.
SCRIBUS_API int savedImageWidthPercent(const PageItem* item);
SCRIBUS_API bool setSavedImageWidthPercent(PageItem* item, int widthPercent);
// Opt-in crop of a rectangular linked/embedded image, with supported image
// transforms. Integer source-aligned crops keep exact samples; others resample.
SCRIBUS_API bool savedUseImageFrameCrop(const PageItem* item);
SCRIBUS_API bool setSavedUseImageFrameCrop(PageItem* item, bool enabled);

// Export-only row-header tiers; zero = none, -1 = malformed saved metadata.
// Logical leading columns appear on the right in an RTL table.
SCRIBUS_API int savedTableHeaderColumns(const PageItem* item);
SCRIBUS_API bool setSavedTableHeaderColumns(PageItem* item, int columns);

// Plain rectangular vector artwork, including IDML custom-path rectangles.
SCRIBUS_API bool canRankRectangleFrame(const PageItem* item);
SCRIBUS_API ImageFrameResult extractRectangleFrame(const PageItem* item);

// Explicit, export-only conversion of closed-shape artwork (including
// ellipses/custom paths, regular polygons and arcs). Never converts text
// frames, tables, shapes containing StoryText, or whole groups.
// A shape inside a mixed text/artwork group can be converted independently.
struct ArtworkOptions
{
	bool enabled {false};
	QString description;
	bool decorative {false};
	QString language;
	int resolution {144}; // DPI, 72..600; bounded output still applies.
	int widthPercent {0}; // Auto or 1..100 of the reading area.
};
SCRIBUS_API bool canConvertArtwork(const PageItem* item);
// Missing metadata returns defaults; malformed metadata returns nullopt.
SCRIBUS_API std::optional<ArtworkOptions> savedArtworkOptions(const PageItem* item);
SCRIBUS_API bool setSavedArtworkOptions(PageItem* item, const ArtworkOptions& options);
SCRIBUS_API bool canRankArtwork(const PageItem* item);
SCRIBUS_API ImageFrameResult extractArtworkFrame(const PageItem* item);

Result extractSingleStory(const ScribusDoc& document, EpubExport::Book metadata,
	const EpubReadingOrder::ParagraphStyleMap& styles = {},
	const EpubReadingOrder::CharacterStyleMap& characterStyles = {});

// orderedStoryRoots is an explicit, immediate-use list of normal-page text
// frames that start independent chains. It must include each story once.
Result extractStories(const ScribusDoc& document, EpubExport::Book metadata,
	const QVector<const PageItem*>& orderedStoryRoots,
	const EpubReadingOrder::ParagraphStyleMap& styles = {},
	const EpubReadingOrder::CharacterStyleMap& characterStyles = {});

// Reads 1-based ranks from the story-root attributes already persisted in SLA.
SCRIBUS_API Result extractSavedOrder(const ScribusDoc& document, EpubExport::Book metadata,
	const EpubReadingOrder::ParagraphStyleMap& styles = {},
	const EpubReadingOrder::CharacterStyleMap& characterStyles = {});

// Read-only document adapter for the shared text-story/image rank sequence.
// Supported linked/embedded rasters are converted by extractLinkedImageFrame.
// Descriptions are optional, with a linked-filename fallback. Images/captions
// follow their story token without a separate rank. Custom/floating anchors
// enter the logical text flow, with an explicit loss-of-print-placement warning.
// Above-line images and basic rectangular text tables require an isolated body
// paragraph. Body-cell spans, explicit cell paragraph-to-Body mappings,
// mapped character semantics and bounded paragraph distances are retained.
// Multiple column-header tiers have explicit header/data-cell associations.
// Anchored groups in isolated body paragraphs expand to a bounded sequence of
// supported text/image/rectangle/table members, with local ranks or an explicit
// natural-order warning. Cross-scope references, masks/effects and unsupported
// members block export rather than losing content. Appearance opt-in also retains
// solid table/cell fills, padding, vertical alignment and native-resolved single
// solid/dashed/dotted borders as bounded CSS. Compound and dash-dot/custom-pen
// strokes and merged-side runs that align to full semantic cell sides use
// decorative vectors, without flattening text or approximating print row heights.
// Interleaved nonuniform spans without whole-side coverage still fail clearly;
// per-cell dash phase/corner joins and print dimensions/effects are not preserved.
// Supported paragraph shading follows reader text boxes (including cell/note
// paragraphs). Shaded isolated promoted blocks use semantic outer containers.
// Solid rectangular/rounded text-frame fills, single-line borders, opacity and
// insets use nested semantic containers; print columns/position are not retained.
// Uniform linked frames share one box. Differing appearances follow current
// laid-out text ranges as reader-width fragments without splitting paragraph,
// heading or list semantics; stale layout fails read-only with a located error.
// Gradients/masks/complex artwork require
// separately implemented explicit conversion; text is never implicitly flattened.
// Appearance opt-in retains ordinary drop caps as CSS first-letter/initial-letter
// initials with a relative float fallback, preserving text/runs. Effect indents/styles, list combinations
// and drop-cap paragraphs containing anchors need separate mapping.
SCRIBUS_API Result extractMixedSavedOrder(const ScribusDoc& document, EpubExport::Book metadata,
	const EpubReadingOrder::ParagraphStyleMap& styles = {},
	const EpubReadingOrder::CharacterStyleMap& characterStyles = {});

// Independent metadata, destination, rank, and image checks accompany the
// extractor's document error. Read-only probes may omit destination checks;
// entirely empty metadata omits publication-field checks.
SCRIBUS_API PreflightReport preflightMixedSavedOrder(const ScribusDoc& document,
	EpubExport::Book metadata = {}, const QString& outputPath = {}, bool validateDestination = false,
	const EpubReadingOrder::ParagraphStyleMap& styles = {},
	const EpubReadingOrder::CharacterStyleMap& characterStyles = {});

// Separate, read-only fixed-page snapshot: laid-out text, native image crops,
// anchored images and nested groups with affine rectangular ancestor clips.
// Static applied-master artwork/text repeats per physical page without moving
// source items. Supported page fields/running headers/non-inline master images
// use isolated native per-page snapshots, never a stale shared master layout.
// Other native objects/effects produce located errors, never invisible omissions
// or rasterized text. Group clips remain vector clips around live content.
// Metadata supplies explicit font snapshots/substitution consent; pages/images
// must be empty because the adapter owns document extraction.
struct FixedLayoutResult
{
	EpubExport::FixedLayoutBook book;
	QVector<PreflightIssue> issues;
	bool ready() const
	{
		return !book.pages.isEmpty() && std::none_of(issues.cbegin(), issues.cend(), [](const auto& issue) {
			return issue.severity == PreflightSeverity::Error;
		});
	}
};
SCRIBUS_API FixedLayoutResult extractFixedLayout(const ScribusDoc& document, EpubExport::FixedLayoutBook metadata);

// Read-only defaults: document publisher/comments/rights/subject, without
// treating rights text as a verified license or inferring subject keywords.
SCRIBUS_API EpubExport::PublicationDetails publicationDetails(const ScribusDoc& document);

// Named styles actually referenced by printable text-story roots, in a
// stable display order. No EPUB semantics are inferred from the names.
SCRIBUS_API StyleNames usedStyleNames(const ScribusDoc& document, bool includeExcluded = false);

// Effective inherited mappings on named document styles. Invalid/unmapped
// values are omitted, so used styles still fail preflight rather than defaulting.
SCRIBUS_API EpubReadingOrder::ParagraphStyleMap savedParagraphStyleMappings(const ScribusDoc& document);
SCRIBUS_API EpubReadingOrder::CharacterStyleMap savedCharacterStyleMappings(const ScribusDoc& document);

// Fixed Scribus leading is deliberately not forced onto reflowable reader text.
// Returns a concise warning when any printable text story uses it.
SCRIBUS_API QStringList lineSpacingWarnings(const ScribusDoc& document);

// Zero removes the rank; positive ranks are stored on text-chain roots or
// independent printable image frames. This preserves unrelated attributes.
SCRIBUS_API int savedOrder(const PageItem* root);
// Independent fixed-layout ranks; master ranks are scoped to physical page IDs.
struct FixedPageOrder
{
	QVector<PageItem*> items;
	// One row per atomic story/root unit; flattening units yields items.
	QVector<QVector<PageItem*>> units;
	QString problem;
	bool custom {false};
	bool validSavedOrder {false};
	bool ready() const { return problem.isEmpty(); }
};
SCRIBUS_API int savedFixedPageOrder(const PageItem* item);
SCRIBUS_API int savedFixedPageOrderForPage(const PageItem* item,const ScPage* page);
SCRIBUS_API FixedPageOrder fixedPageOrder(const ScribusDoc& document,int pageIndex);
// Empty order clears only fixed ranks, including stale/non-printing roots.
SCRIBUS_API bool assignFixedPageOrder(ScribusDoc& document,int pageIndex,const QVector<PageItem*>& order);
// Immediate group members, identified persistently without changing paint order.
// Master group sequences are scoped to the physical page; normal groups follow
// their source object, including when referenced by a linked page story.
struct FixedGroupOrder : FixedPageOrder { bool master {false}; };
SCRIBUS_API QVector<PageItem*> fixedPageGroups(const ScribusDoc& document,int pageIndex);
SCRIBUS_API FixedGroupOrder fixedGroupOrder(const ScribusDoc& document,int pageIndex,const PageItem* group);
SCRIBUS_API bool assignFixedGroupOrder(ScribusDoc& document,int pageIndex,PageItem* group,const QVector<PageItem*>& order);

// Page-local semantic leaves across structural groups. Linked frames form one
// indivisible source-flow unit; anchors/tables remain inside their owning leaf.
// An explicit order supersedes page/group DOM ranks, never native paint order.
struct FixedStoryOrder : FixedPageOrder {};
SCRIBUS_API FixedStoryOrder fixedStoryOrder(const ScribusDoc& document,int pageIndex);
SCRIBUS_API bool assignFixedStoryOrder(ScribusDoc& document,int pageIndex,const QVector<PageItem*>& order);
bool canRankStoryRoot(const PageItem* root);
SCRIBUS_API bool canRankImageFrame(const PageItem* item);
SCRIBUS_API bool setSavedOrder(PageItem* root, int rank);

// The legacy text-only assignment must not renumber stories while image ranks
// are present.
bool hasRankedImageOrder(const ScribusDoc& document);

// List eligible normal-page chain roots and atomically validate a complete
// reordered list before writing ranks. Unrelated object attributes survive.
QVector<PageItem*> storyRoots(ScribusDoc& document);
bool assignSavedOrder(ScribusDoc& document, const QVector<PageItem*>& orderedRoots);

// Lists rankable text-chain roots and independent images. Assignment verifies
// the exact current set before changing any rank, then writes one shared
// contiguous sequence while preserving unrelated object attributes.
SCRIBUS_API QVector<PageItem*> rankableItems(const ScribusDoc& document);
bool assignMixedSavedOrder(ScribusDoc& document, const QVector<PageItem*>& orderedItems);

// Group-local order, separate from the publication's story ranks. Empty order
// clears leaf ranks and restores natural member order. Does not ungroup items.
SCRIBUS_API PageItem* anchoredGroupFor(const PageItem* item);
SCRIBUS_API QVector<PageItem*> anchoredGroupItems(const PageItem* group);
SCRIBUS_API bool assignAnchoredGroupOrder(PageItem* group, const QVector<PageItem*>& orderedItems);

// Explicit EPUB-only omission, independent of print visibility. Missing or
// Boolean false means included; malformed metadata is -1, true is excluded (1).
SCRIBUS_API int savedExclusion(const PageItem* item);
// Whole story roots and independent printable page leaves, including artwork
// and grouped children. Not groups, master items, notes or individual anchors.
SCRIBUS_API QVector<PageItem*> publicationItems(const ScribusDoc& document);
// Every current publication unit must occur exactly once in one list. Included
// rankable units receive contiguous ranks; all other unit ranks are cleared.
// Inclusion and order are saved together as one undoable document edit.
SCRIBUS_API bool assignPublication(ScribusDoc& document, const QVector<PageItem*>& included,
	const QVector<PageItem*>& excluded);

} // namespace EpubDocument

#endif
