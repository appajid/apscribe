/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef EPUBFONT_H
#define EPUBFONT_H

#include <QByteArray>
#include <QMap>
#include <QStringList>
#include <QVector>
#include <QtEndian>
#include <algorithm>

// Bounded structural/permission inspection, not a complete font sanitizer or
// proof of a licence grant. Never edits fsType, subsets, converts or loads fonts.
// References: learn.microsoft.com/en-us/typography/opentype/spec/{otff,os2,name}
namespace EpubFont
{
constexpr qsizetype maxFontBytes = 32 * 1024 * 1024;
constexpr qsizetype maxBookFontBytes = 128 * 1024 * 1024;
constexpr qsizetype maxBookFonts = 32;
enum class Status { Eligible, Malformed, UnsupportedFormat, Restricted, UnsupportedPermission, UnsupportedFace };
struct Inspection
{
	Status status {Status::Malformed};
	QString detail;
	QString mediaType;
	QStringList families;
	quint16 fsType {0};
	bool noSubsetting {false};
	bool bold {false};
	bool italic {false};
	bool eligible() const { return status == Status::Eligible; }
};

inline bool validFamily(const QString& family)
{
	if (family.isEmpty() || family.size() > 256 || family.trimmed() != family || !family.isValidUtf16())
		return false;
	for (QChar character : family)
		if (character.category() == QChar::Other_Control || character.category() == QChar::Separator_Line ||
			character.category() == QChar::Separator_Paragraph || character == QChar::ObjectReplacementCharacter ||
			character.unicode() == 0xfffe || character.unicode() == 0xffff)
			return false;
	return true;
}

inline Inspection inspect(const QByteArray& bytes)
{
	Inspection result;
	auto fail = [&](Status status, const QString& detail) { result.status = status; result.detail = detail; return result; };
	if (bytes.size() < 12 || bytes.size() > maxFontBytes)
		return fail(Status::Malformed, QStringLiteral("A font must be a complete file between 12 bytes and 32 MiB."));
	const auto* data = reinterpret_cast<const uchar*>(bytes.constData());
	auto u16 = [&](quint64 offset) { return qFromBigEndian<quint16>(data + offset); };
	auto u32 = [&](quint64 offset) { return qFromBigEndian<quint32>(data + offset); };
	const bool trueType = u32(0) == 0x00010000;
	const bool openType = bytes.startsWith("OTTO");
	if (!trueType && !openType)
		return fail(Status::UnsupportedFormat, QStringLiteral("Only standalone static TrueType/OpenType outline fonts are supported; collections, variable fonts, WOFF and Type 1 need separate handling."));
	const quint16 count = u16(4);
	const quint64 directoryEnd = 12 + quint64(count) * 16;
	if (count == 0 || count > 128 || directoryEnd > quint64(bytes.size()))
		return fail(Status::Malformed, QStringLiteral("The font table directory is invalid or exceeds the supported bound."));
	struct Table { quint64 offset; quint64 length; };
	QMap<QByteArray, Table> tables;
	QVector<Table> intervals;
	for (quint16 index = 0; index < count; ++index)
	{
		const quint64 entry = 12 + quint64(index) * 16;
		const QByteArray tag = bytes.mid(entry, 4);
		const Table table {u32(entry + 8), u32(entry + 12)};
		if (tables.contains(tag) || table.offset < directoryEnd || table.offset % 4 != 0 ||
			table.offset > quint64(bytes.size()) || table.length > quint64(bytes.size()) - table.offset)
			return fail(Status::Malformed, QStringLiteral("Font tables are duplicated, unaligned or outside the file."));
		tables.insert(tag, table);
		if (table.length > 0)
			intervals.append(table);
	}
	std::sort(intervals.begin(), intervals.end(), [](const Table& left, const Table& right) { return left.offset < right.offset; });
	for (qsizetype index = 1; index < intervals.size(); ++index)
		if (intervals.at(index).offset < intervals.at(index - 1).offset + intervals.at(index - 1).length)
			return fail(Status::Malformed, QStringLiteral("Font tables overlap."));
	if (tables.contains("fvar") || tables.contains("gvar") || tables.contains("CFF2"))
		return fail(Status::UnsupportedFace, QStringLiteral("Variable font instances require separate face/variation mapping; choose a licensed static face."));
	if (!tables.contains("OS/2"))
		return fail(Status::UnsupportedPermission, QStringLiteral("The font has no OS/2 embedding-permission metadata; embedding is not assumed."));
	const auto os2 = tables.value("OS/2");
	if (os2.length < 2)
		return fail(Status::Malformed, QStringLiteral("The font OS/2 table is truncated."));
	const quint16 version = u16(os2.offset);
	if (version > 5)
		return fail(Status::UnsupportedPermission, QStringLiteral("This OS/2 metadata version needs separate permission handling."));
	constexpr quint16 minimumLengths[] {78, 86, 96, 96, 96, 100};
	if (os2.length < minimumLengths[version])
		return fail(Status::Malformed, QStringLiteral("The font OS/2 table is incomplete."));
	result.fsType = u16(os2.offset + 8);
	result.noSubsetting = (result.fsType & 0x0100) != 0;
	if (result.fsType & 0x0002)
		return fail(Status::Restricted, QStringLiteral("Restricted font embedding is blocked. Permission must not be inferred or the flags rewritten."));
	if (result.fsType & ~quint16(0x0100))
		return fail(Status::UnsupportedPermission, QStringLiteral("This first full-font path supports installable usage flags only (optionally No Subsetting). Preview/print, editable-only, bitmap-only, reserved or conflicting flags are not silently treated as unrestricted."));
	for (const auto& tag : {QByteArray("head"), QByteArray("name"), QByteArray("cmap"), QByteArray("hhea"), QByteArray("hmtx"), QByteArray("maxp")})
		if (!tables.contains(tag))
			return fail(Status::Malformed, QStringLiteral("The outline font is missing a required table."));
	const auto head = tables.value("head");
	const auto maxp = tables.value("maxp");
	if (head.length < 54 || u32(head.offset + 12) != 0x5f0f3cf5 || u16(head.offset + 18) < 16 || u16(head.offset + 18) > 16384 ||
		maxp.length < 6 || u16(maxp.offset + 4) == 0 || tables.value("cmap").length < 4 ||
		tables.value("hhea").length < 36 || tables.value("hmtx").length < 4)
		return fail(Status::Malformed, QStringLiteral("The font header or core outline tables are incomplete."));
	if (trueType)
	{
		if (!tables.contains("glyf") || !tables.contains("loca") || maxp.length < 32 || u32(maxp.offset) != 0x00010000)
			return fail(Status::Malformed, QStringLiteral("The TrueType outline/index tables are incomplete."));
		const quint16 format = u16(head.offset + 50);
		const auto loca = tables.value("loca");
		const quint64 entries = quint64(u16(maxp.offset + 4)) + 1;
		if (format > 1 || loca.length < entries * (format == 0 ? 2 : 4))
			return fail(Status::Malformed, QStringLiteral("The glyph-location array is invalid."));
		quint64 previous = 0;
		for (quint64 index = 0; index < entries; ++index)
		{
			const quint64 offset = format == 0 ? quint64(u16(loca.offset + index * 2)) * 2 : u32(loca.offset + index * 4);
			if (offset < previous || offset > tables.value("glyf").length)
				return fail(Status::Malformed, QStringLiteral("A glyph location falls outside its outline table."));
			previous = offset;
		}
	}
	else if (!tables.contains("CFF ") || tables.value("CFF ").length < 4 || u32(maxp.offset) != 0x00005000)
		return fail(Status::Malformed, QStringLiteral("The OpenType CFF outline tables are incomplete."));
	const auto weight = u16(os2.offset + 4);
	const auto selection = u16(os2.offset + 62);
	const auto macStyle = u16(head.offset + 44);
	if ((weight != 400 && weight != 700) || u16(os2.offset + 6) != 5 || (selection & 0x0200))
		return fail(Status::UnsupportedFace, QStringLiteral("Only normal-width static 400/700 normal/italic faces are mapped in this first path; other weights, widths or oblique instances need separate CSS mapping."));
	result.bold = weight == 700;
	result.italic = (selection & 1) != 0;
	if (((selection & 0x0020) != 0) != result.bold || ((macStyle & 1) != 0) != result.bold ||
		((macStyle & 2) != 0) != result.italic || ((selection & 0x0040) && (result.bold || result.italic)))
		return fail(Status::Malformed, QStringLiteral("The font's static face-style metadata is inconsistent."));
	const auto name = tables.value("name");
	if (name.length < 6)
		return fail(Status::Malformed, QStringLiteral("The font naming table is truncated."));
	if (u16(name.offset) != 0)
		return fail(Status::UnsupportedFormat, QStringLiteral("This naming-table format requires separate handling."));
	const quint16 names = u16(name.offset + 2);
	const quint16 storage = u16(name.offset + 4);
	if (names == 0 || names > 4096 || storage < 6 + quint64(names) * 12 || storage > name.length)
		return fail(Status::Malformed, QStringLiteral("The font naming records are invalid."));
	for (quint16 index = 0; index < names; ++index)
	{
		const quint64 entry = name.offset + 6 + quint64(index) * 12;
		const quint16 platform = u16(entry), encoding = u16(entry + 2), id = u16(entry + 6);
		const quint16 length = u16(entry + 8), offset = u16(entry + 10);
		if (quint64(storage) + offset + length > name.length)
			return fail(Status::Malformed, QStringLiteral("A font name falls outside the naming table."));
		if ((id != 1 && id != 16) || !((platform == 0 && encoding != 5 && encoding <= 6) ||
			(platform == 3 && (encoding == 0 || encoding == 1 || encoding == 10))))
			continue;
		if (length == 0 || length % 2 != 0 || length > 512)
			return fail(Status::Malformed, QStringLiteral("A font family name is invalid or exceeds the supported bound."));
		QString family;
		for (quint16 unit = 0; unit < length; unit += 2)
			family.append(QChar(u16(name.offset + storage + offset + unit)));
		if (!validFamily(family))
			return fail(Status::Malformed, QStringLiteral("The font family name contains invalid text."));
		if (!result.families.contains(family))
			result.families.append(family);
		if (result.families.size() > 64)
			return fail(Status::Malformed, QStringLiteral("The font has too many family-name aliases."));
	}
	if (result.families.isEmpty())
		return fail(Status::UnsupportedFace, QStringLiteral("A supported Unicode family name is required; family bindings are not guessed."));
	result.mediaType = trueType ? QStringLiteral("font/ttf") : QStringLiteral("font/otf");
	result.status = Status::Eligible;
	result.detail = QStringLiteral("Technically eligible for full-file embedding only after explicit licence confirmation; flags are not a licence grant. All original bytes, including metadata, will be included.");
	return result;
}
}
#endif
