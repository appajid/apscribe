/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#include "epubreadingorder.h"

#include <QHash>
#include <QSet>
#include <QTextBoundaryFinder>

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>

namespace EpubReadingOrder
{
namespace
{
bool validImageAltText(const QString& value)
{
	if (value.trimmed().isEmpty())
		return false;
	for (qsizetype i = 0; i < value.size(); ++i)
	{
		const QChar ch = value.at(i);
		if (ch.isHighSurrogate())
		{
			if (i + 1 >= value.size() || !value.at(i + 1).isLowSurrogate())
				return false;
			++i;
			continue;
		}
		const ushort unit = ch.unicode();
		if (ch.isLowSurrogate() || (unit < 0x20 && unit != 0x09 && unit != 0x0a && unit != 0x0d) ||
			unit == 0xfffe || unit == 0xffff)
			return false;
	}
	return true;
}
}

ContentScan scanContent(const QVector<ContentNode>& nodes, const QVector<int>& topLevelIndices)
{
	ContentScan result;
	QSet<int> visited;
	QSet<int> active;
	std::function<bool(int)> visit = [&](int index) -> bool
	{
		if (index < 0 || index >= nodes.size())
		{
			result.status = Status::InvalidChain;
			result.detail = QStringLiteral("A group references a missing document item.");
			return false;
		}
		if (active.contains(index))
		{
			result.status = Status::InvalidChain;
			result.detail = QStringLiteral("The document item hierarchy contains a cycle.");
			return false;
		}
		if (visited.contains(index))
			return true;
		visited.insert(index);
		const ContentNode& node = nodes.at(index);
		if (!node.included)
			return true;
		if (node.kind == ContentKind::TextFrame)
			result.textFrameIndices.append(index);
		else if (node.kind == ContentKind::ImageFrame)
			result.imageFrameIndices.append(index);
		else if (node.kind == ContentKind::Unsupported)
		{
			result.status = Status::UnsupportedContent;
			result.detail = QStringLiteral("The document contains non-text content that EPUB extraction cannot preserve yet.");
			result.unsupportedIndices.append(index);
		}
		if (node.kind == ContentKind::Group)
		{
			active.insert(index);
			for (int child : node.children)
			{
				if (!visit(child))
					return false;
			}
			active.remove(index);
		}
		return true;
	};
	for (int root : topLevelIndices)
	{
		if (!visit(root))
			break;
	}
	return result;
}

static bool validGroupSnapshot(const AnchoredGroup& group)
{
	// Keep this neutral layer QtCore-only, as for ordinary inline images. The
	// writer remains responsible for decoding assets and full CSS validation.
	if (group.blocks.isEmpty() || !EpubExport::validInternalLinks(group.blocks, false) ||
		!EpubExport::validNotes(group.blocks, group.notes)) return false;
	for(const auto& note:group.notes)if(!note.blocks.isEmpty() &&
		(!EpubExport::validInternalLinks(note.blocks) || !validGroupSnapshot({note.blocks,note.images,{}})))return false;
	QVector<bool> referenced(group.images.size(), false);
	const auto validText = [](const QString& text) {
		if (!text.isValidUtf16()) return false;
		for (QChar ch : text)
			if ((ch.unicode() < 0x20 && ch != QLatin1Char('\n') && ch != QLatin1Char('\r') && ch != QLatin1Char('\t')) ||
				ch.unicode() == 0xfffe || ch.unicode() == 0xffff) return false;
		return true;
	};
	const auto imageIndex = [&](int index) {
		if (index < 0 || index >= group.images.size()) return false;
		referenced[index] = true;
		return true;
	};
	for (const auto& block : group.blocks)
	{
		using EpubExport::BlockKind;
		if (!validText(block.text) || !EpubExport::validListMarkerStyle(block.markerStyle) ||
			(!block.markerStyle.isEmpty() && block.kind!=BlockKind::BulletItem && block.kind!=BlockKind::OrderedItem) ||
			!EpubExport::validLineHeight(block.lineHeight) || !EpubExport::validBaseFontSize(block.baseFontSize) ||
			((block.kind == BlockKind::Image || block.kind == BlockKind::Table) && (block.lineHeight != 0 || block.baseFontSize != 0)) ||
			!EpubExport::validParagraphBackground(block.backgroundColor) ||
			!EpubExport::validDropCap(block.dropCap) || !EpubExport::normalizeInitialRuns(block.text,block.runs,block.dropCap) ||
			(block.dropCap.enabled() && block.kind != BlockKind::Paragraph && block.kind != BlockKind::Heading) ||
			(block.dropCap.enabled() && !EpubExport::dropCapTextPrecedesImages(block.text)) ||
			((block.kind == EpubExport::BlockKind::Image || block.kind == EpubExport::BlockKind::Table) && !block.backgroundColor.isEmpty()) ||
			(block.kind != BlockKind::Paragraph && block.kind != BlockKind::Heading && block.kind != BlockKind::BulletItem &&
			 block.kind != BlockKind::OrderedItem && block.kind != BlockKind::Image && block.kind != BlockKind::Table)) return false;
		if (block.kind == BlockKind::Image && !imageIndex(block.imageIndex)) return false;
		if (block.kind != BlockKind::Image && block.imageIndex != -1) return false;
		if (block.kind == BlockKind::Table && !EpubExport::validTable(block.table)) return false;
		QString combined;
		for (const auto& run : block.runs)
		{
			if (run.imageIndex >= 0 && !imageIndex(run.imageIndex)) return false;
			if (run.headingImageBlock && ((block.kind != BlockKind::Heading && !block.headingContinuationLevel) || run.imageIndex < 0 || run.kind != EpubExport::InlineKind::Plain)) return false;
			if (!validText(run.text) || (run.frameBox && !EpubExport::validInlineFrameBox(*run.frameBox))) return false;
			combined += run.text;
		}
		if (!block.runs.isEmpty() && combined != block.text) return false;
		if (block.runs.isEmpty() && block.kind != BlockKind::Image && block.text.contains(QChar::ObjectReplacementCharacter)) return false;
	}
	for (int i = 0; i < group.images.size(); ++i)
	{
		const auto& asset = group.images.at(i);
		if (!referenced.at(i) || !EpubExport::validImageDisplayWidth(asset) || asset.data.isEmpty() || (asset.mediaType != QLatin1String("image/png") &&
			asset.mediaType != QLatin1String("image/jpeg") && !(asset.mediaType == QLatin1String("image/svg+xml") && asset.rectangle))) return false;
	}
	return true;
}

static bool validNoteSnapshot(const EpubExport::Note& note)
{
	return EpubExport::validNote(note) && (note.blocks.isEmpty() ||
		(EpubExport::validInternalLinks(note.blocks) && validGroupSnapshot({note.blocks,note.images,{}})));
}

static Result extractStoriesImpl(const QVector<Frame>& frames, const QVector<int>& orderedRootIds,
	const ParagraphStyleMap& styles, const CharacterStyleMap& characterStyles, bool checkTargets)
{
	if (frames.isEmpty())
		return { Status::Empty, QStringLiteral("No text frames are available for EPUB reading order."), {} };

	QHash<int, const Frame*> byId;
	for (const Frame& frame : frames)
	{
		if ((!frame.scopeKey.isEmpty() && (!EpubExport::validListLabel(frame.scopeKey) || frame.scopeKey.size() > 400)))
			return {Status::UnsupportedContent, QStringLiteral("The text-container namespace is invalid."), {}};
		if (!frame.externalLink.isEmpty() && (!EpubExport::validExternalLink(frame.externalLink) ||
			frame.previousId != -1 || frame.nextId != -1 || frame.rootText.trimmed().isEmpty() ||
			frame.rootText.contains(QChar::ObjectReplacementCharacter) || !frame.anchors.isEmpty() || !frame.noteCalls.isEmpty() ||
			std::any_of(frame.characterTargets.cbegin(), frame.characterTargets.cend(), [](const QString& name) { return !name.isEmpty(); })))
			return { Status::UnsupportedContent, QStringLiteral("URI links require a safe target and a standalone, non-empty text frame without anchored objects."), {} };
		if ((frame.container && (!EpubExport::validTextContainer(*frame.container) || frame.container->role != EpubExport::ContainerRole::Box)) ||
			(frame.previousId != -1 && (frame.container || !frame.enclosingGroups.isEmpty() || !frame.framePaintRanges.isEmpty())) || frame.enclosingGroups.size() > 8 ||
			std::any_of(frame.enclosingGroups.cbegin(), frame.enclosingGroups.cend(), [](const auto& box) { return !EpubExport::validTextContainer(box) || !box.groupPaint; }))
			return {Status::UnsupportedContent, QStringLiteral("A text container must be valid and belong to its story root."), {}};
		if (!frame.framePaintRanges.isEmpty())
		{
			if (frame.container || frame.framePaintRanges.size() > 10000)
				return {Status::UnsupportedContent, QStringLiteral("Linked-frame paint ranges conflict with the story container or exceed 10000 frames."), {}};
			int end = 0;
			QTextBoundaryFinder boundaries(QTextBoundaryFinder::Grapheme, frame.rootText);
			QHash<QString, EpubExport::TextContainer> boxes;
			for (const auto& range : frame.framePaintRanges)
			{
				const auto boundary = [&](int at) { boundaries.setPosition(at); return boundaries.isAtBoundary(); };
				if (range.start < end || range.start < 0 || range.end <= range.start || range.end > frame.rootText.size() ||
					!boundary(range.start) || !boundary(range.end) || (range.box && (!EpubExport::validInlineFrameBox(*range.box) ||
						(boxes.contains(range.box->key) && !(boxes.value(range.box->key) == *range.box)))))
					return {Status::UnsupportedContent, QStringLiteral("Linked-frame appearance ranges are invalid, inconsistent or split a Unicode grapheme."), {}};
				if (range.box) boxes.insert(range.box->key, *range.box);
				end = range.end;
			}
		}
		if (frame.previousId != -1 && (!frame.inlineImages.isEmpty() || !frame.anchoredTables.isEmpty() || !frame.anchoredGroups.isEmpty() || !frame.paragraphBackgrounds.isEmpty() || !frame.paragraphDropCaps.isEmpty() || !frame.paragraphLineHeights.isEmpty() || !frame.paragraphBaseFontSizes.isEmpty() || !frame.paragraphMarkerStyles.isEmpty() ||
			!frame.anchors.isEmpty() || !frame.characterTargets.isEmpty() || !frame.characterLanguages.isEmpty() || !frame.noteCalls.isEmpty() || !frame.tableNotes.isEmpty()))
			return { Status::UnsupportedContent, QStringLiteral("Anchored content must belong to the story root."), {} };
		if (frame.id < 0 || byId.contains(frame.id) || frame.id == frame.previousId || frame.id == frame.nextId)
			return { Status::InvalidChain, QStringLiteral("The text-frame chain has invalid or duplicate links."), {} };
		byId.insert(frame.id, &frame);
	}

	QVector<const Frame*> roots;
	for (const Frame& frame : frames)
	{
		if (frame.unsupportedContent)
			return { Status::UnsupportedContent, frame.unsupportedDetail.isEmpty()
				? QStringLiteral("A text frame contains content this EPUB slice cannot preserve.")
				: frame.unsupportedDetail, {} };
		if (frame.previousId == -1)
			roots.append(&frame);
		else if (!byId.contains(frame.previousId) || byId.value(frame.previousId)->nextId != frame.id)
			return { Status::InvalidChain, QStringLiteral("A text-frame link is missing or asymmetric."), {} };
		if (frame.nextId != -1 && (!byId.contains(frame.nextId) || byId.value(frame.nextId)->previousId != frame.id))
			return { Status::InvalidChain, QStringLiteral("A text-frame link is missing or asymmetric."), {} };
	}
	if (roots.isEmpty())
		return { Status::InvalidChain, QStringLiteral("The text-frame chain has no starting frame."), {} };

	QSet<int> visited;
	for (const Frame* root : roots)
	{
		for (const Frame* frame = root; frame; frame = byId.value(frame->nextId, nullptr))
		{
			if (visited.contains(frame->id))
				return { Status::InvalidChain, QStringLiteral("The text-frame chain contains a cycle or shared frame."), {} };
			visited.insert(frame->id);
		}
	}
	if (visited.size() != frames.size())
		return { Status::InvalidChain, QStringLiteral("The text-frame chain has disconnected frames."), {} };
	if (orderedRootIds.isEmpty() && roots.size() != 1)
		return { Status::Ambiguous, QStringLiteral("Multiple independent text stories need an explicit reading order."), {} };

	QVector<const Frame*> orderedRoots;
	if (orderedRootIds.isEmpty())
		orderedRoots = roots;
	else
	{
		if (orderedRootIds.size() != roots.size())
			return { Status::InvalidOrder, QStringLiteral("The EPUB reading order must include every story once."), {} };
		QSet<int> selected;
		for (int id : orderedRootIds)
		{
			const Frame* root = byId.value(id, nullptr);
			if (!root || root->previousId != -1 || selected.contains(id))
				return { Status::InvalidOrder, QStringLiteral("The EPUB reading order contains an unknown, repeated, or non-root frame."), {} };
			selected.insert(id);
			orderedRoots.append(root);
		}
	}

	Result result { Status::Ready, {}, {} };
	for (const Frame* root : orderedRoots)
	{
		if(root->tableNotes.size()>1000)return {Status::UnsupportedContent,QStringLiteral("Table notes exceed1000materialized bodies."),{}};
		for(const auto& note:root->tableNotes)if(!validNoteSnapshot(note))return {Status::UnsupportedContent,QStringLiteral("A table note body is invalid."),{}};
		result.notes+=root->tableNotes;
		QSet<int> noteUnits;
		for (auto call = root->noteCalls.cbegin(); call != root->noteCalls.cend(); ++call)
		{
			const auto& note = call.value();
			if (!validNoteSnapshot(note) || call.key() < 0 || call.key() > root->rootText.size() - note.label.size() ||
				root->rootText.mid(call.key(), note.label.size()) != note.label)
				return {Status::UnsupportedContent, QStringLiteral("A note call has invalid position, label or body data."), {}};
			for (int unit = call.key(); unit < call.key() + note.label.size(); ++unit)
			{
				if (noteUnits.contains(unit) || (unit > call.key() && root->anchors.contains(unit)))
					return {Status::UnsupportedContent, QStringLiteral("Overlapping note calls or anchors inside call labels are unsupported."), {}};
				noteUnits.insert(unit);
			}
		}
		if (!root->characterTargets.isEmpty() && root->characterTargets.size() != root->rootText.size())
			return {Status::UnsupportedContent, QStringLiteral("Reference data does not match the extracted text."), {}};
		for (int offset = 0; offset < root->characterTargets.size(); ++offset)
			if ((offset > 0 && root->rootText.at(offset - 1).isHighSurrogate() && root->rootText.at(offset).isLowSurrogate() &&
				root->characterTargets.at(offset - 1) != root->characterTargets.at(offset)) ||
				(!root->characterTargets.at(offset).isEmpty() &&
				(!EpubExport::validInternalName(root->characterTargets.at(offset)) || root->rootText.at(offset) == QLatin1Char('\n') ||
					root->rootText.at(offset) == QChar::ObjectReplacementCharacter)))
				return {Status::UnsupportedContent, QStringLiteral("An internal reference has invalid text or target data."), {}};
		for (auto anchor = root->anchors.cbegin(); anchor != root->anchors.cend(); ++anchor)
		{
			const int offset = anchor.key();
			if (offset < 0 || offset > root->rootText.size() || anchor.value().isEmpty() ||
				(offset > 0 && offset < root->rootText.size() && root->rootText.at(offset - 1).isHighSurrogate() && root->rootText.at(offset).isLowSurrogate()))
				return {Status::UnsupportedContent, QStringLiteral("An anchor has invalid UTF-16 position data."), {}};
			for (const auto& name : anchor.value())
				if (!EpubExport::validInternalName(name))
					return {Status::UnsupportedContent, QStringLiteral("An anchor has an invalid name."), {}};
		}
		if (root->anchoredGroups.size() > 256)
			return {Status::UnsupportedContent, QStringLiteral("A story exceeds the 256 anchored-group limit."), {}};
		qsizetype groupBlocks = 0, groupBytes = 0;
		for (auto group = root->anchoredGroups.cbegin(); group != root->anchoredGroups.cend(); ++group)
		{
			groupBlocks += group->blocks.size();
			for (const auto& image : group->images) groupBytes += image.data.size();
			if (group.key() < 0 || group.key() >= root->rootText.size() ||
				root->rootText.at(group.key()) != QChar::ObjectReplacementCharacter ||
				root->inlineImages.contains(group.key()) || root->anchoredTables.contains(group.key()) ||
				groupBlocks > 10000 || groupBytes > 128 * 1024 * 1024 ||
				group->images.size() > 1000 || group->notes.size() > 1000 ||
				!validGroupSnapshot(group.value()))
				return {Status::UnsupportedContent, QStringLiteral("An anchored group has invalid position, conflicting metadata or unsupported/overlarge content."), {}};
		}
		for (auto table = root->anchoredTables.cbegin(); table != root->anchoredTables.cend(); ++table)
			if (table.key() < 0 || table.key() >= root->rootText.size() ||
				root->rootText.at(table.key()) != QChar::ObjectReplacementCharacter ||
				root->inlineImages.contains(table.key()) || !EpubExport::validTable(table.value()))
				return { Status::UnsupportedContent, QStringLiteral("An anchored table has invalid position or grid data."), {} };
		for (auto image = root->inlineImages.cbegin(); image != root->inlineImages.cend(); ++image)
		{
			const auto& value = image.value();
			if (image.key() < 0 || image.key() >= root->rootText.size() ||
				root->rootText.at(image.key()) != QChar::ObjectReplacementCharacter ||
				(!value.altText.isEmpty() && !validImageAltText(value.altText)) ||
				!EpubExport::validImageAltLanguage(value.altLanguage) ||
				(value.decorative && (!value.altText.isEmpty() || !value.caption.isEmpty())) ||
				(!value.caption.isEmpty() && !validImageAltText(value.caption)) ||
				(value.captionAlignment != EpubExport::TextAlignment::Left && value.captionAlignment != EpubExport::TextAlignment::Center &&
					value.captionAlignment != EpubExport::TextAlignment::Right && value.captionAlignment != EpubExport::TextAlignment::Justify) ||
				(value.captionSizePercent != 0 && (value.captionSizePercent < 50 || value.captionSizePercent > 200)) ||
				(value.caption.isEmpty() && (value.captionAlignment != EpubExport::TextAlignment::Left || value.captionSizePercent != 0)) ||
				value.widthPercent < 0 || value.widthPercent > 100 ||
				!EpubExport::validImageDisplayWidth(value.asset) || value.asset.data.isEmpty() || (value.asset.mediaType != QLatin1String("image/png") &&
					value.asset.mediaType != QLatin1String("image/jpeg") &&
					!(value.asset.mediaType == QLatin1String("image/svg+xml") && value.asset.rectangle)))
				return { Status::UnsupportedContent, QStringLiteral("An inline image has invalid position, description or asset data."), {} };
		}
		if (root->rootText.isEmpty() && root->anchors.isEmpty() && !root->container)
			continue;
		const QStringList paragraphs = root->rootText.split(QLatin1Char('\n'), Qt::KeepEmptyParts);
		if (!root->paragraphMarkerStyles.isEmpty() && root->paragraphMarkerStyles.size()!=paragraphs.size())
			return {Status::UnsupportedContent, QStringLiteral("Marker-style data does not match the extracted paragraphs."), {}};
		if (!root->paragraphLineHeights.isEmpty() && root->paragraphLineHeights.size() != paragraphs.size())
			return {Status::UnsupportedContent, QStringLiteral("Line-height data does not match the extracted paragraphs."), {}};
		if (!root->paragraphBaseFontSizes.isEmpty() && root->paragraphBaseFontSizes.size() != paragraphs.size())
			return {Status::UnsupportedContent, QStringLiteral("Font-size base data does not match the extracted paragraphs."), {}};
		if (!root->paragraphDropCaps.isEmpty() && root->paragraphDropCaps.size() != paragraphs.size())
			return {Status::UnsupportedContent, QStringLiteral("Drop-cap data does not match the extracted paragraphs."), {}};
		if (!root->paragraphBackgrounds.isEmpty() && root->paragraphBackgrounds.size() != paragraphs.size())
			return { Status::UnsupportedContent, QStringLiteral("Paragraph background data does not match the extracted text."), {} };
		if (!root->paragraphStyleNames.isEmpty() && root->paragraphStyleNames.size() != paragraphs.size())
			return { Status::UnsupportedContent, QStringLiteral("Paragraph style data does not match the extracted text."), {} };
		if (!root->bulletParagraphs.isEmpty() && root->bulletParagraphs.size() != paragraphs.size())
			return { Status::UnsupportedContent, QStringLiteral("List data does not match the extracted text."), {} };
		if (!root->bulletSymbols.isEmpty() && root->bulletSymbols.size() != paragraphs.size())
			return { Status::UnsupportedContent, QStringLiteral("Bullet symbols do not match the extracted paragraphs."), {} };
		if (!root->bulletParagraphLevels.isEmpty() && root->bulletParagraphLevels.size() != paragraphs.size())
			return { Status::UnsupportedContent, QStringLiteral("List-depth data does not match the extracted text."), {} };
		if (!root->orderedParagraphStarts.isEmpty() && root->orderedParagraphStarts.size() != paragraphs.size())
			return { Status::UnsupportedContent, QStringLiteral("Numbering data does not match the extracted text."), {} };
		if (!root->orderedParagraphStyles.isEmpty() && root->orderedParagraphStyles.size() != paragraphs.size())
			return { Status::UnsupportedContent, QStringLiteral("Numbering style data does not match the extracted text."), {} };
		if (!root->paragraphDirections.isEmpty() && root->paragraphDirections.size() != paragraphs.size())
			return { Status::UnsupportedContent, QStringLiteral("Paragraph direction data does not match the extracted text."), {} };
		if (!root->paragraphAlignments.isEmpty() && root->paragraphAlignments.size() != paragraphs.size())
			return { Status::UnsupportedContent, QStringLiteral("Paragraph alignment data does not match the extracted text."), {} };
		if (!root->paragraphMetrics.isEmpty() && root->paragraphMetrics.size() != paragraphs.size())
			return { Status::UnsupportedContent, QStringLiteral("Paragraph metric data does not match the extracted text."), {} };
		if (!root->characterStyleNames.isEmpty() && root->characterStyleNames.size() != root->rootText.size())
			return { Status::UnsupportedContent, QStringLiteral("Character style data does not match the extracted text."), {} };
		if (!root->characterPositions.isEmpty() && root->characterPositions.size() != root->rootText.size())
			return { Status::UnsupportedContent, QStringLiteral("Character position data does not match the extracted text."), {} };
		if (!root->characterAppearances.isEmpty() && root->characterAppearances.size() != root->rootText.size())
			return { Status::UnsupportedContent, QStringLiteral("Character appearance data does not match the extracted text."), {} };
		if (!root->characterLanguages.isEmpty() && root->characterLanguages.size() != root->rootText.size())
			return { Status::UnsupportedContent, QStringLiteral("Character language data does not match the extracted text."), {} };
		for (int unit = 0; unit < root->characterLanguages.size(); ++unit)
			if (!EpubExport::validTextLanguage(root->characterLanguages[unit]) ||
				(unit > 0 && root->rootText[unit].isLowSurrogate() && root->rootText[unit-1].isHighSurrogate() &&
					root->characterLanguages[unit] != root->characterLanguages[unit-1]))
				return {Status::UnsupportedContent, QStringLiteral("A character language is invalid or splits a Unicode character."), {}};
		if (!root->nativeListLabels.isEmpty() && root->nativeListLabels.size() != paragraphs.size())
			return { Status::UnsupportedContent, QStringLiteral("Native list labels do not match the extracted paragraphs."), {} };
		if (root->scopeKey.size()>256 || (!root->scopeKey.isEmpty() && !EpubExport::validInternalName(root->scopeKey)))
			return {Status::UnsupportedContent,QStringLiteral("The internal text-container scope exceeds its text bounds."),{}};
		// Only stories with promoted list-hosted objects use semantic list
		// wrappers. Keep the established writer path unchanged for other lists.
		QSet<int> promotedOffsets;
		for (auto it=root->anchoredTables.cbegin();it!=root->anchoredTables.cend();++it) promotedOffsets.insert(it.key());
		for (auto it=root->anchoredGroups.cbegin();it!=root->anchoredGroups.cend();++it) promotedOffsets.insert(it.key());
		for (auto it=root->inlineImages.cbegin();it!=root->inlineImages.cend();++it) if(it->aboveLine) promotedOffsets.insert(it.key());
		bool structuredLists=false;
		int scanParagraph=0;
		for (int position=0;!structuredLists && position<root->rootText.size();++position)
			if (root->rootText[position]==QLatin1Char('\n')) ++scanParagraph;
			else if (promotedOffsets.contains(position) &&
				((!root->bulletParagraphs.isEmpty() && root->bulletParagraphs[scanParagraph]) ||
				 (!root->orderedParagraphStarts.isEmpty() && root->orderedParagraphStarts[scanParagraph]>0))) structuredLists=true;
		QVector<EpubExport::TextContainer> listBoxes;
		QVector<EpubExport::ParagraphMetrics> listItemMetrics;
		int listSerial=0;
		const QString listScope=root->scopeKey.isEmpty() ? QString::number(root->id) : root->scopeKey;
		int textOffset = 0;
		EpubExport::BlockKind previousKind = EpubExport::BlockKind::Paragraph;
		int previousListLevel = 0;
		int previousOrderedStart[EpubExport::maxListDepth] {};
		EpubExport::OrderedStyle previousOrderedStyle[EpubExport::maxListDepth] {};
		EpubExport::BlockKind activeKinds[EpubExport::maxListDepth] {};
		qint64 orderedRunLength[EpubExport::maxListDepth] {};
		for (int index = 0; index < paragraphs.size(); ++index)
		{
			const QString styleName = root->paragraphStyleNames.isEmpty()
				? QString() : root->paragraphStyleNames.at(index);
			if (!styleName.isEmpty() && !styles.contains(styleName))
				return { Status::UnsupportedContent,
					QStringLiteral("Paragraph style '%1' needs an explicit EPUB semantic mapping.").arg(styleName), {} };
			const int level = styleName.isEmpty() ? 0 : styles.value(styleName);
			const bool bullet = !root->bulletParagraphs.isEmpty() && root->bulletParagraphs.at(index);
			const QString bulletSymbol = root->bulletSymbols.isEmpty() ? QString() : root->bulletSymbols.at(index);
			if (!bulletSymbol.isEmpty() && (!bullet || !EpubExport::validBulletSymbol(bulletSymbol)))
				return { Status::UnsupportedContent, QStringLiteral("An explicit bullet requires a single Unicode punctuation/symbol on a bullet paragraph."), {} };
			const int bulletLevel = root->bulletParagraphLevels.isEmpty() ? 0 : root->bulletParagraphLevels.at(index);
			const int orderedStart = root->orderedParagraphStarts.isEmpty() ? 0
				: root->orderedParagraphStarts.at(index);
			const EpubExport::OrderedStyle listStyle = root->orderedParagraphStyles.isEmpty()
				? EpubExport::OrderedStyle::Decimal : root->orderedParagraphStyles.at(index);
			if (level < 0 || level > 6 || (level > 0 && paragraphs.at(index).trimmed().isEmpty()))
				return { Status::UnsupportedContent,
					QStringLiteral("The EPUB semantic mapping for paragraph style '%1' is invalid here.").arg(styleName), {} };
			if ((bullet || orderedStart != 0) && ((bullet && orderedStart != 0) || orderedStart < 0 ||
				level != 0 || paragraphs.at(index).trimmed().isEmpty()))
				return { Status::UnsupportedContent, QStringLiteral("A list item must have valid metadata and non-empty paragraph text."), {} };
			if (bulletLevel < 0 || bulletLevel >= EpubExport::maxListDepth || (!bullet && orderedStart == 0 && bulletLevel != 0) ||
				(bulletLevel > 0 && ((previousKind != EpubExport::BlockKind::BulletItem && previousKind != EpubExport::BlockKind::OrderedItem) ||
					bulletLevel > previousListLevel + 1)))
				return { Status::UnsupportedContent, QStringLiteral("A nested list needs a preceding parent without skipped levels; at most eight levels are supported."), {} };
			if (listStyle != EpubExport::OrderedStyle::Decimal &&
				listStyle != EpubExport::OrderedStyle::LowerRoman &&
				listStyle != EpubExport::OrderedStyle::UpperRoman &&
				listStyle != EpubExport::OrderedStyle::LowerAlpha &&
				listStyle != EpubExport::OrderedStyle::UpperAlpha)
				return { Status::UnsupportedContent, QStringLiteral("The EPUB ordered-list style is invalid."), {} };
			if (orderedStart == 0 && listStyle != EpubExport::OrderedStyle::Decimal)
				return { Status::UnsupportedContent, QStringLiteral("A non-decimal list style has no ordered-list item."), {} };
			// Native local numbering resets on descent or any change from the
			// immediately preceding paragraph's format, including on ascent.
			const bool orderedRestart = orderedStart > 0 &&
				(previousKind != EpubExport::BlockKind::OrderedItem || bulletLevel > previousListLevel ||
					listStyle != previousOrderedStyle[previousListLevel]);
			if (orderedStart > 0 && !orderedRestart &&
				previousOrderedStart[bulletLevel] != orderedStart)
				return { Status::UnsupportedContent, QStringLiteral("A local ordered list changes its configured start within one run."), {} };
			EpubExport::Block block { bullet ? EpubExport::BlockKind::BulletItem
				: orderedStart > 0 ? EpubExport::BlockKind::OrderedItem
				: level > 0 ? EpubExport::BlockKind::Heading : EpubExport::BlockKind::Paragraph,
				paragraphs.at(index), level };
			block.startsList = orderedRestart || (bullet &&
				(activeKinds[bulletLevel] != EpubExport::BlockKind::BulletItem || bulletLevel > previousListLevel));
			block.listLevel = bulletLevel;
			block.bulletLabel = bulletSymbol;
			block.listStart = orderedStart > 0 ? orderedStart : 1;
			block.orderedStyle = orderedStart > 0 ? listStyle : EpubExport::OrderedStyle::Decimal;
			block.listLabel = orderedStart > 0 && !root->nativeListLabels.isEmpty() ? root->nativeListLabels.at(index) : QString();
			if (!block.text.trimmed().isEmpty())
				block.externalLink = root->externalLink;
			if (!EpubExport::validListLabel(block.listLabel))
				return { Status::UnsupportedContent, QStringLiteral("A native list label is invalid."), {} };
			if (orderedStart > 0 && bulletLevel > 0 && block.listLabel.isEmpty())
				for (int ancestor = 0; ancestor < bulletLevel; ++ancestor)
					if (activeKinds[ancestor] != EpubExport::BlockKind::OrderedItem)
						return { Status::UnsupportedContent, QStringLiteral("Mixed nested numbering needs a native generated number mark."), {} };
			block.direction = root->paragraphDirections.isEmpty()
				? EpubExport::TextDirection::Ltr : root->paragraphDirections.at(index);
			if (block.direction != EpubExport::TextDirection::Ltr &&
				block.direction != EpubExport::TextDirection::Rtl)
				return { Status::UnsupportedContent, QStringLiteral("The EPUB paragraph direction is invalid."), {} };
			block.alignment = root->paragraphAlignments.isEmpty()
				? EpubExport::TextAlignment::Left : root->paragraphAlignments.at(index);
			if (block.alignment != EpubExport::TextAlignment::Left &&
				block.alignment != EpubExport::TextAlignment::Center &&
				block.alignment != EpubExport::TextAlignment::Right &&
				block.alignment != EpubExport::TextAlignment::Justify)
				return { Status::UnsupportedContent, QStringLiteral("The EPUB paragraph alignment is invalid."), {} };
			block.metrics = root->paragraphMetrics.isEmpty()
				? EpubExport::ParagraphMetrics {} : root->paragraphMetrics.at(index);
			block.backgroundColor = root->paragraphBackgrounds.isEmpty() ? QString() : root->paragraphBackgrounds.at(index);
			block.dropCap = root->paragraphDropCaps.isEmpty() ? EpubExport::DropCap() : root->paragraphDropCaps.at(index);
			block.lineHeight = root->paragraphLineHeights.isEmpty() ? 0 : root->paragraphLineHeights.at(index);
			block.baseFontSize = root->paragraphBaseFontSizes.isEmpty() ? 0 : root->paragraphBaseFontSizes.at(index);
			block.markerStyle=root->paragraphMarkerStyles.isEmpty()?EpubExport::ListMarkerStyle():root->paragraphMarkerStyles.at(index);
			if (!EpubExport::validListMarkerStyle(block.markerStyle) || (!block.markerStyle.isEmpty() && !bullet && orderedStart<=0))
				return {Status::UnsupportedContent, QStringLiteral("Invalid marker typography, or marker style on a non-list paragraph."), {}};
			if (!EpubExport::validBaseFontSize(block.baseFontSize))
				return {Status::UnsupportedContent, QStringLiteral("A paragraph font-size base must be reader default or a finite 0.1–1000 point value."), {}};
			if (!EpubExport::validLineHeight(block.lineHeight))
				return {Status::UnsupportedContent, QStringLiteral("EPUB leading must be reader-default or a finite 0.1–100 font-relative ratio."), {}};
			block.containers = root->enclosingGroups;
			if (root->container) block.containers.append(*root->container);
			if (!EpubExport::validDropCap(block.dropCap) || (block.dropCap.enabled() &&
				block.kind != EpubExport::BlockKind::Paragraph && block.kind != EpubExport::BlockKind::Heading))
				return {Status::UnsupportedContent, QStringLiteral("Drop caps require valid body/heading text, without list markers."), {}};
			if (block.dropCap.enabled() && block.text.contains(QChar::ObjectReplacementCharacter))
			{
				if (!EpubExport::dropCapTextPrecedesImages(block.text))
					return {Status::UnsupportedContent, QStringLiteral("Drop caps with inline images require an opening letter or number before the first image. Move the image after that opening text or disable text appearance."), {}};
			}
			if (!EpubExport::validParagraphBackground(block.backgroundColor))
				return { Status::UnsupportedContent, QStringLiteral("The EPUB paragraph background colour is invalid."), {} };
			const auto validDistance = [](double value) { return std::isfinite(value) && std::abs(value) <= 10000.0; };
			if (!validDistance(block.metrics.leftIndent) || !validDistance(block.metrics.rightIndent) ||
				!validDistance(block.metrics.firstLineIndent) || !validDistance(block.metrics.spaceBefore) ||
				!validDistance(block.metrics.spaceAfter) ||
				((bullet || orderedStart > 0) && !root->allowListMetrics && !block.metrics.isDefault()))
				return { Status::UnsupportedContent, QStringLiteral("The EPUB paragraph has unsupported spacing or indent values."), {} };
			if (orderedStart > 0)
			{
				orderedRunLength[bulletLevel] = block.startsList ? 1 : orderedRunLength[bulletLevel] + 1;
				const qint64 limit = listStyle == EpubExport::OrderedStyle::Decimal ? std::numeric_limits<int>::max()
					: listStyle == EpubExport::OrderedStyle::LowerAlpha || listStyle == EpubExport::OrderedStyle::UpperAlpha ? 26 : 3999;
				if (orderedStart > limit - orderedRunLength[bulletLevel] + 1)
					return { Status::UnsupportedContent, QStringLiteral("EPUB list counters exceed their supported numeric range."), {} };
			}
			for (int depth = bulletLevel + 1; depth < EpubExport::maxListDepth; ++depth)
			{
				orderedRunLength[depth] = 0;
				activeKinds[depth] = EpubExport::BlockKind::Paragraph;
			}
			activeKinds[bulletLevel] = block.kind;
			const auto sourceKind=block.kind;
			const int sourceStart=block.listStart;
			const auto sourceStyle=block.orderedStyle;
			if (structuredLists && (bullet || orderedStart>0))
			{
				const auto role=bullet ? EpubExport::ContainerRole::BulletList : EpubExport::ContainerRole::OrderedList;
				if (listBoxes.size()>2*(bulletLevel+1)) listBoxes.resize(2*(bulletLevel+1));
				const bool newList=listBoxes.size()==2*bulletLevel || block.startsList ||
					listBoxes[2*bulletLevel].role!=role || listBoxes[2*bulletLevel].listStyle!=block.orderedStyle;
				listBoxes.resize(2*bulletLevel+(newList?0:1));
				if (newList) {
					EpubExport::TextContainer list;
					list.key=QStringLiteral("list:%1:%2").arg(listScope).arg(++listSerial);
					list.role=role;list.listStart=block.listStart;list.listStyle=block.orderedStyle;list.direction=block.direction;
					listBoxes.append(list);
				}
				auto physical=block.metrics;
				if (block.direction==EpubExport::TextDirection::Rtl) std::swap(physical.leftIndent,physical.rightIndent);
				EpubExport::TextContainer item;
				item.key=QStringLiteral("list-item:%1:%2").arg(listScope).arg(index);
				item.role=EpubExport::ContainerRole::ListItem;item.direction=block.direction;
				item.baseFontSize=block.baseFontSize;
				item.markerStyle=block.markerStyle;
				item.listValue=bullet ? 0 : int(qint64(block.listStart)+orderedRunLength[bulletLevel]-1);
				item.listLabel=bullet ? block.bulletLabel : block.listLabel;
				item.margins=physical;item.margins.firstLineIndent=0;
				if (bulletLevel>0) {
					item.margins.leftIndent-=listItemMetrics[bulletLevel-1].leftIndent;
					item.margins.rightIndent-=listItemMetrics[bulletLevel-1].rightIndent;
				}
				listItemMetrics.resize(bulletLevel+1);listItemMetrics[bulletLevel]=physical;
				listBoxes.append(item);block.containers+=listBoxes;
				const double firstIndent=block.metrics.firstLineIndent;
				block.kind=EpubExport::BlockKind::Paragraph;block.startsList=false;block.listLevel=0;block.listStart=1;
				block.orderedStyle=EpubExport::OrderedStyle::Decimal;block.listLabel.clear();block.bulletLabel.clear();
				block.markerStyle={};
				block.metrics={};block.metrics.firstLineIndent=firstIndent;block.anchorFragment=true;
			}
			else if (structuredLists) {listBoxes.clear();listItemMetrics.clear();}
			bool hasInlineSemantics = false;
			const QString paragraphText = block.text;
			QVector<EpubExport::Block> paragraphParts;
			int segmentStart = 0;
			bool splitParagraph = false;
			const auto headingFlowKey=QStringLiteral("heading-flow:%1:%2").arg(root->scopeKey.isEmpty()?QString::number(root->id):root->scopeKey).arg(index);
			const auto paragraphMetrics = block.metrics;
			bool metricsPromoted = false;
			const auto promoteBackground = [&]() {
				if (block.backgroundColor.isEmpty() && (metricsPromoted || paragraphMetrics.isDefault())) return;
				EpubExport::TextContainer box;
				box.key = QStringLiteral("paragraph:%1:%2").arg(root->scopeKey.isEmpty() ? QString::number(root->id) : root->scopeKey).arg(index);
				box.appearance.backgroundColor = block.backgroundColor;
				if (box.appearance.backgroundColor.isEmpty()) box.appearance.backgroundColor = QStringLiteral("transparent");
				if (!paragraphMetrics.isDefault()) {
					box.paragraphFlow = true; box.margins = paragraphMetrics; box.margins.firstLineIndent = 0;
					if (block.direction == EpubExport::TextDirection::Rtl) std::swap(box.margins.leftIndent, box.margins.rightIndent);
					block.metrics = {}; metricsPromoted = true;
				}
				block.containers.append(box); block.backgroundColor.clear();
			};
			// XHTML cannot contain a table/figure/group inside p. Split only the
			// exported body paragraph at its logical anchor, never the source story.
			// Runs already collected include any anchor immediately before the
			// object, so an empty anchor-bearing fragment is deliberately retained.
			const auto emitTextBefore = [&](int end) {
				block.text = paragraphText.mid(segmentStart, end - segmentStart);
				if (!block.text.isEmpty() || !block.runs.isEmpty()) {
					auto fragment = block;
					if (sourceKind==EpubExport::BlockKind::Heading) fragment.headingOwner=headingFlowKey;
					if (segmentStart > 0) fragment.dropCap = {}; // Never repeat the source initial after a block object.
					if (metricsPromoted) {
						fragment.anchorFragment = fragment.kind == EpubExport::BlockKind::Paragraph;
						fragment.metrics.firstLineIndent = segmentStart == 0 && !block.text.isEmpty() ? paragraphMetrics.firstLineIndent : 0;
					}
					paragraphParts.append(fragment);
				}
				block.runs.clear();
				hasInlineSemantics = false;
				segmentStart = end + 1;
				splitParagraph = true;
			};
			const bool needsRuns = !root->framePaintRanges.isEmpty() || !root->characterStyleNames.isEmpty() || !root->characterPositions.isEmpty() || !root->characterAppearances.isEmpty() || !root->characterLanguages.isEmpty() ||
				!root->anchors.isEmpty() || !root->characterTargets.isEmpty() || !root->noteCalls.isEmpty() || block.text.contains(QChar::ObjectReplacementCharacter);
			for (int position = 0; needsRuns && position < paragraphText.size(); ++position)
			{
				const int absolutePosition = textOffset + position;
				const auto paintAt = [&](int offset) -> QSharedPointer<const EpubExport::TextContainer> {
					const auto range = std::upper_bound(root->framePaintRanges.cbegin(), root->framePaintRanges.cend(), offset,
						[](int at, const FramePaintRange& candidate) { return at < candidate.start; });
					return range != root->framePaintRanges.cbegin() && offset < (range-1)->end ? (range-1)->box : QSharedPointer<const EpubExport::TextContainer>();
				};
				const auto frameBox = paintAt(absolutePosition);
				const auto wrapPromoted = [&](EpubExport::Block& promoted) {
					if (!frameBox) return;
					auto box = *frameBox;
					box.key += QStringLiteral(":object:%1").arg(absolutePosition);
					promoted.containers.insert(block.containers.size(), box);
				};
				for (const auto& name : root->anchors.value(textOffset + position))
				{
					EpubExport::InlineRun anchor;
					anchor.anchor = name;
					block.runs.append(anchor);
					hasInlineSemantics = true;
				}
				const QString target = root->characterTargets.isEmpty() ? QString() : root->characterTargets.at(textOffset + position);
				const QString charStyle = root->characterStyleNames.isEmpty() ? QString()
					: root->characterStyleNames.at(textOffset + position);
				if (!charStyle.isEmpty() && !characterStyles.contains(charStyle))
					return { Status::UnsupportedContent,
						QStringLiteral("Character style '%1' needs an explicit EPUB semantic mapping.").arg(charStyle), {} };
				const EpubExport::InlineKind kind = charStyle.isEmpty()
					? EpubExport::InlineKind::Plain : characterStyles.value(charStyle);
				const auto textPosition = root->characterPositions.isEmpty() ? EpubExport::TextPosition::Normal
					: root->characterPositions.at(textOffset + position);
				if (!EpubExport::validTextPosition(textPosition))
					return { Status::UnsupportedContent, QStringLiteral("The EPUB character position is invalid."), {} };
				const auto appearance = root->characterAppearances.isEmpty() ? EpubExport::TextAppearance()
					: root->characterAppearances.at(textOffset + position);
				const QString language = root->characterLanguages.isEmpty() ? QString() : root->characterLanguages.at(textOffset + position);
				if (!EpubExport::validTextAppearance(appearance))
					return { Status::UnsupportedContent, QStringLiteral("The EPUB character appearance is invalid."), {} };
				if (kind != EpubExport::InlineKind::Plain && kind != EpubExport::InlineKind::Emphasis &&
					kind != EpubExport::InlineKind::Strong)
					return { Status::UnsupportedContent, QStringLiteral("The EPUB character style mapping is invalid."), {} };
				const auto call = root->noteCalls.constFind(textOffset + position);
				if (call != root->noteCalls.cend())
				{
					for (int unit = 0; unit < call->label.size(); ++unit)
					{
						const int offset = textOffset + position + unit;
						if ((!root->characterTargets.isEmpty() && !root->characterTargets.at(offset).isEmpty()) ||
							(!root->characterStyleNames.isEmpty() && root->characterStyleNames.at(offset) != charStyle) ||
							(!root->characterPositions.isEmpty() && root->characterPositions.at(offset) != textPosition) ||
							(!root->characterAppearances.isEmpty() && !(root->characterAppearances.at(offset) == appearance)) ||
							(!root->characterLanguages.isEmpty() && root->characterLanguages.at(offset) != language) ||
							paintAt(offset) != frameBox)
							return {Status::UnsupportedContent, QStringLiteral("A note call has conflicting reference or character-format metadata."), {}};
					}
					EpubExport::InlineRun run {kind, call->label};
					run.position = textPosition;
					run.appearance = appearance;
					run.noteTarget = call->key;
					run.language = language;
					run.frameBox = frameBox;
					block.runs.append(run);
					result.notes.append(call.value());
					hasInlineSemantics = true;
					position += call->label.size() - 1;
					continue;
				}
				if (paragraphText.at(position) == QChar::ObjectReplacementCharacter)
				{
					if (textPosition != EpubExport::TextPosition::Normal)
						return { Status::UnsupportedContent, QStringLiteral("Superscript/subscript anchored objects need separate EPUB placement semantics."), {} };
					const auto group = root->anchoredGroups.constFind(textOffset + position);
					if (group != root->anchoredGroups.cend())
					{
						if ((block.kind != EpubExport::BlockKind::Paragraph && block.kind != EpubExport::BlockKind::Heading) || kind != EpubExport::InlineKind::Plain)
							return {Status::UnsupportedContent, QStringLiteral("An anchored group requires body, list-item or heading semantics and a plain object token."), {}};
						promoteBackground();
						emitTextBefore(position);
						for (auto member : group->blocks)
						{
							auto boxes = block.containers; boxes += member.containers; member.containers = boxes;
							wrapPromoted(member);
							if (member.kind == EpubExport::BlockKind::Image) member.imageIndex += result.images.size();
							for (auto& run : member.runs)
								if (run.imageIndex >= 0) run.imageIndex += result.images.size();
							paragraphParts.append(member);
						}
						result.images += group->images;
						result.notes += group->notes;
						continue;
					}
					const auto table = root->anchoredTables.constFind(textOffset + position);
					if (table != root->anchoredTables.cend())
					{
						if ((block.kind != EpubExport::BlockKind::Paragraph && block.kind != EpubExport::BlockKind::Heading) || kind != EpubExport::InlineKind::Plain)
							return { Status::UnsupportedContent, QStringLiteral("Anchored tables require body, list-item or heading semantics and a plain object token."), {} };
						promoteBackground();
						emitTextBefore(position);
						auto promoted = block;
						promoted.kind = EpubExport::BlockKind::Table;
						promoted.headingLevel = 0;
						promoted.anchorFragment = false;
						promoted.dropCap = {};
						promoted.text.clear(); promoted.table = table.value();
						wrapPromoted(promoted);
						promoted.lineHeight = 0;
						promoted.baseFontSize = 0;
						paragraphParts.append(promoted);
						continue;
					}
					const auto image = root->inlineImages.constFind(textOffset + position);
					if (image == root->inlineImages.cend())
						return { Status::UnsupportedContent, QStringLiteral("An inline image token has no image metadata."), {} };
					const bool headingImage = image->aboveLine && block.kind == EpubExport::BlockKind::Heading;
					if (image->aboveLine && ((!headingImage && block.kind != EpubExport::BlockKind::Paragraph) || kind != EpubExport::InlineKind::Plain))
						return { Status::UnsupportedContent, QStringLiteral("An above-line image requires body, list-item or heading semantics and a plain object token."), {} };
					if (image->aboveLine && !headingImage)
					{
						promoteBackground();
						emitTextBefore(position);
						auto promoted = block;
						promoted.kind = EpubExport::BlockKind::Image;
						promoted.anchorFragment = false;
						promoted.dropCap = {};
						promoted.lineHeight = 0;
						promoted.baseFontSize = 0;
						promoted.text = image->altText; promoted.imageAltLanguage = image->altLanguage;
						promoted.imageIndex = result.images.size(); promoted.decorative = image->decorative;
						promoted.imageWidthPercent = image->widthPercent; promoted.caption = image->caption;
						promoted.captionAlignment = image->captionAlignment; promoted.captionSizePercent = image->captionSizePercent;
						wrapPromoted(promoted);
						paragraphParts.append(promoted); result.images.append(image->asset);
						continue;
					}
					EpubExport::InlineRun run { kind, QString(QChar::ObjectReplacementCharacter) };
					run.imageIndex = result.images.size();
					run.imageAlt = image->altText;
					run.imageAltLanguage = image->altLanguage;
					run.decorative = image->decorative;
					run.imageWidthPercent = image->widthPercent;
					run.caption = image->caption;
					run.captionAlignment = image->captionAlignment;
					run.captionSizePercent = image->captionSizePercent;
					run.headingImageBlock = headingImage;
					run.frameBox = frameBox;
					block.runs.append(run);
					result.images.append(image->asset);
					hasInlineSemantics = true;
					continue;
				}
				hasInlineSemantics |= bool(frameBox) || kind != EpubExport::InlineKind::Plain || textPosition != EpubExport::TextPosition::Normal || !appearance.isEmpty() || !target.isEmpty() || !language.isEmpty();
				if (block.runs.isEmpty() || block.runs.last().kind != kind || block.runs.last().imageIndex >= 0 ||
					!block.runs.last().anchor.isEmpty() || !block.runs.last().noteTarget.isEmpty() || block.runs.last().internalTarget != target ||
					block.runs.last().position != textPosition || !(block.runs.last().appearance == appearance) || block.runs.last().language != language || block.runs.last().frameBox != frameBox)
				{
					EpubExport::InlineRun run {kind, {}};
					run.position = textPosition;
					run.appearance = appearance;
					run.internalTarget = target;
					run.language = language;
					run.frameBox = frameBox;
					block.runs.append(run);
				}
				block.runs.last().text.append(paragraphText.at(position));
			}
			for (const auto& name : root->anchors.value(textOffset + paragraphs.at(index).size()))
			{
				EpubExport::InlineRun anchor;
				anchor.anchor = name;
				block.runs.append(anchor);
				hasInlineSemantics = true;
			}
			if (splitParagraph)
			{
				emitTextBefore(paragraphText.size());
				if (sourceKind==EpubExport::BlockKind::Heading) {
					EpubExport::TextContainer flow;flow.key=headingFlowKey;flow.paragraphFlow=true;flow.headingLevel=level;
					flow.headingLabel=paragraphText;flow.headingLabel.replace(QChar::ObjectReplacementCharacter,QLatin1Char(' '));flow.headingLabel=flow.headingLabel.simplified();
					if (flow.headingLabel.isEmpty() || flow.headingLabel.size()>4096)
						return {Status::UnsupportedContent,QStringLiteral("A heading containing tables/groups needs non-empty host title text (maximum4096units); member text is never guessed as its title."),{}};
					bool primary=false;
					for(auto& part:paragraphParts){
						part.containers.insert(block.containers.size(),flow);
						if(part.headingOwner!=headingFlowKey) continue;
						if(!primary && !part.text.trimmed().isEmpty()){primary=true;continue;}
						part.kind=EpubExport::BlockKind::Paragraph;part.headingLevel=0;part.headingContinuationLevel=level;part.dropCap={};
					}
					if(!primary)return {Status::UnsupportedContent,QStringLiteral("The anchored heading has no materialized host title text."),{}};
				}
				for(const auto& part:paragraphParts)if(!EpubExport::normalizeInitialRuns(part.text,part.runs,part.dropCap))
					return {Status::UnsupportedContent,QStringLiteral("Paragraph %1: the opening grapheme/joined word crosses incompatible inline semantics, authored languages or frame paint. Apply a consistent initial style/language to the whole unit, move the boundary or disable EPUB text appearance; source text is unchanged.").arg(index+1),{}};
				result.blocks += paragraphParts;
				if (structuredLists && (bullet || orderedStart>0)) {
					previousKind=sourceKind;previousListLevel=bulletLevel;
					previousOrderedStart[bulletLevel]=sourceStart;previousOrderedStyle[bulletLevel]=sourceStyle;
				} else {
					previousKind = EpubExport::BlockKind::Paragraph;
					previousListLevel = 0;
					std::fill(std::begin(activeKinds), std::end(activeKinds), EpubExport::BlockKind::Paragraph);
				}
				textOffset += paragraphs.at(index).size() + 1;
				continue;
			}
			if (!hasInlineSemantics)
				block.runs.clear();
			else if (block.kind == EpubExport::BlockKind::Heading)
			{
				QString label;
				for (const auto& run : block.runs)
					label += run.imageIndex >= 0 ? run.imageAlt : run.text;
				if (label.trimmed().isEmpty())
					return { Status::UnsupportedContent, QStringLiteral("An EPUB heading needs text or a non-decorative image description."), {} };
			}
			if(!EpubExport::normalizeInitialRuns(block.text,block.runs,block.dropCap))
				return {Status::UnsupportedContent,QStringLiteral("Paragraph %1: the opening grapheme/joined word crosses incompatible inline semantics, authored languages or frame paint. Apply a consistent initial style/language to the whole unit, move the boundary or disable EPUB text appearance; source text is unchanged.").arg(index+1),{}};
			result.blocks.append(block);
			previousKind = sourceKind;
			previousListLevel = bulletLevel;
			previousOrderedStart[bulletLevel] = sourceStart;
			previousOrderedStyle[bulletLevel] = sourceStyle;
			// Image promotion replaces text with alt text; offsets still refer
			// to the original story token and paragraph separator.
			textOffset += paragraphs.at(index).size() + 1;
		}
	}
	if (result.blocks.isEmpty() || std::all_of(result.blocks.cbegin(), result.blocks.cend(),
		[](const EpubExport::Block& block) { return block.kind != EpubExport::BlockKind::Image &&
			block.kind != EpubExport::BlockKind::Table && block.text.trimmed().isEmpty() &&
			!std::any_of(block.containers.cbegin(), block.containers.cend(), [](const auto& box) { return box.paints(); }); }))
	{
		const bool hasAnchors = std::any_of(result.blocks.cbegin(), result.blocks.cend(), [](const EpubExport::Block& block) {
			return std::any_of(block.runs.cbegin(), block.runs.cend(), [](const EpubExport::InlineRun& run) { return !run.anchor.isEmpty(); });
		});
		if (checkTargets || !hasAnchors)
			return { Status::Empty, QStringLiteral("The ordered stories have no text."), {} };
	}
	if (!EpubExport::validTextContainers(result.blocks))
		return {Status::UnsupportedContent, QStringLiteral("Text containers have inconsistent, repeated or excessive boundaries."), {}};
	if (checkTargets && !EpubExport::validInternalLinks(result.blocks))
		return {Status::UnsupportedContent, QStringLiteral("Internal references require unique exported anchors and resolved, non-nested targets."), {}};
	if (!EpubExport::validNotes(result.blocks, result.notes))
		return {Status::UnsupportedContent, QStringLiteral("Notes require unique bodies and exactly one matching call per note."), {}};
	return result;
}

Result extractStories(const QVector<Frame>& frames, const QVector<int>& orderedRootIds,
	const ParagraphStyleMap& styles, const CharacterStyleMap& characterStyles)
{
	return extractStoriesImpl(frames, orderedRootIds, styles, characterStyles, true);
}

Result extractSingleStory(const QVector<Frame>& frames, const ParagraphStyleMap& styles,
	const CharacterStyleMap& characterStyles)
{
	return extractStories(frames, {}, styles, characterStyles);
}

Result extractSavedOrder(const QVector<Frame>& frames, const ParagraphStyleMap& styles,
	const CharacterStyleMap& characterStyles)
{
	QHash<int, int> rootIdByRank;
	int rootCount = 0;
	for (const Frame& frame : frames)
	{
		if (frame.previousId == -1)
			++rootCount;
		if (frame.savedOrder == -1)
			continue;
		if (frame.savedOrder < 1 || frame.previousId != -1 || rootIdByRank.contains(frame.savedOrder))
			return { Status::InvalidOrder, QStringLiteral("Saved EPUB ranks must be positive, unique, and placed on story roots."), {} };
		rootIdByRank.insert(frame.savedOrder, frame.id);
	}
	if (rootIdByRank.isEmpty())
		return extractSingleStory(frames, styles, characterStyles);
	if (rootIdByRank.size() != rootCount)
		return { Status::InvalidOrder, QStringLiteral("Every text story needs a saved EPUB rank."), {} };
	QVector<int> orderedRootIds;
	for (int rank = 1; rank <= rootCount; ++rank)
	{
		if (!rootIdByRank.contains(rank))
			return { Status::InvalidOrder, QStringLiteral("Saved EPUB ranks must be contiguous from 1."), {} };
		orderedRootIds.append(rootIdByRank.value(rank));
	}
	return extractStories(frames, orderedRootIds, styles, characterStyles);
}

Result extractMixedSavedOrder(const QVector<Frame>& frames, const QVector<Image>& images,
	const ParagraphStyleMap& styles, const CharacterStyleMap& characterStyles, bool deferLinkTargets)
{
	struct Unit
	{
		int rank { -1 };
		const Frame* story { nullptr };
		const Image* image { nullptr };
	};
	QVector<Unit> units;
	for (const Frame& frame : frames)
	{
		if (frame.previousId == -1)
			units.append({ frame.savedOrder, &frame, nullptr });
		else if (frame.savedOrder != -1)
			return { Status::InvalidOrder, QStringLiteral("An EPUB rank is stored on a non-root text frame."), {} };
	}
	QSet<int> imageIds;
	for (const Image& image : images)
	{
		if (image.id < 0 || imageIds.contains(image.id))
			return { Status::InvalidOrder, QStringLiteral("EPUB image frames need distinct valid identifiers."), {} };
		imageIds.insert(image.id);
		if (image.enclosingGroups.size() > 8 || std::any_of(image.enclosingGroups.cbegin(), image.enclosingGroups.cend(),
			[](const auto& box) { return !EpubExport::validTextContainer(box) || !box.groupPaint; }))
			return {Status::UnsupportedContent, QStringLiteral("An image's enclosing group appearance is invalid."), {}};
		if ((!image.altText.isEmpty() && !validImageAltText(image.altText)) ||
			!EpubExport::validImageAltLanguage(image.altLanguage) ||
			(image.decorative && (!image.altText.isEmpty() || !image.caption.isEmpty())) ||
			image.widthPercent < 0 || image.widthPercent > 100 ||
			(image.captionAlignment != EpubExport::TextAlignment::Left &&
				image.captionAlignment != EpubExport::TextAlignment::Center &&
				image.captionAlignment != EpubExport::TextAlignment::Right &&
				image.captionAlignment != EpubExport::TextAlignment::Justify) ||
			(image.caption.isEmpty() && image.captionAlignment != EpubExport::TextAlignment::Left) ||
			(image.captionSizePercent != 0 && (image.captionSizePercent < 50 || image.captionSizePercent > 200)) ||
			(image.caption.isEmpty() && image.captionSizePercent != 0) ||
			(!image.caption.isEmpty() && !validImageAltText(image.caption)) ||
			!EpubExport::validImageDisplayWidth(image.asset) || image.asset.data.isEmpty() ||
			(image.asset.mediaType != QLatin1String("image/png") &&
				image.asset.mediaType != QLatin1String("image/jpeg") &&
				!(image.asset.mediaType == QLatin1String("image/svg+xml") && image.asset.rectangle)) ||
			(image.direction != EpubExport::TextDirection::Ltr &&
				image.direction != EpubExport::TextDirection::Rtl) ||
			(image.alignment != EpubExport::TextAlignment::Left &&
				image.alignment != EpubExport::TextAlignment::Center &&
				image.alignment != EpubExport::TextAlignment::Right &&
				image.alignment != EpubExport::TextAlignment::Justify))
			return { Status::UnsupportedContent, QStringLiteral("An EPUB image has missing or unsupported content."), {} };
		units.append({ image.savedOrder, nullptr, &image });
	}
	if (units.isEmpty())
		return { Status::Empty, QStringLiteral("No text stories or image frames are available."), {} };
	if (units.size() == 1 && units.first().rank == -1)
		units.first().rank = 1;
	QSet<int> ranks;
	for (const Unit& unit : units)
	{
		if (unit.rank < 1 || unit.rank > units.size() || ranks.contains(unit.rank))
			return { Status::InvalidOrder,
				QStringLiteral("Text stories and images need unique, contiguous EPUB ranks from 1."), {} };
		ranks.insert(unit.rank);
	}
	std::sort(units.begin(), units.end(), [](const Unit& a, const Unit& b) { return a.rank < b.rank; });

	QVector<int> orderedStoryIds;
	QHash<int, const Frame*> frameById;
	for (const Frame& frame : frames)
		frameById.insert(frame.id, &frame);
	for (const Unit& unit : units)
	{
		if (unit.story)
			orderedStoryIds.append(unit.story->id);
	}
	if (!frames.isEmpty())
	{
		const Result validation = extractStoriesImpl(frames, orderedStoryIds, styles, characterStyles, !deferLinkTargets);
		if (!validation.ready() && !(validation.status == Status::Empty && !images.isEmpty()))
			return validation;
	}

	Result result { Status::Ready, {}, {}, {} };
	for (const Unit& unit : units)
	{
		if (unit.image)
		{
			EpubExport::Block block;
			block.kind = EpubExport::BlockKind::Image;
			block.text = unit.image->altText;
			block.imageAltLanguage = unit.image->altLanguage;
			block.direction = unit.image->direction;
			block.alignment = unit.image->alignment;
			block.caption = unit.image->caption;
			block.decorative = unit.image->decorative;
			block.imageWidthPercent = unit.image->widthPercent;
			block.captionAlignment = unit.image->captionAlignment;
			block.captionSizePercent = unit.image->captionSizePercent;
			block.containers = unit.image->enclosingGroups;
			block.imageIndex = result.images.size();
			result.images.append(unit.image->asset);
			result.blocks.append(block);
			continue;
		}
		QVector<Frame> chain;
		for (const Frame* frame = unit.story; frame; frame = frameById.value(frame->nextId, nullptr))
			chain.append(*frame);
		const Result story = extractStoriesImpl(chain, {}, styles, characterStyles, false);
		if (story.status == Status::Empty)
			continue;
		if (!story.ready())
			return story;
		for (auto block : story.blocks)
		{
			if (block.kind == EpubExport::BlockKind::Image)
				block.imageIndex += result.images.size();
			for (auto& run : block.runs)
				if (run.imageIndex >= 0)
					run.imageIndex += result.images.size();
			result.blocks.append(block);
		}
		result.images += story.images;
		result.notes += story.notes;
	}
	if (result.blocks.isEmpty())
		return { Status::Empty, QStringLiteral("The ordered content is empty."), {} };
	if (!EpubExport::validTextContainers(result.blocks))
		return {Status::UnsupportedContent, QStringLiteral("Group appearance requires contiguous members in reading order. Reorder the group members together or disable supported appearance."), {}};
	if (!EpubExport::validInternalLinks(result.blocks, !deferLinkTargets))
		return {Status::UnsupportedContent, QStringLiteral("An internal reference target is not included exactly once in the EPUB."), {}};
	if (!EpubExport::validNotes(result.blocks, result.notes))
		return {Status::UnsupportedContent, QStringLiteral("The publication contains duplicate, orphaned or invalid notes."), {}};
	return result;
}

} // namespace EpubReadingOrder
