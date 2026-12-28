/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#ifndef EPUBREADINGORDER_H
#define EPUBREADINGORDER_H

#include "epubexport.h"

#include <QHash>

namespace EpubReadingOrder
{

struct InlineImage
{
	EpubExport::ImageAsset asset;
	QString altText;
	bool decorative { false };
	int widthPercent { 0 };
	QString caption;
	EpubExport::TextAlignment captionAlignment { EpubExport::TextAlignment::Left };
	int captionSizePercent { 0 };
	bool aboveLine { false }; // Promoted in body prose; own-line phrasing image inside an intact heading.
	QString altLanguage;
};

// A group enters the body as a validated, self-contained sequence, never a
// screenshot or raw markup. Its image indices are local until insertion.
struct AnchoredGroup
{
	QVector<EpubExport::Block> blocks;
	QVector<EpubExport::ImageAsset> images;
	QVector<EpubExport::Note> notes;
};

struct FramePaintRange
{
	int start {0}, end {0}; // Half-open UTF-16 range in expanded rootText; grapheme boundaries only.
	QSharedPointer<const EpubExport::TextContainer> box; // Null explicitly retains reader-default appearance.
};

// A frame is a view of a story, not a separate copy of its text. The story
// belongs to the chain root; links provide the only inferred reading order.
struct Frame
{
	int id { -1 };
	int previousId { -1 };
	int nextId { -1 };
	QString rootText;
	bool unsupportedContent { false };
	int savedOrder { -1 }; // -1 = unset; other non-positive values are invalid.
	QVector<QString> paragraphStyleNames; // One name per paragraph; empty name = default body.
	QString unsupportedDetail;
	QVector<QString> characterStyleNames; // One name per UTF-16 unit in rootText.
	QVector<bool> bulletParagraphs; // One flag per paragraph; standard or explicit Unicode-symbol bullets.
	QVector<int> orderedParagraphStarts; // Positive start for local numbered lists; zero otherwise.
	QVector<EpubExport::OrderedStyle> orderedParagraphStyles; // One style per paragraph when present.
	QVector<EpubExport::TextDirection> paragraphDirections; // One base direction per paragraph when present.
	QVector<EpubExport::TextAlignment> paragraphAlignments; // One supported physical alignment per paragraph.
	QVector<int> bulletParagraphLevels; // Legacy name: depth for bullets AND ordered items (0..7).
	QVector<EpubExport::ParagraphMetrics> paragraphMetrics; // One resolved Scribus style per paragraph.
	QHash<int, InlineImage> inlineImages; // UTF-16 offsets of U+FFFC tokens in rootText, not ranked units.
	QHash<int, EpubExport::TableData> anchoredTables; // Body-paragraph tokens, not separate ranks.
	QVector<EpubExport::TextPosition> characterPositions; // One resolved position per UTF-16 unit, when present.
	QVector<EpubExport::TextAppearance> characterAppearances; // Optional, same UTF-16 indexing.
	QVector<QString> nativeListLabels; // Optional generated labels, one per paragraph.
	bool allowListMetrics {false}; // Opt-in authored list CSS, not native print layout.
	QString externalLink; // Whole standalone text frame; never inferred from visible URLs.
	QHash<int, QVector<QString>> anchors; // Before a UTF-16 offset, including story end; names are opaque.
	QVector<QString> characterTargets; // Optional per UTF-16 unit; reference text is already expanded.
	QHash<int, EpubExport::Note> noteCalls; // Offset of a complete expanded call label in rootText.
	QVector<QString> bulletSymbols; // Optional, one per paragraph; empty retains the reader disc.
	QHash<int, AnchoredGroup> anchoredGroups; // Body-paragraph tokens; local group order.
	QVector<QString> paragraphBackgrounds; // Optional safe resolved colour, one per paragraph.
	QVector<EpubExport::DropCap> paragraphDropCaps; // Optional, one per source paragraph.
	std::optional<EpubExport::TextContainer> container; // Root-owned semantic text-frame appearance.
	QString scopeKey; // Optional internal namespace for nested promotion boxes; never markup.
	QVector<double> paragraphLineHeights; // Optional unitless leading, one per source paragraph.
	QVector<QString> characterLanguages; // Optional authored BCP 47, one per UTF-16 unit; empty inherits.
	QVector<double> paragraphBaseFontSizes; // Optional authored point-size base, not a reader setting.
	QVector<EpubExport::Note> tableNotes; // Materialized bodies for calls inside this root's semantic tables.
	QVector<EpubExport::TextContainer> enclosingGroups; // Outer-to-inner, one compositing subtree per contiguous group.
	QVector<FramePaintRange> framePaintRanges; // Root-owned, ordered/non-overlapping actual layout ranges; no geometry inference.
	QVector<EpubExport::ListMarkerStyle> paragraphMarkerStyles; // One per source paragraph; never body-run appearance.
};

// Explicit semantic assignments: 0 = paragraph, 1-6 = heading level.
// Unknown named styles fail extraction; no style-name guessing is performed.
using ParagraphStyleMap = QHash<QString, int>;
// Plain is an explicit neutral mapping, not an unset/missing style. Typography
// remains controlled independently by the supported appearance/CSS option.
using CharacterStyleMap = QHash<QString, EpubExport::InlineKind>;

enum class Status { Ready, Empty, Ambiguous, InvalidChain, InvalidOrder, UnsupportedContent };

struct Result
{
	Status status { Status::Empty };
	QString detail;
	QVector<EpubExport::Block> blocks;
	QVector<EpubExport::ImageAsset> images;
	QVector<EpubExport::Note> notes;

