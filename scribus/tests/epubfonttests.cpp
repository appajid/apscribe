/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#include "epubfont.h"
#include "epubfontfixture.h"
#include <QRandomGenerator>
#include <QtTest>

class EpubFontTests : public QObject
{
	Q_OBJECT
private slots:
	void inspectsStaticFaces();
	void enforcesConservativePermissions();
	void rejectsTruncatedAndMalformedTables();
	void rejectsUnsupportedAndUnsafeNames();
	void boundsMutationProbes();
};

void EpubFontTests::inspectsStaticFaces()
{
	for (bool bold : {false, true}) for (bool italic : {false, true}) for (bool cff : {false, true})
	{
		const auto bytes = EpubFontFixture::make(QStringLiteral("తెలుగు ' \\ Family"), 0x0100, bold, italic, cff);
		const auto original = bytes;
		const auto inspected = EpubFont::inspect(bytes);
		QVERIFY2(inspected.eligible(), qPrintable(inspected.detail));
		QCOMPARE(inspected.bold, bold); QCOMPARE(inspected.italic, italic);
		QCOMPARE(inspected.mediaType, cff ? QStringLiteral("font/otf") : QStringLiteral("font/ttf"));
		QCOMPARE(inspected.families, QStringList({QStringLiteral("తెలుగు ' \\ Family")}));
		QVERIFY(inspected.noSubsetting); QCOMPARE(inspected.fsType, quint16(0x0100));
		QCOMPARE(bytes, original);
	}
}

void EpubFontTests::enforcesConservativePermissions()
{
	for (quint16 flags : {0, 0x0100}) QVERIFY(EpubFont::inspect(EpubFontFixture::make("Test Face", flags)).eligible());
	for (quint16 flags : {2, 6, 10, 0x0102})
		QCOMPARE(EpubFont::inspect(EpubFontFixture::make("Test Face", flags)).status, EpubFont::Status::Restricted);
	for (quint16 flags : {1, 4, 8, 12, 0x0200, 0x0010, 0x8000})
		QCOMPARE(EpubFont::inspect(EpubFontFixture::make("Test Face", flags)).status, EpubFont::Status::UnsupportedPermission);
	auto bytes = EpubFontFixture::make();
	EpubFontFixture::put16(bytes, EpubFontFixture::tableOffset(bytes, "OS/2"), 6);
	QCOMPARE(EpubFont::inspect(bytes).status, EpubFont::Status::UnsupportedPermission);
}

void EpubFontTests::rejectsTruncatedAndMalformedTables()
{
	using namespace EpubFontFixture;
	const auto original = make();
	for (qsizetype length = 0; length < original.size(); ++length) QVERIFY(!EpubFont::inspect(original.left(length)).eligible());
	auto bad = original; put16(bad, 4, 129); QVERIFY(!EpubFont::inspect(bad).eligible());
	bad = original; put32(bad, 20, 0xfffffff0); QVERIFY(!EpubFont::inspect(bad).eligible());
	bad = original; put32(bad, 24, 0xffffffff); QVERIFY(!EpubFont::inspect(bad).eligible());
	bad = original; bad.replace(28, 4, original.mid(12, 4)); QVERIFY(!EpubFont::inspect(bad).eligible());
	bad = original; put32(bad, 36, tableOffset(original, "OS/2")); QVERIFY(!EpubFont::inspect(bad).eligible());
	bad = original; put16(bad, tableOffset(bad, "loca") + 2, 0xffff); QVERIFY(!EpubFont::inspect(bad).eligible());
	bad = original; put16(bad, tableOffset(bad, "name") + 14, 3); QVERIFY(!EpubFont::inspect(bad).eligible());
	bad = original; put16(bad, tableOffset(bad, "name") + 4, 6); QVERIFY(!EpubFont::inspect(bad).eligible());
	bad = original; put16(bad, tableOffset(bad, "head") + 44, 1); QVERIFY(!EpubFont::inspect(bad).eligible());
}

void EpubFontTests::rejectsUnsupportedAndUnsafeNames()
{
	using namespace EpubFontFixture;
	for (const auto& signature : {QByteArray("ttcf"), QByteArray("wOFF"), QByteArray("wOF2"), QByteArray("true")})
	{
		auto bytes = make(); bytes.replace(0, 4, signature);
		QCOMPARE(EpubFont::inspect(bytes).status, EpubFont::Status::UnsupportedFormat);
	}
	auto bytes = make();
	for (int index = 0; index < qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(bytes.constData()) + 4); ++index)
		if (bytes.mid(12 + index * 16, 4) == "post") bytes.replace(12 + index * 16, 4, "fvar");
	QCOMPARE(EpubFont::inspect(bytes).status, EpubFont::Status::UnsupportedFace);
	for (const auto& family : {QString(), QStringLiteral(" Leading"), QStringLiteral("Bad\nName"), QString(QChar(0xd800)), QString(257, QLatin1Char('A'))})
		QVERIFY(!EpubFont::inspect(make(family)).eligible());
	bytes = make(); put16(bytes, tableOffset(bytes, "OS/2") + 4, 600);
	QCOMPARE(EpubFont::inspect(bytes).status, EpubFont::Status::UnsupportedFace);
}

void EpubFontTests::boundsMutationProbes()
{
	QRandomGenerator random(42891);
	const auto original = EpubFontFixture::make();
	for (int iteration = 0; iteration < 1000; ++iteration)
	{
		auto bytes = original;
		for (int change = 0; change < 3; ++change) bytes[random.bounded(quint32(bytes.size()))] = char(random.bounded(256));
		const auto result = EpubFont::inspect(bytes);
		if (result.eligible()) { QVERIFY(!result.families.isEmpty()); QVERIFY(result.fsType == 0 || result.fsType == 0x0100); }
	}
}

QTEST_GUILESS_MAIN(EpubFontTests)
#include "epubfonttests.moc"
