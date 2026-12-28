/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
// Opt-in static Noto reader proofs. No font installation, network, subsetting
// or automatic linguistic/screen-reader sign-off. Fonts stay outside the repo.
#include "epubexport.h"
#include "third_party/zip/unzip.h"
#include <QBuffer>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QUuid>
#include <QXmlStreamReader>
#include <QtTest>
#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_TRUETYPE_TABLES_H

namespace {
QByteArray read(const QString& path)
{
	QFile file(path);
	return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
QByteArray hash(const QByteArray& bytes) { return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex(); }
QByteArray entry(UnZip& zip, const QString& path)
{
	QByteArray bytes;
	QBuffer buffer(&bytes);
	return buffer.open(QIODevice::WriteOnly) && zip.extractFile(path, &buffer) == UnZip::Ok ? bytes : QByteArray();
}
}

class EpubScriptReaderTests : public QObject
{
	Q_OBJECT
private slots:
	void proofs_data()
	{
		QTest::addColumn<QString>("directory");
		QTest::addColumn<QString>("family");
		QTest::addColumn<QByteArray>("fontHash");
		QTest::addColumn<QByteArray>("licenceHash");
		QTest::addColumn<QString>("sample");
		QTest::newRow("telugu") << QString("telugu") << QString("Noto Sans Telugu")
			<< QByteArray("df7ffbe81287eee9b1314d70ed697cf4753a012e18f2e22ee7c461ed0f2c42e1")
			<< QByteArray("481c72a8f1b4f645a7e6b10326be41b2da2c15cb470ff48a07fab773eed00102")
			<< QString::fromUtf8("క్షి శ్రీ తెలుగు కీ క్రై కౌ క్\u200dషి క్\u200cషి 123 (ABC)");
		QTest::newRow("arabic") << QString("arabic") << QString("Noto Naskh Arabic")
			<< QByteArray("c9a039ce48a477243c1eb7d561b13de115cfd651d8a83fa42e2f4d63c2e11b00")
			<< QByteArray("a7a5a25eb188bf1cd96982030d53e23c33485c69b1044a562254226857ee13af")
			<< QString::fromUtf8("السَّلَامُ عَلَيْكُمْ لا لَا ب\u200cب ب\u200dب 123 (ABC) ١٢٣");
	}
	void proofs()
	{
		QFETCH(QString, directory); QFETCH(QString, family);
		QFETCH(QByteArray, fontHash); QFETCH(QByteArray, licenceHash); QFETCH(QString, sample);
		using namespace EpubExport;
		const auto root = qEnvironmentVariable("APSCRIBE_EPUB_SCRIPT_FONT_DIR");
		const auto output = qEnvironmentVariable("APSCRIBE_EPUB_SCRIPT_OUTPUT");
		QVERIFY(QDir::isAbsolutePath(root) && QDir::isAbsolutePath(output));
		const auto fontPath = QDir(root).filePath(directory + "/" + QString(family).remove(' ') + "-Regular.ttf");
		const auto licence = read(QDir(root).filePath(directory + "/OFL.txt"));
		const auto bytes = read(fontPath);
		QCOMPARE(hash(bytes), fontHash); QCOMPARE(hash(licence), licenceHash);
		FT_Library ft = nullptr; QCOMPARE(FT_Init_FreeType(&ft), 0);
		FT_Face face = nullptr;
		const auto opened = FT_New_Memory_Face(ft, reinterpret_cast<const FT_Byte*>(bytes.constData()), bytes.size(), 0, &face);
		bool tables = opened == 0 && face;
		bool coverage = tables;
		if (tables) {
			for (const auto tag : {FT_MAKE_TAG('G','S','U','B'), FT_MAKE_TAG('G','P','O','S')}) {
				FT_ULong length = 0;
				tables &= FT_Load_Sfnt_Table(face, tag, 0, nullptr, &length) == 0 && length > 0;
			}
			for (const auto scalar : sample.toUcs4())
				if (scalar != 0x200c && scalar != 0x200d && !QChar::isSpace(scalar))
					coverage &= FT_Get_Char_Index(face, scalar) != 0;
		}
		if (face) FT_Done_Face(face);
		FT_Done_FreeType(ft);
		QVERIFY2(tables, "Pinned font must carry GSUB and GPOS; presence is not a shaping pass.");
		QVERIFY2(coverage, "Every visible sample scalar must have a glyph; controls are sequence tests.");
		const auto loaded = readFont(fontPath, family, false, false, true);
		QVERIFY2(loaded.ready(), qPrintable(loaded.detail));
		Book book;
		book.identifier = "urn:uuid:" + QUuid::createUuid().toString(QUuid::WithoutBraces);
		book.title = "Apscribe Script QA " + directory + " " + book.identifier.right(8);
		book.language = directory == "telugu" ? "te" : "ar";
		book.preserveTextAppearance = true;
		book.fonts = {*loaded.font};
		book.blocks.append({BlockKind::Heading, book.title, 1});
		InlineRun run {InlineKind::Plain, sample};
		run.appearance.family = family; run.appearance.size = 24;
		Block paragraph {BlockKind::Paragraph, sample}; paragraph.runs = {run};
		paragraph.direction = directory == "telugu" ? TextDirection::Ltr : TextDirection::Rtl;
		paragraph.alignment = directory == "telugu" ? TextAlignment::Left : TextAlignment::Right;
		book.blocks.append(paragraph);
		InlineRun call {InlineKind::Plain, "1"}; call.noteTarget = "script-note";
		Block reference {BlockKind::Paragraph, "1"}; reference.runs = {call};
		book.blocks.append(reference);
		NoteParagraph note; note.text = sample; note.direction = paragraph.direction; note.alignment = paragraph.alignment;
		TableRun noteRun {InlineKind::Plain, sample}; noteRun.appearance = run.appearance;
		note.runs = {noteRun}; book.notes = {{"script-note", "1", false, {note}}};
		book.blocks.append({BlockKind::Heading, "Font licence", 1});
		book.blocks.append({BlockKind::Paragraph, QString::fromUtf8(licence)});
		QTemporaryDir generated(QDir(output).filePath("script-XXXXXX")); QVERIFY(generated.isValid());
		generated.setAutoRemove(false);
		const auto destination = QDir(generated.path()).filePath(directory + ".epub");
		const auto result = writeBook(book, destination); QVERIFY2(result.exported(), qPrintable(result.detail));
		UnZip zip; QCOMPARE(zip.openArchive(destination), UnZip::Ok);
		QCOMPARE(entry(zip, "OEBPS/fonts/font-1.ttf"), bytes);
		const auto chapter = entry(zip, "OEBPS/chapter.xhtml");
		QVERIFY(chapter.contains(sample.toUtf8()));
		QVERIFY(chapter.contains(directory == "telugu" ? "dir=\"ltr\"" : "dir=\"rtl\""));
		QVERIFY(chapter.contains("epub:type=\"noteref\""));
		QVERIFY(chapter.contains("epub:type=\"footnote\""));
		QString allText;
		for (const auto& name : zip.fileList()) if (name.endsWith(".xhtml")) {
			QXmlStreamReader xml(entry(zip, name));
			while (!xml.atEnd()) if (xml.readNext() == QXmlStreamReader::Characters) allText += xml.text();
			QVERIFY(!xml.hasError());
		}
		QVERIFY(allText.contains(QString::fromUtf8(licence)));
		zip.closeArchive();
		const auto packaged = read(destination);
		QCOMPARE(writeBook(book, destination).status, Status::OutputExists);
		QCOMPARE(read(destination), packaged); QCOMPARE(read(fontPath), bytes);
		QFile receipt(destination + ".json"); QVERIFY(receipt.open(QIODevice::WriteOnly | QIODevice::NewOnly));
		const auto json = QJsonDocument(QJsonObject {{"title",book.title},{"identifier",book.identifier},{"language",book.language},
			{"sample",sample},{"fontSha256",QString::fromLatin1(fontHash)},{"licenceSha256",QString::fromLatin1(licenceHash)},
			{"packageSha256",QString::fromLatin1(hash(packaged))},{"scope","Packaging/control preservation only; reader, native adapter and specialist/screen-reader acceptance separate."}}).toJson();
		QCOMPARE(receipt.write(json), json.size());
		qInfo().noquote() << "SCRIPT_READER_PROOF" << destination << book.title;
	}
};
QTEST_APPLESS_MAIN(EpubScriptReaderTests)
#include "epubscriptreadertests.moc"