	bool ready() const { return status == Status::Ready; }
};

// One image frame is one reading-order unit; its rank places it between
// complete text stories, never inside a paragraph or linked story.
struct Image
{
	int id { -1 };
	int savedOrder { -1 };
	QString altText;
	EpubExport::ImageAsset asset;
	EpubExport::TextDirection direction { EpubExport::TextDirection::Ltr };
	EpubExport::TextAlignment alignment { EpubExport::TextAlignment::Left };
	QString caption; // Optional visible caption, separate from accessibility alt text.
	bool decorative { false }; // Explicit choice; empty alt is otherwise invalid.
	int widthPercent { 0 }; // 0 = automatic; 1-100 = explicit reflowable figure width.
	EpubExport::TextAlignment captionAlignment { EpubExport::TextAlignment::Left };
	int captionSizePercent { 0 }; // 0 = reader default; 50-200 = explicit relative size.
	QString altLanguage;
	QVector<EpubExport::TextContainer> enclosingGroups;
};

enum class ContentKind { Group, TextFrame, ImageFrame, Unsupported };

// Neutral hierarchy snapshot. Node indices are local to one scan; the caller
// maps them back to document items after validation.
struct ContentNode
{
	ContentKind kind { ContentKind::Unsupported };
	bool included { true }; // false for master or non-printing subtrees.
	QVector<int> children;
};

struct ContentScan
{
	Status status { Status::Ready };
	QString detail;
	QVector<int> textFrameIndices;
	QVector<int> imageFrameIndices;
	QVector<int> unsupportedIndices;

	bool valid() const { return status == Status::Ready; }
};

// Traverses groups without using their child-list order as ebook order.
// Repeated references are visited once; cycles and bad references fail.
ContentScan scanContent(const QVector<ContentNode>& nodes, const QVector<int>& topLevelIndices);

// With multiple independent chains, orderedRootIds must contain every chain
// root exactly once. No geometric or z-order inference is made.
Result extractStories(const QVector<Frame>& frames, const QVector<int>& orderedRootIds,
	const ParagraphStyleMap& styles = {}, const CharacterStyleMap& characterStyles = {});

// Uses 1-based saved ranks on every chain root. An unranked single story is
// allowed; multi-story documents require complete, unique, contiguous ranks.
Result extractSavedOrder(const QVector<Frame>& frames, const ParagraphStyleMap& styles = {},
	const CharacterStyleMap& characterStyles = {});

// Validates a single contiguous rank sequence across text-chain roots and
// independent image frames. A sole unranked unit is allowed. Every returned
// image block indexes Result::images; callers may copy both into a Book.
Result extractMixedSavedOrder(const QVector<Frame>& frames, const QVector<Image>& images,
	const ParagraphStyleMap& styles = {}, const CharacterStyleMap& characterStyles = {},
	bool deferLinkTargets = false); // Internal fragment assembly only; final writer is always strict.

// Convenience path for documents containing exactly one linked story.
Result extractSingleStory(const QVector<Frame>& frames, const ParagraphStyleMap& styles = {},
	const CharacterStyleMap& characterStyles = {});

} // namespace EpubReadingOrder

#endif
