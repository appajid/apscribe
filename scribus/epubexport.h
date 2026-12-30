/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#ifndef EPUBEXPORT_H
#define EPUBEXPORT_H

#include "scribusapi.h"

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QSize>
#include <QUrl>
#include <QSet>
#include <QHash>
#include <QMap>
#include <QVector>
#include <QSharedPointer>
#include <QTextBoundaryFinder>
#include <QPointF>
#include <QRectF>
#include <cmath>
#include <optional>
#include <array>
#include <algorithm>
#include <limits>
#include <variant>

namespace EpubExport
{

enum class BlockKind { Paragraph, Heading, BulletItem, OrderedItem, Image, Table };
enum class InlineKind { Plain, Emphasis, Strong };
enum class OrderedStyle { Decimal, LowerRoman, UpperRoman, LowerAlpha, UpperAlpha };
enum class TextDirection { Ltr, Rtl };
enum class TextAlignment { Left, Center, Right, Justify };
enum class TextPosition { Normal, Superscript, Subscript };
// Empty means inherit the publication language. Validate BCP 47 syntax, not
// registry membership or an inferred language; keep this Qt-only for portable tests.
inline bool validImageAltLanguage(const QString& value)
{
	if (value.isEmpty()) return true;
	if (value.size() > 255) return false;
	for (auto c : value) if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-')) return false;
	const auto alpha = [](const QString& s) { for (auto c : s) if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'))) return false; return !s.isEmpty(); };
	const auto digits = [](const QString& s) { for (auto c : s) if (c < '0' || c > '9') return false; return !s.isEmpty(); };
	const auto parts = value.toLower().split('-');
	for (const auto& p : parts)
	{
		if (p.isEmpty() || p.size() > 8) return false;
		for (auto c : p) if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9'))) return false;
	}
	static const QSet<QString> grandfathered {"en-gb-oed", "i-ami", "i-bnn", "i-default", "i-enochian", "i-hak", "i-klingon", "i-lux", "i-mingo", "i-navajo", "i-pwn", "i-tao", "i-tay", "i-tsu", "sgn-be-fr", "sgn-be-nl", "sgn-ch-de", "art-lojban", "cel-gaulish", "no-bok", "no-nyn", "zh-guoyu", "zh-hakka", "zh-min", "zh-min-nan", "zh-xiang"};
	if (grandfathered.contains(value.toLower())) return true;
	if (parts.first() == "x") return parts.size() > 1;
	if (parts.first().size() < 2 || !alpha(parts.first())) return false;
	qsizetype i = 1;
	if (parts.first().size() <= 3)
		for (int count = 0; count < 3 && i < parts.size() && parts[i].size() == 3 && alpha(parts[i]); ++count) ++i;
	if (i < parts.size() && parts[i].size() == 4 && alpha(parts[i])) ++i;
	if (i < parts.size() && ((parts[i].size() == 2 && alpha(parts[i])) || (parts[i].size() == 3 && digits(parts[i])))) ++i;
	QSet<QString> variants, singletons;
	while (i < parts.size() && (parts[i].size() >= 5 || (parts[i].size() == 4 && parts[i][0].isDigit())))
	{
		if (variants.contains(parts[i])) return false;
		variants.insert(parts[i++]);
	}
	while (i < parts.size() && parts[i].size() == 1 && parts[i] != "x")
	{
		if (singletons.contains(parts[i])) return false;
		singletons.insert(parts[i++]);
		const auto start = i;
		while (i < parts.size() && parts[i].size() >= 2) ++i;
		if (i == start) return false;
	}
	if (i < parts.size() && parts[i] == "x") return i + 1 < parts.size();
	return i == parts.size();
}
// The same BCP 47 grammar applies to text-language spans and image alternatives.
// Empty text language inherits the publication; this is semantic, not appearance.
inline bool validTextLanguage(const QString& value) { return validImageAltLanguage(value); }
constexpr int maxListDepth = 8; // Zero-based depth 0..7; prevents unbounded recursion.

// Deliberately narrower than QUrl syntax: no scripts, local files, credentials,
// relative targets or mail headers. Never repair or guess an authored target.
inline bool validExternalLink(const QString& target)
{
	if (target.isEmpty() || target.size() > 4096 || !target.isValidUtf16())
		return false;
	const QString decoded = QUrl::fromPercentEncoding(target.toUtf8());
	for (const QString& text : {target, decoded})
		for (QChar ch : text)
			if (ch.unicode() < 0x20 || ch.unicode() == 0x7f || ch.unicode() == 0xfffe || ch.unicode() == 0xffff ||
				(ch.isSpace() && ch != QLatin1Char(' ')) || ch == QLatin1Char('\\'))
				return false;
	for (QChar ch : target)
		if (ch.isSpace())
			return false; // Spaces must already be percent encoded.
	const QUrl url(target, QUrl::StrictMode);
	if (!url.isValid() || url.isRelative() || !url.userInfo().isEmpty())
		return false;
	if (url.scheme() == QLatin1String("https") || url.scheme() == QLatin1String("http"))
		return !url.host().isEmpty();
	if (url.scheme() != QLatin1String("mailto") || !url.authority().isEmpty() || url.hasQuery() || url.hasFragment())
		return false;
	const QString address = url.path();
	const int at = address.indexOf(QLatin1Char('@'));
	if (at <= 0 || at != address.lastIndexOf(QLatin1Char('@')) || at >= address.size() - 1)
		return false;
	for (int i = 0; i < address.size(); ++i)
	{
		const QChar ch = address.at(i);
		const bool asciiLetterOrDigit = (ch >= QLatin1Char('a') && ch <= QLatin1Char('z')) ||
			(ch >= QLatin1Char('A') && ch <= QLatin1Char('Z')) || (ch >= QLatin1Char('0') && ch <= QLatin1Char('9'));
		if (i != at && !asciiLetterOrDigit && ch != QLatin1Char('.') && ch != QLatin1Char('-') &&
			!(i < at && (ch == QLatin1Char('_') || ch == QLatin1Char('+'))))
			return false;
	}
	return !address.startsWith(QLatin1Char('.')) && address.at(at - 1) != QLatin1Char('.') &&
		address.at(at + 1) != QLatin1Char('.') && address.at(at + 1) != QLatin1Char('-') &&
		!address.endsWith(QLatin1Char('.')) && !address.endsWith(QLatin1Char('-')) && !address.contains(QLatin1String(".."));
}

inline bool validListLabel(const QString& label)
{
	if (label.size() > 512 || !label.isValidUtf16())
		return false;
	for (QChar ch : label)
		if (ch.unicode() < 0x20 || ch.unicode() == 0x2028 || ch.unicode() == 0x2029 ||
			ch.unicode() == 0xfffe || ch.unicode() == 0xffff || ch == QChar::ObjectReplacementCharacter)
			return false;
	return true;
}

inline bool validBulletSymbol(const QString& label)
{
	if (label.isEmpty() || label.size() > 2 || !validListLabel(label) ||
		label == QString(QChar::ReplacementCharacter) || label == QString(QChar(0x2800)))
		return false;
	const auto scalars = label.toUcs4();
	if (scalars.size() != 1)
		return false;
	// A portable text symbol, not a font-specific private-use glyph, word,
	// combining sequence, variation selector or invisible formatting character.
	switch (QChar::category(scalars.first()))
	{
		case QChar::Punctuation_Connector:
		case QChar::Punctuation_Dash:
		case QChar::Punctuation_Open:
		case QChar::Punctuation_Close:
		case QChar::Punctuation_InitialQuote:
		case QChar::Punctuation_FinalQuote:
		case QChar::Punctuation_Other:
		case QChar::Symbol_Math:
		case QChar::Symbol_Currency:
		case QChar::Symbol_Modifier:
		case QChar::Symbol_Other:
			return true;
		default:
			return false;
	}
}

inline bool validTextPosition(TextPosition value)
{
	return value == TextPosition::Normal || value == TextPosition::Superscript || value == TextPosition::Subscript;
}

struct ParagraphMetrics
{
	double leftIndent { 0.0 };
	double rightIndent { 0.0 };
	double firstLineIndent { 0.0 };
	double spaceBefore { 0.0 };
	double spaceAfter { 0.0 };

	bool isDefault() const
	{
		return leftIndent == 0.0 && rightIndent == 0.0 && firstLineIndent == 0.0 &&
			spaceBefore == 0.0 && spaceAfter == 0.0;
	}
};

inline bool validParagraphDistances(const ParagraphMetrics& metrics)
{
	const auto valid = [](double value) { return std::isfinite(value) && std::abs(value) <= 10000.0; };
	return valid(metrics.leftIndent) && valid(metrics.rightIndent) && valid(metrics.firstLineIndent) &&
		valid(metrics.spaceBefore) && valid(metrics.spaceAfter);
}

// Keep the initial in the original selectable text. Inline images may follow
// real opening text, but must not become or precede the first-letter initial.
inline bool dropCapTextPrecedesImages(const QString& text)
{
	const auto token = text.indexOf(QChar::ObjectReplacementCharacter);
	if (token < 0) return true;
	const auto prefix = text.left(token).toUcs4();
	return std::any_of(prefix.cbegin(), prefix.cend(), [](uint code) { return QChar::isLetterOrNumber(code); });
}

struct TextAppearance
{
	QString family;
	double size {0}; // Points; zero leaves the reader default.
	double tracking {0}; // em, not native tracking units.
	QString color; // Empty = reader default; otherwise canonical #RRGGBB or transparent.
	bool bold {false}, italic {false}, underline {false}, strike {false}, allCaps {false}, smallCaps {false};
	bool operator==(const TextAppearance& other) const
	{
		return family == other.family && size == other.size && tracking == other.tracking && color == other.color &&
			bold == other.bold && italic == other.italic && underline == other.underline && strike == other.strike &&
			allCaps == other.allCaps && smallCaps == other.smallCaps;
	}
	bool isEmpty() const { return *this == TextAppearance(); }
};

inline bool validTextAppearance(const TextAppearance& appearance)
{
	if (!std::isfinite(appearance.size) || appearance.size < 0 || appearance.size > 1000 ||
		!std::isfinite(appearance.tracking) || std::abs(appearance.tracking) > 10 ||
		appearance.family.size() > 256 || !appearance.family.isValidUtf16())
		return false;
	for (QChar ch : appearance.family)
		if (ch.unicode() < 0x20 || ch.unicode() == 0x7f || (ch.isSpace() && ch != QLatin1Char(' ')) ||
			ch.unicode() == 0xfffe || ch.unicode() == 0xffff)
			return false;
	if (appearance.color.isEmpty() || appearance.color == QLatin1String("transparent"))
		return true;
	if (appearance.color.size() != 7 || !appearance.color.startsWith(QLatin1Char('#')))
		return false;
	for (qsizetype i = 1; i < appearance.color.size(); ++i)
		if (!QStringLiteral("0123456789abcdefABCDEF").contains(appearance.color.at(i)))
			return false;
	return true;
}

// Marker typography is distinct from its paragraph body and never raw CSS.
struct ListMarkerStyle
{
	TextAppearance appearance;
	TextPosition position {TextPosition::Normal};
	QString language;
	double gap {0}; // Authored paragraph-effect distance in points.
	bool hanging {false};
	bool exactLabel {false}; // Native punctuation/label retained even with appearance off.
	bool operator==(const ListMarkerStyle& other) const {
		return appearance==other.appearance && position==other.position && language==other.language && gap==other.gap && hanging==other.hanging && exactLabel==other.exactLabel;
	}
	bool isEmpty() const { return *this==ListMarkerStyle(); }
};

inline bool validListMarkerStyle(const ListMarkerStyle& style)
{
	return validTextAppearance(style.appearance) && validTextLanguage(style.language) &&
		(style.position==TextPosition::Normal || style.position==TextPosition::Superscript || style.position==TextPosition::Subscript) &&
		std::isfinite(style.gap) && std::abs(style.gap)<=1000;
}

// Reader-relative first-letter appearance; zero lines is the only disabled form.
struct DropCap
{
	int lines {0};
	double gap {0}; // Native paragraph-effect distance, in points.
	TextAppearance appearance; // Resolved effect style; size stays zero (line-fit sizing).
	double hangLimit {0}; // Available native leading paragraph margin, in points.
	double hangAdvance {0}; // Opening grapheme advance in the declared face, in em.
	bool preserveCluster {false}; // Explicit whole typographic unit, not reader ::first-letter selection.
	QString language; // Authored initial/effect language; never inferred from script.
	bool enabled() const { return lines != 0; }
};

inline bool validDropCap(const DropCap& cap)
{
	return std::isfinite(cap.gap) && cap.gap >= 0 && cap.gap <= 1000 &&
		std::isfinite(cap.hangLimit) && cap.hangLimit >= 0 && cap.hangLimit <= 10000 &&
		std::isfinite(cap.hangAdvance) && cap.hangAdvance >= 0 && cap.hangAdvance <= 256 &&
		((cap.hangLimit == 0) == (cap.hangAdvance == 0)) &&
		validTextAppearance(cap.appearance) && cap.appearance.size == 0 &&
		validTextLanguage(cap.language) && (cap.language.isEmpty() || cap.preserveCluster) &&
		(cap.lines == 0 ? cap.gap == 0 && cap.appearance.isEmpty() && cap.hangLimit == 0 && !cap.preserveCluster : cap.lines >= 2 && cap.lines <= 99);
}

// Bound the opening typographic unit, never splitting a UTF-16 grapheme.
// Joining Arabic text needs its complete opening word in one shaping box.
inline int dropCapInitialEnd(const QString& text)
{
	QTextBoundaryFinder finder(QTextBoundaryFinder::Grapheme,text.left(512));
	int start=0,end=0;
	do {start=end;end=finder.toNextBoundary();if(end<0||end>256)return 0;}
	while(start<text.size()&&(text[start].isSpace()||text[start].isPunct()||text[start].category()==QChar::Other_Format));
	if(start<text.size()&&text[start].script()==QChar::Script_Arabic){
		while(end<text.size()){
			const auto ch=text[end];
			if(ch.script()!=QChar::Script_Arabic&&!ch.isMark()&&ch.unicode()!=0x200c&&ch.unicode()!=0x200d)break;
			const int next=finder.toNextBoundary();if(next<0||next>256)return 0;end=next;
		}
	}
	return end;
}

// Empty inherits the reader background; otherwise only a safe resolved colour.
inline bool validParagraphBackground(const QString& color)
{
	TextAppearance appearance;
	appearance.color = color;
	return validTextAppearance(appearance);
}

struct TextContainer;
struct InlineRun
{
	InlineKind kind { InlineKind::Plain };
	QString text;
	int imageIndex { -1 }; // >=0 replaces exactly one U+FFFC token with an inline img.
	QString imageAlt;
	bool decorative { false };
	int imageWidthPercent { 0 }; // 0 = reader default, 1-100 = reader-area percentage.
	QString caption;
	TextAlignment captionAlignment { TextAlignment::Left };
	int captionSizePercent { 0 };
	TextPosition position { TextPosition::Normal };
	TextAppearance appearance;
	QString anchor; // Opaque native name; a zero-text, unstyled target run.
	QString internalTarget; // Opaque anchor name, never an authored URL or XHTML id.
	QString noteTarget; // One complete native note call; text must match its note label.
	QString imageAltLanguage; // Explicit language of img alt only; empty inherits.
	QString language; // Authored text language, independent of font/CSS and image alt.
	bool headingImageBlock {false}; // Own-line phrasing image; preserves one complete h1–h6 host.
	QSharedPointer<const TextContainer> frameBox; // Reader-width paint fragment; never splits paragraph/list/heading semantics.
};

struct TableRun
{
	InlineKind kind { InlineKind::Plain };
	QString text;
	TextPosition position { TextPosition::Normal };
	TextAppearance appearance;
	QString language; // Also used by live-note text; empty inherits the publication.
	QString noteTarget; // Table-cell native call only; label and destination validated publication-wide.
};

inline bool sameInitialRun(const TableRun& a,const TableRun& b,const DropCap& cap)
{
	return a.kind==b.kind&&a.position==b.position&&(a.appearance==b.appearance||!cap.appearance.family.isEmpty())&&(a.language==b.language||!cap.language.isEmpty())&&a.noteTarget==b.noteTarget;
}
inline bool sameInitialRun(const InlineRun& a,const InlineRun& b,const DropCap& cap)
{
	return a.imageIndex<0&&b.imageIndex<0&&a.anchor.isEmpty()&&b.anchor.isEmpty()&&
		a.kind==b.kind&&a.position==b.position&&(a.appearance==b.appearance||!cap.appearance.family.isEmpty())&&(a.language==b.language||!cap.language.isEmpty())&&
		a.internalTarget==b.internalTarget&&a.noteTarget==b.noteTarget&&a.frameBox==b.frameBox;
}
template<typename Run> bool normalizeInitialRuns(const QString& text,const QVector<Run>& runs,const DropCap& cap,QVector<Run>* output=nullptr)
{
	if(!cap.enabled()||!cap.preserveCluster){if(output)*output=runs;return true;}
	if(runs.isEmpty()){if(output)*output=runs;return text.trimmed().isEmpty()||dropCapInitialEnd(text)>0;}
	int left=dropCapInitialEnd(text);
	if(left==0){if(output)*output=runs;return text.trimmed().isEmpty();}
	QVector<Run> normalized;Run initial;bool started=false,finished=false;
	for(const auto& run:runs){
		if(finished){normalized.append(run);continue;}
		if(run.text.isEmpty()){if(started)return false;normalized.append(run);continue;}
		if(!started){initial=run;initial.text.clear();started=true;
			// A noteref's ID/label must remain a single complete link.
			if(!run.noteTarget.isEmpty())left=std::max(left,int(run.text.size()));
		}
		if(!sameInitialRun(initial,run,cap))return false;
		const int units=std::min(left,int(run.text.size()));initial.text+=run.text.left(units);left-=units;
		if(left==0){
			if(!cap.language.isEmpty())initial.language=cap.language;
			if(!cap.appearance.isEmpty()){
				auto appearance=cap.appearance;
				if(appearance.family.isEmpty())appearance.family=initial.appearance.family;
				if(appearance.color.isEmpty())appearance.color=initial.appearance.color;
				initial.appearance=appearance;
			}
			// The enlarged size belongs on the floated outer unit, not an
			// in-flow character wrapper that would raise the body's line box.
			initial.appearance.size=0;
			normalized.append(initial);finished=true;
			if(units<run.text.size()){auto rest=run;rest.text=run.text.mid(units);normalized.append(rest);}
		}
	}
	if(!finished)return false;
	if(output)*output=normalized;
	return true;
}

struct TableParagraph
{
	QString text;
	TextDirection direction { TextDirection::Ltr };
	TextAlignment alignment { TextAlignment::Left };
	QVector<TableRun> runs; // Text-only semantics; concatenates exactly to text.
	ParagraphMetrics metrics;
	QString backgroundColor;
	DropCap dropCap;
	double lineHeight {0}; // Zero = reader default, otherwise a unitless font-relative ratio.
	int listLevel {-1}; // Cell-local hierarchy; -1 = ordinary paragraph.
	bool ordered {false};
	QString listLabel; // Exact native number label or configured Unicode bullet.
	double baseFontSize {0}; // Authored paragraph base in pt; zero leaves the reader default.
	ListMarkerStyle markerStyle;
};

inline bool validLineHeight(double value)
{
	return std::isfinite(value) && (value == 0 || (value >= 0.1 && value <= 100));
}

inline bool validBaseFontSize(double value)
{
	return std::isfinite(value) && (value == 0 || (value >= 0.1 && value <= 1000));
}

enum class TableEdgeStyle { None, Solid, Dashed, Dotted };
struct TableEdge
{
	double width {0}; // pt; None must be zero, never a cosmetic hairline.
	TableEdgeStyle style {TableEdgeStyle::None};
	QString color {QStringLiteral("transparent")};
	bool operator==(const TableEdge& other) const { return width == other.width && style == other.style && color == other.color; }
};
struct TableEdges
{
	TableEdge top, right, bottom, left; // Resolved CSS-physical sides, including RTL.
};

// Export-only CSS values. An absent snapshot leaves the reader's cell defaults.
// Never accept arbitrary authored CSS, colour names or native print dimensions.
struct TableCellAppearance
{
	QString backgroundColor { QStringLiteral("transparent") };
	double topPadding {0}, rightPadding {0}, bottomPadding {0}, leftPadding {0}; // pt
	int verticalAlignment {0}; // 0 = top, 1 = middle, 2 = bottom
	std::optional<TableEdges> borders; // All origin cells or none; native conflicts already resolved.
};

inline bool validTableColor(const QString& color)
{
	TextAppearance appearance;
	appearance.color = color;
	return !color.isEmpty() && validTextAppearance(appearance);
}

inline bool validTableEdge(const TableEdge& edge)
{
	if (!std::isfinite(edge.width)) return false;
	if (edge.style == TableEdgeStyle::None) return edge.width == 0 && edge.color == QLatin1String("transparent");
	return (edge.style == TableEdgeStyle::Solid || edge.style == TableEdgeStyle::Dashed || edge.style == TableEdgeStyle::Dotted) &&
		edge.width > 0 && edge.width <= 1000 && validTableColor(edge.color) && edge.color != QLatin1String("transparent");
}

inline bool validTableCellAppearance(const TableCellAppearance& appearance)
{
	const auto distance = [](double value) { return std::isfinite(value) && value >= 0 && value <= 1000; };
	return validTableColor(appearance.backgroundColor) && distance(appearance.topPadding) &&
		distance(appearance.rightPadding) && distance(appearance.bottomPadding) && distance(appearance.leftPadding) &&
		appearance.verticalAlignment >= 0 && appearance.verticalAlignment <= 2 &&
		(!appearance.borders || (validTableEdge(appearance.borders->top) && validTableEdge(appearance.borders->right) &&
			validTableEdge(appearance.borders->bottom) && validTableEdge(appearance.borders->left)));
}

struct TableCell
{
	QVector<TableParagraph> paragraphs;
	int rowSpan { 1 };
	int columnSpan { 1 };
	// A covered grid position has both spans zero and no paragraphs.
	std::optional<TableCellAppearance> appearance;
};

// Decorative cell-side paint, optionally split into logical grid segments.
// No native page coordinates or print row-height percentages: the reader
// supplies the reflowed geometry.
struct TableBorderStroke
{
	double width {0}; // pt; positive, never a hairline
	QString color;
	QVector<double> dashes; // Native absolute pt lengths, empty = solid.
	bool operator==(const TableBorderStroke& o) const { return width == o.width && color == o.color && dashes == o.dashes; }
};
struct TableBorderArtwork
{
	int cellIndex {-1};
	int side {-1}; // CSS physical top/right/bottom/left
	QVector<TableBorderStroke> strokes; // Native paint order, widest first.
	int offset {0}, span {0}; // Logical grid units along the side; 0 span = full side.
};

struct TableData
{
	int columns { 0 };
	QVector<TableCell> cells; // Dense row-major grid, including covered positions.
	int headerRows { 0 }; // Explicitly configured leading column-header rows.
	bool rtl { false };
	QString caption; // Explicit EPUB caption, never guessed from the object name.
	QString backgroundColor; // Empty = reader default; canonical RGB/transparent otherwise.
	QVector<TableBorderArtwork> borderArtwork;
	bool gridBorders {false}; // Permit partial logical sides; all artwork uses shared reflow-sized tracks.
	int headerColumns {0}; // Authored leading logical row-header columns; mirrored visually in RTL.

	bool isEmpty() const { return columns == 0 && cells.isEmpty() && headerRows == 0 && headerColumns == 0 && !rtl && caption.isEmpty() && backgroundColor.isEmpty() && borderArtwork.isEmpty() && !gridBorders; }
};

inline bool hasTableBorders(const TableData& table)
{
	for (const auto& cell : table.cells) if (cell.appearance && cell.appearance->borders) return true;
	return false;
}

// Multiple header tiers or column groups require explicit associations.
inline bool needsExplicitColumnHeaders(const TableData& table)
{
	if (table.headerRows < 1 || table.columns < 1 || table.cells.size() < table.columns)
		return false;
	if (table.headerRows > 1 || table.headerColumns > 0)
		return true;
	for (int column = 0; column < table.columns; ++column)
		if (table.cells.at(column).columnSpan > 1)
			return true;
	return false;
}

// Shared neutral validation, also used by the portable reading-order model.
inline bool validTable(const TableData& table)
{
	if (table.columns < 1 || table.columns > 100 || table.cells.isEmpty() || table.cells.size() > 10000 ||
		table.cells.size() % table.columns != 0 || table.cells.size() / table.columns > 1000 ||
		table.headerRows < 0 || table.headerRows > table.cells.size() / table.columns ||
		table.headerColumns < 0 || table.headerColumns > table.columns ||
		(!table.backgroundColor.isEmpty() && !validTableColor(table.backgroundColor)))
		return false;
	const auto validText = [](const QString& text, bool allowTabs = false) {
		if (!text.isValidUtf16())
			return false;
		for (QChar ch : text)
			if ((ch.unicode() < 0x20 && !(allowTabs && ch == QLatin1Char('\t'))) || ch.unicode() == 0xfffe || ch.unicode() == 0xffff ||
				ch.unicode() == 0x2029 || ch == QChar::ObjectReplacementCharacter)
				return false;
		return true;
	};
	if (!validText(table.caption) || (!table.caption.isEmpty() && table.caption.trimmed().isEmpty()))
		return false;
	const qsizetype rows = table.cells.size() / table.columns;
	QVector<bool> covered(table.cells.size(), false);
	QVector<int> owners(table.cells.size(), -1);
	for (qsizetype index = 0; index < table.cells.size(); ++index)
	{
		const auto& cell = table.cells.at(index);
		if (covered.at(index))
		{
			if (cell.rowSpan != 0 || cell.columnSpan != 0 || !cell.paragraphs.isEmpty() || cell.appearance)
				return false;
			continue;
		}
		const qsizetype row = index / table.columns;
		const int column = index % table.columns;
		if (cell.paragraphs.isEmpty() || (cell.appearance && !validTableCellAppearance(*cell.appearance)) ||
			cell.rowSpan < 1 || cell.columnSpan < 1 ||
			cell.rowSpan > rows - row || cell.columnSpan > table.columns - column ||
			(row < table.headerRows && cell.rowSpan > table.headerRows - row) ||
			(column < table.headerColumns && cell.columnSpan > table.headerColumns - column))
			return false;
		for (int r = 0; r < cell.rowSpan; ++r)
			for (int c = 0; c < cell.columnSpan; ++c)
			{
				const qsizetype target = (row + r) * table.columns + column + c;
				if (covered.at(target))
					return false;
				covered[target] = true;
				owners[target] = index;
			}
		int previousListLevel = -1;
		for (const auto& paragraph : cell.paragraphs)
		{
			if (!validListMarkerStyle(paragraph.markerStyle) || (paragraph.listLevel<0 && !paragraph.markerStyle.isEmpty())) return false;
			if (paragraph.listLevel < -1 || paragraph.listLevel >= maxListDepth ||
				paragraph.listLevel > previousListLevel + 1 ||
				(paragraph.listLevel < 0 ? (paragraph.ordered || !paragraph.listLabel.isEmpty()) :
					(paragraph.text.trimmed().isEmpty() || paragraph.dropCap.enabled() ||
						!validListLabel(paragraph.listLabel) || paragraph.listLabel.trimmed().isEmpty() ||
						(paragraph.ordered && paragraph.listLabel == QLatin1String("?")) ||
						(!paragraph.ordered && !validBulletSymbol(paragraph.listLabel)))))
				return false;
			previousListLevel = paragraph.listLevel;
			if (!validText(paragraph.text,true) || !normalizeInitialRuns(paragraph.text,paragraph.runs,paragraph.dropCap) || !validLineHeight(paragraph.lineHeight) || !validBaseFontSize(paragraph.baseFontSize) || !validParagraphDistances(paragraph.metrics) || !validParagraphBackground(paragraph.backgroundColor) || !validDropCap(paragraph.dropCap) ||
				(paragraph.direction != TextDirection::Ltr && paragraph.direction != TextDirection::Rtl) ||
				(paragraph.alignment != TextAlignment::Left && paragraph.alignment != TextAlignment::Center &&
					paragraph.alignment != TextAlignment::Right && paragraph.alignment != TextAlignment::Justify))
				return false;
			QString combined;
			for (const auto& run : paragraph.runs)
			{
				if (run.text.isEmpty() || !validText(run.text,true) || !validTextPosition(run.position) || !validTextAppearance(run.appearance) || !validTextLanguage(run.language) ||
					(!run.noteTarget.isEmpty() && (run.noteTarget.trimmed().isEmpty() || !validListLabel(run.noteTarget))) ||
					(run.kind != InlineKind::Plain && run.kind != InlineKind::Emphasis && run.kind != InlineKind::Strong))
					return false;
				combined += run.text;
			}
			if (!paragraph.runs.isEmpty() && combined != paragraph.text)
				return false;
		}
	}
	if (hasTableBorders(table))
	{
		for (int index = 0; index < table.cells.size(); ++index)
			if (owners[index] == index && (!table.cells[index].appearance || !table.cells[index].appearance->borders)) return false;
		// Advanced paint reserves half of the widest incident stroke in cell
		// padding instead of asking CSS collapse to approximate compound edges.
		if (!table.borderArtwork.isEmpty())
		{
			if (table.borderArtwork.size() > 4 * table.cells.size()) return false;
			QVector<std::array<QVector<int>, 4>> paint(table.cells.size());
			for (int i = 0; i < table.cells.size(); ++i) if (owners[i] == i)
				for (int side = 0; side < 4; ++side) paint[i][side] = QVector<int>(side % 2 ? table.cells[i].rowSpan : table.cells[i].columnSpan,-1);
			QVector<std::array<double, 4>> widths(table.cells.size(), std::array<double, 4>{0,0,0,0});
			int strokeBudget = 0;
			for (int i = 0; i < table.borderArtwork.size(); ++i)
			{
				const auto& edge = table.borderArtwork[i];
				if (edge.cellIndex < 0 || edge.cellIndex >= table.cells.size() || owners[edge.cellIndex] != edge.cellIndex ||
					edge.side < 0 || edge.side > 3 || edge.strokes.isEmpty() || edge.strokes.size() > 16)
					return false;
				auto& side = paint[edge.cellIndex][edge.side];
				const int length = edge.span == 0 ? side.size() : edge.span;
				if (edge.offset < 0 || length < 1 || edge.offset > side.size()-length ||
					(edge.span == 0 && edge.offset != 0) || (!table.gridBorders && (edge.offset || edge.span))) return false;
				for (int at = edge.offset; at < edge.offset+length; ++at) {
					if (side[at] >= 0) return false;
					side[at] = i;
				}
				double previous = 1000;
				for (const auto& stroke : edge.strokes)
				{
					if (++strokeBudget > 65536 || !std::isfinite(stroke.width) || stroke.width <= 0 || stroke.width > previous ||
						!validTableColor(stroke.color) || stroke.color == QLatin1String("transparent") || stroke.dashes.size() > 64 || stroke.dashes.size() % 2)
						return false;
					for (double dash : stroke.dashes) if (!std::isfinite(dash) || dash <= 0 || dash > 10000) return false;
					previous = stroke.width;
				}
			}
			const auto seam = [&](int a, int aSide, int b, int bSide, int unit) {
				const auto at = [&](int cell, int side) { return cell < 0 ? -1 : paint[cell][side][unit - (side % 2 ? cell/table.columns : cell%table.columns)]; };
				const int first = at(a,aSide), second = at(b,bSide);
				if (first >= 0 && second >= 0) return false; // Never double-paint a shared seam.
				const int selected = first >= 0 ? first : second;
				const double width = selected < 0 ? 0 : table.borderArtwork[selected].strokes.first().width;
				if (a >= 0) widths[a][aSide] = std::max(widths[a][aSide], width);
				if (b >= 0) widths[b][bSide] = std::max(widths[b][bSide], width);
				return true;
			};
			for (int row = 0; row <= rows; ++row) for (int column = 0; column < table.columns; ++column)
			{
				const int a = row == 0 ? -1 : owners[(row-1)*table.columns+column], b = row == rows ? -1 : owners[row*table.columns+column];
				if (a != b && !seam(a, 2, b, 0,column)) return false;
			}
			for (int row = 0; row < rows; ++row) for (int column = 0; column <= table.columns; ++column)
			{
				const int a = column == 0 ? -1 : owners[row*table.columns+column-1], b = column == table.columns ? -1 : owners[row*table.columns+column];
				if (a != b && !seam(a, table.rtl ? 3 : 1, b, table.rtl ? 1 : 3,row)) return false;
			}
			for (int index = 0; index < table.cells.size(); ++index) if (owners[index] == index)
			{
				const auto& b = *table.cells[index].appearance->borders;
				const std::array<TableEdge, 4> sides {b.top,b.right,b.bottom,b.left};
				for (int side = 0; side < 4; ++side)
					if (!(sides[side] == (widths[index][side] == 0 ? TableEdge() : TableEdge{widths[index][side],TableEdgeStyle::Solid,QStringLiteral("#000000")}))) return false;
			}
		}
		else {
		// Shared sides must agree before CSS collapse. Do not let browser tie
		// breaking undo explicit clears or native area/style precedence.
		for (int row = 0; row < rows; ++row)
			for (int column = 0; column < table.columns; ++column)
			{
				const int index = row * table.columns + column, owner = owners[index];
				const auto& edges = *table.cells[owner].appearance->borders;
				if (row > 0 && owners[index - table.columns] != owner &&
					!(table.cells[owners[index - table.columns]].appearance->borders->bottom == edges.top)) return false;
				if (column > 0 && owners[index - 1] != owner)
				{
					const auto& previous = *table.cells[owners[index - 1]].appearance->borders;
					if (!(table.rtl ? previous.left == edges.right : previous.right == edges.left)) return false;
				}
			}
		}
	}
	else if (!table.borderArtwork.isEmpty()) return false;
	if (table.gridBorders && table.borderArtwork.isEmpty()) return false;
	if (needsExplicitColumnHeaders(table) || table.headerColumns > 0)
		for (int index = 0; index < table.cells.size(); ++index)
		{
			const auto& cell = table.cells.at(index);
			if (cell.rowSpan == 0 || (index / table.columns >= table.headerRows && index % table.columns >= table.headerColumns))
				continue;
			bool labelled = false;
			for (const auto& paragraph : cell.paragraphs)
				labelled |= !paragraph.text.trimmed().isEmpty();
			if (!labelled)
				return false;
		}
	return true;
}

// An export-only semantic box, not a fixed page rectangle. Keys are internal
// boundary identities and are never emitted as authored markup or CSS.
enum class ContainerRole { Box, BulletList, OrderedList, ListItem };

// Applies once to the complete semantic subtree, not independently to each
// member. The only raster content permitted here is an alpha mask, never text.
struct GroupPaint
{
	double opacity {1};
	int blendMode {0}; // Native/Cairo 0..15, mapped to the equivalent CSS names.
	bool shadow {false};
	double shadowX {0}, shadowY {0}, shadowBlur {0}, shadowOpacity {1};
	QString shadowColor {QStringLiteral("#000000")};
	QByteArray maskPng; // Bounded canonical RGBA PNG, rendered from mask geometry only.
	bool operator==(const GroupPaint& other) const {
		return opacity == other.opacity && blendMode == other.blendMode && shadow == other.shadow && shadowX == other.shadowX &&
			shadowY == other.shadowY && shadowBlur == other.shadowBlur && shadowOpacity == other.shadowOpacity &&
			shadowColor == other.shadowColor && maskPng == other.maskPng;
	}
};

inline bool validGroupPaint(const GroupPaint& paint)
{
	if (!std::isfinite(paint.opacity) || paint.opacity < 0 || paint.opacity > 1 || paint.blendMode < 0 || paint.blendMode > 15 ||
		!std::isfinite(paint.shadowX) || std::abs(paint.shadowX) > 1000 || !std::isfinite(paint.shadowY) || std::abs(paint.shadowY) > 1000 ||
		!std::isfinite(paint.shadowBlur) || paint.shadowBlur < 0 || paint.shadowBlur > 100 ||
		!std::isfinite(paint.shadowOpacity) || paint.shadowOpacity < 0 || paint.shadowOpacity > 1 || !validTableColor(paint.shadowColor))
		return false;
	if (!paint.shadow && (paint.shadowX != 0 || paint.shadowY != 0 || paint.shadowBlur != 0 || paint.shadowOpacity != 1 || paint.shadowColor != QLatin1String("#000000")))
		return false;
	if (paint.maskPng.isEmpty()) return true;
	if (paint.maskPng.size() > 4 * 1024 * 1024 || paint.maskPng.size() < 33 ||
		!paint.maskPng.startsWith(QByteArray::fromHex("89504e470d0a1a0a0000000d49484452"))) return false;
	const auto word = [&](int offset) {
		quint32 result = 0;
		for (int byte = 0; byte < 4; ++byte) result = (result << 8) | quint8(paint.maskPng.at(offset + byte));
		return result;
	};
	const auto width = word(16), height = word(20);
	return width > 0 && height > 0 && width <= 2048 && height <= 2048 && quint64(width) * height <= 1048576 &&
		paint.maskPng.at(24) == 8 && paint.maskPng.at(25) == 6;
}

struct TextContainer
{
	QString key;
	TableCellAppearance appearance;
	double fillOpacity {1}, borderOpacity {1};
	double cornerRadius {0};
	ParagraphMetrics margins; // Physical outer margins; firstLineIndent must be zero.
	bool paragraphFlow {false}; // Shared spacing around an exported split paragraph.
	ContainerRole role {ContainerRole::Box}; // Export-only semantic list flow, never raw markup.
	OrderedStyle listStyle {OrderedStyle::Decimal};
	TextDirection direction {TextDirection::Ltr};
	int listStart {1}, listValue {0};
	QString listLabel; // Optional exact visible native label; only ListItem.
	double baseFontSize {0}; // Authored list-item/marker base in pt; all other roles must use zero.
	int headingLevel {0}; // Box only: semantic section for one heading interrupted by block anchors.
	QString headingLabel; // Complete host title, not group/table member text.
	std::optional<GroupPaint> groupPaint;
	ListMarkerStyle markerStyle; // ListItem only, not inherited by body prose.
	bool operator==(const TextContainer& other) const {
		const auto& a = appearance; const auto& b = other.appearance;
		return key == other.key && role == other.role && markerStyle == other.markerStyle && groupPaint == other.groupPaint && headingLevel == other.headingLevel && headingLabel == other.headingLabel && listStyle == other.listStyle && direction == other.direction &&
			listStart == other.listStart && listValue == other.listValue && listLabel == other.listLabel && baseFontSize == other.baseFontSize && a.backgroundColor == b.backgroundColor &&
			a.topPadding == b.topPadding && a.rightPadding == b.rightPadding && a.bottomPadding == b.bottomPadding && a.leftPadding == b.leftPadding &&
			a.verticalAlignment == b.verticalAlignment && bool(a.borders) == bool(b.borders) &&
			(!a.borders || (a.borders->top == b.borders->top && a.borders->right == b.borders->right && a.borders->bottom == b.borders->bottom && a.borders->left == b.borders->left)) &&
			fillOpacity == other.fillOpacity && borderOpacity == other.borderOpacity && cornerRadius == other.cornerRadius &&
			paragraphFlow == other.paragraphFlow && margins.leftIndent == other.margins.leftIndent && margins.rightIndent == other.margins.rightIndent &&
			margins.firstLineIndent == other.margins.firstLineIndent && margins.spaceBefore == other.margins.spaceBefore && margins.spaceAfter == other.margins.spaceAfter;
	}
	bool paints() const {
		return (appearance.backgroundColor != QLatin1String("transparent") && fillOpacity > 0) ||
			(appearance.borders && borderOpacity > 0 && (appearance.borders->top.width > 0 || appearance.borders->right.width > 0 || appearance.borders->bottom.width > 0 || appearance.borders->left.width > 0));
	}
};

inline bool validTextContainer(const TextContainer& box)
{
	if (!validListMarkerStyle(box.markerStyle) || (box.role!=ContainerRole::ListItem && !box.markerStyle.isEmpty())) return false;
	const bool common = !box.key.trimmed().isEmpty() && validListLabel(box.key) && validTableCellAppearance(box.appearance) &&
		box.appearance.verticalAlignment == 0 && std::isfinite(box.fillOpacity) && box.fillOpacity >= 0 && box.fillOpacity <= 1 &&
		std::isfinite(box.borderOpacity) && box.borderOpacity >= 0 && box.borderOpacity <= 1 &&
		std::isfinite(box.cornerRadius) && box.cornerRadius >= 0 && box.cornerRadius <= 1000 &&
		validParagraphDistances(box.margins) && box.margins.firstLineIndent == 0 && validBaseFontSize(box.baseFontSize) &&
		(box.role == ContainerRole::ListItem || box.baseFontSize == 0);
	if (!common || box.headingLevel < 0 || box.headingLevel > 6 ||
		(box.headingLevel == 0 ? !box.headingLabel.isEmpty() : box.role != ContainerRole::Box || !box.paragraphFlow ||
			box.headingLabel.trimmed().isEmpty() || box.headingLabel.size() > 4096 || !validListLabel(box.headingLabel))) return false;
	if (box.groupPaint && (!validGroupPaint(*box.groupPaint) || box.role != ContainerRole::Box || box.headingLevel != 0 ||
		box.paragraphFlow || !box.margins.isDefault() || box.paints() || box.appearance.borders || box.fillOpacity != 1 || box.borderOpacity != 1 ||
		box.appearance.topPadding != 0 || box.appearance.rightPadding != 0 ||
		box.appearance.bottomPadding != 0 || box.appearance.leftPadding != 0 || box.cornerRadius != 0)) return false;
	if (box.role == ContainerRole::Box)
		return box.listStyle == OrderedStyle::Decimal && box.direction == TextDirection::Ltr && box.listStart == 1 &&
			box.listValue == 0 && box.listLabel.isEmpty() && (box.paragraphFlow || box.margins.isDefault());
	const auto& a = box.appearance;
	if ((box.direction != TextDirection::Ltr && box.direction != TextDirection::Rtl) || box.paragraphFlow ||
		a.backgroundColor != QLatin1String("transparent") || a.borders || a.topPadding != 0 || a.rightPadding != 0 ||
		a.bottomPadding != 0 || a.leftPadding != 0 || box.fillOpacity != 1 || box.borderOpacity != 1 || box.cornerRadius != 0)
		return false;
	if (box.role == ContainerRole::ListItem)
		return box.listStart == 1 && box.listStyle == OrderedStyle::Decimal && box.listValue >= 0 && validListLabel(box.listLabel);
	if (!box.margins.isDefault() || box.listValue != 0 || !box.listLabel.isEmpty()) return false;
	if (box.role == ContainerRole::BulletList)
		return box.listStart == 1 && box.listStyle == OrderedStyle::Decimal;
	if (box.role != ContainerRole::OrderedList || box.listStart < 1) return false;
	switch (box.listStyle)
	{
		case OrderedStyle::Decimal: return true;
		case OrderedStyle::LowerRoman: case OrderedStyle::UpperRoman: return box.listStart <= 3999;
		case OrderedStyle::LowerAlpha: case OrderedStyle::UpperAlpha: return box.listStart <= 26;
	}
	return false;
}

inline bool validInlineFrameBox(const TextContainer& box)
{
	return validTextContainer(box) && box.role == ContainerRole::Box && !box.groupPaint &&
		!box.paragraphFlow && box.headingLevel == 0 && box.margins.isDefault();
}

struct Block
{
	BlockKind kind { BlockKind::Paragraph };
	QString text;
	int headingLevel { 0 }; // 1-6 for headings; zero for paragraphs.
	QVector<InlineRun> runs; // Empty for legacy plain-text blocks; otherwise concatenates to text.
	bool startsList { false }; // Begin/restart a list at this item's depth.
	int listStart { 1 }; // First number of a local ordered list.
	OrderedStyle orderedStyle { OrderedStyle::Decimal };
	TextDirection direction { TextDirection::Ltr };
	TextAlignment alignment { TextAlignment::Left };
	int imageIndex { -1 }; // Zero-based index in Book::images for image blocks only.
	QString caption; // Optional visible figure caption; independent of image alt text.
	int listLevel { 0 }; // Zero-based depth below maxListDepth; non-list blocks remain zero.
	ParagraphMetrics metrics; // Scribus paragraph distances in points; text blocks only.
	bool decorative { false }; // Explicitly decorative image; requires empty alt and no caption.
	int imageWidthPercent { 0 }; // 0 = reader default; 1-100 = width of the reading area.
	TextAlignment captionAlignment { TextAlignment::Left }; // Applies only to a visible image caption.
	int captionSizePercent { 0 }; // 0 = reader default; 50-200 = relative caption text size.
	TableData table; // Only Table blocks may carry a grid.
	QString listLabel; // Optional native visual number mark; never raw markup.
	QString externalLink; // Whole text block only; explicit HTTP(S) or simple mailto URI.
	QString bulletLabel; // Optional single Unicode symbol; empty retains the standard reader marker.
	QString imageAltLanguage; // Image blocks only; does not relabel the caption/story.
	QString backgroundColor; // Paragraph/heading/list text only, never promoted artwork.
	DropCap dropCap; // Body/heading text only; never list markers or promoted objects.
	QVector<TextContainer> containers; // Outer-to-inner: eight boxes and eight list/item pairs maximum.
	bool anchorFragment {false}; // Suppress reader default margins on split source prose only.
	double lineHeight {0};
	double baseFontSize {0}; // Text blocks only; the base for relative leading and initials.
	QString headingOwner; // Primary heading/continuations point to their enclosing semantic section.
	int headingContinuationLevel {0}; // Continuation is styled prose, never another heading/TOC entry.
	ListMarkerStyle markerStyle;
};

inline bool validHeadingFlows(const QVector<Block>& blocks)
{
	QHash<QString, TextContainer> flows;
	QHash<QString, int> primaries;
	QHash<QString, QStringList> labels;
	for (const auto& block : blocks) {
		for (const auto& box : block.containers) if (box.headingLevel > 0) {
			if (!validTextContainer(box) || (flows.contains(box.key) && !(flows.value(box.key) == box))) return false;
			flows.insert(box.key, box);
		}
		if (block.headingContinuationLevel < 0 || block.headingContinuationLevel > 6) return false;
		if (block.headingOwner.isEmpty()) { if (block.headingContinuationLevel) return false; continue; }
		const auto found=std::find_if(block.containers.cbegin(),block.containers.cend(),[&](const auto& box){return box.key==block.headingOwner&&box.headingLevel>0;});
		if (found==block.containers.cend()) return false;
		if (block.kind==BlockKind::Heading) {
			if (block.headingContinuationLevel || block.headingLevel!=found->headingLevel || ++primaries[found->key]>1) return false;
		} else if (block.kind!=BlockKind::Paragraph || block.headingContinuationLevel!=found->headingLevel || block.dropCap.enabled()) return false;
		auto text=block.text;text.replace(QChar::ObjectReplacementCharacter,QLatin1Char(' '));
		labels[found->key].append(text);
	}
	for (auto it=flows.cbegin();it!=flows.cend();++it)
		if (primaries.value(it.key())!=1 || labels.value(it.key()).join(QLatin1Char(' ')).simplified()!=it->headingLabel) return false;
	return true;
}

inline bool validTextContainers(const QVector<Block>& blocks)
{
	if (!validHeadingFlows(blocks)) return false;
	QHash<QString, TextContainer> known;
	qint64 maskBytes = 0;
	QSet<QString> closed;
	QVector<TextContainer> previous;
	for (const auto& block : blocks) {
		if (block.containers.size() > 16 + 2 * maxListDepth) return false;
		int shared = 0;
		while (shared < previous.size() && shared < block.containers.size() && previous[shared].key == block.containers[shared].key) ++shared;
		for (int i = shared; i < previous.size(); ++i) closed.insert(previous[i].key);
		QSet<QString> path;
		int boxes = 0, groups = 0, lists = 0;
		for (int index = 0; index < block.containers.size(); ++index) {
			const auto& box = block.containers[index];
			if (!validTextContainer(box) || path.contains(box.key) || closed.contains(box.key)) return false;
			if (box.role == ContainerRole::Box) { if (box.groupPaint ? ++groups > 8 : ++boxes > 8) return false; }
			else if (box.role == ContainerRole::ListItem) {
				if (index == 0) return false;
				const auto& parent = block.containers[index-1];
				if (parent.role == ContainerRole::BulletList) {
					if (box.listValue != 0 || (!box.listLabel.isEmpty() && !validBulletSymbol(box.listLabel))) return false;
				} else if (parent.role == ContainerRole::OrderedList) {
					const int limit = parent.listStyle == OrderedStyle::Decimal ? std::numeric_limits<int>::max() :
						parent.listStyle == OrderedStyle::LowerAlpha || parent.listStyle == OrderedStyle::UpperAlpha ? 26 : 3999;
					if (box.listValue < 1 || box.listValue > limit) return false;
				} else return false;
			} else {
				if (++lists > maxListDepth || index+1 >= block.containers.size() ||
					block.containers[index+1].role != ContainerRole::ListItem) return false;
			}
			path.insert(box.key);
			const auto found = known.constFind(box.key);
			if (found != known.cend() && !(found.value() == box)) return false;
			if (found == known.cend() && box.groupPaint) maskBytes += box.groupPaint->maskPng.size();
			if (maskBytes > 16 * 1024 * 1024) return false;
			if (known.size() >= 10000 && found == known.cend()) return false;
			known.insert(box.key, box);
		}
		previous = block.containers;
	}
	return true;
}

inline bool validInternalName(const QString& name)
{
	return !name.trimmed().isEmpty() && validListLabel(name);
}

struct RectangleStyle
{
	double width {0}, height {0};
	QString fill {QStringLiteral("none")}, stroke {QStringLiteral("none")};
	double strokeWidth {0}, fillOpacity {1}, strokeOpacity {1};
	int strokeJoin {0}; // 0 miter, 1 round, 2 bevel.
};

struct ImageAsset
{
	QByteArray data;
	QString mediaType; // PNG/JPEG, or canonical generated rectangular SVG.
	std::optional<RectangleStyle> rectangle; // Never an arbitrary imported SVG.
	double displayWidth {0}; // CSS px; decouples source-vector sampling from natural display width.
};

inline bool validImageDisplayWidth(const ImageAsset& asset)
{
	return std::isfinite(asset.displayWidth) && asset.displayWidth >= 0 && asset.displayWidth <= 8192 &&
		(asset.displayWidth == 0 || (asset.displayWidth >= 0.00001 && asset.mediaType == QLatin1String("image/png") && !asset.rectangle));
}

struct NoteParagraph
{
	QString text;
	TextDirection direction { TextDirection::Ltr };
	TextAlignment alignment { TextAlignment::Left };
	QVector<TableRun> runs;
	ParagraphMetrics metrics;
	int listLevel { -1 }; // -1 = ordinary paragraph, otherwise depth 0..maxListDepth-1.
	bool ordered { false };
	QString listLabel; // Complete native generated number label; no counter guessing.
	QString externalLink; // Explicit note-frame URI annotation, not automatic URL detection.
	QString bulletLabel; // Optional single Unicode symbol; empty retains the standard reader disc.
	QString backgroundColor;
	DropCap dropCap;
	double lineHeight {0};
	double baseFontSize {0};
	ListMarkerStyle markerStyle;
};

struct Note
{
	QString key; // Opaque native master-mark name.
	QString label; // Preserve authored numbering, including restarts and prefix/suffix.
	bool endnote {false};
	QVector<NoteParagraph> paragraphs; // Rich text plus note-local list semantics, independent of table cells.
	QVector<Block> blocks; // Alternative semantic flow for native note-body objects; never both representations.
	QVector<ImageAsset> images; // Note-local resources, independent of publication/group image indices.
};

inline bool validNote(const Note& note)
{
	if (!validInternalName(note.key) || !validListLabel(note.label) || note.label.trimmed().isEmpty() ||
		(note.paragraphs.isEmpty() && note.blocks.isEmpty()) || note.paragraphs.size() > 1000)
		return false;
	if (!note.blocks.isEmpty())
	{
		if (!note.paragraphs.isEmpty() || note.blocks.size()>1000 || note.images.size()>256 || !validTextContainers(note.blocks)) return false;
		qsizetype units=0; qint64 bytes=0;
		for(const auto& block:note.blocks)
		{
			units+=block.text.size();
			for(const auto& run:block.runs)if(!run.noteTarget.isEmpty())return false;
			for(const auto& cell:block.table.cells)for(const auto& paragraph:cell.paragraphs){units+=paragraph.text.size();for(const auto& run:paragraph.runs)if(!run.noteTarget.isEmpty())return false;}
		}
		for(const auto& image:note.images){bytes+=image.data.size();if(image.data.isEmpty())return false;}
		return units<=100000 && bytes<=32*1024*1024;
	}
	if(!note.images.isEmpty())return false;
	qsizetype units = 0;
	bool hasText = false;
	int previousLevel = -1;
	TableCell validationCell;
	for (const auto& paragraph : note.paragraphs)
	{
		for(const auto& run:paragraph.runs)if(!run.noteTarget.isEmpty())return false; // No recursive note calls.
		if (!validListMarkerStyle(paragraph.markerStyle) || (paragraph.listLevel<0 && !paragraph.markerStyle.isEmpty())) return false;
		if (paragraph.listLevel < -1 || paragraph.listLevel >= maxListDepth ||
			paragraph.listLevel > previousLevel + 1 ||
			(paragraph.listLevel >= 0 && paragraph.text.trimmed().isEmpty()) ||
			!validListLabel(paragraph.listLabel) ||
			(paragraph.ordered && (paragraph.listLevel < 0 || paragraph.listLabel.trimmed().isEmpty())) ||
			(!paragraph.ordered && !paragraph.listLabel.isEmpty()) ||
			(!paragraph.bulletLabel.isEmpty() && (paragraph.ordered || paragraph.listLevel < 0 || !validBulletSymbol(paragraph.bulletLabel))) ||
			(!paragraph.externalLink.isEmpty() && (!validExternalLink(paragraph.externalLink) || paragraph.text.trimmed().isEmpty())) ||
			(paragraph.dropCap.enabled() && paragraph.listLevel >= 0))
			return false; // Never invent parent items for a malformed hierarchy.
		previousLevel = paragraph.listLevel;
		units += paragraph.text.size() + paragraph.listLabel.size() + (paragraph.ordered ? 1 : 0) + paragraph.externalLink.size() + paragraph.bulletLabel.size();
		hasText |= !paragraph.text.trimmed().isEmpty();
		validationCell.paragraphs.append({paragraph.text, paragraph.direction, paragraph.alignment, paragraph.runs, paragraph.metrics, paragraph.backgroundColor, paragraph.dropCap, paragraph.lineHeight});
		validationCell.paragraphs.last().baseFontSize=paragraph.baseFontSize;
	}
	// Reuse the existing rich-paragraph validator; this grid is never serialized.
	TableData validation;
	validation.columns = 1;
	validation.cells.append(validationCell);
	return hasText && units <= 100000 && validTable(validation);
}

inline bool validNotes(const QVector<Block>& blocks, const QVector<Note>& notes)
{
	if (notes.size() > 1000)
		return false;
	QHash<QString, QString> labels;
	qsizetype units = 0;
	qsizetype bodyBlocks=0; qint64 imageBytes=0;
	for (const auto& note : notes)
	{
		if (!validNote(note) || labels.contains(note.key))
			return false;
		labels.insert(note.key, note.label);
		bodyBlocks+=note.blocks.size();
		QSet<QString> masks;
		for (const auto& block : note.blocks) for (const auto& box : block.containers)
			if (box.groupPaint && !masks.contains(box.key)) { masks.insert(box.key); imageBytes += box.groupPaint->maskPng.size(); }
		for(const auto& block:note.blocks){units+=block.text.size();for(const auto& cell:block.table.cells)for(const auto& paragraph:cell.paragraphs)units+=paragraph.text.size();}
		for(const auto& image:note.images)imageBytes+=image.data.size();
		for (const auto& paragraph : note.paragraphs)
			units += paragraph.text.size() + paragraph.listLabel.size() + (paragraph.ordered ? 1 : 0) + paragraph.externalLink.size() + paragraph.bulletLabel.size();
	}
	if (units > 1000000 || bodyBlocks>10000 || imageBytes>128*1024*1024)
		return false;
	QSet<QString> used;
	for (const auto& block : blocks) {
		for (const auto& run : block.runs)
			if (!run.noteTarget.isEmpty())
			{
				if (!labels.contains(run.noteTarget) || used.contains(run.noteTarget) || run.text != labels.value(run.noteTarget) ||
					!run.anchor.isEmpty() || !run.internalTarget.isEmpty() || run.imageIndex != -1 || !block.externalLink.isEmpty())
					return false;
				used.insert(run.noteTarget);
			}
		if(block.kind==BlockKind::Table)for(const auto& cell:block.table.cells)for(const auto& paragraph:cell.paragraphs)for(const auto& run:paragraph.runs)
			if(!run.noteTarget.isEmpty()){
				if(!labels.contains(run.noteTarget)||used.contains(run.noteTarget)||run.text!=labels.value(run.noteTarget))return false;
				used.insert(run.noteTarget);
			}
	}
	return used.size() == labels.size();
}

// Validate across the entire publication, never separately per chapter/story.
inline bool validInternalLinks(const QVector<Block>& blocks, bool requireTargets = true)
{
	QSet<QString> anchors, references;
	for (const auto& block : blocks)
		for (const auto& run : block.runs)
		{
			if (!run.anchor.isEmpty())
			{
				if (!validInternalName(run.anchor) || anchors.contains(run.anchor) || !run.text.isEmpty() ||
					!run.internalTarget.isEmpty() || run.kind != InlineKind::Plain || run.imageIndex != -1 ||
					run.position != TextPosition::Normal || !run.appearance.isEmpty() || !run.language.isEmpty() || run.frameBox || !block.externalLink.isEmpty())
					return false;
				anchors.insert(run.anchor);
			}
			if (!run.internalTarget.isEmpty())
			{
				if (!validInternalName(run.internalTarget) || run.text.trimmed().isEmpty() || run.imageIndex != -1 ||
					run.text.contains(QChar::ObjectReplacementCharacter) || !block.externalLink.isEmpty())
					return false;
				references.insert(run.internalTarget);
			}
		}
	for (const auto& target : references)
		if (requireTargets && !anchors.contains(target))
			return false;
	return true;
}

SCRIBUS_API ImageAsset rectangleImageAsset(const RectangleStyle& style);

struct Cover
{
	ImageAsset image; // A separately selected, precomposed PNG/JPEG, not a print-frame reference.
	QString altText; // Optional; readCover uses the linked filename when omitted.
};

struct CoverResult
{
	std::optional<Cover> cover;
	QString detail;
	QSize pixelSize;
	bool ready() const { return cover.has_value(); }
};

// Read-only, bounded file snapshot: absolute local path, <=32 MiB, <=16384 px
// per side and <=40 million pixels. Bytes/embedded metadata are preserved as-is.
SCRIBUS_API CoverResult readCover(const QString& path, const QString& altText);
// Empty string means valid. Invalid cover data must never become a no-cover export.
SCRIBUS_API QString coverValidationError(const Cover& cover);

struct PublicationDetails
{
	QString publisher;
	QString description;
	QString rights;
	QString subject;
};

inline bool validPublicationDetails(const PublicationDetails& details)
{
	const auto valid = [](const QString& text, int limit) {
		if (text.size() > limit || !text.isValidUtf16())
			return false;
		for (const auto ch : text)
			if ((ch.category() == QChar::Other_Control && ch != QLatin1Char('\t') && ch != QLatin1Char('\n') && ch != QLatin1Char('\r')) ||
				ch.unicode() == 0xfffe || ch.unicode() == 0xffff || ch == QChar::ObjectReplacementCharacter)
				return false;
		return true;
	};
	return valid(details.publisher, 4096) && valid(details.description, 16384) &&
		valid(details.rights, 4096) && valid(details.subject, 4096);
}

struct FontAsset
{
	QByteArray data; // Whole original font, including its metadata; no path is serialized.
	QString family; // Must match a supported Unicode family name inside the file.
	bool bold {false};
	bool italic {false};
	bool licenceConfirmed {false}; // Explicit caller confirmation, never inferred from fsType.
};

struct FontReadResult
{
	std::optional<FontAsset> font;
	QString detail;
	bool ready() const { return font.has_value(); }
};

// Read-only bounded snapshot, not a licence checker. The first path only supports
// eligible standalone static TTF/OTF 400/700 normal/italic faces; nothing is installed.
SCRIBUS_API FontReadResult readFont(const QString& path, const QString& family,
	bool bold, bool italic, bool licenceConfirmed);
SCRIBUS_API QString fontValidationError(const FontAsset& font);

// The caller supplies an explicit reading order and image assets. The writer
// does not infer placement from positioned Scribus frames or alter PDF export.
struct Book
{
	QString identifier;
	QString title;
	QString language;
	QString author;
	QVector<Block> blocks;
	QVector<ImageAsset> images;
	bool preserveTextAppearance {false}; // Font embedding is separate and remains empty/off by default.
	QVector<Note> notes;
	std::optional<PublicationDetails> details; // Unset adapters inherit document information; an explicit empty value clears it.
	int chapterSplitLevel {1}; // 0: one content file; 1-6: split at headings up to this level.
	std::optional<Cover> cover; // Export-only; separate from ranked document images and content blocks.
	QVector<FontAsset> fonts; // Explicit opt-in only; validated, referenced full-font assets.
};

// Distinct emitted family/400-or-700/static-style bindings, in first-use order.
// This is not installed-font discovery, glyph coverage or shaping verification.
SCRIBUS_API QVector<TextAppearance> usedFontFaces(const Book& book);
SCRIBUS_API QString fontAssetsValidationError(const Book& book);

struct FontCoverageWarning
{
	QString code;
	QString detail;
	TextAppearance face; // Optional exact binding for native source navigation.
	QVector<char32_t> characters; // Bounded examples, not a full occurrence list.
};
// Optional, non-blocking Unicode charmap inspection of explicit snapshots only.
// Bounded to 1M text scalars / 16384 distinct scalars per face. No installed-font
// probing, source mutation or claim of shaping, variation-sequence, transformed
// text, generated labels, reader fallback or full publication glyph coverage.
SCRIBUS_API QVector<FontCoverageWarning> fontCoverageWarnings(const Book& book);

inline bool validChapterSplitLevel(int level) { return level >= 0 && level <= 6; }

struct ChapterSummary
{
	QString fileName;
	QString title;
	qsizetype firstBlock {0};
	qsizetype blockCount {0};
};

// Plan already-extracted content with the same boundaries/names/titles as the
// writer. Not a validator or a reader-page preview; endnotes may add notes.xhtml.
// Invalid split settings or empty content return an empty plan.
SCRIBUS_API QVector<ChapterSummary> chapterOutline(const Book& book);

enum class Status { Exported, InvalidInput, OutputExists, IoError, ArchiveError };

struct Result
{
	Status status { Status::InvalidInput };
	QString detail;

	bool exported() const { return status == Status::Exported; }
};

// Writes a reflowable EPUB 3.3 package. Existing output is never
// overwritten; an incomplete archive is confined to a temporary directory.
SCRIBUS_API Result writeBook(const Book& book, const QString& outputPath);

// A separate pre-paginated publication. Page units are CSS pixels (native
// adapters convert points by 96/72). Content order is explicit and independent
// of visual stacking. Live Unicode is never replaced by a page screenshot.
enum class FixedPageSide { Auto, Left, Right, Center };
enum class FixedSpread { Auto, None, Both, Landscape };
enum class FixedOrientation { Auto, Portrait, Landscape };

// Generated leader marks are paint, not extra story characters. Each offset
// comes from native glyph placement; the logical tab remains a separate run.
struct FixedTabLeader
{
	QString character;
	QVector<QPointF> offsets;
	double glyphAdvance {0};
};

struct FixedText
{
	QString text; // One laid-out run, or one positive-advance tab; no hard line breaks.
	QPointF baseline;
	TextAppearance appearance; // Explicit family and positive pixel size.
	TextDirection direction {TextDirection::Ltr};
	QString language; // Empty inherits the publication, never script-inferred.
	double advance {0}; // Zero: natural shaping; positive: declared laid-out advance.
	// The declared SVG length stretches letters as well as spaces. These keep
	// justified space and suppressed line-end spaces out of the letter widths.
	double wordSpacing {0}; // Extra advance per space, before horizontal glyph scaling.
	double trailingAdvance {0}; // Natural advance of final spaces that native layout suppressed.
	QMap<QString, quint32> fontFeatures; // Bounded, explicit per-run OpenType overrides.
	std::optional<FixedTabLeader> tabLeader;
	int continuityGroup {-1}; // Explicit page-local native line identity; -1 keeps an independent text object.
};

inline bool validFixedFontFeatures(const QMap<QString, quint32>& features)
{
	if (features.size() > 32) return false;
	for (auto it = features.cbegin(); it != features.cend(); ++it)
	{
		if (it.key().size() != 4 || it.value() > 65535) return false;
		for (QChar ch : it.key())
			if (!((ch >= QLatin1Char('a') && ch <= QLatin1Char('z')) ||
				(ch >= QLatin1Char('A') && ch <= QLatin1Char('Z')) ||
				(ch >= QLatin1Char('0') && ch <= QLatin1Char('9')))) return false;
	}
	return true;
}

struct FixedImage
{
	int asset {-1};
	QRectF bounds;
	QString description;
	QString language;
	bool decorative {false};
};

struct FixedRectangle
{
	RectangleStyle appearance;
	QString description;
	bool decorative {true};
};

// One native shape as live vector paint, never a picture of it. Coordinates are
// element-local; curves stay curves and one shape stays one logical object.
enum class FixedPathCommand { Move, Line, Cubic, Close };
struct FixedPathSegment
{
	FixedPathCommand command {FixedPathCommand::Move};
	QPointF end, control1, control2; // Controls are used only by Cubic.
};

struct FixedStroke
{
	QString color;
	double width {0}; // Positive; hairlines have no portable reader width.
	int cap {0}; // 0 butt, 1 round, 2 square.
	int join {0}; // 0 miter, 1 round, 2 bevel.
	QVector<double> dashes; // Empty is solid; absolute lengths, not width multiples.
	double dashOffset {0};
};

struct FixedPath
{
	QVector<FixedPathSegment> segments;
	QString fill {QStringLiteral("none")};
	bool evenOdd {false};
	double fillOpacity {1}, strokeOpacity {1};
	QVector<FixedStroke> strokes; // Painted in order above the fill.
	QString description;
	QString language;
	bool decorative {true};
};

struct FixedLink
{
	QString external; // Only the same safe schemes as reflowable links.
	int page {-1}; // Zero-based internal page; -1 means no internal link.
	QString target; // Optional key on that page. Never an authored file path.
};

// Core-only affine value: the existing reflowable/reading-order models must
// not acquire a QtGui dependency. Perspective is unrepresentable by design.
struct FixedTransform
{
	double a {1}, b {0}, c {0}, d {1}, tx {0}, ty {0};
	double m11() const { return a; } double m12() const { return b; }
	double m21() const { return c; } double m22() const { return d; }
	double dx() const { return tx; } double dy() const { return ty; }
	bool isAffine() const { return true; }
	bool isInvertible() const { const double determinant = a * d - b * c; return std::isfinite(determinant) && std::abs(determinant) > 1e-12; }
	void translate(double x, double y) { tx += x * a + y * c; ty += x * b + y * d; }
	void scale(double x, double y) { a *= x; b *= x; c *= y; d *= y; }
	void rotate(double degrees)
	{
		const double angle = degrees * std::acos(-1.0) / 180;
		const double cosine = std::cos(angle), sine = std::sin(angle);
		const double oldA = a, oldB = b;
		a = cosine * oldA + sine * c; b = cosine * oldB + sine * d;
		c = -sine * oldA + cosine * c; d = -sine * oldB + cosine * d;
	}
};

struct FixedClip
{
	QRectF bounds;
	FixedTransform transform; // Clip-local to page CSS coordinates.
};

struct FixedElement
{
	QString key; // Required, page-local stable identifier, not arbitrary XML.
	FixedTransform transform; // Finite, invertible affine transform only.
	int zOrder {0}; // Painting order; vector order remains logical reading order.
	double opacity {1};
	std::variant<FixedText, FixedImage, FixedRectangle, FixedPath> content;
	FixedLink link;
	QVector<FixedClip> clips; // Intersected ancestor clips, never arbitrary SVG.
};

struct FixedPage
{
	QString label;
	double width {0}, height {0};
	FixedPageSide side {FixedPageSide::Auto};
	QVector<FixedElement> elements;
};

struct FixedLayoutBook
{
	QString identifier, title, language, author;
	PublicationDetails details;
	TextDirection progression {TextDirection::Ltr};
	FixedSpread spread {FixedSpread::Auto};
	FixedOrientation orientation {FixedOrientation::Auto};
	QVector<FixedPage> pages;
	QVector<ImageAsset> images;
	QVector<FontAsset> fonts; // Existing explicit-licence/static-face rules apply.
	bool allowReaderFonts {false}; // Explicit substitution consent; not font fidelity.
};

// Empty means valid. Errors name a page/object where available. Validates all
// resources/references before creating output; no fallback to writeBook().
SCRIBUS_API QString fixedLayoutValidationError(const FixedLayoutBook& book);
SCRIBUS_API Result writeFixedLayoutBook(const FixedLayoutBook& book, const QString& outputPath);

} // namespace EpubExport

#endif
