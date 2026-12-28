/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

// Opt-in acceptance fixtures, never downloaded/installed by this test. See
// ci/README.md for pinned upstream files, licence and invocation. This tests
// real outline packages, not reader appearance or complex-script shaping.
#include "epubexport.h"
#include "epubfont.h"
#include "third_party/zip/unzip.h"

#include <QBuffer>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QUuid>
#include <QXmlStreamReader>
#include <QtTest>
#include <ft2build.h>
#include FT_FREETYPE_H

namespace
{
struct Fixture
{
	const char* style;
	bool bold, italic;
	const char* ttfHash;
	const char* otfHash;
};
const Fixture fixtures[] {
	{"Regular", false, false, "e5a4ee6a3d87bb9024796be390c6771e2a0eb1883dae25effaf57ca01668e24b", "edf160d0d584deee8a3bb2c3371b2a7624ca63580fbe02c57c1f4c91e84d8787"},
	{"Bold", true, false, "7cf4f4e1ad74f45058d5bc61716b82560442fbdcd9d3654d2dea96bf6c683d86", "f5fb9a7b1611353fdfebcf8b1e46c7d9108470f25999b841816d8b643b1856ff"},
	{"It", false, true, "9d2950a8f1da66e21502c35d646a1d2148e79f9ea43fd2158cf02f5232e7f430", "f8062257f4693e438a8e317c9fe2b4393f0d4eed84d897edcbfd733c30a1c1a1"},
	{"BoldIt", true, true, "7b215b37f8873f5579f3f8d2ded3ca7c588e2f435cd996605ebfc5befe2cd5eb", "ebb5394e1e11e09480619c9bb10f020aded9530833edcbdb735a4702ae6fa09e"}
};
QByteArray read(const QString& path)
{
	QFile file(path);
	return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
QByteArray hash(const QByteArray& bytes)
{
	return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex();
}
QByteArray entry(UnZip& archive, const QString& name)
{
	QByteArray bytes;
	QBuffer buffer(&bytes);
	if (!buffer.open(QIODevice::WriteOnly) || archive.extractFile(name, &buffer) != UnZip::Ok)
		return {};
	return bytes;
}
QString fontPath(const QString& root, const Fixture& fixture, bool otf)
{
	return QDir(root).filePath(QStringLiteral("%1/SourceSerif4-%2.%3")
		.arg(otf ? "OTF" : "TTF", fixture.style, otf ? "otf" : "ttf"));
}
const QString family = QStringLiteral("Source Serif 4");
const QString sample = QStringLiteral("AV office café — Ελληνικά Русский 0123456789");
}

class EpubRealFontTests : public QObject
{
	Q_OBJECT
private slots:
	void initTestCase();
	void packagesRealFaces_data();
	void packagesRealFaces();
private:
	QString m_source, m_output, m_readerRun;
	QByteArray m_licence;
};

void EpubRealFontTests::initTestCase()
{
	m_source = qEnvironmentVariable("APSCRIBE_EPUB_REAL_FONT_DIR");
	const auto output = qEnvironmentVariable("APSCRIBE_EPUB_REAL_FONT_OUTPUT");
	QVERIFY2(QDir::isAbsolutePath(m_source) && QDir(m_source).exists(), "Explicit absolute font-fixture directory required; no implicit fonts or skipped acceptance.");
	QVERIFY2(QDir::isAbsolutePath(output) && QDir(output).exists(), "Explicit existing absolute proof root required.");
	m_licence = read(QDir(m_source).filePath("LICENSE.md"));
	QCOMPARE(hash(m_licence), QByteArray("c21d7293d87b6d7ab1d0229a2f55b77f33a7613a6a4e66f6693d68d7d8d09464"));
	FT_Library library = nullptr;
	QCOMPARE(FT_Init_FreeType(&library), 0);
	for (bool otf : {false, true})
		for (const auto& fixture : fixtures)
		{
			const auto bytes = read(fontPath(m_source, fixture, otf));
			const auto digest = hash(bytes);
			const auto expected = QByteArray(otf ? fixture.otfHash : fixture.ttfHash);
			const auto info = EpubFont::inspect(bytes);
			FT_Face face = nullptr;
			const auto opened = FT_New_Memory_Face(library, reinterpret_cast<const FT_Byte*>(bytes.constData()), bytes.size(), 0, &face);
			bool glyphs = opened == 0 && face && face->num_glyphs > 100;
			if (glyphs)
				for (const auto scalar : sample.toUcs4())
					glyphs &= FT_Get_Char_Index(face, scalar) != 0;
			if (face) FT_Done_Face(face);
			// Release the library even on assertion failure.
			if (digest != expected || !info.eligible() || !info.families.contains(family) || !glyphs)
			{
				FT_Done_FreeType(library);
				QCOMPARE(digest, expected);
				QVERIFY2(info.eligible(), qPrintable(info.detail));
				QVERIFY(info.families.contains(family));
				QVERIFY2(glyphs, "Real outlines and all sample codepoints must be present; this is not a shaping proof.");
				return;
			}
		}
	FT_Done_FreeType(library);
	QTemporaryDir directory(QDir(output).filePath("source-serif-XXXXXX"));
	QVERIFY(directory.isValid());
	directory.setAutoRemove(false); // Retain packages for external validation/readers.
	m_output = directory.path();
	m_readerRun = QUuid::createUuid().toString(QUuid::WithoutBraces).left(8);
	QVERIFY(QFile::copy(QDir(m_source).filePath("LICENSE.md"), QDir(m_output).filePath("SourceSerif4-LICENSE.md")));
	qInfo().noquote() << "REAL_FONT_PROOF_DIRECTORY" << m_output;
	qInfo().noquote() << "REAL_FONT_READER_RUN" << m_readerRun;
}

void EpubRealFontTests::packagesRealFaces_data()
{
	QTest::addColumn<int>("mode");
	QTest::newRow("static-ttf") << 0;
	QTest::newRow("static-cff-otf") << 1;
	QTest::newRow("mixed-formats") << 2;
}

void EpubRealFontTests::packagesRealFaces()
{
	QFETCH(int, mode);
	using namespace EpubExport;
	Book book;
	// Fresh publication identities prevent a reader from replacing an earlier
	// synthetic library entry when a proof is regenerated. Never rewrite ZIPs.
	book.identifier = QStringLiteral("urn:uuid:%1").arg(QUuid::createUuid().toString(QUuid::WithoutBraces));
	book.title = QStringLiteral("Apscribe Font QA %1 — %2").arg(m_readerRun, QString::fromLatin1(QTest::currentDataTag()));
	book.language = "en";
	book.preserveTextAppearance = true;
	book.details = PublicationDetails {"", "Synthetic font packaging proof, not reader or complex-script acceptance.",
		"Font copyright and SIL OFL 1.1 are reproduced in the Font licence chapter. Test text is synthetic.", ""};
	book.blocks.append({BlockKind::Heading, QStringLiteral("Font face samples"), 1});
	QVector<QString> sources;
	QJsonArray snapshots;
	for (int index = 0; index < 4; ++index)
	{
		const auto& fixture = fixtures[index];
		const bool otf = mode == 1 || (mode == 2 && index % 2 == 1);
		const auto source = fontPath(m_source, fixture, otf);
		const auto loaded = readFont(source, family, fixture.bold, fixture.italic, true);
		QVERIFY2(loaded.ready(), qPrintable(loaded.detail));
		book.fonts.append(*loaded.font);
		sources.append(source);
		InlineRun run {InlineKind::Plain, QString::fromLatin1(fixture.style) + ": " + sample};
		run.appearance.family = family;
		run.appearance.size = 14;
		run.appearance.bold = fixture.bold;
		run.appearance.italic = fixture.italic;
		Block block {BlockKind::Paragraph, run.text};
		block.runs = {run};
		book.blocks.append(block);
		snapshots.append(QJsonObject {{"style", QString::fromLatin1(fixture.style)}, {"format", otf ? "otf" : "ttf"},
			{"sha256", QString::fromLatin1(hash(loaded.font->data))}, {"bytes", loaded.font->data.size()}});
	}
	// Exercise the same real faces in semantic tables and footnotes as well.
	Block table {BlockKind::Table};
	table.table.columns = 1;
	for (int index = 0; index < 4; ++index)
	{
		const auto& run = book.blocks.at(index + 1).runs.first();
		TableParagraph paragraph;
		paragraph.text = run.text;
		TableRun styled {InlineKind::Plain, run.text};
		styled.appearance = run.appearance;
		paragraph.runs = {styled};
		TableCell cell;
		cell.paragraphs = {paragraph};
		table.table.cells.append(cell);
	}
	book.blocks.append(table);
	InlineRun call {InlineKind::Plain, "1"};
	call.noteTarget = "real-font-note";
	Block noteCall {BlockKind::Paragraph, call.text};
	noteCall.runs = {call};
	book.blocks.append(noteCall);
	NoteParagraph noteParagraph;
	noteParagraph.text = sample;
	TableRun noteRun {InlineKind::Plain, sample};
	noteRun.appearance = book.blocks.at(4).runs.first().appearance;
	noteParagraph.runs = {noteRun};
	book.notes = {{"real-font-note", "1", false, {noteParagraph}}};
	// Keep the full upstream copyright/licence human-readable inside every EPUB,
	// not just in an external file or a descriptive dc:rights abbreviation.
	book.blocks.append({BlockKind::Heading, QStringLiteral("Font licence"), 1});
	book.blocks.append({BlockKind::Paragraph, QString::fromUtf8(m_licence)});
	QCOMPARE(usedFontFaces(book).size(), 4);
	QVERIFY2(fontAssetsValidationError(book).isEmpty(), qPrintable(fontAssetsValidationError(book)));
	QVERIFY(fontCoverageWarnings(book).isEmpty()); // Actual sample glyphs in all selected TTF/CFF faces.
	auto missing = book;
	missing.blocks[1].runs[0].text += QStringLiteral("క");
	missing.blocks[1].text = missing.blocks[1].runs[0].text;
	const auto coverage = fontCoverageWarnings(missing);
	QCOMPARE(coverage.size(), 1);
	QCOMPARE(coverage.first().code, QStringLiteral("font-missing-glyphs"));
	QVERIFY(coverage.first().detail.contains("U+0C15")); // Deliberate cross-script coverage gap, never silently certified.
	const auto path = QDir(m_output).filePath(QStringLiteral("%1.epub").arg(QTest::currentDataTag()));
	const auto result = writeBook(book, path);
	QVERIFY2(result.exported(), qPrintable(result.detail));
	UnZip archive;
	QCOMPARE(archive.openArchive(path), UnZip::Ok);
	const auto css = entry(archive, "OEBPS/styles.css");
	QCOMPARE(css.count("@font-face"), 4);
	QVERIFY(!archive.fileList().contains("META-INF/encryption.xml"));
	int packagedFonts = 0;
	for (const auto& name : archive.fileList())
		if (name.startsWith("OEBPS/fonts/")) ++packagedFonts;
	QCOMPARE(packagedFonts, 4);
	QVERIFY(!css.contains(m_source.toUtf8()));
	const auto opf = entry(archive, "OEBPS/content.opf");
	QVERIFY(opf.contains("prefix=\"ibooks: http://vocabulary.itunes.apple.com/rdf/ibooks/vocabulary-extensions-1.0/\""));
	QCOMPARE(opf.count("<meta property=\"ibooks:specified-fonts\">true</meta>"), 1);
	QVERIFY(opf.contains(book.identifier.toUtf8()));
	QVERIFY(opf.contains(book.title.toUtf8()));
	QXmlStreamReader xml(opf);
	QHash<QString, QString> manifestFonts;
	while (!xml.atEnd())
	{
		xml.readNext();
		if (xml.isStartElement() && xml.name() == QLatin1String("item") && xml.attributes().value("media-type").startsWith(QLatin1String("font/")))
			manifestFonts.insert(xml.attributes().value("href").toString(), xml.attributes().value("media-type").toString());
	}
	QVERIFY(!xml.hasError());
	QCOMPARE(manifestFonts.size(), 4);
	for (int index = 0; index < 4; ++index)
	{
		const auto& font = book.fonts.at(index);
		const bool otf = font.data.startsWith("OTTO");
		const auto resource = QStringLiteral("fonts/font-%1.%2").arg(index + 1).arg(otf ? "otf" : "ttf");
		QCOMPARE(entry(archive, "OEBPS/" + resource), font.data);
		QCOMPARE(manifestFonts.value(resource), otf ? QStringLiteral("font/otf") : QStringLiteral("font/ttf"));
		const auto rule = QStringLiteral("src: url('%1') format('%2'); font-weight: %3; font-style: %4;")
			.arg(resource, otf ? "opentype" : "truetype", font.bold ? "700" : "400", font.italic ? "italic" : "normal");
		QVERIFY2(css.contains(rule.toUtf8()), qPrintable(rule));
		QCOMPARE(read(sources.at(index)), font.data);
	}
	QString licenceText;
	for (const auto& name : archive.fileList())
		if (name.endsWith(".xhtml"))
		{
			QXmlStreamReader xhtml(entry(archive, name));
			while (!xhtml.atEnd())
				if (xhtml.readNext() == QXmlStreamReader::Characters) licenceText += xhtml.text();
			QVERIFY(!xhtml.hasError());
		}
	QVERIFY(licenceText.contains(QString::fromUtf8(m_licence)));
	archive.closeArchive();
	const auto package = read(path);
	QCOMPARE(writeBook(book, path).status, Status::OutputExists);
	QCOMPARE(read(path), package);
	QFile receipt(path + ".json");
	QVERIFY(receipt.open(QIODevice::WriteOnly | QIODevice::NewOnly));
	const auto receiptBytes = QJsonDocument(QJsonObject {{"mode", QTest::currentDataTag()},
		{"identifier", book.identifier}, {"title", book.title},
		{"upstreamCommit", "80d3f8894c09c937bebfa9011247d2e1c79fd6f4"},
		{"packageSha256", QString::fromLatin1(hash(package))}, {"fonts", snapshots},
		{"scope", "Writer/package and sample charmap only; reader appearance, accessibility and Indic/RTL not verified."}}).toJson();
	QCOMPARE(receipt.write(receiptBytes), receiptBytes.size());
}

QTEST_APPLESS_MAIN(EpubRealFontTests)
#include "epubrealfonttests.moc"
