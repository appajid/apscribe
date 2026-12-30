/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#include "epubdocument.h"
#include "epubfont.h"
#include "epubpsd.h"
#include "epubsvg.h"
#include <lcms2.h>
#include <hb.h>
#include <hb-ot.h>

#include "langmgr.h"
#include "marks.h"
#include "numeration.h"
#include "pageitem.h"
#include "pageitem_table.h"
#include "pageitem_noteframe.h"
#include "pageitemiterator.h"
#include "textnote.h"
#include "tableutils.h"
#include "collapsedtablepainter.h"
#include "sccolorengine.h"
#include "scimage.h"
#include "scpainter.h"
#include "scpattern.h"
#include "scribusdoc.h"
#include "undomanager.h"
#include "undostate.h"
#include "util.h"
#include "styles/paragraphstyle.h"
#include "text/specialchars.h"
#include "text/textlayoutpainter.h"
#include "text/boxes.h"
#include "pageitem_textframe.h"
#include "pageitem_imageframe.h"
#include "pageitem_group.h"
#include "pageitem_polygon.h"
#include "pageitem_line.h"
#include "pageitem_polyline.h"
#include "dynamicvariable.h"
#include "scpage.h"

#include <QBuffer>
#include <QColorSpace>
#include <QColorTransform>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QImageReader>
#include <QImage>
#include <QJsonDocument>
#include <QJsonArray>
#include <QUuid>
#include <QJsonObject>
#include <QLocale>
#include <QPainterPath>
#include <QPainterPathStroker>
#include <QRegularExpression>
#include <QSet>
#include <QScopeGuard>
#include <QTextStream>
#include <QTextBoundaryFinder>

#include <functional>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <tuple>
#include <limits>
#include <array>

namespace EpubDocument
{
namespace
{
bool validAltText(const QString& value)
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

const QString& orderAttributeName()
{
	static const QString name = QStringLiteral("scribus:epub-reading-order");
	return name;
}

const QString& fixedOrderAttributeName()
{
	static const QString name=QStringLiteral("scribus:epub-fixed-reading-order");
	return name;
}

const QString& exclusionAttributeName()
{
	static const QString name = QStringLiteral("scribus:epub-excluded");
	return name;
}

const QString& imageAltAttributeName()
{
	static const QString name = QStringLiteral("scribus:epub-image-alt-text");
	return name;
}

const QString& imageCaptionAttributeName()
{
	static const QString name = QStringLiteral("scribus:epub-image-caption");
	return name;
}

const QString& imageAltLanguageAttributeName()
{
	static const QString name = QStringLiteral("scribus:epub-image-alt-language");
	return name;
}

const QString& imageCaptionAlignmentAttributeName()
{
	static const QString name = QStringLiteral("scribus:epub-image-caption-alignment");
	return name;
}

const QString& imageCaptionSizeAttributeName()
{
	static const QString name = QStringLiteral("scribus:epub-image-caption-size-percent");
	return name;
}

const QString& imageDecorativeAttributeName()
{
	static const QString name = QStringLiteral("scribus:epub-image-decorative");
	return name;
}

const QString& imageWidthAttributeName()
{
	static const QString name = QStringLiteral("scribus:epub-image-width-percent");
	return name;
}

const QString& imageFrameCropAttributeName()
{
	static const QString name = QStringLiteral("scribus:epub-image-frame-crop");
	return name;
}

const QString& artworkAttributeName()
{
	static const QString name = QStringLiteral("scribus:epub-artwork-image");
	return name;
}

bool artworkRequested(const PageItem* item)
{
	if (!item || item->getObjectAttributes(artworkAttributeName()).isEmpty()) return false;
	const auto options = savedArtworkOptions(item);
	return !options || options->enabled; // Malformed requests must fail, not disappear.
}

bool hasRankableAncestors(const PageItem* root)
{
	QSet<const PageItem*> ancestors;
	for (const PageItem* item = root; item; item = item->Parent)
	{
		if (ancestors.contains(item))
			return false;
		ancestors.insert(item);
		if (!item->printEnabled())
			return false;
		if (item != root && !item->isGroup())
			return false;
	}
	// isMasterItem() itself walks to the top parent. Only call it after the
	// entire parent chain has been proved acyclic, otherwise validation hangs.
	return !root || !root->isMasterItem();
}

bool writePublicationAttribute(PageItem* root, const QString& name, const ObjAttrVector& after)
{
	const ObjAttrVector before = root->getObjectAttributes(name);
	const auto sameAttribute = [](const ObjectAttribute& left, const ObjectAttribute& right) {
		return std::tie(left.name, left.type, left.value, left.parameter, left.relationship, left.relationshipto, left.autoaddto) ==
			std::tie(right.name, right.type, right.value, right.parameter, right.relationship, right.relationshipto, right.autoaddto);
	};
	if (before.size() == after.size() && std::equal(before.cbegin(), before.cend(), after.cbegin(), sameAttribute))
		return false;
	// Store only the touched EPUB metadata. Undo must not overwrite unrelated
	// attributes edited later, including accessibility descriptions and captions.
	if (!root->doc()->isLoading() && UndoManager::undoEnabled())
	{
		auto* state = new ScOldNewState<ObjAttrVector>(QObject::tr("Edit EPUB Publication"));
		state->set("EPUB_READING_ORDER", name);
		state->setStates(before, after);
		UndoManager::instance()->action(root, state);
	}
	ObjAttrVector attributes = *root->getObjectAttributes();
	for (auto it = attributes.begin(); it != attributes.end();)
	{
		if (it->name == name)
			it = attributes.erase(it);
		else
			++it;
	}
	attributes.append(after);
	root->setObjectAttributes(&attributes);
	return true;
}

bool writeSavedOrder(PageItem* root, int rank)
{
	ObjAttrVector after;
	if (rank > 0)
	{
		ObjectAttribute attribute;
		attribute.name = orderAttributeName();
		attribute.type = QStringLiteral("Integer");
		attribute.value = QString::number(rank);
		after.append(attribute);
	}
	return writePublicationAttribute(root, orderAttributeName(), after);
}

bool excludedFromPublication(const PageItem* item, QHash<const PageItem*, bool>* cache = nullptr)
{
	QSet<const PageItem*> seen;
	bool excluded = false;
	while (item)
	{
		if (cache && cache->contains(item))
		{
			excluded = cache->value(item);
			break;
		}
		if (seen.contains(item))
			break; // Leave invalid chains to the normal validator, never omit them.
		seen.insert(item);
		if (!item->isTextFrame() || !item->prevInChain())
		{
			excluded = savedExclusion(item) == 1;
			break;
		}
		item = item->prevInChain();
	}
	if (cache)
		for (const auto* frame : seen)
			cache->insert(frame, excluded);
	return excluded;
}

QSet<const TextNote*> excludedNativeNotes(const ScribusDoc& document)
{
	struct Entry { const PageItem* item; bool excluded; int depth; };
	QVector<Entry> pending;
	for (const auto* item : document.DocItems) pending.append({item,false,0});
	QHash<const PageItem*,int> visited;
	QSet<const TextNote*> omitted, included;
	qsizetype units=0;
	while (!pending.isEmpty())
	{
		const auto entry=pending.takeLast();const auto* item=entry.item;
		if (!item || !hasRankableAncestors(item) || item->isNoteFrame()) continue;
		const bool excluded=entry.excluded || excludedFromPublication(item);
		const int mask=excluded ? 2 : 1;
		if (visited.value(item)&mask) continue;
		// Failure leaves notes included, so integrity validation blocks an
		// unresolved/orphan call rather than silently dropping content.
		if (entry.depth>64 || visited.size()+pending.size()>200000) return {};
		visited[item]|=mask;
		if (item->isGroup())
		{
			const auto children=item->getChildren();
			if (visited.size()+pending.size()+children.size()>200000) return {};
			for (const auto* child : children) pending.append({child,excluded,entry.depth+1});
		}
		else if (item->isTextFrame() || item->isTable())
		{
			QVector<const PageItem*> stories;
			if (const auto* table=item->asTable())
			{
				if (qint64(table->rows())*table->columns()>10000) return {};
				for (int row=0;row<table->rows();++row)for(int column=0;column<table->columns();++column)
				{
					const auto cell=table->cellAt(row,column);
					if(cell.isValid()&&cell.row()==row&&cell.column()==column&&cell.textFrame()) stories.append(cell.textFrame());
				}
			}
			else stories.append(item);
			for(const auto* story:stories)
			{
			units+=story->itemText.length();if (units>2000000) return {};
			for (int position=0;position<story->itemText.length();++position)
				if (story->itemText.hasMark(position,MARKNoteMasterType))
					(excluded ? omitted : included).insert(story->itemText.mark(position)->getNotePtr());
				else if (story->itemText.hasObject(position) && !story->itemText.hasMark(position))
				{
					if (visited.size()+pending.size()>=200000) return {};
					pending.append({document.FrameItems.value(story->itemText.object(position).getInlineCharID()),excluded,entry.depth+1});
				}
			}
		}
	}
	omitted.subtract(included);omitted.remove(nullptr);
	return omitted;
}

struct DocumentContent
{
	EpubReadingOrder::ContentScan scan;
	QVector<PageItem*> textFrames;
	QVector<PageItem*> imageFrames;
	QVector<PageItem*> orderedFrames;
	QVector<PageItem*> noteFrames;
};

bool plainRectangleGeometry(const PageItem* item);

QVector<PageItem*> rankableItemsFromContent(const DocumentContent& content)
{
	QVector<PageItem*> result;
	if (content.scan.status == EpubReadingOrder::Status::InvalidChain)
		return result;
	for (PageItem* item : content.orderedFrames)
	{
		if (canRankStoryRoot(item) || canRankImageFrame(item) || canRankRectangleFrame(item) ||
			(canConvertArtwork(item) && artworkRequested(item)) || item->isPolygon() || item->isTable())
			result.append(item);
	}
	return result;
}

QVector<PageItem*> naturalReadingOrder(QVector<PageItem*> items, bool groupLocal = false)
{
	std::stable_sort(items.begin(), items.end(), [groupLocal](const PageItem* a, const PageItem* b) {
		const int pageA = groupLocal ? 0 : a->OwnPage < 0 ? std::numeric_limits<int>::max() : a->OwnPage;
		const int pageB = groupLocal ? 0 : b->OwnPage < 0 ? std::numeric_limits<int>::max() : b->OwnPage;
		return std::make_tuple(pageA, a->yPos(), a->xPos()) < std::make_tuple(pageB, b->yPos(), b->xPos());
	});
	return items;
}

DocumentContent collectContent(const ScribusDoc& document, QVector<PreflightIssue>* issues = nullptr,
	bool respectExclusions = true, const QList<PageItem*>* groupMembers = nullptr)
{
	QVector<PageItem*> items;
	QVector<EpubReadingOrder::ContentNode> nodes;
	QHash<PageItem*, int> indices;
	// One root lookup per linked story, not a backwards walk for every page.
	QHash<const PageItem*, bool> exclusions;
	std::function<int(PageItem*)> snapshot = [&](PageItem* item) -> int
	{
		if (!item)
			return -1;
		if (indices.contains(item))
			return indices.value(item);
		const int index = items.size();
		indices.insert(item, index);
		items.append(item);
		EpubReadingOrder::ContentNode node;
		node.included = !item->isMasterItem() && item->printEnabled() && !item->isNoteFrame();
		if (respectExclusions && !item->isGroup() && !item->isNoteFrame() && excludedFromPublication(item, &exclusions))
			node.included = false;
		if (item->isGroup())
			node.kind = EpubReadingOrder::ContentKind::Group;
		else if (item->isTable() && (groupMembers || (item->Parent && item->Parent->isGroup())))
			node.kind = EpubReadingOrder::ContentKind::TextFrame; // A synthetic semantic-table story below.
		else if (item->isTextFrame() && (!item->isAnnotation() ||
			(item->annotation().Type() == Annotation::Link && item->annotation().ActionType() == Annotation::Action_URI)) && !item->isNoteFrame() &&
			!item->isAutoNoteFrame() && !item->isTableCell())
			node.kind = EpubReadingOrder::ContentKind::TextFrame;
		else if (item->isImageFrame() || (canConvertArtwork(item) && artworkRequested(item)) ||
			(groupMembers ? plainRectangleGeometry(item) : canRankRectangleFrame(item)))
			node.kind = EpubReadingOrder::ContentKind::ImageFrame;
		nodes.append(node);
		if (item->isGroup())
		{
			for (PageItem* child : item->getChildren())
			{
				// snapshot() grows nodes and can invalidate a reference to
				// nodes[index] before append() runs.
				const int childIndex = snapshot(child);
				nodes[index].children.append(childIndex);
			}
		}
		return index;
	};
	QVector<int> topLevelIndices;
	for (PageItem* item : groupMembers ? *groupMembers : document.DocItems)
		topLevelIndices.append(snapshot(item));
	DocumentContent result;
	result.scan = EpubReadingOrder::scanContent(nodes, topLevelIndices);
	if (respectExclusions)
	{
		for (auto* item : items)
		{
			if (!hasRankableAncestors(item))
				continue;
			const int excluded = savedExclusion(item);
			const bool invalidPlacement = !item->getObjectAttributes(exclusionAttributeName()).isEmpty() &&
				(item->isGroup() || item->isNoteFrame() || (item->isTextFrame() && item->prevInChain()));
			if (excluded < 0 || invalidPlacement)
			{
				const QString detail = QStringLiteral("Object '%1' has invalid EPUB inclusion metadata. Use whole story roots or independent page objects, not continuation frames, note frames or groups.").arg(item->itemName());
				if (result.scan.status != EpubReadingOrder::Status::InvalidChain)
				{
					result.scan.status = EpubReadingOrder::Status::UnsupportedContent;
					result.scan.detail = detail;
				}
				if (issues)
					issues->append({PreflightSeverity::Error, QStringLiteral("publication-inclusion"), detail, {item}});
			}
			else if (excluded == 1 && issues)
				issues->append({PreflightSeverity::Warning, QStringLiteral("publication-excluded"),
					QStringLiteral("Object '%1' is explicitly excluded from EPUB only. A text-story exclusion includes all linked frames and anchored content. Print visibility is unchanged.").arg(item->itemName()), {item}});
		}
	}
	for (auto* item : items)
		if (hasRankableAncestors(item) && !excludedFromPublication(item) && !item->getObjectAttributes(artworkAttributeName()).isEmpty() &&
			(!canConvertArtwork(item) || !savedArtworkOptions(item))) {
			result.scan.status = EpubReadingOrder::Status::UnsupportedContent;
			result.scan.detail = QStringLiteral("Object '%1' has invalid EPUB artwork conversion metadata. Only closed-shape artwork may use this setting; text and tables remain semantic.").arg(item->itemName());
			if (issues) issues->append({PreflightSeverity::Error, QStringLiteral("artwork-settings"), result.scan.detail, {item}});
		}
	for (auto* item : items)
		if (item->isNoteFrame() && hasRankableAncestors(item))
			result.noteFrames.append(item); // Consumed only through verified native note calls.
	if (issues)
	{
		for (int index : result.scan.unsupportedIndices)
			issues->append({ PreflightSeverity::Error, QStringLiteral("object-unsupported"),
				(canConvertArtwork(items.at(index))
					? QStringLiteral("Page object '%1' cannot be preserved directly in reflowable EPUB. Choose Attributes > EPUB artwork > Convert this artwork to an image, or explicitly exclude it from EPUB.")
					: QStringLiteral("Page object '%1' cannot be preserved in reflowable EPUB.")).arg(items.at(index)->itemName()), {items.at(index)} });
	}
	for (int index : result.scan.textFrameIndices)
		result.textFrames.append(items.at(index));
	for (int index : result.scan.imageFrameIndices)
		result.imageFrames.append(items.at(index));
	QSet<int> includedFrames;
	for (int index : result.scan.textFrameIndices)
		includedFrames.insert(index);
	for (int index : result.scan.imageFrameIndices)
		includedFrames.insert(index);
	for (int index = 0; index < items.size(); ++index)
	{
		if (includedFrames.contains(index))
			result.orderedFrames.append(items.at(index));
	}
	return result;
}

QString savedImageText(const PageItem* item, const QString& attributeName)
{
	if (!item || !item->isImageFrame())
		return {};
	const auto attributes = item->getObjectAttributes(attributeName);
	if (attributes.size() != 1 || attributes.first().type != QLatin1String("String"))
		return {};
	return validAltText(attributes.first().value) ? attributes.first().value : QString();
}

bool setSavedImageText(PageItem* item, const QString& value, const QString& attributeName)
{
	if (!item || !item->isImageFrame() || item->isMasterItem() ||
		(!value.isEmpty() && (!validAltText(value) || savedImageDecorative(item))))
		return false;
	const auto previous = item->getObjectAttributes(attributeName);
	if ((value.isEmpty() && previous.isEmpty()) ||
		(previous.size() == 1 && previous.first().type == QLatin1String("String") &&
			previous.first().value == value))
		return true;
	ObjAttrVector attributes = *item->getObjectAttributes();
	for (auto it = attributes.begin(); it != attributes.end();)
	{
		if (it->name == attributeName)
			it = attributes.erase(it);
		else
			++it;
	}
	if (!value.isEmpty())
	{
		ObjectAttribute attribute;
		attribute.name = attributeName;
		attribute.type = QStringLiteral("String");
		attribute.value = value;
		attributes.append(attribute);
	}
	item->setObjectAttributes(&attributes);
	item->doc()->changed();
	return true;
}
}

namespace
{
bool exactPixelCoordinate(double value, int& result)
{
	if (!std::isfinite(value) || value < -10000000.0 || value > 10000000.0)
		return false;
	const double rounded = std::round(value);
	if (std::abs(value - rounded) > 0.00001)
		return false;
	result = static_cast<int>(rounded);
	return true;
}

QImage epubRgbPixels(const QImage& source)
{
	// Conversions/crops have a declared reader-safe output space. An untagged
	// raster uses the explicit sRGB assumption, not the current display profile.
	// Untouched PNG/JPEG resources retain their original bytes/profile instead.
	const auto format = source.hasAlphaChannel() ? QImage::Format_ARGB32 : QImage::Format_RGB32;
	// Do not label indexed/grayscale pixels with an RGB ICC profile (PNG readers
	// correctly reject that combination). Normalize premultiplied alpha before
	// encoding too, rather than letting each format writer choose its own path.
	QImage result = source.colorSpace().isValid() ?
		source.convertedToColorSpace(QColorSpace(QColorSpace::SRgb)) : source;
	result = result.convertToFormat(format); // Keep the declared Qt 6.5 API baseline.
	result.setColorSpace(QColorSpace(QColorSpace::SRgb));
	return result;
}

int epubMultitoneCount(int code)
{
	return code==ImageEffect::EF_DUOTONE?2:code==ImageEffect::EF_TRITONE?3:code==ImageEffect::EF_QUADTONE?4:0;
}

QString epubPatternMaskPolicy(const PageItem* item)
{
	if (!item || !savedUseImageFrameCrop(item) || (item->maskType()!=GradMask_Pattern &&
		item->maskType()!=GradMask_PatternLumAlpha && item->maskType()!=GradMask_PatternLumAlphaInverted && item->maskType()!=GradMask_PatternInverted)) return {};
	return QStringLiteral("The selected crop renders available original image/vector pattern members afresh at the required output sampling density, preserving native alpha/luminance, inversion, transform and mirror settings. Raster-only resources use their authoritative pixels only at adequate resolution. Cyclic, excessive, text-containing or unsupported member effects need a prepared source-resolution artwork copy. Pattern resources, caches and print settings remain unchanged; this is not print-profile proofing.");
}

QString epubMultitonePolicy(const PageItem* item)
{
	if (!savedUseImageFrameCrop(item) || !std::any_of(item->effectsInUse.cbegin(),item->effectsInUse.cend(),
		[](const auto& effect){return epubMultitoneCount(effect.effectCode)>0;})) return {};
	return QStringLiteral("Multi-tone effects use native process-CMYK ink amounts, shades and curves, with an additive clipped ink-to-RGB approximation in the sRGB export image. This is not ICC-managed print separations, spot-ink simulation or a soft proof. Use a prepared colour-managed export image if those are required; source effects, swatches and print settings remain unchanged.");
}

QString epubGrayPsdPolicy()
{
	return QStringLiteral("Untagged 8/16-bit PSD gray levels expand to equal red/green/blue values with the declared encoded-sRGB assumption. Untagged 32-bit grayscale is finite SDR linear light, converted from linear sRGB before 8-bit PNG encoding. This is not Gray ICC, print dot-gain or document soft-proof conversion. Use a prepared colour-managed RGB/PNG copy when those transfer functions are required. The original source and preview are unchanged.");
}

QString epubGrayIccPolicy()
{
	return QStringLiteral("The embedded Gray ICC profile is converted to sRGB with relative-colorimetric intent and no black-point compensation in an export-local LittleCMS context. Higher-depth samples retain their original 16-bit integer or 32-bit float precision until this conversion; the EPUB image is 8-bit sRGB PNG. 32-bit requires an explicit identity Gray kTRC in an XYZ input/display/output profile, not a nonlinear/LUT guess. This is not a document soft proof or an inferred profile/dot-gain curve. Source pixels, profile and editor preview are unchanged.");
}

QString epubLabPsdPolicy()
{
	return QStringLiteral("Flattened 8-bit and bounded 16-bit raw/RLE/ZIP PSD Lab samples are converted to sRGB in an export-local LittleCMS context, with relative-colorimetric intent and no black-point compensation. 16-bit source words use full-range unsigned Lab encoding (L*=100*word/65535; a*/b*=255*word/65535-128), not signed chroma or legacy ICC v2 PCS codes. All bits reach the CMM before 8-bit RGB output. A matching embedded Lab input/display/output/colour-space ICC is used: bounded v4 DToB1 matrix/float-CLUT/segmented-curve pipelines take precedence, then AToB1, with the ICC-defined AToB0 fallback when absent. Float processing starts with physical Lab values without intermediate output clipping. ICC bACS/eACS placeholders pass channels through unchanged; no colour-appearance model is inferred. Curve sets support bounded power/log/exp formulas, sampled interiors and repeated non-decreasing breakpoints. Zero-width segments own no input or interpolation endpoint; storage and finite-value checks still apply. Non-empty segments retain domain validation and sampled implicit endpoints; unsupported domains/elements remain explicit errors. Untagged Lab uses standard D50 Lab. Abstract/device-link profiles are rejected. Out-of-sRGB colours are gamut-clipped; this is not document soft-proof/print simulation. Source bytes, profile and editor preview are unchanged.");
}

QImage convertEpubLab(const EpubPsd::Result& source,QString& problem)
{
	const auto fail=[&](const QString& why=QString()){problem=QStringLiteral("PSD EPUB Lab ICC conversion: ")+why+QStringLiteral(" Cannot produce sRGB with the declared Lab source. Use a prepared colour-managed RGB/PNG copy; no embedded profile or source bytes are replaced.");return QImage();};
	const auto context=cmsCreateContext(nullptr,nullptr);if(!context)return fail();const auto freeContext=qScopeGuard([&]{cmsDeleteContext(context);});
	const auto input=source.labIcc.isEmpty()?cmsCreateLab4ProfileTHR(context,nullptr):cmsOpenProfileFromMemTHR(context,source.labIcc.constData(),cmsUInt32Number(source.labIcc.size()));
	if(!input)return fail(QStringLiteral("The Lab profile cannot be read."));const auto freeInput=qScopeGuard([&]{cmsCloseProfile(input);});
	if(!source.labIcc.isEmpty()) {
		const auto profileClass=cmsGetDeviceClass(input);
		if(cmsGetColorSpace(input)!=cmsSigLabData || (cmsGetPCS(input)!=cmsSigLabData && cmsGetPCS(input)!=cmsSigXYZData) ||
			(profileClass!=cmsSigInputClass && profileClass!=cmsSigDisplayClass && profileClass!=cmsSigOutputClass && profileClass!=cmsSigColorSpaceClass))
			return fail(QStringLiteral("Require an embeddable Lab input/display/output/colour-space profile; abstract/device-link/named-colour profiles are not image profiles."));
		const auto* white=static_cast<const cmsCIEXYZ*>(cmsReadTag(input,cmsSigMediaWhitePointTag));
		const auto floatProblem=EpubPsd::labFloatProblem(source.labIcc);if(!floatProblem.isEmpty())return fail(floatProblem);
		const auto tag=cmsIsTag(input,cmsSigDToB1Tag)?cmsSigDToB1Tag:cmsIsTag(input,cmsSigAToB1Tag)?cmsSigAToB1Tag:cmsSigAToB0Tag;
		const auto* pipeline=static_cast<const cmsPipeline*>(cmsReadTag(input,tag));
		// cmsIsIntentSupported reports a native AToB1 tag, not the ICC-defined
		// AToB0 fallback. Validate the selected pipeline and actual transform.
		if(!white || !std::isfinite(white->X) || !std::isfinite(white->Y) || !std::isfinite(white->Z) || white->X<0 || white->Y<=0 || white->Z<0 ||
			!pipeline || cmsPipelineInputChannels(pipeline)!=3 || cmsPipelineOutputChannels(pipeline)!=3)
			return fail(QStringLiteral("Require an interpretable media white point and three-channel DToB1, AToB1 or ICC-defined AToB0 forward transform; no default profile substitution."));
	}
	const auto output=cmsCreate_sRGBProfileTHR(context);if(!output)return fail();const auto freeOutput=qScopeGuard([&]{cmsCloseProfile(output);});
	const auto transform=cmsCreateTransformTHR(context,input,source.sourceDepth==16?TYPE_Lab_16:TYPE_Lab_8,output,TYPE_RGB_8,INTENT_RELATIVE_COLORIMETRIC,cmsFLAGS_NOOPTIMIZE);if(!transform)return fail();
	const auto freeTransform=qScopeGuard([&]{cmsDeleteTransform(transform);});
	QImage converted(source.labSize,QImage::Format_RGB888);if(converted.isNull())return fail();
	for(int y=0;y<converted.height();++y)cmsDoTransform(transform,source.labSamples.constData()+qsizetype(y)*converted.width()*3*(source.sourceDepth/8),converted.scanLine(y),cmsUInt32Number(converted.width()));
	converted.setColorSpace(QColorSpace(QColorSpace::SRgb));return converted;
}

QImage convertEpubGrayIcc(const EpubPsd::Result& source, QString& problem)
{
	// Never use the application's description-keyed transform cache or mutate
	// its colour-management strategy. Different profiles can share a name.
	const auto fail=[&](const QString& why){problem=QStringLiteral("PSD EPUB Gray ICC conversion: ")+why+QStringLiteral(" Use a prepared colour-managed RGB/PNG copy; no silent sRGB relabelling. The source is unchanged.");return QImage();};
	const auto parametricProblem=EpubPsd::grayParametricProblem(source.grayIcc);
	if(!parametricProblem.isEmpty())return fail(parametricProblem);
	const auto context=cmsCreateContext(nullptr,nullptr);
	if(!context)return fail(QStringLiteral("Cannot create the export colour context."));
	const auto freeContext=qScopeGuard([&]{cmsDeleteContext(context);});
	const auto input=cmsOpenProfileFromMemTHR(context,source.grayIcc.constData(),cmsUInt32Number(source.grayIcc.size()));
	if(!input)return fail(QStringLiteral("The embedded Gray ICC profile is invalid."));
	const auto freeInput=qScopeGuard([&]{cmsCloseProfile(input);});
	const auto profileClass=cmsGetDeviceClass(input);
	if(cmsGetColorSpace(input)!=cmsSigGrayData || (cmsGetPCS(input)!=cmsSigXYZData && cmsGetPCS(input)!=cmsSigLabData) ||
		(profileClass!=cmsSigInputClass && profileClass!=cmsSigDisplayClass && profileClass!=cmsSigOutputClass && profileClass!=cmsSigColorSpaceClass))
		return fail(QStringLiteral("Require a transformable Gray input/display/output/colour-space profile."));
	const auto* white=static_cast<const cmsCIEXYZ*>(cmsReadTag(input,cmsSigMediaWhitePointTag));
	const auto* curve=static_cast<const cmsToneCurve*>(cmsReadTag(input,cmsSigGrayTRCTag));
	if(!curve) {
		const auto lutProblem=EpubPsd::grayLut16Problem(source.grayIcc);
		if(!lutProblem.isEmpty())return fail(lutProblem);
		const auto* pipeline=static_cast<const cmsPipeline*>(cmsReadTag(input,cmsSigAToB1Tag));
		if(!pipeline || cmsPipelineInputChannels(pipeline)!=1 || cmsPipelineOutputChannels(pipeline)!=3)
			return fail(QStringLiteral("The explicit relative-colorimetric Gray LUT cannot be interpreted; no alternate intent substitution."));
	}
	if(!white || !std::isfinite(white->X) || !std::isfinite(white->Y) || !std::isfinite(white->Z) || white->X<0 || white->Y<=0 || white->Z<0)
		return fail(QStringLiteral("Require an interpretable media white point; no default white-point substitution."));
	const auto output=cmsCreate_sRGBProfileTHR(context);
	if(!output)return fail(QStringLiteral("Cannot create the sRGB output profile."));
	const auto freeOutput=qScopeGuard([&]{cmsCloseProfile(output);});
	if(source.sourceDepth==32 && (!curve || !cmsIsToneCurveLinear(curve) || !PsdZip::linearGrayProfile(source.grayIcc)))
		return fail(QStringLiteral("32-bit grayscale requires an explicitly linear Gray profile; no transfer function is inferred."));
	const auto inputFormat=source.sourceDepth==16?TYPE_GRAY_16:source.sourceDepth==32?TYPE_GRAY_FLT:TYPE_GRAY_8;
	const auto transform=cmsCreateTransformTHR(context,input,inputFormat,output,TYPE_RGB_8,INTENT_RELATIVE_COLORIMETRIC,cmsFLAGS_NOOPTIMIZE);
	if(!transform)return fail(QStringLiteral("The Gray profile cannot produce an sRGB transform."));
	const auto freeTransform=qScopeGuard([&]{cmsDeleteTransform(transform);});
	QImage converted(source.image.size(),QImage::Format_RGB888);
	if(converted.isNull())return fail(QStringLiteral("Cannot allocate the bounded export image."));
	QByteArray row(source.image.width()*(source.sourceDepth/8),0);
	for(int y=0;y<source.image.height();++y) {
		for(int x=0;x<source.image.width();++x){
			if(source.sourceDepth==16){const quint16 value=reinterpret_cast<const QRgba64*>(source.image.constScanLine(y))[x].red();std::memcpy(row.data()+x*2,&value,2);}
			else if(source.sourceDepth==32){const float value=reinterpret_cast<const float*>(source.image.constScanLine(y))[x*4];std::memcpy(row.data()+x*4,&value,4);}
			else row[x]=char(qRed(reinterpret_cast<const QRgb*>(source.image.constScanLine(y))[x]));
		}
		cmsDoTransform(transform,row.constData(),converted.scanLine(y),cmsUInt32Number(source.image.width()));
	}
	converted.setColorSpace(QColorSpace(QColorSpace::SRgb));
	return converted;
}

QString epubCmykIccPolicy()
{
	return QStringLiteral("The embedded CMYK ICC profile converts four source ink channels to sRGB with relative-colorimetric intent and no black-point compensation in an export-local LittleCMS context. 16-bit CMYK raw/RLE/ZIP retains original ink-word precision through this conversion, then uses 8-bit sRGB PNG; PSD ink complements are normalized once, not treated as alpha or RGB. 32-bit CMYK is unsupported. Print separations, document/profile overrides and soft proofs are not reproduced. The original CMYK source, profile and editor preview are unchanged.");
}

QImage convertEpubCmykIcc(const EpubPsd::Result& source, QString& problem)
{
	const auto fail=[&](const QString& why){problem=QStringLiteral("PSD EPUB CMYK ICC conversion: ")+why+QStringLiteral(" Use a prepared colour-managed RGB/PNG copy; no default print profile or arithmetic ink-to-RGB approximation. The source is unchanged.");return QImage();};
	const auto context=cmsCreateContext(nullptr,nullptr);
	if(!context)return fail(QStringLiteral("Cannot create the export colour context."));
	const auto freeContext=qScopeGuard([&]{cmsDeleteContext(context);});
	const auto input=cmsOpenProfileFromMemTHR(context,source.cmykIcc.constData(),cmsUInt32Number(source.cmykIcc.size()));
	if(!input)return fail(QStringLiteral("The embedded CMYK ICC profile is invalid."));
	const auto freeInput=qScopeGuard([&]{cmsCloseProfile(input);});
	const auto profileClass=cmsGetDeviceClass(input);
	if(cmsGetColorSpace(input)!=cmsSigCmykData || (cmsGetPCS(input)!=cmsSigXYZData && cmsGetPCS(input)!=cmsSigLabData) ||
		(profileClass!=cmsSigInputClass && profileClass!=cmsSigDisplayClass && profileClass!=cmsSigOutputClass && profileClass!=cmsSigColorSpaceClass))
		return fail(QStringLiteral("Require a transformable CMYK input/display/output/colour-space profile."));
	const auto* white=static_cast<const cmsCIEXYZ*>(cmsReadTag(input,cmsSigMediaWhitePointTag));
	if(!white || !std::isfinite(white->X) || !std::isfinite(white->Y) || !std::isfinite(white->Z) || white->X<0 || white->Y<=0 || white->Z<0)
		return fail(QStringLiteral("Require an interpretable media white point; no default white-point substitution."));
	const auto output=cmsCreate_sRGBProfileTHR(context);
	if(!output)return fail(QStringLiteral("Cannot create the sRGB output profile."));
	const auto freeOutput=qScopeGuard([&]{cmsCloseProfile(output);});
	const auto inputFormat=source.sourceDepth==16?TYPE_CMYK_16:TYPE_CMYK_8;
	const auto transform=cmsCreateTransformTHR(context,input,inputFormat,output,TYPE_RGB_8,INTENT_RELATIVE_COLORIMETRIC,cmsFLAGS_NOOPTIMIZE);
	if(!transform)return fail(QStringLiteral("The CMYK profile cannot produce an sRGB transform."));
	const auto freeTransform=qScopeGuard([&]{cmsDeleteTransform(transform);});
	QImage converted(source.cmykSize,QImage::Format_RGB888);
	if(converted.isNull())return fail(QStringLiteral("Cannot allocate the bounded export image."));
	for(int y=0;y<converted.height();++y)
		cmsDoTransform(transform,source.cmykSamples.constData()+qsizetype(y)*converted.width()*4*(source.sourceDepth/8),converted.scanLine(y),cmsUInt32Number(converted.width()));
	converted.setColorSpace(QColorSpace(QColorSpace::SRgb));
	return converted;
}

QImage applyEpubImageEffects(const PageItem* item, const QImage& pixels, QString& problem)
{
	if (item->effectsInUse.isEmpty()) return pixels;
	const auto fail = [&problem](const QString& detail = QString()) -> QImage {
		if (!detail.isEmpty()) { problem = QStringLiteral("EPUB image effects: ") + detail; return {}; }
		problem = QStringLiteral("EPUB image effects support invert, grayscale, brightness/contrast (-255 to 255), posterize (1 to 255), bounded blur, sharpening, tone curves, RGB process Colorize and bounded process-CMYK duotone/tritone/quadtone conversion. Use a prepared export image for other effects or invalid parameters; at most 8 effects and 16 million source pixels are allowed. Blur requires at most 1 million pixels and radius 0 to 32. Sharpening requires at most 1 million pixels, explicit radius above 0 up to 8, sigma 0 (no effect) or 0.25 to 8, and at most 64 million cumulative kernel samples. Automatic sharpening radius is not supported. Tone curves require 2 to 32 finite points in [0,1], increasing x coordinates separated by at least 0.000001, and native spline (0) or linear (1) interpolation.");
		return {};
	};
	if (item->effectsInUse.size() > 8 || qint64(pixels.width()) * pixels.height() > 16000000)
		return fail();
	// Validate before calling the native kernels: their legacy parameter parser
	// assumes valid document data. Never mutate an editor preview or global CMS.
	ScImageEffectList effects;
	qint64 sharpeningWork = 0;
	const auto nativeInteger = [](QString token, bool* ok) {
		// ScTextStream delegates integer reads to QTextStream (including native
		// base detection). Require a complete token, never a partial parse.
		QTextStream stream(&token, QIODevice::ReadOnly);
		int value = 0; stream >> value;
		*ok = stream.status() == QTextStream::Ok && stream.atEnd();
		return value;
	};
	for (const auto& source : item->effectsInUse)
	{
		const int code = source.effectCode;
		const int tones=epubMultitoneCount(code);
		if (source.effectParameters.size() > (tones ? 16384 : code == ImageEffect::EF_GRADUATE ? 4096 : code == ImageEffect::EF_COLORIZE ? 512 : 128))
			return code == ImageEffect::EF_COLORIZE ? fail(QStringLiteral("Colorize parameters exceed 512 characters. Choose a shorter RGB swatch name or prepare an export image.")) : fail();
		ImageEffect effect = source;
		const auto tokens = source.effectParameters.split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
		if (tones)
		{
			QStringList names;int offset=0;
			for(int tone=0;tone<tones;++tone) {
				const int newline=source.effectParameters.indexOf(QLatin1Char('\n'),offset);
				if(newline<offset) return fail(QStringLiteral("Multi-tone effects require one existing process-CMYK swatch name per ink on separate lines."));
				const QString name=source.effectParameters.mid(offset,newline-offset);offset=newline+1;
				if(name.isEmpty() || name.size()>255 || !name.isValidUtf16() || name==CommonStrings::None ||
					std::any_of(name.cbegin(),name.cend(),[](QChar ch){return ch.category()==QChar::Other_Control || ch.category()==QChar::Separator_Line || ch.category()==QChar::Separator_Paragraph || ch.unicode()==0xfffe || ch.unicode()==0xffff;}))
					return fail(QStringLiteral("Multi-tone swatch names must be valid Unicode names of at most 255 characters, without control characters."));
				const auto color=item->doc()->PageColors.constFind(name);
				if(color==item->doc()->PageColors.cend() || color->getColorModel()!=colorModelCMYK || !color->isProcessColor())
					return fail(QStringLiteral("Multi-tone export requires existing process-CMYK inks. Missing, RGB, Lab, spot and registration inks require a prepared colour-managed export image; no profile conversion is inferred."));
				double c,m,y,k;color->getCMYK(&c,&m,&y,&k);
				for(double value:{c,m,y,k}) if(!std::isfinite(value) || value<0 || value>1)
					return fail(QStringLiteral("A multi-tone ink has invalid CMYK components."));
				names.append(name);
			}
			const auto values=source.effectParameters.mid(offset).split(QRegularExpression(QStringLiteral("\\s+")),Qt::SkipEmptyParts);
			int cursor=0;QStringList normalized;
			for(int tone=0;tone<tones;++tone) {
				bool ok=false;const int shade=cursor<values.size()?nativeInteger(values[cursor++],&ok):0;
				if(!ok || shade<0 || shade>100) return fail(QStringLiteral("Each multi-tone ink requires one integer shade from 0 to 100."));
				normalized.append(QString::number(shade));
			}
			for(int tone=0;tone<tones;++tone) {
				bool ok=false;const int count=cursor<values.size()?nativeInteger(values[cursor++],&ok):0;
				if(!ok || count<2 || count>32 || values.size()-cursor<2*count+1)
					return fail(QStringLiteral("Each multi-tone ink needs a bounded curve: 2–32 finite points in [0,1], increasing x separated by at least 0.000001, then spline (0) or linear (1)."));
				normalized.append(QString::number(count));double previous=-1;
				for(int point=0;point<count;++point) {
					bool xOk=false,yOk=false;const double x=values[cursor++].toDouble(&xOk),y=values[cursor++].toDouble(&yOk);
					if(!xOk || !yOk || !std::isfinite(x) || !std::isfinite(y) || x<0 || x>1 || y<0 || y>1 || (point && x-previous<0.000001))
						return fail(QStringLiteral("A multi-tone curve has invalid coordinates or repeated/unordered x values."));
					normalized<<QString::number(x,'g',17)<<QString::number(y,'g',17);previous=x;
				}
				const int mode=nativeInteger(values[cursor++],&ok);
				if(!ok || (mode!=0 && mode!=1)) return fail(QStringLiteral("A multi-tone curve interpolation must be spline (0) or linear (1)."));
				normalized.append(QString::number(mode));
			}
			if(cursor!=values.size()) return fail(QStringLiteral("Multi-tone effect parameters contain extra values after the ink curves."));
			effect.effectParameters=names.join(QLatin1Char('\n'))+QLatin1Char('\n')+normalized.join(QLatin1Char(' '));
		}
		else if (code == ImageEffect::EF_COLORIZE)
		{
			const int newline = source.effectParameters.indexOf(QLatin1Char('\n'));
			const QString name = source.effectParameters.left(newline);
			if (newline <= 0 || name.size() > 255 || !name.isValidUtf16() || name == CommonStrings::None ||
				std::any_of(name.cbegin(), name.cend(), [](QChar ch) {
					return ch.category() == QChar::Other_Control || ch.category() == QChar::Separator_Line ||
						ch.category() == QChar::Separator_Paragraph || ch.unicode() == 0xfffe || ch.unicode() == 0xffff;
				}))
				return fail(QStringLiteral("Colorize needs a valid existing RGB swatch name (at most 255 characters) on its first line, then one integer shade from 0 to 100. None or control characters are not supported."));
			const auto shades = source.effectParameters.mid(newline + 1).split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
			bool shadeOk = false;
			const int shade = shades.size() == 1 ? nativeInteger(shades.first(), &shadeOk) : 0;
			if (!shadeOk || shade < 0 || shade > 100)
				return fail(QStringLiteral("Colorize requires exactly one integer shade from 0 to 100 after the swatch-name line. Correct the shade or prepare an export image."));
			const auto color = item->doc()->PageColors.constFind(name);
			if (color == item->doc()->PageColors.cend() || color->getColorModel() != colorModelRGB || !color->isProcessColor())
				return fail(QStringLiteral("Colorize requires an existing RGB process swatch. Missing, CMYK, Lab, spot and registration colours need a prepared export image; no colour conversion is inferred."));
			RGBColorF rgb; color->getRawRGBColor(&rgb);
			if (!std::isfinite(rgb.r) || !std::isfinite(rgb.g) || !std::isfinite(rgb.b) ||
				rgb.r < 0 || rgb.r > 1 || rgb.g < 0 || rgb.g > 1 || rgb.b < 0 || rgb.b > 1)
				return fail(QStringLiteral("Colorize has invalid RGB swatch components. Correct the swatch or prepare an export image."));
			effect.effectParameters = name + QLatin1Char('\n') + QString::number(shade);
		}
		else if (code == ImageEffect::EF_INVERT || code == ImageEffect::EF_GRAYSCALE)
		{
			if (!tokens.isEmpty()) return fail();
		}
		else if (code == ImageEffect::EF_BRIGHTNESS || code == ImageEffect::EF_CONTRAST)
		{
			bool ok = false;
			const int value = tokens.size() == 1 ? nativeInteger(tokens[0], &ok) : 0;
			if (!ok || value < -255 || value > 255) return fail();
			effect.effectParameters = QString::number(value);
		}
		else if (code == ImageEffect::EF_SOLARIZE)
		{
			bool ok = false;
			const double value = tokens.size() == 1 ? tokens[0].toDouble(&ok) : 0;
			// The native posterize kernel divides by round(255 / value).
			if (!ok || !std::isfinite(value) || value < 1 || value > 255) return fail();
			effect.effectParameters = QString::number(value, 'g', 17);
		}
		else if (code == ImageEffect::EF_GRADUATE)
		{
			bool countOk = false, modeOk = false;
			const int count = tokens.isEmpty() ? 0 : nativeInteger(tokens.first(), &countOk);
			if (!countOk || count < 2 || count > 32 || tokens.size() != 2 * count + 2) return fail();
			const int mode = nativeInteger(tokens.last(), &modeOk);
			if (!modeOk || (mode != 0 && mode != 1)) return fail();
			QStringList normalized {QString::number(count)};
			double previousX = -1;
			for (int point = 0; point < count; ++point)
			{
				bool xOk = false, yOk = false;
				const double x = tokens[1 + 2 * point].toDouble(&xOk), y = tokens[2 + 2 * point].toDouble(&yOk);
				// Protect the legacy interpolation denominators and parser; retain
				// authored y reversals and endpoint-holding behavior, not a new curve.
				if (!xOk || !yOk || !std::isfinite(x) || !std::isfinite(y) || x < 0 || x > 1 || y < 0 || y > 1 ||
					(point && x - previousX < 0.000001)) return fail();
				normalized << QString::number(x, 'g', 17) << QString::number(y, 'g', 17);
				previousX = x;
			}
			normalized << QString::number(mode);
			effect.effectParameters = normalized.join(QLatin1Char(' '));
		}
		else if (code == ImageEffect::EF_SHARPEN)
		{
			bool radiusOk = false, sigmaOk = false;
			const double radius = tokens.size() == 2 ? tokens[0].toDouble(&radiusOk) : 0;
			const double sigma = tokens.size() == 2 ? tokens[1].toDouble(&sigmaOk) : 0;
			const qint64 count = qint64(pixels.width()) * pixels.height();
			// Never enter the native adaptive-radius loop or a singular Gaussian.
			// Bound the whole chain, not just each individual convolution.
			if (!radiusOk || !sigmaOk || !std::isfinite(radius) || !std::isfinite(sigma) ||
				radius <= 0 || radius > 8 || (sigma != 0 && (sigma < 0.25 || sigma > 8)) ||
				count > 1000000) return fail();
			const qint64 order = 2 * qint64(std::ceil(radius)) + 1;
			if (sigma != 0 && pixels.width() >= order)
				sharpeningWork += count * order * order;
			if (sharpeningWork > 64000000) return fail();
			effect.effectParameters = QStringLiteral("%1 %2").arg(QString::number(radius, 'g', 17), QString::number(sigma, 'g', 17));
		}
		else if (code == ImageEffect::EF_BLUR)
		{
			bool radiusOk = false, sigmaOk = false;
			const double radius = tokens.size() == 2 ? tokens[0].toDouble(&radiusOk) : 0;
			const double sigma = tokens.size() == 2 ? tokens[1].toDouble(&sigmaOk) : 0;
			if (!radiusOk || !sigmaOk || !std::isfinite(radius) || !std::isfinite(sigma) ||
				radius < 0 || radius > 32 || sigma < 0 || sigma > 100 ||
				qint64(pixels.width()) * pixels.height() > 1000000) return fail();
			effect.effectParameters = QStringLiteral("%1 %2").arg(QString::number(radius, 'g', 17), QString::number(sigma, 'g', 17));
		}
		else return fail();
		effects.append(effect);
	}
	ScImage result(pixels);
	ColorList colors = item->doc()->PageColors;
	result.applyEffect(effects, colors, false);
	QImage output = result.qImage();
	output.setColorSpace(QColorSpace(QColorSpace::SRgb));
	return output;
}

bool configureEpubImageMask(const PageItem* item, ScPainter* painter, QString& problem, ScPattern* patternSnapshot = nullptr, double density = 1);

QImage renderEpubImageCrop(const PageItem* item, const QImage& pixels, QString& problem, int sampleScale = 1, bool frameLocal = false, double frameDensity = 96.0 / 72)
{
	if (!configureEpubImageMask(item, nullptr, problem)) return {};
	const double nativeXScale = item->imageXScale(), nativeYScale = item->imageYScale();
	const double xScale = nativeXScale / sampleScale, yScale = nativeYScale / sampleScale;
	const double frameWidth = item->width(), frameHeight = item->height();
	if (sampleScale < 1 || sampleScale > 2048 || !std::isfinite(nativeXScale) || !std::isfinite(nativeYScale) || nativeXScale < 0.00001 || nativeYScale < 0.00001 ||
		nativeXScale > 10000 || nativeYScale > 10000 || !std::isfinite(frameWidth) || !std::isfinite(frameHeight) ||
		frameWidth <= 0 || frameHeight <= 0 || !std::isfinite(item->imageXOffset()) ||
		!std::isfinite(item->imageYOffset()) || std::abs(item->imageXOffset()) > 10000000 ||
		std::abs(item->imageYOffset()) > 10000000 || !std::isfinite(item->imageRotation()) ||
		std::abs(item->imageRotation()) > 360000 || !std::isfinite(item->rotation()) || std::abs(item->rotation()) > 360000)
	{
		problem = QStringLiteral("EPUB frame crop requires finite frame dimensions, positive bounded image scales and finite offsets/rotation.");
		return {};
	}
	double density = 1.0 / std::min(xScale, yScale);
	if (frameLocal)
	{
		// A low-DPI source must not turn a native curved/clipped frame into
		// an equally low-resolution alpha outline when enlarged in a reader.
		// Sample coverage at least on the CSS-pixel grid; this creates no new
		// source detail. Ordinary rectangular integer crops remain lossless.
		QPainterPath rectangle; rectangle.addRect(0, 0, frameWidth, frameHeight);
		const bool customClip = item->PoLine.size() <= 8192 && !rectangle.subtracted(item->PoLine.toQPainterPath(true)).isEmpty();
		if (!std::isfinite(frameDensity) || frameDensity <= 0 || frameDensity > 10000) { problem = QStringLiteral("Invalid or excessive fixed-page image sampling transform."); return {}; }
		if (customClip || !item->imageClip.empty()) density = std::max(density, frameDensity);
	}
	// Fixed layout keeps frame rotation in the page transform. Baking it into
	// the crop as well would rotate twice and stretch the rotated bounding box.
	const bool rotated = !frameLocal && std::abs(item->rotation()) > 0.000001;
	QTransform rotation; rotation.rotate(item->rotation());
	const QRectF bounds = rotation.mapRect(QRectF(0, 0, frameWidth, frameHeight));
	const auto grid = [](double value) {
		const double nearest = std::round(value);
		return std::abs(value - nearest) < 0.0000001 ? nearest : value;
	};
	const double rasterLeft = rotated ? std::floor(grid(bounds.left() * density)) : 0;
	const double rasterTop = rotated ? std::floor(grid(bounds.top() * density)) : 0;
	const double rasterWidth = rotated ? std::ceil(grid(bounds.right() * density)) - rasterLeft : std::ceil(grid(frameWidth * density));
	const double rasterHeight = rotated ? std::ceil(grid(bounds.bottom() * density)) - rasterTop : std::ceil(grid(frameHeight * density));
	if (!std::isfinite(rasterLeft) || !std::isfinite(rasterTop) || !std::isfinite(rasterWidth) || !std::isfinite(rasterHeight) ||
		rasterWidth < 1 || rasterHeight < 1 || rasterWidth > 8192 || rasterHeight > 8192 ||
		rasterWidth * rasterHeight > 16000000)
	{
		problem = QStringLiteral("EPUB frame crop exceeds 8192 px per side or 16 million output pixels at source resolution. Use a smaller export image or adjust its frame crop.");
		return {};
	}
	// Export the actual bounded closed clip, including IDML custom paths,
	// without relying on legacy FrameType/ClipEdited flags.
	if (item->PoLine.size() < 4 || item->PoLine.size() > 8192 || item->PoLine.size() % 4 != 0)
	{
		problem = QStringLiteral("EPUB image crop requires a bounded frame path (at most 8192 points).");
		return {};
	}
	for (int i = 0; i < item->PoLine.size(); ++i)
	{
		if (item->PoLine.isMarker(i)) continue;
		const auto point = item->PoLine.point(i);
		if (!std::isfinite(point.x()) || !std::isfinite(point.y()) ||
			std::abs(point.x()) > 100000000 || std::abs(point.y()) > 100000000)
		{
			problem = QStringLiteral("The EPUB image frame path contains invalid or excessive coordinates.");
			return {};
		}
	}
	const auto framePath = item->PoLine.toQPainterPath(true);
	QPainterPath rectangle;
	rectangle.addRect(0, 0, frameWidth, frameHeight);
	if (framePath.isEmpty() || !framePath.subtracted(rectangle).isEmpty())
	{
		problem = QStringLiteral("EPUB image crop requires a nonempty closed clip inside the frame bounds; prepare an export image for an out-of-bounds path.");
		return {};
	}
	QPainterPath imageClip;
	if (!item->imageClip.empty())
	{
		if (item->imageClip.size() > 8192 || item->imageClip.size() < 4 || item->imageClip.size() % 4 != 0)
		{
			problem = QStringLiteral("The image clipping path is malformed or exceeds the EPUB conversion limit (8192 points).");
			return {};
		}
		for (int i = 0; i < item->imageClip.size(); ++i)
		{
			if (item->imageClip.isMarker(i))
				continue;
			const auto point = item->imageClip.point(i);
			if (!std::isfinite(point.x()) || !std::isfinite(point.y()) ||
				std::abs(point.x()) > 10000000 || std::abs(point.y()) > 10000000)
			{
				problem = QStringLiteral("The image clipping path contains invalid or excessive coordinates.");
				return {};
			}
		}
		imageClip = item->imageClip.toQPainterPath(true);
		for (int i = 0; i < imageClip.elementCount(); ++i)
		{
			const auto point = imageClip.elementAt(i);
			if (!std::isfinite(point.x) || !std::isfinite(point.y) ||
				std::abs(point.x) > 10000000 || std::abs(point.y) > 10000000)
			{
				problem = QStringLiteral("The image clipping path contains invalid or excessive coordinates.");
				return {};
			}
		}
	}
	// Preserve exact source samples for the common integer crop (including
	// existing exports); resample only when an actual transform requires it.
	int x = 0, y = 0, width = 0, height = 0;
	if (item->maskType() == 0 && !rotated && rectangle.subtracted(framePath).isEmpty() && item->imageClip.empty() && !item->imageFlippedH() && !item->imageFlippedV() &&
		std::abs(item->imageRotation()) < 0.000001 && std::abs(xScale - yScale) < 0.000001 &&
		exactPixelCoordinate(-item->imageXOffset()*sampleScale, x) && exactPixelCoordinate(-item->imageYOffset()*sampleScale, y) &&
		exactPixelCoordinate(frameWidth / xScale, width) && exactPixelCoordinate(frameHeight / yScale, height) &&
		x >= 0 && y >= 0 && width > 0 && height > 0 && qint64(x) + width <= pixels.width() && qint64(y) + height <= pixels.height())
		return pixels.copy(x, y, width, height);
	QImage result(static_cast<int>(rasterWidth), static_cast<int>(rasterHeight), QImage::Format_ARGB32_Premultiplied);
	if (result.isNull())
	{
		problem = QStringLiteral("The EPUB frame crop image could not be allocated.");
		return {};
	}
	result.fill(Qt::transparent);
	result.setColorSpace(QColorSpace(QColorSpace::SRgb));
	QImage input = pixels.convertToFormat(QImage::Format_ARGB32);
	if (input.isNull())
	{
		problem = QStringLiteral("The EPUB image pixels could not be prepared for rendering.");
		return {};
	}
	// Use the same Cairo-backed image sampler as native page drawing. Qt's
	// translation-only fast path can round fractional offsets to whole pixels.
	ScPattern patternMaskSnapshot; // Must outlive ScPainter's pattern-mask use.
	ScPainter painter(&result, result.width(), result.height(), 1, 0);
	if (rotated) {
		painter.translate(-rasterLeft, -rasterTop);
		painter.scale(density, density);
		painter.rotate(item->rotation());
	} else painter.scale(rasterWidth / frameWidth, rasterHeight / frameHeight);
	if (!configureEpubImageMask(item, &painter, problem, &patternMaskSnapshot, density)) { painter.end(); return {}; }
	// PageItem_ImageFrame::DrawObj_Item uses even-odd frame clipping. Keep
	// existing reflowable policy unchanged; native fixed pages match that draw.
	painter.setFillRule(frameLocal ? true : item->fillRule);
	painter.setupPolygon(&item->PoLine);
	painter.setClipPath();
	// Match PageItem_ImageFrame::DrawObj_Item's frame-local transform order.
	if (item->imageFlippedH()) { painter.translate(frameWidth, 0); painter.scale(-1, 1); }
	if (item->imageFlippedV()) { painter.translate(0, frameHeight); painter.scale(1, -1); }
	if (!item->imageClip.empty())
	{
		painter.setupPolygon(&item->imageClip);
		painter.setClipPath();
	}
	painter.translate(item->imageXOffset() * nativeXScale, item->imageYOffset() * nativeYScale);
	painter.rotate(item->imageRotation());
	painter.scale(xScale, yScale);
	painter.drawImage(&input);
	painter.end();
	return result;
}

ImageFrameResult extractLinkedImageFrameImpl(const PageItem* item, const QString& altText, bool decorative, double patternDensity = 0, bool fixedFrame = false, double frameDensity = 96.0 / 72)
{
	const bool patternSource=patternDensity>0;
	if (!item || !item->isImageFrame() || item->isLatexFrame() || item->isOSGFrame() ||
		(item->isMasterItem() && !fixedFrame) || !item->printEnabled())
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("Choose a printable, normal-page image frame."), {}, {} };
	if ((!altText.isEmpty() && !validAltText(altText)) || (decorative && !altText.isEmpty()))
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("An image description must contain valid text; decorative images must have an empty description."), {}, {} };
	const QString caption = savedImageCaption(item);
	const QString altLanguage = savedImageAltLanguage(item);
	if (!EpubExport::validImageAltLanguage(altLanguage) ||
		(!item->getObjectAttributes(imageAltLanguageAttributeName()).isEmpty() && altLanguage.isEmpty()))
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The image frame has an invalid EPUB description language. Use a language tag such as te or en-US, or clear the override."), {}, {} };
	const int captionAlignment = savedImageCaptionAlignment(item);
	if (captionAlignment < 0 || (caption.isEmpty() && captionAlignment != 0))
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The image frame has invalid EPUB caption alignment."), {}, {} };
	const int captionSizePercent = savedImageCaptionSizePercent(item);
	if (captionSizePercent < 0 || (caption.isEmpty() && captionSizePercent != 0))
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The image frame has invalid EPUB caption size."), {}, {} };
	const int widthPercent = savedImageWidthPercent(item);
	const auto cropAttributes = item->getObjectAttributes(imageFrameCropAttributeName());
	if (!fixedFrame && !cropAttributes.isEmpty() && !savedUseImageFrameCrop(item))
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The image frame has an invalid EPUB crop flag."), {}, {} };
	const bool useFrameCrop = !patternSource && (fixedFrame || savedUseImageFrameCrop(item));
	if (widthPercent < 0)
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The image frame has an invalid EPUB width percentage."), {}, {} };
	if (decorative && !caption.isEmpty())
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("A decorative image cannot have a visible caption."), {}, {} };
	if (!item->getObjectAttributes(imageCaptionAttributeName()).isEmpty() && caption.isEmpty())
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The image frame has an invalid EPUB caption."), {}, {} };
	if (!item->imageIsAvailable || item->externalFile().isEmpty())
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The image frame has no available linked or embedded source."), {}, {} };
	QFile source(item->externalFile());
	if (!source.open(QIODevice::ReadOnly))
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The linked image file cannot be read."), {}, {} };
	// Bound both the compressed input and declared dimensions before decoding.
	// Do not raise QImageReader's process-wide allocation limit for an export.
	if (source.size() > 128 * 1024 * 1024)
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The image source exceeds the 128 MiB EPUB conversion limit. Use a smaller export copy."), {}, {} };
	const QByteArray bytes = source.readAll();
	if (bytes.isEmpty() || bytes.size() != source.size())
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The linked image file is empty or could not be read completely."), {}, {} };
	QBuffer buffer;
	buffer.setData(bytes);
	if (!buffer.open(QIODevice::ReadOnly))
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The linked image could not be inspected."), {}, {} };
	QImageReader reader(&buffer);
	reader.setDecideFormatFromContent(true);
	const bool psd = bytes.startsWith("8BPS");
	QXmlStreamReader svgProbe(bytes.left(4096));
	while (!svgProbe.atEnd() && !svgProbe.isStartElement()) svgProbe.readNext();
	const bool rasterMagic = psd || bytes.startsWith("\x89PNG") || bytes.startsWith("\xff\xd8") ||
		bytes.startsWith("GIF8") || bytes.startsWith("BM") || bytes.startsWith("RIFF") ||
		bytes.startsWith("II*\0") || bytes.startsWith("MM\0*");
	const bool svg = !rasterMagic && ((svgProbe.isStartElement() && svgProbe.name() == QLatin1String("svg")) ||
		QFileInfo(item->externalFile()).suffix().compare(QLatin1String("svg"), Qt::CaseInsensitive) == 0);
	QImage svgPixels;
	int svgSampleScale = 1;
	if (svg) {
		double cropExtent = 0;
		if (useFrameCrop && std::isfinite(item->imageXScale()) && std::isfinite(item->imageYScale()) &&
			item->imageXScale() > 0 && item->imageYScale() > 0 && std::isfinite(item->width()) && std::isfinite(item->height()) && std::isfinite(item->rotation())) {
			QTransform rotation;if(!fixedFrame)rotation.rotate(item->rotation());const auto bounds=rotation.mapRect(QRectF(0,0,item->width(),item->height()));
			cropExtent=std::max(bounds.width(),bounds.height())/std::min(item->imageXScale(),item->imageYScale());
		}
		const double minimumScale=patternSource?patternDensity*std::max(item->imageXScale(),item->imageYScale()):
			fixedFrame?std::max(1.0,frameDensity*std::max(item->imageXScale(),item->imageYScale())):1;
		QString problem; svgPixels = EpubSvg::decode(bytes, problem, cropExtent, &svgSampleScale, minimumScale);
		if (svgPixels.isNull()) return {EpubReadingOrder::Status::UnsupportedContent, problem, {}, {}};
	}
	EpubPsd::Result psdSource;
	if (psd) {
		if (item->pixm.imgInfo.isRequest)
			return {EpubReadingOrder::Status::UnsupportedContent,
				QStringLiteral("PSD EPUB conversion cannot infer custom layer/channel selections. Use a flattened export copy; source settings are unchanged."), {}, {}};
		psdSource = EpubPsd::decode(bytes);
		if (!psdSource.ready()) return {EpubReadingOrder::Status::UnsupportedContent, psdSource.detail, {}, {}};
	}
	if (!psd && !svg && !reader.canRead())
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The image source is not readable with the installed image codecs. Use PNG, JPEG, BMP, a single-frame GIF/WebP, a single-image TIFF or a supported flattened PSD: 8-bit RGB/indexed/grayscale/Lab/profile-tagged CMYK, or bounded raw/RLE/ZIP 16/32-bit RGB/grayscale or 16-bit Lab/profile-tagged CMYK for EPUB."), {}, {} };
	const QByteArray format = svg ? QByteArrayLiteral("svg") : psd ? QByteArrayLiteral("psd") : reader.format().toLower();
	const QString mediaType = format == QByteArrayLiteral("png") ? QStringLiteral("image/png")
		: format == QByteArrayLiteral("jpeg") || format == QByteArrayLiteral("jpg")
			? QStringLiteral("image/jpeg") : QString();
	const bool tiff = format == QByteArrayLiteral("tiff") || format == QByteArrayLiteral("tif");
	const bool webp = format == QByteArrayLiteral("webp");
	if (mediaType.isEmpty() && format != QByteArrayLiteral("bmp") && format != QByteArrayLiteral("gif") && !tiff && !webp && !psd && !svg)
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("This image format is not supported by EPUB conversion. Use PNG, JPEG, BMP, a single-frame GIF/WebP, a single-image TIFF or a supported flattened PSD: 8-bit RGB/indexed/grayscale/Lab/profile-tagged CMYK, or bounded raw/RLE/ZIP 16/32-bit RGB/grayscale or 16-bit Lab/profile-tagged CMYK."), {}, {} };
	if (format == QByteArrayLiteral("gif") && reader.imageCount() != 1)
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("Animated or indeterminate GIF content cannot be reduced to a still image automatically. Choose a single-frame export copy."), {}, {} };
	if (webp && (reader.supportsAnimation() || reader.imageCount() != 1))
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("Animated or indeterminate WebP content cannot be reduced to a still image automatically. Choose a single-frame export copy."), {}, {} };
	// Native TIFF import can composite directories as layers, not pages. Taking
	// just QImageReader's first directory would silently change that appearance.
	// Request-specific layer visibility is likewise not a source-file snapshot.
	if (tiff && (reader.imageCount() != 1 || item->pixm.imgInfo.isRequest))
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("Multi-directory TIFF or custom TIFF layer selections need an explicit flattened export copy. EPUB conversion will not silently choose the first directory."), {}, {} };
	const QSize sourceSize = svg ? svgPixels.size() : psd ? psdSource.pixelSize() : reader.size();
	if (sourceSize.width() <= 0 || sourceSize.height() <= 0 || sourceSize.width() > 32768 ||
		sourceSize.height() > 32768 || qint64(sourceSize.width()) * sourceSize.height() > 64000000)
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The image dimensions are invalid or exceed the EPUB decode limit (32768 px per side, 64 million pixels). Use a smaller export copy."), {}, {} };
	// Native JPEG import applies EXIF orientation before frame offsets/effects.
	// Use the same upright pixel coordinates for export-local crop conversion;
	// otherwise camera rotations/mirrors crop the wrong part of the source.
	// Do not alter original-byte PNG/JPEG export or other codecs' policies.
	if (useFrameCrop && mediaType == QLatin1String("image/jpeg"))
		reader.setAutoTransform(true);
	QImage decoded = svg ? svgPixels : psd ? psdSource.image : reader.read();
	if(psd && !psdSource.labSamples.isEmpty()) {
		QString problem;decoded=convertEpubLab(psdSource,problem);
		if(decoded.isNull())return {EpubReadingOrder::Status::UnsupportedContent,problem,{},{}};
	}
	if(psd && !psdSource.grayIcc.isEmpty()) {
		QString problem;decoded=convertEpubGrayIcc(psdSource,problem);
		if(decoded.isNull())return {EpubReadingOrder::Status::UnsupportedContent,problem,{},{}};
	}
	if(psd && !psdSource.cmykIcc.isEmpty()) {
		QString problem;decoded=convertEpubCmykIcc(psdSource,problem);
		if(decoded.isNull())return {EpubReadingOrder::Status::UnsupportedContent,problem,{},{}};
	}
	if (decoded.isNull())
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The image source could not be decoded completely."), {}, {} };
	QByteArray outputBytes = bytes;
	QString outputMediaType = mediaType;
	int outputPixelWidth = decoded.width();
	if (mediaType.isEmpty() && !useFrameCrop)
	{
		const QImage converted = epubRgbPixels(decoded);
		outputBytes.clear();
		QBuffer convertedBuffer(&outputBytes);
		if (converted.isNull() || !convertedBuffer.open(QIODevice::WriteOnly) || !converted.save(&convertedBuffer, "PNG"))
			return { EpubReadingOrder::Status::UnsupportedContent,
				QStringLiteral("The image could not be converted to EPUB-safe PNG."), {}, {} };
		outputMediaType = QStringLiteral("image/png");
	}
	if (useFrameCrop || patternSource)
	{
		if (svg && svgSampleScale > 1 && std::any_of(item->effectsInUse.cbegin(), item->effectsInUse.cend(), [](const auto& effect) { return effect.effectCode == ImageEffect::EF_BLUR || effect.effectCode == ImageEffect::EF_SHARPEN; }))
			return {EpubReadingOrder::Status::UnsupportedContent, QStringLiteral("Spatial SVG image effects need a prepared source-resolution PNG copy; export will not silently apply intrinsic-pixel blur/sharpen radii to oversampled vectors. Native SVG and print settings remain unchanged."), {}, {}};
		QImage converted = epubRgbPixels(decoded);
		if (converted.isNull())
			return { EpubReadingOrder::Status::UnsupportedContent,
				QStringLiteral("The image colour profile could not be converted to sRGB for EPUB cropping."), {}, {} };
		QString problem;
		converted = applyEpubImageEffects(item, converted, problem);
		if (converted.isNull())
			return { EpubReadingOrder::Status::UnsupportedContent, problem, {}, {} };
		const QImage cropped = patternSource ? converted : renderEpubImageCrop(item, converted, problem, svgSampleScale, fixedFrame, frameDensity);
		if (cropped.isNull())
			return { EpubReadingOrder::Status::UnsupportedContent, problem, {}, {} };
		outputPixelWidth = cropped.width();
		outputBytes.clear();
		QBuffer croppedBuffer(&outputBytes);
		if (!croppedBuffer.open(QIODevice::WriteOnly) || !cropped.save(&croppedBuffer, "PNG"))
			return { EpubReadingOrder::Status::UnsupportedContent,
				QStringLiteral("The EPUB frame crop could not be encoded as PNG."), {}, {} };
		outputMediaType = QStringLiteral("image/png");
	}
	EpubExport::Block block;
	block.kind = EpubExport::BlockKind::Image;
	block.text = altText;
	block.imageAltLanguage = altLanguage;
	block.imageIndex = 0; // Caller replaces this when appending to a Book.
	block.caption = caption;
	block.captionAlignment = static_cast<EpubExport::TextAlignment>(captionAlignment);
	block.captionSizePercent = captionSizePercent;
	block.decorative = decorative;
	block.imageWidthPercent = widthPercent;
	const double displayWidth = svg && !fixedFrame ? double(outputPixelWidth)/svgSampleScale : 0;
	return { EpubReadingOrder::Status::Ready, {}, block, { outputBytes, outputMediaType, {}, displayWidth }, useFrameCrop,
		psd && psdSource.grayscale && psdSource.grayIcc.isEmpty(), psd && !psdSource.grayIcc.isEmpty(), psd && !psdSource.cmykIcc.isEmpty(), psd && !psdSource.labSamples.isEmpty(), svg };
}
}

ImageFrameResult extractLinkedImageFrame(const PageItem* item, const QString& altText)
{
	return extractLinkedImageFrameImpl(item, altText, false);
}

ImageFrameResult extractLinkedImageFrame(const PageItem* item)
{
	if (item && !item->getObjectAttributes(imageDecorativeAttributeName()).isEmpty() && !savedImageDecorative(item))
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The image frame has an invalid EPUB decorative flag."), {}, {} };
	if (item && !item->getObjectAttributes(imageAltAttributeName()).isEmpty() && savedImageAltText(item).isEmpty())
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The image frame has an invalid EPUB description."), {}, {} };
	return extractLinkedImageFrameImpl(item, effectiveImageAltText(item), savedImageDecorative(item));
}

QString savedImageAltText(const PageItem* item)
{
	return savedImageText(item, imageAltAttributeName());
}

QString effectiveImageAltText(const PageItem* item)
{
	if (!item || savedImageDecorative(item))
		return {};
	const QString description = savedImageAltText(item);
	if (!description.isEmpty() || !item->getObjectAttributes(imageAltAttributeName()).isEmpty())
		return description;
	// Never expose a full path or a generated temporary name for embedded data.
	if (!item->isImageFrame() || item->isImageInline() || item->Pfile.isEmpty())
		return {};
	const QString name = QFileInfo(item->Pfile).fileName();
	return validAltText(name) ? name : QString();
}

bool setSavedImageAltText(PageItem* item, const QString& altText)
{
	return setSavedImageText(item, altText, imageAltAttributeName());
}

QString savedImageAltLanguage(const PageItem* item)
{
	return savedImageText(item, imageAltLanguageAttributeName());
}

bool setSavedImageAltLanguage(PageItem* item, const QString& language)
{
	if (!item || !item->isImageFrame() || item->isMasterItem() || !EpubExport::validImageAltLanguage(language) ||
		(!language.isEmpty() && savedImageDecorative(item))) return false;
	ObjAttrVector after;
	if (!language.isEmpty())
	{
		ObjectAttribute attribute;
		attribute.name = imageAltLanguageAttributeName();
		attribute.type = QStringLiteral("String");
		attribute.value = language;
		after.append(attribute);
	}
	if (writePublicationAttribute(item, imageAltLanguageAttributeName(), after)) item->doc()->changed();
	return true;
}

bool savedImageDecorative(const PageItem* item)
{
	if (!item || !item->isImageFrame())
		return false;
	const auto attributes = item->getObjectAttributes(imageDecorativeAttributeName());
	return attributes.size() == 1 && attributes.first().type == QLatin1String("Boolean") &&
		attributes.first().value == QLatin1String("true");
}

bool setSavedImageDecorative(PageItem* item, bool decorative)
{
	if (!item || !item->isImageFrame() || item->isMasterItem() ||
		(decorative && (!item->getObjectAttributes(imageAltAttributeName()).isEmpty() ||
			!item->getObjectAttributes(imageCaptionAttributeName()).isEmpty())))
		return false;
	const auto previous = item->getObjectAttributes(imageDecorativeAttributeName());
	if ((decorative && savedImageDecorative(item)) || (!decorative && previous.isEmpty()))
		return true;
	ObjAttrVector attributes = *item->getObjectAttributes();
	for (auto it = attributes.begin(); it != attributes.end();)
	{
		if (it->name == imageDecorativeAttributeName())
			it = attributes.erase(it);
		else
			++it;
	}
	if (decorative)
	{
		ObjectAttribute attribute;
		attribute.name = imageDecorativeAttributeName();
		attribute.type = QStringLiteral("Boolean");
		attribute.value = QStringLiteral("true");
		attributes.append(attribute);
	}
	item->setObjectAttributes(&attributes);
	item->doc()->changed();
	return true;
}

QVector<PageItem*> imageAccessibilityItems(const ScribusDoc& document)
{
	QVector<PageItem*> result;
	QSet<PageItem*> seen;
	for (PageItemIterator it(&document, PageItemIterator::IterateInDocItems |
		PageItemIterator::IterateInFrameItems | PageItemIterator::IterateInGroups); *it; ++it)
	{
		auto* image = *it;
		if (seen.contains(image) || !image->isImageFrame() || image->isLatexFrame() || image->isMasterItem())
			continue;
		seen.insert(image);
		result.append(image);
	}
	return result;
}

bool applyImageAccessibility(ScribusDoc& document, const QVector<ImageAccessibilityEdit>& edits, QString* error)
{
	if (error)
		error->clear();
	const auto images = imageAccessibilityItems(document);
	const QSet<PageItem*> current(images.cbegin(), images.cend());
	QSet<PageItem*> seen;
	for (const auto& edit : edits)
	{
		auto* image = edit.image.data();
		QString problem;
		if (!current.contains(image) || seen.contains(image))
			problem = QObject::tr("An image was removed, belongs to another document, or occurs twice. Reopen image review.");
		else if (!edit.description.isEmpty() && !validAltText(edit.description))
			problem = QObject::tr("Image '%1' needs a valid text description; whitespace alone is not a description.").arg(image->itemName());
		else if (edit.language && !EpubExport::validImageAltLanguage(*edit.language))
			problem = QObject::tr("Image '%1' needs a valid description language tag (te, ar, en-US), or an empty value to inherit.").arg(image->itemName());
		else if (edit.decorative && (!edit.description.isEmpty() || !image->getObjectAttributes(imageCaptionAttributeName()).isEmpty()))
			problem = QObject::tr("Image '%1': clear its description and visible caption before choosing Decorative.").arg(image->itemName());
		if (!problem.isEmpty())
		{
			if (error)
				*error = problem;
			return false;
		}
		seen.insert(image);
	}
	UndoTransaction transaction;
	if (!document.isLoading() && UndoManager::undoEnabled() && !edits.isEmpty())
		transaction = UndoManager::instance()->beginTransaction(QObject::tr("EPUB Images"), nullptr,
			QObject::tr("Edit Image Descriptions and Roles"));
	bool changed = false;
	for (const auto& edit : edits)
	{
		ObjAttrVector description, role;
		if (!edit.description.isEmpty())
		{
			ObjectAttribute attribute;
			attribute.name = imageAltAttributeName();
			attribute.type = QStringLiteral("String");
			attribute.value = edit.description;
			description.append(attribute);
		}
		if (edit.decorative)
		{
			ObjectAttribute attribute;
			attribute.name = imageDecorativeAttributeName();
			attribute.type = QStringLiteral("Boolean");
			attribute.value = QStringLiteral("true");
			role.append(attribute);
		}
		changed |= writePublicationAttribute(edit.image, imageAltAttributeName(), description);
		changed |= writePublicationAttribute(edit.image, imageDecorativeAttributeName(), role);
		if (edit.language)
		{
			ObjAttrVector language;
			if (!edit.language->isEmpty())
			{
				ObjectAttribute attribute;
				attribute.name = imageAltLanguageAttributeName();
				attribute.type = QStringLiteral("String");
				attribute.value = *edit.language;
				language.append(attribute);
			}
			changed |= writePublicationAttribute(edit.image, imageAltLanguageAttributeName(), language);
		}
	}
	if (transaction)
		transaction.commit();
	if (changed)
		document.changed();
	return true;
}

QString savedImageCaption(const PageItem* item)
{
	return savedImageText(item, imageCaptionAttributeName());
}

bool setSavedImageCaption(PageItem* item, const QString& caption)
{
	if (!setSavedImageText(item, caption, imageCaptionAttributeName()))
		return false;
	return !caption.isEmpty() ||
		(setSavedImageCaptionAlignment(item, 0) && setSavedImageCaptionSizePercent(item, 0));
}

int savedTableHeaderColumns(const PageItem* item)
{
	const auto* table = item ? item->asTable() : nullptr;
	if (!table) return -1;
	const auto attributes = item->getObjectAttributes(QStringLiteral("scribus:epub-table-header-columns"));
	if (attributes.isEmpty()) return 0;
	if (attributes.size() != 1 || attributes.first().type != QLatin1String("Integer")) return -1;
	bool ok = false;
	const int value = attributes.first().value.toInt(&ok);
	return ok && value >= 0 && value <= table->columns() && value <= 100 ? value : -1;
}

bool setSavedTableHeaderColumns(PageItem* item, int columns)
{
	const auto* table = item ? item->asTable() : nullptr;
	if (!table || table->isMasterItem() || table->columns() < 1 || table->columns() > 100 ||
		table->rows() < 1 || table->rows() > 1000 || qint64(table->rows()) * table->columns() > 10000 ||
		columns < 0 || columns > table->columns()) return false;
	// No cell may be both a row header and data. Never alter a native merge
	// merely to make export metadata valid.
	for (int row = 0; row < table->rows(); ++row)
		for (int column = 0; column < columns; ++column)
		{
			const auto cell = table->cellAt(row, column);
			if (!cell.isValid() || cell.column() + cell.columnSpan() > columns) return false;
		}
	ObjAttrVector after;
	if (columns > 0)
	{
		ObjectAttribute attribute;
		attribute.name = QStringLiteral("scribus:epub-table-header-columns");
		attribute.type = QStringLiteral("Integer");
		attribute.value = QString::number(columns);
		after.append(attribute);
	}
	if (writePublicationAttribute(item, QStringLiteral("scribus:epub-table-header-columns"), after))
		item->doc()->changed();
	return true;
}

int savedImageCaptionAlignment(const PageItem* item)
{
	if (!item || !item->isImageFrame())
		return -1;
	const auto attributes = item->getObjectAttributes(imageCaptionAlignmentAttributeName());
	if (attributes.isEmpty())
		return 0;
	if (attributes.size() != 1 || attributes.first().type != QLatin1String("Integer"))
		return -1;
	bool valid = false;
	const int value = attributes.first().value.toInt(&valid);
	return valid && value >= 1 && value <= 3 ? value : -1;
}

bool setSavedImageCaptionAlignment(PageItem* item, int alignment)
{
	if (!item || !item->isImageFrame() || item->isMasterItem() ||
		alignment < 0 || alignment > 3 ||
		(alignment > 0 && savedImageCaption(item).isEmpty()))
		return false;
	const auto previous = item->getObjectAttributes(imageCaptionAlignmentAttributeName());
	if ((alignment == 0 && previous.isEmpty()) ||
		(alignment > 0 && previous.size() == 1 &&
			previous.first().type == QLatin1String("Integer") &&
			previous.first().value == QString::number(alignment)))
		return true;
	ObjAttrVector attributes = *item->getObjectAttributes();
	for (auto it = attributes.begin(); it != attributes.end();)
	{
		if (it->name == imageCaptionAlignmentAttributeName())
			it = attributes.erase(it);
		else
			++it;
	}
	if (alignment > 0)
	{
		ObjectAttribute attribute;
		attribute.name = imageCaptionAlignmentAttributeName();
		attribute.type = QStringLiteral("Integer");
		attribute.value = QString::number(alignment);
		attributes.append(attribute);
	}
	item->setObjectAttributes(&attributes);
	item->doc()->changed();
	return true;
}

int savedImageCaptionSizePercent(const PageItem* item)
{
	if (!item || !item->isImageFrame())
		return -1;
	const auto attributes = item->getObjectAttributes(imageCaptionSizeAttributeName());
	if (attributes.isEmpty())
		return 0;
	if (attributes.size() != 1 || attributes.first().type != QLatin1String("Integer"))
		return -1;
	bool valid = false;
	const int value = attributes.first().value.toInt(&valid);
	return valid && value >= 50 && value <= 200 ? value : -1;
}

bool setSavedImageCaptionSizePercent(PageItem* item, int sizePercent)
{
	if (!item || !item->isImageFrame() || item->isMasterItem() ||
		(sizePercent != 0 && (sizePercent < 50 || sizePercent > 200)) ||
		(sizePercent != 0 && savedImageCaption(item).isEmpty()))
		return false;
	const auto previous = item->getObjectAttributes(imageCaptionSizeAttributeName());
	if ((sizePercent == 0 && previous.isEmpty()) ||
		(sizePercent != 0 && previous.size() == 1 &&
			previous.first().type == QLatin1String("Integer") &&
			previous.first().value == QString::number(sizePercent)))
		return true;
	ObjAttrVector attributes = *item->getObjectAttributes();
	for (auto it = attributes.begin(); it != attributes.end();)
	{
		if (it->name == imageCaptionSizeAttributeName())
			it = attributes.erase(it);
		else
			++it;
	}
	if (sizePercent != 0)
	{
		ObjectAttribute attribute;
		attribute.name = imageCaptionSizeAttributeName();
		attribute.type = QStringLiteral("Integer");
		attribute.value = QString::number(sizePercent);
		attributes.append(attribute);
	}
	item->setObjectAttributes(&attributes);
	item->doc()->changed();
	return true;
}

int savedImageWidthPercent(const PageItem* item)
{
	if (!item || !item->isImageFrame())
		return -1;
	const auto attributes = item->getObjectAttributes(imageWidthAttributeName());
	if (attributes.isEmpty())
		return 0;
	if (attributes.size() != 1 || attributes.first().type != QLatin1String("Integer"))
		return -1;
	bool valid = false;
	const int value = attributes.first().value.toInt(&valid);
	return valid && value >= 1 && value <= 100 ? value : -1;
}

bool setSavedImageWidthPercent(PageItem* item, int widthPercent)
{
	if (!item || !item->isImageFrame() || item->isMasterItem() ||
		widthPercent < 0 || widthPercent > 100)
		return false;
	const auto previous = item->getObjectAttributes(imageWidthAttributeName());
	if ((widthPercent == 0 && previous.isEmpty()) ||
		(widthPercent > 0 && previous.size() == 1 &&
			previous.first().type == QLatin1String("Integer") &&
			previous.first().value == QString::number(widthPercent)))
		return true;
	ObjAttrVector attributes = *item->getObjectAttributes();
	for (auto it = attributes.begin(); it != attributes.end();)
	{
		if (it->name == imageWidthAttributeName())
			it = attributes.erase(it);
		else
			++it;
	}
	if (widthPercent > 0)
	{
		ObjectAttribute attribute;
		attribute.name = imageWidthAttributeName();
		attribute.type = QStringLiteral("Integer");
		attribute.value = QString::number(widthPercent);
		attributes.append(attribute);
	}
	item->setObjectAttributes(&attributes);
	item->doc()->changed();
	return true;
}

bool savedUseImageFrameCrop(const PageItem* item)
{
	if (!item || !item->isImageFrame())
		return false;
	const auto attributes = item->getObjectAttributes(imageFrameCropAttributeName());
	return attributes.size() == 1 && attributes.first().type == QLatin1String("Boolean") &&
		attributes.first().value == QLatin1String("true");
}

bool setSavedUseImageFrameCrop(PageItem* item, bool enabled)
{
	if (!item || !item->isImageFrame() || item->isMasterItem())
		return false;
	const auto previous = item->getObjectAttributes(imageFrameCropAttributeName());
	if ((enabled && savedUseImageFrameCrop(item)) || (!enabled && previous.isEmpty()))
		return true;
	ObjAttrVector attributes = *item->getObjectAttributes();
	for (auto it = attributes.begin(); it != attributes.end();)
	{
		if (it->name == imageFrameCropAttributeName())
			it = attributes.erase(it);
		else
			++it;
	}
	if (enabled)
	{
		ObjectAttribute attribute;
		attribute.name = imageFrameCropAttributeName();
		attribute.type = QStringLiteral("Boolean");
		attribute.value = QStringLiteral("true");
		attributes.append(attribute);
	}
	item->setObjectAttributes(&attributes);
	item->doc()->changed();
	return true;
}

int savedOrder(const PageItem* root)
{
	if (!root)
		return -1;
	const auto attributes = root->getObjectAttributes(orderAttributeName());
	if (attributes.isEmpty())
		return -1;
	if (attributes.size() != 1)
		return -2;
	bool valid = false;
	const int rank = attributes.first().value.toInt(&valid);
	return valid && rank > 0 ? rank : -2;
}

int savedFixedPageOrder(const PageItem* item)
{
	if(!item)return -1;const auto attributes=item->getObjectAttributes(fixedOrderAttributeName());
	if(attributes.isEmpty())return -1;if(attributes.size()!=1 || attributes.first().type!=QLatin1String("Integer"))return -2;
	bool ok=false;const int rank=attributes.first().value.toInt(&ok);return ok&&rank>0&&rank<=100000?rank:-2;
}

namespace
{
QString fixedMasterOrderName(const ScPage* page)
{ return QStringLiteral("scribus:epub-fixed-master-order:")+page->epubOrderId(); }

int fixedRank(const PageItem* item,const QString& name)
{
	const auto attributes=item->getObjectAttributes(name);if(attributes.isEmpty())return -1;
	if(attributes.size()!=1||attributes.first().type!=QLatin1String("Integer"))return -2;
	bool ok=false;const int rank=attributes.first().value.toInt(&ok);return ok&&rank>0&&rank<=100000?rank:-2;
}
}

int savedFixedPageOrderForPage(const PageItem* item,const ScPage* page)
{
	if(!item||!page||!item->doc()||page->doc()!=item->doc()||!item->doc()->DocPages.contains(const_cast<ScPage*>(page)))return -2;
	if(item->doc()->MasterItems.contains(const_cast<PageItem*>(item)))return fixedRank(item,fixedMasterOrderName(page));
	const int index=item->doc()->DocPages.indexOf(const_cast<ScPage*>(page));
	return item->doc()->DocItems.contains(const_cast<PageItem*>(item))&&item->OwnPage==index?savedFixedPageOrder(item):-2;
}

FixedPageOrder fixedPageOrder(const ScribusDoc& document,int pageIndex)
{
	FixedPageOrder result;
	const auto fail=[&](const QString& why){result.problem=why;return result;};
	if(document.masterPageMode()||pageIndex<0||pageIndex>=document.DocPages.size()||!document.DocPages[pageIndex]||document.DocItems.size()+document.MasterItems.size()>100000)
		return fail(QStringLiteral("Choose a physical document page outside master editing."));
	QSet<QString> pageIds;for(const auto* page:document.DocPages){if(!page||page->epubOrderId().isEmpty()||pageIds.contains(page->epubOrderId()))return fail(QStringLiteral("Physical page reading-order identities are missing or duplicated. Repair the page identities before saving order."));pageIds.insert(page->epubOrderId());}
	const auto* page=document.DocPages[pageIndex];const int masterIndex=document.MasterNames.value(page->masterPageName(),-1);
	const ScPage* master=masterIndex>=0&&masterIndex<document.MasterPages.size()?document.MasterPages[masterIndex]:nullptr;
	const auto masterName=fixedMasterOrderName(page);QSet<PageItem*> masterRoots,allRoots;QHash<PageItem*,int> stored;
	const auto add=[&](PageItem* item,bool isMaster){
		if(!item||item->doc()!=&document||item->Parent||item->isEmbedded||allRoots.contains(item))return false;
		allRoots.insert(item);const int rank=isMaster?fixedRank(item,masterName):savedFixedPageOrder(item);result.custom|=rank!=-1;
		const auto* layer=document.Layers.layerByID(item->m_layerID);if(!layer)return false;
		if(item->printEnabled()&&layer->isPrintable){result.items.append(item);stored.insert(item,rank);if(isMaster)masterRoots.insert(item);}return true;
	};
	const auto belongsToMaster=[&](const PageItem* item){return master&&item&&(item->OwnPage==masterIndex||(item->OwnPage==-1&&item->OnMasterPage==page->masterPageName()));};
	for(auto* item:page->FromMaster)if(!item||!master||!document.MasterItems.contains(item)||!belongsToMaster(item)||!add(item,true))
		return fail(QStringLiteral("Applied master references or root ownership are stale. Reapply the master before ordering."));
	for(auto* item:document.MasterItems)if(item){
		const int rank=fixedRank(item,masterName);result.custom|=rank!=-1;
		if(belongsToMaster(item)&&(item->printEnabled()||item->textFlowAroundObject())&&!allRoots.contains(item))return fail(QStringLiteral("Applied master content is incomplete. Reapply the master before ordering."));
	}
	for(auto* item:document.DocItems)if(item&&item->OwnPage==pageIndex&&!add(item,false))return fail(QStringLiteral("A normal-page root has invalid or foreign ownership."));
	if(result.items.isEmpty())return fail(QStringLiteral("This page has no print-enabled page or master objects to order."));
	QHash<PageItem*,QPointF> positions;
	for(auto* item:result.items){const auto* origin=masterRoots.contains(item)&&!item->ChangedMasterItem?master:page;const QPointF p(item->xPos()-origin->xOffset(),item->yPos()-origin->yOffset());if(!std::isfinite(p.x())||!std::isfinite(p.y()))return fail(QStringLiteral("A page object has non-finite coordinates."));positions.insert(item,p);}
	QSet<int> ranks;result.validSavedOrder=result.custom;
	for(auto* item:result.items){const int rank=stored.value(item,-1);if(rank<1||rank>result.items.size()||ranks.contains(rank))result.validSavedOrder=false;ranks.insert(rank);}
	for(auto* item:document.DocItems)if(item&&item->OwnPage==pageIndex&&(!item->printEnabled()||!document.Layers.layerByID(item->m_layerID)->isPrintable)&&savedFixedPageOrder(item)!=-1)result.validSavedOrder=false;
	for(auto* item:document.MasterItems)if(item&&fixedRank(item,masterName)!=-1&&!masterRoots.contains(item))result.validSavedOrder=false;

	// Cache complete chain topology once, including members on other pages.
	QHash<const PageItem*,const PageItem*> heads;
	QHash<const PageItem*,QVector<const PageItem*>> chains;
	QSet<const PageItem*> chainNodes;
	const auto headFor=[&](const PageItem* frame)->const PageItem*{
		if(heads.contains(frame))return heads.value(frame);
		QSet<const PageItem*> seen;const auto* head=frame;
		while(head&&head->prevInChain()){
			if(head->doc()!=&document||seen.contains(head)||seen.size()>=8192||head->prevInChain()->nextInChain()!=head)return nullptr;
			seen.insert(head);head=head->prevInChain();
		}
		seen.clear();QVector<const PageItem*> chain;const PageItem* previous=nullptr;
		for(auto* f=head;f;f=f->nextInChain()){
			if(f->doc()!=&document||!f->isTextFrame()||seen.contains(f)||f->prevInChain()!=previous||seen.size()>=8192)return nullptr;
			seen.insert(f);chainNodes.insert(f);if(chainNodes.size()>8192)return nullptr;chain.append(f);previous=f;
		}
		if(!seen.contains(frame))return nullptr;
		for(const auto* f:chain)heads.insert(f,head);chains.insert(head,chain);return head;
	};
	QSet<const PageItem*> seen,scannedStories;QHash<const PageItem*,PageItem*> owners;QSet<const PageItem*> linkedHeads;qint64 textUnits=0;
	std::function<bool(const PageItem*,PageItem*,int)> inspect=[&](const PageItem* item,PageItem* root,int depth){
		if(!item||item->doc()!=&document||depth>16||seen.contains(item)||seen.size()>=8192)return false;seen.insert(item);owners.insert(item,root);
		const PageItem* story=item;
		if(item->isInChain()){story=headFor(item);if(!story)return false;linkedHeads.insert(story);}
		for(const auto* child:item->groupItemList)if(!inspect(child,root,depth+1))return false;
		if(const auto* table=item->asTable())for(const auto* child:table->getChildren())if(!inspect(child,root,depth+1))return false;
		if(!scannedStories.contains(story)){
			scannedStories.insert(story);textUnits+=story->itemText.length();if(textUnits>4*1024*1024)return false;
			const auto text=story->itemText.text(0,story->itemText.length());
			for(int p=text.indexOf(SpecialChars::OBJECT);p>=0;p=text.indexOf(SpecialChars::OBJECT,p+1)){if(story->itemText.hasMark(p)){if(story->itemText.hasObject(p))return false;continue;}if(!story->itemText.hasObject(p)||!inspect(story->itemText.object(p).getPageItem(story->doc()),root,depth+1))return false;}
		}return true;
	};
	for(auto* item:result.items)if(!inspect(item,item,0))return fail(QStringLiteral("The page/story graph is shared,cyclic,foreign or exceeds 8192 nodes,16 levels or four million source text units."));
	const auto ownerFor=[&](const PageItem* frame)->PageItem*{
		if(owners.contains(frame))return owners.value(frame);
		QSet<const PageItem*> visited;const auto* root=frame;
		while(root&&root->Parent){if(root->doc()!=&document||visited.contains(root)||visited.size()>=16)return nullptr;visited.insert(root);root=root->Parent;}
		return root&&root->doc()==&document&&!root->isEmbedded&&(document.DocItems.contains(const_cast<PageItem*>(root))||document.MasterItems.contains(const_cast<PageItem*>(root)))?const_cast<PageItem*>(root):nullptr;
	};
	QHash<const PageItem*,QVector<PageItem*>> chainRoots;QHash<PageItem*,const PageItem*> crossOwner;
	for(const auto* head:linkedHeads){
		QVector<PageItem*> sequence;QSet<PageItem*> visitedRoots;bool isMaster=false;bool first=true;int previousPage=-1;
		for(const auto* frame:chains.value(head)){
			auto* root=ownerFor(frame);const auto* layer=root?document.Layers.layerByID(root->m_layerID):nullptr;const bool memberMaster=root&&document.MasterItems.contains(root);
			if(!root||!root->printEnabled()||!frame->printEnabled()||!layer||!layer->isPrintable||frame->itemText.length()!=head->itemText.length())return fail(QStringLiteral("A linked story has hidden,unowned or inconsistent members."));
			if(first){isMaster=memberMaster;first=false;}else if(isMaster!=memberMaster)return fail(QStringLiteral("A linked story crosses normal/master ownership."));
			if(isMaster){if(!belongsToMaster(root)||!masterRoots.contains(root))return fail(QStringLiteral("A linked master story crosses applied master ownership."));}
			else{if(root->OwnPage<0||root->OwnPage>=document.DocPages.size()||root->OwnPage<previousPage)return fail(QStringLiteral("A linked story flows backwards across physical pages. Fixed page order cannot change spine flow."));previousPage=root->OwnPage;}
			if(stored.contains(root)&&(sequence.isEmpty()||sequence.last()!=root)){
				if(visitedRoots.contains(root))return fail(QStringLiteral("A linked story revisits a page root. Interleaved group/story order needs additional mapping."));
				sequence.append(root);visitedRoots.insert(root);
			}
		}
		if(sequence.size()>1){for(auto* root:sequence){if(crossOwner.contains(root)&&crossOwner.value(root)!=head)return fail(QStringLiteral("Multiple cross-root stories share one page root. Separate their order before export."));crossOwner.insert(root,head);}chainRoots.insert(head,sequence);}
	}
	const bool legacy=std::all_of(result.items.cbegin(),result.items.cend(),[](const auto* item){return savedOrder(item)>0;})&&[&](){QSet<int> unique;for(const auto* item:result.items)unique.insert(savedOrder(item));return unique.size()==result.items.size();}();
	const auto sortItems=[&](bool custom){std::stable_sort(result.items.begin(),result.items.end(),[&](const auto* a,const auto* b){
		if(custom)return stored.value(const_cast<PageItem*>(a))<stored.value(const_cast<PageItem*>(b));if(legacy)return savedOrder(a)<savedOrder(b);
		const auto pa=positions.value(const_cast<PageItem*>(a)),pb=positions.value(const_cast<PageItem*>(b));if(pa.y()!=pb.y())return pa.y()<pb.y();if(pa.x()!=pb.x())return pa.x()<pb.x();
		const auto* la=document.Layers.layerByID(a->m_layerID);const auto* lb=document.Layers.layerByID(b->m_layerID);const int va=la?la->Level:std::numeric_limits<int>::min(),vb=lb?lb->Level:std::numeric_limits<int>::min();
		if(va!=vb)return va<vb;return masterRoots.contains(const_cast<PageItem*>(a))&&!masterRoots.contains(const_cast<PageItem*>(b));
	});};
	sortItems(result.validSavedOrder);
	if(result.validSavedOrder){for(const auto& sequence:chainRoots){const int start=result.items.indexOf(sequence.first());for(int i=0;i<sequence.size();++i)if(result.items.value(start+i)!=sequence[i])result.validSavedOrder=false;}if(!result.validSavedOrder)sortItems(false);}
	QSet<PageItem*> emitted;QVector<PageItem*> flat;
	for(auto* item:result.items)if(!emitted.contains(item)){
		const auto unit=crossOwner.contains(item)?chainRoots.value(crossOwner.value(item)):QVector<PageItem*>{item};result.units.append(unit);
		for(auto* member:unit){emitted.insert(member);flat.append(member);}
	}
	result.items=flat;return result;
}

bool assignFixedPageOrder(ScribusDoc& document,int pageIndex,const QVector<PageItem*>& order)
{
	if(document.masterPageMode()||pageIndex<0||pageIndex>=document.DocPages.size()||!document.DocPages[pageIndex]||document.DocItems.size()+document.MasterItems.size()>100000)return false;
	const auto* page=document.DocPages[pageIndex];const auto masterName=fixedMasterOrderName(page);
	QSet<QString> pageIds;for(const auto* candidate:document.DocPages){if(!candidate||candidate->epubOrderId().isEmpty()||pageIds.contains(candidate->epubOrderId()))return false;pageIds.insert(candidate->epubOrderId());}
	QSet<const PageItem*> inventory;
	for(const auto* item:document.DocItems)if(item&&item->OwnPage==pageIndex){if(item->doc()!=&document||item->Parent||item->isEmbedded||inventory.contains(item))return false;inventory.insert(item);}
	for(const auto* item:document.MasterItems)if(item){if(item->doc()!=&document||item->Parent||item->isEmbedded||inventory.contains(item))return false;inventory.insert(item);}
	if(!order.isEmpty()){
		const auto plan=fixedPageOrder(document,pageIndex);if(!plan.ready()||order.size()!=plan.items.size())return false;
		QSet<PageItem*> remaining(plan.items.cbegin(),plan.items.cend());for(auto* item:order)if(!remaining.remove(item))return false;
		for(const auto& unit:plan.units){const int start=order.indexOf(unit.first());for(int i=0;i<unit.size();++i)if(order.value(start+i)!=unit[i])return false;}
	}
	UndoTransaction transaction;if(!document.isLoading()&&UndoManager::undoEnabled())transaction=UndoManager::instance()->beginTransaction(QObject::tr("Fixed EPUB Reading Order"),nullptr,QObject::tr("Assign Page Reading Order"));
	QHash<PageItem*,int> ranks;for(int i=0;i<order.size();++i)ranks.insert(order[i],i+1);
	bool changed=false;const auto write=[&](PageItem* item,const QString& name){ObjAttrVector after;if(ranks.contains(item)){ObjectAttribute a;a.name=name;a.type=QStringLiteral("Integer");a.value=QString::number(ranks.value(item));after.append(a);}return writePublicationAttribute(item,name,after);};
	for(auto* item:document.DocItems)if(item&&item->OwnPage==pageIndex)changed|=write(item,fixedOrderAttributeName());
	for(auto* item:document.MasterItems)if(item)changed|=write(item,masterName);
	if(transaction)transaction.commit();if(changed)document.changed();return true;
}

namespace
{
const QString fixedMemberIdName=QStringLiteral("scribus:epub-fixed-member-id");
bool validFixedMemberId(const QString& value)
{const QUuid id(value);return value.size()==36&&!id.isNull()&&id.toString(QUuid::WithoutBraces)==value;}
QString fixedMemberId(const PageItem* item)
{
	const auto attrs=item->getObjectAttributes(fixedMemberIdName);
	return attrs.size()==1&&attrs[0].type==QLatin1String("String")&&validFixedMemberId(attrs[0].value)?attrs[0].value:QString();
}
QString fixedGroupOrderName(const ScPage* page,bool master)
{return master?QStringLiteral("scribus:epub-fixed-master-group-order:")+page->epubOrderId():QStringLiteral("scribus:epub-fixed-group-order");}

struct FixedGroupContext
{
	QString problem;
	QVector<PageItem*> roots;
	QVector<PageItem*> groups;
	QHash<const PageItem*,const PageItem*> parents;
	QSet<const PageItem*> masters;
	FixedGroupContext(const ScribusDoc& doc,int pageIndex)
	{
		if(doc.masterPageMode()||pageIndex<0||pageIndex>=doc.DocPages.size()||!doc.DocPages[pageIndex]||doc.DocItems.size()+doc.MasterItems.size()>100000){problem=QStringLiteral("Choose a physical document page outside master editing.");return;}
		QSet<QString> ids;for(const auto* page:doc.DocPages){if(!page||ids.contains(page->epubOrderId())){problem=QStringLiteral("Physical page identities are missing or duplicated.");return;}ids.insert(page->epubOrderId());}
		const auto* page=doc.DocPages[pageIndex];const int masterIndex=doc.MasterNames.value(page->masterPageName(),-1);
		QSet<const PageItem*> stories,seen; qint64 textUnits=0;
		std::function<bool(PageItem*,const PageItem*,bool,int)> scan=[&](PageItem* item,const PageItem* parent,bool master,int depth){
			if(!item||item->doc()!=&doc||depth>16||seen.contains(item)||seen.size()>=8192)return false;
			seen.insert(item);parents.insert(item,parent);if(master)masters.insert(item);
			if(item->isGroup()){groups.append(item);for(auto* child:item->groupItemList)if(!child||child->Parent!=item||!scan(child,item,master,depth+1))return false;}
			if(auto* table=item->asTable())for(auto* cell:table->getChildren())if(!cell||cell->Parent!=item||doc.DocItems.contains(cell)||doc.MasterItems.contains(cell)||doc.FrameItems.values().contains(cell)||!scan(cell,item,master,depth+1))return false;
			// Shared chain text is scanned once. The original inline group may be
			// referenced by a page story even if it paints in another continuation.
			const PageItem* story=item;QSet<const PageItem*> chain;
			while(story->prevInChain()){if(chain.contains(story)||chain.size()>=8192||story->prevInChain()->doc()!=&doc||story->prevInChain()->nextInChain()!=story)return false;chain.insert(story);story=story->prevInChain();}
			if(!stories.contains(story)){stories.insert(story);textUnits+=story->itemText.length();if(textUnits>4*1024*1024)return false;
				const auto text=story->itemText.text(0,story->itemText.length());for(int p=text.indexOf(SpecialChars::OBJECT);p>=0;p=text.indexOf(SpecialChars::OBJECT,p+1)){if(story->itemText.hasMark(p)){if(story->itemText.hasObject(p))return false;continue;}if(!story->itemText.hasObject(p))return false;auto* object=story->itemText.object(p).getPageItem(item->doc());if(!object||doc.DocItems.contains(object)||doc.MasterItems.contains(object)||!scan(object,item,master,depth+1))return false;}
			}return true;
		};
		const auto root=[&](PageItem* item,bool master){if(!item||item->doc()!=&doc||item->Parent||item->isEmbedded)return false;const auto* layer=doc.Layers.layerByID(item->m_layerID);if(!layer)return false;if(!item->printEnabled()||!layer->isPrintable)return true;roots.append(item);return scan(item,nullptr,master,0);};
		for(auto* item:page->FromMaster)if(masterIndex<0||!item||!doc.MasterItems.contains(item)||(item->OwnPage!=masterIndex&&!(item->OwnPage==-1&&item->OnMasterPage==page->masterPageName()))||!root(item,true)){problem=QStringLiteral("Applied master references or group ownership are inconsistent.");return;}
		for(auto* item:doc.MasterItems)if(item&&item->OwnPage==masterIndex&&(item->printEnabled()||item->textFlowAroundObject())&&!page->FromMaster.contains(item)){problem=QStringLiteral("Reapply the master before reviewing group contents.");return;}
		for(auto* item:doc.DocItems)if(item&&item->OwnPage==pageIndex&&!root(item,false)){problem=QStringLiteral("The page/group/story graph is foreign,shared,cyclic or exceeds 8192 nodes,16 levels or four million text units.");return;}
	}
};

FixedGroupOrder planFixedGroup(const ScribusDoc& doc,int pageIndex,const PageItem* group,const FixedGroupContext& context)
{
	FixedGroupOrder out;out.problem=context.problem;
	if(!out.problem.isEmpty())return out;
	if(!group||group->doc()!=&doc||!group->isGroup()||!context.groups.contains(const_cast<PageItem*>(group))||group->groupItemList.isEmpty()){out.problem=QStringLiteral("Choose an owned group referenced by this physical page or its stories.");return out;}
	out.master=context.masters.contains(group);const auto name=fixedGroupOrderName(doc.DocPages[pageIndex],out.master);const auto attrs=group->getObjectAttributes(name);out.custom=!attrs.isEmpty();
	QHash<const PageItem*,PageItem*> owners;QSet<const PageItem*> frames;
	for(auto it=context.parents.cbegin();it!=context.parents.cend();++it){const auto* node=it.key();const auto* child=node;int depth=0;while(context.parents.value(child,nullptr)&&context.parents.value(child)!=group&&++depth<=16)child=context.parents.value(child);if(context.parents.value(child)==group){owners.insert(node,const_cast<PageItem*>(child));if(node->isTextFrame()&&node->isInChain())frames.insert(node);}}
	for(auto* member:group->groupItemList){const auto* layer=member?doc.Layers.layerByID(member->m_layerID):nullptr;if(!member||member->Parent!=group||!member->printEnabled()||!layer||!layer->isPrintable||!std::isfinite(member->gXpos)||!std::isfinite(member->gYpos)){out.problem=QStringLiteral("Group members must have valid ownership,finite offsets and printable visibility.");return out;}out.items.append(member);}
	QHash<const PageItem*,QVector<PageItem*>> sequences;QHash<PageItem*,const PageItem*> crossOwner;QSet<const PageItem*> processed;
	for(const auto* frame:frames){if(processed.contains(frame))continue;const auto* head=frame;QSet<const PageItem*> visited;while(head->prevInChain()){if(visited.contains(head)||visited.size()>=8192||head->prevInChain()->nextInChain()!=head){out.problem=QStringLiteral("A group story has cyclic or inconsistent links.");return out;}visited.insert(head);head=head->prevInChain();}
		visited.clear();QVector<PageItem*> sequence;QSet<PageItem*> used;const PageItem* previous=nullptr;
		for(const auto* f=head;f;f=f->nextInChain()){const auto* layer=doc.Layers.layerByID(f->m_layerID);if(f->doc()!=&doc||visited.contains(f)||visited.size()>=8192||f->prevInChain()!=previous||!f->isTextFrame()||!f->printEnabled()||!layer||!layer->isPrintable||!owners.contains(f)||f->itemText.length()!=head->itemText.length()){out.problem=QStringLiteral("An internal group story crosses the group boundary or has hidden,foreign or inconsistent frames. Keep the whole group in page order; reset stale internal order before exporting.");return out;}visited.insert(f);processed.insert(f);previous=f;auto* owner=owners.value(f);if(sequence.isEmpty()||sequence.last()!=owner){if(used.contains(owner)){out.problem=QStringLiteral("An internal story revisits a member unit; interleaved group order needs additional mapping.");return out;}sequence.append(owner);used.insert(owner);}}
		if(sequence.size()>1){for(auto* member:sequence){if(crossOwner.contains(member)&&crossOwner.value(member)!=head){out.problem=QStringLiteral("Multiple linked stories share an immediate group member; their internal order is ambiguous.");return out;}crossOwner.insert(member,head);}sequences.insert(head,sequence);}
	}
	const auto makeUnits=[&](){out.units.clear();QSet<PageItem*> emitted;QVector<PageItem*> flat;for(auto* item:out.items)if(!emitted.contains(item)){const auto unit=crossOwner.contains(item)?sequences.value(crossOwner.value(item)):QVector<PageItem*>{item};out.units.append(unit);for(auto* member:unit){emitted.insert(member);flat.append(member);}}out.items=flat;};
	makeUnits();const auto defaults=out.items;
	if(out.custom&&attrs.size()==1&&attrs[0].type==QLatin1String("String")&&attrs[0].value.size()<=512*1024){QJsonParseError error;const auto json=QJsonDocument::fromJson(attrs[0].value.toUtf8(),&error);QHash<QString,PageItem*> members;bool valid=error.error==QJsonParseError::NoError&&json.isArray()&&json.array().size()==out.items.size();for(auto* item:out.items){const auto id=fixedMemberId(item);if(id.isEmpty()||members.contains(id))valid=false;members.insert(id,item);}QVector<PageItem*> sorted;for(const auto& entry:json.array()){const auto id=entry.isString()?entry.toString():QString();auto* item=members.take(id);if(!item)valid=false;sorted.append(item);}for(const auto& unit:out.units){const int start=sorted.indexOf(unit.first());for(int n=0;n<unit.size();++n)if(sorted.value(start+n)!=unit[n])valid=false;}if(valid){out.items=sorted;out.validSavedOrder=true;makeUnits();}else out.items=defaults;}
	return out;
}
}

QVector<PageItem*> fixedPageGroups(const ScribusDoc& document,int pageIndex)
{const FixedGroupContext context(document,pageIndex);return context.problem.isEmpty()?context.groups:QVector<PageItem*>{};}

FixedGroupOrder fixedGroupOrder(const ScribusDoc& document,int pageIndex,const PageItem* group)
{const FixedGroupContext context(document,pageIndex);return planFixedGroup(document,pageIndex,group,context);}

bool assignFixedGroupOrder(ScribusDoc& document,int pageIndex,PageItem* group,const QVector<PageItem*>& order)
{
	const FixedGroupContext context(document,pageIndex);if(!context.problem.isEmpty()||!group||group->doc()!=&document||!context.groups.contains(group))return false;
	const auto name=fixedGroupOrderName(document.DocPages[pageIndex],context.masters.contains(group));
	if(!order.isEmpty()){const auto plan=planFixedGroup(document,pageIndex,group,context);if(!plan.ready()||order.size()!=plan.items.size())return false;QSet<PageItem*> remaining(plan.items.cbegin(),plan.items.cend());for(auto* item:order)if(!remaining.remove(item))return false;for(const auto& unit:plan.units){const int start=order.indexOf(unit.first());for(int n=0;n<unit.size();++n)if(order.value(start+n)!=unit[n])return false;}}
	UndoTransaction transaction;if(!document.isLoading()&&UndoManager::undoEnabled())transaction=UndoManager::instance()->beginTransaction(QObject::tr("Fixed EPUB Group Order"),nullptr,QObject::tr("Assign Group Member Order"));
	bool changed=false;ObjAttrVector saved;
	if(!order.isEmpty()){QSet<QString> used;QJsonArray ids;for(auto* item:order){auto id=fixedMemberId(item);if(id.isEmpty()||used.contains(id)){do{id=QUuid::createUuid().toString(QUuid::WithoutBraces);}while(used.contains(id));ObjectAttribute a;a.name=fixedMemberIdName;a.type=QStringLiteral("String");a.value=id;changed|=writePublicationAttribute(item,fixedMemberIdName,{a});}used.insert(id);ids.append(id);}ObjectAttribute a;a.name=name;a.type=QStringLiteral("String");a.value=QString::fromUtf8(QJsonDocument(ids).toJson(QJsonDocument::Compact));saved.append(a);}
	changed|=writePublicationAttribute(group,name,saved);if(transaction)transaction.commit();if(changed)document.changed();return true;
}

namespace
{
const QString fixedStoryIdName = QStringLiteral("scribus:epub-fixed-story-id");
QString fixedStoryId(const PageItem* item)
{
	const auto attrs = item->getObjectAttributes(fixedStoryIdName);
	return attrs.size()==1 && attrs[0].type==QLatin1String("String") && validFixedMemberId(attrs[0].value) ? attrs[0].value : QString();
}

// Lazy, read-only source index for normal-page anchors. A StoryText reference
// belongs to the frame with the actual native ObjectBox, not the story head.
// No placement is inferred from coordinates or embedded OwnPage=-1, and no
// source layout is refreshed while reviewing/saving publication metadata.
class FixedAnchorOwnership
{
public:
	struct Owner {const PageItem* leaf {nullptr};int page {-1};QSet<const PageItem*> hosts;};
	explicit FixedAnchorOwnership(const ScribusDoc& source):doc(source){}
	QString problem;
	Owner owner(const PageItem* frame) {QSet<const PageItem*> path;return resolve(frame,path,0);}
private:
	struct Reference {const PageItem* head;int position;};
	const ScribusDoc& doc;
	bool indexed=false;
	qint64 textUnits=0;
	int boxNodes=0;
	QSet<const PageItem*> nodes;
	QHash<const PageItem*,const PageItem*> parents,heads;
	QHash<const PageItem*,QVector<const PageItem*>> stories;
	QHash<const PageItem*,Reference> references;
	QHash<const PageItem*,QHash<int,const PageItem*>> placements;
	QHash<const PageItem*,Owner> owners;
	bool fail(const QString& detail){if(problem.isEmpty())problem=detail;return false;}
	bool index()
	{
		if(indexed)return problem.isEmpty();indexed=true;
		std::function<bool(const PageItem*,const PageItem*,int)> scan;
		scan=[&](const PageItem* item,const PageItem* parent,int depth){
			if(!item||item->doc()!=&doc||depth>16||nodes.contains(item)||nodes.size()>=100000)
				return fail(QStringLiteral("Normal anchor ownership is foreign, shared, cyclic or exceeds its source graph budget."));
			nodes.insert(item);parents.insert(item,parent);
			if(parent&&item->Parent!=parent)return fail(QStringLiteral("A normal group/cell has inconsistent source parent ownership."));
			if(item->isGroup())for(auto* child:item->groupItemList)if(!scan(child,item,depth+1))return false;
			if(auto* table=item->asTable())for(auto* cell:table->getChildren()){
				if(doc.DocItems.contains(cell)||doc.MasterItems.contains(cell)||doc.FrameItems.values().contains(cell))return fail(QStringLiteral("A cell has competing page/inline ownership."));
				if(!scan(cell,item,depth+1))return false;
			}
			if(!item->isTextFrame()&&item->itemText.isEmpty())return true;
			const auto* head=heads.value(item,nullptr);
			if(!head){
				head=item;QSet<const PageItem*> seen;
				while(head->prevInChain()){if(seen.contains(head)||seen.size()>=8192||head->prevInChain()->doc()!=&doc||head->prevInChain()->nextInChain()!=head)return fail(QStringLiteral("An anchor host has cyclic, foreign or inconsistent backward links."));seen.insert(head);head=head->prevInChain();}
				seen.clear();const PageItem* previous=nullptr;QVector<const PageItem*> chain;
				for(const auto* f=head;f;f=f->nextInChain()){
					if(f->doc()!=&doc||seen.contains(f)||seen.size()>=8192||f->prevInChain()!=previous||f->itemText.length()!=head->itemText.length())return fail(QStringLiteral("An anchor host has cyclic, foreign or divergent source links."));
					seen.insert(f);chain.append(f);previous=f;
				}
				for(const auto* f:chain)heads.insert(f,head);
				stories.insert(head,chain);textUnits+=head->itemText.length();
				if(textUnits>16*1024*1024)return fail(QStringLiteral("Normal anchor attribution exceeds sixteen million shared source text units."));
				const auto text=head->itemText.text(0,head->itemText.length());
				for(int p=text.indexOf(SpecialChars::OBJECT);p>=0;p=text.indexOf(SpecialChars::OBJECT,p+1)){
					if(head->itemText.hasMark(p)){if(head->itemText.hasObject(p))return fail(QStringLiteral("An anchor marker has competing object/mark identities."));continue;}
					if(!head->itemText.hasObject(p))return fail(QStringLiteral("A normal host has a missing anchor reference."));
					const auto* object=head->itemText.object(p).getPageItem(const_cast<ScribusDoc*>(&doc));
					if(!object||object->Parent||doc.DocItems.contains(const_cast<PageItem*>(object))||doc.MasterItems.contains(const_cast<PageItem*>(object))||references.contains(object))return fail(QStringLiteral("An anchor has missing, repeated or competing source ownership."));
					references.insert(object,{head,p});
					if(!scan(object,nullptr,depth+1))return false;
				}
			}
			return true;
		};
		for(const auto* root:doc.DocItems)if(!root||root->Parent||root->isEmbedded||!scan(root,nullptr,0))return fail(QStringLiteral("The normal-page source inventory has inconsistent ownership."));
		return true;
	}
	const PageItem* host(const PageItem* object)
	{
		if(!references.contains(object)){fail(QStringLiteral("A linked inline object has no unique normal source-story reference."));return nullptr;}
		const auto reference=references.value(object);
		if(!placements.contains(reference.head)){
			QHash<int,const PageItem*> found;int end=0;
			for(const auto* frame:stories.value(reference.head)){
				if(!frame->isTextFrame()||!frame->OnMasterPage.isEmpty()||frame->invalid||frame->firstInFrame()!=end||frame->maxCharsInFrame()<end||frame->maxCharsInFrame()>reference.head->itemText.length()){
					fail(QStringLiteral("Refresh the complete native anchor-host chain: its cached ranges are stale, overlapping or incomplete."));return nullptr;
				}
				end=frame->maxCharsInFrame();
				QSet<const Box*> active;
				std::function<bool(const Box*,int)> visit=[&](const Box* box,int depth){
					if(!box||depth>256||++boxNodes>4*1024*1024||active.contains(box))return fail(QStringLiteral("Native anchor boxes are missing, cyclic or exceed their traversal budget."));
					active.insert(box);const auto remove=qScopeGuard([&](){active.remove(box);});
					if(box->type()==Box::T_Object){
						const int p=box->firstChar();const auto* painted=static_cast<const ObjectBox*>(box)->object();
						if(p<frame->firstInFrame()||p>=end||!frame->itemText.hasObject(p)||frame->itemText.object(p).getPageItem(const_cast<ScribusDoc*>(&doc))!=painted||found.contains(p))return fail(QStringLiteral("A native anchor box is stale, duplicated or no longer matches its source reference."));
						found.insert(p,frame);
					}
					for(const auto* child:box->boxes())if(!visit(child,depth+1))return false;
					return true;
				};
				if(frame->textLayout.box()&&!visit(frame->textLayout.box(),0))return nullptr;
			}
			if(end!=reference.head->itemText.length()){fail(QStringLiteral("Resolve overset in the complete anchor-host chain before reviewing cross-page order."));return nullptr;}
			for(auto it=references.cbegin();it!=references.cend();++it)if(it->head==reference.head&&!found.contains(it->position)){fail(QStringLiteral("A source anchor has no unique native ObjectBox; refresh host layout before export."));return nullptr;}
			placements.insert(reference.head,found);
		}
		return placements.value(reference.head).value(reference.position,nullptr);
	}
	Owner resolve(const PageItem* frame,QSet<const PageItem*>& path,int depth)
	{
		if(!index()||!frame||!nodes.contains(frame)||depth>16||path.contains(frame)){fail(QStringLiteral("A cross-page anchor has orphaned, cyclic or excessive source containment."));return {};}
		if(owners.contains(frame))return owners.value(frame);
		path.insert(frame);const auto remove=qScopeGuard([&](){path.remove(frame);});
		const auto* node=frame;const PageItem* leaf=frame;QSet<const PageItem*> seen;
		for(int level=depth;node&&level<=16;++level){
			const auto* layer=doc.Layers.layerByID(node->m_layerID);
			if(seen.contains(node)||node->doc()!=&doc||!node->OnMasterPage.isEmpty()||!node->printEnabled()||!layer||!layer->isPrintable){fail(QStringLiteral("A cross-page host or anchor has hidden, foreign or inconsistent normal ownership."));return {};}
			seen.insert(node);
			const auto* parent=parents.value(node,nullptr);
			if(parent){if(!parent->isGroup())leaf=parent;node=parent;continue;}
			if(references.contains(node)){
				const auto* actual=host(node);if(!actual)return {};
				auto result=resolve(actual,path,level+1);if(result.page<0)return {};
				for(const auto* f:stories.value(references.value(node).head))result.hosts.insert(f);
				owners.insert(frame,result);return result;
			}
			if(doc.DocItems.contains(const_cast<PageItem*>(node))&&!node->isEmbedded&&node->OwnPage>=0&&node->OwnPage<doc.DocPages.size()){
				Owner result{leaf,node->OwnPage,{}};owners.insert(frame,result);return result;
			}
			break;
		}
		fail(QStringLiteral("A cross-page inline object has no owned physical-page host."));return {};
	}
};

FixedStoryOrder planFixedStories(const ScribusDoc& doc,int pageIndex,const FixedGroupContext& context)
{
	FixedStoryOrder out;
	out.problem=context.problem;
	if(!out.problem.isEmpty())return out;
	const auto* page=doc.DocPages[pageIndex];
	out.custom=!page->epubStoryOrder().isEmpty();
	std::function<bool(PageItem*)> leaves=[&](PageItem* item){
		const auto* layer=doc.Layers.layerByID(item->m_layerID);
		if(!item->printEnabled()||!layer||!layer->isPrintable||!std::isfinite(item->gXpos)||!std::isfinite(item->gYpos))return false;
		if(item->isGroup()){for(auto* child:item->groupItemList)if(!leaves(child))return false;}
		else out.items.append(item);
		return true;
	};
	for(auto* root:context.roots)if(!leaves(root)){out.problem=QStringLiteral("Story order requires printable leaves with finite offsets and valid ownership.");return out;}
	QSet<const PageItem*> pageLeaves(out.items.cbegin(),out.items.cend());
	QHash<PageItem*,PageItem*> component;
	for(auto* leaf:out.items)component.insert(leaf,leaf);
	const auto representative=[&](PageItem* leaf){while(component.value(leaf)!=leaf)leaf=component.value(leaf);return leaf;};
	QHash<const PageItem*,QVector<PageItem*>> sequences;
	QHash<const PageItem*,bool> nested;
	QSet<PageItem*> nestedOwners;
	QSet<const PageItem*> processed;
	QVector<const PageItem*> frames;
	for(auto it=context.parents.cbegin();it!=context.parents.cend();++it)if(it.key()->isTextFrame()&&it.key()->isInChain())frames.append(it.key());
	FixedAnchorOwnership anchorOwnership(doc);
	const auto attributedOwner=[&](const PageItem* frame,int& physical)->PageItem*{
		const auto result=anchorOwnership.owner(frame);physical=result.page;
		for(const auto* host:result.hosts){
			const auto placed=anchorOwnership.owner(host);
			if(!anchorOwnership.problem.isEmpty()){physical=-1;return nullptr;}
			if(placed.page==pageIndex&&pageLeaves.contains(placed.leaf))nestedOwners.insert(const_cast<PageItem*>(placed.leaf));
		}
		return result.page==pageIndex&&pageLeaves.contains(result.leaf)?const_cast<PageItem*>(result.leaf):nullptr;
	};
	// Resolve the native containment path, not OwnPage on an embedded object
	// (which is -1). Tables and anchored stories remain whole authoring units.
	const auto ownerFor=[&](const PageItem* frame,bool master,int& physical)->PageItem*{
		const PageItem* node=frame;QSet<const PageItem*> seen;
		for(int depth=0;node&&depth<=16;++depth){
			const auto* layer=doc.Layers.layerByID(node->m_layerID);
			if(node->doc()!=&doc||seen.contains(node)||!node->printEnabled()||!layer||!layer->isPrintable)return nullptr;
			seen.insert(node);
			if(pageLeaves.contains(node)){physical=pageIndex;return const_cast<PageItem*>(node);}
			const auto* parent=context.parents.value(node,node->Parent);
			if(parent){
				if(parent->isGroup()){if(node->Parent!=parent||parent->groupItemList.count(const_cast<PageItem*>(node))!=1)return nullptr;}
				else if(parent->isTable()){if(node->Parent!=parent||!parent->asTable()->getChildren().contains(const_cast<PageItem*>(node)))return nullptr;}
				else if(!parent->isTextFrame()||!context.parents.contains(node))return nullptr;
				if(parent->isTextFrame()){
					// Source-referenced anchors in a host flowing across physical
					// pages need per-page ObjectBox attribution, not a head-frame guess.
					QSet<const PageItem*> hosts;const auto* first=parent;
					while(first->prevInChain()){if(hosts.contains(first)||hosts.size()>=8192)return nullptr;hosts.insert(first);first=first->prevInChain();}hosts.clear();
					for(const auto* host=first;host;host=host->nextInChain()){
						if(hosts.contains(host)||hosts.size()>=8192)return nullptr;hosts.insert(host);
						if(pageLeaves.contains(host))nestedOwners.insert(const_cast<PageItem*>(host));
						const auto* root=host;int levels=0;while(root->Parent&&++levels<=16)root=root->Parent;
						if(!master&&root->OwnPage!=pageIndex)return attributedOwner(frame,physical);
					}
				}
				node=parent;continue;
			}
			if(!master&&(node->isEmbedded||doc.FrameItems.values().contains(const_cast<PageItem*>(node))))return attributedOwner(frame,physical);
			if(!master&&doc.DocItems.contains(const_cast<PageItem*>(node))&&!node->isEmbedded&&node->OwnPage>=0&&node->OwnPage<doc.DocPages.size()){physical=node->OwnPage;return nullptr;}
			return nullptr;
		}
		return nullptr;
	};
	for(const auto* item:frames){
		if(processed.contains(item))continue;
		const auto* head=item;QSet<const PageItem*> seen;
		while(head->prevInChain()){if(seen.contains(head)||seen.size()>=8192||head->prevInChain()->doc()!=&doc||head->prevInChain()->nextInChain()!=head){out.problem=QStringLiteral("A story has cyclic, foreign or inconsistent links.");return out;}seen.insert(head);head=head->prevInChain();}
		seen.clear();const PageItem* previous=nullptr;int lastPage=-1;QVector<PageItem*> sequence;
		const bool master=context.masters.contains(item);bool crossesContext=false;
		for(const auto* frame=head;frame;frame=frame->nextInChain()){
			int physical=-1;auto* owner=ownerFor(frame,master,physical);
			if(frame->doc()!=&doc||!frame->isTextFrame()||seen.contains(frame)||seen.size()>=8192||frame->prevInChain()!=previous||frame->itemText.length()!=head->itemText.length()||
				physical<0||physical<lastPage||(physical==pageIndex&&!owner)||(master?(frame->OnMasterPage!=item->OnMasterPage||!context.masters.contains(frame)):!frame->OnMasterPage.isEmpty())){
				out.problem=anchorOwnership.problem.isEmpty()?QStringLiteral("A linked context has hidden, foreign, cyclic, backwards-page or inconsistent ownership. Cross-master links remain unsupported; refresh/review native source layout rather than guessing an anchor owner."):anchorOwnership.problem;return out;
			}
			seen.insert(frame);processed.insert(frame);previous=frame;lastPage=physical;
			if(owner){crossesContext|=owner!=frame;if(owner!=frame)nestedOwners.insert(owner);if(!sequence.contains(owner))sequence.append(owner);}
		}
		if(sequence.isEmpty())continue;
		for(auto* leaf:sequence)component[representative(leaf)]=representative(sequence.first());
		sequences.insert(head,sequence);nested.insert(head,crossesContext);
	}
	// A container can participate in several stories. Move the connected
	// context whole; source text is expanded once at its first logical call.
	const auto makeUnits=[&](){
		out.units.clear();QSet<PageItem*> emitted;QVector<PageItem*> flat;
		for(auto* item:out.items)if(!emitted.contains(item)){
			const auto* root=representative(item);QVector<PageItem*> unit;
			for(auto* leaf:out.items)if(representative(leaf)==root)unit.append(leaf);
			QVector<const PageItem*> heads;for(auto it=sequences.cbegin();it!=sequences.cend();++it)if(!it.value().isEmpty()&&representative(it.value().first())==root)heads.append(it.key());
			if(heads.size()==1&&!nested.value(heads.first()))unit=sequences.value(heads.first());
			else std::stable_sort(unit.begin(),unit.end(),[&](const auto* a,const auto* b){return nestedOwners.contains(const_cast<PageItem*>(a))&&!nestedOwners.contains(const_cast<PageItem*>(b));});
			out.units.append(unit);for(auto* leaf:unit){emitted.insert(leaf);flat.append(leaf);}
		}
		out.items=flat;
	};
	makeUnits();
	if(out.custom&&page->epubStoryOrder().size()<=512*1024){
		QJsonParseError error;const auto json=QJsonDocument::fromJson(page->epubStoryOrder().toUtf8(),&error);
		bool valid=error.error==QJsonParseError::NoError&&json.isArray()&&json.array().size()==out.items.size();
		QHash<QString,PageItem*> byId;for(auto* item:out.items){const auto id=fixedStoryId(item);if(id.isEmpty()||byId.contains(id))valid=false;byId.insert(id,item);}
		QVector<PageItem*> sorted;for(const auto& entry:json.array()){auto* item=entry.isString()?byId.take(entry.toString()):nullptr;if(!item)valid=false;sorted.append(item);}
		for(const auto& unit:out.units){const int start=sorted.indexOf(unit.first());for(int n=0;n<unit.size();++n)if(start<0||sorted.value(start+n)!=unit[n])valid=false;}
		if(valid){out.items=sorted;out.validSavedOrder=true;makeUnits();}
	}
	return out;
}
}

FixedStoryOrder fixedStoryOrder(const ScribusDoc& document,int pageIndex)
{const FixedGroupContext context(document,pageIndex);return planFixedStories(document,pageIndex,context);}

bool assignFixedStoryOrder(ScribusDoc& document,int pageIndex,const QVector<PageItem*>& order)
{
	const FixedGroupContext context(document,pageIndex);
	if(!context.problem.isEmpty())return false;
	auto* page=document.DocPages[pageIndex];
	if(!order.isEmpty()){
		const auto plan=planFixedStories(document,pageIndex,context);if(!plan.ready()||order.size()!=plan.items.size())return false;
		QSet<PageItem*> remaining(plan.items.cbegin(),plan.items.cend());for(auto* item:order)if(!remaining.remove(item))return false;
		for(const auto& unit:plan.units){const int start=order.indexOf(unit.first());for(int n=0;n<unit.size();++n)if(start<0||order.value(start+n)!=unit[n])return false;}
	}
	UndoTransaction transaction;
	if(!document.isLoading()&&UndoManager::undoEnabled())transaction=UndoManager::instance()->beginTransaction(QObject::tr("Fixed EPUB Story Order"),nullptr,QObject::tr("Assign Stories Across Groups"));
	bool changed=false;QJsonArray ids;QSet<QString> used;QHash<PageItem*,QString> identities;
	// A normal-page clone can carry a shared master's ID. Retain the master
	// identity first so repairing this page cannot stale another page's valid
	// master reference merely because the user moved the clone before it.
	for(bool master:{true,false})for(auto* item:order)if(context.masters.contains(item)==master){
		auto id=fixedStoryId(item);if(id.isEmpty()||used.contains(id)){
			do{id=QUuid::createUuid().toString(QUuid::WithoutBraces);}while(used.contains(id));
			ObjectAttribute a;a.name=fixedStoryIdName;a.type=QStringLiteral("String");a.value=id;changed|=writePublicationAttribute(item,fixedStoryIdName,{a});
		}used.insert(id);identities.insert(item,id);
	}
	for(auto* item:order)ids.append(identities.value(item));
	const QString saved=order.isEmpty()?QString():QString::fromUtf8(QJsonDocument(ids).toJson(QJsonDocument::Compact));
	if(saved!=page->epubStoryOrder()){
		if(!document.isLoading()&&UndoManager::undoEnabled()){auto* state=new ScOldNewState<QString>(QObject::tr("Edit EPUB Story Order"));state->set("EPUB_STORY_ORDER");state->setStates(page->epubStoryOrder(),saved);UndoManager::instance()->action(page,state);}
		page->setEpubStoryOrder(saved);changed=true;
	}
	if(transaction)transaction.commit();if(changed)document.changed();return true;
}

bool setSavedOrder(PageItem* root, int rank)
{
	if ((!canRankStoryRoot(root) && !canRankImageFrame(root) && !canRankRectangleFrame(root) && !canRankArtwork(root) &&
		!(root && (root->isTable() || root->isPolygon() || canConvertArtwork(root)) && anchoredGroupFor(root))) || rank < 0 ||
		(rank > 0 && excludedFromPublication(root)))
		return false;
	if (writeSavedOrder(root, rank))
		root->doc()->changed();
	return true;
}

bool canRankStoryRoot(const PageItem* root)
{
	if (!root || !root->isTextFrame() || root->prevInChain())
		return false;
	return hasRankableAncestors(root);
}

bool canRankImageFrame(const PageItem* item)
{
	return item && item->isImageFrame() && !item->isLatexFrame() &&
		!item->isOSGFrame() && hasRankableAncestors(item);
}

namespace
{
bool plainRectangleGeometry(const PageItem* item)
{
	if (!item || !item->isPolygon() || !hasRankableAncestors(item) ||
		!std::isfinite(item->width()) || !std::isfinite(item->height()) || item->width() <= 0 || item->height() <= 0 ||
		item->PoLine.size() > 64)
		return false;
	// IDML rectangles are imported as custom paths (FrameType 3), so validate
	// the actual path instead of relying on the frame's legacy type number.
	const auto path = item->PoLine.toQPainterPath(true);
	QPainterPath rectangle;
	rectangle.addRect(0, 0, item->width(), item->height());
	return !path.isEmpty() && path.subtracted(rectangle).isEmpty() && rectangle.subtracted(path).isEmpty();
}
}

bool canRankRectangleFrame(const PageItem* item)
{
	// Validate ancestors (including cycle detection) before walking them again.
	if (!plainRectangleGeometry(item))
		return false;
	for (auto* owner = item; owner; owner = owner->Parent)
		if (owner->isEmbedded)
			return false;
	return true;
}

bool canConvertArtwork(const PageItem* item)
{
	return item && (item->isPolygon() || item->isRegularPolygon() || item->isArc()) &&
		item->itemText.length() == 0 && hasRankableAncestors(item);
}

namespace {
bool validArtworkOptions(const ArtworkOptions& o)
{
	return o.description.size() <= 16384 && (o.description.isEmpty() || validAltText(o.description)) &&
		EpubExport::validImageAltLanguage(o.language) && o.resolution >= 72 && o.resolution <= 600 &&
		o.widthPercent >= 0 && o.widthPercent <= 100 &&
		(!o.decorative || (o.description.isEmpty() && o.language.isEmpty()));
}
}

std::optional<ArtworkOptions> savedArtworkOptions(const PageItem* item)
{
	if (!item) return std::nullopt;
	const auto attributes = item->getObjectAttributes(artworkAttributeName());
	if (attributes.isEmpty()) return ArtworkOptions();
	if (attributes.size() != 1 || attributes.first().type != QLatin1String("String") || attributes.first().value.size() > 100000)
		return std::nullopt;
	const auto data = QJsonDocument::fromJson(attributes.first().value.toUtf8());
	if (!data.isObject()) return std::nullopt;
	const auto o = data.object();
	const QStringList keys {"version", "enabled", "description", "decorative", "language", "resolution", "widthPercent"};
	if (o.size() != keys.size()) return std::nullopt;
	for (const auto& key : keys) if (!o.contains(key)) return std::nullopt;
	if (!o["version"].isDouble() || o["version"].toDouble() != 1 || !o["enabled"].isBool() ||
		!o["decorative"].isBool() || !o["description"].isString() || !o["language"].isString() ||
		!o["resolution"].isDouble() || !o["widthPercent"].isDouble() ||
		o["resolution"].toDouble() != o["resolution"].toInt(-1) || o["widthPercent"].toDouble() != o["widthPercent"].toInt(-1))
		return std::nullopt;
	ArtworkOptions result {o["enabled"].toBool(), o["description"].toString(), o["decorative"].toBool(),
		o["language"].toString(), o["resolution"].toInt(), o["widthPercent"].toInt()};
	return validArtworkOptions(result) ? std::optional<ArtworkOptions>(result) : std::nullopt;
}

bool setSavedArtworkOptions(PageItem* item, const ArtworkOptions& options)
{
	if (!canConvertArtwork(item) || !validArtworkOptions(options)) return false;
	const QJsonObject data {{"version", 1}, {"enabled", options.enabled}, {"description", options.description},
		{"decorative", options.decorative}, {"language", options.language}, {"resolution", options.resolution}, {"widthPercent", options.widthPercent}};
	ObjectAttribute attribute;
	attribute.name = artworkAttributeName(); attribute.type = QStringLiteral("String");
	attribute.value = QString::fromUtf8(QJsonDocument(data).toJson(QJsonDocument::Compact));
	if (writePublicationAttribute(item, artworkAttributeName(), {attribute})) item->doc()->changed();
	return true;
}

bool canRankArtwork(const PageItem* item)
{
	if (!canConvertArtwork(item) || !artworkRequested(item)) return false;
	for (const auto* owner = item; owner; owner = owner->Parent) if (owner->isEmbedded) return false;
	return true;
}

namespace {
bool artworkNumber(double v, double limit = 1000000) { return std::isfinite(v) && std::abs(v) <= limit; }
bool artworkColor(const ScribusDoc& doc, const QString& name, double shade, QColor& color)
{
	if (!artworkNumber(shade, 100) || shade < 0) return false;
	if (name == CommonStrings::None) { color = Qt::transparent; return true; }
	const auto found = doc.PageColors.constFind(name);
	if (found == doc.PageColors.cend()) return false;
	RGBColor rgb; ScColorEngine::getShadeColorRGB(found.value(), &doc, rgb, shade);
	color = QColor(rgb.r, rgb.g, rgb.b);
	if (doc.HasCMS)
	{
		// Native solid-colour conversion produces the document working RGB,
		// not necessarily sRGB. Convert that result before labelling the tile.
		QByteArray profile;
		if (!doc.DocInputRGBProf || !doc.DocInputRGBProf.save(profile) || profile.size()>2*1024*1024) return false;
		const auto source=QColorSpace::fromIccProfile(profile);
		if (!source.isValid() || profile.mid(16,4)!=QByteArrayLiteral("RGB ")) return false;
		color=source.transformationToColorSpace(QColorSpace(QColorSpace::SRgb)).map(color);
		if (!color.isValid()) return false;
	}
	return true;
}

// A value snapshot, never a PageItem clone or DrawObj invocation. The native
// drawing entry point can mutate source gradient caches/layout/embedding flags.
struct ArtworkGradient
{
	int type {0};
	VGradient stops;
	FPoint start, end, focal;
	double scale {1}, skew {0};
};
struct ArtworkPen
{
	QColor color;
	double width {0};
	Qt::PenStyle style {Qt::SolidLine};
	Qt::PenCapStyle cap {Qt::FlatCap};
	Qt::PenJoinStyle join {Qt::MiterJoin};
};
struct ArtworkPaint
{
	FPointArray path;
	QColor fill;
	ArtworkGradient fillGradient, strokeGradient, mask;
	QVector<ArtworkPen> pens;
	QVector<double> dashes;
	double dashOffset {0}, fillOpacity {1}, strokeOpacity {1}, rotation {0};
	bool fillRule {false};
	QRectF bounds;
	QSize size;
	bool hatch {false}, hatchBackground {false};
	int hatchType {0};
	double hatchDistance {0}, hatchAngle {0}, hatchWidth {0}, hatchHeight {0};
	QColor hatchForegroundColor, hatchBackgroundColor;
	QList<QList<MeshPoint>> mesh;
	QList<meshGradientPatch> patches;
	double meshWidth {0}, meshHeight {0};
	std::optional<ScPattern> fillPattern, maskPattern; // Pixels/dimensions only; no PageItems or document ownership.
	ScPatternTransform fillPatternTransform, maskPatternTransform;
	bool fillMirrorX {false}, fillMirrorY {false}, maskMirrorX {false}, maskMirrorY {false};
	int patternMaskMode {0};
	int fillBlend {0}, strokeBlend {0};
	bool shadow {false}, shadowErase {false}, shadowStroke {false};
	QColor shadowColor;
	double shadowX {0}, shadowY {0}, shadowBlur {0}, shadowOpacity {1};
	int shadowBlend {0};
	ArtworkPen shadowPen;
};

QImage renderSourcePattern(const ScPattern& pattern, double density, QString& problem);

double patternStretch(const QTransform& transform)
{
	// Largest singular value: identity must not request sqrt(2) more detail.
	return (std::hypot(transform.m11()+transform.m22(),transform.m12()-transform.m21())+
		std::hypot(transform.m11()-transform.m22(),transform.m12()+transform.m21()))/2;
}

bool snapshotArtworkPattern(const ScribusDoc& doc, const QString& name, const ScPatternTransform& transform,
	std::optional<ScPattern>& output, qint64& tilePixels, double density)
{
	const auto found = doc.docPatterns.constFind(name);
	if (found == doc.docPatterns.cend()) return false;
	const auto& pattern = found.value();
	const auto& cache = pattern.getPattern();
	if (cache.isNull() || cache.width()>8192 || cache.height()>8192 || qint64(cache.width())*cache.height()>16000000 ||
		(cache.format()!=QImage::Format_ARGB32 && cache.format()!=QImage::Format_ARGB32_Premultiplied && cache.format()!=QImage::Format_RGB32)) return false;
	QString problem;
	QTransform sampling; sampling.rotate(transform.rotation); sampling.shear(-transform.skewX, transform.skewY); sampling.scale(transform.scaleX, transform.scaleY);
	const double stretch = patternStretch(sampling);
	const auto pixels = renderSourcePattern(pattern, density*stretch, problem);
	if (pixels.isNull() || pixels.width() > 8192 || pixels.height() > 8192 ||
		qint64(pixels.width())*pixels.height() > 16000000-tilePixels ||
		(pixels.format() != QImage::Format_ARGB32 && pixels.format() != QImage::Format_ARGB32_Premultiplied && pixels.format() != QImage::Format_RGB32) ||
		!artworkNumber(pattern.width) || !artworkNumber(pattern.height) || pattern.width <= 0 || pattern.height <= 0) return false;
	for (double scale : {transform.scaleX,transform.scaleY})
		if (!artworkNumber(scale,1000) || std::abs(scale) < .001) return false;
	for (double value : {transform.offsetX,transform.offsetY,transform.rotation}) if (!artworkNumber(value)) return false;
	if (!artworkNumber(transform.skewX,1000) || !artworkNumber(transform.skewY,1000)) return false;
	QTransform matrix; matrix.translate(transform.offsetX,transform.offsetY); matrix.rotate(transform.rotation);
	matrix.shear(-transform.skewX,transform.skewY); matrix.scale(transform.scaleX,transform.scaleY);
	matrix.scale(pattern.width/pixels.width(),pattern.height/pixels.height());
	if (!matrix.isInvertible() || !std::isfinite(matrix.determinant()) || std::abs(matrix.determinant()) < 1e-12) return false;
	output.emplace(); output->width = pattern.width; output->height = pattern.height;
	output->pattern = pixels.copy(); if (output->pattern.isNull()) return false;
	if (pixels.colorSpace().isValid() && pixels.colorSpace() != QColorSpace(QColorSpace::SRgb)) {
		output->pattern = output->pattern.convertedToColorSpace(QColorSpace(QColorSpace::SRgb));
		if (output->pattern.isNull()) return false;
		output->pattern = output->pattern.convertToFormat(QImage::Format_ARGB32_Premultiplied);
	}
	tilePixels += qint64(pixels.width())*pixels.height(); return true;
}

QString artworkPatternPolicy(const PageItem* item)
{
	if (item->gradientType() != Gradient_Pattern && item->maskType() != 3 && item->maskType() != 6 && item->maskType() != 7 && item->maskType() != 8) return {};
	return QStringLiteral("Pattern fill/mask conversion re-renders original image/vector/group members in an export-local tile at the required sampling density, not an enlarged cached preview. Raster-only resources require adequate existing pixels; valid tagged tiles convert to sRGB and untagged raster tiles explicitly assume sRGB. Text, unsupported compositing and cyclic/excessive resources need a prepared source-resolution artwork copy. Review alpha, repeated edges and contrast; source members, caches and profiles remain unchanged.");
}

QString artworkCompositePolicy(const PageItem* item)
{
	if (!item->hasSoftShadow() && item->fillBlendmode() == 0 && item->lineBlendmode() == 0) return {};
	return QStringLiteral("Artwork shadows and native blend modes are converted in an isolated transparent image. Internal fill/stroke/shadow compositing is retained, not blends against other page objects, page overlap or monitor/print proof transforms. Filled-shape shadow silhouettes follow the native path/stroke policy; outline-only shadows need a prepared image. Review the converted artwork against the EPUB reader background.");
}

bool snapshotArtworkGradient(const ScribusDoc& doc, int type, const VGradient& local,
	const QString& name, VGradient::VGradientRepeatMethod repeat, const std::array<double, 8>& v,
	ArtworkGradient& out)
{
	out.type = type;
	if (type == 0) return true;
	if (type < 1 || type > 7 || repeat < VGradient::none || repeat > VGradient::pad) return false;
	for (double number : v) if (!artworkNumber(number)) return false;
	if (v[6] <= 0 || v[6] > 1000 || std::abs(v[7]) >= 89) return false;
	out.start = FPoint(v[0], v[1]); out.end = FPoint(v[2], v[3]); out.focal = FPoint(v[4], v[5]);
	out.scale = v[6]; out.skew = v[7];
	if (out.start == out.end) return false;
	const VGradient* original = &local;
	if (!name.isEmpty()) {
		const auto found = doc.docGradients.constFind(name);
		if (found == doc.docGradients.cend()) return false;
		original = &found.value();
	}
	if (original->stops() > 256) return false;
	out.stops.clearStops(); out.stops.setRepeatMethod(repeat);
	double previous = -1;
	for (const auto* stop : original->colorStops()) {
		if (!stop || !artworkNumber(stop->rampPoint, 1) || stop->rampPoint < previous || stop->rampPoint < 0 ||
			!artworkNumber(stop->midPoint, 1) || stop->midPoint < 0 || !artworkNumber(stop->opacity, 1) || stop->opacity < 0)
			return false;
		QColor color;
		if (!artworkColor(doc, stop->name, stop->shade, color)) return false;
		out.stops.addStop(color, stop->rampPoint, stop->midPoint, stop->opacity, stop->name, stop->shade);
		previous = stop->rampPoint;
	}
	return true;
}

bool snapshotArtwork(const PageItem* item, int dpi, ArtworkPaint& out, QString& problem)
{
	const auto reject = [&](const QString& message) { problem = message; return false; };
	if (!canConvertArtwork(item)) return reject(QStringLiteral("Only normal-page closed-shape artwork can be converted; text, tables, images and whole groups are never flattened."));
	if (item->isAnnotation() || item->fillBlendmode() < 0 || item->fillBlendmode() > 15 || item->lineBlendmode() < 0 || item->lineBlendmode() > 15 ||
		!item->strokePattern().isEmpty() ||
		item->gradientType() < 0 || (item->gradientType() > 7 && item->gradientType() != Gradient_Hatch &&
			item->gradientType() != Gradient_Mesh && item->gradientType() != Gradient_PatchMesh && item->gradientType() != Gradient_Pattern) ||
		(item->strokeGradientType() != 0 && item->strokeGradientType() != 6 && item->strokeGradientType() != 7) ||
		(item->maskType() < 0 || item->maskType() > 8))
		return reject(QStringLiteral("Artwork conversion supports closed paths, solid/linear/radial fills and strokes, bounded mesh/raster-pattern/hatch fills and gradient/pattern masks, compound/dashed borders, native blend modes0–15 and filled-shape shadows. Pattern strokes, annotations and other composite operations need a separately prepared artwork image; text is not flattened."));
	if (!artworkNumber(item->width()) || !artworkNumber(item->height()) || item->width() <= 0 || item->height() <= 0 ||
		!artworkNumber(item->rotation(), 360000) || item->PoLine.size() < 4 || item->PoLine.size() > 8192 || item->PoLine.size() % 4 != 0)
		return reject(QStringLiteral("Artwork dimensions/rotation or path are invalid or exceed the 8192-point limit."));
	for (int i = 0; i < item->PoLine.size(); ++i) {
		if (item->PoLine.isMarker(i)) continue;
		if (!artworkNumber(item->PoLine.point(i).x()) || !artworkNumber(item->PoLine.point(i).y()))
			return reject(QStringLiteral("Artwork path contains non-finite or excessive coordinates."));
	}
	out.path = item->PoLine; out.rotation = item->rotation(); out.fillRule = item->fillRule;
	out.fillOpacity = 1 - item->fillTransparency(); out.strokeOpacity = 1 - item->lineTransparency();
	if (!artworkNumber(out.fillOpacity, 1) || out.fillOpacity < 0 || !artworkNumber(out.strokeOpacity, 1) || out.strokeOpacity < 0 ||
		!artworkColor(*item->doc(), item->fillColor(), item->fillShade(), out.fill))
		return reject(QStringLiteral("Artwork fill, colour/shade or opacity is invalid."));
	const auto& doc = *item->doc();
	out.fillBlend = item->fillBlendmode(); out.strokeBlend = item->lineBlendmode();
	if (item->hasSoftShadow() && item->softShadowColor() != CommonStrings::None) {
		if (!item->hasFill()) return reject(QStringLiteral("Outline-only artwork shadows need a prepared image; filled-shape shadows can be converted without flattening text."));
		out.shadow = true; out.shadowX = item->softShadowXOffset(); out.shadowY = item->softShadowYOffset();
		out.shadowBlur = item->softShadowBlurRadius(); out.shadowErase = item->softShadowErasedByObject();
		out.shadowOpacity = item->softShadowHasObjectTransparency() ? out.fillOpacity : 1-item->softShadowOpacity(); out.shadowBlend = item->softShadowBlendMode();
		if (!artworkNumber(out.shadowX,1000) || !artworkNumber(out.shadowY,1000) || !artworkNumber(out.shadowBlur,100) || out.shadowBlur < 0 ||
			!artworkNumber(out.shadowOpacity,1) || out.shadowOpacity < 0 || out.shadowBlend < 0 || out.shadowBlend > 15 ||
			!artworkColor(doc,item->softShadowColor(),item->softShadowShade(),out.shadowColor))
			return reject(QStringLiteral("Artwork shadow needs valid colour/shade,opacity0–1,offsets within1000pt,blur0–100pt and blend mode0–15."));
		if (item->hasStroke() && (!artworkNumber(item->lineWidth(),1000) || item->lineWidth() < 0 ||
			item->lineStyle() < Qt::NoPen || item->lineStyle() > Qt::CustomDashLine ||
			(item->lineEnd() != Qt::FlatCap && item->lineEnd() != Qt::SquareCap && item->lineEnd() != Qt::RoundCap) ||
			(item->lineJoin() != Qt::MiterJoin && item->lineJoin() != Qt::BevelJoin && item->lineJoin() != Qt::RoundJoin && item->lineJoin() != Qt::SvgMiterJoin)))
			return reject(QStringLiteral("Artwork shadow stroke needs a finite width0–1000pt and valid native pen/cap/join settings, including when the visible border uses a named compound style."));
		out.shadowStroke = item->hasStroke() && item->lineWidth() > 0;
		out.shadowPen = {out.shadowColor,item->lineWidth(),item->lineStyle(),item->lineEnd(),item->lineJoin()};
	}
	qint64 tilePixels = 0;
	if (item->gradientType() == Gradient_Pattern) {
		out.fillPatternTransform = item->patternTransform(); item->patternFlip(out.fillMirrorX,out.fillMirrorY);
		if (!snapshotArtworkPattern(doc,item->pattern(),out.fillPatternTransform,out.fillPattern,tilePixels,dpi/72.0))
			return reject(QStringLiteral("Artwork pattern fill needs an available bounded 32-bit raster tile, finite positive dimensions and a nonsingular transform. Repair its resource/transform or prepare an artwork image; combined fill/mask tiles are limited to 16 million pixels."));
	}
	if (item->maskType() == 3 || item->maskType() == 6 || item->maskType() == 7 || item->maskType() == 8) {
		out.maskPatternTransform = item->maskTransform(); out.maskMirrorX = item->patternMaskMirrorX; out.maskMirrorY = item->patternMaskMirrorY;
		if (!snapshotArtworkPattern(doc,item->patternMask(),out.maskPatternTransform,out.maskPattern,tilePixels,dpi/72.0))
			return reject(QStringLiteral("Artwork pattern mask needs an available bounded 32-bit raster tile, finite positive dimensions and a nonsingular transform. Repair its resource/transform or prepare an artwork image; combined fill/mask tiles are limited to 16 million pixels."));
		out.patternMaskMode = item->maskType() == 3 ? 2 : item->maskType() == 6 ? 4 : item->maskType() == 7 ? 5 : 6;
	}
	const bool mesh = item->gradientType() == Gradient_Mesh || item->gradientType() == Gradient_PatchMesh;
	if (mesh) {
		// Resolve into an export-local value snapshot. Never trust or refresh the
		// item's cached QColor; native caches may be stale after resource edits.
		const auto point = [&](MeshPoint& value) {
			for (const auto& coordinate : {value.gridPoint,value.controlTop,value.controlBottom,value.controlLeft,value.controlRight,value.controlColor})
				if (!artworkNumber(coordinate.x()) || !artworkNumber(coordinate.y())) return false;
			if (!artworkNumber(value.transparency,1) || value.transparency < 0 ||
				!artworkColor(doc,value.colorName,value.shade,value.color)) return false;
			if (value.colorName != CommonStrings::None) {
				// Mesh interpolation uses floating corner colours in native ScPainter.
				// Quantizing them before interpolation changes edge pixels; keep the
				// same precision without applying the monitor/proof display transform.
				RGBColorF rgb; ScColorEngine::getShadeColorRGB(doc.PageColors.value(value.colorName),&doc,rgb,value.shade);
				value.color = QColor::fromRgbF(rgb.r,rgb.g,rgb.b);
			}
			value.color.setAlphaF(value.color.alphaF()*value.transparency); return true;
		};
		if (item->gradientType() == Gradient_Mesh) {
			const auto& source = item->meshGradientArray;
			if (source.size() < 2 || source.size() > 128 || source.first().size() < 2 ||
				source.first().size() > 128 || source.size()*source.first().size() > 16384)
				return reject(QStringLiteral("Artwork mesh needs 2–128 rectangular rows and columns, at most 16384 valid points. Simplify the mesh or prepare an artwork image."));
			for (const auto& row : source)
				if (row.size() != source.first().size()) return reject(QStringLiteral("Artwork mesh rows have inconsistent column counts."));
			out.mesh = source;
			for (auto& row : out.mesh) {
				for (auto& value : row) if (!point(value)) return reject(QStringLiteral("Artwork mesh point, colour/shade or opacity is invalid. Repair the mesh; export never changes its source caches."));
			}
		} else {
			if (item->meshGradientPatches.isEmpty() || item->meshGradientPatches.size() > 4096)
				return reject(QStringLiteral("Artwork patch mesh needs 1–4096 valid patches. Simplify the mesh or prepare an artwork image."));
			out.patches = item->meshGradientPatches;
			for (auto& patch : out.patches)
				if (!point(patch.TL) || !point(patch.TR) || !point(patch.BL) || !point(patch.BR))
					return reject(QStringLiteral("Artwork patch mesh point, colour/shade or opacity is invalid. Repair the mesh; export never changes its source caches."));
		}
		out.meshWidth = item->width(); out.meshHeight = item->height();
	}
	if (item->gradientType() == Gradient_Hatch) {
		// ScPainter draws each hatch line in a loop. Bound work as well as pixels;
		// malformed zero/negative/tiny spacing must never reach that loop.
		if (item->hatchType < 0 || item->hatchType > 2 || !artworkNumber(item->hatchDistance, 10000) ||
			item->hatchDistance <= 0 || !artworkNumber(item->hatchAngle, 360000) ||
			std::ceil(std::hypot(item->width(), item->height()) / (2 * item->hatchDistance)) *
				2 * (item->hatchType + 1) > 32768 ||
			!artworkColor(doc, item->hatchForeground, 100, out.hatchForegroundColor) ||
			out.hatchForegroundColor.alpha() == 0 ||
			(item->hatchUseBackground && !artworkColor(doc, item->hatchBackground, 100, out.hatchBackgroundColor)))
			return reject(QStringLiteral("Artwork hatch needs a valid foreground, optional background, single/cross/triple mode, finite positive spacing and angle, and at most 32768 hatch lines. Increase spacing or prepare a smaller artwork image."));
		out.hatch = true; out.hatchType = item->hatchType;
		out.hatchDistance = item->hatchDistance; out.hatchAngle = item->hatchAngle;
		out.hatchWidth = item->width(); out.hatchHeight = item->height();
		out.hatchBackground = item->hatchUseBackground && out.hatchBackgroundColor.alpha() > 0;
	}
	if (!snapshotArtworkGradient(doc, (out.hatch || mesh || out.fillPattern) ? 0 : item->gradientType(), item->fill_gradient, mesh ? QString() : item->gradient(), item->GrExtend,
		{item->GrStartX,item->GrStartY,item->GrEndX,item->GrEndY,item->GrFocalX,item->GrFocalY,item->GrScale,item->GrSkew}, out.fillGradient) ||
		!snapshotArtworkGradient(doc, item->strokeGradientType(), item->stroke_gradient, item->strokeGradient(), item->GrStrokeExtend,
		{item->GrStrokeStartX,item->GrStrokeStartY,item->GrStrokeEndX,item->GrStrokeEndY,item->GrStrokeFocalX,item->GrStrokeFocalY,item->GrStrokeScale,item->GrStrokeSkew}, out.strokeGradient) ||
		!snapshotArtworkGradient(doc, out.maskPattern ? 0 : item->maskType(), item->mask_gradient, item->gradientMask(), item->mask_gradient.repeatMethod(),
		{item->GrMaskStartX,item->GrMaskStartY,item->GrMaskEndX,item->GrMaskEndY,item->GrMaskFocalX,item->GrMaskFocalY,item->GrMaskScale,item->GrMaskSkew}, out.mask))
		return reject(QStringLiteral("Artwork gradient/mask geometry, named resource or stops are invalid; at most 256 bounded stops are supported."));
	const auto appendPen = [&](const QString& name, double shade, double width, int style, int cap, int join) {
		if (!artworkNumber(width, 1000) || width < 0 || style < Qt::NoPen || style > Qt::DashDotDotLine ||
			(cap != Qt::FlatCap && cap != Qt::SquareCap && cap != Qt::RoundCap) ||
			(join != Qt::MiterJoin && join != Qt::BevelJoin && join != Qt::RoundJoin && join != Qt::SvgMiterJoin)) return false;
		QColor color; if (!artworkColor(doc, name, shade, color)) return false;
		if (width > 0 && color.alpha() && style != Qt::NoPen)
			out.pens.append({color, width, static_cast<Qt::PenStyle>(style), static_cast<Qt::PenCapStyle>(cap), static_cast<Qt::PenJoinStyle>(join)});
		return true;
	};
	if (!item->customLineStyle().isEmpty()) {
		const auto found = doc.docLineStyles.constFind(item->customLineStyle());
		if (found == doc.docLineStyles.cend() || found->size() > 32 || item->strokeGradientType() != 0)
			return reject(QStringLiteral("Artwork compound stroke is missing, excessive or also uses a stroke gradient."));
		for (int i = found->size()-1; i >= 0; --i) {
			const auto& line = found.value()[i];
			if (!appendPen(line.Color, line.Shade, line.Width, line.Dash, line.LineEnd, line.LineJoin))
				return reject(QStringLiteral("Artwork compound stroke contains invalid values."));
		}
	} else {
		if (!appendPen(item->lineColor(), item->lineShade(), item->lineWidth(), item->lineStyle() == Qt::CustomDashLine ? Qt::SolidLine : item->lineStyle(), item->lineEnd(), item->lineJoin()))
			return reject(QStringLiteral("Artwork stroke contains invalid colour, width or line settings."));
		// A valid stroke gradient may be active with no solid fallback colour.
		if (out.pens.isEmpty() && item->strokeGradientType() > 0 && out.strokeGradient.stops.stops() >= 2 &&
			item->lineWidth() > 0 && item->lineStyle() != Qt::NoPen)
			out.pens.append({Qt::black, item->lineWidth(), item->lineStyle(), item->lineEnd(), item->lineJoin()});
		out.dashes = item->dashes(); out.dashOffset = item->dashOffset();
		if (out.dashes.size() > 64 || !artworkNumber(out.dashOffset)) return reject(QStringLiteral("Artwork dash settings exceed their limits."));
		for (double dash : out.dashes) if (!artworkNumber(dash, 10000) || dash <= 0)
			return reject(QStringLiteral("Artwork dash lengths must be finite and positive."));
	}
	QPainterPath path = out.path.toQPainterPath(true);
	if (path.isEmpty()) return reject(QStringLiteral("Artwork path is empty."));
	QPainterPath extent = path;
	for (const auto& pen : out.pens) {
		QPainterPathStroker stroke; stroke.setWidth(pen.width); stroke.setCapStyle(pen.cap);
		stroke.setJoinStyle(pen.join); stroke.setMiterLimit(10);
		extent.addPath(stroke.createStroke(path));
	}
	QTransform rotation; rotation.rotate(out.rotation);
	QRectF bounds = rotation.map(extent).boundingRect();
	if (out.shadow) {
		// Native filled-shape shadows use the item's own pen, even when the
		// visible border uses named compound strokes. Their extents can differ.
		QPainterPath shadowExtent = path;
		if (out.shadowStroke) {
			QPainterPathStroker stroke; stroke.setWidth(out.shadowPen.width); stroke.setCapStyle(out.shadowPen.cap);
			stroke.setJoinStyle(out.shadowPen.join); stroke.setMiterLimit(10);
			shadowExtent.addPath(stroke.createStroke(path));
		}
		const auto shadow = shadowExtent.boundingRect().translated(out.shadowX,out.shadowY).adjusted(-out.shadowBlur,-out.shadowBlur,out.shadowBlur,out.shadowBlur);
		bounds = bounds.united(rotation.mapRect(shadow));
	}
	const double density = dpi / 72.0;
	const auto grid = [](double value) {
		const double nearest = std::round(value);
		return std::abs(value-nearest) <= 0.0000001 ? nearest : value;
	};
	// Avoid a spurious extra pixel for exact sizes such as 120 pt at 300 DPI
	// represented as 500.00000000000006. Keep one genuine antialias padding pixel.
	const double left = std::floor(grid(bounds.left()*density))-1, top = std::floor(grid(bounds.top()*density))-1;
	const double width = std::ceil(grid(bounds.right()*density))+1-left, height = std::ceil(grid(bounds.bottom()*density))+1-top;
	if (!artworkNumber(left, 10000000) || !artworkNumber(top, 10000000) || !artworkNumber(width, 8192) || !artworkNumber(height, 8192) ||
		width < 1 || height < 1 || width*height > 16000000)
		return reject(QStringLiteral("Artwork conversion exceeds 8192 pixels per side or 16 million output pixels. Reduce resolution or prepare a smaller export image."));
	out.size = QSize(int(width), int(height)); out.bounds = QRectF(left/density, top/density, width/density, height/density);
	return true;
}

void artworkGradientGeometry(ScPainter& painter, const ArtworkGradient& gradient, bool mask = false)
{
	const bool radial = gradient.type == 5 || gradient.type == 7 || (mask && gradient.type == 2);
	if (mask) painter.setGradientMask(radial ? VGradient::radial : VGradient::linear, gradient.start, gradient.end,
		radial ? gradient.focal : gradient.start, gradient.scale, gradient.skew);
	else painter.setGradient(radial ? VGradient::radial : VGradient::linear, gradient.start, gradient.end,
		radial ? gradient.focal : gradient.start, gradient.scale, gradient.skew);
}

bool configureEpubImageMask(const PageItem* item, ScPainter* painter, QString& problem, ScPattern* patternSnapshot, double density)
{
	const int type = item->maskType();
	if (type == 0) return true;
	if (type==GradMask_Pattern || type==GradMask_PatternLumAlpha || type==GradMask_PatternLumAlphaInverted || type==GradMask_PatternInverted) {
		const auto found=item->doc()->docPatterns.constFind(item->patternMask());
		const auto reject=[&]() { problem=QStringLiteral("EPUB pattern masks require an available bounded native raster tile, finite positive tile dimensions and a nonsingular bounded transform. Repair the pattern resource/transform or prepare an export image."); return false; };
		if (found==item->doc()->docPatterns.cend()) return reject();
		const auto& pattern=found.value(); auto transform=item->maskTransform();
		QImage pixels = pattern.getPattern();
		if (painter) {
			QTransform sampling; sampling.rotate(transform.rotation); sampling.shear(-transform.skewX,transform.skewY); sampling.scale(transform.scaleX,transform.scaleY);
			const double stretch=patternStretch(sampling);
			pixels=renderSourcePattern(pattern,density*stretch,problem);
			if(pixels.isNull()) return false;
		}
		if (pixels.isNull() || pixels.width()>8192 || pixels.height()>8192 || qint64(pixels.width())*pixels.height()>16000000 ||
			(pixels.format()!=QImage::Format_ARGB32 && pixels.format()!=QImage::Format_ARGB32_Premultiplied && pixels.format()!=QImage::Format_RGB32) ||
			!artworkNumber(pattern.width) || !artworkNumber(pattern.height) || pattern.width<=0 || pattern.height<=0)
			return reject();
		for (double value : {transform.scaleX,transform.scaleY})
			if (!artworkNumber(value,1000) || std::abs(value)<0.001) return reject();
		for (double value : {transform.offsetX,transform.offsetY,transform.rotation})
			if (!artworkNumber(value)) return reject();
		if (!artworkNumber(transform.skewX,1000) || !artworkNumber(transform.skewY,1000)) return reject();
		// Match native full-resolution image drawing, not its preview cache:
		// the pattern scale is expressed relative to the underlying image.
		if (!std::isfinite(item->imageXScale()) || !std::isfinite(item->imageYScale()) || item->imageXScale()<=0 || item->imageYScale()<=0) return reject();
		transform.scaleX/=item->imageXScale(); transform.scaleY/=item->imageYScale();
		QTransform matrix; matrix.translate(transform.offsetX,transform.offsetY); matrix.rotate(transform.rotation);
		matrix.shear(-transform.skewX,transform.skewY); matrix.scale(transform.scaleX,transform.scaleY);
		matrix.scale(pattern.width/pixels.width(),pattern.height/pixels.height());
		if (!matrix.isInvertible() || !std::isfinite(matrix.determinant()) || std::abs(matrix.determinant())<1e-12) return reject();
		if (painter) {
			if (!patternSnapshot) return reject();
			// Copy pixels/dimensions only, never source pattern items or mutable
			// document previews. ScPainter applies the native alpha/luminance
			// and inversion policy to its own temporary pixel copy.
			patternSnapshot->width=pattern.width; patternSnapshot->height=pattern.height;
			patternSnapshot->pattern=pixels.copy(); if (patternSnapshot->pattern.isNull()) return reject();
			painter->setPatternMask(patternSnapshot,transform,item->patternMaskMirrorX,item->patternMaskMirrorY);
			painter->setMaskMode(type==GradMask_Pattern ? 2 : type==GradMask_PatternLumAlpha ? 4 : type==GradMask_PatternLumAlphaInverted ? 5 : 6);
		}
		return true;
	}
	ArtworkGradient mask;
	if ((type != 1 && type != 2 && type != 4 && type != 5) ||
		!snapshotArtworkGradient(*item->doc(), type, item->mask_gradient, item->gradientMask(), item->mask_gradient.repeatMethod(),
			{item->GrMaskStartX,item->GrMaskStartY,item->GrMaskEndX,item->GrMaskEndY,item->GrMaskFocalX,item->GrMaskFocalY,item->GrMaskScale,item->GrMaskSkew}, mask) ||
		mask.stops.stops() < 2)
	{
		problem = QStringLiteral("EPUB image masks support bounded linear/radial alpha or luminance gradients with 2 to 256 valid stops, or validated native raster pattern snapshots. Missing resources or invalid geometry/colours need repair or a prepared export image.");
		return false;
	}
	if (painter) {
		painter->setMaskMode(type == 1 || type == 2 ? 1 : 3);
		painter->mask_gradient = mask.stops;
		artworkGradientGeometry(*painter, mask, true);
	}
	return true;
}
}

namespace {
QImage renderArtworkPixels(ArtworkPaint paint, double density)
{
	QImage pixels(paint.size, QImage::Format_ARGB32_Premultiplied);
	if (pixels.isNull()) return {};
	pixels.fill(Qt::transparent); pixels.setColorSpace(QColorSpace(QColorSpace::SRgb));
	ScPainter painter(&pixels, pixels.width(), pixels.height());
	painter.scale(density, density);
	painter.translate(-paint.bounds.left(), -paint.bounds.top()); painter.rotate(paint.rotation);
	if (paint.shadow) {
		painter.save(); painter.beginLayer(paint.shadowOpacity,paint.shadowBlend);
		painter.setFillRule(paint.fillRule); painter.setBrush(paint.shadowColor); painter.setBrushOpacity(1); painter.setFillMode(ScPainter::Solid);
		FPointArray path = paint.path; path.translate(paint.shadowX,paint.shadowY);
		painter.setupPolygon(&path); painter.fillPath();
		if (paint.shadowStroke) {
			const auto& pen = paint.shadowPen; painter.setStrokeMode(ScPainter::Solid); painter.setPen(pen.color,pen.width,pen.style,pen.cap,pen.join); painter.setPenOpacity(1); painter.strokePath();
		}
		if (paint.shadowBlur > 0) painter.blur(paint.shadowBlur*density);
		if (paint.shadowErase) {
			painter.setupPolygon(&paint.path); painter.setBlendModeFill(19); painter.fillPath();
			if (paint.shadowStroke) { painter.setBlendModeStroke(19); painter.strokePath(); }
		}
		painter.endLayer(); painter.restore();
	}
	painter.setBlendModeFill(paint.fillBlend); painter.setBlendModeStroke(paint.strokeBlend);
	painter.setFillRule(paint.fillRule); painter.setBrush(paint.fill); painter.setBrushOpacity(paint.fillOpacity);
	if (paint.fillPattern) {
		painter.setFillMode(ScPainter::Pattern); painter.setPattern(&*paint.fillPattern,paint.fillPatternTransform,paint.fillMirrorX,paint.fillMirrorY);
	} else if (!paint.mesh.isEmpty() || !paint.patches.isEmpty()) {
		painter.setFillMode(ScPainter::Gradient);
		const FPoint a(0,0), b(paint.meshWidth,0), c(paint.meshWidth,paint.meshHeight), d(0,paint.meshHeight);
		if (!paint.mesh.isEmpty()) painter.setMeshGradient(a,b,c,d,paint.mesh);
		else painter.setMeshGradient(a,b,c,d,paint.patches);
	} else if (paint.hatch) {
		painter.setFillMode(ScPainter::Hatch);
		painter.setHatchParameters(paint.hatchType, paint.hatchDistance, paint.hatchAngle,
			paint.hatchBackground, paint.hatchBackgroundColor, paint.hatchForegroundColor,
			paint.hatchWidth, paint.hatchHeight);
	} else if (paint.fillGradient.type && paint.fillGradient.stops.stops() >= 2) {
		painter.setFillMode(ScPainter::Gradient); painter.fill_gradient = paint.fillGradient.stops;
		artworkGradientGeometry(painter, paint.fillGradient);
	} else painter.setFillMode(paint.fill.alpha() ? ScPainter::Solid : ScPainter::None);
	if (paint.maskPattern) {
		painter.setMaskMode(paint.patternMaskMode); painter.setPatternMask(&*paint.maskPattern,paint.maskPatternTransform,paint.maskMirrorX,paint.maskMirrorY);
	} else if (paint.mask.type) {
		painter.setMaskMode(paint.mask.type == 1 || paint.mask.type == 2 ? 1 : 3);
		painter.mask_gradient = paint.mask.stops; artworkGradientGeometry(painter, paint.mask, true);
	}
	painter.setupPolygon(&paint.path); painter.fillPath(); painter.setMaskMode(0);
	painter.setPenOpacity(paint.strokeOpacity);
	for (const auto& pen : paint.pens) {
		painter.setPen(pen.color, pen.width, pen.style, pen.cap, pen.join);
		if (!paint.dashes.isEmpty()) painter.setDash(paint.dashes, paint.dashOffset);
		if (paint.strokeGradient.type && paint.strokeGradient.stops.stops() >= 2) {
			painter.setStrokeMode(ScPainter::Gradient); painter.stroke_gradient = paint.strokeGradient.stops;
			artworkGradientGeometry(painter, paint.strokeGradient);
		} else painter.setStrokeMode(ScPainter::Solid);
		painter.setupPolygon(&paint.path); painter.strokePath();
	}
	painter.end();
	return pixels;
}

// Rebuild pattern resources from their original members in an export-local
// image. Never call DrawObj/createPreview or change document/cache ownership.
QImage renderSourcePattern(const ScPattern& pattern, double requestedDensity, QString& problem)
{
	struct Budget { QSet<const ScPattern*> active; QSet<const PageItem*> ancestors; int members {0}; qint64 pixels {0}; };
	static thread_local Budget* current = nullptr;
	Budget local;
	const auto previous = current;
	if (!current) current = &local;
	const auto restore = qScopeGuard([&] { current = previous; });
	const auto fail = [&](const QString& why) -> QImage {
		problem = QStringLiteral("EPUB pattern source conversion: ") + why + QStringLiteral(" Repair the original pattern members or prepare a source-resolution sRGB artwork copy; no cached thumbnail is enlarged and source resources stay unchanged.");
		return {};
	};
	if (!std::isfinite(requestedDensity) || requestedDensity <= 0 || !artworkNumber(pattern.width) || !artworkNumber(pattern.height) || pattern.width <= 0 || pattern.height <= 0)
		return fail(QStringLiteral("Invalid sampling scale or tile dimensions."));
	if (current->active.contains(&pattern) || current->active.size() >= 8)
		return fail(QStringLiteral("Cyclic or more than eight nested patterns."));
	current->active.insert(&pattern);
	const auto unstack = qScopeGuard([&] { current->active.remove(&pattern); });
	if (pattern.items.isEmpty())
	{
		// A raster-only resource is authoritative, not a vector preview. It may
		// be used at its existing resolution, but missing detail is not invented.
		const auto& tile = pattern.getPattern();
		if (tile.isNull() || tile.width() > 8192 || tile.height() > 8192 || qint64(tile.width())*tile.height() > 16000000-current->pixels ||
			(tile.format()!=QImage::Format_ARGB32 && tile.format()!=QImage::Format_ARGB32_Premultiplied && tile.format()!=QImage::Format_RGB32) ||
			tile.width()+0.000001 < pattern.width*requestedDensity || tile.height()+0.000001 < pattern.height*requestedDensity)
			return fail(QStringLiteral("Raster-only tile is unavailable, excessive or below the requested output resolution."));
		current->pixels += qint64(tile.width())*tile.height();
		QImage copy = tile.copy();
		if (copy.colorSpace().isValid() && copy.colorSpace()!=QColorSpace(QColorSpace::SRgb)) copy=copy.convertedToColorSpace(QColorSpace(QColorSpace::SRgb));
		if (copy.isNull()) return fail(QStringLiteral("Raster tile colour conversion failed."));
		copy.setColorSpace(QColorSpace(QColorSpace::SRgb));
		return copy.convertToFormat(QImage::Format_ARGB32_Premultiplied);
	}
	// Keep the established native 500px sampling floor for small repeated
	// tiles, but render again at the required source/output density when larger.
	const double density = std::max(requestedDensity, 500.0/std::max(pattern.width,pattern.height));
	const double width = std::ceil(pattern.width*density), height = std::ceil(pattern.height*density);
	if (!std::isfinite(width) || !std::isfinite(height) || width < 1 || height < 1 || width > 8192 || height > 8192 || width*height > 16000000-current->pixels)
		return fail(QStringLiteral("Source-resolution tiles exceed 8192 pixels per side or the cumulative16-million-pixel budget."));
	current->pixels += qint64(width)*qint64(height);
	QImage output(int(width),int(height),QImage::Format_ARGB32_Premultiplied);
	if (output.isNull()) return fail(QStringLiteral("Cannot allocate the bounded source tile."));
	output.fill(Qt::transparent); output.setColorSpace(QColorSpace(QColorSpace::SRgb));
	ScPainter painter(&output,output.width(),output.height());
	painter.scale(output.width()/pattern.width,output.height()/pattern.height);
	FPointArray clip; QPainterPath rectangle; rectangle.addRect(0,0,pattern.width,pattern.height); clip.fromQPainterPath(rectangle);
	painter.setupPolygon(&clip); painter.setClipPath();
	std::function<bool(const PageItem*, int, double)> draw = [&](const PageItem* member, int depth, double memberDensity) {
		if (!member || member->doc()!=pattern.doc || depth>8 || ++current->members>256 || current->ancestors.contains(member) ||
			!artworkNumber(member->gXpos) || !artworkNumber(member->gYpos) || !artworkNumber(member->rotation(),360000)) return false;
		current->ancestors.insert(member);
		const auto pop = qScopeGuard([&] { current->ancestors.remove(member); });
		painter.save(); const auto restorePainter = qScopeGuard([&] { painter.restore(); });
		// ScPainter::save restores the Cairo transform/clip, not these native
		// paint fields. Each member must start independent of its predecessor.
		painter.setMaskMode(0);painter.setBrushOpacity(1);painter.setPenOpacity(1);
		painter.setBlendModeFill(0);painter.setBlendModeStroke(0);
		painter.translate(member->gXpos,member->gYpos);
		if (member->isGroup()) {
			const double opacity=1-member->fillTransparency();
			if (!artworkNumber(member->width()) || !artworkNumber(member->height()) || !artworkNumber(member->groupWidth) || !artworkNumber(member->groupHeight) ||
				member->width()<=0 || member->height()<=0 || member->groupWidth<=0 || member->groupHeight<=0 || !std::isfinite(opacity) || opacity<0 || opacity>1 ||
				member->fillBlendmode()<0 || member->fillBlendmode()>15 || member->maskType()!=0 || member->hasSoftShadow()) return false;
			if (member->groupClipping()) {
				if (member->PoLine.size()<4 || member->PoLine.size()>8192 || member->PoLine.size()%4) return false;
				for(int n=0;n<member->PoLine.size();++n) if(!member->PoLine.isMarker(n) &&
					(!artworkNumber(member->PoLine.point(n).x()) || !artworkNumber(member->PoLine.point(n).y()))) return false;
			}
			painter.rotate(member->rotation());
			if (member->imageFlippedH()) {painter.translate(member->width(),0);painter.scale(-1,1);}
			if (member->imageFlippedV()) {painter.translate(0,member->height());painter.scale(1,-1);}
			FPointArray groupClip=member->PoLine;
			if (member->groupClipping()) painter.beginLayer(opacity,member->fillBlendmode(),&groupClip);
			else painter.beginLayer(opacity,member->fillBlendmode());
			painter.scale(member->width()/member->groupWidth,member->height()/member->groupHeight);
			const double childDensity=memberDensity*std::max(member->width()/member->groupWidth,member->height()/member->groupHeight);
			bool ok=std::isfinite(childDensity)&&childDensity>0; if(ok) for (const auto* child : member->groupItemList) if (!draw(child,depth+1,childDensity)) {ok=false;break;}
			painter.endLayer(); return ok;
		}
		if (member->isImageFrame()) {
			// Image frame paint needs its own semantic composition; never discard
			// it just because the original source pixels are available.
			if (member->fillColor()!=CommonStrings::None || member->lineColor()!=CommonStrings::None || member->gradientType()!=0 ||
				member->strokeGradientType()!=0 || member->hasSoftShadow() || member->fillBlendmode()!=0 || member->lineBlendmode()!=0 || member->fillTransparency()!=0) return false;
			const auto image = extractLinkedImageFrameImpl(member,{},false,memberDensity);
			if (!image.ready()) { problem=image.detail; return false; }
			auto pixels=QImage::fromData(image.asset.data).convertToFormat(QImage::Format_ARGB32);
			if (qint64(pixels.width())*pixels.height()>16000000-current->pixels) return false;
			current->pixels+=qint64(pixels.width())*pixels.height();
			// Validate using the bounded crop path, but draw the original samples
			// straight into the final tile. Cropping to an intermediate low-density
			// grid and enlarging it would add a second interpolation/alpha loss.
			const int samples=image.asset.displayWidth>0?qRound(pixels.width()/image.asset.displayWidth):1;
			if (pixels.isNull() || renderEpubImageCrop(member,pixels,problem,samples).isNull()) return false;
			painter.rotate(member->rotation());
			ScPattern maskTile;
			if(!configureEpubImageMask(member,&painter,problem,&maskTile,memberDensity)) return false;
			painter.setupPolygon(&member->PoLine);painter.setClipPath();
			if(member->imageFlippedH()){painter.translate(member->width(),0);painter.scale(-1,1);}
			if(member->imageFlippedV()){painter.translate(0,member->height());painter.scale(1,-1);}
			if(!member->imageClip.empty()){painter.setupPolygon(&member->imageClip);painter.setClipPath();}
			painter.translate(member->imageXOffset()*member->imageXScale(),member->imageYOffset()*member->imageYScale());
			painter.rotate(member->imageRotation());painter.scale(member->imageXScale()/samples,member->imageYScale()/samples);painter.drawImage(&pixels);return true;
		}
		ArtworkPaint paint;
		if(member->fillBlendmode()!=0 || member->lineBlendmode()!=0 || (member->hasSoftShadow()&&member->softShadowBlendMode()!=0)) return false;
		const double dpi=std::ceil(memberDensity*72);
		if (dpi>1000000 || !snapshotArtwork(member,int(dpi),paint,problem)) return false;
		if (qint64(paint.size.width())*paint.size.height()>16000000-current->pixels) return false;
		current->pixels+=qint64(paint.size.width())*paint.size.height();
		auto pixels=renderArtworkPixels(paint,dpi/72.0).convertToFormat(QImage::Format_ARGB32);
		if (pixels.isNull()) return false;
		painter.translate(paint.bounds.left(),paint.bounds.top()); painter.scale(paint.bounds.width()/pixels.width(),paint.bounds.height()/pixels.height()); painter.drawImage(&pixels); return true;
	};
	bool ok=true; for (const auto* member : pattern.items) if (!draw(member,0,density)) {ok=false;break;}
	painter.end();
	if (!ok) return fail(QStringLiteral("Unsupported, invalid or excessive original member content. ")+problem);
	return output;
}
}

ImageFrameResult extractArtworkFrame(const PageItem* item)
{
	const auto options = savedArtworkOptions(item);
	if (!options || !options->enabled)
		return {EpubReadingOrder::Status::UnsupportedContent, QStringLiteral("Choose valid explicit EPUB artwork conversion settings. Conversion is never enabled automatically."), {}, {}};
	ArtworkPaint paint; QString problem;
	if (!snapshotArtwork(item, options->resolution, paint, problem))
		return {EpubReadingOrder::Status::UnsupportedContent, problem, {}, {}};
	const auto pixels = renderArtworkPixels(paint, options->resolution / 72.0);
	if (pixels.isNull()) return {EpubReadingOrder::Status::UnsupportedContent, QStringLiteral("Could not allocate the bounded artwork image."), {}, {}};
	QByteArray bytes; QBuffer encoded(&bytes);
	if (!encoded.open(QIODevice::WriteOnly) || !epubRgbPixels(pixels).save(&encoded, "PNG") || bytes.size() > 64*1024*1024)
		return {EpubReadingOrder::Status::UnsupportedContent, QStringLiteral("Could not encode artwork within the 64 MiB PNG limit."), {}, {}};
	EpubExport::Block block {EpubExport::BlockKind::Image, options->description};
	block.imageIndex = 0; block.decorative = options->decorative; block.imageAltLanguage = options->language;
	block.imageWidthPercent = options->widthPercent;
	return {EpubReadingOrder::Status::Ready, {}, block, {bytes, QStringLiteral("image/png")}};
}

ImageFrameResult extractRectangleFrame(const PageItem* item)
{
	if (!plainRectangleGeometry(item) || item->rotation() != 0 || item->gradientType() != 0 ||
		item->strokeGradientType() != 0 || item->maskType() != 0 || item->fillBlendmode() != 0 ||
		item->lineBlendmode() != 0 || item->hasSoftShadow() || !item->pattern().isEmpty() ||
		!item->strokePattern().isEmpty() || !item->customLineStyle().isEmpty() || !item->dashes().isEmpty() ||
		item->lineStyle() != Qt::SolidLine)
		return {EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("This rectangle uses rotation, gradients, masks, effects or a complex stroke that reflowable EPUB cannot preserve yet."), {}, {}};
	EpubExport::RectangleStyle style;
	style.width = item->width();
	style.height = item->height();
	style.strokeWidth = item->lineWidth();
	style.fillOpacity = 1 - item->fillTransparency();
	style.strokeOpacity = 1 - item->lineTransparency();
	style.strokeJoin = item->lineJoin() == Qt::RoundJoin ? 1 : item->lineJoin() == Qt::BevelJoin ? 2 : 0;
	const auto color = [&](const QString& name, double shade, QString& output) {
		if (!std::isfinite(shade) || shade < 0 || shade > 100)
			return false;
		if (name == QLatin1String("None"))
		{
			output = QStringLiteral("none");
			return true;
		}
		const auto found = item->doc()->PageColors.constFind(name);
		if (found == item->doc()->PageColors.cend())
			return false;
		RGBColor rgb;
		ScColorEngine::getShadeColorRGB(found.value(), item->doc(), rgb, shade);
		output = QColor(rgb.r, rgb.g, rgb.b).name(QColor::HexRgb);
		return true;
	};
	if (!color(item->fillColor(), item->fillShade(), style.fill) || !color(item->lineColor(), item->lineShade(), style.stroke))
		return {EpubReadingOrder::Status::UnsupportedContent, QStringLiteral("The rectangle has an invalid fill or stroke colour."), {}, {}};
	const auto asset = EpubExport::rectangleImageAsset(style);
	if (asset.data.isEmpty())
		return {EpubReadingOrder::Status::UnsupportedContent, QStringLiteral("The rectangle has invalid dimensions or opacity."), {}, {}};
	EpubExport::Block block {EpubExport::BlockKind::Image, {}, 0};
	block.imageIndex = 0;
	// Turning raster conversion off must not discard an authored alternative
	// or decorative role when this plain rectangle can still export as SVG.
	const auto options = savedArtworkOptions(item);
	if (!options) return {EpubReadingOrder::Status::UnsupportedContent, QStringLiteral("The rectangle has invalid EPUB artwork settings."), {}, {}};
	if (options) {
		block.text = options->description; block.decorative = options->decorative;
		block.imageAltLanguage = options->language; block.imageWidthPercent = options->widthPercent;
	}
	return {EpubReadingOrder::Status::Ready, {}, block, asset};
}

bool hasRankedImageOrder(const ScribusDoc& document)
{
	QSet<PageItem*> visited;
	std::function<bool(PageItem*)> visit = [&](PageItem* item) -> bool
	{
		if (!item || visited.contains(item) || item->isMasterItem() || !item->printEnabled())
			return false;
		visited.insert(item);
		if ((item->isImageFrame() || canRankRectangleFrame(item) || canRankArtwork(item)) && !excludedFromPublication(item) && savedOrder(item) != -1)
			return true;
		if (item->isGroup())
		{
			for (PageItem* child : item->getChildren())
			{
				if (visit(child))
					return true;
			}
		}
		return false;
	};
	for (PageItem* item : document.DocItems)
	{
		if (visit(item))
			return true;
	}
	return false;
}

QVector<PageItem*> storyRoots(ScribusDoc& document)
{
	QVector<PageItem*> roots;
	const DocumentContent content = collectContent(document);
	if (content.scan.status == EpubReadingOrder::Status::InvalidChain)
		return roots;
	for (PageItem* item : content.textFrames)
	{
		if (canRankStoryRoot(item))
			roots.append(item);
	}
	return roots;
}

bool assignSavedOrder(ScribusDoc& document, const QVector<PageItem*>& orderedRoots)
{
	if (hasRankedImageOrder(document))
		return false;
	const DocumentContent content = collectContent(document);
	if (content.scan.status == EpubReadingOrder::Status::InvalidChain)
		return false;
	QVector<PageItem*> allRoots;
	for (PageItem* item : content.textFrames)
	{
		if (canRankStoryRoot(item))
			allRoots.append(item);
	}
	if (allRoots.isEmpty() || orderedRoots.size() != allRoots.size())
		return false;
	QSet<PageItem*> expected;
	for (PageItem* root : allRoots)
		expected.insert(root);
	QSet<PageItem*> selected;
	for (PageItem* root : orderedRoots)
	{
		if (!expected.contains(root) || selected.contains(root))
			return false;
		selected.insert(root);
	}
	// A former chain root may retain a rank after relinking. Clear only our
	// reserved attribute on non-root text frames while keeping all other data.
	UndoTransaction transaction;
	if (!document.isLoading() && UndoManager::undoEnabled())
		transaction = UndoManager::instance()->beginTransaction(QObject::tr("EPUB Reading Order"), nullptr, QObject::tr("Assign Reading Order"));
	bool changed = false;
	for (PageItem* item : content.textFrames)
	{
		if (item->prevInChain() && savedOrder(item) != -1)
			changed |= writeSavedOrder(item, 0);
	}
	for (int index = 0; index < orderedRoots.size(); ++index)
		changed |= writeSavedOrder(orderedRoots.at(index), index + 1);
	if (transaction)
		transaction.commit();
	if (changed)
		document.changed();
	return true;
}

QVector<PageItem*> rankableItems(const ScribusDoc& document)
{
	return rankableItemsFromContent(collectContent(document));
}

int savedExclusion(const PageItem* item)
{
	if (!item)
		return -1;
	const auto attributes = item->getObjectAttributes(exclusionAttributeName());
	if (attributes.isEmpty())
		return 0;
	if (attributes.size() != 1 || attributes.first().type != QLatin1String("Boolean"))
		return -1;
	if (attributes.first().value == QLatin1String("true"))
		return 1;
	return attributes.first().value == QLatin1String("false") ? 0 : -1;
}

QVector<PageItem*> publicationItems(const ScribusDoc& document)
{
	QVector<PageItem*> result;
	QSet<PageItem*> visited;
	std::function<void(PageItem*)> visit = [&](PageItem* item) {
		if (!item || visited.contains(item) || !hasRankableAncestors(item))
			return;
		visited.insert(item);
		if (item->isGroup())
		{
			for (auto* child : item->getChildren())
				visit(child);
		}
		else if (!item->isNoteFrame() && !item->isTableCell() &&
			(!item->isTextFrame() || !item->prevInChain()))
			result.append(item);
	};
	for (auto* item : document.DocItems)
		visit(item);
	return result;
}

bool assignPublication(ScribusDoc& document, const QVector<PageItem*>& included,
	const QVector<PageItem*>& excluded)
{
	const auto candidates = publicationItems(document);
	const QSet<PageItem*> expected(candidates.cbegin(), candidates.cend());
	QSet<PageItem*> selected;
	for (const auto& list : {included, excluded})
		for (auto* item : list)
		{
			if (!expected.contains(item) || selected.contains(item))
				return false;
			selected.insert(item);
		}
	if (expected.isEmpty() || selected != expected)
		return false;
	// Do not use exclusions to bypass malformed document hierarchy validation.
	const auto content = collectContent(document, nullptr, false);
	if (content.scan.status == EpubReadingOrder::Status::InvalidChain)
		return false;
	UndoTransaction transaction;
	if (!document.isLoading() && UndoManager::undoEnabled())
		transaction = UndoManager::instance()->beginTransaction(QObject::tr("EPUB Publication"), nullptr, QObject::tr("Assign Content and Order"));
	const QSet<PageItem*> omitted(excluded.cbegin(), excluded.cend());
	bool changed = false;
	for (auto* item : candidates)
	{
		if (savedExclusion(item) == (omitted.contains(item) ? 1 : 0))
			continue; // Preserve valid explicit false and unchanged legacy metadata.
		ObjAttrVector after;
		if (omitted.contains(item))
		{
			ObjectAttribute attribute;
			attribute.name = exclusionAttributeName();
			attribute.type = QStringLiteral("Boolean");
			attribute.value = QStringLiteral("true");
			after.append(attribute);
		}
		changed |= writePublicationAttribute(item, exclusionAttributeName(), after);
	}
	int rank = 0;
	QSet<PageItem*> ranked;
	for (auto* item : included)
		if (canRankStoryRoot(item) || canRankImageFrame(item) || canRankRectangleFrame(item) || canRankArtwork(item))
		{
			changed |= writeSavedOrder(item, ++rank);
			ranked.insert(item);
		}
	// Clear ranks on omitted/artwork units and stale linked continuations.
	for (auto* item : candidates + content.orderedFrames)
		if (!ranked.contains(item) && savedOrder(item) != -1)
			changed |= writeSavedOrder(item, 0);
	if (transaction)
		transaction.commit();
	if (changed)
		document.changed();
	return true;
}

StyleNames usedStyleNames(const ScribusDoc& document, bool includeExcluded)
{
	QSet<QString> paragraphNames;
	QSet<QString> characterNames;
	const auto collectStory = [&](const StoryText& story, int begin = 0, int end = -1) {
		if (end < 0)
			end = story.length();
		auto collectParagraph = [&](int position) {
			const ParagraphStyle& style = story.paragraphStyle(position);
			const BaseStyle* parent = style.hasParent() ? style.parentStyle() : nullptr;
			if (parent && !parent->isDefaultStyle())
				paragraphNames.insert(parent->name());
		};
		int paragraphStart = begin;
		for (int position = begin; position < end; ++position)
		{
			if (story.text(position) == SpecialChars::PARSEP)
			{
				collectParagraph(paragraphStart);
				paragraphStart = position + 1;
				continue;
			}
			if (story.hasMark(position, MARKAnchorType) || story.hasMark(position, MARKNoteFrameType))
				continue; // Invisible targets do not require character-style semantics.
			const CharStyle& style = story.charStyle(position);
			const BaseStyle* parent = style.hasParent() ? style.parentStyle() : nullptr;
			if (parent && !parent->isDefaultStyle())
				characterNames.insert(parent->name());
		}
		collectParagraph(paragraphStart);
	};
	const auto omittedNotes = includeExcluded ? QSet<const TextNote*>() : excludedNativeNotes(document);
	const auto collectNoteFrame = [&](const PageItem* frame) {
		const auto& story = frame->itemText;
		if (omittedNotes.isEmpty())
		{
			collectStory(story);
			return;
		}
		QVector<int> markers;
		for (int position = 0; position < story.length(); ++position)
			if (story.hasMark(position, MARKNoteFrameType))
				markers.append(position);
		// Malformed frames still go through the exporter validator, not omission.
		if (markers.isEmpty() || markers.first() != 0)
			collectStory(story);
		else
			for (int index = 0; index < markers.size(); ++index)
				if (!omittedNotes.contains(story.mark(markers.at(index))->getNotePtr()))
				{
					int end = index + 1 < markers.size() ? markers.at(index + 1) : story.length();
					if (index + 1 < markers.size() && end > markers.at(index) && story.text(end - 1) == SpecialChars::PARSEP)
						--end;
					collectStory(story, markers.at(index), end);
				}
	};
	QSet<const PageItem*> visitedAnchored;
	std::function<void(const PageItem*, int)> collectAnchored = [&](const PageItem* object, int depth) {
		if (!object || depth > 16 || visitedAnchored.size() >= 4096 || visitedAnchored.contains(object) ||
			!hasRankableAncestors(object) || (!includeExcluded && excludedFromPublication(object))) return;
		visitedAnchored.insert(object);
		if (object->isGroup())
		{
			for (auto* child : object->getChildren()) collectAnchored(child, depth + 1);
			return;
		}
		if (const auto* table = object->asTable())
		{
			if (table->rows() < 1 || table->rows() > 1000 || table->columns() < 1 || table->columns() > 100 ||
				qint64(table->rows()) * table->columns() > 10000) return;
			for (int row = 0; row < table->rows(); ++row)
				for (int column = 0; column < table->columns(); ++column)
				{
					const auto cell = table->cellAt(row, column);
					if (cell.isValid() && cell.textFrame() && cell.row() == row && cell.column() == column)
						collectStory(cell.textFrame()->itemText);
				}
			return;
		}
		if (object->isNoteFrame())
		{
			collectNoteFrame(object);
			return;
		}
		if (!object->isTextFrame() || object->prevInChain()) return;
		collectStory(object->itemText);
		for (int position = 0; position < object->itemText.length(); ++position)
			if (object->itemText.hasObject(position) && !object->itemText.hasMark(position))
				collectAnchored(document.FrameItems.value(object->itemText.object(position).getInlineCharID(), nullptr), depth + 1);
	};
	const auto content = collectContent(document, nullptr, !includeExcluded);
	for (const PageItem* item : content.textFrames)
	{
		if (item->prevInChain())
			continue;
		collectAnchored(item, 0);
	}
	for (const auto* frame : content.noteFrames)
		collectNoteFrame(frame);
	StyleNames names;
	names.paragraph = paragraphNames.values();
	names.character = characterNames.values();
	names.paragraph.sort(Qt::CaseInsensitive);
	names.character.sort(Qt::CaseInsensitive);
	return names;
}

EpubReadingOrder::ParagraphStyleMap savedParagraphStyleMappings(const ScribusDoc& document)
{
	EpubReadingOrder::ParagraphStyleMap result;
	for (int index = 0; index < document.paragraphStyles().count(); ++index)
	{
		const auto& style = document.paragraphStyles()[index];
		if (style.epubHeadingLevel() >= 0 && style.epubHeadingLevel() <= 6)
			result.insert(style.name(), style.epubHeadingLevel());
	}
	return result;
}

EpubReadingOrder::CharacterStyleMap savedCharacterStyleMappings(const ScribusDoc& document)
{
	EpubReadingOrder::CharacterStyleMap result;
	for (int index = 0; index < document.charStyles().count(); ++index)
	{
		const auto& style = document.charStyles()[index];
		if (style.epubSemantic() >= 0 && style.epubSemantic() <= 2)
			result.insert(style.name(), static_cast<EpubExport::InlineKind>(style.epubSemantic()));
	}
	return result;
}

QStringList lineSpacingWarnings(const ScribusDoc& document)
{
	int fixedStories = 0;
	for (const PageItem* item : rankableItems(document))
	{
		if (!item->isTextFrame() || item->prevInChain() || item->itemText.length() == 0)
			continue;
		bool hasFixedLeading = false;
		for (int position = 0; position < item->itemText.length(); ++position)
		{
			if (position != 0 && item->itemText.text(position - 1) != SpecialChars::PARSEP)
				continue;
			if (item->itemText.paragraphStyle(position).lineSpacingMode() == ParagraphStyle::FixedLineSpacing)
			{
				hasFixedLeading = true;
				break;
			}
		}
		fixedStories += hasFixedLeading ? 1 : 0;
	}
	if (fixedStories == 0)
		return {};
	return { QStringLiteral("Fixed Apscribe line spacing occurs in %1 text stories; EPUB readers may use different leading.")
		.arg(fixedStories) };
}

bool assignMixedSavedOrder(ScribusDoc& document, const QVector<PageItem*>& orderedItems)
{
	const DocumentContent content = collectContent(document);
	const QVector<PageItem*> expectedItems = rankableItemsFromContent(content);
	if (expectedItems.isEmpty() || orderedItems.size() != expectedItems.size())
		return false;
	QSet<PageItem*> expected;
	for (PageItem* item : expectedItems)
		expected.insert(item);
	QSet<PageItem*> selected;
	for (PageItem* item : orderedItems)
	{
		if (!expected.contains(item) || selected.contains(item))
			return false;
		selected.insert(item);
	}
	// Relinking or embedding may leave ranks on units that are no longer
	// independently rankable. Clear only the reserved EPUB rank attribute.
	UndoTransaction transaction;
	if (!document.isLoading() && UndoManager::undoEnabled())
		transaction = UndoManager::instance()->beginTransaction(QObject::tr("EPUB Reading Order"), nullptr, QObject::tr("Assign Reading Order"));
	bool changed = false;
	for (PageItem* item : content.orderedFrames)
	{
		if (!expected.contains(item) && savedOrder(item) != -1)
			changed |= writeSavedOrder(item, 0);
	}
	for (int index = 0; index < orderedItems.size(); ++index)
		changed |= writeSavedOrder(orderedItems.at(index), index + 1);
	if (transaction)
		transaction.commit();
	if (changed)
		document.changed();
	return true;
}

PageItem* anchoredGroupFor(const PageItem* item)
{
	QSet<const PageItem*> seen;
	PageItem* group = nullptr;
	for (const PageItem* current = item; current; current = current->Parent)
	{
		if (seen.contains(current) || seen.size() >= 64) return nullptr;
		seen.insert(current);
		if (current->isGroup() && current->isEmbedded) group = const_cast<PageItem*>(current);
	}
	return group;
}

QVector<PageItem*> anchoredGroupItems(const PageItem* group)
{
	if (!group || !group->isGroup() || !group->isEmbedded || !hasRankableAncestors(group)) return {};
	QSet<const PageItem*> seen;
	std::function<bool(const PageItem*, const PageItem*, int)> valid = [&](const PageItem* member, const PageItem* parent, int depth) {
		if (!member || seen.contains(member) || seen.size() >= 4096 || depth > 8 ||
			(parent && member->Parent != parent) || !std::isfinite(member->xPos()) || !std::isfinite(member->yPos())) return false;
		seen.insert(member);
		if (member->isGroup())
			for (auto* child : member->getChildren()) if (!valid(child, member, depth + 1)) return false;
		return true;
	};
	if (!valid(group, nullptr, 0)) return {};
	const auto children = group->getChildren();
	const auto content = collectContent(*group->doc(), nullptr, true, &children);
	if (!content.scan.valid()) return {};
	return naturalReadingOrder(rankableItemsFromContent(content), true);
}

bool assignAnchoredGroupOrder(PageItem* group, const QVector<PageItem*>& orderedItems)
{
	const auto expected = anchoredGroupItems(group);
	if (expected.isEmpty() || (!orderedItems.isEmpty() && orderedItems.size() != expected.size())) return false;
	QSet<PageItem*> remaining(expected.cbegin(), expected.cend());
	for (auto* item : orderedItems) if (!remaining.remove(item)) return false;
	UndoTransaction transaction;
	if (!group->doc()->isLoading() && UndoManager::undoEnabled())
		transaction = UndoManager::instance()->beginTransaction(QObject::tr("EPUB Group Reading Order"), nullptr, QObject::tr("Assign Member Order"));
	bool changed = false;
	const auto children = group->getChildren();
	const auto content = collectContent(*group->doc(), nullptr, true, &children);
	const QSet<PageItem*> ranked(expected.cbegin(), expected.cend());
	for (auto* item : content.orderedFrames)
		if (!ranked.contains(item)) changed |= writeSavedOrder(item, 0); // Stale continuation ranks.
	QList<PageItem*> groups {group};
	while (!groups.isEmpty())
	{
		auto* current = groups.takeLast();
		changed |= writeSavedOrder(current, 0); // Wrapper groups have no separate flow rank.
		for (auto* child : current->getChildren()) if (child->isGroup()) groups.append(child);
	}
	if (orderedItems.isEmpty())
		for (auto* item : expected) changed |= writeSavedOrder(item, 0);
	else
		for (int i = 0; i < orderedItems.size(); ++i) changed |= writeSavedOrder(orderedItems.at(i), i + 1);
	if (transaction) transaction.commit();
	if (changed) group->doc()->changed();
	return true;
}

namespace
{
bool standardBullet(const ParagraphStyle& paragraph)
{
	return paragraph.hasBullet() && !paragraph.hasNum() && paragraph.numLevel() >= 0 && paragraph.numLevel() < EpubExport::maxListDepth &&
		paragraph.bulletStr() == QString(QChar(0x2022));
}

bool supportedBullet(const ParagraphStyle& paragraph)
{
	return paragraph.hasBullet() && !paragraph.hasNum() && paragraph.numLevel() >= 0 &&
		paragraph.numLevel() < EpubExport::maxListDepth && EpubExport::validBulletSymbol(paragraph.bulletStr());
}

bool localOrderedNumber(const ParagraphStyle& paragraph)
{
	const int format = paragraph.numFormat();
	return paragraph.hasNum() && !paragraph.hasBullet() &&
		paragraph.numName() == QLatin1String("<local block>") &&
		(format == Type_1_2_3 || format == Type_i_ii_iii || format == Type_I_II_III ||
			format == Type_a_b_c || format == Type_A_B_C) &&
		paragraph.numLevel() >= 0 && paragraph.numLevel() < EpubExport::maxListDepth &&
		EpubExport::validListLabel(paragraph.numPrefix()) && EpubExport::validListLabel(paragraph.numSuffix()) &&
		paragraph.numStart() > 0 && paragraph.numRestart() == NSRdocument && !paragraph.numOther();
}

bool currentNumberLabel(const ParagraphStyle& style,const QString& label)
{
	if(label.trimmed().isEmpty()||label==QLatin1String("?")||!EpubExport::validListLabel(label))return false;
	const int format=style.numFormat();
	const auto token=format==Type_1_2_3?QStringLiteral("[0-9]+"):format==Type_i_ii_iii?QStringLiteral("[ivxlcdm]+"):
		format==Type_I_II_III?QStringLiteral("[IVXLCDM]+"):format==Type_a_b_c?QStringLiteral("[a-z]"):QStringLiteral("[A-Z]");
	return QRegularExpression(QRegularExpression::escape(style.numPrefix())+token+QRegularExpression::escape(style.numSuffix())+QLatin1Char('$')).match(label).hasMatch();
}

EpubExport::OrderedStyle orderedStyle(const ParagraphStyle& paragraph)
{
	if (paragraph.numFormat() == Type_i_ii_iii)
		return EpubExport::OrderedStyle::LowerRoman;
	if (paragraph.numFormat() == Type_I_II_III)
		return EpubExport::OrderedStyle::UpperRoman;
	if (paragraph.numFormat() == Type_a_b_c)
		return EpubExport::OrderedStyle::LowerAlpha;
	if (paragraph.numFormat() == Type_A_B_C)
		return EpubExport::OrderedStyle::UpperAlpha;
	return EpubExport::OrderedStyle::Decimal;
}

bool extractTextPosition(const CharStyle& style, EpubExport::TextPosition& result)
{
	const bool superscript = style.effects() & ScStyle_Superscript;
	const bool subscript = style.effects() & ScStyle_Subscript;
	result = superscript ? EpubExport::TextPosition::Superscript
		: subscript ? EpubExport::TextPosition::Subscript : EpubExport::TextPosition::Normal;
	return !(superscript && subscript);
}

std::optional<QString> extractTextLanguage(const CharStyle& style, const CharStyle* fallback = nullptr)
{
	// Preserve direct/named-style language choices, not the application's default
	// dictionary language. Unspecified text inherits the author's EPUB language.
	QSet<const CharStyle*> visited;
	for (auto* current = &style; current && !current->isDefaultStyle();
		current = dynamic_cast<const CharStyle*>(current->parentStyle()))
	{
		if (visited.contains(current)) return std::nullopt;
		visited.insert(current);
		if (!current->isInhLanguage()) {
			QString language = current->language();
			// Resolve only exact native dictionary aliases (for example te_IN -> te).
			// The legacy lookup alone also truncates unknown inputs; never use that
			// fallback here or discard a region in an explicitly authored BCP47 tag.
			auto* languages = LanguageManager::instance();
			if (language.contains(QLatin1Char('_')) && languages->langTableIndex(language) >= 0)
				language = languages->getShortAbbrevFromAbbrev(language);
			language.replace(QLatin1Char('_'), QLatin1Char('-')); // Native locale separator, not script inference.
			if (!EpubExport::validTextLanguage(language)) return std::nullopt;
			return language;
		}
	}
	// Effect shaping can reparent only the opening UTF-16 unit. If that
	// chain contains no authored language at all, keep the paragraph's
	// authored language rather than introducing
	// a language boundary inside its conjunct. Never infer a language.
	// An explicitly authored empty choice already returned above.
	return fallback && fallback != &style ? extractTextLanguage(*fallback) : std::optional<QString>(QString());
}

bool extractTextAppearance(const ScribusDoc& document, const CharStyle& style, EpubExport::TextAppearance& appearance)
{
	appearance.family = style.font().family();
	appearance.size = style.fontSize() / 10.0;
	appearance.tracking = style.tracking() / 1000.0;
	appearance.bold = style.font().isBold();
	appearance.italic = style.font().isItalic();
	appearance.underline = style.effects() & ScStyle_Underline;
	appearance.strike = style.effects() & ScStyle_Strikethrough;
	appearance.allCaps = style.effects() & ScStyle_AllCaps;
	appearance.smallCaps = style.effects() & ScStyle_SmallCaps;
	if (!std::isfinite(style.fillShade()) || style.fillShade() < 0 || style.fillShade() > 100)
		return false;
	if (style.fillColor() == QLatin1String("None"))
		appearance.color = QStringLiteral("transparent");
	else
	{
		QColor color;
		if(!artworkColor(document,style.fillColor(),style.fillShade(),color))return false;
		appearance.color=color.name(QColor::HexRgb);
	}
	return appearance.size > 0 && EpubExport::validTextAppearance(appearance);
}

struct VariableExpansion
{
	qsizetype units {0};
	int count {0};
};

bool resolveVariableText(const ScribusDoc& document, const Mark* mark, VariableExpansion& expansion,
	QString& text, QString& problem)
{
	const auto& id = mark->getVariableId();
	if (id.isEmpty())
		text = mark->getString(); // Legacy authored variable-text marks have no registry entry.
	else
	{
		const auto* variable = document.dynamicVariable(id);
		if (document.getDynamicVariableMark(id) != mark ||
			(id != DynamicVariableResolver::idForType(DynamicVariableResolver::DocumentTitle) &&
			 id != DynamicVariableResolver::idForType(DynamicVariableResolver::Author) &&
			 (!variable || variable->id != id || variable->type != DynamicVariableResolver::UserDefined)))
		{
			problem = QStringLiteral("Only registered user variables, document title/author and legacy variable text can be snapshotted for EPUB; missing/unknown variables, print-page fields and running headers need separate semantics.");
			return false;
		}
		// These whitelisted values are independent of layout and do not enter the
		// running-header cache or update the native mark's potentially stale text.
		text = document.resolveDynamicVariable(id);
	}
	if (text.size() > 4096 || !text.isValidUtf16() || expansion.count >= 10000 || expansion.units + text.size() > 1000000)
	{
		problem = QStringLiteral("Variable text exceeds the 4096-unit value, 10000-occurrence or 1000000-unit publication expansion bound, or contains invalid Unicode.");
		return false;
	}
	for (const auto ch : text)
		if (ch.category() == QChar::Other_Control || ch == QChar::ParagraphSeparator ||
			ch == QChar::ObjectReplacementCharacter || ch.unicode() == 0xfffe || ch.unicode() == 0xffff)
		{
			problem = QStringLiteral("Variable text contains a paragraph break, object token or control character; only inline text and forced line breaks can be snapshotted for EPUB.");
			return false;
		}
	expansion.units += text.size();
	++expansion.count; // Count empty values too, so empty marks cannot bypass the bound.
	return true;
}

void reportVariableSnapshots(QVector<PreflightIssue>* issues, const QString& context, int count)
{
	if (issues && count > 0)
		issues->append({PreflightSeverity::Warning, QStringLiteral("variable-text-snapshot"),
			QStringLiteral("%1: %2 variable-text occurrence(s) exported as current plain text with the mark's formatting. Values will not update inside the EPUB; source marks and cached values are unchanged. Print-page fields and running headers are not converted.").arg(context).arg(count)});
}

bool extractTableColor(const ScribusDoc& document, const QString& name, double shade, QString& color)
{
	if (!std::isfinite(shade) || shade < 0 || shade > 100) return false;
	if (name == CommonStrings::None) { color = QStringLiteral("transparent"); return true; }
	const auto found = document.PageColors.constFind(name);
	if (found == document.PageColors.cend()) return false;
	RGBColor rgb;
	ScColorEngine::getShadeColorRGB(found.value(), &document, rgb, shade);
	color = QColor(rgb.r, rgb.g, rgb.b).name(QColor::HexRgb);
	return EpubExport::validTableColor(color);
}

bool extractDropCap(const ScribusDoc& document, const ParagraphStyle& style, const CharStyle& leading,
	bool preserveAppearance, EpubExport::DropCap& cap, QString& problem, const QString& opening)
{
	cap = {};
	if (!style.hasDropCap() || !preserveAppearance) return true;
	cap = {style.dropCapLines(), style.parEffectOffset()};
	cap.preserveCluster=true;
	if (!EpubExport::validDropCap(cap) || !cap.enabled() || style.hasBullet() || style.hasNum())
	{
		problem = QStringLiteral("Drop caps require 2–99 lines, a finite 0–1000 pt gap and ordinary body/heading text. Combined list effects need separate EPUB mapping. Correct the drop-cap settings or disable Preserve supported text appearance.");
		return false;
	}
	if (!style.peCharStyleName().isEmpty()) {
		QSet<QString> visited;QString effectName=style.peCharStyleName();
		while(!effectName.isEmpty()){
			if(visited.contains(effectName)||visited.size()>=64||!document.charStyles().contains(effectName)){
				problem=QStringLiteral("Drop caps refer to a missing, cyclic or excessive effect character-style chain. Restore that style or clear the effect style.");return false;
			}
			visited.insert(effectName);const auto& effect=document.charStyle(effectName);effectName=effect.hasParent()?effect.parent():QString();
		}
		// Match TextShaper's effect-parent resolution on a COPY. Keep direct
		// character overrides; never setCharStyle on the source just to export.
		CharStyle resolved(leading);
		resolved.setContext(&document.charStyles());
		if (resolved.name() != style.peCharStyleName()) resolved.setParent(style.peCharStyleName());
		const int unsupported = ScStyle_Superscript | ScStyle_Subscript | ScStyle_Outline | ScStyle_Shadowed | ScStyle_UnderlineWords;
		if (resolved.font().isNone() || (resolved.effects() & unsupported) || resolved.baselineOffset() != 0 ||
			resolved.scaleH() != 1000 || resolved.scaleV() != 1000 || resolved.wordTracking() != 1 ||
			resolved.backColor() != CommonStrings::None || !resolved.fontFeatures().isEmpty() ||
			(resolved.effects() & ScStyle_Underline && (resolved.underlineOffset() != -1 || resolved.underlineWidth() != -1)) ||
			(resolved.effects() & ScStyle_Strikethrough && (resolved.strikethruOffset() != -1 || resolved.strikethruWidth() != -1)) ||
			!extractTextAppearance(document, resolved, cap.appearance)) {
			problem = QStringLiteral("Drop caps have an unsupported or invalid effect character appearance. Supported mapping includes font face, RGB fill/shade, tracking and default underline/strike/case decorations; baseline shifts, scaling, custom decoration metrics, backgrounds, outline/shadow and font features need additional mapping. Correct the effect style or disable Preserve supported text appearance.");
			return false;
		}
		cap.appearance.size = 0; // Native drop caps fit the selected number of lines.
	}
	// Native effect shaping can reparent only the first UTF-16 unit to its
	// effect style. An unspecified effect language must not erase the
	// paragraph's authored language from the rest of that opening cluster.
	CharStyle languageStyle(leading);
	if(!style.peCharStyleName().isEmpty()){languageStyle.setContext(&document.charStyles());if(languageStyle.name()!=style.peCharStyleName())languageStyle.setParent(style.peCharStyleName());}
	auto language=extractTextLanguage(languageStyle,&style.charStyle());
	if(!language){problem=QStringLiteral("Drop caps have an invalid authored initial language. Correct the paragraph/effect language or clear its override.");return false;}
	cap.language=*language;
	if(style.parEffectIndent()&&style.leftMargin()>0){
		CharStyle resolved(leading);
		if(!style.peCharStyleName().isEmpty()){
			resolved.setContext(&document.charStyles());
			if(resolved.name()!=style.peCharStyleName())resolved.setParent(style.peCharStyleName());
		}
		const int end=EpubExport::dropCapInitialEnd(opening);
		if(end<=0||end>256||resolved.font().isNone()||!resolved.font().hbFont()){
			problem=QStringLiteral("Drop caps with a hanging effect need a bounded opening grapheme and an available declared font. Correct the text/font or disable Preserve supported text appearance.");return false;
		}
		// Shape only a bounded export-local grapheme. Never change the shared
		// native HarfBuzz font scale or insert/split text in the source story.
		auto* parent=reinterpret_cast<hb_font_t*>(resolved.font().hbFont());
		auto* face=hb_font_get_face(parent);
		if(hb_face_get_glyph_count(face)==0){problem=QStringLiteral("Hanging drop caps require an available OpenType face for stable export-local metrics. Clear hanging indentation or use reader-default appearance.");return false;}
		// A sub-font inherits the native FreeType callbacks and their current
		// hinted point-size rounding. Independent OT metrics keep save/reopen
		// output stable even if native layout shaped a different size meanwhile.
		auto* font=hb_font_create(face);hb_ot_font_set_funcs(font);
		unsigned coordinateCount=0;const float* coordinates=hb_font_get_var_coords_design(parent,&coordinateCount);
		if(coordinateCount)hb_font_set_var_coords_design(font,coordinates,coordinateCount);
		hb_font_set_scale(font,1000000,1000000);
		auto* buffer=hb_buffer_create();
		hb_buffer_add_utf16(buffer,opening.utf16(),end,0,end);
		hb_direction_t direction=style.direction()==ParagraphStyle::RTL?HB_DIRECTION_RTL:HB_DIRECTION_LTR;
		for(const auto code:opening.left(end).toUcs4()){
			const auto bidi=QChar::direction(code);
			if(bidi==QChar::DirL){direction=HB_DIRECTION_LTR;break;}
			if(bidi==QChar::DirR||bidi==QChar::DirAL){direction=HB_DIRECTION_RTL;break;}
		}
		hb_buffer_set_direction(buffer,direction);
		if(!cap.language.isEmpty())hb_buffer_set_language(buffer,hb_language_from_string(cap.language.toUtf8().constData(),-1));
		hb_buffer_guess_segment_properties(buffer);hb_shape(font,buffer,nullptr,0);
		unsigned count=0;const auto* positions=hb_buffer_get_glyph_positions(buffer,&count);double advance=0;
		for(unsigned n=0;n<count;++n)advance+=std::abs(double(positions[n].x_advance))/1000000.0;
		QTextBoundaryFinder spacing(QTextBoundaryFinder::Grapheme,opening.left(end));int clusters=0;
		while(spacing.toNextBoundary()>0)++clusters;
		advance+=cap.appearance.tracking*clusters;
		hb_buffer_destroy(buffer);hb_font_destroy(font);
		cap.hangLimit=style.leftMargin();cap.hangAdvance=advance;
		if(!EpubExport::validDropCap(cap)){problem=QStringLiteral("Drop-cap hanging margin or declared-face advance is outside the bounded EPUB range. Correct the paragraph margin/font or disable Preserve supported text appearance.");return false;}
	}
	return true;
}

bool extractListMarkerStyle(const ScribusDoc& document, const ParagraphStyle& style, const CharStyle& leading,
	bool preserveAppearance, EpubExport::ListMarkerStyle& marker, QString& problem)
{
	marker={};
	if(!style.hasBullet()&&!style.hasNum())return true;
	marker.exactLabel=style.hasNum()&&(!style.numPrefix().isEmpty()||style.numSuffix()!=QLatin1String("."));
	if(style.peCharStyleName().isEmpty()&&style.parEffectOffset()==0&&!style.parEffectIndent()&&!marker.exactLabel)return true;
	if(!style.peCharStyleName().isEmpty()){
		QSet<QString> visited;QString name=style.peCharStyleName();
		while(!name.isEmpty()){
			if(visited.contains(name)||visited.size()>=64||!document.charStyles().contains(name)){problem=QStringLiteral("List markers refer to a missing,cyclic or excessive character-style chain. Restore the effect style or clear its override.");return false;}
			visited.insert(name);const auto& parent=document.charStyle(name);name=parent.hasParent()?parent.parent():QString();
		}
	}
	CharStyle resolved(leading);
	if(!style.peCharStyleName().isEmpty()){
		resolved.setContext(&document.charStyles());
		if(resolved.name()!=style.peCharStyleName())resolved.setParent(style.peCharStyleName());
	}
	const auto language=extractTextLanguage(resolved);
	if(!language){problem=QStringLiteral("The list marker has an invalid authored language tag.");return false;}
	marker.language=*language;
	if(!preserveAppearance)return EpubExport::validListMarkerStyle(marker);
	marker.gap=style.parEffectOffset();marker.hanging=style.parEffectIndent();
	const int unsupported=ScStyle_Outline|ScStyle_Shadowed|ScStyle_UnderlineWords;
	if(resolved.font().isNone()||(resolved.effects()&unsupported)||resolved.baselineOffset()!=0||resolved.scaleH()!=1000||resolved.scaleV()!=1000||
		resolved.wordTracking()!=1||resolved.backColor()!=CommonStrings::None||!resolved.fontFeatures().isEmpty()||
		(resolved.effects()&ScStyle_Underline&&(resolved.underlineOffset()!=-1||resolved.underlineWidth()!=-1))||
		(resolved.effects()&ScStyle_Strikethrough&&(resolved.strikethruOffset()!=-1||resolved.strikethruWidth()!=-1))||
		!extractTextAppearance(document,resolved,marker.appearance)||marker.appearance.size<=0||!extractTextPosition(resolved,marker.position)||!EpubExport::validListMarkerStyle(marker)){
		problem=QStringLiteral("List marker typography needs a valid font/size/fill/tracking,default decorations,optional superscript/subscript,and a finite gap within1000pt. Custom scaling,baseline shifts,backgrounds,outline/shadow and font features need separate mapping;body text is never flattened. Correct the effect style or use reader-default appearance.");return false;
	}
	return true;
}

bool extractParagraphFontBase(const ParagraphStyle& style, bool preserveAppearance, double& points, QString& problem)
{
	points=preserveAppearance ? style.charStyle().fontSize()/10.0 : 0;
	if (!EpubExport::validBaseFontSize(points) || (preserveAppearance && points==0)) {
		problem=QStringLiteral("The authored paragraph font-size base must be a finite 0.1–1000 point value. Correct its paragraph style or disable Preserve supported text appearance.");
		return false;
	}
	return true;
}

bool extractRelativeLeading(const ScribusDoc& doc, const ParagraphStyle& style, bool preserveAppearance,
	double& height, QString& problem)
{
	height = 0;
	if (style.lineSpacingMode() == ParagraphStyle::AutomaticLineSpacing) return true;
	const bool grid = style.lineSpacingMode() == ParagraphStyle::BaselineGridLineSpacing;
	if (grid && !preserveAppearance) {
		problem = QStringLiteral("Baseline-grid leading needs Preserve supported text appearance to convert to relative EPUB line height; page-grid alignment is not retained."); return false;
	}
	const double leading = grid ? doc.prefsData().guidesPrefs.valueBaselineGrid : style.lineSpacing();
	if ((!grid && style.lineSpacingMode() != ParagraphStyle::FixedLineSpacing) || !std::isfinite(leading) || leading <= 0) {
		problem = QStringLiteral("The paragraph has invalid grid/leading settings."); return false;
	}
	if (!preserveAppearance) return true;
	const double fontSize = style.charStyle().fontSize() / 10.0;
	if (!std::isfinite(fontSize) || fontSize <= 0 || fontSize > 1000 || !EpubExport::validLineHeight(leading / fontSize)) {
		problem = QStringLiteral("Relative EPUB leading requires a positive paragraph font size and a finite 0.1–100 line-height ratio. Correct the style or disable Preserve supported text appearance."); return false;
	}
	height = leading / fontSize;
	return true;
}

void reportDropCaps(QVector<PreflightIssue>* issues, const QString& context, int count, bool preserveAppearance,
	const PageItem* source, int position = -1)
{
	if (!issues || count == 0) return;
	QString detail = preserveAppearance
			? QStringLiteral("%1: %2 drop-cap paragraph(s) use a complete opening typographic-unit box, CSS initial-letter sizing and the authored gap, with a relative float fallback for older readers. Named effect styles request supported font face, RGB fill, tracking and decorations, not a fixed point size. Reader fonts, line height, punctuation/letter-unit selection and complex-script shaping can differ from print; initial glyph coverage, wrapping, contrast and pagination need reader review. Source Unicode is not changed or duplicated. Joining Arabic initials retain the complete opening word in one shaping box, rather than splitting a joined letter.").arg(context).arg(count)
			: QStringLiteral("%1: drop caps on %2 paragraph(s) are omitted while Preserve supported text appearance is off. Source styles are unchanged.").arg(context).arg(count);
	if (preserveAppearance && source && source->isTable())
		detail += QStringLiteral(" Tables containing initials use reading-area width and fixed column layout to prevent intrinsic-width clipping; native print widths are not reproduced.");
	if(preserveAppearance)detail+=QStringLiteral(" Hanging initials use the declared face's opening-grapheme advance, clamped to the authored leading margin. Reader font substitution, punctuation selection and complex-script shaping can change optical fit; the original text remains one selectable paragraph.");
	issues->append({PreflightSeverity::Warning, QStringLiteral("drop-cap"), detail, {source, position, 0, true}});
}

bool extractParagraphBackground(const ScribusDoc& document, const ParagraphStyle& style, bool preserveAppearance, QString& color)
{
	color.clear();
	if (!preserveAppearance) return true;
	// Share the bounded shade-to-RGB conversion with table fills. No source
	// colour/style mutation or inferred text-frame/container fill is involved.
	if (!extractTableColor(document, style.backgroundColor(), style.backgroundShade(), color)) return false;
	if (style.backgroundColor() == CommonStrings::None) color.clear();
	return EpubExport::validParagraphBackground(color);
}

bool extractTextContainer(const PageItem* item, const QString& key,
	std::optional<EpubExport::TextContainer>& output, QString& problem)
{
	output.reset();
	const bool paint = item->fillColor() != CommonStrings::None || (item->lineColor() != CommonStrings::None && item->lineWidth() > 0) ||
		item->gradientType() != 0 || item->maskType() != 0 || item->hasSoftShadow();
	if (!paint && item->textToFrameDistTop() == 0 && item->textToFrameDistRight() == 0 &&
		item->textToFrameDistBottom() == 0 && item->textToFrameDistLeft() == 0) return true;
	if (item->gradientType() != 0 || item->strokeGradientType() != 0 || item->maskType() != 0 ||
		item->fillBlendmode() != 0 || item->lineBlendmode() != 0 || item->hasSoftShadow() ||
		!item->pattern().isEmpty() || !item->strokePattern().isEmpty() || !item->customLineStyle().isEmpty() || !item->dashes().isEmpty()) {
		problem = QStringLiteral("Text-frame gradients, patterns, masks, blend modes, shadows and compound strokes require an explicit EPUB appearance mapping; text is not rasterized automatically."); return false;
	}
	if (paint) {
		if (item->PoLine.size() < 4 || item->PoLine.size() > 64 || item->PoLine.size() % 4 != 0) {
			problem = QStringLiteral("A painted text container requires a bounded rectangular frame path."); return false;
		}
		for (int point = 0; point < item->PoLine.size(); ++point)
			if (!std::isfinite(item->PoLine.point(point).x()) || !std::isfinite(item->PoLine.point(point).y())) {
				problem = QStringLiteral("The text-container frame path contains nonfinite coordinates."); return false;
			}
		QPainterPath rectangle;
		if (item->cornerRadius() == 0) rectangle.addRect(0, 0, item->width(), item->height());
		else rectangle.addRoundedRect(0, 0, item->width(), item->height(), item->cornerRadius(), item->cornerRadius());
		const auto path = item->PoLine.toQPainterPath(true);
		// SLA persists path coordinates with svgPath's bounded decimal precision.
		// Accept that exact native serialization too, not arbitrary near-shapes.
		FPointArray expected; expected.fromQPainterPath(rectangle);
		const bool nativeSerializedShape = item->PoLine.svgPath(true) == expected.svgPath(true);
		if (path.isEmpty() || (!nativeSerializedShape && (!path.subtracted(rectangle).isEmpty() || !rectangle.subtracted(path).isEmpty()))) {
			problem = QStringLiteral("A nonrectangular text-frame fill needs an explicit EPUB artwork mapping; text remains editable in the source."); return false;
		}
	}
	EpubExport::TextContainer box; box.key = key;
	box.fillOpacity = 1 - item->fillTransparency(); box.borderOpacity = 1 - item->lineTransparency(); box.cornerRadius = item->cornerRadius();
	auto& a = box.appearance;
	a.topPadding = item->textToFrameDistTop(); a.rightPadding = item->textToFrameDistRight();
	a.bottomPadding = item->textToFrameDistBottom(); a.leftPadding = item->textToFrameDistLeft();
	if (!extractTableColor(*item->doc(), item->fillColor(), item->fillShade(), a.backgroundColor)) {
		problem = QStringLiteral("The text-frame fill has an invalid colour or shade."); return false;
	}
	EpubExport::TableEdge edge;
	if (item->lineColor() != CommonStrings::None && item->lineWidth() > 0 && item->lineStyle() != Qt::NoPen) {
		if (item->lineStyle() != Qt::SolidLine && item->lineStyle() != Qt::DashLine && item->lineStyle() != Qt::DotLine) {
			problem = QStringLiteral("The text-container border needs a supported solid, dashed or dotted stroke."); return false;
		}
		edge.width = item->lineWidth();
		edge.style = item->lineStyle() == Qt::SolidLine ? EpubExport::TableEdgeStyle::Solid : item->lineStyle() == Qt::DashLine ? EpubExport::TableEdgeStyle::Dashed : EpubExport::TableEdgeStyle::Dotted;
		if (!extractTableColor(*item->doc(), item->lineColor(), item->lineShade(), edge.color)) {
			problem = QStringLiteral("The text-container stroke has an invalid colour or shade."); return false;
		}
	}
	a.borders = EpubExport::TableEdges{edge, edge, edge, edge};
	if (!EpubExport::validTextContainer(box) || !std::isfinite(item->lineWidth()) || item->lineWidth() < 0 ||
		!std::isfinite(item->rotation()) || !std::isfinite(item->width()) || !std::isfinite(item->height()) || item->width() <= 0 || item->height() <= 0) {
		problem = QStringLiteral("Text-container padding/radius must be finite 0–1000 pt, opacity 0–1, with valid frame dimensions and stroke."); return false;
	}
	output = box;
	return true;
}

bool extractGroupContainer(const PageItem* item, const QString& key,
	std::optional<EpubExport::TextContainer>& output, QString& problem)
{
	output.reset();
	if (!item || !item->isGroup()) return false;
	if (item->fillTransparency() == 0 && item->fillBlendmode() == 0 && item->maskType() == 0 && !item->hasSoftShadow()) return true;
	EpubExport::GroupPaint paint;
	paint.opacity = 1 - item->fillTransparency();
	paint.blendMode = item->fillBlendmode();
	if (item->hasSoftShadow())
	{
		// CSS filters composite a shadow with the same final object opacity.
		// Do not silently substitute that for an independent native shadow.
		if (!item->softShadowHasObjectTransparency() || item->softShadowBlendMode() != 0 || item->softShadowErasedByObject())
		{
			problem = QStringLiteral("Group shadows currently require normal blending, object transparency and no object-erasure. Independent-opacity/blended/erased shadows need a separate semantic mapping; text is never flattened.");
			return false;
		}
		paint.shadow = true;
		paint.shadowX = item->softShadowXOffset();
		paint.shadowY = item->softShadowYOffset();
		paint.shadowBlur = item->softShadowBlurRadius();
		if (!extractTableColor(*item->doc(), item->softShadowColor(), item->softShadowShade(), paint.shadowColor))
		{
			problem = QStringLiteral("The group shadow colour/shade is invalid.");
			return false;
		}
	}
	if (!EpubExport::validGroupPaint(paint))
	{
		problem = QStringLiteral("Group opacity/blend/shadow values are invalid or exceed the supported bounds.");
		return false;
	}
	if (item->maskType() != 0)
	{
		if ((item->maskType() != 1 && item->maskType() != 2 && item->maskType() != 4 && item->maskType() != 5) ||
			!std::isfinite(item->width()) || !std::isfinite(item->height()) || item->width() <= 0 || item->height() <= 0 ||
			item->width() > 100000 || item->height() > 100000)
		{
			problem = QStringLiteral("Group masks currently support bounded native linear/radial alpha/luminance gradients. Pattern/source-resolution mask mapping remains separate; no cached thumbnail is substituted.");
			return false;
		}
		const double scale = std::min({2.0, 2048.0 / item->width(), 2048.0 / item->height(),
			std::sqrt(1048576.0 / (item->width() * item->height()))});
		const QSize size(std::max(1, int(std::floor(item->width() * scale))), std::max(1, int(std::floor(item->height() * scale))));
		QImage pixels(size, QImage::Format_ARGB32_Premultiplied);
		if (pixels.isNull()) { problem = QStringLiteral("Could not allocate the bounded group alpha mask."); return false; }
		pixels.fill(Qt::transparent);
		ScPainter painter(&pixels, size.width(), size.height(), 1, 0);
		painter.scale(size.width() / item->width(), size.height() / item->height());
		if (!configureEpubImageMask(item, &painter, problem)) { painter.end(); return false; }
		painter.setFillMode(ScPainter::Solid);
		painter.setStrokeMode(0);
		painter.setBrush(Qt::white);
		painter.drawRect(0, 0, item->width(), item->height());
		painter.end();
		pixels = pixels.convertToFormat(QImage::Format_ARGB32);
		if (item->imageFlippedH() || item->imageFlippedV()) pixels = pixels.mirrored(item->imageFlippedH(), item->imageFlippedV());
		QBuffer encoded(&paint.maskPng);
		if (!encoded.open(QIODevice::WriteOnly) || !pixels.save(&encoded, "PNG") || !EpubExport::validGroupPaint(paint))
		{
			problem = QStringLiteral("Could not encode the group mask within its 4 MiB limit.");
			return false;
		}
	}
	EpubExport::TextContainer box;
	box.key = key;
	box.groupPaint = paint;
	if (!EpubExport::validTextContainer(box)) { problem = QStringLiteral("Invalid semantic group container."); return false; }
	output = box;
	return true;
}

void reportParagraphShading(QVector<PreflightIssue>* issues, const QString& context, int count, bool preserveAppearance,
	const PageItem* source, int position = -1, int paragraph = 0)
{
	if (!issues || count == 0) return;
	issues->append({PreflightSeverity::Warning, QStringLiteral("paragraph-shading"),
		preserveAppearance
			? QStringLiteral("%1: %2 shaded paragraph(s) use reader CSS backgrounds, not print column rectangles or merged shading areas. List shading covers this item's text, not nested items or outside markers; blank shaded paragraphs use a reader-relative minimum height. Reader themes may override colours; check contrast. No text-frame fill or padding is inferred.").arg(context).arg(count)
			: QStringLiteral("%1: shading on %2 paragraph(s) is omitted while Preserve supported text appearance is off. Source paragraph styles are unchanged.").arg(context).arg(count),
		{source, position, paragraph, count > 1}});
}

bool extractTableBorders(const PageItem_Table* table, EpubExport::TableData& output, QString& problem)
{
	using EpubExport::TableEdge;
	using EpubExport::TableEdgeStyle;
	const auto validCandidate = [&](const TableBorder& border) {
		if (border.borderLines().size() > 16) return false;
		for (const auto& line : border.borderLines())
		{
			if (!std::isfinite(line.width()) || line.width() < 0 || line.width() > 1000 ||
				!std::isfinite(line.shade()) || line.shade() < 0 || line.shade() > 100 ||
				line.style() < Qt::NoPen || int(line.style()) > 37) return false; // Native LineCombo/getDashArray presets, not only Qt's six enums.
			QString color;
			if (line.width() > 0 && line.style() != Qt::NoPen && line.color() != CommonStrings::None &&
				!extractTableColor(*table->doc(), line.color(), line.shade(), color)) return false;
		}
		return true;
	};
	for (const auto& border : {table->topBorder(), table->rightBorder(), table->bottomBorder(), table->leftBorder()})
		if (!validCandidate(border)) { problem = QStringLiteral("The table perimeter has invalid border width, colour, shade or style. Width must be finite, 0–1000 pt; shade 0–100; at most 16 stroke lines."); return false; }
	for (int index = 0; index < output.cells.size(); ++index)
	{
		if (output.cells[index].rowSpan == 0) continue;
		const auto cell = table->cellAt(index / output.columns, index % output.columns);
		for (const auto& border : {cell.topBorder(), cell.rightBorder(), cell.bottomBorder(), cell.leftBorder()})
			if (!validCandidate(border)) { problem = QStringLiteral("Table cell %1,%2 has invalid border width, colour, shade or style. Correct the border or disable Preserve supported text appearance.").arg(cell.row() + 1).arg(cell.column() + 1); return false; }
	}
	struct Unit { bool present {false}, css {true}; TableEdge legacy; QVector<EpubExport::TableBorderStroke> strokes; };
	const auto convert = [&](const TableBorder& border, Unit& edge) {
		edge.present = true;
		for (const auto& line : border.borderLines()) {
			if (line.width() == 0 || line.style() == Qt::NoPen || line.color() == CommonStrings::None) continue;
			EpubExport::TableBorderStroke stroke; stroke.width = line.width();
			if (!extractTableColor(*table->doc(), line.color(), line.shade(), stroke.color)) return false;
			getDashArray(line.style(), line.width(), stroke.dashes);
			edge.strokes.append(stroke);
			edge.css &= line.style() == Qt::SolidLine || line.style() == Qt::DashLine || line.style() == Qt::DotLine;
			edge.legacy = {line.width(), line.style() == Qt::SolidLine ? TableEdgeStyle::Solid : line.style() == Qt::DashLine ? TableEdgeStyle::Dashed : TableEdgeStyle::Dotted, stroke.color};
		}
		edge.css &= edge.strokes.size() <= 1;
		return true;
	};
	QVector<std::array<QVector<Unit>, 4>> sides(output.cells.size());
	for (int index = 0; index < output.cells.size(); ++index) {
		const auto& cell = output.cells[index]; if (cell.rowSpan == 0) continue;
		for (int side = 0; side < 4; ++side) sides[index][side].resize(side % 2 ? cell.rowSpan : cell.columnSpan);
	}
	const auto assign = [&](const TableCell& cell, int side, int offset, const Unit& edge) {
		if (cell.isValid()) sides[cell.row() * output.columns + cell.column()][side][offset] = edge;
	};
	QVector<QVector<Unit>> horizontal(table->rows()+1, QVector<Unit>(table->columns()));
	QVector<QVector<Unit>> vertical(table->columns()+1, QVector<Unit>(table->rows()));
	// TableUtils has a legacy non-const table parameter, but the resolver only
	// reads styles/area priority. Reuse native explicit-clear/inheritance rules;
	// never update native styles/layout to make a CSS snapshot.
	auto* context = const_cast<PageItem_Table*>(table);
	for (int row = 0; row <= table->rows(); ++row)
		for (int column = 0; column < table->columns(); ++column)
		{
			const auto above = table->cellAt(row - 1, column), below = table->cellAt(row, column);
			if (above == below) continue; // No seam inside a merged cell.
			TableBorder a, b, c, resolved, d, e, f;
			TableUtils::resolveBordersHorizontal({}, above, {}, {}, below, {}, &a, &b, &c, &resolved, &d, &e, &f, context);
			Unit edge;
			if (!convert(resolved, edge)) { problem = QStringLiteral("Horizontal table edge at row %1, column %2: %3").arg(row + 1).arg(column + 1).arg(problem); return false; }
			horizontal[row][column] = edge;
			assign(above, 2, above.isValid() ? column-above.column() : 0, edge);
			assign(below, 0, below.isValid() ? column-below.column() : 0, edge);
		}
	for (int row = 0; row < table->rows(); ++row)
		for (int column = 0; column <= table->columns(); ++column)
		{
			const auto before = table->cellAt(row, column - 1), after = table->cellAt(row, column);
			if (before == after) continue;
			TableBorder a, b, c, resolved, d, e, f;
			TableUtils::resolveBordersVertical({}, {}, before, after, {}, {}, &a, &b, &c, &resolved, &d, &e, &f, context);
			Unit edge;
			if (!convert(resolved, edge)) { problem = QStringLiteral("Vertical table edge at row %1, column %2: %3").arg(row + 1).arg(column + 1).arg(problem); return false; }
			// The EPUB RTL table reverses column progression, so mirror native
			// left/right edge ownership too; keep each shared seam on its neighbour.
			vertical[column][row] = edge;
			assign(before, output.rtl ? 3 : 1, before.isValid() ? row-before.row() : 0, edge);
			assign(after, output.rtl ? 1 : 3, after.isValid() ? row-after.row() : 0, edge);
		}
	bool advanced = false;
	for (int index = 0; index < output.cells.size(); ++index)
	{
		if (output.cells[index].rowSpan == 0) continue;
		for (const auto& side : sides[index]) for (const auto& unit : side) {
			if (!unit.present) { problem = QStringLiteral("The EPUB table has an unresolved border side."); return false; }
			advanced |= !unit.css || unit.strokes != side.first().strokes;
		}
	}
	if (!advanced) {
		for (int index = 0; index < output.cells.size(); ++index) if (output.cells[index].rowSpan) {
			const auto& s = sides[index];
			output.cells[index].appearance->borders = EpubExport::TableEdges{s[0].first().legacy,s[1].first().legacy,s[2].first().legacy,s[3].first().legacy};
		}
		return true; // Existing ordinary CSS output remains unchanged.
	}
	struct Candidate { EpubExport::TableBorderArtwork paint; int start, end; };
	QVector<QVector<Candidate>> horizontalPaint(table->rows()+1), verticalPaint(table->columns()+1);
	for (int index = 0; index < output.cells.size(); ++index) {
		const auto& cell = output.cells[index]; if (!cell.rowSpan) continue;
		std::array<TableEdge, 4> reservations;
		for (int side = 0; side < 4; ++side) {
			const auto& units = sides[index][side]; double width = 0; bool uniform = true;
			for (const auto& unit : units) {
				if (!unit.strokes.isEmpty()) width = std::max(width, unit.strokes.first().width);
				uniform &= unit.strokes == units.first().strokes;
			}
			if (width > 0) reservations[side] = {width,TableEdgeStyle::Solid,QStringLiteral("#000000")};
			if (!uniform || units.first().strokes.isEmpty()) continue;
			const int row = index / output.columns, column = index % output.columns;
			const bool left = side == (output.rtl ? 1 : 3);
			Candidate candidate {{index,side,units.first().strokes},side % 2 ? row : column,
				(side % 2 ? row+cell.rowSpan : column+cell.columnSpan)};
			if (side % 2) verticalPaint[column + (left ? 0 : cell.columnSpan)].append(candidate);
			else horizontalPaint[row + (side == 0 ? 0 : cell.rowSpan)].append(candidate);
		}
		output.cells[index].appearance->borders = EpubExport::TableEdges{reservations[0],reservations[1],reservations[2],reservations[3]};
	}
	const auto cover = [&](const QVector<Unit>& units, const QVector<Candidate>& candidates) {
		QVector<QVector<int>> starts(units.size());
		for (int i = 0; i < candidates.size(); ++i) starts[candidates[i].start].append(i);
		QVector<bool> reachable(units.size()+1,false); reachable.last() = true;
		QVector<int> choices(units.size(),-1);
		for (int at = units.size()-1; at >= 0; --at) {
			if (!units[at].present || units[at].strokes.isEmpty()) { reachable[at] = reachable[at+1]; continue; }
			for (int candidate : starts[at]) if (reachable[candidates[candidate].end] &&
				(choices[at] < 0 || candidates[candidate].end > candidates[choices[at]].end)) {
				choices[at] = candidate; reachable[at] = true;
			}
		}
		if (!reachable[0]) return false;
		for (int at = 0; at < units.size();) {
			if (choices[at] < 0) { ++at; continue; }
			const auto& candidate = candidates[choices[at]];
			output.borderArtwork.append(candidate.paint); at = candidate.end;
		}
		return true;
	};
	bool complete = true;
	for (int i = 0; i < horizontal.size(); ++i) complete &= cover(horizontal[i],horizontalPaint[i]);
	for (int i = 0; i < vertical.size(); ++i) complete &= cover(vertical[i],verticalPaint[i]);
	if (!complete) {
		// A shared CSS grid sizes logical tracks from semantic content. Segment
		// endpoints refer to those tracks, never native row heights or scripts.
		output.borderArtwork.clear(); output.gridBorders = true;
		QHash<int,int> last;
		const auto append = [&](const TableCell& cell,int side,int offset,const Unit& unit) {
			if (unit.strokes.isEmpty()) return;
			const int index = cell.row()*output.columns+cell.column(), key = index*4+side;
			const auto previous = last.constFind(key);
			if (previous != last.cend()) {
				auto& edge = output.borderArtwork[previous.value()];
				if (edge.offset+edge.span == offset && edge.strokes == unit.strokes) { ++edge.span; return; }
			}
			last.insert(key,output.borderArtwork.size());
			output.borderArtwork.append({index,side,unit.strokes,offset,1});
		};
		for (int row = 0; row < horizontal.size(); ++row) for (int column = 0; column < output.columns; ++column) {
			const auto& unit = horizontal[row][column]; if (!unit.present) continue;
			const auto below = table->cellAt(row,column), above = table->cellAt(row-1,column);
			const auto owner = below.isValid() ? below : above;
			append(owner,below.isValid()?0:2,column-owner.column(),unit);
		}
		for (int column = 0; column < vertical.size(); ++column) for (int row = 0; row < table->rows(); ++row) {
			const auto& unit = vertical[column][row]; if (!unit.present) continue;
			const auto after = table->cellAt(row,column), before = table->cellAt(row,column-1);
			const auto owner = after.isValid() ? after : before;
			append(owner,after.isValid() ? (output.rtl?1:3) : (output.rtl?3:1),row-owner.row(),unit);
		}
	}
	return true;
}

QString tableAppearanceLimitations(bool preserveAppearance)
{
	return preserveAppearance
		? QStringLiteral("Supported text appearance, solid table/cell fills, padding and vertical alignment use reader CSS. Native shared-edge precedence is resolved before CSS collapse. Complex borders, including compound/dash-dot and merged-side segments, use shared text-sized CSS Grid tracks and layered gradients, reserving half-width padding and retaining native dash lengths. Simple CSS borders may use reader dash spacing. Text and headers remain selectable; complex borders require CSS Grid/display: contents reader support with an explicit compatibility notice otherwise. Per-cell phase, corner joins, print widths/heights, effects and colour-proof output are not reproduced. Reader themes may override colours/spacing; review long-cell fragmentation and contrast.")
		: QStringLiteral("Table/cell fills, padding, vertical alignment, borders and text font/colour CSS are omitted while Preserve supported text appearance is off. Print dimensions and effects are not reproduced.");
}

EpubExport::TableData extractAnchoredTable(const PageItem* object, QString& problem,
	const EpubReadingOrder::ParagraphStyleMap& paragraphStyles,
	const EpubReadingOrder::CharacterStyleMap& characterStyles, bool preserveAppearance,
	VariableExpansion& expansion, QVector<PreflightIssue>* issues,
	const std::function<std::optional<EpubExport::Note>(const Mark*,QString&)>& resolveNote={})
{
	const int variablesBefore = expansion.count;
	EpubExport::TableData result;
	int shadedParagraphs = 0;
	int dropCapParagraphs = 0;
	const auto* table = object ? object->asTable() : nullptr;
	if (!table || table->isMasterItem() || !table->printEnabled() ||
		(table->anchorPosition().mode != AnchorPosition::Mode::Inline && table->anchorPosition().mode != AnchorPosition::Mode::AboveLine &&
		 table->anchorPosition().mode != AnchorPosition::Mode::Custom))
	{
		problem = QStringLiteral("Choose a printable anchored table with a valid inline, above-line or floating mode. EPUB places the table at its text anchor, not its print coordinates.");
		return {};
	}
	if (table->rows() < 1 || table->rows() > 1000 || table->columns() < 1 || table->columns() > 100 ||
		qint64(table->rows()) * table->columns() > 10000 || table->style().headerRows() < 0 || table->style().headerRows() > table->rows() ||
		table->style().totalRows() != 0)
	{
		problem = QStringLiteral("EPUB tables require a bounded rectangular grid with valid configured header rows and no total-row classification.");
		return {};
	}
	result.columns = table->columns();
	if (!table->style().paragraphStyleName().isEmpty())
	{
		problem = QStringLiteral("A named table paragraph style needs separate EPUB semantic/style mapping.");
		return {};
	}
	result.headerRows = table->style().headerRows();
	result.headerColumns = savedTableHeaderColumns(table);
	if (result.headerColumns < 0)
	{
		problem = QStringLiteral("The saved EPUB row-header columns are invalid. Choose 0–%1 leading logical columns in the table's EPUB attributes; merges must not cross the header/data boundary.").arg(table->columns());
		return {};
	}
	result.rtl = table->style().tableRTL();
	if (preserveAppearance && !extractTableColor(*table->doc(), table->fillColor(), table->fillShade(), result.backgroundColor))
	{
		problem = QStringLiteral("The EPUB table fill has a missing colour or invalid shade (expected 0–100). Correct it or disable Preserve supported text appearance.");
		return {};
	}
	const auto captions = table->getObjectAttributes(QStringLiteral("scribus:epub-table-caption"));
	if (!captions.isEmpty())
	{
		if (captions.size() != 1 || captions.first().type != QLatin1String("String") || !validAltText(captions.first().value))
		{
			problem = QStringLiteral("The explicit EPUB table caption is invalid.");
			return {};
		}
		result.caption = captions.first().value;
	}
	for (int row = 0; row < table->rows(); ++row)
		for (int column = 0; column < table->columns(); ++column)
		{
			const auto cell = table->cellAt(row, column);
			if (!cell.isValid() || !cell.textFrame() || cell.row() < 0 || cell.column() < 0 ||
				cell.row() > row || cell.column() > column || cell.rowSpan() < 1 || cell.columnSpan() < 1 ||
				cell.rowSpan() > table->rows() - cell.row() || cell.columnSpan() > table->columns() - cell.column() ||
				row - cell.row() >= cell.rowSpan() || column - cell.column() >= cell.columnSpan())
			{
				problem = QStringLiteral("The anchored table has an invalid cell span or origin.");
				return {};
			}
			if (cell.row() < result.headerRows && cell.rowSpan() > result.headerRows - cell.row())
			{
				problem = QStringLiteral("Merged header cells crossing into the table body are not supported in EPUB.");
				return {};
			}
			if (cell.column() < result.headerColumns && cell.columnSpan() > result.headerColumns - cell.column())
			{
				problem = QStringLiteral("Table cell %1,%2 merges across the EPUB row-header/data boundary. Adjust the authored header-column count or split that native cell; export never changes merges.").arg(row+1).arg(column+1);
				return {};
			}
			if (cell.row() != row || cell.column() != column)
			{
				result.cells.append({ {}, 0, 0 });
				continue;
			}
			EpubExport::TableCell converted;
			converted.rowSpan = cell.rowSpan();
			converted.columnSpan = cell.columnSpan();
			if (preserveAppearance)
			{
				EpubExport::TableCellAppearance appearance;
				appearance.topPadding = cell.topPadding();
				appearance.rightPadding = cell.rightPadding();
				appearance.bottomPadding = cell.bottomPadding();
				appearance.leftPadding = cell.leftPadding();
				appearance.verticalAlignment = cell.verticalAlignment();
				if (!extractTableColor(*table->doc(), cell.fillColor(), cell.fillShade(), appearance.backgroundColor) ||
					!EpubExport::validTableCellAppearance(appearance))
				{
					problem = QStringLiteral("Table cell %1,%2 has a missing fill colour, invalid shade (0–100), padding (0–1000 pt) or vertical alignment. Correct it or disable Preserve supported text appearance.")
						.arg(row + 1).arg(column + 1);
					return {};
				}
				converted.appearance = appearance;
			}
			if(cell.textFrame()->isInChain()){problem=QStringLiteral("A linked table-cell story currently requires fixed-layout EPUB with reviewed story order; reflowable export refuses duplicate whole-story cell content.");return {};}
			const auto& story = cell.textFrame()->itemText;
			int start = 0;
			QVector<EpubExport::TableRun> runs;
			QString paragraphText;
			bool hasSemantics = false;
			QString generatedListLabel;
			bool reportedList = false;
			for (int position = 0; position <= story.length(); ++position)
			{
				if (position < story.length() && story.text(position) != SpecialChars::PARSEP)
				{
					const QChar ch = story.text(position);
					if (story.hasMark(position, MARKBullNumType))
					{
						const auto& listStyle = story.paragraphStyle(start);
						const QString label = story.mark(position)->getString();
						if (position != start || !(supportedBullet(listStyle) || localOrderedNumber(listStyle)) ||
							!EpubExport::validListLabel(label) || label.trimmed().isEmpty() ||
							(localOrderedNumber(listStyle) && !currentNumberLabel(listStyle,label)) ||
							(supportedBullet(listStyle) && label != listStyle.bulletStr()))
						{
							problem = QStringLiteral("Table cell %1,%2 has a misplaced or invalid generated list marker. Update the native list before EPUB export.").arg(row+1).arg(column+1);
							return {};
						}
						generatedListLabel = label;
						continue; // Semantic marker, never literal control text.
					}
					QString text(ch);
					const bool noteCall=story.hasMark(position,MARKNoteMasterType);
					std::optional<EpubExport::Note> resolvedNote;
					if(noteCall){
						if(!resolveNote){problem=QStringLiteral("Table cell %1,%2 needs a publication note resolver.").arg(row+1).arg(column+1);return {};}
						resolvedNote=resolveNote(story.mark(position),problem);if(!resolvedNote)return {};
						text=resolvedNote->label;
					}
					const bool variable = story.hasMark(position, MARKVariableTextType);
					if (variable && !resolveVariableText(*table->doc(), story.mark(position), expansion, text, problem))
						return {};
					const auto& character = story.charStyle(position);
					const auto* parent = character.hasParent() ? character.parentStyle() : nullptr;
					if ((!noteCall&&story.hasObject(position)) || (story.hasMark(position) && !variable && !noteCall) || (!variable && !noteCall && ((ch.unicode() < 0x20 && ch != SpecialChars::TAB) ||
						ch == QChar::ParagraphSeparator || ch == QChar::ObjectReplacementCharacter)))
					{
						problem = QStringLiteral("Table cell %1,%2 has an object, mark or control character requiring separate EPUB mapping.").arg(row + 1).arg(column + 1);
						return {};
					}
					if(ch==SpecialChars::TAB&&paragraphText.indexOf(SpecialChars::TAB)<0&&issues)
						issues->append({PreflightSeverity::Warning,QStringLiteral("tab-spacing"),
							QStringLiteral("Table '%1', cell %2,%3, paragraph %4, character %5: tabs remain whitespace, not print tab stops/leaders/alignment. For aligned values, use separate native table cells and an authored header row/column; export never splits or rewrites your cell.").arg(table->itemName()).arg(row+1).arg(column+1).arg(converted.paragraphs.size()+1).arg(position+1),{object,-1,int(converted.paragraphs.size()+1),true}});
					const QString name = parent && !parent->isDefaultStyle() ? parent->name() : QString();
					if (!name.isEmpty() && !characterStyles.contains(name))
					{
						problem = QStringLiteral("Table cell %1,%2: character style '%3' needs an explicit EPUB semantic mapping.").arg(row + 1).arg(column + 1).arg(name);
						return {};
					}
					const auto kind = name.isEmpty() ? EpubExport::InlineKind::Plain : characterStyles.value(name);
					EpubExport::TextPosition textPosition;
					if (!extractTextPosition(character, textPosition))
					{
						problem = QStringLiteral("Table cell %1,%2 has conflicting superscript/subscript effects.").arg(row + 1).arg(column + 1);
						return {};
					}
					if(noteCall&&story.mark(position)->getNotePtr()->notesStyle()->isSuperscriptInMaster()){
						if(textPosition==EpubExport::TextPosition::Subscript){problem=QStringLiteral("Table cell %1,%2 note call has conflicting superscript/subscript formatting.").arg(row+1).arg(column+1);return {};}
						textPosition=EpubExport::TextPosition::Superscript;
					}
					EpubExport::TextAppearance appearance;
					if (preserveAppearance && !extractTextAppearance(*table->doc(), character, appearance))
					{
						problem = QStringLiteral("Table cell %1,%2 has invalid text appearance values.").arg(row + 1).arg(column + 1);
						return {};
					}
					if (kind != EpubExport::InlineKind::Plain && kind != EpubExport::InlineKind::Emphasis && kind != EpubExport::InlineKind::Strong)
					{
						problem = QStringLiteral("The EPUB table character style mapping is invalid.");
						return {};
					}
					const auto& languageParagraph=story.paragraphStyle(start);
					const auto language = extractTextLanguage(character,languageParagraph.hasDropCap()?&languageParagraph.charStyle():nullptr);
					if (!language) {
						problem = QStringLiteral("Table cell %1,%2 has an invalid text language. Set a language code such as te or ar in its character style, or clear the override.").arg(row+1).arg(column+1);
						return {};
					}
					if (!text.isEmpty() && (noteCall || runs.isEmpty() || !runs.last().noteTarget.isEmpty() || runs.last().kind != kind || runs.last().position != textPosition || !(runs.last().appearance == appearance) || runs.last().language != *language))
						runs.append({kind, {}, textPosition, appearance, *language, resolvedNote?resolvedNote->key:QString()});
					if (!text.isEmpty())
						runs.last().text.append(text);
					paragraphText.append(text);
					hasSemantics |= noteCall || kind != EpubExport::InlineKind::Plain || textPosition != EpubExport::TextPosition::Normal || !appearance.isEmpty() || !language->isEmpty();
					if(noteCall&&issues)issues->append({PreflightSeverity::Warning,QStringLiteral("table-note-reflow"),
						QStringLiteral("Table '%1', cell %2,%3: note '%4' keeps its live label, body and call/backlink. Footnotes move to chapter end; endnotes move to the notes section. Print placement and reader popups are not guaranteed.").arg(table->itemName()).arg(row+1).arg(column+1).arg(resolvedNote->key),{object}});
					continue;
				}
				const auto& paragraph = story.paragraphStyle(start);
				EpubExport::DropCap cap;
				dropCapParagraphs += paragraph.hasDropCap() ? 1 : 0;
				if (!extractDropCap(*table->doc(), paragraph, start < story.length() ? story.charStyle(start) : paragraph.charStyle(), preserveAppearance, cap, problem, story.text(start,std::min(512,story.length()-start))))
				{
					problem = QStringLiteral("Table cell %1,%2: %3").arg(row + 1).arg(column + 1).arg(problem);
					return {};
				}
				QString background;
				shadedParagraphs += paragraph.backgroundColor() != CommonStrings::None ? 1 : 0;
				if (!extractParagraphBackground(*table->doc(), paragraph, preserveAppearance, background))
				{
					problem = QStringLiteral("Table cell %1,%2 has an invalid paragraph background colour or shade (0–100). Correct the paragraph shading or disable Preserve supported text appearance.").arg(row + 1).arg(column + 1);
					return {};
				}
				const auto* parent = paragraph.hasParent() ? paragraph.parentStyle() : nullptr;
				const QString paragraphName = parent && !parent->isDefaultStyle() ? parent->name() : QString();
				if (!paragraphName.isEmpty() && !paragraphStyles.contains(paragraphName))
				{
					problem = QStringLiteral("Table cell %1,%2: paragraph style '%3' needs an explicit EPUB Body mapping.").arg(row + 1).arg(column + 1).arg(paragraphName);
					return {};
				}
				if (!paragraphName.isEmpty() && paragraphStyles.value(paragraphName) != 0)
				{
					problem = QStringLiteral("Table cell %1,%2: paragraph style '%3' must map to Body (0); table-cell headings need separate EPUB semantics.").arg(row + 1).arg(column + 1).arg(paragraphName);
					return {};
				}
				const EpubExport::ParagraphMetrics metrics { paragraph.leftMargin(), paragraph.rightMargin(),
					paragraph.firstIndent(), paragraph.gapBefore(), paragraph.gapAfter() };
				if (!EpubExport::validParagraphDistances(metrics))
				{
					problem = QStringLiteral("Table cell %1,%2 has invalid or out-of-range paragraph distances.").arg(row + 1).arg(column + 1);
					return {};
				}
				double lineHeight = 0;
				if (!extractRelativeLeading(*table->doc(), paragraph, preserveAppearance, lineHeight, problem)) return {};
				double baseFontSize=0;
				if (!extractParagraphFontBase(paragraph,preserveAppearance,baseFontSize,problem)) return {};
				const bool bullet = supportedBullet(paragraph), number = localOrderedNumber(paragraph);
				if ((paragraph.hasNum() && !number) || (paragraph.hasBullet() && !bullet) ||
					(paragraph.direction() != ParagraphStyle::LTR && paragraph.direction() != ParagraphStyle::RTL) ||
					paragraph.alignment() < ParagraphStyle::LeftAligned || paragraph.alignment() > ParagraphStyle::Justified)
				{
					problem = QStringLiteral("Table cell %1,%2 has an unsupported list format, direction or alignment. Use local decimal/Roman/A–Z numbering or one Unicode bullet, up to eight levels.").arg(row + 1).arg(column + 1);
					return {};
				}
				if ((bullet || number) && !preserveAppearance && !metrics.isDefault())
				{
					problem = QStringLiteral("Table cell %1,%2: authored list indents/spacing need Preserve supported text appearance.").arg(row+1).arg(column+1);
					return {};
				}
				EpubExport::ListMarkerStyle markerStyle;
				if(!extractListMarkerStyle(*table->doc(),paragraph,start<story.length()?story.charStyle(start):paragraph.charStyle(),preserveAppearance,markerStyle,problem))return {};
				if (number && generatedListLabel.isEmpty())
				{
					problem = QStringLiteral("Table cell %1,%2 needs a current native generated number label. Update the list before EPUB export; numbering is never guessed.").arg(row+1).arg(column+1);
					return {};
				}
				converted.paragraphs.append({ paragraphText,
					paragraph.direction() == ParagraphStyle::RTL ? EpubExport::TextDirection::Rtl : EpubExport::TextDirection::Ltr,
						static_cast<EpubExport::TextAlignment>(paragraph.alignment()), hasSemantics ? runs : QVector<EpubExport::TableRun>(), metrics, background, cap, lineHeight,
						bullet || number ? paragraph.numLevel() : -1, number, number ? generatedListLabel : bullet ? paragraph.bulletStr() : QString() });
				converted.paragraphs.last().baseFontSize=baseFontSize;
				converted.paragraphs.last().markerStyle=markerStyle;
				if ((bullet || number) && issues && !reportedList)
				{
					reportedList = true;
					issues->append({PreflightSeverity::Warning, QStringLiteral("table-list"),
						QStringLiteral("Table '%1', cell %2,%3: semantic lists retain text and native labels; reader fonts, marker spacing and hanging indents may differ from print. Review nested lists and narrow cells.").arg(table->itemName()).arg(row+1).arg(column+1), {table}});
				}
				runs.clear();
				generatedListLabel.clear();
				paragraphText.clear();
				hasSemantics = false;
				start = position + 1;
			}
			result.cells.append(converted);
		}
	if (!EpubExport::validTable(result))
	{
		problem = QStringLiteral("The EPUB table grid, cell text or merged-header labels are invalid.");
		return {};
	}
	if (preserveAppearance && (!extractTableBorders(table, result, problem) || !EpubExport::validTable(result)))
	{
		if (problem.isEmpty()) problem = QStringLiteral("The resolved EPUB table border grid is inconsistent.");
		return {};
	}
	if (!result.borderArtwork.isEmpty() && issues) issues->append({PreflightSeverity::Warning,
		result.gridBorders ? QStringLiteral("table-interleaved-border-grid") : QStringLiteral("table-border-grid"),
		QStringLiteral("Table '%1': complex borders follow shared text-sized CSS Grid tracks, including whole-side strokes across reader pages. Use a reader supporting CSS Grid and display: contents, and verify table navigation and pagination. Older readers show an explicit compatibility notice and retain semantic table text/headers without this border artwork; native print row proportions are not used.").arg(object->itemName()),{object}});
	reportVariableSnapshots(issues, QStringLiteral("Table '%1'").arg(object->itemName()), expansion.count - variablesBefore);
	reportParagraphShading(issues, QStringLiteral("Table '%1'").arg(object->itemName()), shadedParagraphs, preserveAppearance, object);
	reportDropCaps(issues, QStringLiteral("Table '%1'").arg(object->itemName()), dropCapParagraphs, preserveAppearance, object);
	return result;
}

QVector<EpubExport::NoteParagraph> extractNoteParagraphs(const ScribusDoc& document,
	const StoryText& story, int first, int end, QString& problem,
	const EpubReadingOrder::ParagraphStyleMap& styles, const EpubReadingOrder::CharacterStyleMap& characterStyles,
	bool preserveAppearance, VariableExpansion& expansion, QVector<PreflightIssue>* issues, const PageItem* source, bool allowObjects=false)
{
	QVector<EpubExport::NoteParagraph> paragraphs;
	int shadedParagraphs = 0;
	int dropCapParagraphs = 0;
	QVector<EpubExport::TableRun> runs;
	QString paragraphText;
	int start = first;
	bool hasSemantics = false;
	for (int position = first; position <= end; ++position)
	{
		if (position < end && story.text(position) != SpecialChars::PARSEP)
		{
			const auto ch = story.text(position);
			if (position == start && story.hasMark(position, MARKBullNumType) &&
				(supportedBullet(story.paragraphStyle(start)) || localOrderedNumber(story.paragraphStyle(start))))
			{
				// Only one leading generated marker is replaced by ul/ol semantics.
				continue;
			}
			QString text(ch);
			const bool objectToken=allowObjects && story.hasObject(position) && !story.hasMark(position);
			if(objectToken)text=QString(QChar::ObjectReplacementCharacter);
			const bool variable = story.hasMark(position, MARKVariableTextType);
			if (variable && !resolveVariableText(document, story.mark(position), expansion, text, problem))
				return {};
			if ((story.hasMark(position) && !variable) || (story.hasObject(position) && !objectToken) || (!variable && !objectToken && ((ch.unicode() < 0x20 && ch != SpecialChars::TAB) ||
				ch == QChar::ParagraphSeparator || ch == QChar::ObjectReplacementCharacter)))
			{
				problem = QStringLiteral("Note bodies containing marks, nested notes, objects or control characters require separate EPUB semantics.");
				return {};
			}
			if(ch==SpecialChars::TAB&&paragraphText.indexOf(SpecialChars::TAB)<0&&issues)
				issues->append({PreflightSeverity::Warning,QStringLiteral("tab-spacing"),
					QStringLiteral("Note frame '%1', paragraph %2, character %3: tabs remain whitespace, not print tab stops/leaders/alignment. For aligned values, author a semantic native table; export never guesses columns.").arg(source->itemName()).arg(paragraphs.size()+1).arg(position+1),{source,position,int(paragraphs.size()+1),true}});
			const auto& character = story.charStyle(position);
			const auto* parent = character.hasParent() ? character.parentStyle() : nullptr;
			const QString name = parent && !parent->isDefaultStyle() ? parent->name() : QString();
			if (!name.isEmpty() && !characterStyles.contains(name))
			{
				problem = QStringLiteral("Note character style '%1' needs an explicit EPUB semantic mapping.").arg(name);
				return {};
			}
			const auto kind = name.isEmpty() ? EpubExport::InlineKind::Plain : characterStyles.value(name);
			EpubExport::TextPosition textPosition;
			EpubExport::TextAppearance appearance;
			if (!extractTextPosition(character, textPosition) ||
				(preserveAppearance && !extractTextAppearance(document, character, appearance)) ||
				(kind != EpubExport::InlineKind::Plain && kind != EpubExport::InlineKind::Emphasis && kind != EpubExport::InlineKind::Strong))
			{
				problem = QStringLiteral("A note character has invalid appearance, script position or semantic mapping.");
				return {};
			}
			const auto& languageParagraph=story.paragraphStyle(start);
			const auto language = extractTextLanguage(character,languageParagraph.hasDropCap()?&languageParagraph.charStyle():nullptr);
			if (!language) {
				problem = QStringLiteral("A note character has an invalid text language. Set a language code such as te or ar in its character style, or clear the override.");
				return {};
			}
			if (!text.isEmpty() && (runs.isEmpty() || runs.last().kind != kind || runs.last().position != textPosition || !(runs.last().appearance == appearance) || runs.last().language != *language))
				runs.append({kind, {}, textPosition, appearance, *language});
			if (!text.isEmpty())
				runs.last().text.append(text);
			paragraphText.append(text);
			hasSemantics |= kind != EpubExport::InlineKind::Plain || textPosition != EpubExport::TextPosition::Normal || !appearance.isEmpty() || !language->isEmpty();
			continue;
		}
		const auto& paragraph = story.paragraphStyle(start);
		EpubExport::DropCap cap;
		dropCapParagraphs += paragraph.hasDropCap() ? 1 : 0;
		if (!extractDropCap(document, paragraph, start < story.length() ? story.charStyle(start) : paragraph.charStyle(), preserveAppearance, cap, problem, story.text(start,std::min(512,story.length()-start)))) return {};
		QString background;
		shadedParagraphs += paragraph.backgroundColor() != CommonStrings::None ? 1 : 0;
		if (!extractParagraphBackground(document, paragraph, preserveAppearance, background))
		{
			problem = QStringLiteral("A note paragraph has an invalid background colour or shade (0–100). Correct the paragraph shading or disable Preserve supported text appearance.");
			return {};
		}
		const auto* parent = paragraph.hasParent() ? paragraph.parentStyle() : nullptr;
		const QString name = parent && !parent->isDefaultStyle() ? parent->name() : QString();
		if (!name.isEmpty() && (!styles.contains(name) || styles.value(name) != 0))
		{
			problem = QStringLiteral("Note paragraph style '%1' needs an explicit EPUB Body (0) mapping.").arg(name);
			return {};
		}
		const bool bullet = supportedBullet(paragraph);
		const bool number = localOrderedNumber(paragraph);
		double lineHeight = 0;
		if (!extractRelativeLeading(document, paragraph, preserveAppearance, lineHeight, problem)) return {};
		double baseFontSize=0;
		if (!extractParagraphFontBase(paragraph,preserveAppearance,baseFontSize,problem)) return {};
		if ((paragraph.hasNum() && !number) || (paragraph.hasBullet() && !bullet) ||
			(paragraph.direction() != ParagraphStyle::LTR && paragraph.direction() != ParagraphStyle::RTL) ||
			paragraph.alignment() < ParagraphStyle::LeftAligned || paragraph.alignment() > ParagraphStyle::Justified)
		{
			problem = QStringLiteral("Note bullets require one Unicode punctuation/symbol; multi-character/font-specific bullets, non-local numbering, headings, grids or unsupported leading/alignment need separate EPUB mapping.");
			return {};
		}
		const EpubExport::ParagraphMetrics metrics {paragraph.leftMargin(), paragraph.rightMargin(), paragraph.firstIndent(), paragraph.gapBefore(), paragraph.gapAfter()};
		if ((bullet || number) && !preserveAppearance && !metrics.isDefault())
		{
			problem = QStringLiteral("Note lists with custom indents or spacing require the EPUB appearance CSS option.");
			return {};
		}
		const auto* marker = number && start < end && story.hasMark(start, MARKBullNumType) ? story.mark(start) : nullptr;
		const QString bulletLabel = bullet && !standardBullet(paragraph) ? paragraph.bulletStr() : QString();
		if (!bulletLabel.isEmpty() && (start >= end || !story.hasMark(start, MARKBullNumType) || story.mark(start)->getString() != bulletLabel))
		{
			problem = QStringLiteral("A custom note bullet needs a current native generated marker matching its configured Unicode symbol before EPUB export.");
			return {};
		}
		if (number && (!marker || !currentNumberLabel(paragraph,marker->getString())))
		{
			problem = QStringLiteral("A numbered note paragraph needs a current, valid native generated number label before EPUB export.");
			return {};
		}
		paragraphs.append({paragraphText,
			paragraph.direction() == ParagraphStyle::RTL ? EpubExport::TextDirection::Rtl : EpubExport::TextDirection::Ltr,
			static_cast<EpubExport::TextAlignment>(paragraph.alignment()), hasSemantics ? runs : QVector<EpubExport::TableRun>(),
			metrics, bullet || number ? paragraph.numLevel() : -1, number, marker ? marker->getString() : QString(), {}, bulletLabel, background, cap, lineHeight});
		paragraphs.last().baseFontSize=baseFontSize;
		if(!extractListMarkerStyle(document,paragraph,start<story.length()?story.charStyle(start):paragraph.charStyle(),preserveAppearance,paragraphs.last().markerStyle,problem))return {};
		runs.clear();
		paragraphText.clear();
		hasSemantics = false;
		start = position + 1;
	}
	reportParagraphShading(issues, QStringLiteral("Note frame '%1'").arg(source->itemName()), shadedParagraphs, preserveAppearance, source, first, 1);
	reportDropCaps(issues, QStringLiteral("Note frame '%1'").arg(source->itemName()), dropCapParagraphs, preserveAppearance, source, first);
	return paragraphs;
}

std::optional<EpubReadingOrder::AnchoredGroup> extractNoteBodyContent(const ScribusDoc& document,
	const PageItem* source,int first,int end,QString& problem,
	const EpubReadingOrder::ParagraphStyleMap& styles,const EpubReadingOrder::CharacterStyleMap& characterStyles,
	bool preserveAppearance,VariableExpansion& expansion,QVector<PreflightIssue>* issues);

qint64 groupMaskBytes(const QVector<EpubExport::Block>& blocks)
{
	QSet<QString> seen;
	qint64 bytes = 0;
	for (const auto& block : blocks) for (const auto& box : block.containers)
		if (box.groupPaint && !seen.contains(box.key)) { seen.insert(box.key); bytes += box.groupPaint->maskPng.size(); }
	return bytes;
}

QHash<const TextNote*, EpubExport::Note> extractNativeNotes(const ScribusDoc& document,
	const QVector<PageItem*>& frames, QString& problem,
	const EpubReadingOrder::ParagraphStyleMap& styles, const EpubReadingOrder::CharacterStyleMap& characterStyles,
	bool preserveAppearance, VariableExpansion& expansion, QVector<PreflightIssue>* issues)
{
	QHash<const TextNote*, EpubExport::Note> result;
	const auto omittedNotes = excludedNativeNotes(document);
	QSet<const TextNote*> seenNotes;
	qsizetype totalUnits = 0;
	qsizetype expandedUnits=0,bodyBlocks=0; qint64 imageBytes=0;
	for (auto* item : frames)
	{
		auto* frame = item->asNoteFrame();
		const auto& story = frame->itemText;
		if (story.length() == 0 && frame->notesList().isEmpty())
		{
			if (frame->isAnnotation())
			{
				problem = QStringLiteral("An annotated empty note frame cannot be converted to an EPUB text link.");
				return {};
			}
			continue;
		}
		QString externalLink;
		if (frame->isAnnotation())
		{
			const auto& annotation = frame->annotation();
			bool extraAction = false;
			for (const auto& action : {annotation.Action(), annotation.E_act(), annotation.X_act(), annotation.D_act(),
				annotation.Fo_act(), annotation.Bl_act(), annotation.K_act(), annotation.F_act(), annotation.V_act(), annotation.C_act()})
				extraAction |= !action.isEmpty();
			if (annotation.Type() != Annotation::Link || annotation.ActionType() != Annotation::Action_URI ||
				!EpubExport::validExternalLink(annotation.Extern()) || extraAction)
			{
				problem = QStringLiteral("Note-frame annotations require an explicit HTTP(S) or simple mailto URI link without extra actions; scripts, forms, files and mail headers are not exported.");
				return {};
			}
			externalLink = annotation.Extern();
		}
		if (frame->prevInChain() || frame->nextInChain() || savedOrder(frame) != -1 ||
			story.length() == 0 || !story.hasMark(0, MARKNoteFrameType))
		{
			problem = QStringLiteral("Note frame '%1' has a chain, rank, missing marker or unclassified text.").arg(item->itemName());
			return {};
		}
		QVector<int> markers;
		for (int position = 0; position < story.length(); ++position)
			if (story.hasMark(position, MARKNoteFrameType))
				markers.append(position);
		if (markers.size() != frame->notesList().size())
		{
			problem = QStringLiteral("Note frame '%1' has inconsistent native note membership.").arg(item->itemName());
			return {};
		}
		for (int index = 0; index < markers.size(); ++index)
		{
			const auto* marker = story.mark(markers.at(index));
			const auto* native = marker->getNotePtr();
			if (!native || !native->notesStyle() || !native->masterMark() || native->noteMark() != marker ||
				!native->masterMark()->isType(MARKNoteMasterType) || native->masterMark()->getNotePtr() != native ||
				std::find(frame->notesList().cbegin(), frame->notesList().cend(), native) == frame->notesList().cend() || native->notesStyle() != frame->notesStyle() ||
				seenNotes.contains(native) || native->num() < 1 || native->num() > 1000000)
			{
				problem = QStringLiteral("Note frame '%1' contains a detached, duplicate or inconsistent native note.").arg(item->itemName());
				return {};
			}
			seenNotes.insert(native);
			if (omittedNotes.contains(native))
				continue; // The verified call belongs to an explicitly omitted whole story.
			int end = index + 1 < markers.size() ? markers.at(index + 1) : story.length();
			if (index + 1 < markers.size() && end > markers.at(index) + 1 && story.text(end - 1) == SpecialChars::PARSEP)
				--end; // Separator between native notes is not part of either note body.
			const int start = markers.at(index) + 1;
			totalUnits += end - start;
			if (end - start > 100000 || totalUnits > 1000000 || result.size() >= 1000)
			{
				problem = QStringLiteral("Native notes exceed the supported EPUB body/count bounds.");
				return {};
			}
			EpubExport::Note note;
			const int variablesBefore = expansion.count;
			note.key = native->masterMark()->label;
			note.label = native->notesStyle()->prefix() + native->numString() + native->notesStyle()->suffix();
			note.endnote = native->isEndNote();
			bool hasObjects=false;
			for(int position=start;position<end;++position)hasObjects|=story.hasObject(position)&&!story.hasMark(position);
			if(hasObjects)
			{
				const auto content=extractNoteBodyContent(document,frame,start,end,problem,styles,characterStyles,preserveAppearance,expansion,issues);
				if(content){note.blocks=content->blocks;note.images=content->images;}
				if(!externalLink.isEmpty()&&problem.isEmpty())problem=QStringLiteral("A note frame combining an external URI annotation and anchored objects needs explicit link targets on its individual semantic members.");
			}
			else note.paragraphs = extractNoteParagraphs(document, story, start, end, problem, styles, characterStyles, preserveAppearance, expansion, issues, frame);
			if (!problem.isEmpty())
			{
				problem = QStringLiteral("Note '%1': %2").arg(note.key, problem);
				if(issues)issues->append({PreflightSeverity::Error,QStringLiteral("note-body-unsupported"),problem,{frame,start}});
				return {};
			}
			if (!externalLink.isEmpty())
				for (auto& paragraph : note.paragraphs)
					if (!paragraph.text.trimmed().isEmpty())
						paragraph.externalLink = externalLink;
			if (!EpubExport::validNote(note))
			{
				problem = QStringLiteral("Note '%1' has empty, invalid or out-of-range text, label or paragraph data.").arg(note.key);
				return {};
			}
			for(const auto& paragraph:note.paragraphs)expandedUnits+=paragraph.text.size();
			bodyBlocks+=note.blocks.size();
			for(const auto& block:note.blocks){expandedUnits+=block.text.size();for(const auto& cell:block.table.cells)for(const auto& paragraph:cell.paragraphs)expandedUnits+=paragraph.text.size();}
			for(const auto& image:note.images)imageBytes+=image.data.size();
			imageBytes += groupMaskBytes(note.blocks);
			if(expandedUnits>1000000||bodyBlocks>10000||imageBytes>128*1024*1024){problem=QStringLiteral("Expanded native notes exceed one million text units,10000blocks or128MiBof image resources.");return {};}
			result.insert(native, note);
			reportVariableSnapshots(issues, QStringLiteral("Note '%1'").arg(note.key), expansion.count - variablesBefore);
		}
	}
	return result;
}

struct GroupExtractionContext
{
	QHash<const TextNote*, EpubExport::Note> notes;
	QSet<const TextNote*> usedNotes;
	bool noteInventoryBuilt {false};
	qsizetype noteUnits {0}, noteBlocks {0}; qint64 noteBytes {0};
	QSet<const PageItem*> active;
	int depth {0}, occurrences {0}, members {0};
	qsizetype blocks {0}, units {0}, bytes {0};
	qint64 maskBytes {0};
	int contexts {0};
	bool referenceItemsBuilt {false};
	QSet<const PageItem*> referenceItems;
	QHash<const Mark*, const PageItem*> referenceFrames;
	qsizetype referenceScanUnits {0};
};

// Marks can point across fragment/group boundaries. Never trust a cached
// item pointer until it belongs to this document's bounded item inventory.
// Included/resolved target uniqueness is still proved on the assembled book.
const PageItem* crossScopeReferenceFrame(const ScribusDoc& doc, const Mark* target,
	GroupExtractionContext& context, QString& problem)
{
	if (!target) return nullptr;
	if (context.referenceFrames.contains(target)) return context.referenceFrames.value(target);
	if (!context.referenceItemsBuilt) {
		context.referenceItemsBuilt = true;
		if (doc.DocItems.size() + doc.FrameItems.size() > 200000) {
			problem = QStringLiteral("Reference lookup exceeds 200000 document objects."); return nullptr;
		}
		QVector<QPair<const PageItem*, int>> pending;
		for (const auto* item : doc.DocItems) pending.append({item, 0});
		for (const auto* item : doc.FrameItems) pending.append({item, 0});
		while (!pending.isEmpty()) {
			const auto current = pending.takeLast(); const auto* item = current.first;
			if (!item || context.referenceItems.contains(item)) continue;
			if (current.second > 64 || context.referenceItems.size() + pending.size() >= 200000) {
				problem = QStringLiteral("Reference lookup exceeds 64 group levels or 200000 document objects."); return nullptr;
			}
			context.referenceItems.insert(item);
			if (item->isGroup()) for (const auto* child : item->getChildren()) {
				if (context.referenceItems.size() + pending.size() >= 200000) {
					problem = QStringLiteral("Reference lookup exceeds 200000 document objects."); return nullptr;
				}
				pending.append({child, current.second + 1});
			}
		}
	}
	const auto eligible = [&](const PageItem* item) {
		return item && context.referenceItems.contains(item) && item->isTextFrame() && !item->isNoteFrame() &&
			item->doc() == &doc && hasRankableAncestors(item) && !excludedFromPublication(item);
	};
	const auto* cached = target->getItemPtr();
	if (eligible(cached) && cached->itemText.findMark(target) >= 0) {
		context.referenceFrames.insert(target, cached); return cached;
	}
	for (const auto* candidate : std::as_const(context.referenceItems)) {
		if (!eligible(candidate) || candidate->prevInChain()) continue;
		context.referenceScanUnits += candidate->itemText.length();
		if (context.referenceScanUnits > 2000000) {
			problem = QStringLiteral("Reference fallback lookup exceeds two million text units. Repair the target's native location or split the publication."); return nullptr;
		}
		if (candidate->itemText.findMark(target) >= 0) {
			context.referenceFrames.insert(target, candidate); return candidate;
		}
	}
	return nullptr;
}

Result extractDocument(const ScribusDoc& document, EpubExport::Book metadata,
	const QVector<const PageItem*>& orderedStoryRoots, bool useSavedOrder, bool includeImages,
	const EpubReadingOrder::ParagraphStyleMap& styleOverrides,
	const EpubReadingOrder::CharacterStyleMap& characterOverrides,
	QVector<PreflightIssue>* issues = nullptr, GroupExtractionContext* groupContext = nullptr,
	const QList<PageItem*>* groupMembers = nullptr)
{
	if (!EpubExport::validChapterSplitLevel(metadata.chapterSplitLevel))
		return {EpubReadingOrder::Status::UnsupportedContent, QStringLiteral("EPUB chapter split level must be 0 (single content file) or 1-6."), {}};
	if (metadata.cover)
	{
		const auto error = EpubExport::coverValidationError(*metadata.cover);
		if (!error.isEmpty())
			return {EpubReadingOrder::Status::UnsupportedContent, error, {}};
	}
	auto styles = savedParagraphStyleMappings(document);
	auto characterStyles = savedCharacterStyleMappings(document);
	for (auto it = styleOverrides.cbegin(); it != styleOverrides.cend(); ++it)
	{
		if (it.value() == -1)
			styles.remove(it.key()); // Explicit export-only Unmapped choice.
		else
			styles.insert(it.key(), it.value());
	}
	for (auto it = characterOverrides.cbegin(); it != characterOverrides.cend(); ++it)
	{
		if (static_cast<int>(it.value()) == -1)
			characterStyles.remove(it.key());
		else
			characterStyles.insert(it.key(), it.value());
	}
	if (!metadata.blocks.isEmpty() || !metadata.images.isEmpty() || !metadata.notes.isEmpty())
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("Document extraction requires an empty publication body."), {} };

	GroupExtractionContext localGroupContext;
	if (!groupContext) groupContext = &localGroupContext;
	const int contextId = ++groupContext->contexts;
	const DocumentContent content = collectContent(document, issues, true, groupMembers);
	const bool unsupportedObjects = content.scan.status == EpubReadingOrder::Status::UnsupportedContent;
	if (!content.scan.valid() && !(issues && unsupportedObjects))
		return { content.scan.status, content.scan.detail, {} };
	if (!includeImages && !content.imageFrames.isEmpty())
		return { EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("The text-only EPUB path cannot preserve image frames."), {} };
	const QVector<PageItem*>& textFrames = content.textFrames;
	VariableExpansion expansion;
	QString noteProblem;
	QVector<PageItem*> freshNoteFrames;
	if (!groupContext->noteInventoryBuilt) {
		// Discover reachable group bodies before resolving any call. A call may
		// precede the anchored group that contains its materialized note frame.
		groupContext->noteInventoryBuilt = true;
		QVector<QPair<PageItem*,int>> pending;
		if(document.DocItems.size()>200000)
			return {EpubReadingOrder::Status::UnsupportedContent,QStringLiteral("Note inventory exceeds 200000 publication objects."),{}};
		for(auto* item:document.DocItems) pending.append({item,0});
		QSet<PageItem*> seen;
		QHash<const PageItem*,bool> excluded;
		while(!pending.isEmpty()) {
			const auto entry=pending.takeLast(); auto* item=entry.first;
			if(!item || seen.contains(item) || !hasRankableAncestors(item)) continue;
			if(entry.second>64 || seen.size()+pending.size()>=200000)
				return {EpubReadingOrder::Status::UnsupportedContent,QStringLiteral("Note inventory exceeds 64 object levels or 200000 publication objects."),{}};
			seen.insert(item);
			if(!item->isGroup() && !item->isNoteFrame() && excludedFromPublication(item,&excluded)) continue;
			if(item->isNoteFrame()) {freshNoteFrames.append(item);continue;}
			if(item->isGroup()) {
				const auto children=item->getChildren();
				if(pending.size()+seen.size()+children.size()>200000)
					return {EpubReadingOrder::Status::UnsupportedContent,QStringLiteral("Note inventory exceeds 200000 publication objects."),{}};
				for(auto* child:children)pending.append({child,entry.second+1});
			}
			else if(item->isTextFrame())
				for(int pos=0;pos<item->itemText.length();++pos)
					if(item->itemText.hasObject(pos) && !item->itemText.hasMark(pos)) {
						if(pending.size()+seen.size()>=200000)
							return {EpubReadingOrder::Status::UnsupportedContent,QStringLiteral("Note inventory exceeds 200000 publication objects."),{}};
						pending.append({document.FrameItems.value(item->itemText.object(pos).getInlineCharID(),nullptr),entry.second+1});
					}
		}
	}
	const auto nativeNotes = extractNativeNotes(document, freshNoteFrames, noteProblem, styles, characterStyles, metadata.preserveTextAppearance, expansion, issues);
	if (!noteProblem.isEmpty())
	{
		if (issues)
			issues->append({PreflightSeverity::Error, QStringLiteral("notes-unsupported"), noteProblem});
		return {EpubReadingOrder::Status::UnsupportedContent, noteProblem, {}};
	}
	for (auto it=nativeNotes.cbegin(); it!=nativeNotes.cend(); ++it) {
		if (groupContext->notes.contains(it.key()))
			return {EpubReadingOrder::Status::UnsupportedContent,QStringLiteral("A native note has multiple included materialized bodies across publication scopes."),{}};
		for (const auto& p : it->paragraphs) groupContext->noteUnits += p.text.size();
		groupContext->noteBlocks+=it->blocks.size();for(const auto& block:it->blocks){groupContext->noteUnits+=block.text.size();for(const auto& cell:block.table.cells)for(const auto& p:cell.paragraphs)groupContext->noteUnits+=p.text.size();}
		for(const auto& image:it->images)groupContext->noteBytes+=image.data.size();
		groupContext->noteBytes += groupMaskBytes(it->blocks);
		if (groupContext->notes.size() >= 1000 || groupContext->noteUnits > 1000000 || groupContext->noteBlocks>10000 || groupContext->noteBytes>128*1024*1024)
			return {EpubReadingOrder::Status::UnsupportedContent,QStringLiteral("Publication notes exceed1000bodies,one million text units,10000blocks or128MiBof image resources across group scopes."),{}};
		groupContext->notes.insert(it.key(),it.value());
	}

	QHash<const PageItem*, int> ids;
	for (int i = 0; i < textFrames.size(); ++i)
		ids.insert(textFrames.at(i), i);
	QHash<QString, const Mark*> exportedTargets;
	QHash<const Mark*, const PageItem*> targetFrames;
	for (const auto* item : textFrames)
	{
		if (item->prevInChain())
			continue;
		for (int position = 0; position < item->itemText.length(); ++position)
			if (item->itemText.hasMark(position, MARKAnchorType))
			{
				const auto* mark = item->itemText.mark(position);
				exportedTargets.insert(mark->label, exportedTargets.contains(mark->label) ? nullptr : mark);
				targetFrames.insert(mark, item);
			}
	}

	QHash<const PageItem*, std::optional<EpubExport::TextContainer>> groupBoxes;
	const auto enclosingGroups = [&](const PageItem* item, QVector<EpubExport::TextContainer>& boxes, QString& problem) {
		if (!metadata.preserveTextAppearance || (groupMembers && groupMembers->contains(const_cast<PageItem*>(item)))) return true;
		QSet<const PageItem*> visited;
		for (const PageItem* parent = item->Parent; parent; parent = parent->Parent)
		{
			if (!parent->isGroup() || visited.contains(parent) || visited.size() >= 8)
			{ problem = QStringLiteral("Invalid or excessive group appearance hierarchy."); return false; }
			visited.insert(parent);
			if (!groupBoxes.contains(parent))
			{
				std::optional<EpubExport::TextContainer> box;
				if (!extractGroupContainer(parent, QStringLiteral("group:%1:%2").arg(contextId).arg(groupBoxes.size()), box, problem)) return false;
				if (box) groupContext->maskBytes += box->groupPaint->maskPng.size();
				if (groupContext->maskBytes > 16 * 1024 * 1024) { problem = QStringLiteral("Publication group masks exceed 16 MiB. Split the publication or simplify its masks."); return false; }
				groupBoxes.insert(parent, box);
				if (box && issues) issues->append({PreflightSeverity::Warning, QStringLiteral("group-appearance-reflow"),
					QStringLiteral("Group '%1': opacity, supported blend/shadow and gradient mask apply once to the complete semantic group. Text/tables remain selectable. Print overlap, clipping and page geometry are not reproduced; mask coordinates stretch to the reflowed group, and CSS shadow blur/readers may differ. Review contrast and reading order.").arg(parent->itemName()), {parent}});
			}
			if (groupBoxes.value(parent)) boxes.prepend(*groupBoxes.value(parent));
			if (groupMembers && groupMembers->contains(const_cast<PageItem*>(parent))) break;
		}
		return true;
	};
	QVector<EpubReadingOrder::Frame> frames;
	for (int i = 0; i < textFrames.size(); ++i)
	{
		const PageItem* item = textFrames.at(i);
		EpubReadingOrder::Frame frame;
		frame.scopeKey = QStringLiteral("native:%1:%2").arg(contextId).arg(i);
		frame.allowListMetrics = metadata.preserveTextAppearance;
		frame.id = i;
		frame.previousId = item->prevInChain() ? ids.value(item->prevInChain(), -2) : -1;
		frame.nextId = item->nextInChain() ? ids.value(item->nextInChain(), -2) : -1;
		frame.savedOrder = savedOrder(item);
		if (!item->prevInChain())
		{
			QString problem;
			if (!enclosingGroups(item, frame.enclosingGroups, problem))
			{
				if (issues) issues->append({PreflightSeverity::Error, QStringLiteral("group-appearance"), problem, {item}});
				return {EpubReadingOrder::Status::UnsupportedContent, problem, {}};
			}
		}
		const qsizetype issuesBefore = issues ? issues->size() : 0;
		const auto resolveTableNote=[&](const Mark* marker,QString& problem)->std::optional<EpubExport::Note>{
			const auto* native=marker?marker->getNotePtr():nullptr;const auto found=groupContext->notes.constFind(native);
			if(!native||found==groupContext->notes.cend()||native->masterMark()!=marker||groupContext->usedNotes.contains(native)){
				problem=QStringLiteral("A table note call needs exactly one included, materialized live body and matching native master mark.");return std::nullopt;
			}
			groupContext->usedNotes.insert(native);frame.tableNotes.append(found.value());return found.value();
		};
		if (item->isTable())
		{
			QString problem;
			const auto table = extractAnchoredTable(item, problem, styles, characterStyles, metadata.preserveTextAppearance, expansion, issues,resolveTableNote);
			if (!problem.isEmpty())
				return {EpubReadingOrder::Status::UnsupportedContent, QStringLiteral("Group table '%1': %2").arg(item->itemName(), problem), {}};
			frame.rootText = QString(QChar::ObjectReplacementCharacter);
			frame.anchoredTables.insert(0, table);
			frames.append(frame);
			if (issues) issues->append({PreflightSeverity::Warning, QStringLiteral("group-table-fidelity"),
				QStringLiteral("Group table '%1' retains semantic cells and headers. %2").arg(item->itemName(), tableAppearanceLimitations(metadata.preserveTextAppearance)), {item}});
			continue;
		}
		if (item->isAnnotation())
		{
			const Annotation& annotation = item->annotation();
			frame.externalLink = annotation.Extern();
			bool extraAction = false;
			for (const auto& action : {annotation.Action(), annotation.E_act(), annotation.X_act(), annotation.D_act(),
				annotation.Fo_act(), annotation.Bl_act(), annotation.K_act(), annotation.F_act(), annotation.V_act(), annotation.C_act()})
				extraAction |= !action.isEmpty();
			if (!EpubExport::validExternalLink(frame.externalLink) || item->prevInChain() || item->nextInChain() ||
				item->itemText.plainText().trimmed().isEmpty() || extraAction)
			{
				frame.unsupportedContent = true;
				frame.unsupportedDetail = QStringLiteral("URI annotations require HTTP(S) or a simple mailto address, no extra action, and a standalone non-empty text frame; scripts, files and mail headers are not exported.");
			}
			else if (issues)
				issues->append({PreflightSeverity::Warning, QStringLiteral("external-link"),
					QStringLiteral("Text frame '%1': its URI annotation becomes a link on each non-empty paragraph. Reader/network/mail-client support determines activation; no target was contacted or checked.").arg(item->itemName())});
		}
		if (!item->prevInChain())
		{
			QVector<EpubReadingOrder::FramePaintRange> sourcePaintRanges;
			if (metadata.preserveTextAppearance) {
				QString problem;
				const auto key = QStringLiteral("frame:%1:%2").arg(contextId).arg(i);
				if (!extractTextContainer(item, key, frame.container, problem)) {
					const auto detail = QStringLiteral("Text frame '%1': %2").arg(item->itemName(), problem);
					if (issues) issues->append({PreflightSeverity::Error, QStringLiteral("text-container"), detail, {item}});
					return {EpubReadingOrder::Status::UnsupportedContent, detail, {}};
				}
				QVector<const PageItem*> linked {item};
				QVector<std::optional<EpubExport::TextContainer>> paints {frame.container};
				QSet<const PageItem*> visited {item};
				bool different = false;
				for (auto* next = item->nextInChain(); next; next = next->nextInChain()) {
					if (visited.contains(next) || linked.size() >= 10000)
						return {EpubReadingOrder::Status::InvalidChain, QStringLiteral("A linked appearance chain is cyclic or exceeds 10000 frames."), {}};
					visited.insert(next); std::optional<EpubExport::TextContainer> continuation;
					if (!extractTextContainer(next, key, continuation, problem)) {
						const auto detail = QStringLiteral("Text frame '%1': %2").arg(next->itemName(), problem);
						if (issues) issues->append({PreflightSeverity::Error, QStringLiteral("text-container"), detail, {next}});
						return {EpubReadingOrder::Status::UnsupportedContent, detail, {}};
					}
					different |= bool(frame.container) != bool(continuation) || (frame.container && continuation && !(*frame.container == *continuation));
					linked.append(next); paints.append(continuation);
				}
				if (different) {
					int previousEnd = 0;
					for (int index = 0; index < linked.size(); ++index) {
						const auto* current = linked[index];
						const int first = current->firstInFrame(), end = current->lastInFrame() + 1;
						if (current->invalid || first != previousEnd || end < first || end > item->itemText.length()) {
							const auto detail = QStringLiteral("Linked text frame '%1' needs current layout before its differing appearance can follow the correct text. Recompose the story, then retry; or disable Preserve supported text appearance. Export does not modify source layout.").arg(current->itemName());
							if (issues) issues->append({PreflightSeverity::Error, QStringLiteral("linked-frame-layout"), detail, {current}});
							return {EpubReadingOrder::Status::UnsupportedContent, detail, {}};
						}
						QSharedPointer<const EpubExport::TextContainer> paint;
						if (paints[index]) { auto box = *paints[index]; box.key += QStringLiteral(":range:%1").arg(index); paint.reset(new EpubExport::TextContainer(box)); }
						if (end > first) sourcePaintRanges.append({first,end,paint});
						previousEnd = end;
					}
					frame.container.reset();
					if (issues) issues->append({PreflightSeverity::Warning, QStringLiteral("linked-frame-reflow"),
						QStringLiteral("Text story '%1': differing frame fills, borders, padding and opacity follow the current laid-out text ranges as reader-width fragments inside the original paragraph/heading/list semantics. Print frame outlines and page geometry are not retained; each semantic fragment repeats its box padding/border. Empty print frames have no text fragment; overset text retains reader-default paint. Review narrow views and contrast.").arg(item->itemName()), {item}});
				}
				if (frame.container && issues) issues->append({PreflightSeverity::Warning, QStringLiteral("text-container-reflow"),
					QStringLiteral("Text story '%1': a semantic reader-width container preserves text, solid fill/shade/opacity, padding and supported borders/radius. Linked frames share one container; print dimensions, rotation, columns, wrapping and page geometry are not reproduced. Reader themes may override colours; review contrast.").arg(item->itemName()), {item}});
			}
			int paragraphNumber = 1;
			int storyVariables = 0;
			int storyTabs = 0;
			int firstTabPosition = -1, firstTabParagraph = 0;
			int shadedParagraphs = 0, firstShadingPosition = -1, firstShadingParagraph = 0;
			int dropCapParagraphs = 0;
			int relativeLeadingParagraphs = 0, gridLeadingParagraphs = 0;
			int reportPosition = 0;
			qsizetype expandedReferenceUnits = 0;
			auto reportUnsupported = [&](const QString& detail, bool updateExtractionDetail = true) {
				frame.unsupportedContent = true;
				if (updateExtractionDetail)
					frame.unsupportedDetail = detail;
				if (issues)
					issues->append({ PreflightSeverity::Error, QStringLiteral("story-unsupported"),
						QStringLiteral("Text story '%1', paragraph %2: %3")
							.arg(item->itemName()).arg(paragraphNumber).arg(detail),
						{item, reportPosition, paragraphNumber, false} });
			};
			auto appendCharacterMetadata = [&](int position, int count, const QString& target = QString()) {
				const bool recordTargets = !target.isEmpty() || !frame.characterTargets.isEmpty();
				if (!target.isEmpty() && frame.characterTargets.isEmpty())
					frame.characterTargets.resize(frame.rootText.size()); // Allocate only for stories with references.
				const CharStyle& character = item->itemText.charStyle(position);
				const BaseStyle* parent = character.hasParent() ? character.parentStyle() : nullptr;
				const QString styleName = parent && !parent->isDefaultStyle() ? parent->name() : QString();
				EpubExport::TextPosition textPosition = EpubExport::TextPosition::Normal;
				if (!extractTextPosition(character, textPosition))
					reportUnsupported(QStringLiteral("A character has conflicting superscript/subscript effects."));
				EpubExport::TextAppearance appearance;
				if (metadata.preserveTextAppearance && !extractTextAppearance(document, character, appearance))
					reportUnsupported(QStringLiteral("A character has invalid text appearance values."));
				const auto& languageParagraph=item->itemText.paragraphStyle(position);
				const auto language = item->itemText.hasObject(position) ? std::optional<QString>(QString()) : extractTextLanguage(character,languageParagraph.hasDropCap()?&languageParagraph.charStyle():nullptr);
				if (!language)
					reportUnsupported(QStringLiteral("A character has an invalid text language. Set a language code such as te or ar in its character style, or clear the override."));
				for (int unit = 0; unit < count; ++unit)
				{
					frame.characterStyleNames.append(styleName);
					frame.characterPositions.append(textPosition);
					frame.characterLanguages.append(language.value_or(QString()));
					if (recordTargets)
						frame.characterTargets.append(target);
					if (metadata.preserveTextAppearance)
						frame.characterAppearances.append(appearance);
				}
			};
			auto appendParagraph = [&](int start)
			{
				const int previousPosition = reportPosition;
				reportPosition = start;
				const auto restorePosition = qScopeGuard([&]() { reportPosition = previousPosition; });
				const ParagraphStyle& paragraph = item->itemText.paragraphStyle(start);
				EpubExport::DropCap cap;
				QString capProblem;
				dropCapParagraphs += paragraph.hasDropCap() ? 1 : 0;
				if (!extractDropCap(document, paragraph, start < item->itemText.length() ? item->itemText.charStyle(start) : paragraph.charStyle(), metadata.preserveTextAppearance, cap, capProblem, item->itemText.text(start,std::min(512,item->itemText.length()-start)))) reportUnsupported(capProblem);
				if (metadata.preserveTextAppearance) frame.paragraphDropCaps.append(cap);
				if (paragraph.backgroundColor() != CommonStrings::None)
				{
					if (shadedParagraphs++ == 0) { firstShadingPosition = start; firstShadingParagraph = paragraphNumber; }
				}
				QString background;
				if (!extractParagraphBackground(document, paragraph, metadata.preserveTextAppearance, background))
					reportUnsupported(QStringLiteral("The paragraph has an invalid background colour or shade (0–100). Correct the paragraph shading or disable Preserve supported text appearance."));
				if (metadata.preserveTextAppearance) frame.paragraphBackgrounds.append(background);
				double lineHeight = 0; QString leadingProblem;
				if (!extractRelativeLeading(document, paragraph, metadata.preserveTextAppearance, lineHeight, leadingProblem)) reportUnsupported(leadingProblem);
				frame.paragraphLineHeights.append(lineHeight);
				double baseFontSize=0;QString fontBaseProblem;
				if (!extractParagraphFontBase(paragraph,metadata.preserveTextAppearance,baseFontSize,fontBaseProblem)) reportUnsupported(fontBaseProblem);
				frame.paragraphBaseFontSizes.append(baseFontSize);
				relativeLeadingParagraphs += lineHeight > 0 ? 1 : 0;
				gridLeadingParagraphs += lineHeight > 0 && paragraph.lineSpacingMode() == ParagraphStyle::BaselineGridLineSpacing ? 1 : 0;
				const bool bullet = supportedBullet(paragraph);
				const bool number = localOrderedNumber(paragraph);
				if ((paragraph.hasNum() && !number) || (paragraph.hasBullet() && !bullet))
					reportUnsupported(QStringLiteral("Bullets require a single Unicode punctuation/symbol; only local decimal/Roman/A–Z numbering up to eight levels is supported. Multi-character/font-specific bullets and restarted counters need separate EPUB semantics."));
				frame.bulletParagraphs.append(bullet);
				frame.bulletParagraphLevels.append(bullet || number ? paragraph.numLevel() : 0);
				const EpubExport::ParagraphMetrics metrics { paragraph.leftMargin(), paragraph.rightMargin(),
					paragraph.firstIndent(), paragraph.gapBefore(), paragraph.gapAfter() };
				if ((bullet || number) && !metadata.preserveTextAppearance && !metrics.isDefault())
					reportUnsupported(QStringLiteral("EPUB list items with custom paragraph indents or spacing need separate list CSS mapping."));
				frame.paragraphMetrics.append(metrics);
				frame.orderedParagraphStarts.append(number ? paragraph.numStart() : 0);
				frame.orderedParagraphStyles.append(number ? orderedStyle(paragraph) : EpubExport::OrderedStyle::Decimal);
				int markerPosition = start;
				while (markerPosition < item->itemText.length() && item->itemText.hasMark(markerPosition, MARKAnchorType))
					++markerPosition;
				const auto* marker = number && markerPosition < item->itemText.length() && item->itemText.hasMark(markerPosition, MARKBullNumType) ? item->itemText.mark(markerPosition) : nullptr;
				frame.nativeListLabels.append(marker ? marker->getString() : QString());
				EpubExport::ListMarkerStyle markerStyle;QString markerProblem;
				if(!extractListMarkerStyle(document,paragraph,markerPosition<item->itemText.length()?item->itemText.charStyle(markerPosition):paragraph.charStyle(),metadata.preserveTextAppearance,markerStyle,markerProblem))reportUnsupported(markerProblem);
				if(number&&((marker&&!currentNumberLabel(paragraph,marker->getString()))||(!marker&&!markerStyle.isEmpty())))reportUnsupported(QStringLiteral("An authored list marker needs its current native generated label matching its prefix, suffix and format. Update the list before EPUB export; labels are not guessed."));
				frame.paragraphMarkerStyles.append(markerStyle);
				if(issues&&!markerStyle.isEmpty())issues->append({PreflightSeverity::Warning,QStringLiteral("list-marker-reflow"),
					QStringLiteral("Text story '%1', paragraph %2: authored list labels and supported marker typography remain separate from body text. Hanging labels use a bounded reflow column; exact print marker positions and font substitution cannot be guaranteed. Reader-default appearance omits marker sizing/colour/gap, not authored labels or language.").arg(item->itemName()).arg(paragraphNumber),{item,start,paragraphNumber}});
				const QString symbol = bullet && !standardBullet(paragraph) ? paragraph.bulletStr() : QString();
				frame.bulletSymbols.append(symbol);
				if (!symbol.isEmpty())
				{
					if (markerPosition >= item->itemText.length() || !item->itemText.hasMark(markerPosition, MARKBullNumType) ||
						item->itemText.mark(markerPosition)->getString() != symbol)
						reportUnsupported(QStringLiteral("A custom bullet needs a current native generated marker matching its configured Unicode symbol before EPUB export."));
					else if (issues)
						issues->append({PreflightSeverity::Warning, QStringLiteral("bullet-symbol"),
							QStringLiteral("Text story '%1', paragraph %2: the custom Unicode bullet exports as text in a semantic list, outside body links; reader fonts may substitute its appearance and print marker positioning is not reproduced.").arg(item->itemName()).arg(paragraphNumber), {item, start, paragraphNumber}});
				}
				if (paragraph.direction() != ParagraphStyle::LTR && paragraph.direction() != ParagraphStyle::RTL)
					reportUnsupported(QStringLiteral("The paragraph has an unsupported base direction."));
				frame.paragraphDirections.append(paragraph.direction() == ParagraphStyle::RTL
					? EpubExport::TextDirection::Rtl : EpubExport::TextDirection::Ltr);
				switch (paragraph.alignment())
				{
					case ParagraphStyle::LeftAligned:
						frame.paragraphAlignments.append(EpubExport::TextAlignment::Left);
						break;
					case ParagraphStyle::Centered:
						frame.paragraphAlignments.append(EpubExport::TextAlignment::Center);
						break;
					case ParagraphStyle::RightAligned:
						frame.paragraphAlignments.append(EpubExport::TextAlignment::Right);
						break;
					case ParagraphStyle::Justified:
						frame.paragraphAlignments.append(EpubExport::TextAlignment::Justify);
						break;
					default:
						reportUnsupported(QStringLiteral("Extended or unknown paragraph alignment needs separate EPUB styling."));
						frame.paragraphAlignments.append(EpubExport::TextAlignment::Left);
						break;
				}
				const BaseStyle* parent = paragraph.hasParent() ? paragraph.parentStyle() : nullptr;
				frame.paragraphStyleNames.append(parent && !parent->isDefaultStyle() ? parent->name() : QString());
			};
			QVector<int> sourceOffsets;
			if (!sourcePaintRanges.isEmpty()) sourceOffsets.resize(item->itemText.length() + 1);
			int paragraphStart = 0;
			for (int position = 0; position < item->itemText.length(); ++position)
			{
				if (!sourceOffsets.isEmpty()) sourceOffsets[position] = frame.rootText.size();
				reportPosition = position;
				if (item->itemText.hasMark(position, MARKBullNumType))
				{
					const ParagraphStyle& paragraph = item->itemText.paragraphStyle(position);
					bool leading = true;
					for (int unit = paragraphStart; unit < position; ++unit)
						leading &= item->itemText.hasMark(unit, MARKAnchorType);
					if (leading && (supportedBullet(paragraph) || localOrderedNumber(paragraph)))
						continue; // Generated visual marker; the semantic list writer supplies it in EPUB.
					reportUnsupported(QStringLiteral("A bullet/number mark is not a supported list marker."));
					if (!issues)
						break;
					if (item->itemText.text(position) == SpecialChars::PARSEP)
					{
						appendParagraph(paragraphStart);
						paragraphStart = position + 1;
						++paragraphNumber;
					}
					continue;
				}
				if (item->itemText.hasMark(position, MARKVariableTextType))
				{
					QString text, problem;
					if (item->itemText.hasObject(position) || !resolveVariableText(document, item->itemText.mark(position), expansion, text, problem))
						reportUnsupported(problem.isEmpty() ? QStringLiteral("A variable-text mark also contains an inline object; this ambiguous token cannot be exported.") : problem);
					else
					{
						appendCharacterMetadata(position, text.size());
						frame.rootText.append(text);
						++storyVariables;
					}
					continue;
				}
				if (item->itemText.hasMark(position, MARKAnchorType))
				{
					const auto* mark = item->itemText.mark(position);
					if (!EpubExport::validInternalName(mark->label))
						reportUnsupported(QStringLiteral("A named anchor has an invalid or overlong label."));
					else
						frame.anchors[frame.rootText.size()].append(mark->label);
					continue; // A target has no visible text and consumes no EPUB UTF-16 unit.
				}
				if (item->itemText.hasMark(position, MARKNoteMasterType))
				{
					const auto* marker = item->itemText.mark(position);
					const auto* native = marker->getNotePtr();
					const auto found = groupContext->notes.constFind(native);
					if (found == groupContext->notes.cend() || native->masterMark() != marker || groupContext->usedNotes.contains(native))
						reportUnsupported(QStringLiteral("A note call requires exactly one included, materialized live note body and native master mark."));
					else
					{
						groupContext->usedNotes.insert(native);
						const int offset = frame.rootText.size();
						frame.noteCalls.insert(offset, found.value());
						appendCharacterMetadata(position, found->label.size());
						if (native->notesStyle()->isSuperscriptInMaster())
							for (int unit = frame.characterPositions.size() - found->label.size(); unit < frame.characterPositions.size(); ++unit)
							{
								if (frame.characterPositions.at(unit) == EpubExport::TextPosition::Subscript)
									reportUnsupported(QStringLiteral("A note call has conflicting native superscript and subscript formatting."));
								frame.characterPositions[unit] = EpubExport::TextPosition::Superscript;
							}
						frame.rootText.append(found->label);
						if (issues)
						{
							issues->append({PreflightSeverity::Warning, QStringLiteral("note-placement"),
								QStringLiteral("Note '%1': current text and label exported with a call/backlink; footnotes move to chapter end and endnotes to the final notes section. Print placement, note-frame geometry and popup behavior are not guaranteed.").arg(found->key)});
							if (std::any_of(found->paragraphs.cbegin(), found->paragraphs.cend(), [](const EpubExport::NoteParagraph& paragraph) { return paragraph.ordered; }))
								issues->append({PreflightSeverity::Warning, QStringLiteral("note-numbering"),
									QStringLiteral("Note '%1': native number labels are preserved as text inside ordered lists, not recomputed by the reader. Refresh native numbering before export; marker appearance and print geometry are not reproduced.").arg(found->key)});
							if (std::any_of(found->paragraphs.cbegin(), found->paragraphs.cend(), [](const EpubExport::NoteParagraph& paragraph) { return !paragraph.externalLink.isEmpty(); }))
								issues->append({PreflightSeverity::Warning, QStringLiteral("note-external-link"),
									QStringLiteral("Note '%1': its frame-wide URI annotation links every non-empty body paragraph, not selected text ranges. List labels and return links stay outside the external link. No target was contacted or checked; reader/network/mail-client support determines activation.").arg(found->key)});
							if (std::any_of(found->paragraphs.cbegin(), found->paragraphs.cend(), [](const EpubExport::NoteParagraph& paragraph) { return !paragraph.bulletLabel.isEmpty(); }))
								issues->append({PreflightSeverity::Warning, QStringLiteral("note-bullet-symbol"),
									QStringLiteral("Note '%1': custom Unicode bullet symbols are preserved as text in semantic lists, outside body links. Reader fonts may substitute their appearance; font-specific glyphs, multi-character markers and print marker positioning are not reproduced.").arg(found->key)});
						}
					}
					continue;
				}
				if (item->itemText.hasMark(position, MARK2MarkType))
				{
					const auto* reference = item->itemText.mark(position);
					QString problem, text;
					const auto* target = exportedTargets.contains(reference->getDestMarkName())
						? exportedTargets.value(reference->getDestMarkName()) : document.crossReferenceDestination(reference);
					const auto* targetFrame = targetFrames.contains(target) ? targetFrames.value(target) :
						crossScopeReferenceFrame(document, target, *groupContext, problem);
					if (reference->getCrossReferenceFormat() != CrossReferenceParagraphText)
						problem = QStringLiteral("Print-page-number references cannot be mapped to reflowable EPUB pages; use a paragraph-text reference.");
					else if (problem.isEmpty() && (reference->getDestMarkType() != MARKAnchorType || !target || !targetFrame ||
						document.crossReferenceDestination(reference) != target))
						problem = QStringLiteral("A paragraph reference needs exactly one named anchor in included EPUB text content.");
					else if (problem.isEmpty())
					{
						const auto& story = targetFrame->itemText;
						const int targetPosition = story.findMark(target);
						int start = targetPosition, end = targetPosition;
						while (start > 0 && story.text(start - 1) != SpecialChars::PARSEP)
							--start;
						while (end >= 0 && end < story.length() && story.text(end) != SpecialChars::PARSEP)
							++end;
						if (targetPosition < 0 || end - start > 4096)
							problem = QStringLiteral("A reference target paragraph is missing or exceeds the supported 4096-unit bound.");
						for (int unit = start; problem.isEmpty() && unit < end; ++unit)
						{
							if (story.hasMark(unit))
							{
								if (!story.hasMark(unit, MARKAnchorType) && !story.hasMark(unit, MARKBullNumType))
									problem = QStringLiteral("Reference target paragraphs containing dynamic marks, notes or other references require separate EPUB semantics.");
							}
							else if (story.hasObject(unit) || story.text(unit).unicode() < 0x20)
								problem = QStringLiteral("Reference target paragraphs containing objects or control characters are unsupported.");
						}
						if (problem.isEmpty())
						{
							QString paragraphText;
							for (int unit = start; unit < end; ++unit) {
								if (story.hasMark(unit)) {
									if (story.hasMark(unit, MARKBullNumType)) paragraphText += story.mark(unit)->getString();
								} else paragraphText += story.text(unit) == SpecialChars::LINEBREAK ? QLatin1Char(' ') : story.text(unit);
							}
							paragraphText = paragraphText.simplified();
							text = reference->getCrossReferencePrefix() + paragraphText + reference->getCrossReferenceSuffix();
							if (paragraphText.isEmpty() || text.size() > 4096 ||
								!EpubExport::validListLabel(text) || text.trimmed().isEmpty() || expandedReferenceUnits + text.size() > 1000000)
								problem = QStringLiteral("A paragraph reference has empty, invalid or overlong resolved text, or exceeds the per-story expansion bound.");
						}
					}
					if (!problem.isEmpty())
						reportUnsupported(problem);
					else
					{
						appendCharacterMetadata(position, text.size(), target->label);
						frame.rootText.append(text);
						expandedReferenceUnits += text.size();
						if (issues)
							issues->append({PreflightSeverity::Warning, QStringLiteral("internal-reference"),
								QStringLiteral("Text story '%1', paragraph %2: reference '%3' exports current target paragraph text as a link; print pagination and target typography are not copied.").arg(item->itemName()).arg(paragraphNumber).arg(reference->label)});
					}
					continue;
				}
				const QChar ch = item->itemText.text(position);
				if (ch == SpecialChars::PARSEP)
				{
					frame.characterStyleNames.append(QString());
					frame.characterPositions.append(EpubExport::TextPosition::Normal);
					frame.characterLanguages.append(QString());
					if (!frame.characterTargets.isEmpty())
						frame.characterTargets.append(QString());
					if (metadata.preserveTextAppearance)
						frame.characterAppearances.append(EpubExport::TextAppearance());
					appendParagraph(paragraphStart);
					paragraphStart = position + 1;
				}
				else
					appendCharacterMetadata(position, 1);
				if (includeImages && item->itemText.hasObject(position) && !item->itemText.hasMark(position))
				{
					const PageItem* embedded = document.FrameItems.value(item->itemText.object(position).getInlineCharID(), nullptr);
					const auto& hostParagraph=item->itemText.paragraphStyle(position);
					const auto* hostStyle = hostParagraph.hasParent() ? hostParagraph.parentStyle() : nullptr;
					const bool headingImage = embedded && !embedded->isGroup() && !embedded->isTable() &&
						embedded->anchorPosition().mode == AnchorPosition::Mode::AboveLine && hostStyle &&
						!hostStyle->isDefaultStyle() && styles.value(hostStyle->name(), 0) > 0;
					const bool headingBlock=embedded&&(embedded->isGroup()||embedded->isTable())&&hostStyle&&!hostStyle->isDefaultStyle()&&styles.value(hostStyle->name(),0)>0;
					if(issues&&headingBlock)issues->append({PreflightSeverity::Warning,QStringLiteral("heading-block-reflow"),
						QStringLiteral("Text story '%1', paragraph %2: table/group '%3' stays in source order inside a labelled heading section. One host heading and TOC/chapter identity describe all title fragments; continuation title text remains selectable prose and tables retain their own semantics. Print wrapping/coordinates are not retained.").arg(item->itemName()).arg(paragraphNumber).arg(embedded->itemName()),{item,position,paragraphNumber}});
					if (issues && headingImage)
						issues->append({PreflightSeverity::Warning, QStringLiteral("heading-anchor-reflow"),
							QStringLiteral("Text story '%1', paragraph %2: above-line image/artwork '%3' stays on its own line at the text anchor inside one complete semantic heading. Navigation uses heading text (image description only for image-only headings); descriptions and captions stay with images. Print wrapping and page placement are not retained.").arg(item->itemName()).arg(paragraphNumber).arg(embedded->itemName()), {item, position, paragraphNumber}});
					if (issues && embedded && (hostParagraph.hasBullet() || hostParagraph.hasNum()) &&
						(embedded->isGroup() || embedded->isTable() || embedded->anchorPosition().mode==AnchorPosition::Mode::AboveLine))
						issues->append({PreflightSeverity::Warning,QStringLiteral("list-anchor-reflow"),
							QStringLiteral("Text story '%1', paragraph %2: block object '%3' stays inside its semantic list item at the text anchor. Prose, member lists and tables remain text/structure. Marker fonts, hanging indents, print wrap and page positions may differ; member headings do not split an owning list item into chapters.").arg(item->itemName()).arg(paragraphNumber).arg(embedded->itemName()),{item,position,paragraphNumber}});
					if (issues && !headingImage && embedded && (embedded->isGroup() || embedded->isTable() ||
						embedded->anchorPosition().mode == AnchorPosition::Mode::AboveLine) &&
						(position != paragraphStart || (position + 1 < item->itemText.length() && item->itemText.text(position + 1) != SpecialChars::PARSEP)))
						issues->append({PreflightSeverity::Warning, QStringLiteral("anchored-block-reflow"),
							QStringLiteral("Text story '%1', paragraph %2: block object '%3' splits the exported paragraph at its anchor. Prose before and after remains selectable and in source order. The source paragraph is unchanged; print line continuity and wrapping are not retained.").arg(item->itemName()).arg(paragraphNumber).arg(embedded->itemName()), {item, position, paragraphNumber}});
					if (issues && !headingImage && metadata.preserveTextAppearance && item->itemText.paragraphStyle(position).hasDropCap() &&
						embedded && (embedded->isGroup() || embedded->isTable() || embedded->anchorPosition().mode == AnchorPosition::Mode::AboveLine))
						issues->append({PreflightSeverity::Warning, QStringLiteral("drop-cap-block-reflow"),
							QStringLiteral("Text story '%1', paragraph %2: the drop cap stays on the opening text only. Block object '%3' follows that text in source order; the initial clears before it and is not repeated on the continuation. Print wrapping across the object is not retained.").arg(item->itemName()).arg(paragraphNumber).arg(embedded->itemName()), {item, position, paragraphNumber}});
					if (embedded && !embedded->getObjectAttributes(exclusionAttributeName()).isEmpty())
					{
						reportUnsupported(QStringLiteral("An anchored object has independent EPUB inclusion metadata. Include or exclude its whole text story instead."));
						continue;
					}
					if (embedded && embedded->isGroup())
					{
						QString problem;
						const auto mode = embedded->anchorPosition().mode;
						if (!hasRankableAncestors(embedded) || groupContext->active.contains(embedded) ||
							groupContext->depth >= 8 || ++groupContext->occurrences > 256 ||
							(mode != AnchorPosition::Mode::Inline && mode != AnchorPosition::Mode::AboveLine && mode != AnchorPosition::Mode::Custom))
							problem = QStringLiteral("The anchored group has a cycle, invalid placement/hierarchy, or exceeds 8 anchor levels / 256 occurrences.");
						QSet<const PageItem*> seen;
						std::function<void(const PageItem*, const PageItem*, int)> validateGroup = [&](const PageItem* member, const PageItem* parent, int depth) {
							if (!problem.isEmpty()) return;
							if (!member || seen.contains(member) || (parent && member->Parent != parent) ||
								depth > 8 || ++groupContext->members > 4096)
							{ problem = QStringLiteral("The anchored group has a shared/cyclic member, invalid parent, or exceeds 8 group levels / 4096 members."); return; }
							seen.insert(member);
							if (!std::isfinite(member->xPos()) || !std::isfinite(member->yPos()))
							{ problem = QStringLiteral("A group member has invalid coordinates for natural reading order."); return; }
							if (member->isGroup())
							{
								if (hasRankableAncestors(member) && !member->getObjectAttributes(orderAttributeName()).isEmpty())
								{ problem = QStringLiteral("Group-level ranks are ambiguous. Use Group Order for member ranks."); return; }
								if (hasRankableAncestors(member) && member->getChildren().isEmpty())
								{ problem = QStringLiteral("An anchored group contains an empty subgroup."); return; }
								for (auto* child : member->getChildren()) validateGroup(child, member, depth + 1);
							}
							if (issues && !member->printEnabled())
								issues->append({PreflightSeverity::Warning, QStringLiteral("group-nonprinting-member"),
									QStringLiteral("Anchored group '%1': member '%2' is nonprinting and excluded from EPUB.").arg(embedded->itemName(), member->itemName()), {item, position, paragraphNumber}});
						};
						if (problem.isEmpty()) validateGroup(embedded, nullptr, 0);
						if (!problem.isEmpty()) { reportUnsupported(problem); continue; }
						groupContext->active.insert(embedded);
						++groupContext->depth;
						const auto restoreGroup = qScopeGuard([&] { --groupContext->depth; groupContext->active.remove(embedded); });
						const auto members = embedded->getChildren();
						EpubExport::Book groupMetadata;
						groupMetadata.identifier = metadata.identifier;
						groupMetadata.title = metadata.title;
						groupMetadata.language = metadata.language;
						groupMetadata.preserveTextAppearance = metadata.preserveTextAppearance;
						QVector<PreflightIssue> memberIssues;
						auto extracted = extractDocument(document, groupMetadata, {}, true, true, styleOverrides, characterOverrides,
							issues ? &memberIssues : nullptr, groupContext, &members);
						if (issues)
							for (auto issue : memberIssues)
							{
								issue.detail = QStringLiteral("Anchored group '%1': %2").arg(embedded->itemName(), issue.detail);
								issue.location = {item, position, paragraphNumber};
								issues->append(issue);
							}
						if (!extracted.ready())
						{ reportUnsupported(QStringLiteral("Anchored group '%1': %2").arg(embedded->itemName(), extracted.detail)); continue; }
						if (metadata.preserveTextAppearance)
						{
							std::optional<EpubExport::TextContainer> box;
							if (!extractGroupContainer(embedded, frame.scopeKey + QStringLiteral(":group:%1").arg(position), box, problem))
							{ reportUnsupported(problem); continue; }
							if (box)
							{
								groupContext->maskBytes += box->groupPaint->maskPng.size();
								if (groupContext->maskBytes > 16 * 1024 * 1024) { reportUnsupported(QStringLiteral("Publication group masks exceed 16 MiB. Split the publication or simplify its masks.")); continue; }
								for (auto& block : extracted.book.blocks) block.containers.prepend(*box);
								if (issues) issues->append({PreflightSeverity::Warning, QStringLiteral("group-appearance-reflow"),
									QStringLiteral("Group '%1': effects apply once to its semantic subtree. Mask coordinates stretch to the reflowed group and CSS shadow blur/readers may differ; print overlap and clipping are not retained. Review contrast, especially with masks or low opacity. Text and tables are not rasterized.").arg(embedded->itemName()), {item, position, paragraphNumber}});
							}
						}
						groupContext->blocks += extracted.book.blocks.size();
						for (const auto& block : extracted.book.blocks)
						{
							groupContext->units += block.text.size();
							for (const auto& cell : block.table.cells)
								for (const auto& paragraph : cell.paragraphs) groupContext->units += paragraph.text.size();
						}
						for (const auto& image : extracted.book.images) groupContext->bytes += image.data.size();
						if (groupContext->blocks > 10000 || groupContext->units > 1000000 || groupContext->bytes > 128 * 1024 * 1024)
						{ reportUnsupported(QStringLiteral("Anchored groups exceed 10000 blocks, one million text units or 128 MiB image data. Split the content into smaller publications.")); continue; }
						frame.anchoredGroups.insert(frame.rootText.size(), {extracted.book.blocks, extracted.book.images, extracted.book.notes});
						frame.rootText.append(QChar::ObjectReplacementCharacter);
						if (issues)
						{
							auto order = naturalReadingOrder(rankableItemsFromContent(collectContent(document, nullptr, true, &members)), true);
							const bool ranked = !order.isEmpty() && std::all_of(order.cbegin(), order.cend(), [](const PageItem* child) { return savedOrder(child) > 0; });
							if (ranked) std::sort(order.begin(), order.end(), [](const PageItem* a, const PageItem* b) { return savedOrder(a) < savedOrder(b); });
							QStringList names;
							for (int i = 0; i < std::min<qsizetype>(order.size(), 32); ++i) names.append(order.at(i)->itemName().left(120));
							issues->append({PreflightSeverity::Warning, QStringLiteral("group-reading-order"),
								QStringLiteral("Anchored group '%1': %2 member units follow %3 at the text anchor: %4%5. Text remains text; no caption role is inferred. Group geometry, transforms, overlap and wrapping are not retained. Review multi-column/RTL order; complete leaf-member ranks override natural order.")
									.arg(embedded->itemName()).arg(order.size()).arg(ranked ? QStringLiteral("saved ranks") : QStringLiteral("top-to-bottom/left-to-right order"), names.join(QStringLiteral(" → ")), order.size() > 32 ? QStringLiteral(" (first 32 shown)") : QString()), {item, position, paragraphNumber}});
						}
						continue;
					}
					if (embedded && embedded->isTable())
					{
						QString problem;
						const auto table = extractAnchoredTable(embedded, problem, styles, characterStyles, metadata.preserveTextAppearance, expansion, issues,resolveTableNote);
						if (!problem.isEmpty())
						{
							reportUnsupported(problem);
							if (!issues)
								break;
							continue;
						}
						frame.anchoredTables.insert(frame.rootText.size(), table);
						frame.rootText.append(QChar::ObjectReplacementCharacter);
						if (issues && embedded->anchorPosition().mode == AnchorPosition::Mode::Custom)
							issues->append({PreflightSeverity::Warning, QStringLiteral("floating-anchor-reflow"),
								QStringLiteral("Text story '%1', paragraph %2, floating table '%3': exported as a semantic table at its text anchor. Print coordinates, overlap and text wrap are not preserved; review reading order in a reader.")
									.arg(item->itemName()).arg(paragraphNumber).arg(embedded->itemName()), {item, position, paragraphNumber}});
						if (issues)
							issues->append({ PreflightSeverity::Warning, QStringLiteral("table-fidelity"),
								QStringLiteral("Text story '%1', paragraph %2, table '%3': semantic rows/cells, mapped text and paragraph distances. %4")
									.arg(item->itemName()).arg(paragraphNumber).arg(embedded->itemName(), tableAppearanceLimitations(metadata.preserveTextAppearance)), {item, position, paragraphNumber} });
						continue;
					}
					const bool rectangle = embedded && (embedded->isPolygon() || (canConvertArtwork(embedded) && artworkRequested(embedded)));
					const auto inspected = rectangle ? (artworkRequested(embedded) ? extractArtworkFrame(embedded) : extractRectangleFrame(embedded)) : extractLinkedImageFrame(embedded);
					QString problem;
					if (!embedded || (!embedded->isImageFrame() && !rectangle))
						problem = QStringLiteral("Only supported raster images and plain coloured rectangles are supported here; other objects need separate EPUB semantics.");
					else if (rectangle && !embedded->getObjectAttributes(orderAttributeName()).isEmpty())
						problem = QStringLiteral("An anchored rectangle cannot have an independent EPUB rank; its position follows the text anchor.");
					else if (embedded->anchorPosition().mode != AnchorPosition::Mode::Inline &&
						embedded->anchorPosition().mode != AnchorPosition::Mode::AboveLine &&
						embedded->anchorPosition().mode != AnchorPosition::Mode::Custom)
						problem = QStringLiteral("The anchored object has an invalid placement mode.");
					else if (!inspected.ready())
						problem = inspected.detail;
					if (!problem.isEmpty())
					{
						reportUnsupported(QStringLiteral("Inline object at character %1: %2").arg(position + 1).arg(problem));
						if (!issues)
							break;
						continue;
					}
					frame.inlineImages.insert(frame.rootText.size(), { inspected.asset, inspected.block.text,
						inspected.block.decorative, inspected.block.imageWidthPercent, inspected.block.caption,
						inspected.block.captionAlignment, inspected.block.captionSizePercent,
						embedded->anchorPosition().mode == AnchorPosition::Mode::AboveLine, inspected.block.imageAltLanguage });
					frame.rootText.append(QChar::ObjectReplacementCharacter);
					if (issues && embedded->anchorPosition().mode == AnchorPosition::Mode::Custom)
						issues->append({PreflightSeverity::Warning, QStringLiteral("floating-anchor-reflow"),
							QStringLiteral("Text story '%1', paragraph %2, floating object '%3': exported in the text flow at its anchor. Print coordinates, overlap and text wrap are not preserved; review reading order in a reader.")
								.arg(item->itemName()).arg(paragraphNumber).arg(embedded->itemName()), {item, position, paragraphNumber}});
					if (issues && !rectangle && !inspected.block.decorative && savedImageAltText(embedded).isEmpty())
						issues->append({ PreflightSeverity::Warning, QStringLiteral("image-description-fallback"),
							QStringLiteral("Inline image '%1': %2 Add a description for better accessibility.")
								.arg(embedded->itemName(), inspected.block.text.isEmpty()
									? QStringLiteral("No image description is available; export is allowed.")
									: QStringLiteral("Using the linked filename as its description.")), {item, position, paragraphNumber} });
					if (issues && rectangle && artworkRequested(embedded))
						issues->append({PreflightSeverity::Warning, QStringLiteral("artwork-conversion"),
							QStringLiteral("Text story '%1', paragraph %2: artwork '%3' explicitly converts to sRGB PNG at %4 DPI. Only that shape is rasterized; surrounding text remains selectable. Print placement, overlaps and document proof settings are not retained; review image resolution and description in a reader.")
								.arg(item->itemName()).arg(paragraphNumber).arg(embedded->itemName()).arg(savedArtworkOptions(embedded)->resolution), {item, position, paragraphNumber}});
					if (issues && rectangle && artworkRequested(embedded) && !artworkPatternPolicy(embedded).isEmpty())
						issues->append({PreflightSeverity::Warning,QStringLiteral("artwork-pattern-preview"),artworkPatternPolicy(embedded),{item,position,paragraphNumber}});
					if (issues && rectangle && artworkRequested(embedded) && !artworkCompositePolicy(embedded).isEmpty())
						issues->append({PreflightSeverity::Warning,QStringLiteral("artwork-isolated-composite"),artworkCompositePolicy(embedded),{item,position,paragraphNumber}});
					if (issues && rectangle && !artworkRequested(embedded))
						issues->append({ PreflightSeverity::Warning, QStringLiteral("inline-rectangle-fidelity"),
							QStringLiteral("Text story '%1', paragraph %2, rectangle '%3': solid fill, shade, opacity and border are retained as vector SVG at the text anchor. Print offsets, wrapping and page geometry are not reproduced.")
								.arg(item->itemName()).arg(paragraphNumber).arg(embedded->itemName()), {item, position, paragraphNumber} });
					else if (issues && !rectangle)
						issues->append({ PreflightSeverity::Warning, QStringLiteral("inline-image-fidelity"),
							QStringLiteral("Text story '%1', paragraph %2, inline image '%3': exported at its text anchor with %4. Print placement, frame decoration and document colour/proof settings are not reproduced.")
								.arg(item->itemName()).arg(paragraphNumber).arg(embedded->itemName(), inspected.cropped
									? QStringLiteral("the selected transformed frame crop as sRGB PNG (untagged RGB/palette assumed sRGB; Lab uses standard or embedded-profile conversion)")
									: QStringLiteral("original image pixels or converted BMP/static GIF/WebP/single-image TIFF/supported flattened PSD, including bounded raw/RLE/ZIP 16/32-bit RGB/grayscale or 16-bit CMYK/Lab (valid embedded Gray/CMYK/Lab ICC converted to sRGB); image offsets, scale, flips, rotation and effects are not applied")), {item, position, paragraphNumber} });
					if (issues && !rectangle && inspected.svgConverted)
						issues->append({PreflightSeverity::Warning,QStringLiteral("svg-source-rasterized"),
							QStringLiteral("Image '%1': original static SVG paths/shapes/gradients are rendered afresh to a sharply sampled sRGB PNG, not an enlarged editor thumbnail. Sampling targets at least 2048 pixels on the longest source/crop extent when bounded allocation permits; logical display width is retained separately. Maximum 8192 pixels per side and 16 million pixels. Frame crops follow native image transforms. SVG colour/proof profiles, text, filters, masks, patterns, stylesheets, animation and external content are not inferred. Unsupported content needs a prepared colour-managed PNG copy; source bytes/settings stay unchanged.").arg(embedded->itemName()),{item,position,paragraphNumber}});
					if (issues && !rectangle && inspected.grayscaleAssumption)
						issues->append({PreflightSeverity::Warning,QStringLiteral("psd-gray-assumption"),
							QStringLiteral("Image '%1': %2").arg(embedded->itemName(),epubGrayPsdPolicy()),{item,position,paragraphNumber}});
					if (issues && !rectangle && inspected.grayProfileConverted)
						issues->append({PreflightSeverity::Warning,QStringLiteral("psd-gray-profile"),
							QStringLiteral("Image '%1': %2").arg(embedded->itemName(),epubGrayIccPolicy()),{item,position,paragraphNumber}});
					if (issues && !rectangle && inspected.cmykProfileConverted)
						issues->append({PreflightSeverity::Warning,QStringLiteral("psd-cmyk-profile"),
							QStringLiteral("Image '%1': %2").arg(embedded->itemName(),epubCmykIccPolicy()),{item,position,paragraphNumber}});
					if (issues && !rectangle && inspected.labConverted)
						issues->append({PreflightSeverity::Warning,QStringLiteral("psd-lab-conversion"),
							QStringLiteral("Image '%1': %2").arg(embedded->itemName(),epubLabPsdPolicy()),{item,position,paragraphNumber}});
					if (issues && !rectangle && !epubPatternMaskPolicy(embedded).isEmpty())
						issues->append({PreflightSeverity::Warning,QStringLiteral("image-pattern-mask"),
							QStringLiteral("Image '%1': %2").arg(embedded->itemName(),epubPatternMaskPolicy(embedded)),{item,position,paragraphNumber}});
					if (issues && !rectangle && !epubMultitonePolicy(embedded).isEmpty())
						issues->append({PreflightSeverity::Warning,QStringLiteral("image-process-ink-approximation"),
							QStringLiteral("Image '%1': %2").arg(embedded->itemName(),epubMultitonePolicy(embedded)),{item,position,paragraphNumber}});
					continue;
				}
				if (item->itemText.hasObject(position) || item->itemText.hasMark(position) ||
					ch == QChar::ParagraphSeparator || ch == SpecialChars::COLBREAK ||
					ch == SpecialChars::FRAMEBREAK || ch == SpecialChars::PAGENUMBER ||
					ch == SpecialChars::PAGECOUNT || (ch.unicode() < 0x20 && ch != SpecialChars::PARSEP && ch != SpecialChars::TAB))
				{
					reportUnsupported(QStringLiteral("Character %1 (U+%2): %3 is not supported in reflowable EPUB.")
						.arg(position + 1).arg(static_cast<uint>(ch.unicode()), 4, 16, QLatin1Char('0'))
						.arg(item->itemText.hasObject(position) ? QStringLiteral("an inline object") :
							item->itemText.hasMark(position) ? QStringLiteral("a mark") : QStringLiteral("a text control")));
					if (!issues)
						break;
					if (ch == SpecialChars::PARSEP)
						++paragraphNumber;
					continue;
				}
				if (ch == SpecialChars::TAB)
				{
					if (firstTabPosition < 0)
					{
						firstTabPosition = position;
						firstTabParagraph = paragraphNumber;
					}
					++storyTabs;
				}
				frame.rootText.append(ch == SpecialChars::PARSEP ? QLatin1Char('\n') : ch);
				if (ch == SpecialChars::PARSEP)
					++paragraphNumber;
			}
			if (!sourceOffsets.isEmpty()) {
				sourceOffsets.last() = frame.rootText.size();
				for (const auto& range : sourcePaintRanges) {
					const int first = sourceOffsets[range.start], end = sourceOffsets[range.end];
					if (end > first) frame.framePaintRanges.append({first,end,range.box});
				}
			}
			appendParagraph(paragraphStart);
			reportVariableSnapshots(issues, QStringLiteral("Text story '%1'").arg(item->itemName()), storyVariables);
			reportParagraphShading(issues, QStringLiteral("Text story '%1'").arg(item->itemName()), shadedParagraphs, metadata.preserveTextAppearance, item, firstShadingPosition, firstShadingParagraph);
			reportDropCaps(issues, QStringLiteral("Text story '%1'").arg(item->itemName()), dropCapParagraphs, metadata.preserveTextAppearance, item);
			if (issues && relativeLeadingParagraphs > 0)
				issues->append({PreflightSeverity::Warning, QStringLiteral("relative-leading"),
					QStringLiteral("Text story '%1': %2 paragraph(s), including %3 baseline-grid paragraph(s), use font-relative EPUB line height. Reader text resizing remains possible. Page-grid alignment, fixed print baselines and identical pagination are not retained; review mixed font sizes and drop caps.").arg(item->itemName()).arg(relativeLeadingParagraphs).arg(gridLeadingParagraphs), {item}});
			if (issues && storyTabs > 0)
				issues->append({PreflightSeverity::Warning, QStringLiteral("tab-spacing"),
					QStringLiteral("Text story '%1': %2 tab characters are retained as EPUB whitespace (first: paragraph %3, character %4). Print tab stops, leaders and tab alignment are not reproduced; reader spacing may differ. For aligned values, use Insert > Table with separate cells and authored headers; export never guesses columns.")
						.arg(item->itemName()).arg(storyTabs).arg(firstTabParagraph).arg(firstTabPosition+1), {item, firstTabPosition, firstTabParagraph, true}});
		}
		if (issues && frame.unsupportedContent && issues->size() == issuesBefore)
		{
			const QString detail = frame.unsupportedDetail.isEmpty()
				? QStringLiteral("This story contains an inline object, mark, control character, or other unsupported text content.")
				: frame.unsupportedDetail;
			issues->append({ PreflightSeverity::Error, QStringLiteral("story-unsupported"),
				QStringLiteral("Text story '%1': %2").arg(item->itemName(), detail), {item} });
		}
		frames.append(frame);
	}
	// Check completeness after every nested group has contributed its calls.
	// A group need not own the page-level note frame that materializes its note.
	if (!groupMembers && groupContext->usedNotes.size() != groupContext->notes.size())
		return {EpubReadingOrder::Status::UnsupportedContent,
			QStringLiteral("A printable note frame contains an orphaned note or a note whose call is excluded from EPUB reading order."), {}};
	if (unsupportedObjects)
		return { content.scan.status, content.scan.detail, {} };

	QVector<int> orderedRootIds;
	for (const PageItem* root : orderedStoryRoots)
		orderedRootIds.append(ids.value(root, -2));
	QVector<EpubReadingOrder::Image> images;
	if (includeImages)
	{
		for (int index = 0; index < content.imageFrames.size(); ++index)
		{
			const PageItem* item = content.imageFrames.at(index);
			const ImageFrameResult inspected = item->isImageFrame() ? extractLinkedImageFrame(item) :
				artworkRequested(item) ? extractArtworkFrame(item) : extractRectangleFrame(item);
			if (!inspected.ready()) {
				if (issues && artworkRequested(item))
					issues->append({PreflightSeverity::Error, QStringLiteral("artwork-conversion"), inspected.detail, {item}});
				return { inspected.status,
					QStringLiteral("Image frame '%1': %2").arg(item->itemName(), inspected.detail), {} };
			}
			if (issues && item->isImageFrame() && inspected.svgConverted)
				issues->append({PreflightSeverity::Warning,QStringLiteral("svg-source-rasterized"),
					QStringLiteral("Image '%1': original static SVG paths/shapes/gradients are rendered afresh to a sharply sampled sRGB PNG, not an enlarged editor thumbnail. Sampling targets at least 2048 pixels on the longest source/crop extent when bounded allocation permits; logical display width is retained separately. Maximum 8192 pixels per side and 16 million pixels. Frame crops follow native image transforms. SVG colour/proof profiles, text, filters, masks, patterns, stylesheets, animation and external content are not inferred. Unsupported content needs a prepared colour-managed PNG copy; source bytes/settings stay unchanged.").arg(item->itemName()),{item}});
			if (issues && item->isImageFrame() && inspected.grayscaleAssumption)
				issues->append({PreflightSeverity::Warning,QStringLiteral("psd-gray-assumption"),
					QStringLiteral("Image '%1': %2").arg(item->itemName(),epubGrayPsdPolicy()),{item}});
			if (issues && item->isImageFrame() && inspected.grayProfileConverted)
				issues->append({PreflightSeverity::Warning,QStringLiteral("psd-gray-profile"),
					QStringLiteral("Image '%1': %2").arg(item->itemName(),epubGrayIccPolicy()),{item}});
			if (issues && item->isImageFrame() && inspected.cmykProfileConverted)
				issues->append({PreflightSeverity::Warning,QStringLiteral("psd-cmyk-profile"),
					QStringLiteral("Image '%1': %2").arg(item->itemName(),epubCmykIccPolicy()),{item}});
			if (issues && item->isImageFrame() && inspected.labConverted)
				issues->append({PreflightSeverity::Warning,QStringLiteral("psd-lab-conversion"),
					QStringLiteral("Image '%1': %2").arg(item->itemName(),epubLabPsdPolicy()),{item}});
			if (issues && item->isImageFrame() && !epubPatternMaskPolicy(item).isEmpty())
				issues->append({PreflightSeverity::Warning,QStringLiteral("image-pattern-mask"),
					QStringLiteral("Image '%1': %2").arg(item->itemName(),epubPatternMaskPolicy(item)),{item}});
			if (issues && item->isImageFrame() && !epubMultitonePolicy(item).isEmpty())
				issues->append({PreflightSeverity::Warning,QStringLiteral("image-process-ink-approximation"),
					QStringLiteral("Image '%1': %2").arg(item->itemName(),epubMultitonePolicy(item)),{item}});
			if (issues && artworkRequested(item)) {
				const auto options = savedArtworkOptions(item);
				issues->append({PreflightSeverity::Warning, QStringLiteral("artwork-conversion"),
					QStringLiteral("Artwork '%1': explicit %2 DPI sRGB PNG conversion of this shape only. Text and tables remain semantic. Page overlaps/placement and document proof settings are not retained; review resolution and reader contrast.").arg(item->itemName()).arg(options->resolution), {item}});
				if (!artworkPatternPolicy(item).isEmpty()) issues->append({PreflightSeverity::Warning,QStringLiteral("artwork-pattern-preview"),artworkPatternPolicy(item),{item}});
				if (!artworkCompositePolicy(item).isEmpty()) issues->append({PreflightSeverity::Warning,QStringLiteral("artwork-isolated-composite"),artworkCompositePolicy(item),{item}});
				if (!options->decorative && options->description.isEmpty()) issues->append({PreflightSeverity::Warning, QStringLiteral("artwork-description"),
					QStringLiteral("Artwork '%1' has no EPUB image description. Add a useful description or explicitly mark it decorative; export is allowed.").arg(item->itemName()), {item}});
			}
			images.append({ index, savedOrder(item), inspected.block.text, inspected.asset,
				EpubExport::TextDirection::Ltr, EpubExport::TextAlignment::Left,
				inspected.block.caption, inspected.block.decorative,
				inspected.block.imageWidthPercent, inspected.block.captionAlignment,
				inspected.block.captionSizePercent, inspected.block.imageAltLanguage });
			QString problem;
			if (!enclosingGroups(item, images.last().enclosingGroups, problem))
			{
				if (issues) issues->append({PreflightSeverity::Error, QStringLiteral("group-appearance"), problem, {item}});
				return {EpubReadingOrder::Status::UnsupportedContent, problem, {}};
			}
		}
	}
	const auto naturalItems = naturalReadingOrder(rankableItemsFromContent(content), groupMembers != nullptr);
	const bool useNatural = (includeImages || useSavedOrder) && !naturalItems.isEmpty() &&
		std::all_of(naturalItems.cbegin(), naturalItems.cend(), [](const PageItem* item) { return savedOrder(item) == -1; });
	if (useNatural)
	{
		QHash<const PageItem*, int> ranks;
		for (int index = 0; index < naturalItems.size(); ++index)
			ranks.insert(naturalItems.at(index), index + 1);
		for (auto* item : content.textFrames)
			if (!item->prevInChain())
				frames[ids.value(item)].savedOrder = ranks.value(item, -1);
		for (int index = 0; index < images.size(); ++index)
			images[index].savedOrder = ranks.value(content.imageFrames.at(index), -1);
		if (issues && naturalItems.size() > 1)
			issues->append({PreflightSeverity::Warning, QStringLiteral("natural-reading-order"),
				groupMembers ? QStringLiteral("Using top-to-bottom/left-to-right member order within the anchored group, independent of source page ownership. Review multi-column/RTL layouts; complete member ranks override this default.")
				: QStringLiteral("Using natural page order, then top-to-bottom/left-to-right for independent objects on the same page. Linked stories remain continuous and anchored content stays at its text anchor. Review multi-column or RTL layouts in Content and Reading Order; saving a custom order overrides this default.")});
	}
	const auto extraction = includeImages
		? EpubReadingOrder::extractMixedSavedOrder(frames, images, styles, characterStyles, groupMembers != nullptr)
		: useSavedOrder ? EpubReadingOrder::extractSavedOrder(frames, styles, characterStyles)
			: EpubReadingOrder::extractStories(frames, orderedRootIds, styles, characterStyles);
	if (!extraction.ready())
		return { extraction.status, extraction.detail, {} };
	metadata.blocks = extraction.blocks;
	metadata.images = extraction.images;
	metadata.notes = extraction.notes;
	if (!metadata.details)
		metadata.details = publicationDetails(document);
	return { EpubReadingOrder::Status::Ready, {}, metadata };
}

std::optional<EpubReadingOrder::AnchoredGroup> extractNoteBodyContent(const ScribusDoc& document,
	const PageItem* source,int first,int end,QString& problem,
	const EpubReadingOrder::ParagraphStyleMap& styles,const EpubReadingOrder::CharacterStyleMap& characterStyles,
	bool preserveAppearance,VariableExpansion& expansion,QVector<PreflightIssue>* issues)
{
	using namespace EpubExport;
	const auto& story=source->itemText;
	const auto paragraphs=extractNoteParagraphs(document,story,first,end,problem,styles,characterStyles,preserveAppearance,expansion,issues,source,true);
	if(!problem.isEmpty())return std::nullopt;
	QVector<int> paragraphStarts{first},objects;
	for(int position=first;position<end;++position){if(story.text(position)==SpecialChars::PARSEP)paragraphStarts.append(position+1);if(story.hasObject(position)&&!story.hasMark(position))objects.append(position);}
	if(paragraphs.size()!=paragraphStarts.size()){problem=QStringLiteral("The note paragraph boundaries are inconsistent.");return std::nullopt;}
	EpubReadingOrder::Frame frame;frame.id=0;frame.scopeKey="native-note-body";frame.allowListMetrics=preserveAppearance;
	const auto appendRun=[&](const TableRun& run){
		frame.rootText+=run.text;
		for(qsizetype i=0;i<run.text.size();++i){frame.characterStyleNames.append(run.kind==InlineKind::Strong?QStringLiteral("note-strong"):run.kind==InlineKind::Emphasis?QStringLiteral("note-emphasis"):QString());frame.characterPositions.append(run.position);frame.characterAppearances.append(run.appearance);frame.characterLanguages.append(run.language);}
	};
	for(qsizetype p=0;p<paragraphs.size();++p){
		const auto& paragraph=paragraphs[p];const auto& native=story.paragraphStyle(paragraphStarts[p]);
		if(p)appendRun({InlineKind::Plain,QStringLiteral("\n")});
		if(paragraph.runs.isEmpty())appendRun({InlineKind::Plain,paragraph.text});else for(const auto& run:paragraph.runs)appendRun(run);
		frame.bulletParagraphs.append(paragraph.listLevel>=0&&!paragraph.ordered);frame.bulletParagraphLevels.append(qMax(0,paragraph.listLevel));frame.bulletSymbols.append(paragraph.bulletLabel);
		frame.orderedParagraphStarts.append(paragraph.ordered?native.numStart():0);frame.orderedParagraphStyles.append(paragraph.ordered?orderedStyle(native):OrderedStyle::Decimal);frame.nativeListLabels.append(paragraph.listLabel);
		frame.paragraphDirections.append(paragraph.direction);frame.paragraphAlignments.append(paragraph.alignment);frame.paragraphMetrics.append(paragraph.metrics);frame.paragraphBackgrounds.append(paragraph.backgroundColor);frame.paragraphDropCaps.append(paragraph.dropCap);frame.paragraphLineHeights.append(paragraph.lineHeight);frame.paragraphBaseFontSizes.append(paragraph.baseFontSize);frame.paragraphMarkerStyles.append(paragraph.markerStyle);
	}
	if(frame.rootText.size()>100000){problem=QStringLiteral("The expanded note exceeds100000text units.");return std::nullopt;}
	qsizetype objectIndex=0,bodyBlocks=0,bodyUnits=frame.rootText.size(),bodyImages=0; qint64 bodyBytes=0;
	for(int offset=0;offset<frame.rootText.size();++offset)if(frame.rootText[offset]==QChar::ObjectReplacementCharacter){
		if(objectIndex>=objects.size()||objectIndex>=256){problem=QStringLiteral("The note contains mismatched or more than256anchored objects.");return std::nullopt;}
		const int position=objects[objectIndex++];auto* object=document.FrameItems.value(story.object(position).getInlineCharID(),nullptr);
		if(!object||!object->printEnabled()||object->isMasterItem()||!object->getObjectAttributes(exclusionAttributeName()).isEmpty()){
			problem=QStringLiteral("Note body at text position %1 needs an included printable native anchored object.").arg(position);return std::nullopt;
		}
		const auto mode=object->anchorPosition().mode;
		if(mode!=AnchorPosition::Mode::Inline&&mode!=AnchorPosition::Mode::AboveLine&&mode!=AnchorPosition::Mode::Custom){problem=QStringLiteral("A note object has an invalid native anchor mode.");return std::nullopt;}
		if(object->isGroup()){
			GroupExtractionContext context;context.noteInventoryBuilt=true;context.active.insert(object);context.depth=1;
			QSet<const PageItem*> seen;
			std::function<void(const PageItem*,const PageItem*,int)> validate=[&](const PageItem* member,const PageItem* parent,int depth){
				if(!problem.isEmpty())return;
				if(!member||seen.contains(member)||(parent&&member->Parent!=parent)||depth>8||++context.members>4096){problem=QStringLiteral("A note group has a shared/cyclic member, invalid parent, or exceeds8levels/4096members.");return;}
				seen.insert(member);
				if(!std::isfinite(member->xPos())||!std::isfinite(member->yPos())||member->isNoteFrame()){problem=QStringLiteral("A note group has invalid coordinates or recursively contains another native note frame.");return;}
				if(member->isGroup()){
					if(!member->getObjectAttributes(orderAttributeName()).isEmpty()||member->getChildren().isEmpty()){problem=QStringLiteral("Note groups require member-level ranks and non-empty groups.");return;}
					for(const auto* child:member->getChildren())validate(child,member,depth+1);
				}
			};
			validate(object,nullptr,0);if(!problem.isEmpty())return std::nullopt;
			Book metadata{"urn:apscribe:note-body","Note body","en"};metadata.preserveTextAppearance=preserveAppearance;
			const auto members=object->getChildren();QVector<PreflightIssue> groupIssues;
			auto result=extractDocument(document,metadata,{},true,true,styles,characterStyles,issues?&groupIssues:nullptr,&context,&members);
			if(!result.ready()||!result.book.notes.isEmpty()){problem=QStringLiteral("Note group '%1': %2").arg(object->itemName(),result.ready()?QStringLiteral("recursive note calls are not permitted"):result.detail);return std::nullopt;}
			if (preserveAppearance)
			{
				std::optional<EpubExport::TextContainer> box;
				if (!extractGroupContainer(object, QStringLiteral("note-group:%1").arg(position), box, problem)) return std::nullopt;
				if (box)
				{
					context.maskBytes += box->groupPaint->maskPng.size();
					if (context.maskBytes > 16 * 1024 * 1024) { problem = QStringLiteral("Note-body group masks exceed 16 MiB."); return std::nullopt; }
					for (auto& block : result.book.blocks) block.containers.prepend(*box);
					if (issues) issues->append({PreflightSeverity::Warning, QStringLiteral("group-appearance-reflow"),
						QStringLiteral("Note group '%1': subtree opacity, supported blends/shadows/masks retain semantic content. Mask coordinates stretch to reflow and CSS blur/readers may differ; print overlap/clipping are not retained. Review low-opacity/masked text contrast.").arg(object->itemName()), {source, position}});
				}
			}
			bodyBlocks+=result.book.blocks.size();bodyImages+=result.book.images.size();
			for(const auto& block:result.book.blocks){bodyUnits+=block.text.size();for(const auto& cell:block.table.cells)for(const auto& paragraph:cell.paragraphs)bodyUnits+=paragraph.text.size();}
			for(const auto& image:result.book.images)bodyBytes+=image.data.size();
			bodyBytes += groupMaskBytes(result.book.blocks);
			frame.anchoredGroups.insert(offset,{result.book.blocks,result.book.images,{}});
			if(issues)for(auto issue:groupIssues){issue.detail=QStringLiteral("Note group '%1': %2").arg(object->itemName(),issue.detail);issue.location={source,position};issues->append(issue);}
		}
		else if(object->isTable()){
			const auto table=extractAnchoredTable(object,problem,styles,characterStyles,preserveAppearance,expansion,issues);
			if(!problem.isEmpty())return std::nullopt;frame.anchoredTables.insert(offset,table);++bodyBlocks;for(const auto& cell:table.cells)for(const auto& paragraph:cell.paragraphs)bodyUnits+=paragraph.text.size();
		}
		else{
			const auto image=object->isImageFrame()?extractLinkedImageFrame(object):artworkRequested(object)?extractArtworkFrame(object):extractRectangleFrame(object);
			if(!image.ready()){problem=QStringLiteral("Note object '%1': %2").arg(object->itemName(),image.detail);return std::nullopt;}
			frame.inlineImages.insert(offset,{image.asset,image.block.text,image.block.decorative,image.block.imageWidthPercent,image.block.caption,image.block.captionAlignment,image.block.captionSizePercent,mode!=AnchorPosition::Mode::Inline,image.block.imageAltLanguage});
			++bodyBlocks;++bodyImages;bodyBytes+=image.asset.data.size();
		}
		if(bodyBlocks>1000||bodyUnits>100000||bodyImages>256||bodyBytes>32*1024*1024){problem=QStringLiteral("A note body exceeds1000blocks,100000text units,256images or32MiBof image resources.");return std::nullopt;}
		if(issues)issues->append({PreflightSeverity::Warning,QStringLiteral("note-object-reflow"),QStringLiteral("Note object '%1': text, images, groups and semantic tables follow their note-body anchors and retain the note backlink. Print coordinates, overlap/wrap and reader popup dimensions are not retained; review long notes in the reader.").arg(object->itemName()),{source,position}});
	}
	if(objectIndex!=objects.size()){problem=QStringLiteral("A native note object is missing from its semantic text snapshot.");return std::nullopt;}
	const auto result=EpubReadingOrder::extractSingleStory({frame},{},{{"note-strong",InlineKind::Strong},{"note-emphasis",InlineKind::Emphasis}});
	if(!result.ready()||!result.notes.isEmpty()){problem=result.ready()?QStringLiteral("Recursive note calls are not permitted inside a note body."):result.detail;return std::nullopt;}
	return EpubReadingOrder::AnchoredGroup{result.blocks,result.images,{}};
}
} // namespace

EpubExport::PublicationDetails publicationDetails(const ScribusDoc& document)
{
	const auto& info = document.documentInfo();
	return {info.publisher(), info.comments(), info.rights(), info.subject()};
}

Result extractStories(const ScribusDoc& document, EpubExport::Book metadata,
	const QVector<const PageItem*>& orderedStoryRoots,
	const EpubReadingOrder::ParagraphStyleMap& styles,
	const EpubReadingOrder::CharacterStyleMap& characterStyles)
{
	return extractDocument(document, metadata, orderedStoryRoots, false, false, styles, characterStyles);
}

Result extractSavedOrder(const ScribusDoc& document, EpubExport::Book metadata,
	const EpubReadingOrder::ParagraphStyleMap& styles,
	const EpubReadingOrder::CharacterStyleMap& characterStyles)
{
	return extractDocument(document, metadata, {}, true, false, styles, characterStyles);
}

Result extractMixedSavedOrder(const ScribusDoc& document, EpubExport::Book metadata,
	const EpubReadingOrder::ParagraphStyleMap& styles,
	const EpubReadingOrder::CharacterStyleMap& characterStyles)
{
	return extractDocument(document, metadata, {}, true, true, styles, characterStyles);
}

PreflightReport preflightMixedSavedOrder(const ScribusDoc& document, EpubExport::Book metadata,
	const QString& outputPath, bool validateDestination,
	const EpubReadingOrder::ParagraphStyleMap& styles,
	const EpubReadingOrder::CharacterStyleMap& characterStyles)
{
	PreflightReport report;
	report.extraction = extractDocument(document, metadata, {}, true, true, styles, characterStyles, &report.issues);
	auto add = [&](PreflightSeverity severity, const QString& code, const QString& detail, PreflightLocation location = {}) {
		report.issues.append({ severity, code, detail, location });
	};
	if (!EpubExport::validChapterSplitLevel(metadata.chapterSplitLevel))
		add(PreflightSeverity::Error, QStringLiteral("chapter-split"), QStringLiteral("EPUB chapter split level must be 0 (single content file) or 1-6."));
	if (metadata.cover)
	{
		const auto error = EpubExport::coverValidationError(*metadata.cover);
		if (!error.isEmpty())
			add(PreflightSeverity::Error, QStringLiteral("cover-invalid"), error);
		else
			add(PreflightSeverity::Warning, QStringLiteral("cover-fidelity"), QStringLiteral("A separately selected cover is included as original PNG/JPEG bytes, including embedded metadata. Orientation, colour profiles and effects are not normalized. Existing document artwork is not removed from the reading flow; review for duplication and test in a reader."));
	}
	const bool checkMetadata = validateDestination || !metadata.title.isEmpty() || !metadata.identifier.isEmpty() ||
		!metadata.language.isEmpty() || !metadata.author.isEmpty();
	const auto details = metadata.details.value_or(publicationDetails(document));
	if (!EpubExport::validPublicationDetails(details))
		add(PreflightSeverity::Error, QStringLiteral("publication-details"),
			QStringLiteral("Publisher, rights and subject must be valid text up to 4096 UTF-16 units; description up to 16384. Controls, object tokens and malformed Unicode are not supported."));
	if (!details.publisher.trimmed().isEmpty() || !details.description.trimmed().isEmpty() ||
		!details.rights.trimmed().isEmpty() || !details.subject.trimmed().isEmpty())
		add(PreflightSeverity::Warning, QStringLiteral("publication-metadata"),
			QStringLiteral("This EPUB includes publisher, description, rights and/or subject. Description defaults to document comments. Review Publication details before sharing; fields can be cleared for this export. Rights text is not a verified license or DRM."));
	if (metadata.preserveTextAppearance)
		add(PreflightSeverity::Warning, QStringLiteral("text-appearance"), metadata.fonts.isEmpty()
			? QStringLiteral("Text CSS requests authored font family, size, face, RGB colour, tracking and supported decorations. Fonts are not embedded; readers may substitute or override them. Print colour, arbitrary baseline offsets, outline/shadow effects and full typography are not reproduced.")
			: QStringLiteral("Selected full-font snapshots are included, but unselected faces or missing glyphs can use reader fallback. Reader settings may override appearance; glyph coverage and Indic/RTL rendering are not verified. Print colour, arbitrary baseline offsets, outline/shadow effects and full typography are not reproduced. Review font metadata, licence terms and required notices before sharing."));
	if (report.extraction.ready())
	{
		const auto fontError = EpubExport::fontAssetsValidationError(report.extraction.book);
		if (!fontError.isEmpty())
			add(PreflightSeverity::Error, QStringLiteral("font-assets"), fontError);
		else
		{
			const auto warnings = EpubExport::fontCoverageWarnings(report.extraction.book);
			QVector<PreflightLocation> locations(warnings.size());
			const auto faceKey = [](const QString& family, bool bold, bool italic) { return family + QChar::Null + QString::number(bold) + QString::number(italic); };
			QHash<QString, QVector<int>> wanted;
			for (int i = 0; i < warnings.size(); ++i)
				if (!warnings[i].face.family.isEmpty())
					wanted[faceKey(warnings[i].face.family, warnings[i].face.bold, warnings[i].face.italic)].append(i);
			// Bound the source lookup independently, keep it read-only and do not
			// invent a location for expanded marks or a truncated/unmatched scan.
			qsizetype units = 1024 * 1024;
			QSet<const PageItem*> visited;
			const auto omittedNotes = excludedNativeNotes(document);
			std::function<void(PageItem*, int, PageItem*)> visit = [&](PageItem* item, int depth, PageItem* tableOwner) {
				if (!item || visited.contains(item) || depth > 8 || units == 0 || wanted.isEmpty() || !item->printEnabled()) return;
				visited.insert(item);
				if (item->isGroup()) { for (auto* child : item->getChildren()) visit(child, depth+1, nullptr); return; }
				if (auto* table = item->asTable()) {
					for (int row = 0; row < table->rows(); ++row) for (int col = 0; col < table->columns(); ++col)
						visit(table->cellAt(row, col).textFrame(), depth+1, table);
					return;
				}
				if (!item->isTextFrame() || item->prevInChain()) return;
				const TextNote* currentNote = nullptr;
				for (int pos = 0; pos < item->itemText.length() && units > 0 && !wanted.isEmpty(); ++pos) {
					--units;
					if (item->itemText.hasMark(pos, MARKNoteFrameType)) currentNote = item->itemText.mark(pos)->getNotePtr();
					if (currentNote && omittedNotes.contains(currentNote)) continue;
					if (item->itemText.hasObject(pos) && !item->itemText.hasMark(pos)) {
						visit(document.FrameItems.value(item->itemText.object(pos).getInlineCharID(), nullptr), depth+1, nullptr);
						continue;
					}
					if (item->itemText.hasMark(pos)) continue;
					const auto& face = item->itemText.charStyle(pos).font();
					const auto key = faceKey(face.family(), face.isBold(), face.isItalic());
					auto found = wanted.find(key); if (found == wanted.end()) continue;
					char32_t scalar = item->itemText.text(pos).unicode();
					if (QChar::isHighSurrogate(scalar) && pos+1 < item->itemText.length() && item->itemText.text(pos+1).isLowSurrogate())
						scalar = QChar::surrogateToUcs4(item->itemText.text(pos), item->itemText.text(pos+1));
					auto& indices = found.value();
					for (int n = indices.size()-1; n >= 0; --n) {
						const int index = indices[n];
						if (!warnings[index].characters.isEmpty() && !warnings[index].characters.contains(scalar)) continue;
						locations[index] = {tableOwner ? tableOwner : item, tableOwner ? -1 : pos, 0, true};
						indices.removeAt(n);
					}
					if (indices.isEmpty()) wanted.erase(found);
				}
			};
			if (!wanted.isEmpty()) {
				const auto content = collectContent(document);
				for (auto* frame : content.textFrames) visit(frame, 0, nullptr);
				for (auto* frame : content.noteFrames) visit(frame, 0, nullptr);
			}
			for (int i = 0; i < warnings.size(); ++i)
				add(PreflightSeverity::Warning, warnings[i].code, warnings[i].detail +
					(locations[i].item ? QStringLiteral(" Go to Source shows one matching source sample; other occurrences may exist.") : QString()), locations[i]);
		}
	}
	if (checkMetadata)
	{
		if (!validAltText(metadata.title))
			add(PreflightSeverity::Error, QStringLiteral("title"), QStringLiteral("A valid publication title is required."));
		if (!validAltText(metadata.identifier))
			add(PreflightSeverity::Error, QStringLiteral("identifier"), QStringLiteral("A valid publication identifier is required."));
		static const QRegularExpression languagePattern(QStringLiteral("^[A-Za-z]{2,8}(?:-[A-Za-z0-9]{1,8})*$"));
		if (!languagePattern.match(metadata.language).hasMatch())
			add(PreflightSeverity::Error, QStringLiteral("language"), QStringLiteral("Enter a valid language tag, such as en or en-US."));
		if (!metadata.author.isEmpty() && !validAltText(metadata.author))
			add(PreflightSeverity::Error, QStringLiteral("author"), QStringLiteral("The author contains invalid text."));
	}
	if (validateDestination)
	{
		const QFileInfo destination(outputPath);
		if (outputPath.isEmpty() || !QDir::isAbsolutePath(outputPath))
			add(PreflightSeverity::Error, QStringLiteral("output-path"), QStringLiteral("Choose an absolute output path."));
		else
		{
			if (destination.suffix().compare(QLatin1String("epub"), Qt::CaseInsensitive) != 0)
				add(PreflightSeverity::Error, QStringLiteral("output-extension"), QStringLiteral("The output file must have an .epub extension."));
			if (destination.exists() || destination.isSymLink())
				add(PreflightSeverity::Error, QStringLiteral("output-exists"), QStringLiteral("The output file already exists and will not be overwritten."));
			if (!destination.absoluteDir().exists() || !QFileInfo(destination.absolutePath()).isWritable())
				add(PreflightSeverity::Error, QStringLiteral("output-directory"), QStringLiteral("The output directory does not exist or is not writable."));
		}
	}
	const QVector<PageItem*> items = rankableItems(document);
	if (!items.isEmpty())
	{
		const bool useNatural = std::all_of(items.cbegin(), items.cend(), [](const PageItem* item) { return savedOrder(item) == -1; });
		QSet<int> ranks;
		bool invalid = false;
		for (const PageItem* item : items)
		{
			const int rank = savedOrder(item);
			if ((items.size() > 1 && (rank < 1 || rank > items.size() || ranks.contains(rank))) ||
				(items.size() == 1 && rank != -1 && rank != 1))
				invalid = true;
			ranks.insert(rank);
			if (canRankRectangleFrame(item) && !artworkRequested(item))
				add(PreflightSeverity::Warning, QStringLiteral("rectangle-reflow"),
					QStringLiteral("Rectangle '%1': fill, shade, opacity, border and proportions are preserved as vector SVG. Reflowable reading order does not preserve page position or overlap with other objects; use fixed layout for an exact page composition.").arg(item->itemName()), {item});
			if (item->isImageFrame() && !report.extraction.ready())
			{
				const ImageFrameResult image = extractLinkedImageFrame(item);
				if (!image.ready())
					add(PreflightSeverity::Error, QStringLiteral("image-invalid"),
						QStringLiteral("Image frame '%1': %2").arg(item->itemName(), image.detail), {item});
			}
			else if (item->isImageFrame())
				add(PreflightSeverity::Warning, QStringLiteral("image-fidelity"),
					savedUseImageFrameCrop(item)
					? QStringLiteral("Image '%1': frame crop includes image offsets, scaling, flips, rotation and clipping paths, encoded as sRGB PNG (untagged RGB/palette assumed sRGB; Lab uses standard or embedded-profile conversion). Page placement, frame decoration and document colour/proof settings are not reproduced.").arg(item->itemName())
						: QStringLiteral("Image '%1': original PNG/JPEG pixels/profile or BMP/static GIF/WebP/single-image TIFF/supported flattened PSD converted to sRGB PNG. 8-bit RGB/indexed/grayscale/Lab/profile-tagged CMYK supports raw/RLE/ZIP with or without prediction. Higher-depth raw/RLE/ZIP supports 16-bit integer RGB/grayscale/CMYK/Lab or finite SDR [0,1] 32-bit RGB/grayscale float, up to 4 million pixels; 32-bit requires a linear RGB profile, an explicit identity Gray kTRC in an XYZ input/display/output profile, or untagged linear sRGB. Precision is retained through colour conversion, then reduced to 8-bit PNG. Untagged 8/16-bit RGB/palette assumes sRGB; untagged 8/16-bit gray expands to neutral encoded-sRGB and 32-bit gray to linear sRGB; valid embedded Gray/CMYK/Lab ICC and standard untagged D50 Lab use relative intent without BPC. Indexed palettes retain declared transparency. 32-bit CMYK/Lab and other unsupported modes, HDR/ambiguous transfer, untagged CMYK/dot-gain, layers and extra channels need a prepared colour-managed copy. Frame crop, scale, flips, rotation, effects and document colour/proof settings are not reproduced.").arg(item->itemName()), {item});
			if (item->isImageFrame() && !savedImageDecorative(item) &&
				savedImageAltText(item).isEmpty() && item->getObjectAttributes(imageAltAttributeName()).isEmpty())
				add(PreflightSeverity::Warning, QStringLiteral("image-description-fallback"),
					QStringLiteral("Image '%1': %2 Add a description for better accessibility.").arg(item->itemName(),
						effectiveImageAltText(item).isEmpty()
							? QStringLiteral("No image description is available; export is allowed.")
							: QStringLiteral("Using the linked filename as its description.")), {item});
		}
		if (invalid && !useNatural)
			add(PreflightSeverity::Error, QStringLiteral("reading-order"), QStringLiteral("Assign each story or image a unique, contiguous reading-order rank."));
	}
	for (const QString& warning : lineSpacingWarnings(document))
		add(PreflightSeverity::Warning, QStringLiteral("line-spacing"), warning);
	if (!report.extraction.ready())
	{
		bool duplicate = false;
		for (const PreflightIssue& issue : report.issues)
			duplicate |= issue.severity == PreflightSeverity::Error &&
				(issue.detail == report.extraction.detail || issue.detail.endsWith(report.extraction.detail) ||
					(issue.code == QLatin1String("object-unsupported") &&
						report.extraction.status == EpubReadingOrder::Status::UnsupportedContent));
		if (!duplicate)
			add(PreflightSeverity::Error, QStringLiteral("document"), report.extraction.detail);
	}
	return report;
}

Result extractSingleStory(const ScribusDoc& document, EpubExport::Book metadata,
	const EpubReadingOrder::ParagraphStyleMap& styles,
	const EpubReadingOrder::CharacterStyleMap& characterStyles)
{
	return extractDocument(document, metadata, {}, false, false, styles, characterStyles);
}

namespace
{
// Capture native layout without changing its validity, font scales, text or
// caches. Compatible adjacent clusters form one live shaping run: emitting
// separate Arabic letters or partial Indic conjuncts would break joining.
bool fixedNativeColor(const ScribusDoc& document, const QString& name, double shade, QString& output)
{
	QColor color;
	if (!artworkColor(document, name, shade, color)) return false;
	output = color.name(QColor::HexRgb);
	return true;
}

EpubExport::FixedTransform fixedNativeTransform(const QTransform& transform)
{
	return {transform.m11(), transform.m12(), transform.m21(), transform.m22(), transform.dx(), transform.dy()};
}

QString fixedNativeDropCapError(const PageItem& item)
{
	const auto& story = item.itemText;
	std::optional<QTextBoundaryFinder> boundaries;
	for (int pos = 0; pos < story.length(); ++pos)
	{
		if (!story.isBlockStart(pos)) continue;
		const auto& paragraph = story.paragraphStyle(pos);
		if (!paragraph.hasDropCap()) continue;
		if (!boundaries) boundaries.emplace(QTextBoundaryFinder::Grapheme, story.text(0, story.length()));
		const auto ch = story.text(pos); boundaries->setPosition(pos+1);
		if (paragraph.direction() != ParagraphStyle::LTR || paragraph.hasBullet() || paragraph.hasNum() ||
			paragraph.dropCapLines() < 2 || paragraph.dropCapLines() > 10 || !std::isfinite(paragraph.parEffectOffset()) ||
			std::abs(paragraph.parEffectOffset()) > 1000 || !ch.isLetter() ||
			(ch.script() != QChar::Script_Latin && ch.script() != QChar::Script_Greek && ch.script() != QChar::Script_Cyrillic) ||
			!boundaries->isAtBoundary() || story.hasObject(pos) || story.hasMark(pos))
			return QStringLiteral("This drop cap needs additional fixed-layout mapping. Supported initials are one complete Latin,Greek or Cyrillic letter in an LTR paragraph,2–10 lines and a finite gap between -1000 and1000 points. Complex initials,RTL,lists and inline objects are not flattened or split.");
	}
	return {};
}

bool fixedNativeRectangle(const PageItem* item, QRectF* clipBounds=nullptr)
{
	if (!item || !std::isfinite(item->width()) || !std::isfinite(item->height()) || item->width()<=0 || item->height()<=0 || item->PoLine.size()<4 || item->PoLine.size()>8192) return false;
	for (int i=0;i<item->PoLine.size();++i) if (!item->PoLine.isMarker(i) &&
		(!artworkNumber(item->PoLine.point(i).x()) || !artworkNumber(item->PoLine.point(i).y()))) return false;
	auto path=item->PoLine.toQPainterPath(true);
	const auto bounds=clipBounds?path.boundingRect():QRectF(0,0,item->width(),item->height());
	if(!artworkNumber(bounds.x()) || !artworkNumber(bounds.y()) || !artworkNumber(bounds.width()) || !artworkNumber(bounds.height()) || bounds.width()<=0 || bounds.height()<=0)return false;
	QPainterPath rectangle;rectangle.addRect(bounds);
	// Native resizing can leave rectangle edges a few floating-point ulps
	// away from width/height. Snap only those near-edge coordinates; retain
	// all actual curves/holes, which still fail the bidirectional area test.
	for(int i=0;i<path.elementCount();++i){const auto point=path.elementAt(i);double x=point.x,y=point.y;
		if(std::abs(x-bounds.left())<1e-7)x=bounds.left();else if(std::abs(x-bounds.right())<1e-7)x=bounds.right();
		if(std::abs(y-bounds.top())<1e-7)y=bounds.top();else if(std::abs(y-bounds.bottom())<1e-7)y=bounds.bottom();
		path.setElementPositionAt(i,x,y);}
	const bool rectangular=!path.isEmpty() && path.subtracted(rectangle).isEmpty() && rectangle.subtracted(path).isEmpty();
	if(rectangular&&clipBounds)*clipBounds=bounds;
	return rectangular;
}

// Native items whose page paint is one path plus its strokes and arrowheads.
bool fixedNativeOpenShape(const PageItem* item) { return item->isLine() || item->isPolyLine() || item->isSpiral(); }
bool fixedNativeShape(const PageItem* item)
{
	return item->isPolygon() || item->isRegularPolygon() || item->isArc() || fixedNativeOpenShape(item);
}

// Mirror ScPainter::setupPolygon, including its skipped zero-length steps and
// which contours it closes: caps, joins and dash origins depend on both.
bool fixedNativeContours(const FPointArray& points, bool closed, QVector<EpubExport::FixedPathSegment>& output)
{
	using Command = EpubExport::FixedPathCommand;
	if (points.size() < 4 || points.size() > 8192 || points.size() % 4 != 0) return false;
	const auto place = [](const FPoint& point) { return QPointF(point.x(), point.y()); };
	bool start = true, first = true, drawn = false;
	FPoint contour, last;
	for (int index = 0; index < points.size(); index += 4)
	{
		if (points.isMarker(index)) { start = true; continue; }
		for (int offset = 0; offset < 4; ++offset)
			if (!artworkNumber(points.point(index + offset).x()) || !artworkNumber(points.point(index + offset).y())) return false;
		const FPoint from = points.point(index), control1 = points.point(index + 1), to = points.point(index + 2), control2 = points.point(index + 3);
		if (start)
		{
			if (!first && closed && last == contour) output.append({Command::Close, {}, {}, {}});
			output.append({Command::Move, place(from), {}, {}});
			contour = last = from; first = start = false;
		}
		if (last == to) continue;
		if (from == control1 && control2 == to) output.append({Command::Line, place(to), {}, {}});
		else output.append({Command::Cubic, place(to), place(control1), place(control2)});
		last = to; drawn = true;
	}
	if (closed && !first) output.append({Command::Close, {}, {}, {}});
	return drawn;
}

// The first result is the shape itself; arrowheads follow as filled paths in
// native paint order. Values are read, never refreshed or written back.
bool fixedNativePaths(const ScribusDoc& document, const PageItem* item, QVector<EpubExport::FixedPath>& output, QString& problem)
{
	const auto fail = [&](const QString& detail) { problem = detail; return false; };
	const bool open = fixedNativeOpenShape(item);
	EpubExport::FixedPath shape;
	if (item->isLine())
	{
		if (!artworkNumber(item->width()) || item->width() <= 0) return fail(QStringLiteral("The line has no finite positive length."));
		shape.segments = {{EpubExport::FixedPathCommand::Move, QPointF(0, 0), {}, {}}, {EpubExport::FixedPathCommand::Line, QPointF(item->width(), 0), {}, {}}};
	}
	else if (!fixedNativeContours(item->PoLine, !open, shape.segments))
		return fail(QStringLiteral("The shape path is empty, incomplete, non-finite or exceeds 8192 points."));
	shape.evenOdd = item->fillRule;
	shape.fillOpacity = 1 - item->fillTransparency(); shape.strokeOpacity = 1 - item->lineTransparency();
	for (double opacity : {shape.fillOpacity, shape.strokeOpacity})
		if (!std::isfinite(opacity) || opacity < 0 || opacity > 1) return fail(QStringLiteral("The shape opacity must be 0–100 percent."));
	if (!item->isLine() && !fixedNativeColor(document, item->fillColor(), item->fillShade(), shape.fill))
		return fail(QStringLiteral("The shape fill colour cannot be resolved safely."));
	if (item->isLine() || item->fillColor() == CommonStrings::None) shape.fill = QStringLiteral("none");

	const auto stroke = [&](const QString& name, double shade, double width, int style, int cap, int join, const QVector<double>& custom, double offset, QVector<EpubExport::FixedStroke>& strokes) {
		if (name == CommonStrings::None) return true;
		if (!artworkNumber(width, 1000) || width < 0) return fail(QStringLiteral("A shape border needs a finite width of 0–1000 points."));
		if (width == 0)
			// EPUB export already treats zero-width closed borders as no border.
			// An open line has no other paint, so do not lose it silently.
			return open ? fail(QStringLiteral("A zero-width hairline depends on the output device. Give this line a positive width before fixed-layout export.")) : true;
		EpubExport::FixedStroke pen;
		if (!fixedNativeColor(document, name, shade, pen.color)) return fail(QStringLiteral("A shape border colour cannot be resolved safely."));
		pen.width = width;
		pen.cap = cap == Qt::RoundCap ? 1 : cap == Qt::SquareCap ? 2 : 0;
		pen.join = join == Qt::RoundJoin ? 1 : join == Qt::BevelJoin ? 2 : 0;
		if (custom.isEmpty())
		{
			if (style <= Qt::NoPen) return fail(QStringLiteral("A shape border has an invalid line style."));
			getDashArray(style, width, pen.dashes);
		}
		else { pen.dashes = custom; pen.dashOffset = offset; }
		double total = 0;
		for (double dash : std::as_const(pen.dashes)) { if (!artworkNumber(dash, 100000) || dash < 0) return fail(QStringLiteral("A shape border has invalid dash lengths.")); total += dash; }
		if (pen.dashes.size() > 64 || (!pen.dashes.isEmpty() && total <= 0) || !artworkNumber(pen.dashOffset)) return fail(QStringLiteral("A shape border has invalid or more than 64 dash lengths."));
		strokes.append(pen);
		return true;
	};
	const MultiLine* compound = nullptr;
	if (!item->customLineStyle().isEmpty())
	{
		const auto found = document.docLineStyles.constFind(item->customLineStyle());
		if (found == document.docLineStyles.cend() || found->isEmpty() || found->size() > 32) return fail(QStringLiteral("The named line style is missing, empty or has more than 32 lines."));
		compound = &found.value();
		for (int index = compound->size() - 1; index >= 0; --index)
		{
			const auto& line = compound->at(index);
			if (!stroke(line.Color, line.Shade, line.Width, line.Dash, line.LineEnd, line.LineJoin, {}, 0, shape.strokes)) return false;
		}
	}
	else if (!stroke(item->lineColor(), item->lineShade(), item->lineWidth(), item->lineStyle(), item->lineEnd(), item->lineJoin(), item->dashes(), item->dashOffset(), shape.strokes)) return false;
	output.append(shape);

	if (!item->isLine() && !item->isPolyLine()) return true;
	const auto arrow = [&](int index, double scale, QTransform placed) {
		if (index == 0) return true;
		// The accessor is not const, but this only reads the value.
		const auto& styles = const_cast<ScribusDoc&>(document).arrowStyles();
		if (index < 0 || index > styles.size() || !artworkNumber(scale, 100000) || scale <= 0) return fail(QStringLiteral("An arrowhead is missing or has an invalid scale."));
		double width = compound ? compound->last().Width : item->lineWidth();
		if (!artworkNumber(width, 1000) || width < 0) return fail(QStringLiteral("An arrowhead has an invalid line width."));
		if (width == 0) width = 1;
		placed.scale(scale / 100 * width, scale / 100 * width);
		FPointArray points = styles.at(index - 1).points.copy();
		for (int point = 0; point < points.size(); ++point) if (!points.isMarker(point))
		{
			const auto mapped = placed.map(QPointF(points.point(point).x(), points.point(point).y()));
			points.setPoint(point, mapped.x(), mapped.y());
		}
		EpubExport::FixedPath head;
		if (!fixedNativeContours(points, true, head.segments)) return fail(QStringLiteral("An arrowhead path is empty or invalid."));
		head.evenOdd = item->fillRule; head.strokeOpacity = shape.strokeOpacity;
		// Compound arrowheads keep the painter's item fill opacity natively.
		head.fillOpacity = compound ? shape.fillOpacity : shape.strokeOpacity;
		const auto& name = compound ? compound->first().Color : item->lineColor();
		if (name != CommonStrings::None && !fixedNativeColor(document, name, compound ? compound->first().Shade : item->lineShade(), head.fill)) return fail(QStringLiteral("An arrowhead colour cannot be resolved safely."));
		if (compound)
			for (int line = compound->size() - 1; line > 0; --line)
				if (!stroke(compound->at(line).Color, compound->at(line).Shade, compound->at(line).Width, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin, {}, 0, head.strokes)) return false;
		if (head.fill != QLatin1String("none") || !head.strokes.isEmpty()) output.append(head);
		return true;
	};
	const auto at = [](const QPointF& origin, double angle) { QTransform value; value.translate(origin.x(), origin.y()); value.rotate(angle); return value; };
	if (item->isLine())
	{
		auto mirrored = QTransform(); mirrored.scale(-1, 1);
		return arrow(item->startArrowIndex(), item->startArrowScale(), mirrored) && arrow(item->endArrowIndex(), item->endArrowScale(), at(QPointF(item->width(), 0), 0));
	}
	// Point each head along the first differing control or end point, as the
	// native painter does; a shape without direction has no arrowhead.
	const auto& points = item->PoLine;
	const auto direction = [](const FPoint& tip, const FPoint& other) { return std::atan2(tip.y() - other.y(), tip.x() - other.x()) * 180 / std::acos(-1.0); };
	const FPoint begin = points.point(0), end = points.point(points.size() - 2);
	for (int index = 1; index < points.size(); index += 2)
		if (points.point(index).x() != begin.x() || points.point(index).y() != begin.y())
		{ if (!arrow(item->startArrowIndex(), item->startArrowScale(), at(QPointF(begin.x(), begin.y()), direction(begin, points.point(index))))) return false; break; }
	for (int index = points.size() - 1; index > 0; index -= 2)
		if (points.point(index).x() != end.x() || points.point(index).y() != end.y())
		{ if (!arrow(item->endArrowIndex(), item->endArrowScale(), at(QPointF(end.x(), end.y()), direction(end, points.point(index))))) return false; break; }
	return true;
}

// Paint extent for page-crossing checks: control points enclose every curve.
QRectF fixedNativePathExtent(const QVector<EpubExport::FixedPath>& paths)
{
	QPolygonF points; double reach = 0.01;
	for (const auto& path : paths)
	{
		for (const auto& stroke : path.strokes) reach = std::max(reach, stroke.width / 2);
		for (const auto& segment : path.segments)
		{
			if (segment.command == EpubExport::FixedPathCommand::Close) continue;
			points.append(segment.end);
			if (segment.command == EpubExport::FixedPathCommand::Cubic) { points.append(segment.control1); points.append(segment.control2); }
		}
	}
	return points.boundingRect().adjusted(-reach, -reach, reach, reach);
}

// A frame-wide PDF annotation is not a selected-text link or an EPUB script.
// Map only visible standalone text and the already-supported safe destinations.
// Never invent a hotspot, execute an action or contact an external target.
QString fixedNativeTextLink(const ScribusDoc& doc,const PageItem* item,EpubExport::FixedLink& link)
{
	link={};if(!item||!item->isAnnotation())return {};
	const auto fail=[](){return QStringLiteral("Native links require standalone visible text with no inline content,fields,scripts,extra actions,icons,PDF visibility flags or visible annotation/frame border. Use HTTP(S),simple mailto,or an existing physical page's top-left destination at default zoom. Other link ranges,hotspots and coordinate targets need separate mapping.");};
	if(item->doc()!=&doc||!item->isTextFrame()||item->isInChain()||item->asTextFrame()->isTableCellTextFrame()||item->itemText.length()>1024*1024||item->itemText.plainText().trimmed().isEmpty())return fail();
	const auto* root=item;QSet<const PageItem*> ancestors;
	while(root->Parent){if(ancestors.contains(root)||ancestors.size()>=16)return fail();ancestors.insert(root);root=root->Parent;}
	if(root->isEmbedded||(!doc.DocItems.contains(const_cast<PageItem*>(root))&&!doc.MasterItems.contains(const_cast<PageItem*>(root))))return fail();
	for(int p=0;p<item->itemText.length();++p)if(item->itemText.hasObject(p)||item->itemText.hasMark(p)||item->itemText.text(p)==SpecialChars::PAGENUMBER||item->itemText.text(p)==SpecialChars::PAGECOUNT)return fail();
	const auto& a=item->annotation();
	if(a.Type()!=Annotation::Link||a.AAact()||a.UseIcons()||a.Flag()!=0||a.Vis()!=0||a.borderWidth()<0||
		(a.borderWidth()>0&&a.borderColor()!=CommonStrings::None)||(item->lineWidth()>0&&item->lineColor()!=CommonStrings::None))return fail();
	for(const auto& action:{a.E_act(),a.X_act(),a.D_act(),a.Fo_act(),a.Bl_act(),a.K_act(),a.F_act(),a.V_act(),a.C_act()})if(!action.isEmpty())return fail();
	if(a.ActionType()==Annotation::Action_URI){if(!a.Action().isEmpty()||!EpubExport::validExternalLink(a.Extern()))return fail();link.external=a.Extern();return {};}
	if(a.ActionType()!=Annotation::Action_GoTo||!a.Extern().isEmpty()||a.Ziel()<0||a.Ziel()>=doc.DocPages.size()||!doc.DocPages[a.Ziel()]||a.Action().size()>256)return fail();
	for(const auto ch:a.Action())if(ch.unicode()<0x20||ch.unicode()==0x7f)return fail();
	const auto coordinates=a.Action().split(QLatin1Char(' '),Qt::SkipEmptyParts);if(coordinates.size()!=3)return fail();
	bool xOk=false,yOk=false,zoomOk=false;const double x=coordinates[0].toDouble(&xOk),y=coordinates[1].toDouble(&yOk),zoom=coordinates[2].toDouble(&zoomOk);
	const double targetHeight=doc.DocPages[a.Ziel()]->height();
	// Annota::SetValues stores x, page-height-y, 0. Permit only page top;
	// 0.001pt accommodates its existing six-significant-digit serialization.
	if(!xOk||!yOk||!zoomOk||!std::isfinite(x)||!std::isfinite(y)||!std::isfinite(zoom)||!std::isfinite(targetHeight)||targetHeight<=0||x!=0||zoom!=0||std::abs(y-targetHeight)>0.001)return fail();
	link.page=a.Ziel();return {};
}

// Every mutable native object below belongs to this export-only document.
// Never use PageItem's ordinary conversion constructor on a source document:
// it shares story selection and registers a new identity in its owner's state.
class FixedMasterSnapshotDoc final : public ScribusDoc
{
public:
	explicit FixedMasterSnapshotDoc(const ScribusDoc& source):ScribusDoc(ResourceOwnership::ExportSnapshot)
	{
		m_docPrefsData=source.prefsData();m_docPrefsData.docSetupPrefs.AutoSave=false;
		setLoading(true);setGUI(false,nullptr,nullptr);setNotesChanged(false);
		redefineCharStyles(source.charStyles(),true);
		redefineStyles(source.paragraphStyles(),true);
		redefineTableStyles(source.tableStyles(),true);
		redefineCellStyles(source.cellStyles(),true);
		PageColors=source.PageColors;PageColors.setDocument(this);Layers=source.Layers;
		docLineStyles=source.docLineStyles;
		for(const auto* page:source.DocPages){auto* copy=new ScPage(page->xOffset(),page->yOffset(),page->width(),page->height());copy->setDocument(this);copy->setPageNr(DocPages.size());copy->Margins=page->Margins;copy->LeftPg=page->LeftPg;copy->setMasterPageName(page->masterPageName());DocPages.append(copy);}
		for(const auto* page:source.MasterPages){auto* copy=new ScPage(page->xOffset(),page->yOffset(),page->width(),page->height());copy->setDocument(this);copy->setPageNr(MasterPages.size());copy->setPageName(page->pageName());copy->Margins=page->Margins;copy->LeftPg=page->LeftPg;MasterPages.append(copy);}
		MasterNames=source.MasterNames;
		if(!DocPages.isEmpty())setCurrentPage(DocPages[0]);
	}
};

class FixedMasterSnapshot
{
public:
	FixedMasterSnapshotDoc document;
	QHash<const PageItem*,PageItem*> copies;
	QHash<const PageItem*,const PageItem*> originals;
	QHash<const PageItem*,const PageItem*> owningRoots;
	QString problem;
	const PageItem* problemRoot=nullptr;
	const ScribusDoc& source;
	int page;
	QSet<const PageItem*> visiting;
	int nodes=0;
	qint64 copiedTextUnits=0;
	qint64 expandedTextUnits=0;
	QSet<PageItem*> tableOwnedCells;

	FixedMasterSnapshot(const ScribusDoc& doc,int targetPage):document(doc),source(doc),page(targetPage){}
	~FixedMasterSnapshot()
	{
		// Group children are non-owning native list entries. Destroy every
		// isolated clone while its document/style contexts are still alive,
		// including partially built graphs on an early preflight failure.
		document.MasterItems.clear();document.DocItems.clear();document.FrameItems.clear();
		for(auto* item:copies)if(!tableOwnedCells.contains(item)){item->imageIsAvailable=false;item->Pfile.clear();delete item;}
	}
	PageItem* clone(const PageItem* item,int depth=0,bool flowOnly=false,PageItem* prepared=nullptr)
	{
		if(!item||depth>16||++nodes>100000||visiting.contains(item)){problem=QStringLiteral("A master snapshot has missing,cyclic or excessive objects.");return nullptr;}
		if(copies.contains(item))return copies.value(item);
		EpubExport::FixedLink link;problem=fixedNativeTextLink(source,item,link);if(!problem.isEmpty())return nullptr;
		// A straight line or horizontal polyline legitimately has no height.
		const bool openShape=fixedNativeOpenShape(item);
		if((!item->isTable()&&!item->isTextFrame()&&!item->isGroup()&&!item->isImageFrame()&&!fixedNativeShape(item))||item->isNoteFrame()||
			item->PoLine.size()>8192||item->itemText.length()>1024*1024||!artworkNumber(item->width())||!artworkNumber(item->height())||item->width()<0||item->height()<0||(!openShape&&(item->width()<=0||item->height()<=0))||!artworkNumber(item->rotation())||!artworkNumber(item->gXpos,10000000)||!artworkNumber(item->gYpos,10000000)||
			(item->isGroup()&&(!artworkNumber(item->groupWidth)||!artworkNumber(item->groupHeight)||item->groupWidth<=0||item->groupHeight<=0)))
		{problem=QStringLiteral("A master snapshot contains unsupported or excessive native geometry/text.");return nullptr;}
		if (!flowOnly && item->isTextFrame()) { problem = fixedNativeDropCapError(*item); if (!problem.isEmpty()) return nullptr; }
		copiedTextUnits+=item->itemText.length();
		if(copiedTextUnits>16*1024*1024){problem=QStringLiteral("Master snapshot stories exceed the bounded copy budget.");return nullptr;}
		visiting.insert(item);const auto restore=qScopeGuard([&](){visiting.remove(item);});
		PageItem* copy=prepared?prepared:
			item->isTable()&&!flowOnly?static_cast<PageItem*>(PageItem_Table::createExportSnapshot(*item->asTable(),&document,true)):
			item->isTextFrame()?static_cast<PageItem*>(new PageItem_TextFrame(*item,&document)):
			item->isGroup()?static_cast<PageItem*>(new PageItem_Group(*item,&document)):
			item->isImageFrame()?static_cast<PageItem*>(new PageItem_ImageFrame(*item,&document)):
			item->isLine()?static_cast<PageItem*>(new PageItem_Line(*item,&document)):
			// Spirals share polyline wrap bounds. Other closed shapes keep their
			// exact stored path as a polygon instead of recalculating it.
			openShape?static_cast<PageItem*>(new PageItem_PolyLine(*item,&document)):static_cast<PageItem*>(new PageItem_Polygon(*item,&document));
		if(!copy){problem=QStringLiteral("A master table has invalid,shared,linked or excessive cells/grid/text.");return nullptr;}
		copies.insert(item,copy);originals.insert(copy,item);
		owningRoots.insert(item,problemRoot);
		// QObject owns even partially built clones; successful graph roots are
		// additionally registered in native lists for layout and normal teardown.
		copy->OwnPage=page;copy->savedOwnPage=item->OwnPage;
		// Non-printing obstacles contribute geometry, not hidden story content.
		// Do not resolve their marks, inline resources or child paint graphs.
		if(flowOnly){copy->itemText.clear();return copy;}
		if(const auto* table=item->asTable())
		{
			auto* target=copy->asTable();
			for(int r=0;r<table->rows();++r)for(int c=0;c<table->columns();++c)
			{
				const auto cell=table->cellAt(r,c);if(cell.row()!=r||cell.column()!=c)continue;
				auto* frame=cell.textFrame();auto* targetFrame=target->cellAt(r,c).textFrame();tableOwnedCells.insert(targetFrame);
				if(source.DocItems.contains(frame)||source.MasterItems.contains(frame)||source.FrameItems.values().contains(frame))
				{problem=QStringLiteral("A master cell also has top-level or inline ownership.");return nullptr;}
				if(!clone(frame,depth+1,false,targetFrame))return nullptr;
			}
		}
		for(const auto* child:item->groupItemList){if(!child||child->Parent!=item){problem=QStringLiteral("A master group has inconsistent ownership.");return nullptr;}auto* cloned=clone(child,depth+1,!child->printEnabled()&&child->textFlowAroundObject());if(!cloned)return nullptr;cloned->Parent=copy;copy->groupItemList.append(cloned);}
		for(int pos=0;pos<copy->itemText.length();++pos)
		{
			if(item->itemText.text(pos)==SpecialChars::OBJECT&&!item->itemText.hasMark(pos)&&!item->itemText.hasObject(pos)){problem=QStringLiteral("A master story has a missing inline-object reference.");return nullptr;}
			if(copy->itemText.hasMark(pos))
			{
				const auto* original=item->itemText.mark(pos);
				if(!original||!original->isType(MARKVariableTextType)){problem=QStringLiteral("Only variable-text master marks have a verified per-page expansion; notes/references/index/list marks need separate mapping.");return nullptr;}
				QString value=original->getString();
				if(!original->getVariableId().isEmpty()&&!DynamicVariableResolver::resolveForPage(&source,original->getVariableId(),page,value,problem))return nullptr;
				if(value.size()>4096||(!value.isEmpty()&&!validAltText(value))||value.contains(QRegularExpression(QStringLiteral("[\\t\\r\\n\\x{2028}\\x{2029}]")))){problem=QStringLiteral("A master variable expands to invalid,overlong or multiline text.");return nullptr;}
				expandedTextUnits+=value.size();if(expandedTextUnits>16*1024*1024){problem=QStringLiteral("Master variable expansions exceed the bounded text budget.");return nullptr;}
				auto* mark=document.newMark();MarkData data;data.text=value;mark->setValues(original->label,page,MARKVariableTextType,data);copy->itemText.replaceMark(pos,mark);
			}
			// Destination hasObject() cannot resolve this identity until its
			// FrameItems entry exists. Discover references in the source story.
			if(item->itemText.hasObject(pos))
			{
				if(prepared){problem=QStringLiteral("Master table cell objects require separate fixed-layout mapping.");return nullptr;}
				const int id=item->itemText.object(pos).getInlineCharID();const auto* object=source.FrameItems.value(id,nullptr);
				if(source.DocItems.contains(const_cast<PageItem*>(object))||source.MasterItems.contains(const_cast<PageItem*>(object))){problem=QStringLiteral("A master anchor also has top-level ownership.");return nullptr;}
				if(document.FrameItems.key(copies.value(object,nullptr),id)!=id){problem=QStringLiteral("A master anchor has duplicate inline identities.");return nullptr;}
				auto* cloned=clone(object,depth+1);if(!cloned)return nullptr;document.FrameItems.insert(id,cloned);
			}
			const auto& paragraph=copy->itemText.paragraphStyle(pos);
			if(paragraph.hasBullet()||paragraph.hasNum()){problem=QStringLiteral("Generated lists require additional fixed-layout master typography mapping.");return nullptr;}
		}
		return copy;
	}
	bool prepare(const QList<PageItem*>& roots,const ScPage* master)
	{
		for(auto* root:roots){problemRoot=root;const auto* layer=source.Layers.layerByID(root->m_layerID);if(!layer){problem=QStringLiteral("A master flow object has no layer.");return false;}auto* copy=clone(root,0,!root->printEnabled()||!layer->isPrintable);if(!copy)return false;document.MasterItems.append(copy);}
		bool pageFlow=false;
		for(auto it=copies.cbegin();it!=copies.cend();++it)if(it.key()->textFlowAroundObject())
		{
			pageFlow=true;problemRoot=owningRoots.value(it.key());const auto* item=it.key();
			const auto validPath=[](const FPointArray& path){if(path.size()>8192||path.size()%4!=0)return false;for(int n=0;n<path.size();++n)if(!path.isMarker(n)&&(!artworkNumber(path.point(n).x())||!artworkNumber(path.point(n).y())))return false;return true;};
			bool validStroke=true;if(!item->NamedLStyle.isEmpty()){const auto style=source.docLineStyles.constFind(item->NamedLStyle);validStroke=style!=source.docLineStyles.cend()&&!style->isEmpty()&&style->size()<=32;if(validStroke)for(const auto& line:*style)validStroke&=artworkNumber(line.Width,1000)&&line.Width>=0;}
			bool validClip=item->Clip.size()<=8192;for(const auto& point:item->Clip)validClip&=artworkNumber(point.x())&&artworkNumber(point.y());
			if(!validPath(item->PoLine)||!validPath(item->ContourLine)||!validPath(item->imageClip)||!validClip||!artworkNumber(item->rotation())||!artworkNumber(item->xPos(),10000000)||!artworkNumber(item->yPos(),10000000)||!artworkNumber(item->lineWidth(),1000)||!validStroke)
			{problem=QStringLiteral("A master wrap obstacle has invalid,excessive or unsupported interaction geometry.");return false;}
		}
		// Validate the complete source topology before installing any links.
		// Cross-master, omitted, cyclic or divergent stories must not be joined.
		QSet<const PageItem*> linked;
		QList<const PageItem*> heads;
		for(auto it=copies.cbegin();it!=copies.cend();++it)
		{
			const auto* original=it.key();if(!original->isInChain())continue;
			problemRoot=owningRoots.value(original);
			const auto* before=original->prevInChain();const auto* after=original->nextInChain();
			if(!original->isTextFrame() || (before&&(!copies.contains(before)||before->nextInChain()!=original)) ||
				(after&&(!copies.contains(after)||after->prevInChain()!=original)) ||
				!original->printEnabled() || !source.Layers.layerByID(original->m_layerID) || !source.Layers.layerByID(original->m_layerID)->isPrintable)
			{problem=QStringLiteral("A master chain has missing,non-printing or inconsistent members.");return false;}
			if(!before)heads.append(original);
		}
		for(const auto* head:heads)
		{
			problemRoot=owningRoots.value(head);
			const auto sameStory=[&](const PageItem* frame){
				const auto& a=head->itemText;const auto& b=frame->itemText;
				if(a.length()!=b.length()||!a.defaultStyle().equiv(b.defaultStyle()))return false;
				for(int pos=0;pos<a.length();++pos){
					if(a.text(pos)!=b.text(pos)||!a.charStyle(pos).equiv(b.charStyle(pos))||!a.paragraphStyle(pos).equiv(b.paragraphStyle(pos))||a.hasMark(pos)!=b.hasMark(pos)||a.hasObject(pos)!=b.hasObject(pos))return false;
					if(a.hasMark(pos)&&a.mark(pos)!=b.mark(pos))return false;
					if(a.hasObject(pos)&&a.object(pos).getInlineCharID()!=b.object(pos).getInlineCharID())return false;
				}
				return true;
			};
			for(const PageItem* frame=head;frame;frame=frame->nextInChain())
			{
				if(linked.contains(frame)||frame->OnMasterPage!=head->OnMasterPage||!sameStory(frame))
				{problem=QStringLiteral("A master chain is cyclic,cross-master or has divergent story data.");return false;}
				linked.insert(frame);
			}
			for(const PageItem* frame=head;frame->nextInChain();frame=frame->nextInChain())
				if(!copies.value(frame)->linkExportSnapshot(copies.value(frame->nextInChain())))
				{problem=QStringLiteral("A master snapshot chain could not be assembled safely.");return false;}
		}
		for(auto it=copies.cbegin();it!=copies.cend();++it)if(it.key()->isInChain()&&!linked.contains(it.key()))
		{problemRoot=owningRoots.value(it.key());problem=QStringLiteral("A master chain has no acyclic story head.");return false;}
		// Materialize the complete master instance as an isolated normal-page
		// flow graph. This reuses native sibling/layer/contour/clip exclusion and
		// avoids template offsets being applied twice to simultaneously posed
		// chain members. Nothing is added to or moved in the source document.
		if(pageFlow){document.DocItems=document.MasterItems;for(auto* copy:copies)copy->OnMasterPage.clear();}
		// A chain can span several roots. Pose every member on the same physical
		// page before flowing it; never let its tail use template-page geometry.
		QHash<PageItem*,QPointF> positions;
		if(!linked.isEmpty()||pageFlow)for(auto* root:roots){auto* copy=copies.value(root);positions.insert(copy,{copy->xPos(),copy->yPos()});if(!root->ChangedMasterItem)copy->setXYPos(copy->xPos()-master->xOffset()+source.DocPages[page]->xOffset(),copy->yPos()-master->yOffset()+source.DocPages[page]->yOffset(),true);}
		// Match native master painting: only the currently laid-out root moves;
		// other master roots retain template coordinates for native wrap tests.
		for(auto* root:roots)
		{
			auto* copy=copies.value(root);const QPointF original(copy->xPos(),copy->yPos());
			if(linked.isEmpty()&&!pageFlow&&!root->ChangedMasterItem)copy->setXYPos(original.x()-master->xOffset()+source.DocPages[page]->xOffset(),original.y()-master->yOffset()+source.DocPages[page]->yOffset(),true);
			QSet<PageItem*> laidOut;
			std::function<void(PageItem*,int)> layout=[&](PageItem* node,int depth)
			{
				if(!problem.isEmpty()||laidOut.contains(node))return;
				if(!node||depth>16){problem=QStringLiteral("A master layout graph exceeds the bounded traversal.");return;}
				laidOut.insert(node);
				for(auto* child:node->groupItemList)layout(child,depth+1);
				// Native owner layout measures an inline object's frame, but does
				// not lay out its table cells or grouped captions. Prepare these
				// isolated stories first, including anchors nested inside groups.
				for(int pos=0;pos<node->itemText.length();++pos)if(node->itemText.hasObject(pos))
					layout(node->itemText.object(pos).getPageItem(&document),depth+1);
				if(!problem.isEmpty())return;
				if(auto* table=node->asTable())table->layout();
				else if(auto* frame=node->asTextFrame())if(frame->invalid)frame->layout();
			};
			layout(copy,0);if(linked.isEmpty()&&!pageFlow)copy->setXYPos(original.x(),original.y(),true);
		}
		// Posing an anchored table can invalidate its linked cell after the
		// owner's layout. Settle only invalid isolated chain frames now that all
		// native parent geometry is final, without touching source caches.
		for(const auto* head:heads)for(const auto* frame=head;frame;frame=frame->nextInChain())if(copies.value(frame)->invalid)copies.value(frame)->layout();
		for(const auto* head:heads){int end=0;problemRoot=owningRoots.value(head);for(const auto* frame=head;frame;frame=frame->nextInChain()){const auto* copy=copies.value(frame);if(copy->invalid||copy->firstInFrame()!=end||copy->maxCharsInFrame()<end){problem=QStringLiteral("A master chain has an incomplete or overlapping native layout.");return false;}end=copy->maxCharsInFrame();}if(end!=head->itemText.length()){problem=QStringLiteral("A master chain has overset text; no incomplete story was exported.");return false;}}
		for(auto it=positions.cbegin();it!=positions.cend();++it)it.key()->setXYPos(it.value().x(),it.value().y(),true);
		if(pageFlow)for(auto it=copies.cbegin();it!=copies.cend();++it)it.value()->OnMasterPage=it.key()->OnMasterPage;
		return problem.isEmpty();
	}
};

// Reuse the actual native collapse/join traversal without painting, relaying
// out cells or touching table selection. Only this visitor's values mutate.
class FixedTableBorders final : public CollapsedTablePainter
{
public:
	struct Segment { TableBorder border; QPointF start,end,startOffset,endOffset; };
	explicit FixedTableBorders(const PageItem_Table* table):CollapsedTablePainter(const_cast<PageItem_Table*>(table)){}
	mutable QVector<Segment> segments;
	mutable bool excessive=false;
protected:
	void paintBorder(const TableBorder& border,const QPointF& start,const QPointF& end,
		const QPointF& startOffset,const QPointF& endOffset,ScPainter*) const override
	{
		if(segments.size()>=32768){excessive=true;return;}
		segments.append({border,start,end,startOffset,endOffset});
	}
};

// A matching CSS family/style is not proof that the embedded font is the
// face used for native layout. Check the bounded source file AND the live
// shaping face's SFNT tables; never change font files, permissions or layout.
class FixedNativeFontIdentity
{
public:
	explicit FixedNativeFontIdentity(const EpubExport::FixedLayoutBook& book):book(book){}
	const EpubExport::FixedLayoutBook& book;
	QHash<const void*,QString> checked;
	QSet<const void*> reported;
	qint64 comparedBytes=0;
	bool limitReported=false;
	QString check(const ScFace& face,bool& first)
	{
		first=false;
		const auto found=std::find_if(book.fonts.cbegin(),book.fonts.cend(),[&](const auto& asset){return asset.family==face.family()&&asset.bold==face.isBold()&&asset.italic==face.isItalic();});
		// The existing package validator handles absent font assets. Without
		// supplied snapshots, explicit reader substitution stays unchanged.
		if(found==book.fonts.cend())return {};
		const auto* native=static_cast<hb_font_t*>(face.hbFont());
		if(checked.contains(native)){first=!reported.contains(native);reported.insert(native);return checked.value(native);}
		if(checked.size()>=EpubFont::maxBookFonts){first=!limitReported;limitReported=true;return QStringLiteral("Native-font identity checking exceeded 32 faces. Split the publication or explicitly allow substitution and review it.");}
		first=true;reported.insert(native);
		const auto fail=[&](const QString& why){const auto message=QStringLiteral("Font '%1': %2 Use the exact native static font with embedding permission, or explicitly allow font substitution and review the output.").arg(face.scName(),why);checked.insert(native,message);return message;};
		const auto validation=EpubExport::fontValidationError(*found);
		if(!validation.isEmpty())return fail(validation);
		if(!native||face.faceIndex()>0)return fail(QStringLiteral("the live standalone native face cannot be verified."));
		QFile file(face.fontFilePath());
		if(!QFileInfo(file).isFile()||!file.open(QIODevice::ReadOnly)||file.size()<=0||file.size()>EpubFont::maxFontBytes)return fail(QStringLiteral("the native font source is unavailable or exceeds the 32 MiB bound."));
		const auto bytes=file.read(EpubFont::maxFontBytes+1);
		if(file.error()!=QFileDevice::NoError||bytes.size()!=file.size()||bytes.size()!=found->data.size()||
			QCryptographicHash::hash(bytes,QCryptographicHash::Sha256)!=QCryptographicHash::hash(found->data,QCryptographicHash::Sha256))return fail(QStringLiteral("the supplied snapshot differs from the native font file, despite its matching family/style."));
		if(bytes.size()>EpubFont::maxBookFontBytes-comparedBytes)return fail(QStringLiteral("the 128 MiB aggregate native-font verification budget was exceeded."));
		comparedBytes+=bytes.size();
		// fontValidationError validated this standalone SFNT directory. The
		// native table callback can refer to an older open face after an atomic
		// source replacement, so equal current file bytes alone are insufficient.
		const auto u16=[&](int n){return qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(bytes.constData()+n));};
		const auto u32=[&](int n){return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(bytes.constData()+n));};
		for(int index=0;index<u16(4);++index)
		{
			const int entry=12+index*16;const auto offset=u32(entry+8),length=u32(entry+12);
			if(length==0)continue;
			auto* table=hb_face_reference_table(hb_font_get_face(const_cast<hb_font_t*>(native)),u32(entry));
			unsigned size=0;const char* data=hb_blob_get_data(table,&size);
			const bool same=size==length&&data&&std::memcmp(data,bytes.constData()+offset,length)==0;
			hb_blob_destroy(table);
			if(!same)return fail(QStringLiteral("the live native shaping face differs from the supplied snapshot; refresh the source font and native layout."));
		}
		checked.insert(native,{});return {};
	}
};

// Transient source-flow references, never serialized as paint or empty text.
// A frame with no ink still calls its linked story at the authored position.
struct FixedReadingEvent { int stamp; const PageItem* call; };

class FixedNativeTextPainter final : public TextLayoutPainter
{
public:
	using ObjectDrawer = std::function<bool(const PageItem*, const QTransform&, QVector<EpubExport::FixedElement>&, QVector<FixedReadingEvent>&)>;
	using FontCheck = std::function<void(const ScFace&)>;
	FixedNativeTextPainter(const PageItem& item, const QTransform& transform, int& stacking, const QString& bookLanguage, ObjectDrawer drawer = {},const ScribusDoc* paintDocument=nullptr,FontCheck fonts={})
		: source(item), toPage(transform), z(stacking), publicationLanguage(bookLanguage), objectDrawer(std::move(drawer)), appearanceDocument(paintDocument?paintDocument:item.doc()),fontCheck(std::move(fonts))
	{
		problem = fixedNativeDropCapError(item);
		if (!problem.isEmpty()) return;
		int count = 0;
		std::function<void(const Box*,int)> visit = [&](const Box* box,int depth) {
			if (!box || depth > 256 || ++count > 1000000) { problem = QStringLiteral("Native text layout exceeds the bounded box traversal."); return; }
			if (box->type() == Box::T_Object)
			{
				const auto* object=static_cast<const ObjectBox*>(box)->object(); const int position=box->firstChar();
				if (!object || position<0 || position>=item.itemText.length() || !item.itemText.hasObject(position) || item.itemText.object(position).getPageItem(item.doc())!=object)
				{ problem=QStringLiteral("A cached anchored object is missing or no longer matches its story reference. Refresh native layout before exporting."); return; }
				objects.append({object,position});
			}
			if (box->type() == Box::T_Glyph && box->firstChar() == box->lastChar() && box->firstChar() >= 0 &&
				box->firstChar() < item.itemText.length() && item.itemText.text(box->firstChar()) == SpecialChars::TAB)
				expectedTabs.insert(box->firstChar());
			if (box->type() == Box::T_Glyph && box->firstChar() >= 0 && box->firstChar() < item.itemText.length() &&
				item.itemText.isBlockStart(box->firstChar()) && item.itemText.paragraphStyle(box->firstChar()).hasDropCap())
			{
				if (!static_cast<const GlyphBox*>(box)->glyphRun().hasFlag(ScLayout_DropCap)) { problem = QStringLiteral("A cached drop cap no longer matches its paragraph; refresh native layout before export."); return; }
				expectedCaps.insert(box->firstChar());
			}
			for (const auto* child : box->boxes()) { if (!problem.isEmpty()) return; visit(child,depth+1); }
		};
		if (item.textLayout.box()) visit(item.textLayout.box(),0);
	}
	const PageItem& source;
	QTransform toPage;
	int& z;
	QString publicationLanguage;
	QString problem;
	QVector<EpubExport::FixedElement> paint;
	ObjectDrawer objectDrawer;
	const ScribusDoc* appearanceDocument;
	FontCheck fontCheck;
	QHash<QString, QMap<QString, quint32>> featureCache;
	QSet<int> expectedTabs, paintedTabs;
	QSet<int> expectedCaps, paintedCaps;
	QVector<QPair<const PageItem*,int>> objects;
	int nextObject {0}, glyphStamp {-1};
	QVector<FixedReadingEvent> readingOrder;
	struct ObjectFragment { int position; QVector<EpubExport::FixedElement> elements; QVector<FixedReadingEvent> reading; };
	QVector<ObjectFragment> objectFragments;
	// Native layout widens or narrows spaces separately from letters and gives
	// suppressed line-end spaces no advance. Collect both per merged run.
	struct Spacing
	{
		double letterScale {0}, spaceScale {0}; // Horizontal glyph scale; zero until one is seen.
		double width {0}, natural {0}; // Laid-out and unscaled reader advances of counted spaces.
		double expected {0}; // Counted spaces at their own scale, without justification.
		double tail {0}; // Unscaled reader advance of suppressed final spaces.
		int count {0}, tailCount {0};
		void append(const Spacing& next)
		{
			if (letterScale == 0) letterScale = next.letterScale;
			if (spaceScale == 0) spaceScale = next.spaceScale;
			if (next.letterScale != 0 || next.count) { tail = 0; tailCount = 0; }
			width += next.width; natural += next.natural; expected += next.expected; count += next.count;
			tail += next.tail; tailCount += next.tailCount;
		}
		void apply(EpubExport::FixedText& run) const
		{
			if (run.advance <= 0) return;
			const double scale = letterScale > 0 ? letterScale : spaceScale;
			if (!std::isfinite(scale) || scale <= 0) return;
			// A run of only spaces is already described by its total advance.
			if (letterScale > 0 && count && (std::abs(width-expected) > 1e-6 || std::abs(letterScale-spaceScale) > 1e-9))
				run.wordSpacing = (width/scale-natural)/count;
			if (tailCount) run.trailingAdvance = std::max(0.0,scale*(tail+tailCount*run.wordSpacing));
		}
	};
	struct Fragment { int first, last, line, stamp; double left, right; EpubExport::FixedText text; QTransform matrix; bool dropCap {false}; QString nativeCasing; bool smallCaps {false}; Spacing spacing; };
	QVector<Fragment> fragments;

	void drawGlyph(const GlyphCluster& gc) override
	{
		const bool tab = gc.getText() == QString(SpecialChars::TAB);
		if (!problem.isEmpty()) return;
		if (gc.isEmpty())
		{
			if (gc.style().effects() & (ScStyle_AllCaps | ScStyle_SmallCaps))
				problem = QStringLiteral("An all-caps/small-caps glyph is missing from its native font. Resolve the missing glyph before fixed-layout export; source letters are never silently omitted.");
			return;
		}
		if (gc.isControlGlyphs() && !tab) return;
		if (tab)
		{
			if (gc.firstChar() != gc.lastChar() || !expectedTabs.contains(gc.firstChar()) || paintedTabs.contains(gc.firstChar()) ||
				!std::isfinite(gc.width()) || gc.width() <= 0)
			{ problem = QStringLiteral("A native tab has stale,duplicate or non-positive layout geometry. Refresh layout or adjust its stop before fixed-layout export."); return; }
			paintedTabs.insert(gc.firstChar());
		}
		const auto& style = gc.style();
		if (gc.hasFlag(ScLayout_SoftHyphenVisible) || gc.hasFlag(ScLayout_BulletNum) ||
			(style.effects() & (ScStyle_Outline | ScStyle_Shadowed)))
		{
			problem = QStringLiteral("This native text uses generated hyphen/list/tab-leader glyphs or unmapped font effects. Fixed-layout text needs additional mapping; no glyphs were flattened or discarded.");
			return;
		}
		EpubExport::FixedText text;
		const auto features = style.fontFeatures();
		if (!features.isEmpty())
		{
			if (!featureCache.contains(features))
			{
				if (features.size() > 2048 || featureCache.size() >= 256 || features.contains(QLatin1Char('[')) || features.contains(QLatin1Char(']')))
				{ problem = QStringLiteral("Native OpenType settings exceed the bounded per-run mapping or use character ranges. Use at most 32 global four-letter-or-digit tags per style."); return; }
				const auto entries = features.split(QLatin1Char(','));
				if (entries.size() > 32) { problem = QStringLiteral("Native OpenType settings exceed 32 overrides per style."); return; }
				QMap<QString, quint32> mapped;
				for (const auto& entry : entries)
				{
					const auto bytes = entry.trimmed().toUtf8(); hb_feature_t value;
					if (!hb_feature_from_string(bytes.constData(), bytes.size(), &value) ||
						value.start != HB_FEATURE_GLOBAL_START || value.end != HB_FEATURE_GLOBAL_END)
					{ problem = QStringLiteral("A native OpenType override is malformed or range-specific; it cannot be silently omitted from fixed-layout text."); return; }
					char tag[4]; hb_tag_to_string(value.tag, tag);
					const auto name = QString::fromLatin1(tag, 4);
					if (mapped.contains(name)) { problem = QStringLiteral("Repeated native OpenType tags need a single explicit value before fixed-layout export."); return; }
					mapped.insert(name, value.value);
				}
				if (!EpubExport::validFixedFontFeatures(mapped)) { problem = QStringLiteral("Native OpenType tags must be four ASCII letters/digits with values 0–65535 for fixed-layout export."); return; }
				featureCache.insert(features, mapped);
			}
			text.fontFeatures = featureCache.value(features);
		}
		text.text = gc.getText();
		if (text.text.isEmpty()) return;
		text.baseline = QPointF(x(), y());
		if (!extractTextAppearance(*appearanceDocument, style, text.appearance)) { problem = QStringLiteral("A native text colour/font cannot be resolved safely."); return; }
		if(fontCheck)fontCheck(style.font());
		text.appearance.size = fontSize() * gc.scaleV();
		if (text.appearance.smallCaps)
		{
			const int ratio = source.doc()->typographicPrefs().valueSmallCaps;
			if (ratio <= 0 || ratio > 100 || !std::isfinite(gc.scaleV()) || gc.scaleV() <= 0)
			{ problem = QStringLiteral("Native small-caps scaling must be 1–100 percent with positive finite glyph size before fixed-layout export."); return; }
			// Native small caps already use scaled uppercase glyphs. Preserve
			// their measured sizes and original text; a reader small-caps variant
			// would apply a second, potentially different synthesis/feature.
			text.appearance.smallCaps = false;
			text.appearance.allCaps = true;
		}
		// Native decoration primitives are captured below, not drawn twice by CSS.
		text.appearance.underline = false;
		text.appearance.strike = false;
		const auto& paragraph = source.itemText.paragraphStyle(gc.firstChar());
		text.direction = paragraph.direction() == ParagraphStyle::RTL ? EpubExport::TextDirection::Rtl : EpubExport::TextDirection::Ltr;
		if (gc.hasFlag(ScLayout_TabLeaders))
		{
			// Native fillInTabLeaders uses direct cmap glyphs at explicit offsets.
			// Keep the real TAB in the story and render only its generated marks
			// as decorative live punctuation, never as added reading-order text.
			const auto failLeader = [&] { problem = QStringLiteral("This tab-leader needs additional fixed-layout mapping. Use LTR dot,dash,underscore or middle-dot leaders with bounded native glyph geometry; no marks were flattened or discarded."); };
			if (!tab || text.direction != EpubExport::TextDirection::Ltr || gc.glyphs().isEmpty() || gc.glyphs().size() > 1024 ||
				!std::isfinite(gc.scaleH()) || gc.scaleH() <= 0 || !std::isfinite(gc.scaleV()) || gc.scaleV() <= 0)
			{ failLeader(); return; }
			const auto glyph = gc.glyphs().first().glyph;
			QSet<QChar> candidates;
			for (const auto& stop : paragraph.tabValues())
				if (!stop.tabFillChar.isNull() && style.font().char2CMap(stop.tabFillChar.unicode()) == glyph) candidates.insert(stop.tabFillChar);
			if (glyph == 0 || glyph >= ScFace::CONTROL_GLYPHS || candidates.size() != 1 ||
				!QStringLiteral(".-_\u00b7").contains(*candidates.cbegin()))
			{ failLeader(); return; }
			EpubExport::FixedTabLeader leader;
			leader.character = QString(*candidates.cbegin());
			leader.glyphAdvance = style.font().glyphWidth(glyph, fontSize()) * gc.scaleH();
			if (!std::isfinite(leader.glyphAdvance) || leader.glyphAdvance <= 0) { failLeader(); return; }
			double pen = 0, previous = -1;
			for (const auto& mark : gc.glyphs())
			{
				const auto offset = QPointF(pen + mark.xoffset, mark.yoffset);
				if (mark.glyph != glyph || mark.scaleH != gc.scaleH() || mark.scaleV != gc.scaleV() ||
					!std::isfinite(mark.xadvance) || mark.xadvance < 0 || !std::isfinite(offset.x()) || !std::isfinite(offset.y()) ||
					offset.x() < 0 || offset.x() >= gc.width() || offset.x() <= previous)
				{ failLeader(); return; }
				leader.offsets.append(offset); previous = offset.x(); pen += mark.xadvance * gc.scaleH();
			}
			text.tabLeader = leader;
		}
		const auto language = extractTextLanguage(style, &paragraph.charStyle());
		if (!language) { problem = QStringLiteral("A native text language is invalid."); return; }
		text.language = *language;
		if (text.appearance.allCaps)
		{
			// Shaping exposes uppercase glyph text. Keep the authored characters
			// in SVG and let text-transform provide their visual casing instead.
			// Keep a one-to-one mapping: printable ASCII or precomposed BMP
			// Latin/Greek/Cyrillic letters. Combining sequences, other scripts
			// and expansions require their own source/cluster mapping.
			const int first = gc.firstChar(), last = gc.lastChar();
			if (first < 0 || last < first || last >= source.itemText.length())
			{ problem = QStringLiteral("An all-caps run has an invalid native source range."); return; }
			const auto original = source.itemText.text(first, last-first+1);
			const auto effectiveLanguage = text.language.isEmpty() ? publicationLanguage : text.language;
			bool direct = true;
			for (int pos = first; pos <= last; ++pos)
			{
				const auto ch = source.itemText.text(pos);
				const bool ascii = ch.unicode() >= 0x20 && ch.unicode() <= 0x7e;
				const bool letter = ch.isLetter() && (ch.script() == QChar::Script_Latin ||
					ch.script() == QChar::Script_Greek || ch.script() == QChar::Script_Cyrillic);
				if (source.itemText.hasExpansionPoint(pos) || source.itemText.hasMark(pos) || (!ascii && !letter)) direct = false;
			}
			if (!direct || !EpubExport::validTextLanguage(effectiveLanguage) || effectiveLanguage.isEmpty() ||
				original.normalized(QString::NormalizationForm_C) != original ||
				original.size() != gc.getText().size() || QLocale(effectiveLanguage).toUpper(original) != gc.getText())
			{ problem = QStringLiteral("This all-caps run needs additional source/language mapping. Use one-to-one printable ASCII or precomposed Latin,Greek,Cyrillic letters whose EPUB language reproduces native casing; original characters are never silently replaced."); return; }
			text.text = original;
		}
		const bool dropCap = gc.hasFlag(ScLayout_DropCap);
		double left = x(), right = x()+gc.width();
		if (dropCap)
		{
			if (!expectedCaps.contains(gc.firstChar()) || paintedCaps.contains(gc.firstChar()) || gc.firstChar() != gc.lastChar() ||
				gc.getText() != QString(source.itemText.text(gc.firstChar())) || gc.glyphs().size() != 1 ||
				gc.glyphs().first().glyph == 0 || gc.glyphs().first().glyph != style.font().char2CMap(gc.getText().at(0).unicode()) ||
				!std::isfinite(gc.scaleH()) || gc.scaleH() <= 0 || !std::isfinite(gc.scaleV()) || gc.scaleV() <= 0)
			{ problem = QStringLiteral("A drop cap has stale,duplicate,transformed or multi-glyph native text; fixed export refuses to invent its glyph mapping."); return; }
			const auto& glyph = gc.glyphs().first();
			// extraWidth reserves the paragraph gap/tracking, not painted ink.
			// Stretch only the glyph's own native advance, never that gap.
			text.appearance.tracking = 0;
			left += glyph.xoffset;
			right = left + style.font().glyphWidth(glyph.glyph, fontSize())*gc.scaleH();
			text.baseline.setY(y()+glyph.yoffset);
			if (!std::isfinite(left) || !std::isfinite(right) || right <= left || !std::isfinite(text.baseline.y()))
			{ problem = QStringLiteral("A drop cap has non-positive or non-finite native glyph geometry."); return; }
			paintedCaps.insert(gc.firstChar());
		}
		const int line = source.textLayout.startOfLine(gc.firstChar());
		const bool expanded=gc.firstChar()==gc.lastChar()&&source.itemText.hasExpansionPoint(gc.firstChar());
		const bool continuing = !dropCap && !tab && glyphStamp >= 0 && !fragments.isEmpty() && !fragments.last().dropCap && fragments.last().text.text != QString(SpecialChars::TAB) && (fragments.last().last+1 == gc.firstChar() || (expanded&&fragments.last().last==gc.lastChar())) &&
			fragments.last().line == line && fragments.last().matrix == matrix() && fragments.last().text.baseline.y() == text.baseline.y() &&
			fragments.last().text.appearance == text.appearance && fragments.last().text.language == text.language && fragments.last().text.direction == text.direction && fragments.last().text.fontFeatures == text.fontFeatures;
		if (!continuing) glyphStamp = z++;
		Spacing spacing;
		if (!dropCap && !tab)
		{
			if (text.text == QString(SpecialChars::BLANK) || text.text == QString(SpecialChars::NBSPACE))
			{
				const double tracking = text.appearance.tracking*text.appearance.size;
				double natural = 0;
				for (const auto& glyph : gc.glyphs()) natural += glyph.xadvance;
				if (gc.hasFlag(ScLayout_SuppressSpace))
				{
					for (const auto& glyph : gc.glyphs()) natural += style.font().glyphWidth(glyph.glyph, fontSize());
					spacing.tail = natural+tracking; spacing.tailCount = 1;
				}
				else
				{
					// Word tracking changes the native space glyph itself, but a
					// reader starts from the unmodified font advance.
					if (gc.hasFlag(ScLayout_ExpandingSpace) && style.wordTracking() > 0) natural /= style.wordTracking();
					spacing.width = gc.width(); spacing.natural = natural+tracking;
					spacing.expected = natural*gc.scaleH()+tracking; spacing.count = 1;
				}
				spacing.spaceScale = gc.scaleH();
			}
			else
				spacing.letterScale = gc.scaleH();
		}
		fragments.append({gc.firstChar(), gc.lastChar(), line, glyphStamp, left, right, text, matrix(), dropCap, text.appearance.allCaps ? gc.getText() : QString(), bool(style.effects() & ScStyle_SmallCaps), spacing});
	}
	void drawGlyphOutline(const GlyphCluster&, bool) override { problem = QStringLiteral("Outlined text needs a live-text fixed-layout mapping; it is not converted to paths."); }
	void drawObject(PageItem* item) override
	{
		glyphStamp = -1;
		if (!objectDrawer || nextObject >= objects.size() || objects[nextObject].first != item)
		{ problem = QStringLiteral("The cached anchored-object sequence does not match native text layout."); return; }
		const int position = objects[nextObject++].second;
		QTransform local; local.translate(x(),y()); local.scale(scaleH(),scaleV()); local = matrix()*local; local.rotate(item->rotation());
		QVector<EpubExport::FixedElement> elements;
		QVector<FixedReadingEvent> reading;
		if (!objectDrawer(item,local*toPage,elements,reading)) { problem = QStringLiteral("An anchored object needs attention; see its located preflight finding."); return; }
		objectFragments.append({position,elements,reading});
		glyphStamp = -1;
	}
	void drawObjectDecoration(PageItem*) override {}
	void drawRect(const QRectF& rect) override
	{
		if (fillColor().color == CommonStrings::None || rect.isEmpty()) return;
		glyphStamp = -1;
		EpubExport::FixedRectangle rectangle;
		rectangle.appearance.width = rect.width(); rectangle.appearance.height = rect.height();
		if (!fixedNativeColor(*appearanceDocument, fillColor().color, fillColor().shade, rectangle.appearance.fill)) { problem = QStringLiteral("A native text background colour cannot be resolved."); return; }
		EpubExport::FixedElement element;
		element.key = QStringLiteral("paint-%1").arg(z);
		element.zOrder = z++;
		auto local = matrix(); local.translate(x() + rect.x(), y() + rect.y());
		element.transform = fixedNativeTransform(local * toPage);
		element.content = rectangle;
		paint.append(element);
	}
	void drawLine(const QPointF& start, const QPointF& end) override
	{
		if (strokeWidth() <= 0 || strokeColor().color == CommonStrings::None) return;
		if (std::abs(start.y() - end.y()) > 0.000001) { problem = QStringLiteral("A non-horizontal native text decoration needs additional mapping."); return; }
		const auto previous = fillColor(); setFillColor(strokeColor());
		drawRect(QRectF(x() + std::min(start.x(), end.x()) - x(), start.y() - strokeWidth() / 2, std::abs(end.x() - start.x()), strokeWidth()));
		setFillColor(previous);
	}
	QVector<EpubExport::FixedElement> result()
	{
		if (!problem.isEmpty()) return {};
		if (expectedTabs != paintedTabs) { problem = QStringLiteral("A cached native tab was not painted; fixed-layout export refuses to omit its logical whitespace."); return {}; }
		if (expectedCaps != paintedCaps) { problem = QStringLiteral("A cached drop cap was not painted; fixed-layout export refuses to omit its initial."); return {}; }
		if (nextObject != objects.size()) { problem = QStringLiteral("A cached anchored object was not rendered; export refuses to omit it."); return {}; }
		std::stable_sort(fragments.begin(), fragments.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
		QVector<Fragment> runs;
		for (const auto& part : std::as_const(fragments))
		{
			if (!runs.isEmpty())
			{
				auto& last = runs.last();
				const bool expansion=part.first==part.last&&last.last==part.first&&source.itemText.hasExpansionPoint(part.first);
				if (!last.dropCap && !part.dropCap && last.text.text != QString(SpecialChars::TAB) && part.text.text != QString(SpecialChars::TAB) && last.stamp == part.stamp && last.line == part.line && (last.last + 1 == part.first || expansion) && last.matrix == part.matrix &&
					last.text.baseline.y() == part.text.baseline.y() && last.text.appearance == part.text.appearance &&
					last.text.language == part.text.language && last.text.direction == part.text.direction && last.text.fontFeatures == part.text.fontFeatures)
				{
					last.text.text += part.text.text; last.last = part.last;
					last.nativeCasing += part.nativeCasing;
					last.smallCaps |= part.smallCaps;
					last.spacing.append(part.spacing);
					last.left = std::min(last.left, part.left); last.right = std::max(last.right, part.right);
					continue;
				}
			}
			if (!runs.isEmpty() && runs.last().last >= part.first && !(part.first==part.last&&runs.last().last==part.first&&source.itemText.hasExpansionPoint(part.first))) { problem = QStringLiteral("Native layout repeats a text range; export refuses duplicate live text."); return {}; }
			runs.append(part);
		}
		const auto original = source.itemText.text(0, source.itemText.length());
		QTextBoundaryFinder boundaries(QTextBoundaryFinder::Grapheme, original);
		for (int index = 1; index < runs.size(); ++index)
		{
			const auto& previous = runs[index-1]; const auto& current = runs[index];
			if (previous.line != current.line || previous.last + 1 != current.first) continue;
			boundaries.setPosition(current.first);
			const auto before = original.at(current.first-1), after = original.at(current.first);
			const auto joining = [](QChar ch) { return ch.script()==QChar::Script_Arabic || ch.isMark() || ch.unicode()==0x200c || ch.unicode()==0x200d; };
			if (!boundaries.isAtBoundary() || (joining(before) && joining(after)))
			{ problem = QStringLiteral("Native style changes divide a grapheme or joining word. This requires a styled fixed-layout shaping-run mapping, not separate broken glyphs."); return {}; }
		}
		struct Ordered { int position; QVector<EpubExport::FixedElement> elements; QVector<FixedReadingEvent> reading; };
		QVector<Ordered> ordered;
		QHash<int,int> continuousLines;
		for (const auto& run : std::as_const(runs))
			if (run.smallCaps && run.text.direction==EpubExport::TextDirection::Ltr && !run.dropCap && run.text.text != QString(SpecialChars::TAB) && !continuousLines.contains(run.line))
				continuousLines.insert(run.line,run.stamp);
		// A shared text element can restore word context across size spans.
		// Validate that complete casing context, not only individual runs.
		for (int i=0;i<runs.size();)
		{
			if (!continuousLines.contains(runs[i].line) || runs[i].dropCap || !runs[i].text.appearance.allCaps || runs[i].text.text == QString(SpecialChars::TAB)) { ++i; continue; }
			const auto& first=runs[i]; const auto language=first.text.language.isEmpty()?publicationLanguage:first.text.language;
			QString authored,displayed; int j=i;
			while (j<runs.size() && runs[j].line==first.line && !runs[j].dropCap && runs[j].text.appearance.allCaps &&
				runs[j].text.language==first.text.language && runs[j].text.text!=QString(SpecialChars::TAB) && (j==i || runs[j-1].last+1==runs[j].first))
			{ authored+=runs[j].text.text; displayed+=runs[j].nativeCasing; ++j; }
			if (QLocale(language).toUpper(authored)!=displayed)
			{ problem=QStringLiteral("Contextual all-caps casing differs across native size spans. This needs additional mapping; source characters are not replaced."); return {}; }
			i=j;
		}
		for (const auto& object : std::as_const(objectFragments)) ordered.append({object.position,object.elements,object.reading});
		for (auto& run : runs)
		{
			if (run.text.appearance.allCaps)
			{
				const auto language = run.text.language.isEmpty() ? publicationLanguage : run.text.language;
				if (QLocale(language).toUpper(run.text.text) != run.nativeCasing)
				{ problem = QStringLiteral("Contextual all-caps casing differs between the EPUB run and native glyphs. This needs additional mapping; source characters are not replaced."); return {}; }
			}
			run.text.baseline.setX(run.text.direction == EpubExport::TextDirection::Rtl ? run.right : run.left);
			run.text.advance = run.right - run.left;
			run.spacing.apply(run.text);
			if (!run.dropCap && run.text.text!=QString(SpecialChars::TAB)) run.text.continuityGroup=continuousLines.value(run.line,-1);
			EpubExport::FixedElement element;
			element.key = QStringLiteral("text-%1").arg(run.stamp);
			element.zOrder = run.stamp;
			element.transform = fixedNativeTransform(run.matrix * toPage);
			element.content = run.text;
			ordered.append({run.first,{element},{{element.zOrder,nullptr}}});
		}
		std::stable_sort(ordered.begin(),ordered.end(),[](const auto& a,const auto& b){return a.position<b.position;});
		readingOrder.clear();for(const auto& element:std::as_const(paint))readingOrder.append({element.zOrder,nullptr});
		for (const auto& entry : std::as_const(ordered)) {paint += entry.elements;readingOrder += entry.reading;}
		return paint;
	}
};
}

FixedLayoutResult extractFixedLayout(const ScribusDoc& document, EpubExport::FixedLayoutBook metadata)
{
	FixedLayoutResult result;
	result.book = std::move(metadata);
	FixedNativeFontIdentity fontIdentity(result.book);
	const PageItem* containingRoot = nullptr;
	const auto issue = [&](const QString& code, const QString& detail, const PageItem* item = nullptr, int position = -1) {
		const auto* target=item && !document.DocItems.contains(const_cast<PageItem*>(item)) && containingRoot ? containingRoot : item;
		result.issues.append({PreflightSeverity::Error, code, detail, {target, position}});
	};
	if (!result.book.pages.isEmpty() || !result.book.images.isEmpty()) { issue(QStringLiteral("fixed-metadata"), QStringLiteral("Native fixed-layout extraction accepts metadata/fonts, not prebuilt pages or images.")); return result; }
	if (document.masterPageMode()) { issue(QStringLiteral("fixed-master-edit"), QStringLiteral("Leave master-page editing before exporting physical document pages.")); return result; }
	if (document.DocPages.isEmpty() || document.DocPages.size() > 10000) { issue(QStringLiteral("fixed-pages"), QStringLiteral("Fixed-layout EPUB needs 1–10000 physical pages.")); return result; }
	qint64 fontBytes=0;
	if(result.book.fonts.size()>EpubFont::maxBookFonts){issue(QStringLiteral("fixed-font-identity"),QStringLiteral("Fixed-layout EPUB supports at most 32 licensed static font snapshots."));return result;}
	for(const auto& asset:result.book.fonts){if(asset.data.size()>EpubFont::maxFontBytes||asset.data.size()>EpubFont::maxBookFontBytes-fontBytes){issue(QStringLiteral("fixed-font-identity"),QStringLiteral("Fixed-layout font snapshots exceed the 32 MiB asset or 128 MiB aggregate bound."));return result;}fontBytes+=asset.data.size();}
	if (document.DocItems.size()+document.MasterItems.size() > 100000) { issue(QStringLiteral("fixed-object-budget"), QStringLiteral("Fixed-layout EPUB supports at most 100000 native page/master objects.")); return result; }
	for (const auto* item : document.DocItems)
		if (item && item->printEnabled() && (item->OwnPage < 0 || item->OwnPage >= document.DocPages.size()))
			for (const auto* page : document.DocPages)
				if (item->getBoundingRect().intersects(QRectF(page->xOffset(), page->yOffset(), page->width(), page->height())))
				{ issue(QStringLiteral("fixed-page-owner"), QStringLiteral("A printable object intersects a page without a valid page owner. Resolve its placement before fixed-layout export."), item); break; }
	int z = 0;
	int traversed=0;
	int contextScanned=0,contextCloned=0;
	qint64 extractedElements=0,extractedClips=0;
	qint64 imageResourceBytes = 0;
	bool tablesExtracted=false;
	QHash<const PageItem*,const PageItem*> fixedStoryHeads;
	const auto validateStory=[&](const PageItem* item)->bool{
		if(fixedStoryHeads.contains(item))return true;
		QSet<const PageItem*> seen;const auto* head=item;
		while(head->prevInChain()){if(head->doc()!=&document||seen.contains(head)||seen.size()>=8192||head->prevInChain()->nextInChain()!=head)return false;seen.insert(head);head=head->prevInChain();}
		seen.clear();QVector<const PageItem*> frames;const PageItem* previous=nullptr;
		for(auto* frame=head;frame;frame=frame->nextInChain()){if(frame->doc()!=&document||!frame->isTextFrame()||seen.contains(frame)||seen.size()>=8192||frame->prevInChain()!=previous||frame->itemText.length()!=head->itemText.length())return false;seen.insert(frame);frames.append(frame);previous=frame;}
		if(!seen.contains(item)||fixedStoryHeads.size()+frames.size()>100000)return false;
		for(const auto* frame:frames)fixedStoryHeads.insert(frame,head);return true;
	};
	for (int pageIndex = 0; pageIndex < document.DocPages.size(); ++pageIndex)
	{
		const auto* nativePage = document.DocPages[pageIndex];
		EpubExport::FixedPage page;
		page.label = document.getSectionPageNumberForPageIndex(pageIndex);
		if (page.label.trimmed().isEmpty()) page.label = QString::number(pageIndex + 1);
		page.width = nativePage->width() * 96 / 72; page.height = nativePage->height() * 96 / 72;
		if (document.pagePositioning() != 0) page.side = document.locationOfPage(pageIndex) == LeftPage ? EpubExport::FixedPageSide::Left :
			document.locationOfPage(pageIndex) == RightPage ? EpubExport::FixedPageSide::Right : EpubExport::FixedPageSide::Center;
		const int masterIndex = document.MasterNames.value(nativePage->masterPageName(), -1);
		const ScPage* masterPage=nullptr;
		if(!nativePage->masterPageNameEmpty())
		{
			if(masterIndex<0 || masterIndex>=document.MasterPages.size() || !document.MasterPages[masterIndex])
			{issue(QStringLiteral("fixed-master-reference"),QStringLiteral("Page %1 refers to a missing master page.").arg(pageIndex+1));return result;}
			masterPage=document.MasterPages[masterIndex];
		}
		QVector<const PageItem*> items;
		QSet<const PageItem*> masterItems;
		for(const auto* item:nativePage->FromMaster)
		{
			if(!masterPage || !item || !document.MasterItems.contains(const_cast<PageItem*>(item)) || document.DocItems.contains(const_cast<PageItem*>(item)) ||
				masterItems.contains(item) || (item->OwnPage!=-1 && item->OwnPage!=masterIndex))
			{issue(QStringLiteral("fixed-master-reference"),QStringLiteral("Page %1 has an inconsistent or duplicate master-object reference. Reapply its master before exporting.").arg(pageIndex+1),item);return result;}
			masterItems.insert(item);if(item->printEnabled())items.append(item);
		}
		if(masterPage)for(const auto* item:document.MasterItems)
			if(item && item->OwnPage==masterIndex && (item->printEnabled()||item->textFlowAroundObject()) && !masterItems.contains(item))
			{issue(QStringLiteral("fixed-master-reference"),QStringLiteral("Page %1 has stale applied-master content. Reapply its master; export will not silently omit it.").arg(pageIndex+1),item);return result;}
		bool needsContext=false;
		QSet<const PageItem*> scanned;
		std::function<bool(const PageItem*,int)> scanContext=[&](const PageItem* item,int depth){
			if(!item||depth>16||++contextScanned>100000)return false;
			if(scanned.contains(item))return true;
			scanned.insert(item);
			needsContext|=item->isTable()||item->isInChain()||item->textFlowAroundObject();
			if(const auto* table=item->asTable()){if(table->rows()<=0||table->columns()<=0||qint64(table->rows())*table->columns()>4096)return false;for(auto* cell:table->getChildren())if(!scanContext(cell,depth+1))return false;}
			for(auto* child:item->groupItemList)if(!scanContext(child,depth+1))return false;
			for(int pos=0;pos<item->itemText.length();++pos){
				needsContext|=item->itemText.hasMark(pos)||item->itemText.text(pos)==SpecialChars::PAGENUMBER||item->itemText.text(pos)==SpecialChars::PAGECOUNT;
				if(item->itemText.hasObject(pos)){const auto* object=item->itemText.object(pos).getPageItem(item->doc());if(!object)return false;needsContext|=!object->anchorPosition().isInline();if(!scanContext(object,depth+1))return false;}
			}
			return true;
		};
		QList<PageItem*> contextRoots;
		for(auto* root:nativePage->FromMaster)if(root->printEnabled()||root->textFlowAroundObject()){contextRoots.append(root);if(!root->printEnabled()){needsContext|=root->textFlowAroundObject();continue;}if(!scanContext(root,0)){issue(QStringLiteral("fixed-object-cycle"),QStringLiteral("A master context graph is missing or exceeds bounded traversal."),root);return result;}}
		std::unique_ptr<FixedMasterSnapshot> snapshot;
		if(needsContext){
			snapshot=std::make_unique<FixedMasterSnapshot>(document,pageIndex);
			if(!snapshot->prepare(contextRoots,masterPage)){issue(QStringLiteral("fixed-master-context"),QStringLiteral("Page %1: %2").arg(pageIndex+1).arg(snapshot->problem),snapshot->problemRoot);return result;}
			contextCloned+=snapshot->nodes;if(contextCloned>100000){issue(QStringLiteral("fixed-master-context"),QStringLiteral("Per-page master snapshots exceed the 100000-object publication limit."));return result;}
		}
		for (const auto* item : document.DocItems)
			if (item && item->printEnabled() && item->OwnPage == pageIndex) items.append(item);
		std::stable_sort(items.begin(), items.end(), [&](const auto* a, const auto* b) {
			const auto* first = document.Layers.layerByID(a->m_layerID); const auto* second = document.Layers.layerByID(b->m_layerID);
			const int levelA=first?first->Level:std::numeric_limits<int>::min(),levelB=second?second->Level:std::numeric_limits<int>::min();
			if(levelA!=levelB)return levelA<levelB;
			return masterItems.contains(a)&&!masterItems.contains(b); // Native painter: masters then local objects within each layer.
		});
		struct Content { const PageItem* source; QVector<EpubExport::FixedElement> elements; QPointF position; };
		QVector<Content> content;
		struct ChainFragment { int start, sequence, stamp; };
		QHash<const PageItem*,QVector<ChainFragment>> chainFragments;
		const bool crossOrder=!nativePage->epubStoryOrder().isEmpty();
		FixedStoryOrder storyOrder;
		if(crossOrder){
			storyOrder=fixedStoryOrder(document,pageIndex);
			if(!storyOrder.ready()||!storyOrder.validSavedOrder){const PageItem* location=storyOrder.items.isEmpty()?nullptr:storyOrder.items.first();for(int depth=0;location&&location->Parent&&depth<16;++depth)location=location->Parent;issue(QStringLiteral("fixed-story-order"),QStringLiteral("Page %1: %2").arg(pageIndex+1).arg(storyOrder.problem.isEmpty()?QStringLiteral("Saved cross-group story order is incomplete, stale, duplicated or splits/reverses a story. Review Stories Across Groups to repair it, or Use Default Order."):storyOrder.problem),location);return result;}
			result.issues.append({PreflightSeverity::Warning,QStringLiteral("fixed-story-order-precedence"),QStringLiteral("Page %1 uses explicit cross-group story order. Page and structural-group orders are retained but inactive on this page; resetting story order restores them. Native paint stacking is unchanged.").arg(pageIndex+1)});
		}
		const PageItem* textOwner=nullptr;bool nestedLinked=false;
		QHash<const PageItem*,QVector<FixedReadingEvent>> itemReading,frameReading,leafReading;
		qint64 readingEvents=0;bool invalidReading=false;
		const PageItem* semanticOwner=nullptr;
		QHash<int,const PageItem*> semanticOwners;
		std::unique_ptr<FixedGroupContext> groupContext;
		bool extractingMaster=false;
		QSet<const PageItem*> active;
		using Clips=QVector<EpubExport::FixedClip>;
		std::function<bool(const PageItem*,const QTransform&,Clips,int,QVector<EpubExport::FixedElement>&)> extractItem;
		extractItem=[&](const PageItem* item,const QTransform& transform,Clips clips,int depth,QVector<EpubExport::FixedElement>& output)->bool
		{
			if(!item || depth>16 || ++traversed>100000 || active.contains(item))
			{ issue(QStringLiteral("fixed-object-cycle"),QStringLiteral("The native group/anchor graph is cyclic, missing or exceeds depth16/object limits."),item); return false; }
			active.insert(item);const auto restore=qScopeGuard([&](){active.remove(item);});
			const auto* previousText=textOwner;
			if(crossOrder&&item->isTextFrame()){
				textOwner=item;
				nestedLinked|=item->isInChain()&&(previousText||item->asTextFrame()->isTableCellTextFrame()||item->isEmbedded);
			}
			const auto restoreText=qScopeGuard([&](){textOwner=previousText;});
			const auto* previousOwner=semanticOwner;
			if(crossOrder&&!semanticOwner&&!item->isGroup())semanticOwner=item;
			const auto* owner=semanticOwner;const int firstElement=output.size();
			const auto restoreOwner=qScopeGuard([&](){if(crossOrder&&owner)for(int n=firstElement;n<output.size();++n)semanticOwners.insert(output[n].zOrder,owner);semanticOwner=previousOwner;});
			QVector<FixedReadingEvent> reading;
			const auto retainReading=qScopeGuard([&](){
				if(!crossOrder)return;
				readingEvents+=reading.size()+1;
				if(itemReading.contains(item)||readingEvents>4*1024*1024){invalidReading=true;return;}
				if(item->isTextFrame()){
					nestedLinked|=item->isInChain()&&reading.isEmpty();
					frameReading.insert(item,reading);itemReading.insert(item,{{-1,item}});
				}else itemReading.insert(item,reading);
				if(owner==item&&!previousOwner)leafReading.insert(item,itemReading.value(item));
			});
			if(extractingMaster && depth && !item->anchorPosition().isInline() && !snapshot)
			{issue(QStringLiteral("fixed-master-context"),QStringLiteral("Page %1: a master contains a non-inline anchored object requiring a per-page native layout snapshot; cached placement is not reused across pages.").arg(pageIndex+1),item);return false;}
			if(!item->printEnabled()){const bool flowOnly=extractingMaster&&snapshot&&item->textFlowAroundObject();if(depth&&!flowOnly)issue(QStringLiteral("fixed-nested-print"),QStringLiteral("A nested non-printing object requires visibility review; export refuses silent omission."),item);return depth==0||flowOnly;}
			if(!transform.isAffine() || !transform.isInvertible() || !artworkNumber(transform.m11()) || !artworkNumber(transform.m12()) ||
				!artworkNumber(transform.m21()) || !artworkNumber(transform.m22()) || !artworkNumber(transform.dx()) || !artworkNumber(transform.dy()))
			{ issue(QStringLiteral("fixed-object-transform"),QStringLiteral("A native group/anchor transform is invalid or excessive."),item); return false; }
			const auto* layer = document.Layers.layerByID(item->m_layerID);
			if (layer && !layer->isPrintable) { if(depth) issue(QStringLiteral("fixed-nested-print"),QStringLiteral("A nested object uses a non-printable layer; resolve its group/anchor visibility before export."),item); return depth==0; }
			EpubExport::FixedLink nativeLink;const auto linkProblem=fixedNativeTextLink(document,item,nativeLink);
			if(!linkProblem.isEmpty()){issue(QStringLiteral("fixed-native-link"),linkProblem,item);return false;}
			const bool shape = fixedNativeShape(item);
			// These items are painted by one native path, so their line styles
			// and shapes have an exact vector equivalent.
			const bool pathPainted = shape || item->isImageFrame() || item->isTextFrame();
			if (!layer || layer->transparency != 1 || layer->blendMode != 0 ||
				(!item->isTable() && !item->isGroup() && !pathPainted) || item->isNoteFrame() ||
				item->gradientType() != 0 || item->GrTypeStroke != 0 || item->maskType() != 0 || item->hasSoftShadow() ||
				item->fillBlendmode() != 0 || item->lineBlendmode() != 0 || (!shape && (item->fillTransparency() != 0 || item->lineTransparency() != 0)) ||
				!item->strokePattern().isEmpty() || (!pathPainted && (!item->NamedLStyle.isEmpty() || (!item->isGroup() && item->lineStyle() != Qt::SolidLine))))
			{
				issue(QStringLiteral("fixed-object-unsupported"), QStringLiteral("Page %1, '%2': this native object/effect needs additional fixed-layout mapping. Supported content includes ordinary laid-out text, cropped native images and shapes, lines and frames with solid colours, plain opacity and line styles; gradients, patterns, masks, shadows and blend modes are not mapped yet. No text, image, group or table is flattened or dropped.").arg(pageIndex + 1).arg(item->itemName()), item);
				return false;
			}
			if (item->PoLine.size() > 8192 || item->itemText.length() > 16 * 1024 * 1024) { issue(QStringLiteral("fixed-native-budget"), QStringLiteral("The native path/text exceeds the fixed-layout extraction budget."), item); return false; }
			if (item->isGroup())
			{
				if (!std::isfinite(item->groupWidth) || !std::isfinite(item->groupHeight) || item->groupWidth<=0 || item->groupHeight<=0 || item->groupItemList.isEmpty())
				{ issue(QStringLiteral("fixed-group-geometry"),QStringLiteral("The native group has invalid intrinsic dimensions or no members."),item); return false; }
				if (item->groupClipping())
				{
					QRectF bounds;
					if (!fixedNativeRectangle(item,&bounds)) { issue(QStringLiteral("fixed-group-clip"),QStringLiteral("A nonrectangular group clip requires additional vector mapping; the group was not flattened or unclipped."),item); return false; }
					auto clipTransform=transform;
					if(item->imageFlippedH()){clipTransform.translate(item->width(),0);clipTransform.scale(-1,1);}
					if(item->imageFlippedV()){clipTransform.translate(0,item->height());clipTransform.scale(1,-1);}
					clips.append({bounds,fixedNativeTransform(clipTransform)});
				}
				auto parent=transform;
				if(item->imageFlippedH()){parent.translate(item->width(),0);parent.scale(-1,1);}
				if(item->imageFlippedV()){parent.translate(0,item->height());parent.scale(1,-1);}
				parent.scale(item->width()/item->groupWidth,item->height()/item->groupHeight);
				QSet<const PageItem*> members;
				struct MemberContent {PageItem* source;QVector<EpubExport::FixedElement> elements;};
				QVector<MemberContent> memberContent;
				for(const auto* member:item->groupItemList)
				{
					if(!member || !artworkNumber(member->gXpos) || !artworkNumber(member->gYpos)) { issue(QStringLiteral("fixed-group-member"),QStringLiteral("A group has a null member or invalid local offset."),item); return false; }
					if(member->Parent!=item || members.contains(member) || document.DocItems.contains(const_cast<PageItem*>(member)))
					{issue(QStringLiteral("fixed-group-ownership"),QStringLiteral("A native group member has inconsistent or duplicate ownership; resolve the group before exporting."),item);return false;}
					members.insert(member);
					auto child=parent;child.translate(member->gXpos,member->gYpos);child.rotate(member->rotation());
					QVector<EpubExport::FixedElement> painted;
					if(!extractItem(member,child,clips,depth+1,painted)) return false;
					memberContent.append({const_cast<PageItem*>(member),painted});
				}
				// Always paint in the original native sequence first. Only the DOM
				// blocks move; stamps/resources/transforms/clips remain authoritative.
				const auto orderName=fixedGroupOrderName(nativePage,extractingMaster);
				const bool customGroup=!item->getObjectAttributes(orderName).isEmpty();
				// Structural wrappers yield their page placement to the explicit
				// leaf order. Groups inside an anchor retain their own internal
				// order: the page editor deliberately keeps that host leaf whole.
				if((!crossOrder||semanticOwner)&&(customGroup||!chainFragments.isEmpty())){
					if(!groupContext)groupContext=std::make_unique<FixedGroupContext>(document,pageIndex);
					const auto plan=planFixedGroup(document,pageIndex,item,*groupContext);
					if(customGroup&&(!plan.ready()||!plan.validSavedOrder)){issue(QStringLiteral("fixed-group-order"),QStringLiteral("Page %1, group '%2': %3").arg(pageIndex+1).arg(item->itemName(),plan.problem.isEmpty()?QStringLiteral("Saved member identities/order are incomplete,duplicate,stale or split/reverse a linked story. Review and Save Group Order,or Use Default Order."):plan.problem),item);return false;}
					QHash<const PageItem*,int> positions;for(int n=0;n<plan.items.size();++n)positions.insert(plan.items[n],n);
					if(plan.ready()&&(customGroup||plan.units.size()<plan.items.size()))std::stable_sort(memberContent.begin(),memberContent.end(),[&](const auto& a,const auto& b){return positions.value(a.source)<positions.value(b.source);});
				}
				for(const auto& member:memberContent){output+=member.elements;if(crossOrder)reading+=itemReading.value(member.source);}
				return true;
			}
			// Decide between the established plain rectangle and exact vector
			// paths before any page-bound check needs the real paint extent.
			const bool solidLine = item->lineStyle() == Qt::SolidLine && item->NamedLStyle.isEmpty() && item->dashes().isEmpty();
			const bool visiblePaint = shape || item->fillColor() != CommonStrings::None || !item->NamedLStyle.isEmpty() || (item->lineColor() != CommonStrings::None && item->lineWidth() > 0);
			QVector<EpubExport::FixedPath> vectors;
			if (pathPainted && visiblePaint)
			{
				std::optional<ArtworkOptions> artwork = ArtworkOptions();
				if (shape && !fixedNativeOpenShape(item)) artwork = savedArtworkOptions(item);
				if (!artwork) { issue(QStringLiteral("fixed-image-metadata"), QStringLiteral("The native shape has invalid EPUB artwork description settings."), item); return false; }
				const bool plain = (item->isPolygon() || !shape) && solidLine && item->fillTransparency() == 0 && item->lineTransparency() == 0 &&
					artwork->description.isEmpty() && fixedNativeRectangle(item);
				if (!plain)
				{
					QString problem;
					if (!fixedNativePaths(document, item, vectors, problem)) { issue(QStringLiteral("fixed-artwork"), QStringLiteral("Page %1, '%2': %3").arg(pageIndex + 1).arg(item->itemName(), problem), item); return false; }
					if (!artwork->description.isEmpty())
					{ vectors.first().description = artwork->description; vectors.first().language = artwork->language; vectors.first().decorative = false; }
					else if (shape && !fixedNativeOpenShape(item) && !artwork->decorative && (vectors.first().fill != QLatin1String("none") || !vectors.first().strokes.isEmpty()))
						result.issues.append({PreflightSeverity::Warning, QStringLiteral("fixed-artwork-description"), QStringLiteral("This shape has no description, so readers treat it as decoration. If it carries meaning, add a description in its EPUB artwork settings."), {item}});
				}
			}
			// Anchors can lie outside their owning text frame. Do not silently
			// lose a portion that is actually painted on another physical page.
			if(depth && !extractingMaster && document.DocPages.size()>1)
			{
				QRectF painted(0,0,item->width(),item->height());if(shape&&!vectors.isEmpty())painted=fixedNativePathExtent(vectors);
				QPainterPath bounds;bounds.addRect(painted);bounds=transform.map(bounds);
				for(const auto& clip:clips){QPainterPath path;path.addRect(clip.bounds);const auto& m=clip.transform;bounds=bounds.intersected(QTransform(m.a,m.b,m.c,m.d,m.tx,m.ty).map(path));}
				for(int other=0;other<document.DocPages.size();++other)if(other!=pageIndex){const auto* adjacent=document.DocPages[other];
					const QRectF area((adjacent->xOffset()-nativePage->xOffset())*96/72,(adjacent->yOffset()-nativePage->yOffset())*96/72,adjacent->width()*96/72,adjacent->height()*96/72);
					if(bounds.intersects(area)){issue(QStringLiteral("fixed-cross-page"),QStringLiteral("A grouped or anchored object paints onto another physical page and needs per-page clipping/reading-order mapping."),item);return false;}}
			}
			QVector<EpubExport::FixedElement> elements;
			if(const auto* table=item->asTable())
			{
				QString cellContext;
				const auto fail=[&](const QString& detail){issue(QStringLiteral("fixed-table"),cellContext+detail,item);return false;};
				if(extractingMaster&&(!snapshot||!snapshot->copies.value(item)||!snapshot->copies.value(item)->isTable()))return fail(QStringLiteral("The master table needs a complete isolated per-page cell layout."));
				const int rows=table->rows(),columns=table->columns();
				if(rows<=0||columns<=0||rows>1024||columns>1024||qint64(rows)*columns>4096)return fail(QStringLiteral("A fixed table needs 1–4096 grid slots and at most1024 rows/columns."));
				QRectF frameBounds;if(!fixedNativeRectangle(item,&frameBounds))return fail(QStringLiteral("A nonrectangular table frame clip needs additional vector mapping."));
				clips.append({frameBounds,fixedNativeTransform(transform)});
				const auto validBorder=[&](const TableBorder& border){if(border.borderLines().size()>32)return false;for(const auto& line:border.borderLines()){if(!artworkNumber(line.width(),1000)||line.width()<0)return false;if(line.width()>0&&line.color()!=CommonStrings::None){QString color;if(line.style()!=Qt::SolidLine||!fixedNativeColor(document,line.color(),line.shade(),color))return false;}}return true;};
				for(const auto& border:{table->leftBorder(),table->rightBorder(),table->topBorder(),table->bottomBorder()})if(!validBorder(border))return fail(QStringLiteral("A table border has invalid width/colour or an unsupported non-solid line style."));
				QVector<TableCell> cells;QSet<const PageItem*> frames;QSet<const PageItem*> topItems,inlineItems;for(const auto* root:document.DocItems)topItems.insert(root);for(const auto* root:document.FrameItems)inlineItems.insert(root);
				qint64 textUnits=0;
				for(int row=0;row<rows;++row)for(int column=0;column<columns;++column)
				{
					cellContext=QStringLiteral("Cell row %1,column %2: ").arg(row+1).arg(column+1);
					const auto cell=table->cellAt(row,column);
					if(!cell.isValid()||cell.row()<0||cell.column()<0||cell.rowSpan()<=0||cell.columnSpan()<=0||cell.rowSpan()>rows-cell.row()||cell.columnSpan()>columns-cell.column()||row<cell.row()||column<cell.column()||row-cell.row()>=cell.rowSpan()||column-cell.column()>=cell.columnSpan()||table->cellAt(cell.row(),cell.column())!=cell)return fail(QStringLiteral("A table has inconsistent merged-cell ownership or spans."));
					if(cell.row()!=row||cell.column()!=column)continue;
					for(const auto& border:{cell.leftBorder(),cell.rightBorder(),cell.topBorder(),cell.bottomBorder()})if(!validBorder(border))return fail(QStringLiteral("A cell border has invalid width/colour or an unsupported non-solid line style."));
					for(double padding:{cell.leftPadding(),cell.rightPadding(),cell.topPadding(),cell.bottomPadding()})if(!artworkNumber(padding,10000)||padding<0)return fail(QStringLiteral("A cell has invalid or unsupported negative padding."));
					const auto* frame=cell.textFrame();
					if(!frame||frame->doc()!=&document||frame->Parent!=table||frames.contains(frame)||topItems.contains(frame)||inlineItems.contains(frame))return fail(QStringLiteral("A cell has missing,shared or inconsistent native frame ownership."));
					if(frame->isInChain()&&!crossOrder)return fail(QStringLiteral("Review Stories Across Groups and Save Story Order to include linked table-cell contexts explicitly."));
					// StoryText::insertObject marks an inline root OwnPage=-1,
					// without rewriting its cell caches. Nested placement comes
					// from the validated parent/group/ObjectBox transform instead.
					// Cell objects and normal-page fields remain blocked below.
					// Master fields use isolated physical-page contexts, not caches.
					if((!depth&&frame->OwnPage!=table->OwnPage)||frame->OnMasterPage!=table->OnMasterPage)return fail(QStringLiteral("A cell has inconsistent native page/master identity."));
					frames.insert(frame);textUnits+=frame->itemText.length();if(textUnits>16*1024*1024||frame->itemText.length()>1024*1024)return fail(QStringLiteral("Table cell stories exceed the bounded text budget."));
					const auto generated=[](const ParagraphStyle& p){return p.hasBullet()||p.hasNum();};
					if(generated(frame->itemText.defaultStyle()))return fail(QStringLiteral("Generated cell lists require additional fixed-layout mapping."));
					for(int pos=0;pos<frame->itemText.length();++pos)if(frame->itemText.hasObject(pos)||((frame->itemText.hasMark(pos)||frame->itemText.text(pos)==SpecialChars::PAGENUMBER||frame->itemText.text(pos)==SpecialChars::PAGECOUNT)&&!(extractingMaster&&snapshot))||generated(frame->itemText.paragraphStyle(pos)))return fail(QStringLiteral("Cell objects,normal-page fields/marks and lists require separate fixed-layout mapping; no cell content was flattened."));
					cells.append(cell);
				}
				cellContext.clear();
				double x=0,y=0;for(int c=0;c<columns;++c){const double width=table->columnWidth(c);if(!artworkNumber(width)||width<=0||!artworkNumber(table->columnPosition(c))||std::abs(table->columnPosition(c)-x)>1e-7)return fail(QStringLiteral("Table column geometry is invalid or stale."));x+=width;}for(int r=0;r<rows;++r){const double height=table->rowHeight(r);if(!artworkNumber(height)||height<=0||!artworkNumber(table->rowPosition(r))||std::abs(table->rowPosition(r)-y)>1e-7)return fail(QStringLiteral("Table row geometry is invalid or stale."));y+=height;}
				const auto offset=table->gridOffset();if(!artworkNumber(x)||!artworkNumber(y)||!artworkNumber(offset.x())||!artworkNumber(offset.y())||table->isOverflowing())return fail(QStringLiteral("The table grid overflows its native frame or has invalid geometry; adjust the frame before export."));
				auto grid=transform;grid.translate(offset.x(),offset.y());
				const auto fill=[&](const QRectF& bounds,const QString& color,double shade)->bool{
					if(color==CommonStrings::None)return true;
					if(elements.size()>=100000)return false;
					if(!artworkNumber(bounds.x())||!artworkNumber(bounds.y())||!artworkNumber(bounds.width())||!artworkNumber(bounds.height())||bounds.width()<=0||bounds.height()<=0)return false;
					EpubExport::FixedRectangle rectangle;rectangle.appearance.width=bounds.width();rectangle.appearance.height=bounds.height();if(!fixedNativeColor(document,color,shade,rectangle.appearance.fill))return false;
					auto matrix=grid;matrix.translate(bounds.x(),bounds.y());EpubExport::FixedElement e;e.key=QStringLiteral("table-fill-%1").arg(z);e.zOrder=z++;e.transform=fixedNativeTransform(matrix);e.clips=clips;e.content=rectangle;elements.append(e);return true;};
				if(!fill(QRectF(0,0,x,y),table->fillColor(),table->fillShade()))return fail(QStringLiteral("The table fill cannot be preserved safely."));
				for(const auto& cell:cells)if(!fill(cell.boundingRect(),cell.fillColor(),cell.fillShade()))return fail(QStringLiteral("A cell fill cannot be preserved safely."));
				FixedTableBorders borders(table);borders.paintBorders(nullptr);if(borders.excessive)return fail(QStringLiteral("The native collapsed border traversal exceeds the bounded segment budget."));
				for(const auto& segment:borders.segments)for(const auto& line:segment.border.borderLines())
				{
					if(line.width()<=0||line.color()==CommonStrings::None)continue;
					if(elements.size()>=100000)return fail(QStringLiteral("Table paint exceeds the bounded element budget."));
					const auto start=segment.start+line.width()*segment.startOffset,end=segment.end+line.width()*segment.endOffset;
					const QLineF edge(start,end);const double length=edge.length();if(!artworkNumber(start.x())||!artworkNumber(start.y())||!artworkNumber(end.x())||!artworkNumber(end.y())||!artworkNumber(length))return fail(QStringLiteral("A collapsed border has invalid joined endpoints."));if(length<=0)continue;
					EpubExport::FixedRectangle rectangle;rectangle.appearance.width=length;rectangle.appearance.height=line.width();if(!fixedNativeColor(document,line.color(),line.shade(),rectangle.appearance.fill))return fail(QStringLiteral("A collapsed border colour is invalid."));
					auto matrix=grid;matrix.translate(start.x(),start.y());matrix.rotate(std::atan2(end.y()-start.y(),end.x()-start.x())*180/std::acos(-1.0));matrix.translate(0,-line.width()/2);
					EpubExport::FixedElement e;e.key=QStringLiteral("table-border-%1").arg(z);e.zOrder=z++;e.transform=fixedNativeTransform(matrix);e.clips=clips;e.content=rectangle;elements.append(e);
				}
				// Table paint is fills,borders,then live cell content. DOM cell
				// order follows the effective table direction,not painter stacking.
				if(table->effectiveRTL())std::stable_sort(cells.begin(),cells.end(),[](const auto& a,const auto& b){return a.row()!=b.row()?a.row()<b.row():a.column()>b.column();});
				if(crossOrder)for(const auto& element:std::as_const(elements))reading.append({element.zOrder,nullptr});
				for(const auto& cell:cells)
				{
					cellContext=QStringLiteral("Cell row %1,column %2: ").arg(cell.row()+1).arg(cell.column()+1);
					const auto* frame=cell.textFrame();const auto expected=cell.resolvedContentRect(),actual=cell.contentRect();
					if(!artworkNumber(actual.x())||!artworkNumber(actual.y())||!artworkNumber(actual.width())||!artworkNumber(actual.height())||actual.width()<=0||actual.height()<=0||std::abs(expected.x()-actual.x())>1e-7||std::abs(expected.y()-actual.y())>1e-7||std::abs(expected.width()-actual.width())>1e-7||std::abs(expected.height()-actual.height())>1e-7)return fail(QStringLiteral("A cell content frame is stale; refresh the native table layout before exporting."));
					if(!fixedNativeRectangle(frame))return fail(QStringLiteral("A nonrectangular cell text clip requires additional mapping."));
					// Master caches may describe a different physical page or be
					// stale. Only the isolated, page-resolved cell layout is painted.
					const auto* laidOut=extractingMaster&&snapshot?snapshot->copies.value(frame,nullptr):frame;
					const bool emptyTail=laidOut&&laidOut->isInChain()&&!laidOut->invalid&&laidOut->firstInFrame()==laidOut->itemText.length();
					if(!laidOut||(!emptyTail&&laidOut->itemText.length()>0&&(laidOut->invalid||!laidOut->textLayout.box()||laidOut->frameOverflows()||(!laidOut->nextInChain()&&laidOut->maxCharsInFrame()<laidOut->itemText.length()))))return fail(QStringLiteral("Refresh the native cell layout and resolve overset before export."));
					auto matrix=grid;matrix.translate(frame->xPos(),frame->yPos());matrix.rotate(frame->rotation());const int findings=result.issues.size();
					if(!extractItem(frame,matrix,clips,depth+1,elements)){for(int n=findings;n<result.issues.size();++n)result.issues[n].detail.prepend(cellContext);return false;}
					if(crossOrder)reading+=itemReading.value(frame);
					if(elements.size()>100000)return fail(QStringLiteral("Table content exceeds the bounded element budget."));
				}
				tablesExtracted=true;output+=elements;return true;
			}
			std::optional<EpubExport::FixedRectangle> imageBorder;
			std::optional<EpubExport::FixedPath> imageOutline;
			const auto addVector = [&](const EpubExport::FixedPath& path) {
				if (path.fill == QLatin1String("none") && path.strokes.isEmpty()) return;
				EpubExport::FixedElement element; element.key = QStringLiteral("shape-%1").arg(z); element.zOrder = z++;
				element.transform = fixedNativeTransform(transform); element.content = path; elements.append(element);
			};
			if (!vectors.isEmpty())
			{
				for (auto path : std::as_const(vectors))
				{
					// Native image paint is fill, clipped image, then outline.
					if (item->isImageFrame()) { imageOutline = path; imageOutline->fill = QStringLiteral("none"); path.strokes.clear(); }
					addVector(path);
				}
			}
			else if (item->fillColor() != CommonStrings::None || (item->lineColor() != CommonStrings::None && item->lineWidth() > 0))
			{
				if (!fixedNativeRectangle(item)) { issue(QStringLiteral("fixed-frame-paint"), QStringLiteral("Nonrectangular native frame paint needs an explicit fixed-layout vector mapping."), item); return false; }
				EpubExport::FixedRectangle paint;
				paint.appearance.width = item->width(); paint.appearance.height = item->height(); paint.appearance.strokeWidth = item->lineWidth();
				paint.appearance.strokeJoin = item->lineJoin() == Qt::RoundJoin ? 1 : item->lineJoin() == Qt::BevelJoin ? 2 : 0;
				if ((item->fillColor() != CommonStrings::None && !fixedNativeColor(document, item->fillColor(), item->fillShade(), paint.appearance.fill)) ||
					(item->lineColor() != CommonStrings::None && !fixedNativeColor(document, item->lineColor(), item->lineShade(), paint.appearance.stroke))) { issue(QStringLiteral("fixed-colour"), QStringLiteral("A native frame colour cannot be resolved safely."), item); return false; }
				if (item->isImageFrame())
				{
					// Native image paint is fill, clipped image, then stroke. Keep
					// the border above the image, including its inner half-width.
					if (paint.appearance.strokeWidth > 0 && paint.appearance.stroke != QLatin1String("none"))
					{
						imageBorder = paint;
						imageBorder->appearance.fill = QStringLiteral("none");
					}
					paint.appearance.strokeWidth = 0;
				}
				EpubExport::FixedElement element; element.key = QStringLiteral("frame-%1").arg(z); element.zOrder = z++; element.transform = fixedNativeTransform(transform); element.content = paint;
				elements.append(element);
			}
			if (item->isImageFrame())
			{
				if ((!item->getObjectAttributes(imageDecorativeAttributeName()).isEmpty() && !savedImageDecorative(item)) ||
					(!item->getObjectAttributes(imageAltAttributeName()).isEmpty() && savedImageAltText(item).isEmpty()))
				{ issue(QStringLiteral("fixed-image-metadata"), QStringLiteral("The native image has invalid description/decorative metadata."), item); return false; }
				const auto image = extractLinkedImageFrameImpl(item, effectiveImageAltText(item), savedImageDecorative(item), 0, true, patternStretch(transform));
				if (!image.ready()) { issue(QStringLiteral("fixed-image-invalid"), image.detail, item); return false; }
				imageResourceBytes += image.asset.data.size();
				if (image.asset.data.size() > 32 * 1024 * 1024 || imageResourceBytes > 256 * 1024 * 1024)
				{ issue(QStringLiteral("fixed-image-budget"), QStringLiteral("Fixed-layout images exceed the 32 MiB asset or 256 MiB publication image budget. Prepare smaller source images; no oversized archive was written."), item); return false; }
				EpubExport::FixedImage placed;
				placed.asset = result.book.images.size();
				placed.bounds = QRectF(0, 0, item->width(), item->height());
				placed.description = image.block.text; placed.language = image.block.imageAltLanguage; placed.decorative = image.block.decorative;
				EpubExport::FixedElement element; element.key = QStringLiteral("image-%1").arg(z); element.zOrder = z++;
				element.transform = fixedNativeTransform(transform); element.content = placed;
				elements.append(element); result.book.images.append(image.asset);
				if (imageBorder)
				{
					EpubExport::FixedElement border; border.key = QStringLiteral("border-%1").arg(z); border.zOrder = z++;
					border.transform = fixedNativeTransform(transform); border.content = *imageBorder; elements.append(border);
				}
				if (imageOutline) addVector(*imageOutline);
				if (!placed.decorative && savedImageAltText(item).isEmpty())
					result.issues.append({PreflightSeverity::Warning, QStringLiteral("fixed-image-description"),
						placed.description.isEmpty() ? QStringLiteral("This image has no description. Export is allowed; add an authored description for accessibility.") : QStringLiteral("Using the linked basename as this image's description. Add an authored description for better accessibility."), {item}});
				if (!image.block.caption.isEmpty())
					result.issues.append({PreflightSeverity::Warning, QStringLiteral("fixed-image-caption"), QStringLiteral("Reflowable-only caption metadata does not create new text on a fixed page. Place a native text frame for a visible fixed-layout caption."), {item}});
			}
			if(item->isTextFrame()&&item->isInChain()&&!validateStory(item)){issue(QStringLiteral("fixed-story-chain"),QStringLiteral("A linked story has a cyclic,foreign or inconsistent chain; no frames were silently omitted."),item);return false;}
			if(!crossOrder&&item->isTextFrame()&&item->isInChain()){
				const auto contextRoot=[](const PageItem* frame){int depth=0;while(frame->Parent&&++depth<=16)frame=frame->Parent;return frame;};
				const auto* root=contextRoot(item);
				if(root->isEmbedded)for(const auto* frame=fixedStoryHeads.value(item,item);frame;frame=frame->nextInChain())if(contextRoot(frame)!=root){issue(QStringLiteral("fixed-linked-context-order"),QStringLiteral("Review Stories Across Groups and Save Story Order to include a story crossing this anchor boundary explicitly."),item);return false;}
			}
			const auto* laidText=extractingMaster&&snapshot?snapshot->copies.value(item,nullptr):item;
			const bool emptyChainTail=laidText&&laidText->isInChain()&&!laidText->invalid&&laidText->firstInFrame()==laidText->itemText.length();
			if(crossOrder)for(const auto& element:std::as_const(elements))reading.append({element.zOrder,nullptr});
			if (item->isTextFrame() && item->itemText.length() > 0 && !emptyChainTail)
			{
				const auto* layoutItem=extractingMaster&&snapshot?snapshot->copies.value(item,nullptr):item;
				if (!layoutItem || layoutItem->invalid || !layoutItem->textLayout.box() || layoutItem->frameOverflows() ||
					(!layoutItem->nextInChain() && layoutItem->maxCharsInFrame() < layoutItem->itemText.length())) { issue(QStringLiteral("fixed-text-layout"), QStringLiteral("Page %1, '%2': refresh native layout and resolve overset before fixed-layout export; export does not discard text or relayout the source document.").arg(pageIndex + 1).arg(item->itemName()), item); return false; }
				bool controls = false;
				for (int pos = 0; pos < layoutItem->itemText.length(); ++pos)
					if (layoutItem->itemText.hasMark(pos) && !(extractingMaster&&snapshot)) { controls = true; break; }
				if (controls) { issue(QStringLiteral("fixed-native-controls"), QStringLiteral("Native marks require additional fixed-layout mapping; they are not silently replaced or discarded."), item); return false; }
				auto textTransform=transform;
				if(item->imageFlippedH()){textTransform.translate(item->width(),0);textTransform.scale(-1,1);}
				if(item->imageFlippedV()){textTransform.translate(0,item->height());textTransform.scale(1,-1);}
				FixedNativeTextPainter painter(*layoutItem, textTransform, z, result.book.language, [&](const PageItem* object,const QTransform& placed,QVector<EpubExport::FixedElement>& output,QVector<FixedReadingEvent>& objectReading) {
					if(extractingMaster&&snapshot){object=snapshot->originals.value(object,nullptr);if(!object){issue(QStringLiteral("fixed-master-context"),QStringLiteral("A laid-out master anchor has no source identity."),item);return false;}}
					if(document.DocItems.contains(const_cast<PageItem*>(object))){issue(QStringLiteral("fixed-anchor-ownership"),QStringLiteral("An anchored object is also present as a top-level page object; resolve its ownership before exporting."),item);return false;}
					if(!extractItem(object,placed,clips,depth+1,output))return false;
					if(crossOrder)objectReading=itemReading.value(object);return true; },&document,[&](const ScFace& face){
					bool first=false;const auto message=fontIdentity.check(face,first);
					if(message.isEmpty()||!first)return;
					// Preserve diagnostic live text so a rejected snapshot does not
					// remove its face from the export dialog's font replacement list.
					// ready() still blocks writing while strict identity errors exist.
					const auto* target=!document.DocItems.contains(const_cast<PageItem*>(item))&&containingRoot?containingRoot:item;
					result.issues.append({result.book.allowReaderFonts?PreflightSeverity::Warning:PreflightSeverity::Error,
						result.book.allowReaderFonts?QStringLiteral("fixed-font-substitution"):QStringLiteral("fixed-font-identity"),message,{target}});
				});
				if(!painter.problem.isEmpty()){issue(QStringLiteral("fixed-text-unsupported"),painter.problem,item);return false;}
				layoutItem->textLayout.renderBackground(&painter);
				layoutItem->textLayout.render(&painter);
				auto textElements = painter.result();
				if (!painter.problem.isEmpty()) { issue(QStringLiteral("fixed-text-unsupported"), painter.problem, item); return false; }
				if(crossOrder)reading+=painter.readingOrder;
				if(item->isAnnotation()){
					int linked=0;for(auto& element:textElements)if(const auto* text=std::get_if<EpubExport::FixedText>(&element.content);text&&!text->text.trimmed().isEmpty()){element.link=nativeLink;++linked;}
					if(!linked){issue(QStringLiteral("fixed-native-link"),QStringLiteral("The native annotation has no visible supported text to link; no empty hotspot was invented."),item);return false;}
					result.issues.append({PreflightSeverity::Warning,QStringLiteral("fixed-native-link"),QStringLiteral("The native frame annotation links each visible text run,not its background,border or empty frame area. Internal targets open the physical page top. Reader activation is not certified; no web,mail,file or script action was contacted or executed."),{item}});
				}
				if(layoutItem->isInChain())
				{
					const auto* head=fixedStoryHeads.value(item,item);
					auto& fragments=chainFragments[head];int sequence=0;
					for(const auto& element:textElements)fragments.append({layoutItem->firstInFrame(),sequence++,element.zOrder});
				}
				elements += textElements;
			}
			for (auto& element : elements) if (element.clips.isEmpty()) element.clips=clips;
			output += elements;
			return true;
		};
		for(const auto* item:std::as_const(items))
		{
			containingRoot=item;
			extractingMaster=masterItems.contains(item);
			bool crossesPage=false;
			for(int other=0;!extractingMaster&&other<document.DocPages.size();++other)if(other!=pageIndex){
				const auto* adjacent=document.DocPages[other];auto area=item->getBoundingRect();
				// A flat polyline has no height, and an empty rectangle never intersects.
				if(area.width()<=0||area.height()<=0)area.adjust(-0.01,-0.01,0.01,0.01);
				crossesPage|=area.intersects(QRectF(adjacent->xOffset(),adjacent->yOffset(),adjacent->width(),adjacent->height()));}
			if(crossesPage){issue(QStringLiteral("fixed-cross-page"),QStringLiteral("A native object crosses physical pages and needs per-page clipping/reading-order mapping."),item);continue;}
			const auto* origin=extractingMaster&&!item->ChangedMasterItem?masterPage:nativePage;
			const QPointF position(item->xPos()-origin->xOffset(),item->yPos()-origin->yOffset());
			QTransform transform;transform.scale(96.0/72,96.0/72);transform.translate(position.x(),position.y());transform.rotate(item->rotation());
			QVector<EpubExport::FixedElement> elements;
			if(extractItem(item,transform,{},0,elements))
			{
				extractedElements+=elements.size();for(const auto& element:elements)extractedClips+=element.clips.size();
				if(extractedElements>100000 || extractedClips>100000){issue(QStringLiteral("fixed-instance-budget"),QStringLiteral("Repeated page/master content exceeds 100000 exported elements or ancestor clips. Split the publication; no oversized archive was written."),item);return result;}
				content.append({item,elements,position});
			}
			if(traversed>100000 || imageResourceBytes>256*1024*1024)return result;
		}
		containingRoot=nullptr;
		QSet<int> ranks;
		const auto scopedMasterName=fixedMasterOrderName(nativePage);
		const bool customFixed=std::any_of(document.DocItems.cbegin(),document.DocItems.cend(),[&](const auto* item){return item&&item->OwnPage==pageIndex&&savedFixedPageOrder(item)!=-1;})||std::any_of(document.MasterItems.cbegin(),document.MasterItems.cend(),[&](const auto* item){return item&&fixedRank(item,scopedMasterName)!=-1;});
		bool useUnitOrder=false;QHash<const PageItem*,int> fixedPositions;
		if(!crossOrder&&(customFixed||!chainFragments.isEmpty())){
			const auto plan=fixedPageOrder(document,pageIndex);QSet<const PageItem*> remaining;for(const auto& entry:content)remaining.insert(entry.source);
			bool same=plan.items.size()==content.size();for(auto* item:plan.items)same&=remaining.remove(item);
			if(customFixed&&(!plan.ready()||!plan.validSavedOrder||!same)){
				issue(QStringLiteral("fixed-page-order"),QStringLiteral("Page %1: %2").arg(pageIndex+1).arg(!plan.problem.isEmpty()?plan.problem:QStringLiteral("Fixed-page ranks are incomplete, duplicate, stale or split/reverse a linked story. Review and save whole story units, or Use Default Order.")),plan.items.isEmpty()?nullptr:plan.items.first());return result;
			}
			useUnitOrder=plan.ready()&&same&&(customFixed||plan.units.size()<plan.items.size());
			if(useUnitOrder)for(int i=0;i<plan.items.size();++i)fixedPositions.insert(plan.items[i],i);
		}
		bool completeRanks = true;
		for (const auto& entry : std::as_const(content)) { const int rank = savedOrder(entry.source); if (rank <= 0 || ranks.contains(rank)) completeRanks = false; ranks.insert(rank); }
		std::stable_sort(content.begin(), content.end(), [completeRanks,useUnitOrder,fixedPositions](const auto& a, const auto& b) {
			if(useUnitOrder)return fixedPositions.value(a.source)<fixedPositions.value(b.source);
			const int rankA = savedOrder(a.source), rankB = savedOrder(b.source);
			if (completeRanks) return rankA < rankB;
			if (a.position.y() != b.position.y()) return a.position.y() < b.position.y();
			return a.position.x() < b.position.x();
		});
		for (const auto& entry : std::as_const(content)) page.elements += entry.elements;
		if(crossOrder){
			QHash<const PageItem*,int> positions;for(int n=0;n<storyOrder.items.size();++n)positions.insert(storyOrder.items[n],n);
			for(const auto& element:page.elements)if(!positions.contains(semanticOwners.value(element.zOrder,nullptr))){issue(QStringLiteral("fixed-story-owner"),QStringLiteral("An exported element has no unique page story owner; no content was dropped."));return result;}
			std::stable_sort(page.elements.begin(),page.elements.end(),[&](const auto& a,const auto& b){return positions.value(semanticOwners.value(a.zOrder))<positions.value(semanticOwners.value(b.zOrder));});
		}
		// Paint stacking stays in zOrder. Linked story fragments occupy their
		// existing DOM slots in flow order, even when frames are stacked/reversed.
		if(crossOrder&&nestedLinked){
			// Expand explicit source calls, including frames with no paint. The
			// painter orders object calls by source position; group/table traces
			// retain their reviewed member/cell order. None of these references
			// consumes a paint stamp or creates a hidden DOM object.
			QVector<FixedReadingEvent> roots;
			for(const auto* leaf:storyOrder.items){if(!leafReading.contains(leaf)){issue(QStringLiteral("fixed-linked-context-owner"),QStringLiteral("A story owner has no unique native reading trace; refresh/review its layout."));return result;}roots+=leafReading.value(leaf);}
			QHash<int,EpubExport::FixedElement> paint;
			for(const auto& element:page.elements){
				if(paint.contains(element.zOrder)){invalidReading=true;break;}paint.insert(element.zOrder,element);
			}
			QSet<const PageItem*> expanding,expanded;QSet<int> emitted;QVector<EpubExport::FixedElement> ordered;
			std::function<bool(const QVector<FixedReadingEvent>&,int)> expand;
			expand=[&](const QVector<FixedReadingEvent>& list,int depth){
				if(depth>32)return false;
				for(const auto& event:list){
					if(!event.call){if(!paint.contains(event.stamp)||emitted.contains(event.stamp))return false;emitted.insert(event.stamp);ordered.append(paint.value(event.stamp));continue;}
					const auto* head=fixedStoryHeads.value(event.call,event.call);if(expanded.contains(head))continue;if(expanding.contains(head))return false;expanding.insert(head);
					QSet<const PageItem*> chain;
					for(const auto* frame=head;frame;frame=frame->nextInChain()){if(chain.contains(frame)||chain.size()>=8192)return false;chain.insert(frame);if(!expand(frameReading.value(frame),depth+1))return false;}
					expanding.remove(head);expanded.insert(head);
				}return true;
			};
			if(invalidReading||!expand(roots,0)||emitted.size()!=page.elements.size()){issue(QStringLiteral("fixed-linked-context-cycle"),QStringLiteral("Linked stories have conflicting recursive anchor/cell calls,incomplete paint ownership or excessive reading traces; no text was duplicated or dropped."));return result;}
			page.elements=ordered;
			result.issues.append({PreflightSeverity::Warning,QStringLiteral("fixed-linked-context-flow"),QStringLiteral("Linked anchor/cell stories read once in source flow at their first logical reference on this page. Connected host/table contexts move together; native paint positions and stacking are unchanged. This is not table/header accessibility certification.")});
		}
		else{
		QHash<int,QPair<const PageItem*,int>> flowOrder;
		for(auto it=chainFragments.begin();it!=chainFragments.end();++it){auto& fragments=it.value();std::stable_sort(fragments.begin(),fragments.end(),[](const auto& a,const auto& b){return a.start!=b.start?a.start<b.start:a.sequence<b.sequence;});for(int n=0;n<fragments.size();++n)flowOrder.insert(fragments[n].stamp,{it.key(),n});}
		QHash<const PageItem*,QVector<int>> chainSlots;
		for(int n=0;n<page.elements.size();++n)if(flowOrder.contains(page.elements[n].zOrder))chainSlots[flowOrder.value(page.elements[n].zOrder).first].append(n);
		for(auto it=chainSlots.cbegin();it!=chainSlots.cend();++it){QVector<EpubExport::FixedElement> elements;for(int slot:it.value())elements.append(page.elements[slot]);std::stable_sort(elements.begin(),elements.end(),[&](const auto& a,const auto& b){return flowOrder.value(a.zOrder).second<flowOrder.value(b.zOrder).second;});for(int n=0;n<elements.size();++n)page.elements[it.value()[n]]=elements[n];}
		}
		result.book.pages.append(page);
	}
	const auto validation = EpubExport::fixedLayoutValidationError(result.book);
	if (!validation.isEmpty()) issue(QStringLiteral("fixed-document"), validation);
	if(tablesExtracted)
		result.issues.append({PreflightSeverity::Warning,QStringLiteral("fixed-table-semantics"),QStringLiteral("Normal-page,master,grouped and anchored tables retain live cell text,solid fills and native collapsed borders. This positioned-text slice does not yet certify table/header semantics or cell-by-cell keyboard/screen-reader navigation. Cell objects,normal-page fields and non-solid border styles remain explicit blockers.")});
	if (result.book.allowReaderFonts)
		result.issues.append({PreflightSeverity::Warning, QStringLiteral("fixed-font-substitution"), QStringLiteral("Reader-font substitution was explicitly allowed. Glyph shape, metrics and line fitting may differ from the native page; this is not a font-fidelity pass.")});
	if (!result.book.images.isEmpty())
		result.issues.append({PreflightSeverity::Warning, QStringLiteral("fixed-image-conversion"), QStringLiteral("Native images use their actual frame crop, offsets, scale, flips, image rotation and clipping paths, converted export-locally to bounded sRGB PNG. Frame position/rotation, fill and border remain separate page elements. Document print/proof settings are not reproduced; text is not rasterized.")});
	if (result.book.spread != EpubExport::FixedSpread::None && std::any_of(result.book.pages.cbegin(), result.book.pages.cend(), [&](const auto& page) {
		return page.width != result.book.pages.first().width || page.height != result.book.pages.first().height;
	}))
		result.issues.append({PreflightSeverity::Warning, QStringLiteral("fixed-mixed-page-spread"), QStringLiteral("This publication has different physical page sizes. Apple Books requires consistent fixed-page dimensions and can clip mixed-size facing spreads. Choose Single pages and verify your target reader; export does not resize or crop the authored pages to hide this limitation.")});
	result.issues.append({PreflightSeverity::Warning, QStringLiteral("fixed-reading-order"), QStringLiteral("Review fixed-page content order. Explicit fixed-page ranks are separate from reflowable ranks; incomplete or unsupported fixed orders block export. Without fixed ranks, complete unique existing EPUB ranks are used,otherwise the whole page uses y/x order. Visual stacking is retained separately; this is not accessibility certification.")});
	return result;
}

} // namespace EpubDocument
