/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#include "epubexport.h"
#include "epubfont.h"

#include "third_party/zip/zip.h"

#include <QDateTime>
#include <QBuffer>
#include <QColor>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImageReader>
#include <QHash>
#include <QMap>
#include <QRegularExpression>
#include <QSet>
#include <QTemporaryDir>
#include <QXmlStreamWriter>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <unicode/uchar.h>

#include <algorithm>
#include <cmath>
#include <limits>

namespace EpubExport
{
namespace
{
constexpr auto xhtmlNamespace = "http://www.w3.org/1999/xhtml";
constexpr auto epubNamespace = "http://www.idpf.org/2007/ops";
constexpr auto opfNamespace = "http://www.idpf.org/2007/opf";
constexpr auto dcNamespace = "http://purl.org/dc/elements/1.1/";
constexpr auto xmlNamespace = "http://www.w3.org/XML/1998/namespace";

bool validXmlText(const QString& value)
{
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

QString imageFileName(qsizetype index, const ImageAsset& image)
{
	return QStringLiteral("image-%1.%2").arg(index + 1).arg(image.mediaType == QLatin1String("image/png")
		? QStringLiteral("png") : image.mediaType == QLatin1String("image/svg+xml") ? QStringLiteral("svg") : QStringLiteral("jpg"));
}

QString fontFileName(qsizetype index, const FontAsset& font)
{
	return QStringLiteral("font-%1.%2").arg(index + 1).arg(font.data.startsWith("OTTO") ? QStringLiteral("otf") : QStringLiteral("ttf"));
}

QByteArray rectangleBytes(const RectangleStyle& box)
{
	const auto finite = [](double value) { return std::isfinite(value) && value >= 0 && value <= 1000000; };
	const QRegularExpression color(QStringLiteral("^(?:none|#[0-9a-fA-F]{6})$"));
	if (!finite(box.width) || box.width <= 0 || !finite(box.height) || box.height <= 0 ||
		!finite(box.strokeWidth) || !finite(box.fillOpacity) || box.fillOpacity > 1 ||
		!finite(box.strokeOpacity) || box.strokeOpacity > 1 || box.strokeJoin < 0 || box.strokeJoin > 2 ||
		!color.match(box.fill).hasMatch() || !color.match(box.stroke).hasMatch())
		return {};
	QByteArray bytes;
	QXmlStreamWriter xml(&bytes);
	const auto number = [](double value) { return QString::number(value, 'g', 15); };
	const double stroke = box.stroke == QLatin1String("none") ? 0 : box.strokeWidth;
	// Include the outside half of the stroke instead of clipping the border.
	const double padding = stroke; // Also accommodates miter joins at rectangle corners.
	xml.writeStartDocument();
	xml.writeStartElement(QStringLiteral("svg"));
	xml.writeDefaultNamespace(QStringLiteral("http://www.w3.org/2000/svg"));
	xml.writeAttribute(QStringLiteral("width"), number(box.width + padding * 2));
	xml.writeAttribute(QStringLiteral("height"), number(box.height + padding * 2));
	xml.writeAttribute(QStringLiteral("viewBox"), QStringLiteral("%1 %2 %3 %4").arg(number(-padding), number(-padding), number(box.width + padding * 2), number(box.height + padding * 2)));
	xml.writeEmptyElement(QStringLiteral("rect"));
	xml.writeAttribute(QStringLiteral("width"), number(box.width));
	xml.writeAttribute(QStringLiteral("height"), number(box.height));
	xml.writeAttribute(QStringLiteral("fill"), box.fill);
	xml.writeAttribute(QStringLiteral("fill-opacity"), number(box.fillOpacity));
	xml.writeAttribute(QStringLiteral("stroke"), stroke > 0 ? box.stroke : QStringLiteral("none"));
	xml.writeAttribute(QStringLiteral("stroke-width"), number(stroke));
	xml.writeAttribute(QStringLiteral("stroke-opacity"), number(box.strokeOpacity));
	xml.writeAttribute(QStringLiteral("stroke-linejoin"), box.strokeJoin == 1 ? QStringLiteral("round") : box.strokeJoin == 2 ? QStringLiteral("bevel") : QStringLiteral("miter"));
	xml.writeEndElement();
	xml.writeEndDocument();
	return bytes;
}

bool validImage(const ImageAsset& image)
{
	if (!validImageDisplayWidth(image)) return false;
	if (image.mediaType == QLatin1String("image/svg+xml"))
	{
		// Only our typed, canonical rectangle serialization is accepted. Arbitrary
		// SVG, scripts, references and externally supplied XML are never trusted.
		const auto canonical = image.rectangle ? rectangleBytes(*image.rectangle) : QByteArray();
		return !canonical.isEmpty() && image.data == canonical;
	}
	if (image.rectangle)
		return false;
	if (image.data.isEmpty() || (image.mediaType != QLatin1String("image/png") &&
		image.mediaType != QLatin1String("image/jpeg")))
		return false;
	QBuffer buffer;
	buffer.setData(image.data);
	if (!buffer.open(QIODevice::ReadOnly))
		return false;
	QImageReader reader(&buffer);
	if (!reader.canRead())
		return false;
	const QByteArray format = reader.format().toLower();
	if (image.mediaType == QLatin1String("image/png") && format != QByteArrayLiteral("png"))
		return false;
	if (image.mediaType == QLatin1String("image/jpeg") &&
		format != QByteArrayLiteral("jpeg") && format != QByteArrayLiteral("jpg"))
		return false;
	return !reader.read().isNull();
}

constexpr qint64 maxCoverBytes = 32 * 1024 * 1024;

QString coverImageFileName(const Cover& cover)
{
	return cover.image.mediaType == QLatin1String("image/png") ? QStringLiteral("cover.png") : QStringLiteral("cover.jpg");
}

QString inspectCover(const Cover& cover, QSize* pixelSize = nullptr)
{
	if (cover.altText.size() > 4096 || !validXmlText(cover.altText) ||
		cover.altText.contains(QChar::ObjectReplacementCharacter))
		return QStringLiteral("The optional cover description must be valid text, at most 4096 UTF-16 units.");
	if (cover.image.data.isEmpty() || cover.image.data.size() > maxCoverBytes)
		return QStringLiteral("The cover image must be non-empty and no larger than 32 MiB.");
	if (cover.image.mediaType != QLatin1String("image/png") && cover.image.mediaType != QLatin1String("image/jpeg"))
		return QStringLiteral("Only a precomposed PNG or JPEG cover is supported.");
	QBuffer buffer;
	buffer.setData(cover.image.data);
	if (!buffer.open(QIODevice::ReadOnly))
		return QStringLiteral("The cover image cannot be inspected.");
	QImageReader reader(&buffer);
	reader.setDecideFormatFromContent(true);
	const auto format = reader.format().toLower();
	if ((cover.image.mediaType == QLatin1String("image/png") && format != QByteArrayLiteral("png")) ||
		(cover.image.mediaType == QLatin1String("image/jpeg") && format != QByteArrayLiteral("jpeg") && format != QByteArrayLiteral("jpg")))
		return QStringLiteral("The cover image bytes do not match the declared PNG/JPEG media type.");
	const auto size = reader.size();
	if (!size.isValid() || size.width() > 16384 || size.height() > 16384 || qint64(size.width()) * size.height() > 40000000)
		return QStringLiteral("The cover must have valid dimensions: at most 16384 pixels per side and 40 million pixels.");
	if (reader.read().isNull())
		return QStringLiteral("The cover is not a decodable PNG or JPEG.");
	if (pixelSize)
		*pixelSize = size;
	return {};
}

bool validParagraphMetrics(const Block& block, bool authoredLists)
{
	const ParagraphMetrics& metrics = block.metrics;
	return validParagraphDistances(metrics) &&
		((block.kind == BlockKind::Paragraph || block.kind == BlockKind::Heading ||
			(authoredLists && (block.kind == BlockKind::BulletItem || block.kind == BlockKind::OrderedItem))) || metrics.isDefault());
}

QString orderedType(OrderedStyle style)
{
	return style == OrderedStyle::LowerRoman ? QStringLiteral("i")
		: style == OrderedStyle::UpperRoman ? QStringLiteral("I")
		: style == OrderedStyle::LowerAlpha ? QStringLiteral("a") : QStringLiteral("A");
}

QString blockLabel(const Block& block)
{
	if (block.kind==BlockKind::Heading && !block.headingOwner.isEmpty())
		for (const auto& box:block.containers) if(box.key==block.headingOwner) return box.headingLabel;
	QString label = block.runs.isEmpty() ? block.text : QString();
	QStringList ownLineDescriptions;
	bool hasOwnLineImage = false;
	for (const auto& run : block.runs) {
		if (run.headingImageBlock) {
			hasOwnLineImage = true;
			if (!run.imageAlt.trimmed().isEmpty()) ownLineDescriptions.append(run.imageAlt);
		} else label += run.imageIndex >= 0 ? run.imageAlt : run.text;
	}
	// Own-line artwork is still described at the image, but must not be
	// concatenated into the chapter title. Image-only headings retain an alt fallback.
	if (hasOwnLineImage) label = (label.trimmed().isEmpty() ? ownLineDescriptions.join(QLatin1Char(' ')) : label).simplified();
	return label.replace(QChar::LineSeparator, QLatin1Char(' '));
}

// Forced line breaks and tabs are content, not paragraph boundaries or raw XML.
void writeText(QXmlStreamWriter& xml, const QString& text)
{
	qsizetype start = 0;
	for (qsizetype end = 0; end < text.size(); ++end)
	{
		const auto ch = text.at(end);
		if (ch != QChar::LineSeparator && ch != QLatin1Char('\t'))
			continue;
		xml.writeCharacters(text.mid(start, end - start));
		if (ch == QChar::LineSeparator)
			xml.writeEmptyElement(QStringLiteral("br"));
		else
		{
			xml.writeStartElement(QStringLiteral("span"));
			xml.writeAttribute(QStringLiteral("class"), QStringLiteral("scribus-tab"));
			xml.writeCharacters(QStringLiteral("\t"));
			xml.writeEndElement();
		}
		start = end + 1;
	}
	xml.writeCharacters(text.mid(start));
}

QString positionTag(TextPosition position)
{
	return position == TextPosition::Superscript ? QStringLiteral("sup") : QStringLiteral("sub");
}

void beginCapUnit(QXmlStreamWriter& xml,const DropCap& cap)
{
	xml.writeStartElement(QStringLiteral("span"));
	xml.writeAttribute(QStringLiteral("class"),QStringLiteral("scribus-dropcap-initial"));
	if(!cap.language.isEmpty()){xml.writeAttribute(QStringLiteral("lang"),cap.language);xml.writeAttribute(QLatin1String(xmlNamespace),QStringLiteral("lang"),cap.language);}
}

bool beginCapRun(QXmlStreamWriter& xml,const QString& text,const DropCap& cap,bool& initialWritten)
{
	if(!cap.enabled()||!cap.preserveCluster||initialWritten||text.isEmpty())return false;
	beginCapUnit(xml,cap);initialWritten=true;return true;
}

void writeCapText(QXmlStreamWriter& xml,const QString& text,const DropCap& cap,bool& initialWritten)
{
	if(!cap.enabled()||!cap.preserveCluster||initialWritten||text.isEmpty()){writeText(xml,text);return;}
	const int end=dropCapInitialEnd(text);
	if(end<=0){writeText(xml,text);return;}
	beginCapUnit(xml,cap);
	writeText(xml,text.left(end));xml.writeEndElement();
	writeText(xml,text.mid(end));initialWritten=true;
}

QString quotedFontFamily(const QString& family)
{
	QString escaped;
	for (QChar ch : family)
		escaped += ch == QLatin1Char('\'') || ch == QLatin1Char('\\')
			? QLatin1Char('\\') + QString::number(ch.unicode(), 16) + QLatin1Char(' ') : QString(ch);
	return QStringLiteral("'%1'").arg(escaped);
}

QString appearanceStyle(const TextAppearance& appearance)
{
	QStringList rules;
	if (!appearance.family.isEmpty())
	{
		rules.append(QStringLiteral("font-family: %1;").arg(quotedFontFamily(appearance.family)));
	}
	if (appearance.size != 0)
		rules.append(QStringLiteral("font-size: %1pt;").arg(appearance.size, 0, 'g', 12));
	if (appearance.tracking != 0)
		rules.append(QStringLiteral("letter-spacing: %1em;").arg(appearance.tracking, 0, 'g', 12));
	if (!appearance.color.isEmpty())
		rules.append(QStringLiteral("color: %1;").arg(appearance.color));
	// Explicit normal values prevent inherited heading/em/strong defaults from
	// changing the requested visual face; semantic roles remain independent.
	if (!appearance.isEmpty())
	{
		rules.append(appearance.bold ? QStringLiteral("font-weight: bold;") : QStringLiteral("font-weight: normal;"));
		rules.append(appearance.italic ? QStringLiteral("font-style: italic;") : QStringLiteral("font-style: normal;"));
	}
	if (appearance.underline || appearance.strike)
		rules.append(QStringLiteral("text-decoration: %1;").arg(appearance.underline && appearance.strike
			? QStringLiteral("underline line-through") : appearance.underline ? QStringLiteral("underline") : QStringLiteral("line-through")));
	if (appearance.allCaps)
		rules.append(QStringLiteral("text-transform: uppercase;"));
	if (appearance.smallCaps)
		rules.append(QStringLiteral("font-variant: small-caps;"));
	return rules.join(QLatin1Char(' '));
}

void writeRunAttributes(QXmlStreamWriter& xml, const TextAppearance& appearance, const QString& language)
{
	if (!appearance.isEmpty()) xml.writeAttribute(QStringLiteral("style"), appearanceStyle(appearance));
	if (!language.isEmpty()) {
		xml.writeAttribute(QStringLiteral("lang"), language);
		xml.writeAttribute(QLatin1String(xmlNamespace), QStringLiteral("lang"), language);
	}
}

QString markerOwnerStyle(const ListMarkerStyle& marker)
{
	if(marker.isEmpty())return {};
	QString result=QStringLiteral("list-style-type: none;");
	// Keep both columns inside the reflow viewport. Negative/absolute marker
	// positioning clips long native labels when the reader narrows its page.
	if(marker.hanging)result+=QStringLiteral(" display: grid; grid-template-columns: fit-content(40%) minmax(0, 1fr); align-items: baseline; column-gap: %1pt;").arg(std::max(0.0,marker.gap),0,'g',12);
	return result;
}

void writeListMarker(QXmlStreamWriter& xml, const QString& label, const ListMarkerStyle& marker,
	TextDirection direction, const QString& classes, bool hidden = false)
{
	xml.writeStartElement(QStringLiteral("bdi"));
	xml.writeAttribute(QStringLiteral("class"), classes);
	xml.writeAttribute(QStringLiteral("dir"), QStringLiteral("ltr"));
	if (hidden) xml.writeAttribute(QStringLiteral("aria-hidden"),QStringLiteral("true"));
	QString style=appearanceStyle(marker.appearance);
	const bool rtl=direction==TextDirection::Rtl;
	style+=QStringLiteral(" position: static; white-space: normal; overflow-wrap: anywhere; min-width: 0; margin-left: %1pt; margin-right: %2pt;")
		.arg(rtl&&(!marker.hanging||marker.gap<0)?marker.gap:0,0,'g',12).arg(!rtl&&(!marker.hanging||marker.gap<0)?marker.gap:0,0,'g',12);
	if(marker.hanging)style+=QStringLiteral(" grid-column: 1;");
	xml.writeAttribute(QStringLiteral("style"),style.trimmed());
	if(!marker.language.isEmpty()){xml.writeAttribute(QStringLiteral("lang"),marker.language);xml.writeAttribute(QLatin1String(xmlNamespace),QStringLiteral("lang"),marker.language);}
	if(marker.position!=TextPosition::Normal)xml.writeStartElement(positionTag(marker.position));
	xml.writeCharacters(label);
	if(marker.position!=TextPosition::Normal)xml.writeEndElement();
	xml.writeEndElement();
}

void beginMarkerBody(QXmlStreamWriter& xml, bool block)
{
	xml.writeStartElement(block ? QStringLiteral("div") : QStringLiteral("span"));
	xml.writeAttribute(QStringLiteral("class"),QStringLiteral("scribus-marker-body"));
	xml.writeAttribute(QStringLiteral("style"),QStringLiteral("display: block; grid-column: 2; min-width: 0; overflow-wrap: anywhere;"));
}

// Called only after validation: Roman 1-3999, alphabetic 1-26, decimal 1-INT_MAX.
QString orderedLabel(qint64 value, OrderedStyle style)
{
	if (style == OrderedStyle::Decimal)
		return QString::number(value);
	if (style == OrderedStyle::LowerAlpha || style == OrderedStyle::UpperAlpha)
		return QString(QChar(static_cast<ushort>((style == OrderedStyle::LowerAlpha ? 'a' : 'A') + value - 1)));
	static constexpr int values[] = { 1000, 900, 500, 400, 100, 90, 50, 40, 10, 9, 5, 4, 1 };
	static const char* const symbols[] = { "M", "CM", "D", "CD", "C", "XC", "L", "XL", "X", "IX", "V", "IV", "I" };
	QString label;
	for (int i = 0; i < 13; ++i)
		while (value >= values[i])
		{
			label += QLatin1String(symbols[i]);
			value -= values[i];
		}
	return style == OrderedStyle::LowerRoman ? label.toLower() : label;
}

QVector<Block> contentBlocks(const Book& book)
{
	auto blocks=book.blocks;
	for(const auto& note:book.notes)blocks+=note.blocks;
	return blocks;
}

bool validBook(const Book& book)
{
	static const QRegularExpression languagePattern(QStringLiteral("^[A-Za-z]{2,8}(?:-[A-Za-z0-9]{1,8})*$"));
	if (book.identifier.trimmed().isEmpty() || book.title.trimmed().isEmpty() ||
		!languagePattern.match(book.language).hasMatch() || book.blocks.isEmpty() || !validChapterSplitLevel(book.chapterSplitLevel))
		return false;
	if (!validTextContainers(book.blocks) || !validInternalLinks(book.blocks) || !validNotes(book.blocks, book.notes) || !validXmlText(book.identifier) || !validXmlText(book.title) ||
		!validXmlText(book.language) || !validXmlText(book.author) || (book.details && !validPublicationDetails(*book.details)) ||
		(book.cover && !coverValidationError(*book.cover).isEmpty()))
		return false;
	if (!fontAssetsValidationError(book).isEmpty())
		return false;
	QSet<QString> checkedMasks;
	qint64 maskBytes = 0;
	for (const auto& block : book.blocks)
		for (const auto& box : block.containers)
			if (box.groupPaint && !box.groupPaint->maskPng.isEmpty() && !checkedMasks.contains(box.key))
			{
				checkedMasks.insert(box.key);
				maskBytes += box.groupPaint->maskPng.size();
				if (maskBytes > 16 * 1024 * 1024 || !validImage({box.groupPaint->maskPng, QStringLiteral("image/png")})) return false;
			}
	for(const auto& note:book.notes)if(!note.blocks.isEmpty())
	{
		Book body=book;body.blocks=note.blocks;body.images=note.images;body.notes.clear();body.fonts.clear();body.cover.reset();body.chapterSplitLevel=0;
		if(!validBook(body))return false;
	}
	for (const auto& note : book.notes)
		for (const auto& paragraph : note.paragraphs)
			if (!book.preserveTextAppearance && (paragraph.baseFontSize != 0 || (paragraph.listLevel >= 0 && !paragraph.metrics.isDefault())))
				return false;
	for (const auto& block : book.blocks)
		for (const auto& cell : block.table.cells)
			for (const auto& paragraph : cell.paragraphs)
				if (!book.preserveTextAppearance && (paragraph.baseFontSize != 0 || (paragraph.listLevel >= 0 && !paragraph.metrics.isDefault())))
					return false;
	bool hasContent = false;
	QVector<bool> referencedImages(book.images.size(), false);
	BlockKind previousListKind = BlockKind::Paragraph;
	int previousListLevel = 0;
	int previousListStart[maxListDepth] {};
	OrderedStyle previousOrderedStyle[maxListDepth] {};
	BlockKind activeKinds[maxListDepth] {};
	qint64 orderedRunLength[maxListDepth] {};
	QVector<TextContainer> previousContainers;
	for (const Block& block : book.blocks)
	{
		if (!book.preserveTextAppearance && !block.table.borderArtwork.isEmpty()) return false;
		if (!book.preserveTextAppearance)
			for (const auto& box : block.containers) {
				if (box.role != ContainerRole::Box) {
					if (!box.margins.isDefault() || box.baseFontSize != 0) return false;
					continue;
				}
				const auto& a = box.appearance;
				if (!box.paragraphFlow || a.backgroundColor != QLatin1String("transparent") || a.borders ||
					a.topPadding != 0 || a.rightPadding != 0 || a.bottomPadding != 0 || a.leftPadding != 0 ||
					box.fillOpacity != 1 || box.borderOpacity != 1 || box.cornerRadius != 0) return false;
			}
		if (previousContainers != block.containers) {
			previousListKind = BlockKind::Paragraph; previousListLevel = 0;
			std::fill(std::begin(activeKinds), std::end(activeKinds), BlockKind::Paragraph);
		}
		previousContainers = block.containers;
		if (!block.externalLink.isEmpty() && (!validExternalLink(block.externalLink) ||
			block.kind == BlockKind::Image || block.kind == BlockKind::Table || block.text.trimmed().isEmpty() ||
			block.text.contains(QChar::ObjectReplacementCharacter)))
			return false;
		if (!validLineHeight(block.lineHeight) || !validBaseFontSize(block.baseFontSize) ||
			(!book.preserveTextAppearance && block.baseFontSize != 0) ||
			((block.kind == BlockKind::Image || block.kind == BlockKind::Table) && (block.lineHeight != 0 || block.baseFontSize != 0)) ||
			(block.anchorFragment && block.kind != BlockKind::Paragraph) ||
			!validXmlText(block.text) || !validXmlText(block.caption) || !validParagraphMetrics(block, book.preserveTextAppearance) ||
			!validDropCap(block.dropCap) || !normalizeInitialRuns(block.text,block.runs,block.dropCap) ||
			(block.dropCap.enabled() && block.kind != BlockKind::Paragraph && block.kind != BlockKind::Heading) ||
			(block.dropCap.enabled() && !dropCapTextPrecedesImages(block.text)) ||
			!validParagraphBackground(block.backgroundColor) ||
			((block.kind == BlockKind::Image || block.kind == BlockKind::Table) && !block.backgroundColor.isEmpty()) ||
			(block.direction != TextDirection::Ltr && block.direction != TextDirection::Rtl) ||
			(block.alignment != TextAlignment::Left && block.alignment != TextAlignment::Center &&
				block.alignment != TextAlignment::Right && block.alignment != TextAlignment::Justify) ||
			(block.kind == BlockKind::Heading && (block.headingLevel < 1 || block.headingLevel > 6 || block.text.trimmed().isEmpty())) ||
			(block.kind == BlockKind::Heading && blockLabel(block).trimmed().isEmpty()) ||
			(block.runs.isEmpty() && block.text.contains(QChar::ObjectReplacementCharacter)) ||
			(block.kind == BlockKind::Paragraph && block.headingLevel != 0) ||
			(block.kind == BlockKind::Table && (block.headingLevel != 0 || !block.text.isEmpty() || !block.runs.isEmpty() || !validTable(block.table))) ||
			(block.kind != BlockKind::Table && !block.table.isEmpty()) ||
			(block.kind == BlockKind::BulletItem && (block.headingLevel != 0 || block.text.trimmed().isEmpty())) ||
			(block.kind == BlockKind::OrderedItem && (block.headingLevel != 0 || block.text.trimmed().isEmpty())) ||
			(block.kind == BlockKind::Image && (block.headingLevel != 0 ||
				(block.decorative && (!block.text.isEmpty() || !block.caption.isEmpty())) ||
				!block.runs.isEmpty() || block.imageIndex < 0 || block.imageIndex >= book.images.size())) ||
			(block.kind != BlockKind::Paragraph && block.kind != BlockKind::Heading &&
				block.kind != BlockKind::BulletItem && block.kind != BlockKind::OrderedItem &&
				block.kind != BlockKind::Image && block.kind != BlockKind::Table) ||
			(block.kind != BlockKind::Image && block.imageIndex != -1) ||
			(block.kind != BlockKind::Image && block.decorative) ||
			(block.imageWidthPercent < 0 || block.imageWidthPercent > 100) ||
			(block.kind != BlockKind::Image && block.imageWidthPercent != 0) ||
			!validImageAltLanguage(block.imageAltLanguage) ||
			(block.kind != BlockKind::Image && !block.imageAltLanguage.isEmpty()) ||
			(block.captionAlignment != TextAlignment::Left &&
				block.captionAlignment != TextAlignment::Center &&
				block.captionAlignment != TextAlignment::Right &&
				block.captionAlignment != TextAlignment::Justify) ||
			(block.caption.isEmpty() && block.captionAlignment != TextAlignment::Left) ||
			(block.captionSizePercent != 0 && (block.captionSizePercent < 50 || block.captionSizePercent > 200)) ||
			(block.caption.isEmpty() && block.captionSizePercent != 0) ||
			(block.kind != BlockKind::Image && block.captionSizePercent != 0) ||
			(block.kind != BlockKind::Image && !block.caption.isEmpty()) ||
			(!block.caption.isEmpty() && block.caption.trimmed().isEmpty()) ||
			(block.startsList && block.kind != BlockKind::BulletItem && block.kind != BlockKind::OrderedItem) ||
			!validListLabel(block.listLabel) || (block.kind != BlockKind::OrderedItem && !block.listLabel.isEmpty()) ||
			!validListMarkerStyle(block.markerStyle) ||
			(!block.markerStyle.isEmpty() && block.kind!=BlockKind::BulletItem && block.kind!=BlockKind::OrderedItem) ||
			(!block.bulletLabel.isEmpty() && (block.kind != BlockKind::BulletItem || !validBulletSymbol(block.bulletLabel))) ||
			block.listLevel < 0 || block.listLevel >= maxListDepth ||
			(block.kind != BlockKind::BulletItem && block.kind != BlockKind::OrderedItem && block.listLevel != 0) ||
			(block.listLevel > 0 && ((previousListKind != BlockKind::BulletItem && previousListKind != BlockKind::OrderedItem) ||
				block.listLevel > previousListLevel + 1 ||
				block.startsList != (block.kind == BlockKind::OrderedItem
					? previousListKind != BlockKind::OrderedItem || block.listLevel > previousListLevel || block.orderedStyle != previousOrderedStyle[previousListLevel]
					: activeKinds[block.listLevel] != BlockKind::BulletItem || block.listLevel > previousListLevel))) ||
			(block.kind != BlockKind::OrderedItem && (block.listStart != 1 || block.orderedStyle != OrderedStyle::Decimal)) ||
			block.listStart < 1 ||
			(block.orderedStyle != OrderedStyle::Decimal && block.orderedStyle != OrderedStyle::LowerRoman &&
				block.orderedStyle != OrderedStyle::UpperRoman && block.orderedStyle != OrderedStyle::LowerAlpha &&
				block.orderedStyle != OrderedStyle::UpperAlpha) ||
			(block.kind == BlockKind::OrderedItem && previousListKind == BlockKind::OrderedItem &&
				!block.startsList && (block.listStart != previousListStart[block.listLevel] ||
					block.orderedStyle != previousOrderedStyle[block.listLevel])))
			return false;
		if (block.kind == BlockKind::Image)
			referencedImages[block.imageIndex] = true;
		if (block.kind == BlockKind::OrderedItem)
		{
			if (block.listLevel > 0 && block.listLabel.isEmpty())
				for (int ancestor = 0; ancestor < block.listLevel; ++ancestor)
					if (activeKinds[ancestor] != BlockKind::OrderedItem)
						return false;
			qint64& count = orderedRunLength[block.listLevel];
			count = previousListKind == BlockKind::OrderedItem && !block.startsList ? count + 1 : 1;
			const qint64 limit = block.orderedStyle == OrderedStyle::Decimal ? std::numeric_limits<int>::max()
				: block.orderedStyle == OrderedStyle::LowerAlpha || block.orderedStyle == OrderedStyle::UpperAlpha ? 26 : 3999;
			if (block.listStart > limit - count + 1)
				return false;
		}
		for (int depth = block.listLevel + 1; depth < maxListDepth; ++depth)
		{
			orderedRunLength[depth] = 0;
			activeKinds[depth] = BlockKind::Paragraph;
		}
		activeKinds[block.listLevel] = block.kind;
		previousListKind = block.kind;
		previousListLevel = block.listLevel;
		previousListStart[block.listLevel] = block.listStart;
		previousOrderedStyle[block.listLevel] = block.orderedStyle;
		if (!block.runs.isEmpty())
		{
			QString combined;
			for (const InlineRun& run : block.runs)
			{
				if (run.frameBox && (!book.preserveTextAppearance || !validInlineFrameBox(*run.frameBox) || !run.anchor.isEmpty())) return false;
				if ((run.text.isEmpty() && run.anchor.isEmpty()) || !validXmlText(run.text) || !validTextPosition(run.position) || !validTextAppearance(run.appearance) || !validTextLanguage(run.language) ||
					(run.kind != InlineKind::Plain && run.kind != InlineKind::Emphasis && run.kind != InlineKind::Strong))
					return false;
				if (run.imageIndex >= 0)
				{
					if (run.imageIndex >= book.images.size() || run.text != QString(QChar::ObjectReplacementCharacter) || run.position != TextPosition::Normal || !run.appearance.isEmpty() || !run.language.isEmpty() ||
						(run.headingImageBlock && ((block.kind != BlockKind::Heading && !block.headingContinuationLevel) || run.kind != InlineKind::Plain)) ||
						!validXmlText(run.imageAlt) ||
						!validImageAltLanguage(run.imageAltLanguage) ||
						(run.decorative && (!run.imageAlt.isEmpty() || !run.caption.isEmpty())) ||
						(!run.caption.isEmpty() && (!validXmlText(run.caption) || run.caption.trimmed().isEmpty())) ||
						(run.captionAlignment != TextAlignment::Left && run.captionAlignment != TextAlignment::Center &&
							run.captionAlignment != TextAlignment::Right && run.captionAlignment != TextAlignment::Justify) ||
						(run.captionSizePercent != 0 && (run.captionSizePercent < 50 || run.captionSizePercent > 200)) ||
						(run.caption.isEmpty() && (run.captionAlignment != TextAlignment::Left || run.captionSizePercent != 0)) ||
						run.imageWidthPercent < 0 || run.imageWidthPercent > 100)
						return false;
					referencedImages[run.imageIndex] = true;
				}
				else if (run.imageIndex != -1 || run.headingImageBlock || run.text.contains(QChar::ObjectReplacementCharacter) ||
					!run.imageAlt.isEmpty() || !run.imageAltLanguage.isEmpty() || run.decorative || run.imageWidthPercent != 0 || !run.caption.isEmpty() ||
					run.captionAlignment != TextAlignment::Left || run.captionSizePercent != 0)
					return false;
				combined += run.text;
			}
			if (combined != block.text)
				return false;
		}
		hasContent |= block.kind == BlockKind::Image || block.kind == BlockKind::Table || !block.text.trimmed().isEmpty() ||
			std::any_of(block.containers.cbegin(), block.containers.cend(), [](const auto& box) { return box.paints(); });
	}
	if (!hasContent)
		return false;
	for (qsizetype index = 0; index < book.images.size(); ++index)
	{
		if (!referencedImages.at(index) || !validImage(book.images.at(index)))
			return false;
	}
	return true;
}

bool writeFile(const QString& path, const QByteArray& bytes)
{
	QFile file(path);
	return file.open(QIODevice::WriteOnly) && file.write(bytes) == bytes.size() && file.flush();
}

QByteArray containerXml()
{
	QByteArray bytes;
	QXmlStreamWriter xml(&bytes);
	xml.setAutoFormatting(true);
	xml.writeStartDocument();
	xml.writeStartElement(QStringLiteral("container"));
	xml.writeDefaultNamespace(QStringLiteral("urn:oasis:names:tc:opendocument:xmlns:container"));
	xml.writeAttribute(QStringLiteral("version"), QStringLiteral("1.0"));
	xml.writeStartElement(QStringLiteral("rootfiles"));
	xml.writeEmptyElement(QStringLiteral("rootfile"));
	xml.writeAttribute(QStringLiteral("full-path"), QStringLiteral("OEBPS/content.opf"));
	xml.writeAttribute(QStringLiteral("media-type"), QStringLiteral("application/oebps-package+xml"));
	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndDocument();
	return bytes;
}

struct Chapter
{
	qsizetype firstBlock { 0 };
	qsizetype endBlock { 0 };
	QString id;
	QString fileName;
};

bool hasEndnotes(const Book& book)
{
	return std::any_of(book.notes.cbegin(), book.notes.cend(), [](const Note& note) { return note.endnote; });
}

bool noteHasSvg(const Note& note)
{
	return std::any_of(note.images.cbegin(),note.images.cend(),[](const auto& image){return image.mediaType==QLatin1String("image/svg+xml");});
}

bool noteCalledIn(const Note& note,const Book& book,const Chapter& chapter)
{
	for(qsizetype i=chapter.firstBlock;i<chapter.endBlock;++i)
	{
		const auto& block=book.blocks[i];
		for(const auto& run:block.runs)if(run.noteTarget==note.key)return true;
		if(block.kind==BlockKind::Table)for(const auto& cell:block.table.cells)for(const auto& paragraph:cell.paragraphs)for(const auto& run:paragraph.runs)if(run.noteTarget==note.key)return true;
	}
	return false;
}

struct NoteLocation
{
	QString id, callId, href, callHref;
};
using NoteLocations = QHash<QString, NoteLocation>;

void beginNoteCall(QXmlStreamWriter& xml,const NoteLocation& location)
{
	xml.writeStartElement(QStringLiteral("a"));xml.writeAttribute(QStringLiteral("id"),location.callId);
	xml.writeAttribute(QStringLiteral("href"),location.href);xml.writeAttribute(QLatin1String(epubNamespace),QStringLiteral("type"),QStringLiteral("noteref"));
	xml.writeAttribute(QStringLiteral("role"),QStringLiteral("doc-noteref"));
}

QVector<Chapter> splitChapters(const Book& book)
{
	QVector<Chapter> chapters;
	qsizetype firstBlock = 0;
	bool seenChapterHeading = false;
	QSet<QString> chapterGroups;
	for (qsizetype index = 0; index < book.blocks.size(); ++index)
	{
		const Block& block = book.blocks.at(index);
		if (book.chapterSplitLevel == 0 || block.kind != BlockKind::Heading ||
			block.headingLevel < 1 || block.headingLevel > book.chapterSplitLevel)
			continue;
		// A member heading stays in its owning list item. Splitting here would
		// invent another list item/marker and break the content hierarchy.
		if (std::any_of(block.containers.cbegin(),block.containers.cend(),[](const auto& box) {
			return box.role == ContainerRole::ListItem;
		})) continue;
		// A child heading cannot split its enclosing source-heading section.
		const auto outerFlow=std::find_if(block.containers.cbegin(),block.containers.cend(),[](const auto& box){return box.headingLevel>0;});
		if(outerFlow!=block.containers.cend() && outerFlow->key!=block.headingOwner)continue;
		const auto outerGroup = std::find_if(block.containers.cbegin(), block.containers.cend(), [](const auto& box) { return bool(box.groupPaint); });
		if (outerGroup != block.containers.cend() && chapterGroups.contains(outerGroup->key)) continue;
		if (outerGroup != block.containers.cend()) chapterGroups.insert(outerGroup->key);
		qsizetype boundary=index;
		const auto boundaryKey = outerGroup != block.containers.cend() ? outerGroup->key : block.headingOwner;
		if(!boundaryKey.isEmpty())while(boundary>firstBlock &&
			std::any_of(book.blocks[boundary-1].containers.cbegin(),book.blocks[boundary-1].containers.cend(),[&](const auto& box){return box.key==boundaryKey;}))--boundary;
		if (seenChapterHeading)
			chapters.append({ firstBlock, boundary, {}, {} });
		firstBlock = seenChapterHeading ? boundary : firstBlock;
		seenChapterHeading = true;
	}
	chapters.append({ firstBlock, book.blocks.size(), {}, {} });
	for (qsizetype index = 0; index < chapters.size(); ++index)
	{
		chapters[index].id = index == 0 ? QStringLiteral("chapter")
			: QStringLiteral("chapter-%1").arg(index + 1);
		chapters[index].fileName = chapters.at(index).id + QStringLiteral(".xhtml");
	}
	return chapters;
}

QByteArray packageXml(const Book& book, const QVector<Chapter>& chapters)
{
	QByteArray bytes;
	QXmlStreamWriter xml(&bytes);
	xml.setAutoFormatting(true);
	xml.writeStartDocument();
	xml.writeStartElement(QStringLiteral("package"));
	xml.writeDefaultNamespace(QLatin1String(opfNamespace));
	xml.writeNamespace(QLatin1String(dcNamespace), QStringLiteral("dc"));
	xml.writeAttribute(QStringLiteral("version"), QStringLiteral("3.0"));
	xml.writeAttribute(QStringLiteral("unique-identifier"), QStringLiteral("pub-id"));
	// Apple Books requires this EPUB 3 extension to offer the embedded fonts
	// as the publication's original appearance. Readers can still override them.
	// Do not change reader behaviour for the default no-embedded-font export.
	if (!book.fonts.isEmpty())
		xml.writeAttribute(QStringLiteral("prefix"), QStringLiteral("ibooks: http://vocabulary.itunes.apple.com/rdf/ibooks/vocabulary-extensions-1.0/"));
	xml.writeStartElement(QStringLiteral("metadata"));
	xml.writeStartElement(QLatin1String(dcNamespace), QStringLiteral("identifier"));
	xml.writeAttribute(QStringLiteral("id"), QStringLiteral("pub-id"));
	xml.writeCharacters(book.identifier);
	xml.writeEndElement();
	xml.writeTextElement(QLatin1String(dcNamespace), QStringLiteral("title"), book.title);
	xml.writeTextElement(QLatin1String(dcNamespace), QStringLiteral("language"), book.language);
	if (!book.author.trimmed().isEmpty())
		xml.writeTextElement(QLatin1String(dcNamespace), QStringLiteral("creator"), book.author);
	if (book.details)
	{
		const auto& details = *book.details;
		for (const auto& field : {qMakePair(QStringLiteral("publisher"), details.publisher),
			qMakePair(QStringLiteral("description"), details.description), qMakePair(QStringLiteral("rights"), details.rights),
			qMakePair(QStringLiteral("subject"), details.subject)})
			if (!field.second.trimmed().isEmpty())
				xml.writeTextElement(QLatin1String(dcNamespace), field.first, field.second);
	}
	xml.writeStartElement(QStringLiteral("meta"));
	xml.writeAttribute(QStringLiteral("property"), QStringLiteral("dcterms:modified"));
	xml.writeCharacters(QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyy-MM-dd'T'HH:mm:ss'Z'")));
	xml.writeEndElement();
	if (!book.fonts.isEmpty())
	{
		xml.writeStartElement(QStringLiteral("meta"));
		xml.writeAttribute(QStringLiteral("property"), QStringLiteral("ibooks:specified-fonts"));
		xml.writeCharacters(QStringLiteral("true"));
		xml.writeEndElement();
	}
	xml.writeEndElement();
	xml.writeStartElement(QStringLiteral("manifest"));
	xml.writeEmptyElement(QStringLiteral("item"));
	xml.writeAttribute(QStringLiteral("id"), QStringLiteral("nav"));
	xml.writeAttribute(QStringLiteral("href"), QStringLiteral("nav.xhtml"));
	xml.writeAttribute(QStringLiteral("media-type"), QStringLiteral("application/xhtml+xml"));
	xml.writeAttribute(QStringLiteral("properties"), QStringLiteral("nav"));
	xml.writeEmptyElement(QStringLiteral("item"));
	xml.writeAttribute(QStringLiteral("id"), QStringLiteral("styles"));
	xml.writeAttribute(QStringLiteral("href"), QStringLiteral("styles.css"));
	xml.writeAttribute(QStringLiteral("media-type"), QStringLiteral("text/css"));
	for (qsizetype index = 0; index < book.fonts.size(); ++index)
	{
		xml.writeEmptyElement(QStringLiteral("item"));
		xml.writeAttribute(QStringLiteral("id"), QStringLiteral("font-%1").arg(index + 1));
		xml.writeAttribute(QStringLiteral("href"), QStringLiteral("fonts/") + fontFileName(index, book.fonts.at(index)));
		xml.writeAttribute(QStringLiteral("media-type"), book.fonts.at(index).data.startsWith("OTTO") ? QStringLiteral("font/otf") : QStringLiteral("font/ttf"));
	}
	if (book.cover)
	{
		xml.writeEmptyElement(QStringLiteral("item"));
		xml.writeAttribute(QStringLiteral("id"), QStringLiteral("cover"));
		xml.writeAttribute(QStringLiteral("href"), QStringLiteral("cover.xhtml"));
		xml.writeAttribute(QStringLiteral("media-type"), QStringLiteral("application/xhtml+xml"));
		xml.writeEmptyElement(QStringLiteral("item"));
		xml.writeAttribute(QStringLiteral("id"), QStringLiteral("cover-image"));
		xml.writeAttribute(QStringLiteral("href"), QStringLiteral("images/") + coverImageFileName(*book.cover));
		xml.writeAttribute(QStringLiteral("media-type"), book.cover->image.mediaType);
		xml.writeAttribute(QStringLiteral("properties"), QStringLiteral("cover-image"));
	}
	for (const Chapter& chapter : chapters)
	{
		xml.writeEmptyElement(QStringLiteral("item"));
		xml.writeAttribute(QStringLiteral("id"), chapter.id);
		xml.writeAttribute(QStringLiteral("href"), chapter.fileName);
		xml.writeAttribute(QStringLiteral("media-type"), QStringLiteral("application/xhtml+xml"));
		bool containsSvg=false;
		for (qsizetype index = chapter.firstBlock; index < chapter.endBlock; ++index)
		{
			const auto& block = book.blocks.at(index);
			containsSvg |= block.kind == BlockKind::Image && book.images.at(block.imageIndex).mediaType == QLatin1String("image/svg+xml");
			for (const auto& run : block.runs)
				containsSvg |= run.imageIndex >= 0 && book.images.at(run.imageIndex).mediaType == QLatin1String("image/svg+xml");
		}
		for(const auto& note:book.notes)containsSvg|=!note.endnote&&noteHasSvg(note)&&noteCalledIn(note,book,chapter);
		if(containsSvg)xml.writeAttribute(QStringLiteral("properties"),QStringLiteral("svg"));
	}
	for (qsizetype index = 0; index < book.images.size(); ++index)
	{
		const ImageAsset& image = book.images.at(index);
		xml.writeEmptyElement(QStringLiteral("item"));
		xml.writeAttribute(QStringLiteral("id"), QStringLiteral("image-%1").arg(index + 1));
		xml.writeAttribute(QStringLiteral("href"), QStringLiteral("images/") + imageFileName(index, image));
		xml.writeAttribute(QStringLiteral("media-type"), image.mediaType);
	}
	for(qsizetype n=0;n<book.notes.size();++n)for(qsizetype i=0;i<book.notes[n].images.size();++i)
	{
		const auto& image=book.notes[n].images[i];const auto prefix=QStringLiteral("epub-note-%1-").arg(n+1);
		xml.writeEmptyElement(QStringLiteral("item"));
		xml.writeAttribute(QStringLiteral("id"),prefix+QStringLiteral("image-%1").arg(i+1));
		xml.writeAttribute(QStringLiteral("href"),QStringLiteral("images/")+prefix+imageFileName(i,image));
		xml.writeAttribute(QStringLiteral("media-type"),image.mediaType);
	}
	if (hasEndnotes(book))
	{
		xml.writeEmptyElement(QStringLiteral("item"));
		xml.writeAttribute(QStringLiteral("id"), QStringLiteral("endnotes"));
		xml.writeAttribute(QStringLiteral("href"), QStringLiteral("notes.xhtml"));
		xml.writeAttribute(QStringLiteral("media-type"), QStringLiteral("application/xhtml+xml"));
		if(std::any_of(book.notes.cbegin(),book.notes.cend(),[](const auto& note){return note.endnote&&noteHasSvg(note);}))xml.writeAttribute(QStringLiteral("properties"),QStringLiteral("svg"));
	}
	xml.writeEndElement();
	xml.writeStartElement(QStringLiteral("spine"));
	if (book.cover)
	{
		xml.writeEmptyElement(QStringLiteral("itemref"));
		xml.writeAttribute(QStringLiteral("idref"), QStringLiteral("cover"));
	}
	for (const Chapter& chapter : chapters)
	{
		xml.writeEmptyElement(QStringLiteral("itemref"));
		xml.writeAttribute(QStringLiteral("idref"), chapter.id);
	}
	if (hasEndnotes(book))
	{
		xml.writeEmptyElement(QStringLiteral("itemref"));
		xml.writeAttribute(QStringLiteral("idref"), QStringLiteral("endnotes"));
	}
	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndDocument();
	return bytes;
}

QString dropCapAppearanceStyle(const TextAppearance& a)
{
	QString css = appearanceStyle(a);
	// A named effect replaces inherited appearance, including normal values.
	// Unlike ordinary inline spans, it must not accidentally inherit a heading
	// or opening run's case/tracking when its own resolved value is normal.
	if (a.tracking == 0) css += QStringLiteral(" letter-spacing: 0em;");
	if (!a.allCaps) css += QStringLiteral(" text-transform: none;");
	if (!a.smallCaps) css += QStringLiteral(" font-variant: normal;");
	if (!a.underline && !a.strike) css += QStringLiteral(" text-decoration: none;");
	return css;
}

QString dropCapClass(const DropCap& cap, double baseFontSize)
{
	if (!cap.enabled()) return {};
	QString gap = QString::number(cap.gap, 'f', 6); gap.replace(QLatin1Char('.'), QLatin1Char('_'));
	QString name = QStringLiteral(" scribus-dropcap dc-%1-%2").arg(cap.lines).arg(gap);
	if(cap.preserveCluster)name+=QStringLiteral("-cluster");
	if(cap.hangLimit>0)name+=QStringLiteral("-hang-")+QString::fromLatin1(QCryptographicHash::hash(
		(QString::number(cap.hangLimit,'g',17)+":"+QString::number(cap.hangAdvance,'g',17)).toUtf8(),QCryptographicHash::Sha256).toHex());
	if (!cap.appearance.isEmpty())
		name += QLatin1Char('-') + QString::fromLatin1(QCryptographicHash::hash(
			(dropCapAppearanceStyle(cap.appearance) + QString::number(baseFontSize, 'g', 12)).toUtf8(), QCryptographicHash::Sha256).toHex());
	return name;
}

QString textContainerStyle(const TextContainer& box)
{
	const auto rgba = [](const QString& color, double opacity) {
		if (color == QLatin1String("transparent") || opacity == 1) return color;
		const QColor rgb(color);
		return QStringLiteral("rgba(%1, %2, %3, %4)").arg(rgb.red()).arg(rgb.green()).arg(rgb.blue()).arg(opacity, 0, 'g', 12);
	};
	if (box.groupPaint)
	{
		const auto& paint = *box.groupPaint;
		static const char* const modes[] = {"normal", "darken", "lighten", "multiply", "screen", "overlay", "hard-light", "soft-light",
			"difference", "exclusion", "color-dodge", "color-burn", "hue", "saturation", "color", "luminosity"};
		QString result = QStringLiteral("display: flow-root; max-width: 100%; opacity: %1; mix-blend-mode: %2;")
			.arg(paint.opacity, 0, 'g', 12).arg(QLatin1String(modes[paint.blendMode]));
		if (paint.shadow)
			result += QStringLiteral(" filter: drop-shadow(%1pt %2pt %3pt %4);")
				.arg(paint.shadowX, 0, 'g', 12).arg(paint.shadowY, 0, 'g', 12).arg(paint.shadowBlur, 0, 'g', 12)
				.arg(rgba(paint.shadowColor, paint.shadowOpacity));
		if (!paint.maskPng.isEmpty())
		{
			const auto url = QStringLiteral("url('data:image/png;base64,%1')").arg(QString::fromLatin1(paint.maskPng.toBase64()));
			result += QStringLiteral(" mask-image: %1; -webkit-mask-image: %1; mask-mode: alpha; mask-repeat: no-repeat; -webkit-mask-repeat: no-repeat; mask-size: 100% 100%; -webkit-mask-size: 100% 100%;").arg(url);
		}
		return result;
	}
	const auto& a = box.appearance;
	QString result = QStringLiteral("box-sizing: border-box; max-width: 100%; min-height: 1em; background-color: %1; padding: %2pt %3pt %4pt %5pt; border-radius: %6pt;")
		.arg(rgba(a.backgroundColor, box.fillOpacity)).arg(a.topPadding, 0, 'g', 12).arg(a.rightPadding, 0, 'g', 12)
		.arg(a.bottomPadding, 0, 'g', 12).arg(a.leftPadding, 0, 'g', 12).arg(box.cornerRadius, 0, 'g', 12);
	if (a.borders) {
		const auto border = [&](const char* side, const TableEdge& edge) {
			result += QStringLiteral(" border-%1: %2pt %3 %4;").arg(QLatin1String(side)).arg(edge.width, 0, 'g', 12)
				.arg(edge.style == TableEdgeStyle::None ? QStringLiteral("none") : edge.style == TableEdgeStyle::Solid ? QStringLiteral("solid") : edge.style == TableEdgeStyle::Dashed ? QStringLiteral("dashed") : QStringLiteral("dotted"), rgba(edge.color, box.borderOpacity));
		};
		border("top", a.borders->top); border("right", a.borders->right); border("bottom", a.borders->bottom); border("left", a.borders->left);
	}
	if (box.paragraphFlow)
		result += QStringLiteral(" display: flow-root; margin-left: %1pt; margin-right: %2pt; margin-top: %3pt; margin-bottom: %4pt;")
			.arg(box.margins.leftIndent, 0, 'g', 12).arg(box.margins.rightIndent, 0, 'g', 12)
			.arg(box.margins.spaceBefore, 0, 'g', 12).arg(box.margins.spaceAfter, 0, 'g', 12);
	return result;
}

QByteArray stylesheet(const Book& book)
{
	QByteArray fontRules;
	if(std::any_of(book.blocks.cbegin(),book.blocks.cend(),[](const auto& b){return !b.headingOwner.isEmpty();})){
		fontRules+=".scribus-heading-fragment { margin-top:0; margin-bottom:0; }\n";
		const double sizes[]={2,1.5,1.17,1,.83,.67};
		for(int level=1;level<=6;++level)fontRules+=QStringLiteral(".scribus-heading-continuation-%1 { font-size:%2em; font-weight:bold; }\n").arg(level).arg(sizes[level-1]).toUtf8();
	}
	QMap<QString, QPair<DropCap, double>> caps;
	if (std::any_of(book.blocks.cbegin(), book.blocks.cend(), [](const auto& block) {
		return std::any_of(block.runs.cbegin(), block.runs.cend(), [](const auto& run) { return run.headingImageBlock; });
	}))
		fontRules += ".scribus-inline-figure.scribus-heading-image { display: block; clear: both; max-width: 100%; }\n";
	const auto remember = [&](const DropCap& cap, double base) { if (cap.enabled()) caps.insert(dropCapClass(cap, base).section(QLatin1Char(' '), -1), {cap, base}); };
	if (std::any_of(book.blocks.cbegin(),book.blocks.cend(),[](const auto& block) {
		return std::any_of(block.containers.cbegin(),block.containers.cend(),[](const auto& box) {return box.role != ContainerRole::Box;});
	}))
		fontRules += ".scribus-flow-list, .scribus-flow-list.scribus-authored-list { list-style-position: outside; }\n"
			".scribus-flow-item::after { content: \"\"; display: block; clear: both; }\n"
			".scribus-flow-labelled { list-style-type: none; position: relative; }\n"
			".scribus-flow-label { position: absolute; right: 100%; margin-right: 0.35em; white-space: nowrap; }\n"
			"li[dir=rtl] > .scribus-flow-label { left: 100%; right: auto; margin-right: 0; margin-left: 0.35em; }\n";
	for (const auto& block : book.blocks) {
		remember(block.dropCap, block.baseFontSize);
		for (const auto& cell : block.table.cells) for (const auto& paragraph : cell.paragraphs) remember(paragraph.dropCap, paragraph.baseFontSize);
	}
	for (const auto& block : book.blocks)
		if (std::any_of(block.table.cells.cbegin(), block.table.cells.cend(), [](const auto& cell) {
			return std::any_of(cell.paragraphs.cbegin(), cell.paragraphs.cend(), [](const auto& p) { return p.listLevel >= 0; });
		})) {
			fontRules += ".scribus-cell-list { list-style: none; margin: 0; padding: 0; }\n.scribus-cell-list > li > p { margin-top: 0; margin-bottom: 0; }\n";
			break;
		}
	if (std::any_of(book.blocks.cbegin(),book.blocks.cend(),[](const auto& b) { return !b.table.borderArtwork.isEmpty(); }))
		fontRules += ".scribus-grid-border { display: none; }\n.scribus-grid-compatibility-note { display: block; }\n"
			"caption.scribus-grid-compatibility-note { display: table-caption; }\n"
			"@supports (display: grid) and (display: contents) {\n"
			"div.scribus-interleaved-grid { display: grid; grid-template-columns: repeat(var(--scribus-grid-columns), minmax(0, 1fr)); grid-auto-rows: minmax(1em, auto); position: relative; gap: 0; }\n"
			"table.scribus-grid-border-table, .scribus-grid-border-table > thead, .scribus-grid-border-table > tbody, .scribus-grid-border-table tr, .scribus-grid-border-table th, .scribus-grid-border-table td { display: contents; }\n"
			".scribus-grid-cell-content { min-width: 0; display: flex; flex-direction: column; justify-content: var(--scribus-cell-justify, flex-start); }\n"
			".scribus-grid-border-table .scribus-grid-border { display: block; }\n"
			".scribus-grid-compatibility-note, caption.scribus-grid-compatibility-note { display: none; }\n}\n";
	for (const auto& note : book.notes) for (const auto& paragraph : note.paragraphs) remember(paragraph.dropCap, paragraph.baseFontSize);
	for (auto it = caps.cbegin(); it != caps.cend(); ++it) {
		const auto& cap = it->first;
		const auto initial=cap.preserveCluster?QStringLiteral(" .scribus-dropcap-initial"):QStringLiteral("::first-letter");
		fontRules += QStringLiteral(".%1%4 { float: left; font-size: %2em; line-height: 1; margin-right: %3pt; -webkit-initial-letter: %2; initial-letter: %2; }\n.%1[dir=rtl]%4 { float: right; margin-right: 0; margin-left: %3pt; }\n")
			.arg(it.key()).arg(cap.lines).arg(cap.gap, 0, 'f', 6).arg(initial).toUtf8();
		if(cap.hangLimit>0){
			const auto hang=QStringLiteral("calc(-1 * min(%1pt, calc(%2em + %3pt)))")
				.arg(cap.hangLimit,0,'g',17).arg(cap.hangAdvance,0,'g',17).arg(cap.gap,0,'g',17);
			fontRules+=QStringLiteral(".%1%4 { margin-left: %2; }\n.%1[dir=rtl]%4 { margin-right: %2; margin-left: %3pt; }\n")
				.arg(it.key(),hang).arg(cap.gap,0,'g',17).arg(initial).toUtf8();
		}
		if (!cap.appearance.isEmpty()) {
			QString style = dropCapAppearanceStyle(cap.appearance);
			// The native shaper can give the opening run the effect style's point
			// size. Do not multiply that already-large run size by the line count.
			// Use the actual authored paragraph base, independently for each host.
			if (it->second > 0) style += QStringLiteral(" font-size: %1pt;").arg(it->second * cap.lines, 0, 'g', 12);
			fontRules += QStringLiteral(".%1%3 { %2 }\n").arg(it.key(), style,initial).toUtf8();
		}
		if(cap.preserveCluster&&it->second>0)fontRules+=QStringLiteral(".%1 .scribus-dropcap-initial { font-size: %2pt; max-width: 100%; overflow-wrap: anywhere; }\n").arg(it.key()).arg(it->second*cap.lines,0,'g',12).toUtf8();
	}
	if (!caps.isEmpty()) fontRules += ".scribus-dropcap::after { content: \"\"; display: block; clear: both; }\n";
	for (qsizetype index = 0; index < book.fonts.size(); ++index)
	{
		const auto& font = book.fonts.at(index);
		fontRules += QStringLiteral("@font-face { font-family: %1; src: url('fonts/%2') format('%3'); font-weight: %4; font-style: %5; }\n")
			.arg(quotedFontFamily(font.family), fontFileName(index, font), font.data.startsWith("OTTO") ? QStringLiteral("opentype") : QStringLiteral("truetype"))
			.arg(font.bold ? 700 : 400).arg(font.italic ? QStringLiteral("italic") : QStringLiteral("normal")).toUtf8();
	}
	QByteArray noteRules;
	if(std::any_of(book.notes.cbegin(),book.notes.cend(),[](const auto& note){return !note.blocks.isEmpty();}))
		noteRules=".scribus-note-content .scribus-inline-figure { margin-inline: 0.25em; }\n"
			".scribus-note-content .scribus-flow-list, .scribus-note-content .scribus-flow-list.scribus-authored-list { list-style-position: inside; }\n"
			".scribus-note-content .scribus-flow-label { position: static; float: left; max-width: 100%; white-space: normal; overflow-wrap: anywhere; margin: 0 0.35em 0 0; }\n"
			".scribus-note-content li[dir=rtl] > .scribus-flow-label { float: right; margin: 0 0 0 0.35em; }\n";
	return fontRules + QByteArrayLiteral(".scribus-align-left { text-align: left; }\n"
		".scribus-align-center { text-align: center; }\n"
		".scribus-align-right { text-align: right; }\n"
		".scribus-align-justify { text-align: justify; }\n"
		"figure img { max-width: 100%; height: auto; }\n"
		"main.scribus-cover { margin: 0; break-inside: avoid; page-break-inside: avoid; }\n"
		"main.scribus-cover img { display: block; max-width: 100%; max-height: 100vh; width: auto; height: auto; margin: 0 auto; }\n"
		"img.scribus-inline-image { max-width: 100%; height: auto; vertical-align: baseline; }\n"
		".scribus-inline-figure { display: inline-block; max-width: 100%; vertical-align: baseline; }\n"
		".scribus-inline-caption { display: block; }\n"
		".scribus-tab { white-space: pre-wrap; }\n"
		"p.scribus-anchor-fragment { margin-top: 0; margin-bottom: 0; }\n"
		"p.scribus-table-cell { white-space: pre-wrap; }\n"
		".scribus-authored-list { margin: 0; padding: 0; list-style-position: inside; }\n"
		".scribus-note p { white-space: pre-wrap; }\n"
		"ul.scribus-note-list { list-style-type: disc; }\n"
		".scribus-note-list > li > p { margin-top: 0; margin-bottom: 0; }\n"
		".scribus-note-list.scribus-authored-list { list-style-position: outside; }\n"
		"ol.scribus-note-numbered { list-style: none; }\n"
		"li.scribus-note-custom-bullet { list-style-type: none; }\n"
		"li.scribus-custom-bullet { list-style-type: none; }\n"
		".scribus-endnotes-list { list-style: none; padding: 0; }\n") + noteRules;
}

QString alignmentClass(TextAlignment alignment)
{
	switch (alignment)
	{
		case TextAlignment::Left: return QStringLiteral("scribus-align-left");
		case TextAlignment::Center: return QStringLiteral("scribus-align-center");
		case TextAlignment::Right: return QStringLiteral("scribus-align-right");
		case TextAlignment::Justify: return QStringLiteral("scribus-align-justify");
	}
	return {};
}

QString paragraphMetricsStyle(const ParagraphMetrics& metrics, TextDirection direction)
{
	if (metrics.isDefault())
		return {};
	const auto pt = [](double value) { return QString::number(value, 'f', 6) + QStringLiteral("pt"); };
	const double physicalLeft = direction == TextDirection::Rtl ? metrics.rightIndent : metrics.leftIndent;
	const double physicalRight = direction == TextDirection::Rtl ? metrics.leftIndent : metrics.rightIndent;
	return QStringLiteral("margin-left:%1; margin-right:%2; text-indent:%3; margin-top:%4; margin-bottom:%5")
		.arg(pt(physicalLeft), pt(physicalRight), pt(metrics.firstLineIndent),
			pt(metrics.spaceBefore), pt(metrics.spaceAfter));
}

QString paragraphBackgroundStyle(const QString& color, bool empty)
{
	if (color.isEmpty()) return {};
	return QStringLiteral("background-color: %1;").arg(color) +
		(empty && color != QLatin1String("transparent") ? QStringLiteral(" min-height: 1em;") : QString());
}

void writeTableBorderArtwork(QXmlStreamWriter& xml, const TableBorderArtwork& edge, bool rtl, const QString& gridPlacement)
{
	// Grid backgrounds fragment with the text-sized grid item. Absolute SVG
	// viewports can disappear after the first reader page of a tall row.
	const bool vertical = edge.side % 2;
	const double widest = edge.strokes.first().width;
	QStringList images, sizes, positions;
	const QString side = QStringList{"top","right","bottom","left"}[edge.side];
	for (auto it = edge.strokes.crbegin(); it != edge.strokes.crend(); ++it)
	{
		QString image;
		if (it->dashes.isEmpty()) image = QStringLiteral("linear-gradient(%1, %1)").arg(it->color);
		else {
			QStringList stops; double position = 0;
			for (int dash = 0; dash < it->dashes.size(); ++dash) {
				const auto color = dash % 2 ? QStringLiteral("transparent") : it->color;
				stops.append(QStringLiteral("%1 %2pt").arg(color).arg(position,0,'g',12));
				position += it->dashes[dash];
				stops.append(QStringLiteral("%1 %2pt").arg(color).arg(position,0,'g',12));
			}
			image = QStringLiteral("repeating-linear-gradient(to %1, %2)").arg(vertical ? QStringLiteral("bottom") : rtl ? QStringLiteral("left") : QStringLiteral("right"),stops.join(QStringLiteral(", ")));
		}
		images.append(image);
		sizes.append(vertical ? QStringLiteral("%1pt 100%").arg(it->width,0,'g',12) : QStringLiteral("100% %1pt").arg(it->width,0,'g',12));
		const auto inset = QString::number((widest-it->width)/2,'g',12);
		positions.append(vertical ? QStringLiteral("%1 %2pt top 0pt").arg(side,inset) : QStringLiteral("left 0pt %1 %2pt").arg(side,inset));
	}
	xml.writeStartElement(QStringLiteral("div"));
	xml.writeAttribute(QStringLiteral("class"), QStringLiteral("scribus-grid-border"));
	xml.writeAttribute(QStringLiteral("aria-hidden"), QStringLiteral("true"));
	xml.writeAttribute(QStringLiteral("style"), QStringLiteral("min-width: 0; min-height: 0; pointer-events: none; z-index: 1; margin-%1: -%2pt; background-image: %3; background-size: %4; background-position: %5; background-repeat: no-repeat;")
		.arg(side).arg(widest/2,0,'g',12).arg(images.join(QStringLiteral(", ")),sizes.join(QStringLiteral(", ")),positions.join(QStringLiteral(", ")))+gridPlacement);
	xml.writeEndElement();
}

QString shadedParagraphStyle(const ParagraphMetrics& metrics, TextDirection direction, const QString& color, bool empty, double lineHeight = 0, double baseFontSize = 0)
{
	QString style = paragraphMetricsStyle(metrics, direction);
	const auto shading = paragraphBackgroundStyle(color, empty);
	if (!shading.isEmpty()) style += (style.isEmpty() ? QString() : QStringLiteral("; ")) + shading;
	if (lineHeight > 0) style += (style.isEmpty() ? QString() : QStringLiteral("; ")) + QStringLiteral("line-height:%1").arg(lineHeight, 0, 'g', 12);
	if (baseFontSize > 0) style += (style.isEmpty() ? QString() : QStringLiteral("; ")) + QStringLiteral("font-size:%1pt").arg(baseFontSize, 0, 'g', 12);
	return style;
}

void beginXhtml(QXmlStreamWriter& xml, const Book& book, const QString& documentTitle, bool contentDocument)
{
	xml.setAutoFormatting(true);
	xml.writeStartDocument();
	xml.writeStartElement(QStringLiteral("html"));
	xml.writeDefaultNamespace(QLatin1String(xhtmlNamespace));
	xml.writeNamespace(QLatin1String(epubNamespace), QStringLiteral("epub"));
	xml.writeAttribute(QStringLiteral("lang"), book.language);
	xml.writeAttribute(QLatin1String(xmlNamespace), QStringLiteral("lang"), book.language);
	xml.writeStartElement(QStringLiteral("head"));
	xml.writeEmptyElement(QStringLiteral("meta"));
	xml.writeAttribute(QStringLiteral("charset"), QStringLiteral("utf-8"));
	xml.writeTextElement(QStringLiteral("title"), documentTitle);
	if (contentDocument)
	{
		xml.writeEmptyElement(QStringLiteral("link"));
		xml.writeAttribute(QStringLiteral("rel"), QStringLiteral("stylesheet"));
		xml.writeAttribute(QStringLiteral("type"), QStringLiteral("text/css"));
		xml.writeAttribute(QStringLiteral("href"), QStringLiteral("styles.css"));
	}
	xml.writeEndElement();
	xml.writeStartElement(QStringLiteral("body"));
}

void writeNoteParagraph(QXmlStreamWriter& xml, const NoteParagraph& paragraph, bool tableCell = false,const NoteLocations* references=nullptr)
{
	bool initialWritten=false;
	xml.writeStartElement(QStringLiteral("p"));
	xml.writeAttribute(QStringLiteral("dir"), paragraph.direction == TextDirection::Rtl ? QStringLiteral("rtl") : QStringLiteral("ltr"));
	xml.writeAttribute(QStringLiteral("class"), (tableCell ? QStringLiteral("scribus-table-cell ") : QString()) + alignmentClass(paragraph.alignment) + dropCapClass(paragraph.dropCap, paragraph.baseFontSize));
	auto spacing = shadedParagraphStyle(paragraph.metrics, paragraph.direction, paragraph.backgroundColor, paragraph.text.isEmpty(), paragraph.lineHeight, paragraph.baseFontSize);
	if(!paragraph.markerStyle.isEmpty())spacing+=QStringLiteral("; ")+markerOwnerStyle(paragraph.markerStyle);
	if (!spacing.isEmpty())
		xml.writeAttribute(QStringLiteral("style"), spacing);
	if (paragraph.ordered || !paragraph.bulletLabel.isEmpty() || (paragraph.listLevel>=0 && !paragraph.markerStyle.isEmpty()))
	{
		if(!paragraph.markerStyle.isEmpty())
			writeListMarker(xml,paragraph.ordered?paragraph.listLabel:(paragraph.bulletLabel.isEmpty()?QString(QChar(0x2022)):paragraph.bulletLabel),paragraph.markerStyle,paragraph.direction,
				paragraph.ordered?QStringLiteral("scribus-note-number-label"):QStringLiteral("scribus-note-bullet-label"));
		else {
		xml.writeStartElement(QStringLiteral("bdi"));
		xml.writeAttribute(QStringLiteral("class"), paragraph.ordered ? QStringLiteral("scribus-note-number-label") : QStringLiteral("scribus-note-bullet-label"));
		xml.writeAttribute(QStringLiteral("dir"), QStringLiteral("ltr")); // Isolate markers from adjacent RTL body text.
		xml.writeCharacters(paragraph.ordered ? paragraph.listLabel : paragraph.bulletLabel);
		xml.writeEndElement();
		}
		xml.writeCharacters(QStringLiteral(" ")); // Separate outside the isolate, including when its visual side is RTL.
	}
	if(paragraph.markerStyle.hanging)beginMarkerBody(xml,false);
	if (!paragraph.externalLink.isEmpty())
	{
		xml.writeStartElement(QStringLiteral("a"));
		xml.writeAttribute(QStringLiteral("href"), paragraph.externalLink);
	}
	if (paragraph.runs.isEmpty())
		writeCapText(xml, paragraph.text,paragraph.dropCap,initialWritten);
	else
		for (const auto& run : paragraph.runs)
		{
			const bool initialRun=beginCapRun(xml,run.text,paragraph.dropCap,initialWritten);
			if(!run.noteTarget.isEmpty()&&references)beginNoteCall(xml,references->value(run.noteTarget));
			if (run.kind != InlineKind::Plain)
				xml.writeStartElement(run.kind == InlineKind::Strong ? QStringLiteral("strong") : QStringLiteral("em"));
			if (!run.appearance.isEmpty() || !run.language.isEmpty())
			{
				xml.writeStartElement(QStringLiteral("span"));
				writeRunAttributes(xml, run.appearance, run.language);
			}
			if (run.position != TextPosition::Normal)
				xml.writeStartElement(positionTag(run.position));
			writeCapText(xml, run.text,paragraph.dropCap,initialWritten);
			if (run.position != TextPosition::Normal)
				xml.writeEndElement();
			if (!run.appearance.isEmpty() || !run.language.isEmpty())
				xml.writeEndElement();
			if (run.kind != InlineKind::Plain)
				xml.writeEndElement();
			if(!run.noteTarget.isEmpty()&&references)xml.writeEndElement();
			if(initialRun)xml.writeEndElement();
		}
	if (!paragraph.externalLink.isEmpty())
		xml.writeEndElement();
	if(paragraph.markerStyle.hanging)xml.writeEndElement();
	xml.writeEndElement();
}

void writeNoteBody(QXmlStreamWriter& xml, const Note& note, bool preserveAppearance, bool tableCell = false,const NoteLocations* references=nullptr)
{
	QVector<bool> lists;
	const auto closeLevel = [&]() {
		xml.writeEndElement(); // li
		xml.writeEndElement(); // ul/ol
		lists.removeLast();
	};
	for (const auto& paragraph : note.paragraphs)
	{
		if (paragraph.listLevel < 0)
		{
			while (!lists.isEmpty())
				closeLevel();
			writeNoteParagraph(xml, paragraph, tableCell,references);
			continue;
		}
		const int target = paragraph.listLevel + 1;
		while (lists.size() > target)
			closeLevel();
		if (lists.size() == target && lists.last() != paragraph.ordered)
			closeLevel();
		if (lists.size() < target)
		{
			// Validation ensures at most one new level, nested inside its parent li.
			xml.writeStartElement(paragraph.ordered ? QStringLiteral("ol") : QStringLiteral("ul"));
			xml.writeAttribute(QStringLiteral("role"), QStringLiteral("list"));
			QString classes = tableCell ? QStringLiteral("scribus-cell-list") : QStringLiteral("scribus-note-list");
			if (preserveAppearance)
				classes += QStringLiteral(" scribus-authored-list");
			if (paragraph.ordered && !tableCell)
				classes += QStringLiteral(" scribus-note-numbered");
			xml.writeAttribute(QStringLiteral("class"), classes);
			xml.writeAttribute(QStringLiteral("dir"), paragraph.direction == TextDirection::Rtl ? QStringLiteral("rtl") : QStringLiteral("ltr"));
			lists.append(paragraph.ordered);
		}
		else
			xml.writeEndElement(); // preceding sibling li
		xml.writeStartElement(QStringLiteral("li"));
		xml.writeAttribute(QStringLiteral("dir"), paragraph.direction == TextDirection::Rtl ? QStringLiteral("rtl") : QStringLiteral("ltr"));
		if (!paragraph.markerStyle.isEmpty())xml.writeAttribute(QStringLiteral("style"),QStringLiteral("list-style-type: none;"));
		if (!paragraph.bulletLabel.isEmpty())
			xml.writeAttribute(QStringLiteral("class"), tableCell ? QStringLiteral("scribus-cell-custom-bullet") : QStringLiteral("scribus-note-custom-bullet"));
		writeNoteParagraph(xml, paragraph, tableCell,references);
	}
	while (!lists.isEmpty())
		closeLevel();
}

void writeContentBlocks(QXmlStreamWriter& xml,const Book& book,const Chapter& chapter,
	const QHash<QString,QString>& targetHrefs,const NoteLocations& noteLocations,const QString& scopePrefix={});

void writeNotesSection(QXmlStreamWriter& xml, const Book& book, const NoteLocations& locations,
	bool endnotes, const QString& chapter = {})
{
	QVector<const Note*> selected;
	for (const auto& note : book.notes)
		if (note.endnote == endnotes && (endnotes || locations.value(note.key).callHref.startsWith(chapter + QLatin1Char('#'))))
			selected.append(&note);
	if (selected.isEmpty())
		return;
	const QString headingId = endnotes ? QStringLiteral("endnotes-title") : chapter + QStringLiteral("-footnotes-title");
	xml.writeStartElement(QStringLiteral("section"));
	xml.writeAttribute(QLatin1String(epubNamespace), QStringLiteral("type"), endnotes ? QStringLiteral("endnotes") : QStringLiteral("footnotes"));
	if (endnotes)
	{
		xml.writeAttribute(QStringLiteral("role"), QStringLiteral("doc-endnotes"));
		xml.writeAttribute(QStringLiteral("id"), QStringLiteral("endnotes"));
	}
	xml.writeAttribute(QStringLiteral("aria-labelledby"), headingId);
	xml.writeStartElement(endnotes ? QStringLiteral("h1") : QStringLiteral("h2"));
	xml.writeAttribute(QStringLiteral("id"), headingId);
	xml.writeAttribute(QStringLiteral("lang"), QStringLiteral("en"));
	if (!endnotes)
		xml.writeAttribute(QStringLiteral("hidden"), QStringLiteral("hidden")); // Popup readers hide asides, not their surrounding heading.
	xml.writeCharacters(endnotes ? QStringLiteral("Endnotes") : QStringLiteral("Footnotes"));
	xml.writeEndElement();
	if (endnotes)
	{
		xml.writeStartElement(QStringLiteral("ol"));
		xml.writeAttribute(QStringLiteral("class"), QStringLiteral("scribus-endnotes-list"));
		xml.writeAttribute(QStringLiteral("role"), QStringLiteral("list"));
	}
	for (const auto* note : selected)
	{
		const auto& location = locations.value(note->key);
		xml.writeStartElement(endnotes ? QStringLiteral("li") : QStringLiteral("aside"));
		xml.writeAttribute(QStringLiteral("id"), location.id);
		xml.writeAttribute(QStringLiteral("class"), QStringLiteral("scribus-note"));
		xml.writeAttribute(QLatin1String(epubNamespace), QStringLiteral("type"), QStringLiteral("footnote"));
		if (!endnotes)
			xml.writeAttribute(QStringLiteral("role"), QStringLiteral("doc-footnote"));
		xml.writeStartElement(QStringLiteral("p"));
		xml.writeStartElement(QStringLiteral("a"));
		xml.writeAttribute(QStringLiteral("href"), location.callHref);
		xml.writeAttribute(QStringLiteral("role"), QStringLiteral("doc-backlink"));
		xml.writeAttribute(QLatin1String(epubNamespace), QStringLiteral("type"), QStringLiteral("backlink"));
		xml.writeCharacters(note->label + QStringLiteral(" ↩"));
		xml.writeEndElement();
		xml.writeEndElement();
		if(note->blocks.isEmpty())writeNoteBody(xml, *note, book.preserveTextAppearance);
		else
		{
			// Keep styling inside the semantic note: popup readers may extract
			// its children without retaining the outer aside/li class.
			xml.writeStartElement(QStringLiteral("div"));xml.writeAttribute(QStringLiteral("class"),QStringLiteral("scribus-note-content"));
			Book body;body.blocks=note->blocks;body.images=note->images;body.preserveTextAppearance=book.preserveTextAppearance;
			QHash<QString,QString> targets;const QString prefix=location.id+QLatin1Char('-');
			for(const auto& block:body.blocks)for(const auto& run:block.runs)if(!run.anchor.isEmpty())
				targets.insert(run.anchor,QStringLiteral("#%1target-%2").arg(prefix).arg(targets.size()+1));
			writeContentBlocks(xml,body,{0,body.blocks.size(),{},{}},targets,{},prefix);
			xml.writeEndElement();
		}
		xml.writeEndElement();
	}
	if (endnotes)
		xml.writeEndElement();
	xml.writeEndElement();
}

QByteArray endnotesXml(const Book& book, const NoteLocations& locations)
{
	QByteArray bytes;
	QXmlStreamWriter xml(&bytes);
	beginXhtml(xml, book, QStringLiteral("Endnotes"), true);
	xml.setAutoFormatting(false); // Note rich text and forced breaks are mixed content, just like chapters.
	xml.writeStartElement(QStringLiteral("main"));
	writeNotesSection(xml, book, locations, true);
	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndDocument();
	return bytes;
}

QString chapterTitle(const Book& book, const Chapter& chapter)
{
	for(const auto& box:book.blocks.at(chapter.firstBlock).containers)if(box.headingLevel>0)return box.headingLabel;
	for (qsizetype i = chapter.firstBlock; i < chapter.endBlock; ++i)
	{
		if (book.blocks.at(i).kind == BlockKind::Heading)
			return blockLabel(book.blocks.at(i));
	}
	return book.title;
}

QByteArray coverXml(const Book& book)
{
	QByteArray bytes;
	QXmlStreamWriter xml(&bytes);
	beginXhtml(xml, book, book.title, true);
	xml.writeStartElement(QStringLiteral("main"));
	xml.writeAttribute(QLatin1String(epubNamespace), QStringLiteral("type"), QStringLiteral("cover"));
	xml.writeAttribute(QStringLiteral("class"), QStringLiteral("scribus-cover"));
	xml.writeEmptyElement(QStringLiteral("img"));
	xml.writeAttribute(QStringLiteral("src"), QStringLiteral("images/") + coverImageFileName(*book.cover));
	xml.writeAttribute(QStringLiteral("alt"), book.cover->altText);
	xml.writeAttribute(QStringLiteral("role"), QStringLiteral("doc-cover"));
	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndDocument();
	return bytes;
}

void writeContentBlocks(QXmlStreamWriter& xml,const Book& book,const Chapter& chapter,
	const QHash<QString,QString>& targetHrefs,const NoteLocations& noteLocations,const QString& scopePrefix)
{
	struct ListLevel
	{
		BlockKind kind;
		OrderedStyle style;
		TextDirection direction;
		bool itemOpen {false};
		bool markerBodyOpen {false};
		ParagraphMetrics itemMetrics;
		TextDirection itemDirection {TextDirection::Ltr};
	};
	QVector<ListLevel> lists;
	QVector<TextContainer> openContainers;
	QHash<QString,qsizetype> headingPrimaries;
	QHash<QString,QStringList> headingFragments;
	for(qsizetype n=0;n<book.blocks.size();++n){const auto& part=book.blocks[n];if(part.headingOwner.isEmpty())continue;
		headingFragments[part.headingOwner].append(scopePrefix+QStringLiteral("hf%1").arg(n+1));
		if(part.kind==BlockKind::Heading)headingPrimaries.insert(part.headingOwner,n);
	}
	qint64 ordinals[maxListDepth] {};
	OrderedStyle ordinalStyles[maxListDepth] {};
	auto closeLevel = [&]() {
		if (lists.last().markerBodyOpen) xml.writeEndElement();
		if (lists.last().itemOpen)
			xml.writeEndElement(); // li
		xml.writeEndElement(); // ul or ol
		lists.removeLast();
	};
	auto closeList = [&]() {
		while (!lists.isEmpty())
			closeLevel();
	};
	for (qsizetype i = chapter.firstBlock; i < chapter.endBlock; ++i)
	{
		const Block& block = book.blocks[i];
		int shared = 0;
		while (shared < openContainers.size() && shared < block.containers.size() && openContainers[shared] == block.containers[shared]) ++shared;
		if (shared < openContainers.size() || shared < block.containers.size()) closeList();
		while (openContainers.size() > shared) {
			if(openContainers.last().role==ContainerRole::ListItem&&openContainers.last().markerStyle.hanging)xml.writeEndElement();
			xml.writeEndElement(); openContainers.removeLast();
		}
		for (int box = shared; box < block.containers.size(); ++box) {
			const auto& container=block.containers[box];
			if (container.role == ContainerRole::Box) {
				xml.writeStartElement(container.headingLevel ? QStringLiteral("section") : QStringLiteral("div"));
				xml.writeAttribute(QStringLiteral("class"), container.headingLevel ? QStringLiteral("scribus-text-container scribus-heading-flow") : QStringLiteral("scribus-text-container"));
				if(container.headingLevel){
					xml.writeAttribute(QStringLiteral("id"),scopePrefix+QStringLiteral("hs%1").arg(headingPrimaries.value(container.key)+1));
					xml.writeAttribute(QStringLiteral("aria-labelledby"),scopePrefix+QStringLiteral("h%1").arg(headingPrimaries.value(container.key)+1));
				}
				xml.writeAttribute(QStringLiteral("style"), textContainerStyle(container));
			} else if (container.role == ContainerRole::ListItem) {
				QString label=container.listLabel;
				if(label.isEmpty()&&!container.markerStyle.isEmpty())label=block.containers[box-1].role==ContainerRole::OrderedList?
					orderedLabel(container.listValue,block.containers[box-1].listStyle)+QLatin1Char('.'):QString(QChar(0x2022));
				// Preserve the legacy hierarchical fallback for an ordered
				// subtree. Native labels, when supplied, remain authoritative.
				if (label.isEmpty() && block.containers[box-1].role == ContainerRole::OrderedList) {
					QString hierarchy; int levels=0; bool orderedAncestors=true;
					for (int ancestor=0;ancestor<=box;++ancestor) {
						const auto& parent=block.containers[ancestor];
						if (parent.role == ContainerRole::BulletList) orderedAncestors=false;
						if (parent.role != ContainerRole::ListItem) continue;
						++levels;
						if (block.containers[ancestor-1].role == ContainerRole::OrderedList)
							hierarchy+=orderedLabel(parent.listValue,block.containers[ancestor-1].listStyle)+QLatin1Char('.');
					}
					if (orderedAncestors && levels>1) label=hierarchy;
				}
				xml.writeStartElement(QStringLiteral("li"));
				xml.writeAttribute(QStringLiteral("dir"),container.direction == TextDirection::Rtl ? QStringLiteral("rtl") : QStringLiteral("ltr"));
				xml.writeAttribute(QStringLiteral("class"),label.isEmpty() ? QStringLiteral("scribus-flow-item") : QStringLiteral("scribus-flow-item scribus-flow-labelled"));
				if (block.containers[box-1].role == ContainerRole::OrderedList)
					xml.writeAttribute(QStringLiteral("value"),QString::number(container.listValue));
				auto spacing=paragraphMetricsStyle(container.margins,TextDirection::Ltr);
				if (container.baseFontSize > 0) spacing += (spacing.isEmpty() ? QString() : QStringLiteral("; ")) + QStringLiteral("font-size:%1pt").arg(container.baseFontSize, 0, 'g', 12);
				if(!container.markerStyle.isEmpty())spacing+=QStringLiteral("; ")+markerOwnerStyle(container.markerStyle);
				if (!spacing.isEmpty()) xml.writeAttribute(QStringLiteral("style"),spacing);
				if (!label.isEmpty()) {
					if(!container.markerStyle.isEmpty())writeListMarker(xml,label,container.markerStyle,container.direction,QStringLiteral("scribus-flow-label"),true);
					else {
					xml.writeStartElement(QStringLiteral("bdi"));
					xml.writeAttribute(QStringLiteral("dir"),QStringLiteral("ltr"));
					xml.writeAttribute(QStringLiteral("class"),QStringLiteral("scribus-flow-label"));
					xml.writeAttribute(QStringLiteral("aria-hidden"),QStringLiteral("true"));
					xml.writeCharacters(label);xml.writeEndElement();
					}
				}
				if(container.markerStyle.hanging)beginMarkerBody(xml,true);
			} else {
				const bool ordered=container.role == ContainerRole::OrderedList;
				xml.writeStartElement(ordered ? QStringLiteral("ol") : QStringLiteral("ul"));
				xml.writeAttribute(QStringLiteral("role"),QStringLiteral("list"));
				xml.writeAttribute(QStringLiteral("dir"),container.direction == TextDirection::Rtl ? QStringLiteral("rtl") : QStringLiteral("ltr"));
				xml.writeAttribute(QStringLiteral("class"),book.preserveTextAppearance ? QStringLiteral("scribus-flow-list scribus-authored-list") : QStringLiteral("scribus-flow-list"));
				if (ordered) {
					if (container.listStart != 1) xml.writeAttribute(QStringLiteral("start"),QString::number(container.listStart));
					if (container.listStyle != OrderedStyle::Decimal) xml.writeAttribute(QStringLiteral("type"),orderedType(container.listStyle));
				}
			}
			openContainers.append(container);
		}
		TextDirection containerDirection = TextDirection::Ltr;
		for (const auto& container : block.containers)
			if (container.role != ContainerRole::Box) containerDirection = container.direction;
		const bool isListItem = block.kind == BlockKind::BulletItem || block.kind == BlockKind::OrderedItem;
		if (!isListItem)
			closeList();
		else
		{
			while (lists.size() > block.listLevel + 1)
				closeLevel();
			if (lists.size() > block.listLevel && (block.startsList || lists.last().kind != block.kind ||
				(block.kind == BlockKind::OrderedItem && lists.last().style != block.orderedStyle)))
				closeLevel();
			const bool opened = lists.size() == block.listLevel;
			if (opened)
			{
				xml.writeStartElement(block.kind == BlockKind::OrderedItem ? QStringLiteral("ol") : QStringLiteral("ul"));
				if (block.kind == BlockKind::BulletItem)
					xml.writeAttribute(QStringLiteral("role"), QStringLiteral("list"));
				if (book.preserveTextAppearance)
					xml.writeAttribute(QStringLiteral("class"), QStringLiteral("scribus-authored-list"));
				if (block.direction == TextDirection::Rtl || (!lists.isEmpty() ? lists.last().itemDirection : containerDirection) == TextDirection::Rtl)
					xml.writeAttribute(QStringLiteral("dir"), block.direction == TextDirection::Rtl
						? QStringLiteral("rtl") : QStringLiteral("ltr"));
				if (block.kind == BlockKind::OrderedItem)
				{
					if (block.listLevel > 0)
						xml.writeAttribute(QStringLiteral("role"), QStringLiteral("list"));
					if (block.listStart != 1)
						xml.writeAttribute(QStringLiteral("start"), QString::number(block.listStart));
					if (block.orderedStyle != OrderedStyle::Decimal)
						xml.writeAttribute(QStringLiteral("type"), orderedType(block.orderedStyle));
				}
				lists.append({block.kind, block.orderedStyle, block.direction});
			}
			if (lists.last().markerBodyOpen) { xml.writeEndElement(); lists.last().markerBodyOpen=false; }
			if (lists.last().itemOpen)
				xml.writeEndElement(); // previous item at this depth
			lists.last().itemOpen = false;
			if (block.kind == BlockKind::OrderedItem)
			{
				ordinals[block.listLevel] = opened || block.startsList || ordinals[block.listLevel] == 0
					? block.listStart : ordinals[block.listLevel] + 1;
				ordinalStyles[block.listLevel] = block.orderedStyle;
			}
		}
		if (block.kind == BlockKind::Image)
		{
			xml.writeStartElement(QStringLiteral("figure"));
			if (block.direction == TextDirection::Rtl || containerDirection == TextDirection::Rtl)
				xml.writeAttribute(QStringLiteral("dir"), block.direction == TextDirection::Rtl ? QStringLiteral("rtl") : QStringLiteral("ltr"));
			if (block.alignment != TextAlignment::Left || block.direction == TextDirection::Rtl)
				xml.writeAttribute(QStringLiteral("class"), alignmentClass(block.alignment));
			if (block.imageWidthPercent > 0)
				xml.writeAttribute(QStringLiteral("style"), QStringLiteral("width: %1%; max-width: 100%;").arg(block.imageWidthPercent));
			xml.writeEmptyElement(QStringLiteral("img"));
			xml.writeAttribute(QStringLiteral("src"), QStringLiteral("images/") +
				scopePrefix+imageFileName(block.imageIndex, book.images.at(block.imageIndex)));
			xml.writeAttribute(QStringLiteral("alt"), block.text);
			if (!block.imageAltLanguage.isEmpty() && !block.decorative)
			{
				xml.writeAttribute(QStringLiteral("lang"), block.imageAltLanguage);
				xml.writeAttribute(QLatin1String(xmlNamespace), QStringLiteral("lang"), block.imageAltLanguage);
			}
			if (block.imageWidthPercent > 0)
				xml.writeAttribute(QStringLiteral("style"), QStringLiteral("width: 100%;"));
			else if (book.images.at(block.imageIndex).displayWidth > 0)
				xml.writeAttribute(QStringLiteral("style"), QStringLiteral("width: %1px; max-width: 100%; height: auto;").arg(QString::number(book.images.at(block.imageIndex).displayWidth, 'g', 17)));
			if (block.decorative)
				xml.writeAttribute(QStringLiteral("role"), QStringLiteral("presentation"));
			if (!block.caption.isEmpty())
			{
				xml.writeStartElement(QStringLiteral("figcaption"));
				if (block.captionAlignment != TextAlignment::Left)
					xml.writeAttribute(QStringLiteral("class"), alignmentClass(block.captionAlignment));
				if (block.captionSizePercent != 0)
					xml.writeAttribute(QStringLiteral("style"), QStringLiteral("font-size: %1%;").arg(block.captionSizePercent));
				writeText(xml, block.caption);
				xml.writeEndElement();
			}
			xml.writeEndElement();
			continue;
		}
		if (block.kind == BlockKind::Table)
		{
			const bool gridBorders = !block.table.borderArtwork.isEmpty();
			if (gridBorders) {
				xml.writeStartElement(QStringLiteral("div"));
				xml.writeAttribute(QStringLiteral("class"),QStringLiteral("scribus-interleaved-grid"));
				xml.writeAttribute(QStringLiteral("dir"),block.table.rtl ? QStringLiteral("rtl") : QStringLiteral("ltr"));
				xml.writeAttribute(QStringLiteral("style"),QStringLiteral("--scribus-grid-columns: %1; width: 100%;").arg(block.table.columns)+
					(block.table.backgroundColor.isEmpty() ? QString() : QStringLiteral(" background-color: %1;").arg(block.table.backgroundColor)));
			}
			xml.writeStartElement(QStringLiteral("table"));
			xml.writeAttribute(QStringLiteral("dir"), block.table.rtl ? QStringLiteral("rtl") : QStringLiteral("ltr"));
			// Equivalent native roles retain Books cell/header navigation without
			// changing table direction, text, spans or header associations.
			xml.writeAttribute(QStringLiteral("role"), QStringLiteral("table"));
			QString tableStyle;
			const int captionOffset = gridBorders && !block.table.caption.isEmpty() ? 1 : 0;
			if (gridBorders) {
				xml.writeAttribute(QStringLiteral("aria-rowcount"),QString::number(block.table.cells.size()/block.table.columns));
				xml.writeAttribute(QStringLiteral("aria-colcount"),QString::number(block.table.columns));
			}
			QVector<QVector<const TableBorderArtwork*>> borderPaint(block.table.cells.size());
			for (const auto& edge : block.table.borderArtwork) borderPaint[edge.cellIndex].append(&edge);
			const bool tableDropCaps = std::any_of(block.table.cells.cbegin(), block.table.cells.cend(), [](const auto& cell) {
				return std::any_of(cell.paragraphs.cbegin(), cell.paragraphs.cend(), [](const auto& paragraph) { return paragraph.dropCap.enabled(); });
			});
			if (tableDropCaps || gridBorders)
			{
				xml.writeAttribute(QStringLiteral("class"), gridBorders ? QStringLiteral("scribus-grid-border-table")+(tableDropCaps ? QStringLiteral(" scribus-dropcap-table") : QString()) : QStringLiteral("scribus-dropcap-table"));
				tableStyle = QStringLiteral("width: 100%; table-layout: fixed;");
			}
			if (gridBorders) tableStyle += QStringLiteral(" --scribus-grid-columns: %1;").arg(block.table.columns);
			if (!block.table.backgroundColor.isEmpty())
				tableStyle += (tableStyle.isEmpty() ? QString() : QStringLiteral(" ")) + QStringLiteral("background-color: %1;").arg(block.table.backgroundColor);
			if (gridBorders)
				tableStyle += QStringLiteral(" border-collapse: separate; border-spacing: 0; border: none;");
			else if (hasTableBorders(block.table))
				tableStyle += (tableStyle.isEmpty() ? QString() : QStringLiteral(" ")) + QStringLiteral("border-collapse: collapse; border-spacing: 0; border: none;");
			if (!tableStyle.isEmpty()) xml.writeAttribute(QStringLiteral("style"), tableStyle);
			if (!block.table.caption.isEmpty() || gridBorders)
			{
				xml.writeStartElement(QStringLiteral("caption"));
				if (gridBorders) {
					if (block.table.caption.isEmpty()) {
						xml.writeAttribute(QStringLiteral("class"),QStringLiteral("scribus-grid-compatibility-note"));
						xml.writeAttribute(QStringLiteral("lang"),QStringLiteral("en"));
						xml.writeAttribute(QLatin1String(xmlNamespace),QStringLiteral("lang"),QStringLiteral("en"));
						xml.writeAttribute(QStringLiteral("dir"),QStringLiteral("ltr"));
					}
					else xml.writeAttribute(QStringLiteral("style"),QStringLiteral("grid-row: 1; grid-column: 1 / -1;"));
				}
				writeText(xml, block.table.caption);
				if (gridBorders) {
					xml.writeStartElement(QStringLiteral("span"));
					xml.writeAttribute(QStringLiteral("class"),QStringLiteral("scribus-grid-compatibility-note"));
					xml.writeAttribute(QStringLiteral("lang"),QStringLiteral("en"));
					xml.writeAttribute(QLatin1String(xmlNamespace),QStringLiteral("lang"),QStringLiteral("en"));
					xml.writeAttribute(QStringLiteral("dir"),QStringLiteral("ltr"));
					writeText(xml,QStringLiteral("Complex table border artwork requires a reader supporting CSS Grid and display: contents. The table text, rows and headers remain available."));
					xml.writeEndElement();
				}
				xml.writeEndElement();
			}
			const qsizetype rows = block.table.cells.size() / block.table.columns;
			const bool explicitHeaders = needsExplicitColumnHeaders(block.table) || block.table.headerColumns > 0;
			QVector<QString> headerIds(explicitHeaders ? block.table.cells.size() : 0);
			if (explicitHeaders)
				for (int index = 0; index < headerIds.size(); ++index)
				{
					const auto& cell = block.table.cells.at(index);
					if (cell.rowSpan == 0 || (index / block.table.columns >= block.table.headerRows && index % block.table.columns >= block.table.headerColumns))
						continue;
					const QString id = scopePrefix+QStringLiteral("table-header-%1-%2").arg(i + 1).arg(index + 1);
					for (int r = 0; r < cell.rowSpan; ++r)
						for (int c = 0; c < cell.columnSpan; ++c)
							headerIds[index + r * block.table.columns + c] = id;
				}
			bool sectionOpen = false;
			for (qsizetype row = 0; row < rows; ++row)
			{
				if (row == 0 || row == block.table.headerRows)
				{
					if (sectionOpen)
						xml.writeEndElement();
					xml.writeStartElement(row < block.table.headerRows ? QStringLiteral("thead") : QStringLiteral("tbody"));
					xml.writeAttribute(QStringLiteral("role"),QStringLiteral("rowgroup"));
					sectionOpen = true;
				}
				xml.writeStartElement(QStringLiteral("tr"));
				xml.writeAttribute(QStringLiteral("role"),QStringLiteral("row"));
				if (gridBorders) xml.writeAttribute(QStringLiteral("aria-rowindex"),QString::number(row+1));
				for (int column = 0; column < block.table.columns; ++column)
				{
					const auto& cell = block.table.cells.at(row * block.table.columns + column);
					if (cell.rowSpan == 0)
						continue;
					const bool columnHeader = row < block.table.headerRows;
					const bool rowHeader = !columnHeader && column < block.table.headerColumns;
					xml.writeStartElement(columnHeader || rowHeader ? QStringLiteral("th") : QStringLiteral("td"));
					xml.writeAttribute(QStringLiteral("role"), columnHeader ? QStringLiteral("columnheader") : rowHeader ? QStringLiteral("rowheader") : QStringLiteral("cell"));
					if (gridBorders) {
						xml.writeAttribute(QStringLiteral("aria-colindex"),QString::number(column+1));
						if (cell.rowSpan > 1) xml.writeAttribute(QStringLiteral("aria-rowspan"),QString::number(cell.rowSpan));
						if (cell.columnSpan > 1) xml.writeAttribute(QStringLiteral("aria-colspan"),QString::number(cell.columnSpan));
					}
					if (block.table.headerRows == 1 && row == 0 && cell.columnSpan == 1)
						xml.writeAttribute(QStringLiteral("scope"), QStringLiteral("col"));
					if (rowHeader && cell.rowSpan == 1)
						xml.writeAttribute(QStringLiteral("scope"), QStringLiteral("row"));
					if (explicitHeaders)
					{
						if (columnHeader || rowHeader)
							xml.writeAttribute(QStringLiteral("id"), headerIds.at(row * block.table.columns + column));
						QStringList associated;
						QSet<QString> associatedIds;
						// Header cells reference only earlier tiers; body cells
						// reference every applicable tier. Never create self/cycles.
						for (int tier = 0; tier < std::min<qsizetype>(row, block.table.headerRows); ++tier)
							for (int offset = 0; offset < cell.columnSpan; ++offset)
							{
								const auto& id = headerIds.at(tier * block.table.columns + column + offset);
								if (!id.isEmpty() && !associatedIds.contains(id))
								{
									associated.append(id);
									associatedIds.insert(id);
								}
							}
						// Leading logical columns are authored row-header tiers,
						// including merged ownership across each covered body row.
						// Only earlier tiers may label another row header: no cycles.
						if (!columnHeader)
							for (int coveredRow = row; coveredRow < row + cell.rowSpan; ++coveredRow)
								for (int tier = 0; tier < std::min(column, block.table.headerColumns); ++tier)
								{
									const auto& id = headerIds.at(coveredRow * block.table.columns + tier);
									if (!id.isEmpty() && !associatedIds.contains(id))
									{
										associated.append(id);
										associatedIds.insert(id);
									}
								}
						if (!associated.isEmpty())
							xml.writeAttribute(QStringLiteral("headers"), associated.join(QLatin1Char(' ')));
					}
					if (cell.rowSpan > 1)
						xml.writeAttribute(QStringLiteral("rowspan"), QString::number(cell.rowSpan));
					if (cell.columnSpan > 1)
						xml.writeAttribute(QStringLiteral("colspan"), QString::number(cell.columnSpan));
					if (gridBorders) {
						xml.writeStartElement(QStringLiteral("div"));
						xml.writeAttribute(QStringLiteral("class"),QStringLiteral("scribus-grid-cell-content"));
					}
					if (cell.appearance)
					{
						const auto& appearance = *cell.appearance;
						const QString alignment = appearance.verticalAlignment == 1 ? QStringLiteral("middle")
							: appearance.verticalAlignment == 2 ? QStringLiteral("bottom") : QStringLiteral("top");
						const auto& b = appearance.borders;
						const double top = gridBorders ? b->top.width/2 : 0, right = gridBorders ? b->right.width/2 : 0,
							bottom = gridBorders ? b->bottom.width/2 : 0, left = gridBorders ? b->left.width/2 : 0;
						QString cellStyle =
							QStringLiteral("background-color: %1; padding: %2pt %3pt %4pt %5pt; vertical-align: %6;")
								.arg(appearance.backgroundColor).arg(appearance.topPadding+top, 0, 'g', 12)
								.arg(appearance.rightPadding+right, 0, 'g', 12).arg(appearance.bottomPadding+bottom, 0, 'g', 12)
								.arg(appearance.leftPadding+left, 0, 'g', 12).arg(alignment);
						if (gridBorders) cellStyle += QStringLiteral(" position: relative; border: none;");
						else if (appearance.borders)
						{
							const auto append = [&](const QString& side, const TableEdge& edge) {
								cellStyle += QStringLiteral(" border-%1: ").arg(side);
								if (edge.style == TableEdgeStyle::None) cellStyle += QStringLiteral("none;");
								else cellStyle += QStringLiteral("%1pt %2 %3;").arg(edge.width, 0, 'g', 12)
									.arg(edge.style == TableEdgeStyle::Solid ? QStringLiteral("solid") : edge.style == TableEdgeStyle::Dashed ? QStringLiteral("dashed") : QStringLiteral("dotted"), edge.color);
							};
							append(QStringLiteral("top"), appearance.borders->top); append(QStringLiteral("right"), appearance.borders->right);
							append(QStringLiteral("bottom"), appearance.borders->bottom); append(QStringLiteral("left"), appearance.borders->left);
						}
						if (gridBorders) cellStyle += QStringLiteral(" grid-row: %1 / span %2; grid-column: %3 / span %4; --scribus-cell-justify: %5;")
							.arg(row+1+captionOffset).arg(cell.rowSpan).arg(column+1).arg(cell.columnSpan)
							.arg(appearance.verticalAlignment == 1 ? QStringLiteral("center") : appearance.verticalAlignment == 2 ? QStringLiteral("flex-end") : QStringLiteral("flex-start"));
						xml.writeAttribute(QStringLiteral("style"), cellStyle);
					}
					const bool cellLists = std::any_of(cell.paragraphs.cbegin(), cell.paragraphs.cend(), [](const auto& p) { return p.listLevel >= 0; });
					if (cellLists) {
						// Reuse the validated rich/list writer, not a flattened label string.
						Note content;
						for (const auto& p : cell.paragraphs) {
							NoteParagraph q; q.text=p.text; q.direction=p.direction; q.alignment=p.alignment; q.runs=p.runs;
							q.metrics=p.metrics; q.backgroundColor=p.backgroundColor; q.dropCap=p.dropCap; q.lineHeight=p.lineHeight; q.baseFontSize=p.baseFontSize;
							q.listLevel=p.listLevel; q.ordered=p.ordered;
							q.markerStyle=p.markerStyle;
							if (p.ordered) q.listLabel=p.listLabel; else q.bulletLabel=p.listLabel;
							content.paragraphs.append(q);
						}
						writeNoteBody(xml, content, book.preserveTextAppearance, true,&noteLocations);
					}
					else for (const auto& paragraph : cell.paragraphs)
					{
						bool initialWritten=false;
						xml.writeStartElement(QStringLiteral("p"));
						xml.writeAttribute(QStringLiteral("dir"), paragraph.direction == TextDirection::Rtl ? QStringLiteral("rtl") : QStringLiteral("ltr"));
						xml.writeAttribute(QStringLiteral("class"), QStringLiteral("scribus-table-cell ") + alignmentClass(paragraph.alignment) + dropCapClass(paragraph.dropCap, paragraph.baseFontSize));
						const QString spacing = shadedParagraphStyle(paragraph.metrics, paragraph.direction, paragraph.backgroundColor, paragraph.text.isEmpty(), paragraph.lineHeight, paragraph.baseFontSize);
						if (!spacing.isEmpty())
							xml.writeAttribute(QStringLiteral("style"), spacing);
						if (paragraph.runs.isEmpty())
							writeCapText(xml, paragraph.text,paragraph.dropCap,initialWritten);
						else
							for (const auto& run : paragraph.runs)
							{
								const bool initialRun=beginCapRun(xml,run.text,paragraph.dropCap,initialWritten);
								if(!run.noteTarget.isEmpty())beginNoteCall(xml,noteLocations.value(run.noteTarget));
								if (run.kind != InlineKind::Plain)
									xml.writeStartElement(run.kind == InlineKind::Strong ? QStringLiteral("strong") : QStringLiteral("em"));
								if (!run.appearance.isEmpty() || !run.language.isEmpty())
								{
									xml.writeStartElement(QStringLiteral("span"));
									writeRunAttributes(xml, run.appearance, run.language);
								}
								if (run.position != TextPosition::Normal)
									xml.writeStartElement(positionTag(run.position));
								writeCapText(xml, run.text,paragraph.dropCap,initialWritten);
								if (run.position != TextPosition::Normal)
									xml.writeEndElement();
								if (!run.appearance.isEmpty() || !run.language.isEmpty())
									xml.writeEndElement();
								if (run.kind != InlineKind::Plain)
									xml.writeEndElement();
									if(!run.noteTarget.isEmpty())xml.writeEndElement();
								if(initialRun)xml.writeEndElement();
							}
						xml.writeEndElement();
					}
					if (gridBorders) {
						xml.writeEndElement(); // semantic cell content, not a duplicated cell
						for (const auto* edge : borderPaint[row*block.table.columns+column]) {
							const bool vertical = edge->side % 2;
							const int span = edge->span ? edge->span : vertical ? cell.rowSpan : cell.columnSpan;
							const auto placement = QStringLiteral(" grid-row: %1 / span %2; grid-column: %3 / span %4;")
								.arg(row+1+captionOffset+(vertical ? edge->offset : 0)).arg(vertical ? span : cell.rowSpan)
								.arg(column+1+(vertical ? 0 : edge->offset)).arg(vertical ? cell.columnSpan : span);
							writeTableBorderArtwork(xml,*edge,block.table.rtl,placement);
						}
					}
					xml.writeEndElement();
				}
				xml.writeEndElement();
			}
			xml.writeEndElement(); // thead or tbody
			xml.writeEndElement(); // table
			if (gridBorders) xml.writeEndElement(); // shared responsive grid containing block
			continue;
		}
		xml.writeStartElement(block.kind == BlockKind::Heading ? QStringLiteral("h%1").arg(block.headingLevel)
			: isListItem ? QStringLiteral("li") : QStringLiteral("p"));
		const TextDirection listDirection = isListItem ? lists.last().direction : containerDirection;
		// LTR group children must also reset an inherited RTL container, not just native li runs.
		if (block.direction == TextDirection::Rtl || listDirection == TextDirection::Rtl)
			xml.writeAttribute(QStringLiteral("dir"), block.direction == TextDirection::Rtl
				? QStringLiteral("rtl") : QStringLiteral("ltr"));
		QString classes = dropCapClass(block.dropCap, block.baseFontSize).trimmed();
		if(!block.headingOwner.isEmpty()){
			classes+=(classes.isEmpty()?QString():QStringLiteral(" "))+QStringLiteral("scribus-heading-fragment");
			if(block.headingContinuationLevel)classes+=QStringLiteral(" scribus-heading-continuation-%1").arg(block.headingContinuationLevel);
		}
		if (block.anchorFragment) classes += (classes.isEmpty() ? QString() : QStringLiteral(" ")) + QStringLiteral("scribus-anchor-fragment");
		if (block.alignment != TextAlignment::Left || block.direction == TextDirection::Rtl)
			classes += (classes.isEmpty() ? QString() : QStringLiteral(" ")) + alignmentClass(block.alignment);
		if (!block.bulletLabel.isEmpty())
			classes += (classes.isEmpty() ? QString() : QStringLiteral(" ")) + QStringLiteral("scribus-custom-bullet");
		if (!classes.isEmpty())
			xml.writeAttribute(QStringLiteral("class"), classes);
		ParagraphMetrics metrics = block.metrics;
		TextDirection metricDirection = block.direction;
		if (isListItem && book.preserveTextAppearance)
		{
			// Native paragraph margins are absolute; nested li boxes are relative.
			if (block.direction == TextDirection::Rtl)
				std::swap(metrics.leftIndent, metrics.rightIndent);
			if (block.listLevel > 0)
			{
				auto parent = lists.at(block.listLevel - 1).itemMetrics;
				if (lists.at(block.listLevel - 1).itemDirection == TextDirection::Rtl)
					std::swap(parent.leftIndent, parent.rightIndent);
				metrics.leftIndent -= parent.leftIndent;
				metrics.rightIndent -= parent.rightIndent;
			}
			metricDirection = TextDirection::Ltr;
			lists.last().itemMetrics = block.metrics;
		}
		if (isListItem)
			lists.last().itemDirection = block.direction;
		QString spacing = shadedParagraphStyle(metrics, metricDirection, isListItem ? QString() : block.backgroundColor, block.text.isEmpty(), block.lineHeight, block.baseFontSize);
		// An inside marker followed by the block shading box occupies a line
		// of its own. Outside markers stay alongside the item's first line;
		// the paragraph background still excludes the marker and nested list.
		if (isListItem && !block.backgroundColor.isEmpty())
			spacing += (spacing.isEmpty() ? QString() : QStringLiteral("; ")) + QStringLiteral("list-style-position: outside;");
		if (block.kind == BlockKind::OrderedItem && block.listLevel > 0)
			spacing += (spacing.isEmpty() ? QString() : QStringLiteral("; ")) + QStringLiteral("list-style-type: none;");
		if(!block.markerStyle.isEmpty())spacing+=QStringLiteral("; ")+(block.markerStyle.hanging&&!block.backgroundColor.isEmpty()?QStringLiteral("list-style-type: none;"):markerOwnerStyle(block.markerStyle));
		if (!spacing.isEmpty())
			xml.writeAttribute(QStringLiteral("style"), spacing);
		if (block.kind == BlockKind::Heading)
			xml.writeAttribute(QStringLiteral("id"), scopePrefix+QStringLiteral("h%1").arg(i + 1));
		if(!block.headingOwner.isEmpty()){
			if(block.kind==BlockKind::Heading)xml.writeAttribute(QStringLiteral("aria-labelledby"),headingFragments.value(block.headingOwner).join(QLatin1Char(' ')));
			xml.writeStartElement(QStringLiteral("span"));xml.writeAttribute(QStringLiteral("id"),scopePrefix+QStringLiteral("hf%1").arg(i+1));
		}
		// A li contains its nested list too. Shade only this item's paragraph,
		// never the complete descendant subtree or a sibling's text.
		const bool shadedListParagraph = isListItem && !block.backgroundColor.isEmpty();
		if (shadedListParagraph)
		{
			xml.writeStartElement(QStringLiteral("div"));
			xml.writeAttribute(QStringLiteral("class"), QStringLiteral("scribus-list-paragraph"));
			xml.writeAttribute(QStringLiteral("style"), paragraphBackgroundStyle(block.backgroundColor, false)+(block.markerStyle.hanging?QStringLiteral("; ")+markerOwnerStyle(block.markerStyle):QString()));
		}
		if(!block.markerStyle.isEmpty()){
			const QString label=block.kind==BlockKind::OrderedItem?(block.listLabel.isEmpty()?orderedLabel(ordinals[block.listLevel],block.orderedStyle)+QLatin1Char('.'):block.listLabel):
				(block.bulletLabel.isEmpty()?QString(QChar(0x2022)):block.bulletLabel);
			writeListMarker(xml,label,block.markerStyle,block.direction,QStringLiteral("scribus-authored-marker"),block.kind==BlockKind::OrderedItem);xml.writeCharacters(QStringLiteral(" "));
		}
		else if (block.kind == BlockKind::OrderedItem && block.listLevel > 0)
		{
			xml.writeStartElement(QStringLiteral("span"));
			xml.writeAttribute(QStringLiteral("dir"), QStringLiteral("ltr"));
			xml.writeAttribute(QStringLiteral("aria-hidden"), QStringLiteral("true"));
			QString label = block.listLabel;
			if (label.isEmpty())
				for (int depth = 0; depth <= block.listLevel; ++depth)
					label += orderedLabel(ordinals[depth], ordinalStyles[depth]) + QLatin1Char('.');
			xml.writeCharacters(label);
			xml.writeEndElement();
			xml.writeCharacters(QStringLiteral(" "));
		}
		if (block.markerStyle.isEmpty() && !block.bulletLabel.isEmpty())
		{
			xml.writeStartElement(QStringLiteral("bdi"));
			xml.writeAttribute(QStringLiteral("class"), QStringLiteral("scribus-bullet-label"));
			xml.writeAttribute(QStringLiteral("dir"), QStringLiteral("ltr"));
			xml.writeCharacters(block.bulletLabel);
			xml.writeEndElement();
			xml.writeCharacters(QStringLiteral(" "));
		}
		if(block.markerStyle.hanging){beginMarkerBody(xml,true);lists.last().markerBodyOpen=true;}
		if (!block.externalLink.isEmpty())
		{
			xml.writeStartElement(QStringLiteral("a"));
			xml.writeAttribute(QStringLiteral("href"), QString::fromLatin1(QUrl(block.externalLink, QUrl::StrictMode).toEncoded()));
		}
		bool initialWritten=false;
		if (block.runs.isEmpty())
			writeCapText(xml, block.text,block.dropCap,initialWritten);
		else
		{
			QSharedPointer<const TextContainer> openFrameBox;
			for (qsizetype runIndex = 0; runIndex < block.runs.size(); ++runIndex)
			{
				const auto& run = block.runs.at(runIndex);
				if (run.anchor.isEmpty() && openFrameBox != run.frameBox)
				{
					if (openFrameBox) xml.writeEndElement();
					openFrameBox = run.frameBox;
					if (openFrameBox) {
						xml.writeStartElement(QStringLiteral("span"));
						xml.writeAttribute(QStringLiteral("class"), QStringLiteral("scribus-frame-fragment"));
						// Phrasing markup retains one p/h/li identity. Block display lets
						// long text reflow without clipping or padding overlapping lines.
						xml.writeAttribute(QStringLiteral("style"), textContainerStyle(*openFrameBox) + QStringLiteral(" display: block;"));
					}
				}
				if (!run.anchor.isEmpty())
				{
					xml.writeStartElement(QStringLiteral("span"));
					xml.writeAttribute(QStringLiteral("id"), targetHrefs.value(run.anchor).section(QLatin1Char('#'), 1));
					xml.writeEndElement();
					continue;
				}
				const bool initialRun=beginCapRun(xml,run.text,block.dropCap,initialWritten);
				if (!run.internalTarget.isEmpty())
				{
					xml.writeStartElement(QStringLiteral("a"));
					xml.writeAttribute(QStringLiteral("href"), targetHrefs.value(run.internalTarget));
				}
				if (!run.noteTarget.isEmpty())
				{
					const auto& location = noteLocations.value(run.noteTarget);
					xml.writeStartElement(QStringLiteral("a"));
					xml.writeAttribute(QStringLiteral("id"), location.callId);
					xml.writeAttribute(QStringLiteral("href"), location.href);
					xml.writeAttribute(QLatin1String(epubNamespace), QStringLiteral("type"), QStringLiteral("noteref"));
					xml.writeAttribute(QStringLiteral("role"), QStringLiteral("doc-noteref"));
				}
				if (run.kind != InlineKind::Plain)
					xml.writeStartElement(run.kind == InlineKind::Strong ? QStringLiteral("strong") : QStringLiteral("em"));
				if (!run.appearance.isEmpty() || !run.language.isEmpty())
				{
					xml.writeStartElement(QStringLiteral("span"));
					writeRunAttributes(xml, run.appearance, run.language);
				}
				if (run.position != TextPosition::Normal)
					xml.writeStartElement(positionTag(run.position));
				if (run.imageIndex >= 0)
				{
					const QString captionId = scopePrefix+QStringLiteral("inline-caption-%1-%2").arg(i + 1).arg(runIndex + 1);
					const bool wrapImage = !run.caption.isEmpty() || run.headingImageBlock;
					if (wrapImage)
					{
						xml.writeStartElement(QStringLiteral("span"));
						xml.writeAttribute(QStringLiteral("class"), run.headingImageBlock ? QStringLiteral("scribus-inline-figure scribus-heading-image") : QStringLiteral("scribus-inline-figure"));
						if (!run.caption.isEmpty()) {
							xml.writeAttribute(QStringLiteral("role"), QStringLiteral("figure"));
							xml.writeAttribute(QStringLiteral("aria-labelledby"), captionId);
						}
						if (run.imageWidthPercent > 0)
							xml.writeAttribute(QStringLiteral("style"), QStringLiteral("width: %1%;").arg(run.imageWidthPercent));
					}
					xml.writeEmptyElement(QStringLiteral("img"));
					xml.writeAttribute(QStringLiteral("class"), QStringLiteral("scribus-inline-image"));
					xml.writeAttribute(QStringLiteral("src"), QStringLiteral("images/") +
						scopePrefix+imageFileName(run.imageIndex, book.images.at(run.imageIndex)));
					xml.writeAttribute(QStringLiteral("alt"), run.imageAlt);
					if (!run.imageAltLanguage.isEmpty() && !run.decorative)
					{
						xml.writeAttribute(QStringLiteral("lang"), run.imageAltLanguage);
						xml.writeAttribute(QLatin1String(xmlNamespace), QStringLiteral("lang"), run.imageAltLanguage);
					}
					if (run.decorative)
						xml.writeAttribute(QStringLiteral("role"), QStringLiteral("presentation"));
					if (run.imageWidthPercent > 0)
						xml.writeAttribute(QStringLiteral("style"), wrapImage ? QStringLiteral("width: 100%;")
							: QStringLiteral("width: %1%;").arg(run.imageWidthPercent));
					else if (book.images.at(run.imageIndex).displayWidth > 0)
						xml.writeAttribute(QStringLiteral("style"), QStringLiteral("width: %1px; max-width: 100%; height: auto;").arg(QString::number(book.images.at(run.imageIndex).displayWidth, 'g', 17)));
					if (!run.caption.isEmpty())
					{
						xml.writeStartElement(QStringLiteral("span"));
						xml.writeAttribute(QStringLiteral("id"), captionId);
						xml.writeAttribute(QStringLiteral("class"), QStringLiteral("scribus-inline-caption ") + alignmentClass(run.captionAlignment));
						if (run.captionSizePercent != 0)
							xml.writeAttribute(QStringLiteral("style"), QStringLiteral("font-size: %1%;").arg(run.captionSizePercent));
						writeText(xml, run.caption);
						xml.writeEndElement(); // caption span
					}
					if (wrapImage)
						xml.writeEndElement(); // Phrasing span, never figure/table/div inside a heading or p.
				}
				else
					writeCapText(xml, run.text,block.dropCap,initialWritten);
				if (run.position != TextPosition::Normal)
					xml.writeEndElement();
				if (!run.appearance.isEmpty() || !run.language.isEmpty())
					xml.writeEndElement();
				if (run.kind != InlineKind::Plain)
					xml.writeEndElement();
				if (!run.internalTarget.isEmpty())
					xml.writeEndElement();
				if (!run.noteTarget.isEmpty())
					xml.writeEndElement();
				if(initialRun)xml.writeEndElement();
			}
			if (openFrameBox) xml.writeEndElement();
		}
		if (!block.externalLink.isEmpty())
			xml.writeEndElement();
		if (shadedListParagraph) {
			if(lists.last().markerBodyOpen){xml.writeEndElement();lists.last().markerBodyOpen=false;}
			xml.writeEndElement();
		}
		if (!block.headingOwner.isEmpty()) xml.writeEndElement(); // Labelled heading text fragment.
		if (isListItem)
			lists.last().itemOpen = true;
		else
			xml.writeEndElement();
	}
	closeList();
	while (!openContainers.isEmpty()) {
		if(openContainers.last().role==ContainerRole::ListItem&&openContainers.last().markerStyle.hanging)xml.writeEndElement();
		xml.writeEndElement(); openContainers.removeLast();
	}
}

QByteArray chapterXml(const Book& book, const Chapter& chapter, const QHash<QString, QString>& targetHrefs, const NoteLocations& noteLocations)
{
	QByteArray bytes;
	QXmlStreamWriter xml(&bytes);
	beginXhtml(xml, book, chapterTitle(book, chapter), true);
	// Pretty-printing can insert whitespace into mixed text and inline markup.
	xml.setAutoFormatting(false);
	xml.writeStartElement(QStringLiteral("main"));
	if (chapter.firstBlock == 0 && book.blocks.first().kind != BlockKind::Heading)
	{
		xml.writeStartElement(QStringLiteral("h1"));
		xml.writeAttribute(QStringLiteral("id"), QStringLiteral("book-title"));
		xml.writeCharacters(book.title);
		xml.writeEndElement();
	}
	writeContentBlocks(xml,book,chapter,targetHrefs,noteLocations);
	writeNotesSection(xml, book, noteLocations, false, chapter.fileName);
	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndDocument();
	return bytes;
}

QByteArray navigationXml(const Book& book, const QVector<Chapter>& chapters)
{
	QByteArray bytes;
	QXmlStreamWriter xml(&bytes);
	beginXhtml(xml, book, book.title, false);
	xml.writeStartElement(QStringLiteral("nav"));
	xml.writeAttribute(QLatin1String(epubNamespace), QStringLiteral("type"), QStringLiteral("toc"));
	xml.writeAttribute(QStringLiteral("id"), QStringLiteral("toc"));
	xml.writeTextElement(QStringLiteral("h1"), QStringLiteral("Contents"));
	xml.writeStartElement(QStringLiteral("ol"));
	QVector<int> openLevels;
	QHash<QString,qsizetype> flowHeadings;
	for(qsizetype n=0;n<book.blocks.size();++n)if(book.blocks[n].kind==BlockKind::Heading&&!book.blocks[n].headingOwner.isEmpty())flowHeadings.insert(book.blocks[n].headingOwner,n);
	QVector<qsizetype> entries,chapterForBlock(book.blocks.size());
	QSet<qsizetype> emitted;
	for(qsizetype c=0;c<chapters.size();++c)for(qsizetype n=chapters[c].firstBlock;n<chapters[c].endBlock;++n)chapterForBlock[n]=c;
	for (qsizetype i = 0; i < book.blocks.size(); ++i)
	{
		// A leading anchored group can contain its own heading before the
		// visible host title. TOC hierarchy still starts with its host section.
		for(const auto& box:book.blocks[i].containers)if(box.headingLevel&&flowHeadings.contains(box.key)){
			const auto primary=flowHeadings.value(box.key);if(!emitted.contains(primary)){emitted.insert(primary);entries.append(primary);}
		}
		if(book.blocks[i].kind==BlockKind::Heading&&!emitted.contains(i)){emitted.insert(i);entries.append(i);}
	}
	for(qsizetype i:entries){
		const auto chapterIndex=chapterForBlock[i];
		const Block& block = book.blocks[i];
		if (block.kind != BlockKind::Heading)
			continue;
		if (openLevels.isEmpty())
			openLevels.append(block.headingLevel);
		else if (block.headingLevel > openLevels.last())
		{
			// A deeper heading belongs to the preceding entry. Skipped
			// heading levels do not create empty navigation entries.
			xml.writeStartElement(QStringLiteral("ol"));
			openLevels.append(block.headingLevel);
		}
		else
		{
			xml.writeEndElement(); // Previous li.
			while (openLevels.size() > 1 && block.headingLevel <= openLevels.at(openLevels.size() - 2))
			{
				xml.writeEndElement(); // Nested ol.
				xml.writeEndElement(); // Parent li.
				openLevels.removeLast();
			}
			openLevels.last() = block.headingLevel;
		}
		xml.writeStartElement(QStringLiteral("li"));
		xml.writeAttribute(QStringLiteral("dir"), block.direction == TextDirection::Rtl
			? QStringLiteral("rtl") : QStringLiteral("ltr"));
		xml.writeStartElement(QStringLiteral("a"));
		xml.writeAttribute(QStringLiteral("href"), QStringLiteral("%1#%2%3")
			.arg(chapters.at(chapterIndex).fileName,block.headingOwner.isEmpty()?QStringLiteral("h"):QStringLiteral("hs")).arg(i + 1));
		xml.writeCharacters(blockLabel(block));
		xml.writeEndElement();
	}
	if (openLevels.isEmpty())
	{
		xml.writeStartElement(QStringLiteral("li"));
		xml.writeStartElement(QStringLiteral("a"));
		xml.writeAttribute(QStringLiteral("href"), QStringLiteral("chapter.xhtml#book-title"));
		xml.writeCharacters(book.title);
		xml.writeEndElement();
		xml.writeEndElement();
	}
	else
	{
		xml.writeEndElement(); // Final li.
		while (openLevels.size() > 1)
		{
			xml.writeEndElement(); // Nested ol.
			xml.writeEndElement(); // Parent li.
			openLevels.removeLast();
		}
	}
	if (hasEndnotes(book))
	{
		xml.writeStartElement(QStringLiteral("li"));
		xml.writeStartElement(QStringLiteral("a"));
		xml.writeAttribute(QStringLiteral("href"), QStringLiteral("notes.xhtml#endnotes"));
		xml.writeAttribute(QStringLiteral("lang"), QStringLiteral("en"));
		xml.writeCharacters(QStringLiteral("Endnotes"));
		xml.writeEndElement();
		xml.writeEndElement();
	}
	xml.writeEndElement();
	xml.writeEndElement();
	if (book.cover)
	{
		xml.writeStartElement(QStringLiteral("nav"));
		xml.writeAttribute(QLatin1String(epubNamespace), QStringLiteral("type"), QStringLiteral("landmarks"));
		xml.writeAttribute(QStringLiteral("hidden"), QStringLiteral("hidden"));
		xml.writeStartElement(QStringLiteral("h2"));
		xml.writeAttribute(QStringLiteral("lang"), QStringLiteral("en"));
		xml.writeCharacters(QStringLiteral("Landmarks"));
		xml.writeEndElement();
		xml.writeStartElement(QStringLiteral("ol"));
		xml.writeStartElement(QStringLiteral("li"));
		xml.writeStartElement(QStringLiteral("a"));
		xml.writeAttribute(QLatin1String(epubNamespace), QStringLiteral("type"), QStringLiteral("cover"));
		xml.writeAttribute(QStringLiteral("href"), QStringLiteral("cover.xhtml"));
		xml.writeAttribute(QStringLiteral("lang"), QStringLiteral("en"));
		xml.writeCharacters(QStringLiteral("Cover"));
		xml.writeEndElement();
		xml.writeEndElement();
		xml.writeEndElement();
		xml.writeEndElement();
	}
	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndDocument();
	return bytes;
}
} // namespace

QVector<TextAppearance> usedFontFaces(const Book& book)
{
	QVector<TextAppearance> faces;
	QSet<QString> seen;
	auto add = [&](const TextAppearance& a) {
		if (a.family.isEmpty())
			return;
		const QString key = a.family + QChar::Null + QString::number(a.bold) + QString::number(a.italic);
		if (seen.contains(key))
			return;
		seen.insert(key);
		TextAppearance face;
		face.family = a.family;
		face.bold = a.bold;
		face.italic = a.italic;
		faces.append(face);
	};
	for (const auto& block : contentBlocks(book))
	{
		add(block.markerStyle.appearance);
		for(const auto& box:block.containers)if(box.role==ContainerRole::ListItem)add(box.markerStyle.appearance);
		if (block.dropCap.enabled()) add(block.dropCap.appearance);
		for (const auto& run : block.runs)
			if (!run.text.isEmpty() && run.imageIndex < 0) add(run.appearance);
		for (const auto& cell : block.table.cells)
			for (const auto& paragraph : cell.paragraphs)
			{
				add(paragraph.markerStyle.appearance);
				if (paragraph.dropCap.enabled()) add(paragraph.dropCap.appearance);
				for (const auto& run : paragraph.runs)
					if (!run.text.isEmpty()) add(run.appearance);
			}
	}
	for (const auto& note : book.notes)
		for (const auto& paragraph : note.paragraphs)
		{
			add(paragraph.markerStyle.appearance);
			if (paragraph.dropCap.enabled()) add(paragraph.dropCap.appearance);
			for (const auto& run : paragraph.runs)
				if (!run.text.isEmpty()) add(run.appearance);
		}
	return faces;
}

QString fontAssetsValidationError(const Book& book)
{
	if (book.fonts.isEmpty())
		return {};
	if (!book.preserveTextAppearance)
		return QStringLiteral("Embedded fonts require Preserve supported text appearance. Remove the selected fonts or enable appearance preservation.");
	if (book.fonts.size() > EpubFont::maxBookFonts)
		return QStringLiteral("At most 32 font assets can be embedded.");
	const auto faces = usedFontFaces(book);
	qsizetype total = 0;
	QSet<QString> bindings;
	QSet<QByteArray> contents;
	for (const auto& font : book.fonts)
	{
		if (font.data.size() > EpubFont::maxBookFontBytes - total)
			return QStringLiteral("Selected fonts exceed the 128 MiB publication bound.");
		total += font.data.size();
		const auto error = fontValidationError(font);
		if (!error.isEmpty())
			return error;
		const QString key = font.family + QChar::Null + QString::number(font.bold) + QString::number(font.italic);
		if (bindings.contains(key) || contents.contains(font.data))
			return QStringLiteral("Duplicate font faces or full-font payloads are not supported. Remove the duplicate asset.");
		bindings.insert(key);
		contents.insert(font.data);
		const bool used = std::any_of(faces.cbegin(), faces.cend(), [&](const TextAppearance& a) {
			return a.family == font.family && a.bold == font.bold && a.italic == font.italic;
		});
		if (!used)
			return QStringLiteral("Selected font '%1' is no longer used by included EPUB text. Remove it from Fonts before exporting.").arg(font.family);
	}
	return {};
}

QString fontValidationError(const FontAsset& font)
{
	if (!font.licenceConfirmed)
		return QStringLiteral("Explicit confirmation that the font licence permits this EPUB distribution is required; technical flags are not a licence grant.");
	if (!EpubFont::validFamily(font.family))
		return QStringLiteral("Choose a valid, exact font family binding.");
	const auto inspected = EpubFont::inspect(font.data);
	if (!inspected.eligible())
		return inspected.detail;
	if (!inspected.families.contains(font.family) || font.bold != inspected.bold || font.italic != inspected.italic)
		return QStringLiteral("The requested CSS family/face does not match the selected font's Unicode name and static style metadata.");
	FT_Library library = nullptr;
	if (FT_Init_FreeType(&library) != 0)
		return QStringLiteral("The font validation engine could not be initialized.");
	FT_Face face = nullptr;
	const auto error = FT_New_Memory_Face(library, reinterpret_cast<const FT_Byte*>(font.data.constData()),
		static_cast<FT_Long>(font.data.size()), 0, &face);
	const bool usable = error == 0 && face && face->num_faces == 1 && face->num_glyphs > 0 && FT_IS_SCALABLE(face);
	if (face)
		FT_Done_Face(face);
	FT_Done_FreeType(library);
	if (!usable)
		return QStringLiteral("The font engine could not open one scalable outline face from the selected bytes.");
	return {};
}

QVector<FontCoverageWarning> fontCoverageWarnings(const Book& book)
{
	QVector<FontCoverageWarning> warnings;
	// Invalid assets already have a blocking diagnostic. Never inspect them as
	// if absence of a charmap warning meant they were eligible/covered.
	if (book.fonts.isEmpty() || !fontAssetsValidationError(book).isEmpty())
		return warnings;
	struct Engine
	{
		FT_Library library {nullptr};
		QVector<FT_Face> faces;
		~Engine()
		{
			for (auto face : faces) if (face) FT_Done_Face(face);
			if (library) FT_Done_FreeType(library);
		}
	} engine;
	if (FT_Init_FreeType(&engine.library) != 0)
		return {{"font-coverage-incomplete", "The Unicode character-map inspection engine could not be initialized. No font coverage is certified."}};
	struct State
	{
		FT_Face face {nullptr};
		QSet<char32_t> seen;
		QVector<char32_t> examples;
		int missing {0};
		bool incomplete {false};
		QVector<char32_t> sequenceExamples;
		QHash<quint64, bool> variantMappings;
		QVector<QPair<char32_t, char32_t>> unmappedVariants;
		QVector<char32_t> contextSelectors;
	};
	QVector<State> states(book.fonts.size());
	QHash<QString, qsizetype> bindings;
	auto key = [](const QString& family, bool bold, bool italic) {
		return family + QChar::Null + QString::number(bold) + QString::number(italic);
	};
	for (qsizetype index = 0; index < book.fonts.size(); ++index)
	{
		const auto& font = book.fonts.at(index);
		auto& state = states[index];
		const auto opened = FT_New_Memory_Face(engine.library, reinterpret_cast<const FT_Byte*>(font.data.constData()),
			static_cast<FT_Long>(font.data.size()), 0, &state.face);
		engine.faces.append(state.face);
		if (opened != 0 || !state.face || FT_Select_Charmap(state.face, FT_ENCODING_UNICODE) != 0)
		{
			state.face = nullptr;
			state.incomplete = true;
		}
		bindings.insert(key(font.family, font.bold, font.italic), index);
	}
	qsizetype remaining = 1024 * 1024;
	bool limited = false;
	auto genericSelector = [](char32_t scalar) {
		return (scalar >= 0xfe00 && scalar <= 0xfe0f) || (scalar >= 0xe0100 && scalar <= 0xe01ef);
	};
	auto mapping = [](State& state, char32_t base, char32_t selector) -> std::optional<bool> {
		const quint64 pair = (quint64(base) << 21) | quint64(selector);
		const auto cached = state.variantMappings.constFind(pair);
		if (cached != state.variantMappings.cend()) return cached.value();
		if (state.variantMappings.size() >= 4096) { state.incomplete = true; return {}; }
		const auto glyph = FT_Face_GetCharVariantIndex(state.face, base, selector);
		const bool usable = glyph != 0 && glyph < static_cast<FT_ULong>(state.face->num_glyphs);
		state.variantMappings.insert(pair, usable);
		return usable;
	};
	auto inspect = [&](const QString& text, const TextAppearance& appearance) {
		const auto binding = bindings.constFind(key(appearance.family, appearance.bold, appearance.italic));
		State* state = binding == bindings.cend() ? nullptr : &states[binding.value()];
		if (state && (appearance.allCaps || appearance.smallCaps))
		{
			// CSS transformations and OpenType features are reader/language dependent.
			// Checking only the untransformed source could give false missing/covered claims.
			state->incomplete = true;
			return;
		}
		// One compatible text span per call. Different font/style/position or
		// object/paragraph boundaries still require explicit context review.
		char32_t previous = 0;
		bool hasBase = false;
		for (qsizetype index = 0; index < text.size(); ++index)
		{
			if (remaining == 0) { limited = true; return; }
			--remaining;
			char32_t scalar = text.at(index).unicode();
			if (text.at(index).isHighSurrogate() && index + 1 < text.size() && text.at(index + 1).isLowSurrogate())
			{
				scalar = QChar::surrogateToUcs4(text.at(index), text.at(index + 1));
				++index;
			}
			else if (text.at(index).isSurrogate())
			{
				if (state) state->incomplete = true;
				hasBase = false;
				continue;
			}
			// U+2028 is emitted as an XHTML br, not drawn from this font.
			if (!state || !state->face || QChar::category(scalar) == QChar::Other_Control || scalar == 0x2028)
			{
				hasBase = false;
				continue;
			}
			if (genericSelector(scalar))
			{
				if (!hasBase)
				{
					if (state->contextSelectors.size() < 8 && !state->contextSelectors.contains(scalar))
					state->contextSelectors.append(scalar);
				}
				else if (const auto supported = mapping(*state, previous, scalar); supported && !*supported)
				{
					const QPair<char32_t, char32_t> pair {previous, scalar};
					if (state->unmappedVariants.size() < 8 && !state->unmappedVariants.contains(pair))
						state->unmappedVariants.append(pair);
				}
			}
			// Use ICU's derived Unicode property, not category Cf or a partial
			// selector list. Some Cf characters are visible and DO need coverage;
			// some Mn/Lo/unassigned scalars are default-ignorable. Never delete them
			// from the book: only exempt independent glyph checks and flag review.
			if (u_hasBinaryProperty(static_cast<UChar32>(scalar), UCHAR_DEFAULT_IGNORABLE_CODE_POINT))
			{
				if (state->sequenceExamples.size() < 8 && !state->sequenceExamples.contains(scalar))
					state->sequenceExamples.append(scalar);
				hasBase = false;
				continue;
			}
			previous = scalar;
			hasBase = true;
			// A declared non-default UVS can supply the glyph even if the ordinary
			// cmap has no base entry. Do not mark that base missing or cache it as
			// independently covered: an ordinary occurrence still needs its own check.
			if (remaining > 0 && index + 1 < text.size())
			{
				char32_t next = text.at(index + 1).unicode();
				if (text.at(index + 1).isHighSurrogate() && index + 2 < text.size() && text.at(index + 2).isLowSurrogate())
					next = QChar::surrogateToUcs4(text.at(index + 1), text.at(index + 2));
				if (genericSelector(next))
					if (const auto supported = mapping(*state, scalar, next); supported && *supported) continue;
			}
			if (state->seen.contains(scalar)) continue;
			if (state->seen.size() >= 16384) { state->incomplete = true; continue; }
			state->seen.insert(scalar);
			if (FT_Get_Char_Index(state->face, scalar) == 0)
			{
				++state->missing;
				if (state->examples.size() < 8) state->examples.append(scalar);
			}
		}
	};
	QString span;
	TextAppearance spanAppearance;
	TextPosition spanPosition = TextPosition::Normal;
	const auto flush = [&]() { if (!span.isEmpty()) inspect(span, spanAppearance); span.clear(); };
	const auto append = [&](const QString& text, const TextAppearance& appearance, TextPosition position) {
		if (limited || text.isEmpty()) return;
		if (!span.isEmpty() && (!(spanAppearance == appearance) || spanPosition != position)) flush();
		spanAppearance = appearance; spanPosition = position;
		// At most two UTF-16 units per remaining scalar; never concatenate an
		// unbounded authored story to perform a one-million-scalar inspection.
		const qsizetype capacity = qMax<qsizetype>(0, remaining * 2 - span.size());
		span += text.left(capacity);
		if (text.size() > capacity) { flush(); limited = true; }
	};
	const auto inspectMarker = [&](const ListMarkerStyle& style, const QString& label) {
		if(style.isEmpty())return;
		flush();
		if(!label.isEmpty())inspect(label,style.appearance);
		else { // A writer-generated fallback is not an inspected native label.
			const auto found=bindings.constFind(key(style.appearance.family,style.appearance.bold,style.appearance.italic));
			if(found!=bindings.cend())states[found.value()].incomplete=true;
		}
	};
	for (const auto& block : contentBlocks(book))
	{
		inspectMarker(block.markerStyle,block.kind==BlockKind::OrderedItem?block.listLabel:(block.bulletLabel.isEmpty()?QString(QChar(0x2022)):block.bulletLabel));
		for(const auto& box:block.containers)if(box.role==ContainerRole::ListItem)inspectMarker(box.markerStyle,box.listLabel);
		for (const auto& run : block.runs)
		{
			if (run.imageIndex >= 0 || !run.noteTarget.isEmpty() || !run.anchor.isEmpty())
			{
				flush();
				if (run.imageIndex < 0 && !run.text.isEmpty()) inspect(run.text, run.appearance);
			}
			else append(run.text, run.appearance, run.position);
		}
		flush();
		for (const auto& cell : block.table.cells)
			for (const auto& paragraph : cell.paragraphs) {
				inspectMarker(paragraph.markerStyle,paragraph.listLabel);
				for (const auto& run : paragraph.runs) append(run.text, run.appearance, run.position);
				flush();
			}
	}
	for (const auto& note : book.notes)
		for (const auto& paragraph : note.paragraphs) {
			inspectMarker(paragraph.markerStyle,paragraph.ordered?paragraph.listLabel:(paragraph.bulletLabel.isEmpty()?QString(QChar(0x2022)):paragraph.bulletLabel));
			for (const auto& run : paragraph.runs) append(run.text, run.appearance, run.position);
			flush();
		}
	// CSS, not this exporter, selects the first typographic letter (which may
	// include punctuation or several code points). Do not claim cmap coverage
	// for a guessed substring or incorrectly inspect the whole story in its face.
	const auto reviewCap = [&](const DropCap& cap) {
		if (!cap.enabled() || cap.appearance.isEmpty()) return;
		const auto& a = cap.appearance;
		const auto found = bindings.constFind(key(a.family, a.bold, a.italic));
		if (found != bindings.cend()) states[found.value()].incomplete = true;
	};
	for (const auto& block : contentBlocks(book)) {
		reviewCap(block.dropCap);
		for (const auto& cell : block.table.cells) for (const auto& p : cell.paragraphs) reviewCap(p.dropCap);
	}
	for (const auto& note : book.notes) for (const auto& p : note.paragraphs) reviewCap(p.dropCap);
	int unembedded = 0;
	QStringList fallbackExamples;
	for (const auto& face : usedFontFaces(book))
		if (!bindings.contains(key(face.family, face.bold, face.italic)))
		{
			++unembedded;
			if (fallbackExamples.size() < 8)
				fallbackExamples.append(QStringLiteral("%1 (%2, %3)").arg(face.family, face.bold ? "700" : "400", face.italic ? "italic" : "normal"));
		}
	if (unembedded)
		warnings.append({"font-reader-fallback", QStringLiteral("%1 included text faces have no matching embedded snapshot (examples: %2). Readers may substitute, synthesize a face or show missing characters; no installed-font fallback is verified.").arg(unembedded).arg(fallbackExamples.join(", "))});
	for (qsizetype index = 0; index < states.size(); ++index)
	{
		const auto& state = states.at(index);
		const auto& font = book.fonts.at(index);
		const auto label = QStringLiteral("%1 (%2, %3)").arg(font.family, font.bold ? "700" : "400", font.italic ? "italic" : "normal");
		const auto firstWarning = warnings.size();
		auto codepoints = [](const QVector<char32_t>& scalars) {
			QStringList examples;
			for (auto scalar : scalars)
				examples.append(QStringLiteral("U+%1").arg(static_cast<quint32>(scalar), 4, 16, QLatin1Char('0')).toUpper());
			return examples.join(", ");
		};
		if (state.missing)
		{
			warnings.append({"font-missing-glyphs", QStringLiteral("Embedded font %1 has no Unicode character-map glyph for %2 distinct inspected characters (examples: %3). Select a matching font with those characters or review the output in a reader. Export is allowed, but fallback may differ or show missing characters.").arg(label).arg(state.missing).arg(codepoints(state.examples))});
		}
		if (!state.sequenceExamples.isEmpty())
			warnings.append({"font-sequence-review", QStringLiteral("Text using embedded font %1 contains Unicode default-ignorable characters (examples: %2). They are preserved, not counted as independent missing glyphs. Their shaping, variation, joining, bidi or other layout effects need reader review; a character-map check cannot certify these sequences. Export is allowed.").arg(label, codepoints(state.sequenceExamples))});
		if (!state.unmappedVariants.isEmpty())
		{
			QStringList examples;
			for (const auto& pair : state.unmappedVariants)
				examples.append(codepoints({pair.first, pair.second}));
			warnings.append({"font-variation-mapping", QStringLiteral("Embedded font %1 has no usable explicit Unicode variation mapping for inspected compatible text spans (examples: %2). A reader may use a default glyph, shaping rules or fallback; this is not proof that the sequence is unsupported or invalid. Review appearance in a reader. Text is preserved and export is allowed.").arg(label, examples.join("; "))});
		}
		if (!state.contextSelectors.isEmpty())
			warnings.append({"font-variation-context", QStringLiteral("Variation selectors using embedded font %1 need context review (examples: %2): no adjacent eligible base was inspected in the same compatible text span. A pair can cross a style/font boundary; this is not an invalid-sequence diagnosis. Text is preserved and export is allowed.").arg(label, codepoints(state.contextSelectors))});
		if (state.incomplete)
			warnings.append({"font-coverage-incomplete", QStringLiteral("Unicode character-map inspection for %1 is incomplete: transformed/small-caps text, a reader-selected drop-cap initial, unavailable Unicode mapping or a character/variation-pair bound needs separate review. No complete coverage is certified.").arg(label)});
		for (qsizetype n = firstWarning; n < warnings.size(); ++n)
		{
			auto& warning = warnings[n];
			warning.face.family = font.family; warning.face.bold = font.bold; warning.face.italic = font.italic;
			if (warning.code == QLatin1String("font-missing-glyphs")) warning.characters = state.examples;
			else if (warning.code == QLatin1String("font-sequence-review")) warning.characters = state.sequenceExamples;
			else if (warning.code == QLatin1String("font-variation-context")) warning.characters = state.contextSelectors;
			else if (warning.code == QLatin1String("font-variation-mapping"))
				for (const auto& pair : state.unmappedVariants) if (!warning.characters.contains(pair.second)) warning.characters.append(pair.second);
		}
	}
	if (limited)
		warnings.append(FontCoverageWarning {"font-coverage-incomplete", "Unicode character-map inspection reached its 1,048,576-scalar bound. Remaining text was not checked; review in a reader. No complete coverage is certified."});
	return warnings;
}

FontReadResult readFont(const QString& path, const QString& family, bool bold, bool italic, bool licenceConfirmed)
{
	if (!licenceConfirmed)
		return {{}, QStringLiteral("Confirm that the font licence permits this EPUB distribution before reading an embedding asset.")};
	if (!EpubFont::validFamily(family) || path.isEmpty() || path.contains(QChar::Null) || !QDir::isAbsolutePath(path) || !QFileInfo(path).isFile())
		return {{}, QStringLiteral("Choose an existing font using an absolute path and an exact supported family name.")};
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
		return {{}, QStringLiteral("The selected font cannot be read.")};
	if (file.size() < 12 || file.size() > EpubFont::maxFontBytes)
		return {{}, QStringLiteral("The selected font is empty/incomplete or exceeds the 32 MiB bound.")};
	const auto bytes = file.read(EpubFont::maxFontBytes + 1);
	if (file.error() != QFile::NoError || bytes.size() != file.size() || bytes.size() > EpubFont::maxFontBytes)
		return {{}, QStringLiteral("The font could not be snapshotted completely within the supported bound.")};
	FontAsset font {bytes, family, bold, italic, true};
	const auto error = fontValidationError(font);
	if (!error.isEmpty())
		return {{}, error};
	return {font, QStringLiteral("Full original font bytes, including font metadata, will be included. No conversion, subsetting, installation or licence inference was performed.")};
}

ImageAsset rectangleImageAsset(const RectangleStyle& style)
{
	return {rectangleBytes(style), QStringLiteral("image/svg+xml"), style};
}

QString coverValidationError(const Cover& cover)
{
	return inspectCover(cover);
}

CoverResult readCover(const QString& path, const QString& altText)
{
	if (path.isEmpty() || path.contains(QChar::Null) || !QDir::isAbsolutePath(path) || !QFileInfo(path).isFile())
		return {{}, QStringLiteral("Choose an existing cover file using an absolute local path."), {}};
	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
		return {{}, QStringLiteral("The selected cover file cannot be read."), {}};
	if (file.size() <= 0 || file.size() > maxCoverBytes)
		return {{}, QStringLiteral("The cover file must be non-empty and no larger than 32 MiB."), {}};
	const auto bytes = file.read(maxCoverBytes + 1);
	if (bytes.size() > maxCoverBytes || bytes.size() != file.size() || file.error() != QFile::NoError)
		return {{}, QStringLiteral("The cover file could not be read completely within the 32 MiB limit."), {}};
	QBuffer buffer;
	buffer.setData(bytes);
	buffer.open(QIODevice::ReadOnly);
	QImageReader reader(&buffer);
	reader.setDecideFormatFromContent(true);
	const auto format = reader.format().toLower();
	const QString media = format == QByteArrayLiteral("png") ? QStringLiteral("image/png") :
		format == QByteArrayLiteral("jpeg") || format == QByteArrayLiteral("jpg") ? QStringLiteral("image/jpeg") : QString();
	Cover cover {{bytes, media}, altText.trimmed().isEmpty() ? QFileInfo(path).fileName() : altText};
	QSize size;
	const auto error = inspectCover(cover, &size);
	if (!error.isEmpty())
		return {{}, error, {}};
	return {cover, {}, size};
}

QVector<ChapterSummary> chapterOutline(const Book& book)
{
	QVector<ChapterSummary> result;
	if (book.blocks.isEmpty() || !validChapterSplitLevel(book.chapterSplitLevel))
		return result;
	for (const auto& chapter : splitChapters(book))
		result.append({chapter.fileName, chapterTitle(book, chapter), chapter.firstBlock, chapter.endBlock - chapter.firstBlock});
	return result;
}

Result writeBook(const Book& source, const QString& outputPath)
{
	if (!validBook(source) || outputPath.isEmpty())
		return { Status::InvalidInput, QStringLiteral("EPUB requires an identifier, title, language, and valid ordered content.") };
	Book book=source; // Export-local normalization; source text/runs are immutable.
	const auto normalizeBlocks=[](QVector<Block>& blocks){
		for(auto& block:blocks){
			normalizeInitialRuns(block.text,block.runs,block.dropCap,&block.runs);
			for(auto& cell:block.table.cells)for(auto& paragraph:cell.paragraphs)
				normalizeInitialRuns(paragraph.text,paragraph.runs,paragraph.dropCap,&paragraph.runs);
		}
	};
	const auto needsInitials=[](const QVector<Block>& blocks){
		for(const auto& block:blocks){if(block.dropCap.preserveCluster)return true;
			for(const auto& cell:block.table.cells)for(const auto& paragraph:cell.paragraphs)if(paragraph.dropCap.preserveCluster)return true;}
		return false;
	};
	const bool normalize=needsInitials(source.blocks)||std::any_of(source.notes.cbegin(),source.notes.cend(),[&](const auto& note){
		return needsInitials(note.blocks)||std::any_of(note.paragraphs.cbegin(),note.paragraphs.cend(),[](const auto& paragraph){return paragraph.dropCap.preserveCluster;});
	});
	if(normalize){
		normalizeBlocks(book.blocks);
		for(auto& note:book.notes){normalizeBlocks(note.blocks);for(auto& paragraph:note.paragraphs)normalizeInitialRuns(paragraph.text,paragraph.runs,paragraph.dropCap,&paragraph.runs);}
	}
	const QVector<Chapter> chapters = splitChapters(book);
	NoteLocations noteLocations;
	for (qsizetype index = 0; index < book.notes.size(); ++index)
	{
		const auto& note = book.notes.at(index);
		NoteLocation location;
		location.id = QStringLiteral("epub-note-%1").arg(index + 1);
		location.callId = QStringLiteral("epub-noteref-%1").arg(index + 1);
		location.href = (note.endnote ? QStringLiteral("notes.xhtml#") : QStringLiteral("#")) + location.id;
		noteLocations.insert(note.key, location);
	}
	for (const auto& chapter : chapters)
		for (qsizetype block = chapter.firstBlock; block < chapter.endBlock; ++block) {
			for (const auto& run : book.blocks.at(block).runs)
				if (!run.noteTarget.isEmpty())
				{
					auto& location = noteLocations[run.noteTarget];
					location.callHref = chapter.fileName + QLatin1Char('#') + location.callId;
					if (location.href.startsWith(QLatin1Char('#')))
						location.href.prepend(chapter.fileName);
				}
			for(const auto& cell:book.blocks.at(block).table.cells)for(const auto& paragraph:cell.paragraphs)for(const auto& run:paragraph.runs)
				if(!run.noteTarget.isEmpty()){auto& location=noteLocations[run.noteTarget];location.callHref=chapter.fileName+QLatin1Char('#')+location.callId;if(location.href.startsWith(QLatin1Char('#')))location.href.prepend(chapter.fileName);}
		}
	QHash<QString, QString> targetHrefs;
	for (const auto& chapter : chapters)
		for (qsizetype index = chapter.firstBlock; index < chapter.endBlock; ++index)
			for (const auto& run : book.blocks.at(index).runs)
				if (!run.anchor.isEmpty())
					targetHrefs.insert(run.anchor, chapter.fileName + QStringLiteral("#epub-target-%1").arg(targetHrefs.size() + 1));
	const QFileInfo outputInfo(outputPath);
	if (outputInfo.exists() || outputInfo.isSymLink())
		return { Status::OutputExists, QStringLiteral("The output file already exists.") };
	const QDir outputDir = outputInfo.absoluteDir();
	if (!outputDir.exists())
		return { Status::IoError, QStringLiteral("The output directory does not exist.") };
	QTemporaryDir staging(outputDir.filePath(QStringLiteral(".scribus-epub-XXXXXX")));
	if (!staging.isValid())
		return { Status::IoError, QStringLiteral("Could not create a temporary EPUB directory.") };
	const QDir temp(staging.path());
	const bool noteImages=std::any_of(book.notes.cbegin(),book.notes.cend(),[](const auto& note){return !note.images.isEmpty();});
	Book styledBook=book;styledBook.blocks=contentBlocks(book);
	if (!temp.mkpath(QStringLiteral("META-INF")) || !temp.mkpath(QStringLiteral("OEBPS")) ||
		((!book.images.isEmpty() || book.cover || noteImages) && !temp.mkpath(QStringLiteral("OEBPS/images"))) ||
		(!book.fonts.isEmpty() && !temp.mkpath(QStringLiteral("OEBPS/fonts"))) ||
		!writeFile(temp.filePath(QStringLiteral("mimetype")), QByteArrayLiteral("application/epub+zip")) ||
		!writeFile(temp.filePath(QStringLiteral("META-INF/container.xml")), containerXml()) ||
		!writeFile(temp.filePath(QStringLiteral("OEBPS/content.opf")), packageXml(book, chapters)) ||
		!writeFile(temp.filePath(QStringLiteral("OEBPS/nav.xhtml")), navigationXml(book, chapters)) ||
		!writeFile(temp.filePath(QStringLiteral("OEBPS/styles.css")), stylesheet(styledBook)))
		return { Status::IoError, QStringLiteral("Could not write temporary EPUB content.") };
	if (book.cover && (!writeFile(temp.filePath(QStringLiteral("OEBPS/cover.xhtml")), coverXml(book)) ||
		!writeFile(temp.filePath(QStringLiteral("OEBPS/images/") + coverImageFileName(*book.cover)), book.cover->image.data)))
		return {Status::IoError, QStringLiteral("Could not write the EPUB cover.")};
	for (const Chapter& chapter : chapters)
	{
		if (!writeFile(temp.filePath(QStringLiteral("OEBPS/") + chapter.fileName), chapterXml(book, chapter, targetHrefs, noteLocations)))
			return { Status::IoError, QStringLiteral("Could not write temporary EPUB chapter content.") };
	}
	if (hasEndnotes(book) && !writeFile(temp.filePath(QStringLiteral("OEBPS/notes.xhtml")), endnotesXml(book, noteLocations)))
		return {Status::IoError, QStringLiteral("Could not write temporary EPUB endnotes.")};
	for (qsizetype index = 0; index < book.images.size(); ++index)
	{
		if (!writeFile(temp.filePath(QStringLiteral("OEBPS/images/") + imageFileName(index, book.images.at(index))),
			book.images.at(index).data))
			return { Status::IoError, QStringLiteral("Could not write temporary EPUB image content.") };
	}
	for (qsizetype index = 0; index < book.fonts.size(); ++index)
		if (!writeFile(temp.filePath(QStringLiteral("OEBPS/fonts/") + fontFileName(index, book.fonts.at(index))), book.fonts.at(index).data))
			return {Status::IoError, QStringLiteral("Could not write temporary EPUB font content.")};
	for(qsizetype n=0;n<book.notes.size();++n)for(qsizetype i=0;i<book.notes[n].images.size();++i)
		if(!writeFile(temp.filePath(QStringLiteral("OEBPS/images/epub-note-%1-").arg(n+1)+imageFileName(i,book.notes[n].images[i])),book.notes[n].images[i].data))
			return {Status::IoError,QStringLiteral("Could not write temporary EPUB note image content.")};
	Zip zip;
	const QString archivePath = temp.filePath(QStringLiteral("book.epub"));
	if (zip.createArchive(archivePath) != Zip::Ok)
		return { Status::ArchiveError, QStringLiteral("Could not create the EPUB archive.") };
	bool added =
		zip.addFile(temp.filePath(QStringLiteral("mimetype")), QString(), Zip::IgnorePaths, Zip::Store) == Zip::Ok &&
		zip.addFile(temp.filePath(QStringLiteral("META-INF/container.xml")), QStringLiteral("META-INF"), Zip::IgnoreRoot, Zip::AutoFull) == Zip::Ok &&
		zip.addFile(temp.filePath(QStringLiteral("OEBPS/content.opf")), QStringLiteral("OEBPS"), Zip::IgnoreRoot, Zip::AutoFull) == Zip::Ok &&
		zip.addFile(temp.filePath(QStringLiteral("OEBPS/nav.xhtml")), QStringLiteral("OEBPS"), Zip::IgnoreRoot, Zip::AutoFull) == Zip::Ok &&
		zip.addFile(temp.filePath(QStringLiteral("OEBPS/styles.css")), QStringLiteral("OEBPS"), Zip::IgnoreRoot, Zip::AutoFull) == Zip::Ok;
	if (book.cover)
		added = added && zip.addFile(temp.filePath(QStringLiteral("OEBPS/cover.xhtml")), QStringLiteral("OEBPS"), Zip::IgnoreRoot, Zip::AutoFull) == Zip::Ok &&
			zip.addFile(temp.filePath(QStringLiteral("OEBPS/images/") + coverImageFileName(*book.cover)), QStringLiteral("OEBPS/images"), Zip::IgnoreRoot, Zip::AutoFull) == Zip::Ok;
	for (const Chapter& chapter : chapters)
	{
		added = added && zip.addFile(temp.filePath(QStringLiteral("OEBPS/") + chapter.fileName),
			QStringLiteral("OEBPS"), Zip::IgnoreRoot, Zip::AutoFull) == Zip::Ok;
	}
	if (hasEndnotes(book))
		added = added && zip.addFile(temp.filePath(QStringLiteral("OEBPS/notes.xhtml")),
			QStringLiteral("OEBPS"), Zip::IgnoreRoot, Zip::AutoFull) == Zip::Ok;
	for (qsizetype index = 0; index < book.images.size(); ++index)
	{
		added = added && zip.addFile(temp.filePath(QStringLiteral("OEBPS/images/") + imageFileName(index, book.images.at(index))),
			QStringLiteral("OEBPS/images"), Zip::IgnoreRoot, Zip::AutoFull) == Zip::Ok;
	}
	for (qsizetype index = 0; index < book.fonts.size(); ++index)
		added = added && zip.addFile(temp.filePath(QStringLiteral("OEBPS/fonts/") + fontFileName(index, book.fonts.at(index))),
			QStringLiteral("OEBPS/fonts"), Zip::IgnoreRoot, Zip::AutoFull) == Zip::Ok;
	for(qsizetype n=0;n<book.notes.size();++n)for(qsizetype i=0;i<book.notes[n].images.size();++i)
		added=added&&zip.addFile(temp.filePath(QStringLiteral("OEBPS/images/epub-note-%1-").arg(n+1)+imageFileName(i,book.notes[n].images[i])),
			QStringLiteral("OEBPS/images"),Zip::IgnoreRoot,Zip::AutoFull)==Zip::Ok;
	const bool closed = zip.closeArchive() == Zip::Ok;
	if (!added || !closed)
		return { Status::ArchiveError, QStringLiteral("Could not finish the EPUB archive.") };
	const QFileInfo finalOutput(outputPath);
	if (finalOutput.exists() || finalOutput.isSymLink() || !QFile::rename(archivePath, outputPath))
		return { Status::IoError, QStringLiteral("Could not move the EPUB to the requested path.") };
	return { Status::Exported, {} };
}

namespace
{
constexpr auto fixedSvgNamespace = "http://www.w3.org/2000/svg";
constexpr auto fixedXlinkNamespace = "http://www.w3.org/1999/xlink";

QString fixedNumber(double value) { return QString::number(value, 'g', 15); }
QString fixedPageName(qsizetype index) { return QStringLiteral("page-%1.xhtml").arg(index + 1); }
QString fixedFontKey(const QString& family, bool bold, bool italic)
{
	return family + QChar(0x1f) + (bold ? QLatin1Char('b') : QLatin1Char('n')) + (italic ? QLatin1Char('i') : QLatin1Char('n'));
}

bool fixedCoordinate(double value) { return std::isfinite(value) && std::abs(value) <= 1000000; }
bool fixedDimension(double value) { return fixedCoordinate(value) && value > 0; }
bool fixedTransform(const FixedTransform& matrix)
{
	return matrix.isAffine() && matrix.isInvertible() && fixedCoordinate(matrix.m11()) &&
		fixedCoordinate(matrix.m12()) && fixedCoordinate(matrix.m21()) && fixedCoordinate(matrix.m22()) &&
		fixedCoordinate(matrix.dx()) && fixedCoordinate(matrix.dy());
}

QString fixedHref(const FixedLink& link)
{
	if (!link.external.isEmpty()) return link.external;
	if (link.page < 0) return {};
	return fixedPageName(link.page) + (link.target.isEmpty() ? QStringLiteral("#page") : QStringLiteral("#fxl-") + link.target);
}

QByteArray fixedStylesheet(const FixedLayoutBook& book)
{
	QByteArray css = "html,body{margin:0;padding:0;}\n.fxl-page{position:relative;overflow:hidden;background:white;}\n"
		".fxl-object{position:absolute;left:0;top:0;width:100%;height:100%;pointer-events:none;}\n"
		".fxl-object text,.fxl-object a{pointer-events:auto;}\n.fxl-object text{white-space:pre;}\n"
		".fxl-object a:focus text{text-decoration-line:underline;text-decoration-color:#005fcc;text-decoration-thickness:2px;}\n"
		".fxl-focus-ring{visibility:hidden;pointer-events:none;}\n"
		".fxl-object a:focus .fxl-focus-ring{visibility:visible;}\n";
	for (qsizetype index = 0; index < book.fonts.size(); ++index)
	{
		const auto& font = book.fonts[index];
		css += QStringLiteral("@font-face{font-family:%1;src:url('fonts/%2') format('%3');font-weight:%4;font-style:%5;}\n")
			.arg(quotedFontFamily(font.family), fontFileName(index, font), font.data.startsWith("OTTO") ? QStringLiteral("opentype") : QStringLiteral("truetype"),
				font.bold ? QStringLiteral("700") : QStringLiteral("400"), font.italic ? QStringLiteral("italic") : QStringLiteral("normal")).toUtf8();
	}
	return css;
}

bool sameFixedTransform(const FixedTransform& a,const FixedTransform& b)
{ return a.a==b.a && a.b==b.b && a.c==b.c && a.d==b.d && a.tx==b.tx && a.ty==b.ty; }

bool continuousFixedText(const FixedElement& a,const FixedElement& b)
{
	const auto* left=std::get_if<FixedText>(&a.content); const auto* right=std::get_if<FixedText>(&b.content);
	if (!left || !right || left->continuityGroup<0 || left->continuityGroup!=right->continuityGroup ||
		left->direction!=TextDirection::Ltr || right->direction!=TextDirection::Ltr || left->language!=right->language ||
		left->baseline.y()!=right->baseline.y() || right->baseline.x()<left->baseline.x() || left->tabLeader || right->tabLeader || left->text.contains(QChar(9)) || right->text.contains(QChar(9)) ||
		a.zOrder+1!=b.zOrder || a.opacity!=1 || b.opacity!=1 || !sameFixedTransform(a.transform,b.transform) || a.clips.size()!=b.clips.size() ||
		a.link.external!=b.link.external || a.link.page!=b.link.page || a.link.target!=b.link.target) return false;
	for (int i=0;i<a.clips.size();++i)
		if (a.clips[i].bounds!=b.clips[i].bounds || !sameFixedTransform(a.clips[i].transform,b.clips[i].transform)) return false;
	return true;
}

QHash<int, int> fixedPaintCounts(const FixedPage& page)
{
	QHash<int, int> counts;
	for (const auto& element : page.elements) ++counts[element.zOrder];
	return counts;
}

QString fixedPathData(const FixedPath& path)
{
	const auto point = [](const QPointF& value) { return fixedNumber(value.x()) + QLatin1Char(' ') + fixedNumber(value.y()); };
	QStringList data;
	for (const auto& segment : path.segments)
	{
		switch (segment.command)
		{
			case FixedPathCommand::Move: data.append(QLatin1Char('M') + point(segment.end)); break;
			case FixedPathCommand::Line: data.append(QLatin1Char('L') + point(segment.end)); break;
			case FixedPathCommand::Cubic: data.append(QLatin1Char('C') + point(segment.control1) + QLatin1Char(' ') + point(segment.control2) + QLatin1Char(' ') + point(segment.end)); break;
			case FixedPathCommand::Close: data.append(QStringLiteral("Z")); break;
		}
	}
	return data.join(QLatin1Char(' '));
}

// The control polygon encloses the curve, so this never cuts into the shape.
QRectF fixedPathBounds(const FixedPath& path)
{
	double left = 0, top = 0, right = 0, bottom = 0;
	bool first = true;
	const auto include = [&](const QPointF& value) {
		left = first ? value.x() : std::min(left, value.x()); right = first ? value.x() : std::max(right, value.x());
		top = first ? value.y() : std::min(top, value.y()); bottom = first ? value.y() : std::max(bottom, value.y());
		first = false;
	};
	for (const auto& segment : path.segments)
	{
		if (segment.command == FixedPathCommand::Close) continue;
		if (segment.command == FixedPathCommand::Cubic) { include(segment.control1); include(segment.control2); }
		include(segment.end);
	}
	return QRectF(left, top, right - left, bottom - top);
}

bool validFixedPath(const FixedPath& path)
{
	static const QRegularExpression color(QStringLiteral("^#[0-9a-fA-F]{6}$"));
	const auto opacity = [](double value) { return std::isfinite(value) && value >= 0 && value <= 1; };
	const auto point = [](const QPointF& value) { return fixedCoordinate(value.x()) && fixedCoordinate(value.y()); };
	const bool filled = path.fill != QLatin1String("none");
	if (path.segments.isEmpty() || path.segments.size() > 16384 || path.strokes.size() > 32 || (!filled && path.strokes.isEmpty()) ||
		(filled && !color.match(path.fill).hasMatch()) || !opacity(path.fillOpacity) || !opacity(path.strokeOpacity)) return false;
	bool open = false, drawn = false;
	for (const auto& segment : path.segments)
	{
		if (segment.command == FixedPathCommand::Move) open = true;
		else if (!open) return false; // Every contour needs its own start.
		else if (segment.command == FixedPathCommand::Close) open = false;
		else if (segment.command == FixedPathCommand::Line || segment.command == FixedPathCommand::Cubic) drawn = true;
		else return false;
		if (segment.command != FixedPathCommand::Close && !point(segment.end)) return false;
		if (segment.command == FixedPathCommand::Cubic && (!point(segment.control1) || !point(segment.control2))) return false;
	}
	for (const auto& stroke : path.strokes)
	{
		if (!color.match(stroke.color).hasMatch() || !fixedDimension(stroke.width) || stroke.cap < 0 || stroke.cap > 2 ||
			stroke.join < 0 || stroke.join > 2 || stroke.dashes.size() > 64 || !fixedCoordinate(stroke.dashOffset)) return false;
		double total = 0;
		for (double dash : stroke.dashes) { if (!fixedCoordinate(dash) || dash < 0) return false; total += dash; }
		if (!stroke.dashes.isEmpty() && total <= 0) return false;
	}
	return drawn;
}

void writeFixedPath(QXmlStreamWriter& xml, const FixedPath& path)
{
	const auto data = fixedPathData(path);
	// SVG paints one fill and one stroke per path. Compound native borders
	// repeat only the outline, above the single fill and in native order.
	for (qsizetype index = 0; index < std::max<qsizetype>(1, path.strokes.size()); ++index)
	{
		xml.writeEmptyElement(QStringLiteral("path"));
		xml.writeAttribute(QStringLiteral("d"), data);
		xml.writeAttribute(QStringLiteral("fill"), index ? QStringLiteral("none") : path.fill);
		if (!index && path.fill != QLatin1String("none"))
		{
			xml.writeAttribute(QStringLiteral("fill-rule"), path.evenOdd ? QStringLiteral("evenodd") : QStringLiteral("nonzero"));
			xml.writeAttribute(QStringLiteral("fill-opacity"), fixedNumber(path.fillOpacity));
		}
		if (index >= path.strokes.size()) { xml.writeAttribute(QStringLiteral("stroke"), QStringLiteral("none")); continue; }
		const auto& stroke = path.strokes[index];
		xml.writeAttribute(QStringLiteral("stroke"), stroke.color);
		xml.writeAttribute(QStringLiteral("stroke-width"), fixedNumber(stroke.width));
		xml.writeAttribute(QStringLiteral("stroke-opacity"), fixedNumber(path.strokeOpacity));
		xml.writeAttribute(QStringLiteral("stroke-linecap"), stroke.cap == 1 ? QStringLiteral("round") : stroke.cap == 2 ? QStringLiteral("square") : QStringLiteral("butt"));
		xml.writeAttribute(QStringLiteral("stroke-linejoin"), stroke.join == 1 ? QStringLiteral("round") : stroke.join == 2 ? QStringLiteral("bevel") : QStringLiteral("miter"));
		// The native painter limits miters at 10; the SVG default of 4 would
		// flatten sharp corners that the page shows as points.
		xml.writeAttribute(QStringLiteral("stroke-miterlimit"), QStringLiteral("10"));
		if (!stroke.dashes.isEmpty())
		{
			QStringList dashes;
			for (double dash : stroke.dashes) dashes.append(fixedNumber(dash));
			xml.writeAttribute(QStringLiteral("stroke-dasharray"), dashes.join(QLatin1Char(' ')));
			xml.writeAttribute(QStringLiteral("stroke-dashoffset"), fixedNumber(stroke.dashOffset));
		}
	}
}

qsizetype fixedTextEnd(const FixedPage& page, const QHash<int, int>& paintCounts, qsizetype start)
{
	auto end = start + 1;
	while (end < page.elements.size() && paintCounts.value(page.elements[end - 1].zOrder) == 1 &&
		paintCounts.value(page.elements[end].zOrder) == 1 && continuousFixedText(page.elements[end - 1], page.elements[end])) ++end;
	return end;
}

using FixedLinkTargets = QVector<QHash<QString, QString>>;

FixedLinkTargets fixedLinkTargets(const FixedLayoutBook& book)
{
	FixedLinkTargets targets(book.pages.size());
	for (qsizetype p = 0; p < book.pages.size(); ++p)
	{
		const auto& page = book.pages[p];
		const auto counts = fixedPaintCounts(page);
		for (qsizetype start = 0; start < page.elements.size();)
		{
			const auto end = fixedTextEnd(page, counts, start);
			// Continuous linked runs are one source link. Retain their tspan IDs,
			// but resolve inbound links to the focusable anchor, not a paint node.
			if (end > start + 1 && !fixedHref(page.elements[start].link).isEmpty())
				for (auto part = start + 1; part < end; ++part)
					targets[p].insert(page.elements[part].key, page.elements[start].key);
			start = end;
		}
	}
	return targets;
}

QString fixedHref(const FixedLink& link, const FixedLinkTargets& targets)
{
	auto resolved = link;
	if (link.page >= 0 && !link.target.isEmpty())
		resolved.target = targets[link.page].value(link.target, link.target);
	return fixedHref(resolved);
}

void writeFixedTextAttributes(QXmlStreamWriter& xml,const FixedText& text)
{
	xml.writeAttribute(QStringLiteral("x"),fixedNumber(text.baseline.x()));
	xml.writeAttribute(QStringLiteral("y"),fixedNumber(text.baseline.y()));
	xml.writeAttribute(QStringLiteral("direction"),text.direction==TextDirection::Rtl?QStringLiteral("rtl"):QStringLiteral("ltr"));
	xml.writeAttribute(QStringLiteral("unicode-bidi"),QStringLiteral("embed"));
	xml.writeAttribute(QLatin1String(xmlNamespace),QStringLiteral("space"),QStringLiteral("preserve"));
	if (!text.language.isEmpty())
	{
		xml.writeAttribute(QStringLiteral("lang"),text.language);
		xml.writeAttribute(QLatin1String(xmlNamespace),QStringLiteral("lang"),text.language);
	}
	auto appearance=text.appearance; appearance.size=0;
	auto style=appearanceStyle(appearance)+QStringLiteral(" font-size:%1px;").arg(fixedNumber(text.appearance.size));
	if (text.text==QString(QChar(9))) style+=QStringLiteral(" white-space:pre;");
	if (!text.fontFeatures.isEmpty())
	{
		QStringList features;
		for (auto it=text.fontFeatures.cbegin();it!=text.fontFeatures.cend();++it) features.append(QStringLiteral("'%1' %2").arg(it.key()).arg(it.value()));
		style+=QStringLiteral(" font-feature-settings:")+features.join(QStringLiteral(", "))+QLatin1Char(';');
	}
	if (text.wordSpacing!=0) style+=QStringLiteral(" word-spacing:%1px;").arg(fixedNumber(text.wordSpacing));
	xml.writeAttribute(QStringLiteral("style"),style);
	if (text.advance>0)
	{
		xml.writeAttribute(QStringLiteral("textLength"),fixedNumber(text.advance+text.trailingAdvance));
		xml.writeAttribute(QStringLiteral("lengthAdjust"),QStringLiteral("spacingAndGlyphs"));
	}
}

QByteArray fixedPageXml(const FixedLayoutBook& book, qsizetype index, const FixedLinkTargets& targets)
{
	const auto& page = book.pages[index];
	QByteArray bytes;
	QXmlStreamWriter xml(&bytes);
	xml.writeStartDocument();
	xml.writeStartElement(QStringLiteral("html"));
	xml.writeDefaultNamespace(QLatin1String(xhtmlNamespace));
	xml.writeNamespace(QLatin1String(epubNamespace), QStringLiteral("epub"));
	xml.writeAttribute(QStringLiteral("lang"), book.language);
	xml.writeAttribute(QLatin1String(xmlNamespace), QStringLiteral("lang"), book.language);
	xml.writeStartElement(QStringLiteral("head"));
	xml.writeTextElement(QStringLiteral("title"), page.label);
	xml.writeEmptyElement(QStringLiteral("meta"));
	xml.writeAttribute(QStringLiteral("name"), QStringLiteral("viewport"));
	xml.writeAttribute(QStringLiteral("content"), QStringLiteral("width=%1, height=%2").arg(fixedNumber(page.width), fixedNumber(page.height)));
	xml.writeEmptyElement(QStringLiteral("link"));
	xml.writeAttribute(QStringLiteral("rel"), QStringLiteral("stylesheet"));
	xml.writeAttribute(QStringLiteral("href"), QStringLiteral("fixed.css"));
	xml.writeEndElement();
	xml.writeStartElement(QStringLiteral("body"));
	xml.writeAttribute(QStringLiteral("style"), QStringLiteral("width:%1px;height:%2px;").arg(fixedNumber(page.width), fixedNumber(page.height)));
	xml.writeStartElement(QStringLiteral("main"));
	xml.writeAttribute(QStringLiteral("id"), QStringLiteral("page"));
	xml.writeAttribute(QStringLiteral("class"), QStringLiteral("fxl-page"));
	xml.writeAttribute(QStringLiteral("aria-label"), page.label);
	xml.writeAttribute(QStringLiteral("style"), QStringLiteral("width:%1px;height:%2px;").arg(fixedNumber(page.width), fixedNumber(page.height)));
	// Logical vector order is the document order. Each independent SVG receives
	// a CSS stacking index, so painting need not corrupt reading order.
	const auto paintCounts = fixedPaintCounts(page);
	for (qsizetype elementIndex=0;elementIndex<page.elements.size();)
	{
		const auto& element=page.elements[elementIndex];
		const auto textEnd = fixedTextEnd(page, paintCounts, elementIndex);
		const QString href = fixedHref(element.link, targets);
		xml.writeStartElement(QStringLiteral("svg"));
		xml.writeDefaultNamespace(QLatin1String(fixedSvgNamespace));
		xml.writeNamespace(QLatin1String(fixedXlinkNamespace), QStringLiteral("xlink"));
		if (href.isEmpty()) xml.writeAttribute(QStringLiteral("id"), QStringLiteral("fxl-") + element.key);
		xml.writeAttribute(QStringLiteral("class"), QStringLiteral("fxl-object"));
		xml.writeAttribute(QStringLiteral("viewBox"), QStringLiteral("0 0 %1 %2").arg(fixedNumber(page.width), fixedNumber(page.height)));
		xml.writeAttribute(QStringLiteral("style"), QStringLiteral("z-index:%1;").arg(element.zOrder));
		const auto* image = std::get_if<FixedImage>(&element.content);
		const auto* rectangle = std::get_if<FixedRectangle>(&element.content);
		const auto* path = std::get_if<FixedPath>(&element.content);
		const bool decorative = (image && image->decorative) || (rectangle && rectangle->decorative) || (path && path->decorative);
		if (decorative) xml.writeAttribute(QStringLiteral("aria-hidden"), QStringLiteral("true"));
		if (image || rectangle || path)
		{
			xml.writeAttribute(QStringLiteral("role"), decorative ? QStringLiteral("presentation") : QStringLiteral("img"));
			const auto language = image ? image->language : path ? path->language : QString();
			if (!language.isEmpty())
			{
				xml.writeAttribute(QStringLiteral("lang"), language);
				xml.writeAttribute(QLatin1String(xmlNamespace), QStringLiteral("lang"), language);
			}
			const auto description = image ? image->description : path ? path->description : rectangle->description;
			if (!description.isEmpty())
			{
				xml.writeAttribute(QStringLiteral("aria-labelledby"), QStringLiteral("title-fxl-") + element.key);
				xml.writeStartElement(QStringLiteral("title"));
				xml.writeAttribute(QStringLiteral("id"), QStringLiteral("title-fxl-") + element.key);
				xml.writeCharacters(description);
				xml.writeEndElement();
			}
		}
		if (!element.clips.isEmpty())
		{
			xml.writeStartElement(QStringLiteral("defs"));
			for (qsizetype clipIndex = 0; clipIndex < element.clips.size(); ++clipIndex)
			{
				const auto& clip = element.clips[clipIndex]; const auto& m = clip.transform;
				xml.writeStartElement(QStringLiteral("clipPath"));
				xml.writeAttribute(QStringLiteral("id"), QStringLiteral("clip-%1-fxl-%2").arg(clipIndex).arg(element.key));
				xml.writeAttribute(QStringLiteral("clipPathUnits"), QStringLiteral("userSpaceOnUse"));
				xml.writeEmptyElement(QStringLiteral("rect"));
				xml.writeAttribute(QStringLiteral("x"), fixedNumber(clip.bounds.x())); xml.writeAttribute(QStringLiteral("y"), fixedNumber(clip.bounds.y()));
				xml.writeAttribute(QStringLiteral("width"), fixedNumber(clip.bounds.width())); xml.writeAttribute(QStringLiteral("height"), fixedNumber(clip.bounds.height()));
				xml.writeAttribute(QStringLiteral("transform"), QStringLiteral("matrix(%1 %2 %3 %4 %5 %6)").arg(fixedNumber(m.m11()), fixedNumber(m.m12()), fixedNumber(m.m21()), fixedNumber(m.m22()), fixedNumber(m.dx()), fixedNumber(m.dy())));
				xml.writeEndElement();
			}
			xml.writeEndElement();
		}
		if (!href.isEmpty())
		{
			xml.writeStartElement(QStringLiteral("a"));
			// A fragment return must target the link itself to restore keyboard
			// focus. A non-focusable outer SVG only restores the page position.
			xml.writeAttribute(QStringLiteral("id"), QStringLiteral("fxl-") + element.key);
			xml.writeAttribute(QLatin1String(fixedXlinkNamespace), QStringLiteral("href"), href);
		}
		for (qsizetype clipIndex = 0; clipIndex < element.clips.size(); ++clipIndex)
		{
			xml.writeStartElement(QStringLiteral("g"));
			xml.writeAttribute(QStringLiteral("clip-path"), QStringLiteral("url(#clip-%1-fxl-%2)").arg(clipIndex).arg(element.key));
		}
		xml.writeStartElement(QStringLiteral("g"));
		const auto& m = element.transform;
		xml.writeAttribute(QStringLiteral("transform"), QStringLiteral("matrix(%1 %2 %3 %4 %5 %6)")
			.arg(fixedNumber(m.m11()), fixedNumber(m.m12()), fixedNumber(m.m21()), fixedNumber(m.m22()), fixedNumber(m.dx()), fixedNumber(m.dy())));
		xml.writeAttribute(QStringLiteral("opacity"), fixedNumber(element.opacity));
		if (const auto* text = std::get_if<FixedText>(&element.content))
		{
			xml.writeStartElement(QStringLiteral("text"));
			if (textEnd==elementIndex+1)
			{
				writeFixedTextAttributes(xml,*text);
				xml.writeCharacters(text->text);
			}
			else
			{
				xml.writeAttribute(QLatin1String(xmlNamespace),QStringLiteral("space"),QStringLiteral("preserve"));
				for (qsizetype span=elementIndex;span<textEnd;++span)
				{
					xml.writeStartElement(QStringLiteral("tspan"));
					if (span!=elementIndex) xml.writeAttribute(QStringLiteral("id"),QStringLiteral("fxl-")+page.elements[span].key);
					const auto& part=std::get<FixedText>(page.elements[span].content);
					writeFixedTextAttributes(xml,part);
					xml.writeCharacters(part.text);
					xml.writeEndElement();
				}
			}
			xml.writeEndElement();
			if (text->tabLeader)
			{
				auto appearance=text->appearance; appearance.size=0;
				const auto& leader = *text->tabLeader;
				xml.writeStartElement(QStringLiteral("g"));
				xml.writeAttribute(QStringLiteral("class"), QStringLiteral("fxl-tab-leader"));
				xml.writeAttribute(QStringLiteral("aria-hidden"), QStringLiteral("true"));
				xml.writeAttribute(QStringLiteral("role"), QStringLiteral("presentation"));
				for (const auto& offset : leader.offsets)
				{
					xml.writeStartElement(QStringLiteral("text"));
					xml.writeAttribute(QStringLiteral("x"), fixedNumber(text->baseline.x() + offset.x()));
					xml.writeAttribute(QStringLiteral("y"), fixedNumber(text->baseline.y() + offset.y()));
					xml.writeAttribute(QStringLiteral("direction"), QStringLiteral("ltr"));
					xml.writeAttribute(QStringLiteral("textLength"), fixedNumber(leader.glyphAdvance));
					xml.writeAttribute(QStringLiteral("lengthAdjust"), QStringLiteral("spacingAndGlyphs"));
					// Native leaders use cmap glyphs, not shaped repeated strings.
					xml.writeAttribute(QStringLiteral("style"), appearanceStyle(appearance) +
						QStringLiteral(" font-size:%1px; font-feature-settings:'kern' 0,'liga' 0,'clig' 0,'calt' 0; pointer-events:none!important; user-select:none; -webkit-user-select:none;").arg(fixedNumber(text->appearance.size)));
					xml.writeCharacters(leader.character);
					xml.writeEndElement();
				}
				xml.writeEndElement();
			}
		}
		else if (image)
		{
			xml.writeEmptyElement(QStringLiteral("image"));
			xml.writeAttribute(QStringLiteral("x"), fixedNumber(image->bounds.x()));
			xml.writeAttribute(QStringLiteral("y"), fixedNumber(image->bounds.y()));
			xml.writeAttribute(QStringLiteral("width"), fixedNumber(image->bounds.width()));
			xml.writeAttribute(QStringLiteral("height"), fixedNumber(image->bounds.height()));
			xml.writeAttribute(QStringLiteral("preserveAspectRatio"), QStringLiteral("none"));
			xml.writeAttribute(QLatin1String(fixedXlinkNamespace), QStringLiteral("href"), QStringLiteral("images/") + imageFileName(image->asset, book.images[image->asset]));
		}
		else if (path)
			writeFixedPath(xml, *path);
		else
		{
			const auto& box = rectangle->appearance;
			xml.writeEmptyElement(QStringLiteral("rect"));
			xml.writeAttribute(QStringLiteral("width"), fixedNumber(box.width));
			xml.writeAttribute(QStringLiteral("height"), fixedNumber(box.height));
			xml.writeAttribute(QStringLiteral("fill"), box.fill);
			xml.writeAttribute(QStringLiteral("fill-opacity"), fixedNumber(box.fillOpacity));
			xml.writeAttribute(QStringLiteral("stroke"), box.strokeWidth > 0 ? box.stroke : QStringLiteral("none"));
			xml.writeAttribute(QStringLiteral("stroke-width"), fixedNumber(box.strokeWidth));
			xml.writeAttribute(QStringLiteral("stroke-opacity"), fixedNumber(box.strokeOpacity));
			xml.writeAttribute(QStringLiteral("stroke-linejoin"), box.strokeJoin == 1 ? QStringLiteral("round") : box.strokeJoin == 2 ? QStringLiteral("bevel") : QStringLiteral("miter"));
		}
		// Keep linked artwork's focus cue separate from its paint and hit area.
		// Text links use the focus underline in fixed.css instead.
		if (!href.isEmpty() && (image || rectangle || path))
		{
			const QRectF bounds = image ? image->bounds : path ? fixedPathBounds(*path) : QRectF(0, 0, rectangle->appearance.width, rectangle->appearance.height);
			xml.writeStartElement(QStringLiteral("g"));
			xml.writeAttribute(QStringLiteral("class"), QStringLiteral("fxl-focus-ring"));
			xml.writeAttribute(QStringLiteral("visibility"), QStringLiteral("hidden"));
			xml.writeAttribute(QStringLiteral("aria-hidden"), QStringLiteral("true"));
			xml.writeAttribute(QStringLiteral("pointer-events"), QStringLiteral("none"));
			for (const auto& stroke : {QStringLiteral("white"), QStringLiteral("#005fcc")})
			{
				xml.writeEmptyElement(QStringLiteral("rect"));
				xml.writeAttribute(QStringLiteral("x"), fixedNumber(bounds.x()));
				xml.writeAttribute(QStringLiteral("y"), fixedNumber(bounds.y()));
				xml.writeAttribute(QStringLiteral("width"), fixedNumber(bounds.width()));
				xml.writeAttribute(QStringLiteral("height"), fixedNumber(bounds.height()));
				xml.writeAttribute(QStringLiteral("fill"), QStringLiteral("none"));
				xml.writeAttribute(QStringLiteral("stroke"), stroke);
				xml.writeAttribute(QStringLiteral("stroke-width"), stroke == QLatin1String("white") ? QStringLiteral("5") : QStringLiteral("2"));
				xml.writeAttribute(QStringLiteral("vector-effect"), QStringLiteral("non-scaling-stroke"));
			}
			xml.writeEndElement();
		}
		xml.writeEndElement(); // transformed g
		for (qsizetype clipIndex = 0; clipIndex < element.clips.size(); ++clipIndex) xml.writeEndElement();
		if (!href.isEmpty()) xml.writeEndElement();
		xml.writeEndElement(); // svg
		elementIndex=textEnd;
	}
	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndDocument();
	return bytes;
}

QByteArray fixedNavigationXml(const FixedLayoutBook& book)
{
	QByteArray bytes;
	QXmlStreamWriter xml(&bytes);
	xml.writeStartDocument();
	xml.writeStartElement(QStringLiteral("html"));
	xml.writeDefaultNamespace(QLatin1String(xhtmlNamespace));
	xml.writeNamespace(QLatin1String(epubNamespace), QStringLiteral("epub"));
	xml.writeAttribute(QStringLiteral("lang"), book.language);
	xml.writeAttribute(QLatin1String(xmlNamespace), QStringLiteral("lang"), book.language);
	xml.writeStartElement(QStringLiteral("head"));
	xml.writeTextElement(QStringLiteral("title"), book.title);
	xml.writeEndElement();
	xml.writeStartElement(QStringLiteral("body"));
	for (const auto& type : {QStringLiteral("toc"), QStringLiteral("page-list")})
	{
		xml.writeStartElement(QStringLiteral("nav"));
		xml.writeAttribute(QLatin1String(epubNamespace), QStringLiteral("type"), type);
		xml.writeAttribute(QStringLiteral("id"), type);
		xml.writeTextElement(QStringLiteral("h1"), type == QLatin1String("toc") ? book.title : QStringLiteral("Pages"));
		xml.writeStartElement(QStringLiteral("ol"));
		for (qsizetype index = 0; index < book.pages.size(); ++index)
		{
			xml.writeStartElement(QStringLiteral("li"));
			xml.writeStartElement(QStringLiteral("a"));
			xml.writeAttribute(QStringLiteral("href"), fixedPageName(index) + QStringLiteral("#page"));
			xml.writeCharacters(book.pages[index].label);
			xml.writeEndElement();
			xml.writeEndElement();
		}
		xml.writeEndElement();
		xml.writeEndElement();
	}
	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndDocument();
	return bytes;
}

QByteArray fixedPackageXml(const FixedLayoutBook& book)
{
	QByteArray bytes;
	QXmlStreamWriter xml(&bytes);
	xml.writeStartDocument();
	xml.writeStartElement(QStringLiteral("package"));
	xml.writeDefaultNamespace(QLatin1String(opfNamespace));
	xml.writeNamespace(QLatin1String(dcNamespace), QStringLiteral("dc"));
	xml.writeAttribute(QStringLiteral("version"), QStringLiteral("3.0"));
	xml.writeAttribute(QStringLiteral("unique-identifier"), QStringLiteral("pub-id"));
	xml.writeAttribute(QStringLiteral("prefix"), QStringLiteral("rendition: http://www.idpf.org/vocab/rendition/#") +
		(book.fonts.isEmpty() ? QString() : QStringLiteral(" ibooks: http://vocabulary.itunes.apple.com/rdf/ibooks/vocabulary-extensions-1.0/")));
	xml.writeStartElement(QStringLiteral("metadata"));
	xml.writeStartElement(QLatin1String(dcNamespace), QStringLiteral("identifier"));
	xml.writeAttribute(QStringLiteral("id"), QStringLiteral("pub-id"));
	xml.writeCharacters(book.identifier);
	xml.writeEndElement();
	xml.writeTextElement(QLatin1String(dcNamespace), QStringLiteral("title"), book.title);
	xml.writeTextElement(QLatin1String(dcNamespace), QStringLiteral("language"), book.language);
	if (!book.author.trimmed().isEmpty()) xml.writeTextElement(QLatin1String(dcNamespace), QStringLiteral("creator"), book.author);
	for (const auto& field : {qMakePair(QStringLiteral("publisher"), book.details.publisher), qMakePair(QStringLiteral("description"), book.details.description),
		qMakePair(QStringLiteral("rights"), book.details.rights), qMakePair(QStringLiteral("subject"), book.details.subject)})
		if (!field.second.trimmed().isEmpty()) xml.writeTextElement(QLatin1String(dcNamespace), field.first, field.second);
	const auto meta = [&](const QString& property, const QString& value) {
		xml.writeStartElement(QStringLiteral("meta"));
		xml.writeAttribute(QStringLiteral("property"), property);
		xml.writeCharacters(value);
		xml.writeEndElement();
	};
	meta(QStringLiteral("dcterms:modified"), QDateTime::currentDateTimeUtc().toString(QStringLiteral("yyyy-MM-dd'T'HH:mm:ss'Z'")));
	meta(QStringLiteral("rendition:layout"), QStringLiteral("pre-paginated"));
	meta(QStringLiteral("rendition:orientation"), book.orientation == FixedOrientation::Auto ? QStringLiteral("auto") :
		book.orientation == FixedOrientation::Portrait ? QStringLiteral("portrait") : QStringLiteral("landscape"));
	meta(QStringLiteral("rendition:spread"), book.spread == FixedSpread::Auto ? QStringLiteral("auto") :
		book.spread == FixedSpread::None ? QStringLiteral("none") : book.spread == FixedSpread::Both ? QStringLiteral("both") : QStringLiteral("landscape"));
	if (!book.fonts.isEmpty()) meta(QStringLiteral("ibooks:specified-fonts"), QStringLiteral("true"));
	xml.writeEndElement();
	xml.writeStartElement(QStringLiteral("manifest"));
	const auto item = [&](const QString& id, const QString& href, const QString& media, const QString& properties = {}) {
		xml.writeEmptyElement(QStringLiteral("item"));
		xml.writeAttribute(QStringLiteral("id"), id);
		xml.writeAttribute(QStringLiteral("href"), href);
		xml.writeAttribute(QStringLiteral("media-type"), media);
		if (!properties.isEmpty()) xml.writeAttribute(QStringLiteral("properties"), properties);
	};
	item(QStringLiteral("nav"), QStringLiteral("nav.xhtml"), QStringLiteral("application/xhtml+xml"), QStringLiteral("nav"));
	item(QStringLiteral("css"), QStringLiteral("fixed.css"), QStringLiteral("text/css"));
	for (qsizetype index = 0; index < book.pages.size(); ++index)
		item(QStringLiteral("page-%1").arg(index + 1), fixedPageName(index), QStringLiteral("application/xhtml+xml"), book.pages[index].elements.isEmpty() ? QString() : QStringLiteral("svg"));
	for (qsizetype index = 0; index < book.images.size(); ++index)
		item(QStringLiteral("image-%1").arg(index + 1), QStringLiteral("images/") + imageFileName(index, book.images[index]), book.images[index].mediaType);
	for (qsizetype index = 0; index < book.fonts.size(); ++index)
		item(QStringLiteral("font-%1").arg(index + 1), QStringLiteral("fonts/") + fontFileName(index, book.fonts[index]), book.fonts[index].data.startsWith("OTTO") ? QStringLiteral("font/otf") : QStringLiteral("font/ttf"));
	xml.writeEndElement();
	xml.writeStartElement(QStringLiteral("spine"));
	xml.writeAttribute(QStringLiteral("page-progression-direction"), book.progression == TextDirection::Rtl ? QStringLiteral("rtl") : QStringLiteral("ltr"));
	for (qsizetype index = 0; index < book.pages.size(); ++index)
	{
		xml.writeEmptyElement(QStringLiteral("itemref"));
		xml.writeAttribute(QStringLiteral("idref"), QStringLiteral("page-%1").arg(index + 1));
		const auto side = book.pages[index].side;
		// A single-page publication must not also request a synthetic spread
		// slot: some readers honor that slot despite rendition:spread=none.
		if (side != FixedPageSide::Auto && book.spread != FixedSpread::None)
			xml.writeAttribute(QStringLiteral("properties"), side == FixedPageSide::Left ? QStringLiteral("page-spread-left") :
				side == FixedPageSide::Right ? QStringLiteral("page-spread-right") : QStringLiteral("rendition:page-spread-center"));
	}
	xml.writeEndElement();
	xml.writeEndElement();
	xml.writeEndDocument();
	return bytes;
}
} // namespace

QString fixedLayoutValidationError(const FixedLayoutBook& book)
{
	const auto metadata = [](const QString& value, bool required) {
		return value.size() <= 4096 && validXmlText(value) && (!required || !value.trimmed().isEmpty());
	};
	if (!metadata(book.identifier, true) || !metadata(book.title, true) || !metadata(book.author, false) ||
		book.language.isEmpty() || !validTextLanguage(book.language) || !validPublicationDetails(book.details))
		return QStringLiteral("Fixed-layout EPUB needs valid identifier, title, publication language and metadata.");
	if (book.pages.isEmpty() || book.pages.size() > 10000 || (book.progression != TextDirection::Ltr && book.progression != TextDirection::Rtl) ||
		book.spread < FixedSpread::Auto || book.spread > FixedSpread::Landscape || book.orientation < FixedOrientation::Auto || book.orientation > FixedOrientation::Landscape)
		return QStringLiteral("Fixed-layout EPUB needs 1–10000 pages and valid progression, spread and orientation settings.");
	QVector<QSet<QString>> keys(book.pages.size());
	QSet<QString> usedFonts, availableFonts;
	QSet<int> usedImages;
	qint64 elements = 0, characters = 0, bytes = 0, clips = 0, leaderGlyphs = 0, pathSegments = 0;
	for (qsizetype pageIndex = 0; pageIndex < book.pages.size(); ++pageIndex)
	{
		const auto& page = book.pages[pageIndex];
		const auto problem = [&](const QString& detail) { return QStringLiteral("Page %1: %2").arg(pageIndex + 1).arg(detail); };
		if (!metadata(page.label, true) || !fixedDimension(page.width) || page.width > 100000 || !fixedDimension(page.height) || page.height > 100000 ||
			page.side < FixedPageSide::Auto || page.side > FixedPageSide::Center)
			return problem(QStringLiteral("Use a valid page label and finite positive dimensions up to 100000 CSS pixels."));
		elements += page.elements.size();
		if (elements > 100000) return problem(QStringLiteral("The fixed-layout object limit is 100000 per publication."));
		for (const auto& element : page.elements)
		{
			static const QRegularExpression keyPattern(QStringLiteral("^[A-Za-z][A-Za-z0-9_.-]{0,63}$"));
			if (!keyPattern.match(element.key).hasMatch() || keys[pageIndex].contains(element.key))
				return problem(QStringLiteral("Each object needs a unique safe page-local key."));
			keys[pageIndex].insert(element.key);
			clips += element.clips.size();
			if (element.clips.size() > 16 || clips > 100000) return problem(QStringLiteral("Fixed layout permits at most16 ancestor clips per object and100000 per publication."));
			for (const auto& clip : element.clips)
				if (!fixedTransform(clip.transform) || !fixedCoordinate(clip.bounds.x()) || !fixedCoordinate(clip.bounds.y()) || !fixedDimension(clip.bounds.width()) || !fixedDimension(clip.bounds.height()))
					return problem(QStringLiteral("Ancestor clips need finite positive rectangular bounds and invertible affine geometry."));
			const auto located = [&](const QString& detail) { return problem(QStringLiteral("Object '%1': %2").arg(element.key, detail)); };
			if (!fixedTransform(element.transform) || !std::isfinite(element.opacity) || element.opacity < 0 || element.opacity > 1 || std::abs(qint64(element.zOrder)) > 100000)
				return located(QStringLiteral("Use finite invertible affine geometry, opacity 0–1 and bounded stacking order."));
			const auto& link = element.link;
			if ((!link.external.isEmpty() && (!validExternalLink(link.external) || link.page != -1 || !link.target.isEmpty())) ||
				link.page < -1 || link.page >= book.pages.size() || (link.page == -1 && !link.target.isEmpty()))
				return located(QStringLiteral("Choose a safe external link or an existing internal page/object, not both."));
			if (const auto* text = std::get_if<FixedText>(&element.content))
			{
				characters += text->text.size();
				const bool positionedTab = text->text == QString(QChar(9)) && text->advance > 0;
				if (text->text.isEmpty() || characters > 16 * 1024 * 1024 || !validXmlText(text->text) || text->text.contains(QChar::ObjectReplacementCharacter) ||
					text->text.contains(QRegularExpression(QStringLiteral("[\\r\\n\\x{2028}\\x{2029}]"))) || (text->text.contains(QChar(9)) && !positionedTab) ||
					!fixedCoordinate(text->baseline.x()) || !fixedCoordinate(text->baseline.y()) || !validTextAppearance(text->appearance) ||
					text->appearance.family.trimmed().isEmpty() || text->appearance.size <= 0 || !validTextLanguage(text->language) || !validFixedFontFeatures(text->fontFeatures) ||
					(text->direction != TextDirection::Ltr && text->direction != TextDirection::Rtl) || !fixedCoordinate(text->advance) || text->advance < 0 ||
					!fixedCoordinate(text->wordSpacing) || !fixedCoordinate(text->trailingAdvance) || text->trailingAdvance < 0 ||
					(text->trailingAdvance > 0 && (text->advance <= 0 || !text->text.back().isSpace())) || text->continuityGroup < -1 || text->continuityGroup > 100000)
					return located(QStringLiteral("Live text needs a complete Unicode line, explicit font/size, valid language/direction, bounded four-letter-or-digit OpenType tags with values 0–65535 and finite baseline/advance/spacing. Split laid-out lines/tabs into positioned runs; never flatten text."));
				usedFonts.insert(fixedFontKey(text->appearance.family, text->appearance.bold, text->appearance.italic));
				if (text->tabLeader)
				{
					const auto& leader = *text->tabLeader;
					leaderGlyphs += leader.offsets.size();
					if (!positionedTab || text->direction != TextDirection::Ltr || leader.character.size() != 1 ||
						!QStringLiteral(".-_\u00b7").contains(leader.character) || leader.offsets.isEmpty() || leader.offsets.size() > 1024 || leaderGlyphs > 100000 ||
						!fixedDimension(leader.glyphAdvance))
						return located(QStringLiteral("Tab leaders need one supported punctuation mark, a positive LTR tab, finite positive glyph advance and at most 1024 marks per tab / 100000 per publication."));
					double previous = -1;
					for (const auto& offset : leader.offsets)
					{
						if (!fixedCoordinate(offset.x()) || !fixedCoordinate(offset.y()) || offset.x() < 0 || offset.x() >= text->advance ||
							offset.x() <= previous || !fixedCoordinate(text->baseline.x() + offset.x()) || !fixedCoordinate(text->baseline.y() + offset.y()))
							return located(QStringLiteral("Tab leader origins must be finite, strictly increasing and inside their native tab span."));
						previous = offset.x();
					}
				}
			}
			else if (const auto* image = std::get_if<FixedImage>(&element.content))
			{
				if (image->asset < 0 || image->asset >= book.images.size() || !fixedCoordinate(image->bounds.x()) || !fixedCoordinate(image->bounds.y()) ||
					!fixedDimension(image->bounds.width()) || !fixedDimension(image->bounds.height()) || !metadata(image->description, false) || !validTextLanguage(image->language) ||
					(image->decorative && (!image->description.isEmpty() || !image->language.isEmpty() || !fixedHref(link).isEmpty())))
					return located(QStringLiteral("The image needs an existing asset, finite positive bounds and consistent description/decorative metadata."));
				usedImages.insert(image->asset);
			}
			else if (const auto* path = std::get_if<FixedPath>(&element.content))
			{
				pathSegments += path->segments.size();
				if (!validFixedPath(*path) || pathSegments > 1000000 || !metadata(path->description, false) || !validTextLanguage(path->language) ||
					(path->decorative && (!path->description.isEmpty() || !path->language.isEmpty() || !fixedHref(link).isEmpty())))
					return located(QStringLiteral("Vector artwork needs bounded contours that each start with a move, visible #RRGGBB paint, opacity 0–1, positive stroke widths, valid dashes and consistent description/decorative metadata."));
			}
			else
			{
				const auto& rectangle = std::get<FixedRectangle>(element.content);
				if (rectangleBytes(rectangle.appearance).isEmpty() || !metadata(rectangle.description, false) ||
					(rectangle.decorative && (!rectangle.description.isEmpty() || !fixedHref(link).isEmpty())))
					return located(QStringLiteral("The rectangle needs bounded paint/geometry and consistent decorative metadata."));
			}
		}
	}
	for (qsizetype page = 0; page < book.pages.size(); ++page)
		for (const auto& element : book.pages[page].elements)
			if (element.link.page >= 0 && !element.link.target.isEmpty() && !keys[element.link.page].contains(element.link.target))
				return QStringLiteral("Page %1, object '%2': internal target does not exist.").arg(page + 1).arg(element.key);
	for (qsizetype index = 0; index < book.images.size(); ++index)
	{
		const auto& image = book.images[index];
		bytes += image.data.size();
		bool boundedPixels = true;
		if (image.mediaType != QLatin1String("image/svg+xml"))
		{
			QBuffer buffer;
			buffer.setData(image.data);
			buffer.open(QIODevice::ReadOnly);
			QImageReader reader(&buffer);
			const auto size = reader.size();
			boundedPixels = size.width() > 0 && size.height() > 0 && qint64(size.width()) * size.height() <= 16000000;
		}
		if (!usedImages.contains(index) || image.data.size() > 32 * 1024 * 1024 || bytes > 256 * 1024 * 1024 || !boundedPixels || !validImage(image))
			return QStringLiteral("Fixed-layout image %1 is unused, invalid or exceeds the 16-million-raster-pixel, 32 MiB asset or shared 256 MiB resource budget.").arg(index + 1);
	}
	for (const auto& font : book.fonts)
	{
		bytes += font.data.size();
		const auto key = fixedFontKey(font.family, font.bold, font.italic);
		const auto error = fontValidationError(font);
		if (!error.isEmpty()) return QStringLiteral("Fixed-layout font '%1': %2").arg(font.family, error);
		if (bytes > 256 * 1024 * 1024 || availableFonts.contains(key) || !usedFonts.contains(key))
			return QStringLiteral("Fixed-layout fonts must be unique, used static faces within the shared 256 MiB resource budget.");
		availableFonts.insert(key);
	}
	if (!book.allowReaderFonts && !usedFonts.subtract(availableFonts).isEmpty())
		return QStringLiteral("Fixed-layout text needs its declared licensed font snapshots. Add the fonts or explicitly permit reader-font substitution; appearance is not guaranteed with substitution.");
	return {};
}

Result writeFixedLayoutBook(const FixedLayoutBook& book, const QString& outputPath)
{
	const auto error = fixedLayoutValidationError(book);
	if (!error.isEmpty() || outputPath.isEmpty()) return {Status::InvalidInput, error.isEmpty() ? QStringLiteral("Choose a fixed-layout EPUB destination.") : error};
	const QFileInfo destination(outputPath);
	if (destination.exists() || destination.isSymLink()) return {Status::OutputExists, QStringLiteral("The output file already exists.")};
	if (!destination.absoluteDir().exists()) return {Status::IoError, QStringLiteral("The output directory does not exist.")};
	QTemporaryDir staging(destination.absoluteDir().filePath(QStringLiteral(".apscribe-fxl-XXXXXX")));
	if (!staging.isValid()) return {Status::IoError, QStringLiteral("Could not create a temporary fixed-layout EPUB directory.")};
	const QDir temp(staging.path());
	if (!temp.mkpath(QStringLiteral("META-INF")) || !temp.mkpath(QStringLiteral("OEBPS/images")) || !temp.mkpath(QStringLiteral("OEBPS/fonts")))
		return {Status::IoError, QStringLiteral("Could not prepare fixed-layout EPUB resources.")};
	QMap<QString, QByteArray> resources;
	resources.insert(QStringLiteral("mimetype"), QByteArrayLiteral("application/epub+zip"));
	resources.insert(QStringLiteral("META-INF/container.xml"), containerXml());
	resources.insert(QStringLiteral("OEBPS/content.opf"), fixedPackageXml(book));
	resources.insert(QStringLiteral("OEBPS/nav.xhtml"), fixedNavigationXml(book));
	resources.insert(QStringLiteral("OEBPS/fixed.css"), fixedStylesheet(book));
	const auto linkTargets = fixedLinkTargets(book);
	for (qsizetype index = 0; index < book.pages.size(); ++index) resources.insert(QStringLiteral("OEBPS/") + fixedPageName(index), fixedPageXml(book, index, linkTargets));
	for (qsizetype index = 0; index < book.images.size(); ++index) resources.insert(QStringLiteral("OEBPS/images/") + imageFileName(index, book.images[index]), book.images[index].data);
	for (qsizetype index = 0; index < book.fonts.size(); ++index) resources.insert(QStringLiteral("OEBPS/fonts/") + fontFileName(index, book.fonts[index]), book.fonts[index].data);
	for (auto it = resources.cbegin(); it != resources.cend(); ++it)
		if (!writeFile(temp.filePath(it.key()), it.value())) return {Status::IoError, QStringLiteral("Could not write temporary fixed-layout EPUB content.")};
	Zip zip;
	const auto archive = temp.filePath(QStringLiteral("book.epub"));
	if (zip.createArchive(archive) != Zip::Ok) return {Status::ArchiveError, QStringLiteral("Could not create the fixed-layout EPUB archive.")};
	bool added = zip.addFile(temp.filePath(QStringLiteral("mimetype")), QString(), Zip::IgnorePaths, Zip::Store) == Zip::Ok;
	for (auto it = resources.cbegin(); it != resources.cend(); ++it)
	{
		if (it.key() == QLatin1String("mimetype")) continue;
		const auto directory = QFileInfo(it.key()).path();
		added = added && zip.addFile(temp.filePath(it.key()), directory, Zip::IgnoreRoot, Zip::AutoFull) == Zip::Ok;
	}
	const bool closed = zip.closeArchive() == Zip::Ok;
	if (!added || !closed) return {Status::ArchiveError, QStringLiteral("Could not finish the fixed-layout EPUB archive.")};
	const QFileInfo finalDestination(outputPath);
	if (finalDestination.exists() || finalDestination.isSymLink() || !QFile::rename(archive, outputPath))
		return {Status::IoError, QStringLiteral("Could not move the fixed-layout EPUB to its destination; no existing file was replaced.")};
	return {Status::Exported, {}};
}

} // namespace EpubExport
