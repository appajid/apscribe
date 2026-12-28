/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef EPUBFONTFIXTURE_H
#define EPUBFONTFIXTURE_H
#include <QByteArray>
#include <QMap>
#include <QString>
#include <QtEndian>

// Authored structural test fixture, not a third-party font or reader proof.
// One empty .notdef outline; no real text coverage is claimed.
namespace EpubFontFixture
{
inline void put16(QByteArray& bytes, qsizetype offset, quint16 value) { qToBigEndian(value, reinterpret_cast<uchar*>(bytes.data()) + offset); }
inline void put32(QByteArray& bytes, qsizetype offset, quint32 value) { qToBigEndian(value, reinterpret_cast<uchar*>(bytes.data()) + offset); }
inline void put24(QByteArray& bytes, qsizetype offset, quint32 value)
{
	bytes[offset] = char(value >> 16); bytes[offset + 1] = char(value >> 8); bytes[offset + 2] = char(value);
}
inline quint32 tableOffset(const QByteArray& bytes, const QByteArray& tag)
{
	const auto* data = reinterpret_cast<const uchar*>(bytes.constData());
	for (quint16 index = 0; index < qFromBigEndian<quint16>(data + 4); ++index)
		if (bytes.mid(12 + index * 16, 4) == tag)
			return qFromBigEndian<quint32>(data + 12 + index * 16 + 8);
	return 0;
}
inline QByteArray make(const QString& family = QStringLiteral("Test Face"), quint16 fsType = 0, bool bold = false, bool italic = false, bool cff = false, bool variants = false)
{
	QMap<QByteArray, QByteArray> tables;
	auto& os2 = tables["OS/2"];
	os2 = QByteArray(96, 0);
	put16(os2, 0, 4); put16(os2, 4, bold ? 700 : 400); put16(os2, 6, 5); put16(os2, 8, fsType);
	put16(os2, 62, (bold ? 0x20 : 0) | (italic ? 1 : 0) | ((!bold && !italic) ? 0x40 : 0));
	put16(os2, 68, 800); put16(os2, 70, quint16(-200)); put16(os2, 74, 800); put16(os2, 76, 200);
	auto& head = tables["head"];
	head = QByteArray(54, 0);
	put32(head, 0, 0x00010000); put32(head, 4, 0x00010000); put32(head, 12, 0x5f0f3cf5);
	put16(head, 18, 1024); put16(head, 44, (bold ? 1 : 0) | (italic ? 2 : 0));
	auto& hhea = tables["hhea"];
	hhea = QByteArray(36, 0);
	put32(hhea, 0, 0x00010000); put16(hhea, 4, 800); put16(hhea, 6, quint16(-200)); put16(hhea, 10, 1024); put16(hhea, 34, 1);
	tables["hmtx"] = QByteArray(4, 0); put16(tables["hmtx"], 0, 1024);
	auto& maxp = tables["maxp"];
	maxp = QByteArray(cff ? 6 : 32, 0); put32(maxp, 0, cff ? 0x00005000 : 0x00010000); put16(maxp, 4, 1);
	if (!cff) { put16(maxp, 14, 2); tables["loca"] = QByteArray(4, 0); tables["glyf"] = QByteArray(); }
	else tables["CFF "] = QByteArray::fromHex("01000404"); // Header-only negative/structural fixture, not an embeddable CFF.
	auto& cmap = tables["cmap"];
	cmap = QByteArray(36, 0);
	put16(cmap, 2, 1); put16(cmap, 4, 3); put16(cmap, 6, 1); put32(cmap, 8, 12);
	put16(cmap, 12, 4); put16(cmap, 14, 24); put16(cmap, 18, 2); put16(cmap, 20, 2);
	put16(cmap, 26, 0xffff); put16(cmap, 30, 0xffff); put16(cmap, 32, 1);
	if (variants && !cff)
	{
		// Three empty glyphs, not readable typography: A maps to 1 normally;
		// A+VS1 is default, B+VS2 and emoji+VS17 map to 2 without ordinary bases.
		put16(maxp, 4, 3);
		tables["hmtx"].resize(8); tables["hmtx"].fill(0); put16(tables["hmtx"], 0, 1024);
		tables["loca"] = QByteArray(8, 0);
		cmap = QByteArray(117, 0); put16(cmap, 2, 2);
		put16(cmap, 4, 0); put16(cmap, 6, 5); put32(cmap, 8, 48);
		put16(cmap, 12, 3); put16(cmap, 14, 10); put32(cmap, 16, 20);
		put16(cmap, 20, 12); put32(cmap, 24, 28); put32(cmap, 32, 1);
		put32(cmap, 36, 0x41); put32(cmap, 40, 0x41); put32(cmap, 44, 1);
		const int start = 48;
		put16(cmap, start, 14); put32(cmap, start + 2, 69); put32(cmap, start + 6, 3);
		put24(cmap, start + 10, 0xfe00); put32(cmap, start + 13, 43);
		put24(cmap, start + 21, 0xfe01); put32(cmap, start + 28, 51);
		put24(cmap, start + 32, 0xe0100); put32(cmap, start + 39, 60);
		put32(cmap, start + 43, 1); put24(cmap, start + 47, 0x41);
		put32(cmap, start + 51, 1); put24(cmap, start + 55, 0x42); put16(cmap, start + 58, 2);
		put32(cmap, start + 60, 1); put24(cmap, start + 64, 0x1f600); put16(cmap, start + 67, 2);
	}
	tables["post"] = QByteArray(32, 0); put32(tables["post"], 0, 0x00030000);
	auto& name = tables["name"];
	name = QByteArray(30 + family.size() * 2, 0); put16(name, 2, 2); put16(name, 4, 30);
	for (int index = 0; index < 2; ++index)
	{
		const int record = 6 + index * 12;
		put16(name, record, 3); put16(name, record + 2, 1); put16(name, record + 4, 0x0409);
		put16(name, record + 6, index ? 16 : 1); put16(name, record + 8, family.size() * 2);
	}
	for (qsizetype index = 0; index < family.size(); ++index) put16(name, 30 + index * 2, family.at(index).unicode());
	QByteArray bytes(12 + tables.size() * 16, 0);
	if (cff) bytes.replace(0, 4, "OTTO"); else put32(bytes, 0, 0x00010000);
	put16(bytes, 4, tables.size());
	quint16 power = 1, exponent = 0;
	while (power * 2 <= tables.size()) { power *= 2; ++exponent; }
	put16(bytes, 6, power * 16); put16(bytes, 8, exponent); put16(bytes, 10, tables.size() * 16 - power * 16);
	int index = 0;
	for (auto it = tables.cbegin(); it != tables.cend(); ++it, ++index)
	{
		while (bytes.size() % 4) bytes.append(char(0));
		const auto offset = bytes.size();
		const int record = 12 + index * 16;
		bytes.replace(record, 4, it.key()); put32(bytes, record + 8, offset); put32(bytes, record + 12, it.value().size());
		bytes.append(it.value());
	}
	return bytes;
}
}
#endif
