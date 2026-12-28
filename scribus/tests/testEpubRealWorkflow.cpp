/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
// Explicit external, licensed fixtures only. Fonts are registered in this
// isolated test process, never installed in macOS/Windows/Linux or preferences.
#include "testEpubRealWorkflow.h"
#include <QtTest>
#include <QApplication>
#include <QBuffer>
#include <QCheckBox>
#include <QComboBox>
#include <QCryptographicHash>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLineEdit>
#include <QListWidget>
#include <QLocale>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QPushButton>
#include <QScopeGuard>
#include <QSaveFile>
#include <QtEndian>
#include <QTemporaryDir>
#include <QTextBrowser>
#include <QTextBlock>
#include <QTextFragment>
#include <QTimer>
#include <QUuid>
#include <QXmlStreamReader>
#include <algorithm>
#include "commonstrings.h"
#include "appmodes.h"
#include "epubdocument.h"
#include "ui/epubfontpanel.h"
#include "pageitem.h"
#include "pageitem_table.h"
#include "pageitem_textframe.h"
#include "scpage.h"
#include "undomanager.h"
#include "filewatcher.h"
#include "pageitem_noteframe.h"
#include "prefsmanager.h"
#include "scfonts.h"
#include "scribus.h"
#include "scribuscore.h"
#include "scribusdoc.h"
#include "scribuswin.h"
#include "scribusview.h"
#include "selection.h"
#include "textnote.h"
#include "text/textlayoutpainter.h"
#include "third_party/zip/unzip.h"

namespace {
QByteArray read(const QString& path) { QFile f(path); return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray(); }
QByteArray digest(const QByteArray& bytes) { return QCryptographicHash::hash(bytes, QCryptographicHash::Sha256).toHex(); }
QByteArray entry(UnZip& zip, const QString& name) {
	QByteArray bytes; QBuffer b(&bytes);
	return b.open(QIODevice::WriteOnly) && zip.extractFile(name, &b) == UnZip::Ok ? bytes : QByteArray();
}
QByteArray snapshot(ScribusDoc* doc) {
	QByteArray bytes;
	const auto append = [&](PageItem* item) {
		bytes += item->itemName().toUtf8() + '|' + QByteArray::number(item->xPos(), 'g', 17) + '|' +
			QByteArray::number(item->yPos(), 'g', 17) + '|' + QByteArray::number(item->width(), 'g', 17) + '|' + QByteArray::number(item->height(), 'g', 17);
		if (item->isTextFrame()) bytes += item->getItemTextSaxed(0, item->itemText.length()).toUtf8();
		if (item->isTable()) for (int r = 0; r < item->asTable()->rows(); ++r) for (int c = 0; c < item->asTable()->columns(); ++c) {
			auto* f = item->asTable()->cellAt(r, c).textFrame(); bytes += f->getItemTextSaxed(0, f->itemText.length()).toUtf8();
		}
	};
	for (auto* item : *doc->Items) append(item);
	for (auto* item : doc->FrameItems) append(item);
	return bytes;
}
}

void TestEpubRealWorkflow::workflow_data()
{
	QTest::addColumn<QString>("format");
	QTest::newRow("native-ttf-gui") << QStringLiteral("ttf");
	QTest::newRow("native-otf-gui") << QStringLiteral("otf");
	QTest::newRow("native-mixed-gui") << QStringLiteral("mixed");
	if (!qEnvironmentVariable("APSCRIBE_EPUB_SCRIPT_FONT_DIR").isEmpty()) {
		QTest::newRow("native-telugu-gui") << QStringLiteral("telugu");
		QTest::newRow("native-arabic-gui") << QStringLiteral("arabic");
	}
}

void TestEpubRealWorkflow::workflow()
{
	QFETCH(QString, format);
	using namespace EpubExport;
	const bool telugu = format == "telugu", arabic = format == "arabic", script = telugu || arabic;
	const QString root = script ? QDir(qEnvironmentVariable("APSCRIBE_EPUB_SCRIPT_FONT_DIR")).filePath(format) : qEnvironmentVariable("APSCRIBE_EPUB_REAL_FONT_DIR");
	const QString output = qEnvironmentVariable("APSCRIBE_EPUB_REAL_WORKFLOW_OUTPUT");
	QVERIFY(QDir::isAbsolutePath(root) && QDir::isAbsolutePath(output));
	const auto licence = read(QDir(root).filePath(script ? "OFL.txt" : "LICENSE.md"));
	QCOMPARE(digest(licence), QByteArray(telugu ? "481c72a8f1b4f645a7e6b10326be41b2da2c15cb470ff48a07fab773eed00102" : arabic ? "a7a5a25eb188bf1cd96982030d53e23c33485c69b1044a562254226857ee13af" : "c21d7293d87b6d7ab1d0229a2f55b77f33a7613a6a4e66f6693d68d7d8d09464"));
	QTemporaryDir retained(QDir(output).filePath(format + "-XXXXXX")); QVERIFY(retained.isValid()); retained.setAutoRemove(false);
	auto* window = ScCore->primaryMainWindow(); QVERIFY(window);
	QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
	auto* doc = window->doFileNew(595, 842, 20, 20, 20, 20, 0, 1, false, 0, 0, 0, 0, 1, QSizeF(), true); QVERIFY(doc);
	const auto close = qScopeGuard([&]() { if (window->HaveDoc) { window->doc->setModified(false); window->slotFileClose(); } });
	QVERIFY(QTest::qWaitFor([&]() { auto* active = window->mdiArea->activeSubWindow(); return active && active->widget() == window->ActWin; }, 2000));
	auto& fonts = PrefsManager::instance().appPrefs.fontPrefs.AvailFonts;
	fonts.addScalableFonts(script ? root : QDir(root).filePath("TTF"));
	const QString family = telugu ? "Noto Sans Telugu" : arabic ? "Noto Naskh Arabic" : "Source Serif 4";
	const QString sample = QString::fromUtf8(telugu ? "క్షి శ్రీ తెలుగు కీ క్రై కౌ క్\u200dషి క్\u200cషి 123 (ABC)" : arabic ? "السَّلَامُ عَلَيْكُمْ لا لَا ب\u200cب ب\u200dب 123 (ABC) ١٢٣" : "AV office café — Ελληνικά Русский 0123456789");
	const QStringList styles = script ? QStringList{"Regular"} : QStringList{"Regular", "Bold", "It", "BoldIt"};
	const int faceCount = styles.size();
	QVector<ScFace> native;
	QVector<QString> paths;
	QVector<QByteArray> nativeBytes;
	Book metadata {"urn:uuid:" + QUuid::createUuid().toString(QUuid::WithoutBraces), "Real Font Workflow " + format + " " + retained.path().section('/', -1), telugu ? "te" : arabic ? "ar" : "en"};
	metadata.preserveTextAppearance = true;
	for (int i = 0; i < faceCount; ++i) {
		const auto source = QDir(root).filePath(script ? QString(family).remove(' ') + "-Regular.ttf" : "TTF/SourceSerif4-" + styles[i] + ".ttf");
		if (script) QCOMPARE(digest(read(source)), QByteArray(telugu ? "df7ffbe81287eee9b1314d70ed697cf4753a012e18f2e22ee7c461ed0f2c42e1" : "c9a039ce48a477243c1eb7d561b13de115cfd651d8a83fa42e2f4d63c2e11b00"));
		ScFace face;
		for (auto it = fonts.cbegin(); it != fonts.cend(); ++it)
			if (QFileInfo(it.value().fontFilePath()).canonicalFilePath() == QFileInfo(source).canonicalFilePath()) { face = it.value(); break; }
		QVERIFY(!face.isNone()); QCOMPARE(face.family(), family);
		QCOMPARE(face.isBold(), i == 1 || i == 3); QCOMPARE(face.isItalic(), i >= 2);
		native.append(face); nativeBytes.append(read(source));
		const bool otf = format == "otf" || (format == "mixed" && (i % 2));
		paths.append(script ? source : QDir(root).filePath(QString("%1/SourceSerif4-%2.%3").arg(otf ? "OTF" : "TTF", styles[i], otf ? "otf" : "ttf")));
		const auto loaded = readFont(paths.last(), family, face.isBold(), face.isItalic(), true); QVERIFY2(loaded.ready(), qPrintable(loaded.detail));
		metadata.fonts.append(*loaded.font);
	}
	const auto paragraph = [&](int face) {
		ParagraphStyle style; style.setLineSpacingMode(ParagraphStyle::AutomaticLineSpacing);
		style.setDirection(arabic ? ParagraphStyle::RTL : ParagraphStyle::LTR);
		style.charStyle().setFont(native[face]); style.charStyle().setFontSize(140); return style;
	};
	QVERIFY(doc->itemAdd(PageItem::TextFrame, PageItem::Rectangle, 40, 40, 480, 400, 0, CommonStrings::None, CommonStrings::None) >= 0);
	auto* story = doc->Items->last(); story->setItemName("Real-font story"); story->itemText.setDefaultStyle(paragraph(0));
	for (int i = 0; i < faceCount; ++i) {
		const int start = story->itemText.length(); const auto text = styles[i] + ": " + sample;
		story->itemText.insertChars(start, text + SpecialChars::PARSEP); story->itemText.setStyle(start, paragraph(i));
		story->itemText.applyCharStyle(start, text.size(), paragraph(i).charStyle());
	}
	QVERIFY(doc->itemAdd(PageItem::Table, PageItem::Unspecified, 40, 460, 480, 160, 0, CommonStrings::None, CommonStrings::None) >= 0);
	auto* table = doc->Items->last()->asTable(); if (faceCount > 1) table->insertRows(1, faceCount-1); table->resize(440, 160); table->adjustFrameToTable();
	for (int i = 0; i < faceCount; ++i) {
		table->cellAt(i, 0).setText(styles[i] + ": " + sample); auto* f = table->cellAt(i, 0).textFrame();
		f->itemText.setDefaultStyle(paragraph(i)); f->itemText.setStyle(0, paragraph(i)); f->itemText.applyCharStyle(0, f->itemText.length(), paragraph(i).charStyle());
	}
	table->setItemName("Real-font table"); table->isEmbedded = true; const int id = doc->addToInlineFrames(table); doc->Items->removeOne(table);
	story->itemText.insertObject(story->itemText.length(), id); story->itemText.insertChars(story->itemText.length(), QString(SpecialChars::PARSEP));
	const int callPosition = story->itemText.length(); story->itemText.insertChars(callPosition, QStringLiteral("Native note "));
	doc->setUsesMarksAndNotes(true);
	NotesStyle ns; ns.setName("Real-font notes"); ns.setAutoWeldNotesFrames(false); ns.setAutoRemoveEmptyNotesFrames(false); ns.setAutoNotesHeight(false); ns.setAutoNotesWidth(false);
	auto* savedStyle = doc->newNotesStyle(ns); QVERIFY(savedStyle);
	auto* note = doc->newNote(savedStyle); note->setNum(1); auto* mark = doc->newMark();
	MarkData data; data.itemPtr = story; data.itemName = story->itemName(); data.notePtr = note;
	mark->setValues("Real font note", story->OwnPage, MARKNoteMasterType, data); mark->setString("1"); note->setMasterMark(mark);
	story->itemText.insertMark(mark, story->itemText.length());
	story->itemText.insertChars(story->itemText.length(), QStringLiteral(" after note"));
	auto* noteFrame = doc->createNoteFrame(story->asTextFrame(), savedStyle); story->asTextFrame()->setNoteFrame(noteFrame);
	// Synthetic source/note/notice boxes overlap. Do not let their default
	// wrap push the note call out of its materialized native frame.
	noteFrame->setTextFlowMode(PageItem::TextFlowDisabled);
	noteFrame->updateNotes({note}, true); noteFrame->itemText.insertChars(1, "Bold italic note: " + sample);
	noteFrame->itemText.setStyle(1, paragraph(faceCount-1)); noteFrame->itemText.applyCharStyle(1, noteFrame->itemText.length()-1, paragraph(faceCount-1).charStyle());
	note->setSaxedText(noteFrame->getItemTextSaxed(1, noteFrame->itemText.length()-1));
	QVERIFY(doc->itemAdd(PageItem::TextFrame, PageItem::Rectangle, 40, 660, 480, 100, 0, CommonStrings::None, CommonStrings::None) >= 0);
	auto* notice = doc->Items->last(); notice->setItemName("Full font licence"); notice->itemText.setDefaultStyle(paragraph(0));
	QString noticeText = QString::fromUtf8(licence); noticeText.replace(QLatin1Char('\n'), SpecialChars::LINEBREAK);
	notice->itemText.insertChars(0, noticeText); notice->itemText.setStyle(0, paragraph(0)); notice->itemText.applyCharStyle(0, notice->itemText.length(), paragraph(0).charStyle());
	notice->setTextFlowMode(PageItem::TextFlowDisabled);
	QVERIFY(EpubDocument::assignMixedSavedOrder(*doc, {story, notice}));
	story->asTextFrame()->layout();
	QVERIFY2(story->lastInFrame() >= callPosition, qPrintable(QString("Last laid-out position %1; note prefix %2; table height %3").arg(story->lastInFrame()).arg(callPosition).arg(table->height())));
	QCoreApplication::processEvents();
	doc->setModified(false);
	const auto baseline = snapshot(doc);
	auto report = EpubDocument::preflightMixedSavedOrder(*doc, metadata); QVERIFY2(report.ready(), qPrintable(report.extraction.detail));
	QCOMPARE(usedFontFaces(report.extraction.book).size(), faceCount);
	for (const auto& issue : report.issues) QVERIFY2(issue.code != "font-missing-glyphs" && issue.code != "font-reader-fallback", qPrintable(issue.detail));
	// Actual missing-character and missing-face fallback remain explicit warnings;
	// wrong/restricted/unconfirmed face payloads remain blocking, never substitutions.
	const QChar missingCharacter(telugu ? 0x0627 : 0x0c15);
	const int end = notice->itemText.length(); notice->itemText.insertChars(end, QString(missingCharacter));
	const auto missing = EpubDocument::preflightMixedSavedOrder(*doc, metadata);
	QVERIFY(missing.ready()); QVERIFY(std::any_of(missing.issues.cbegin(), missing.issues.cend(), [](const auto& i) { return i.code == "font-missing-glyphs"; }));
	const auto located = std::find_if(missing.issues.cbegin(), missing.issues.cend(), [](const auto& i) { return i.code == "font-missing-glyphs"; });
	QVERIFY(located != missing.issues.cend()); QCOMPARE(located->location.item.data(), notice); QCOMPARE(located->location.textPosition, end); QVERIFY(located->location.storyWide);
	notice->itemText.removeChars(end, 1);
	for (int kind = 0; kind < 2; ++kind)
	{
		auto* target = kind == 0 ? table->cellAt(0, 0).textFrame() : noteFrame;
		const int position = target->itemText.length(); target->itemText.insertChars(position, QString(missingCharacter));
		const auto issueReport = EpubDocument::preflightMixedSavedOrder(*doc, metadata); QVERIFY(issueReport.ready());
		const auto found = std::find_if(issueReport.issues.cbegin(), issueReport.issues.cend(), [](const auto& i) { return i.code == "font-missing-glyphs"; });
		QVERIFY(found != issueReport.issues.cend()); QCOMPARE(found->location.item.data(), kind == 0 ? static_cast<PageItem*>(table) : static_cast<PageItem*>(noteFrame));
		QCOMPARE(found->location.textPosition, kind == 0 ? -1 : position);
		target->itemText.removeChars(position, 1);
	}
	auto fallback = metadata; fallback.fonts.removeLast();
	const auto absent = EpubDocument::preflightMixedSavedOrder(*doc, fallback); QVERIFY(absent.ready());
	QVERIFY(std::any_of(absent.issues.cbegin(), absent.issues.cend(), [&](const auto& i) { return i.code == (faceCount > 1 ? "font-reader-fallback" : "text-appearance"); }));
	auto wrong = metadata; wrong.fonts[0].bold = true; QVERIFY(!EpubDocument::preflightMixedSavedOrder(*doc, wrong).ready());
	doc->setModified(false); QCOMPARE(snapshot(doc), baseline);
	if (format == "ttf") {
		// Exercise the actual guarded report action, not just locator metadata.
		notice->itemText.insertChars(end, QString(missingCharacter)); doc->setModified(false);
		const auto withGap = snapshot(doc);
		bool navigated = false; QTimer navigate, escape; navigate.setSingleShot(true); escape.setSingleShot(true);
		connect(&navigate, &QTimer::timeout, [&]() {
			auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget()); QVERIFY(dialog);
			const auto cancel = qScopeGuard([&]() { if (dialog->isVisible()) dialog->reject(); });
			dialog->findChild<QCheckBox*>("epubPreserveTextAppearance")->setChecked(true);
			auto* choice = dialog->findChild<QComboBox*>("epubFontFace");
			choice->setCurrentIndex(choice->findData(family + QChar::Null + "00"));
			dialog->findChild<QLineEdit*>("epubFontPath")->setText(paths[0]);
			dialog->findChild<QCheckBox*>("epubFontLicence")->setChecked(true);
			dialog->findChild<QPushButton*>("epubFontAdd")->click();
			auto* report = dialog->findChild<QTextBrowser*>("epubPreflightReport"); QUrl destination;
			for (auto block = report->document()->begin(); block.isValid(); block = block.next())
				if (block.text().contains("[font-missing-glyphs]"))
					for (auto fragment = block.begin(); !fragment.atEnd(); ++fragment)
						if (fragment.fragment().charFormat().isAnchor()) destination = QUrl(fragment.fragment().charFormat().anchorHref());
			QVERIFY(!destination.isEmpty());
			navigated = QMetaObject::invokeMethod(report, "anchorClicked", Qt::DirectConnection, Q_ARG(QUrl, destination));
		});
		connect(&escape, &QTimer::timeout, []() { if (auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget())) d->reject(); });
		navigate.start(100); escape.start(6000); window->SaveAsEpub(); escape.stop();
		QVERIFY(navigated); QCOMPARE(doc->m_Selection->itemAt(0), notice); QCOMPARE(notice->itemText.cursorPosition(), end);
		QCOMPARE(snapshot(doc), withGap); QVERIFY(!doc->isModified());
		window->view->requestMode(modeNormal); notice->itemText.removeChars(end, 1); doc->setModified(false);
		QCOMPARE(snapshot(doc), baseline);
	}
	const auto destination = QDir(retained.path()).filePath("gui.epub");
	bool inspected = false; QTimer trigger, timeout; trigger.setSingleShot(true); timeout.setSingleShot(true);
	connect(&trigger, &QTimer::timeout, [&]() {
		auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!dialog || dialog->objectName() != "epubExportDialog") return;
		const auto reject = qScopeGuard([&]() { if (dialog->isVisible()) dialog->reject(); });
		dialog->findChild<QLineEdit*>("epubOutputPath")->setText(destination);
		dialog->findChild<QLineEdit*>("epubTitle")->setText(metadata.title);
		dialog->findChild<QLineEdit*>("epubIdentifier")->setText(metadata.identifier);
		dialog->findChild<QLineEdit*>("epubLanguage")->setText(metadata.language);
		dialog->findChild<QCheckBox*>("epubPreserveTextAppearance")->setChecked(true);
		auto* choice = dialog->findChild<QComboBox*>("epubFontFace");
		QVERIFY2(choice->count() == faceCount, qPrintable(dialog->findChild<QTextBrowser*>("epubPreflightReport")->toPlainText()));
		for (int i = 0; i < faceCount; ++i) {
			const auto key = family + QChar::Null + QString::number(native[i].isBold()) + QString::number(native[i].isItalic());
			const int index = choice->findData(key); QVERIFY(index >= 0); choice->setCurrentIndex(index);
			dialog->findChild<QLineEdit*>("epubFontPath")->setText(paths[i]);
			dialog->findChild<QCheckBox*>("epubFontLicence")->setChecked(true); dialog->findChild<QPushButton*>("epubFontAdd")->click();
			QCOMPARE(dialog->findChild<QListWidget*>("epubSelectedFonts")->count(), i+1);
		}
		const auto checks = dialog->findChild<QTextBrowser*>("epubPreflightReport")->toPlainText();
		QVERIFY(!checks.contains("[font-missing-glyphs]") && !checks.contains("[font-reader-fallback]"));
		QVERIFY(dialog->findChild<QPushButton*>("epubExportButton")->isEnabled()); inspected = true; dialog->accept();
	});
	connect(&timeout, &QTimer::timeout, []() { if (auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget())) d->reject(); });
	trigger.start(100); timeout.start(12000); window->SaveAsEpub(); QVERIFY(inspected); timeout.stop();
	QVERIFY(QFileInfo::exists(destination)); QCOMPARE(snapshot(doc), baseline); QVERIFY(!doc->isModified());
	for (auto* receipt : window->findChildren<QDialog*>("epubExportResultDialog")) receipt->close();
	UnZip zip; QCOMPARE(zip.openArchive(destination), UnZip::Ok);
	QStringList embedded;
	for (const auto& name : zip.fileList()) if (name.startsWith("OEBPS/fonts/")) embedded.append(name);
	QCOMPARE(embedded.size(), faceCount);
	for (const auto& font : metadata.fonts) {
		int matches = 0; for (const auto& name : embedded) matches += entry(zip, name) == font.data; QCOMPARE(matches, 1);
	}
	const auto css = entry(zip, "OEBPS/styles.css"); QCOMPARE(css.count("@font-face"), faceCount);
	if (!script) QVERIFY(css.contains("font-weight: 700; font-style: italic;")); QVERIFY(css.contains("font-weight: 400; font-style: normal;"));
	const auto opf = entry(zip, "OEBPS/content.opf"); QVERIFY(opf.contains("specified-fonts")); QVERIFY(!opf.contains(root.toUtf8()));
	QVERIFY(!zip.fileList().contains("META-INF/encryption.xml"));
	QString allText; for (const auto& name : zip.fileList()) if (name.endsWith(".xhtml")) {
		QXmlStreamReader xml(entry(zip, name)); while (!xml.atEnd()) {
			const auto token = xml.readNext();
			if (token == QXmlStreamReader::Characters) allText += xml.text();
			else if (token == QXmlStreamReader::StartElement && xml.name() == QLatin1String("br")) allText += QLatin1Char('\n');
		}
		QVERIFY(!xml.hasError());
	}
	QVERIFY(allText.contains(QString::fromUtf8(licence))); QVERIFY(allText.contains(sample)); zip.closeArchive();
	const auto saved = read(destination); QCOMPARE(writeBook(report.extraction.book, destination).status, Status::OutputExists); QCOMPARE(read(destination), saved);
	const auto sla = QDir(retained.path()).filePath("native.sla"); QVERIFY(window->DoFileSave(sla)); doc->setModified(false);
	QVERIFY(window->slotFileClose()); QVERIFY(window->loadDoc(sla)); doc = window->doc; doc->setModified(false);
	report = EpubDocument::preflightMixedSavedOrder(*doc, metadata); QVERIFY2(report.ready(), qPrintable(report.extraction.detail));
	QCOMPARE(usedFontFaces(report.extraction.book).size(), faceCount); const auto reopenedBaseline = snapshot(doc);
	QVERIFY(writeBook(report.extraction.book, QDir(retained.path()).filePath("reopened.epub")).exported());
	QCOMPARE(snapshot(doc), reopenedBaseline); QVERIFY(!doc->isModified());
	for (int i = 0; i < faceCount; ++i) QCOMPARE(read(native[i].fontFilePath()), nativeBytes[i]);
	for (int i = 0; i < faceCount; ++i) QCOMPARE(read(paths[i]), metadata.fonts[i].data);
	qInfo().noquote() << "REAL_FONT_WORKFLOW_PROOF" << retained.path();
}
void TestEpubRealWorkflow::fixedTabs_data()
{
	QTest::addColumn<bool>("otf"); QTest::addColumn<int>("scope"); QTest::addColumn<int>("mode");
	for (bool otf : {false, true}) for (int scope = 0; scope < 4; ++scope) for (int mode = 0; mode < 10; ++mode)
		QTest::newRow(qPrintable(QStringLiteral("tabs-%1-scope%2-mode%3").arg(otf ? "otf" : "ttf").arg(scope).arg(mode))) << otf << scope << mode;
}

void TestEpubRealWorkflow::fixedAllCaps_data()
{ fixedCaps_data(false); }
void TestEpubRealWorkflow::fixedSmallCaps_data()
{ fixedCaps_data(true); }
void TestEpubRealWorkflow::fixedAllCaps()
{ fixedCaps(false); }
void TestEpubRealWorkflow::fixedSmallCaps()
{ fixedCaps(true); }

void TestEpubRealWorkflow::fixedCaps_data(bool small)
{
	QTest::addColumn<bool>("otf"); QTest::addColumn<int>("scope"); QTest::addColumn<int>("mode");
	for (bool otf : {false,true}) for (int scope=0;scope<4;++scope) for (int mode=0;mode<(small?9:8);++mode)
		QTest::newRow(qPrintable(QStringLiteral("%1-%2-scope%3-mode%4").arg(small?"smallcaps":"allcaps").arg(otf?"otf":"ttf").arg(scope).arg(mode))) << otf << scope << mode;
}

void TestEpubRealWorkflow::fixedCaps(bool small)
{
	QFETCH(bool,otf); QFETCH(int,scope); QFETCH(int,mode);
	auto* window=ScCore->primaryMainWindow(); QVERIFY(window);
	auto& fonts=PrefsManager::instance().appPrefs.fontPrefs.AvailFonts;
	const auto path=QDir(qEnvironmentVariable("APSCRIBE_EPUB_REAL_FONT_DIR")).filePath(otf?"OTF/SourceSerif4-Regular.otf":"TTF/SourceSerif4-Regular.ttf");
	const auto face=fonts.loadScalableFont(path); QVERIFY(!face.isNone()); QVERIFY(face.usable());
	const bool had=fonts.contains(face.scName()); const auto previous=fonts.value(face.scName()); fonts.insert(face.scName(),face);
	const auto restore=qScopeGuard([&]{if(had)fonts.insert(face.scName(),previous);else fonts.remove(face.scName());});
	auto* doc=window->doFileNew(595,842,20,20,20,20,0,1,false,0,0,0,0,1,QSizeF(),true); QVERIFY(doc);
	const auto close=qScopeGuard([&]{if(window->HaveDoc){window->doc->setMasterPageMode(false);window->doc->setCurrentPage(window->doc->DocPages[0]);window->doc->setModified(false);window->slotFileClose();}});
	QTemporaryDir temp; QVERIFY(temp.isValid()); doc->HasCMS=false;
	const int ratio=mode==1?60:mode==6?90:75;
	if(small)doc->typographicPrefs().valueSmallCaps=ratio;
	QVERIFY(doc->addPage(1,doc->MasterPages[0]->pageName())); doc->reformPages();
	const bool master=scope>=2,table=scope%2;
	QString text="Mini identity: Mixed Case 123. Original text stays selectable. Another line verifies the native widths and casing.";
	if(mode==3)text=QStringLiteral("\u00c9lan caf\u00e9: d\u00e9j\u00e0 No\u00ebl. Une autre ligne conserve le texte original et les lettres accentu\u00e9es dans le document.");
	if(mode==4)text=QStringLiteral("\u03b1\u03b2\u03b3 \u03b4\u03b5\u03b6 \u03b7\u03b8\u03b9 \u03ba\u03bb\u03bc \u03bd\u03be\u03bf \u03c0\u03c1\u03c2 \u03c3\u03c4\u03c5 \u03c6\u03c7\u03c8 \u03c9. Greek original letters and final sigma remain selectable across native lines.");
	if(mode==5)text=QStringLiteral("\u0451\u0436\u0438\u043a \u043c\u0438\u0440 \u0431\u0443\u043a\u0432\u044b \u0442\u0435\u043a\u0441\u0442. Cyrillic original letters and the diaeresis remain selectable across the native lines.");
	if(mode==6)text=QStringLiteral("\u0131\u015f\u0131k mini \u0130zmir: \u00e7i\u011f \u00f6rnek. Turkish dotted and dotless letters keep original Unicode while their native uppercase appearance is retained.");
	const QString language=mode==2||mode==6?"tr":mode==3?"fr":mode==4?"el":mode==5?"ru":mode==7?QString():QStringLiteral("en");
	const QString bookLanguage=mode==7?QLocale().bcp47Name():QStringLiteral("en");
	const int split=mode==1?text.indexOf("Original"):text.size();
	ParagraphStyle paragraph; paragraph.charStyle().setFont(face); paragraph.charStyle().setFontSize(180);
	paragraph.charStyle().setLanguage(language); paragraph.charStyle().setFeatures({small?CharStyle::SMALLCAPS:CharStyle::ALLCAPS});
	if(small&&mode==8)paragraph.charStyle().setFeatures({CharStyle::ALLCAPS,CharStyle::SMALLCAPS});
	paragraph.charStyle().setFontFeatures("-liga,+kern"); paragraph.setLineSpacingMode(ParagraphStyle::FixedLineSpacing); paragraph.setLineSpacing(28);
	for(int p=0;p<(master?1:2);++p){
		doc->setMasterPageMode(master);auto* page=master?doc->MasterPages[0]:doc->DocPages[p];doc->setCurrentPage(page);
		QVERIFY(doc->itemAdd(table?PageItem::Table:PageItem::TextFrame,table?PageItem::Unspecified:PageItem::Rectangle,page->xOffset()+40,page->yOffset()+80,480,270,0,CommonStrings::None,CommonStrings::None)>=0);
		auto* source=doc->Items->last();source->setItemName(QStringLiteral("All caps source %1").arg(p));auto* frame=source;
		if(table){source->asTable()->resize(480,270);source->asTable()->adjustFrameToTable();if(master)source->asTable()->setMasterPage(0,page->pageName());frame=source->asTable()->cellAt(0,0).textFrame();}
		else if(master){source->OwnPage=0;source->OnMasterPage=page->pageName();}
		frame->itemText.setDefaultStyle(paragraph);frame->itemText.insertChars(0,text);frame->itemText.setStyle(0,paragraph);
		if(mode==1){CharStyle plain;plain.setFeatures({});frame->itemText.applyCharStyle(split,text.size()-split,plain);}
		if(table)source->asTable()->layout();else frame->asTextFrame()->layout();QVERIFY(!frame->frameOverflows());
	}
	doc->setMasterPageMode(false);doc->setCurrentPage(doc->DocPages[0]);if(master)for(int p=0;p<2;++p)QVERIFY(doc->applyMasterPage(doc->MasterPages[0]->pageName(),p));
	const auto sla=temp.filePath("allcaps.sla");QVERIFY(window->DoFileSave(sla));
	auto font=EpubExport::readFont(path,face.family(),face.isBold(),face.isItalic(),true);QVERIFY2(font.ready(),qPrintable(font.detail));
	struct Run{int first,last;QString display;QPointF baseline;double advance,size;bool caps;};
	struct Probe final:TextLayoutPainter{
		QVector<Run> runs;
		void drawGlyph(const GlyphCluster& g)override{
			if(g.isControlGlyphs()||g.isEmpty())return;const bool caps=g.style().effects()&(ScStyle_AllCaps|ScStyle_SmallCaps);
			if(!runs.isEmpty()&&runs.last().last+1==g.firstChar()&&runs.last().baseline.y()==y()&&runs.last().caps==caps&&runs.last().size==fontSize()*g.scaleV()){auto& r=runs.last();r.last=g.lastChar();r.display+=g.getText();r.advance=x()+g.width()-r.baseline.x();}
			else runs.append({g.firstChar(),g.lastChar(),g.getText(),{x(),y()},g.width(),fontSize()*g.scaleV(),caps});
		}
		void drawGlyphOutline(const GlyphCluster&,bool)override{}void drawRect(const QRectF&)override{}void drawLine(const QPointF&,const QPointF&)override{}void drawObject(PageItem*)override{}void drawObjectDecoration(PageItem*)override{}
	};
	for(int pass=0;pass<2;++pass){
		if(pass){doc->setModified(false);QVERIFY(window->slotFileClose());QVERIFY(window->loadDoc(sla));doc=window->doc;doc->HasCMS=false;}
		if(small)QCOMPARE(doc->typographicPrefs().valueSmallCaps,ratio);
		QVector<PageItem*> frames;for(auto* source:master?doc->MasterItems:doc->DocItems){if(table)source->asTable()->layout();else source->asTextFrame()->layout();frames.append(table?source->asTable()->cellAt(0,0).textFrame():source);}
		QVector<QVector<Run>> oracles;QVector<const Box*> boxes;QVector<QString> sax;
		for(auto* frame:frames){Probe probe;frame->textLayout.render(&probe);QVERIFY(probe.runs.size()>1);QVERIFY(probe.runs.first().caps);oracles.append(probe.runs);boxes.append(frame->textLayout.box());sax.append(frame->getItemTextSaxed(0,frame->itemText.length()));frame->itemText.select(0,4);frame->itemText.setCursorPosition(1);}
		const auto* undo=UndoManager::instance()->getLastUndo();const auto used=doc->usedFonts();const auto watches=ScCore->fileWatcher->files();const int total=doc->TotalItems;doc->setModified(false);
		for(auto* frame:frames){QCOMPARE(frame->itemText.selectionLength(),4);QCOMPARE(frame->itemText.cursorPosition(),1);}
		EpubExport::FixedLayoutBook metadata;metadata.identifier=(small?QStringLiteral("urn:apscribe:fixed-smallcaps:"):QStringLiteral("urn:apscribe:fixed-allcaps:"))+QString::fromLatin1(QTest::currentDataTag());metadata.title=(small?QStringLiteral("Native small caps "):QStringLiteral("Native all caps "))+QString::fromLatin1(QTest::currentDataTag());metadata.language=bookLanguage;metadata.spread=EpubExport::FixedSpread::None;metadata.fonts.append(*font.font);
		const auto proofTag=qEnvironmentVariable("APSCRIBE_EPUB_CAPS_PROOF_TAG");if(!proofTag.isEmpty()){metadata.identifier+=QLatin1Char(':')+proofTag;metadata.title+=QStringLiteral(" — ")+proofTag;}
		const auto result=EpubDocument::extractFixedLayout(*doc,metadata);QStringList errors;for(const auto& issue:result.issues)if(issue.severity==EpubDocument::PreflightSeverity::Error)errors.append(issue.detail);QVERIFY2(result.ready(),qPrintable(errors.join('\n')));QCOMPARE(result.book.pages.size(),2);
		for(int p=0;p<2;++p){QVector<const EpubExport::FixedText*> actual;for(const auto& element:result.book.pages[p].elements)if(const auto* t=std::get_if<EpubExport::FixedText>(&element.content))actual.append(t);
			const auto& expected=oracles[master?0:p];QCOMPARE(actual.size(),expected.size());QString exported;
			for(int n=0;n<actual.size();++n){const auto& t=*actual[n];const auto& oracle=expected[n];exported+=t.text;QCOMPARE(t.text,text.mid(oracle.first,oracle.last-oracle.first+1));QCOMPARE(t.appearance.allCaps,oracle.caps);QCOMPARE(t.language,language);QCOMPARE(oracle.display,oracle.caps?QLocale(t.language.isEmpty()?bookLanguage:t.language).toUpper(t.text):t.text);QVERIFY(QLineF(t.baseline,oracle.baseline).length()<1e-7);QVERIFY(std::abs(t.advance-oracle.advance)<1e-7);QVERIFY(std::abs(t.appearance.size-oracle.size)<1e-7);QCOMPARE(t.fontFeatures,(QMap<QString,quint32>{{"kern",1},{"liga",0}}));}
			QCOMPARE(exported,text);
			QHash<double,int> lineGroups;
			for(const auto* run:actual){const bool continuous=small&&std::any_of(expected.cbegin(),expected.cend(),[&](const auto& part){return part.caps&&part.baseline.y()==run->baseline.y();});if(continuous){QVERIFY(run->continuityGroup>=0);if(lineGroups.contains(run->baseline.y()))QCOMPARE(run->continuityGroup,lineGroups.value(run->baseline.y()));else{QVERIFY(!lineGroups.values().contains(run->continuityGroup));lineGroups.insert(run->baseline.y(),run->continuityGroup);}}else QCOMPARE(run->continuityGroup,-1);}
			if(small){bool reduced=false,full=false;for(int n=0;n<actual.size();++n){const auto& t=*actual[n];QVERIFY(!t.appearance.smallCaps);const auto& oracle=expected[n];const auto original=text.mid(oracle.first,oracle.last-oracle.first+1);const bool transformed=oracle.caps&&QLocale(language.isEmpty()?bookLanguage:language).toUpper(original)!=original;QVERIFY(std::abs(t.appearance.size-(transformed?18.0*ratio/100.0:18.0))<1e-7);reduced|=transformed;full|=!transformed;}QVERIFY(reduced);QVERIFY(full);}
		}
		for(int n=0;n<frames.size();++n){auto* f=frames[n];QCOMPARE(f->textLayout.box(),boxes[n]);QCOMPARE(f->itemText.selectionLength(),4);QCOMPARE(f->itemText.cursorPosition(),1);QCOMPARE(f->getItemTextSaxed(0,f->itemText.length()),sax[n]);QVERIFY(!f->invalid);}
		QCOMPARE(UndoManager::instance()->getLastUndo(),undo);QCOMPARE(doc->usedFonts(),used);QCOMPARE(ScCore->fileWatcher->files(),watches);QCOMPARE(doc->TotalItems,total);QVERIFY(!doc->isModified());
		const auto out=temp.filePath(QStringLiteral("caps-%1.epub").arg(pass));QVERIFY(EpubExport::writeFixedLayoutBook(result.book,out).exported());const auto root=qEnvironmentVariable(small?"APSCRIBE_EPUB_FIXED_SMALLCAPS_PROOFS":"APSCRIBE_EPUB_FIXED_ALLCAPS_PROOFS");if(!root.isEmpty())QVERIFY(QFile::copy(out,QDir(root).filePath(QString::fromLatin1(QTest::currentDataTag())+QStringLiteral("-pass%1.epub").arg(pass))));
	}
}

void TestEpubRealWorkflow::fixedAllCapGuards_data()
{ fixedCapGuards_data(false); }
void TestEpubRealWorkflow::fixedSmallCapGuards_data()
{ fixedCapGuards_data(true); }
void TestEpubRealWorkflow::fixedAllCapGuards()
{ fixedCapGuards(false); }
void TestEpubRealWorkflow::fixedSmallCapGuards()
{ fixedCapGuards(true); }

void TestEpubRealWorkflow::fixedCapGuards_data(bool small)
{
	QTest::addColumn<int>("scope");QTest::addColumn<int>("fault");
	for(int scope=0;scope<4;++scope)for(int fault=0;fault<(small?13:10);++fault)QTest::newRow(qPrintable(QStringLiteral("%1-guard-scope%2-fault%3").arg(small?"smallcaps":"allcaps").arg(scope).arg(fault)))<<scope<<fault;
}

void TestEpubRealWorkflow::fixedCapGuards(bool small)
{
	QFETCH(int,scope);QFETCH(int,fault);auto* window=ScCore->primaryMainWindow();auto* doc=window->doFileNew(595,842,20,20,20,20,0,1,false,0,0,0,0,1,QSizeF(),true);QVERIFY(doc);
	const auto close=qScopeGuard([&]{window->doc->setMasterPageMode(false);window->doc->setCurrentPage(window->doc->DocPages[0]);window->doc->setModified(false);window->slotFileClose();});
	const bool master=scope>=2,table=scope%2;doc->setMasterPageMode(master);auto* page=master?doc->MasterPages[0]:doc->DocPages[0];doc->setCurrentPage(page);
	QVERIFY(doc->itemAdd(table?PageItem::Table:PageItem::TextFrame,table?PageItem::Unspecified:PageItem::Rectangle,page->xOffset()+40,page->yOffset()+80,480,270,0,CommonStrings::None,CommonStrings::None)>=0);auto* source=doc->Items->last();auto* frame=source;
	if(table){source->asTable()->resize(480,270);source->asTable()->adjustFrameToTable();if(master)source->asTable()->setMasterPage(0,page->pageName());frame=source->asTable()->cellAt(0,0).textFrame();}else if(master){source->OwnPage=0;source->OnMasterPage=page->pageName();}
	ParagraphStyle paragraph;paragraph.charStyle().setFontSize(180);paragraph.charStyle().setFeatures({fault==2?CharStyle::SHADOWED:small?CharStyle::SMALLCAPS:CharStyle::ALLCAPS});paragraph.charStyle().setLanguage(fault==3?QString():fault==7||fault==8||fault==12?QStringLiteral("el"):QStringLiteral("en"));
	QString text=fault==0?QStringLiteral("e\u0301lan sample"):fault==1?QStringLiteral("stra\u00dfe sample"):fault==4?QStringLiteral("\u0390 sample"):fault==5?QStringLiteral("\u0561 sample"):fault==6?QStringLiteral("\u2605 sample"):fault==7?QStringLiteral("\u03ac\u03b9 sample"):fault==8?QStringLiteral("\u03ae\u03c4\u03b1\u03bd sample"):fault==9?QStringLiteral("\u212b sample"):QStringLiteral("mini identity sample");
	if(fault==12)text=QStringLiteral("\u0389\u03c4\u03b1\u03bd sample");
	// ICU uppercases an isolated Greek eta with tonos to two code points, while
	// other platform casing keeps one. Both must block, each at its own guard.
	const bool eta=fault==8||fault==12,expands=eta&&QLocale(QStringLiteral("el")).toUpper(text.left(1)).size()!=1,contextual=eta&&!expands;
	frame->itemText.setDefaultStyle(paragraph);frame->itemText.insertChars(0,text);frame->itemText.setStyle(0,paragraph);
	if(table)source->asTable()->layout();else frame->asTextFrame()->layout();QVERIFY(!frame->frameOverflows());
	doc->setMasterPageMode(false);doc->setCurrentPage(doc->DocPages[0]);if(master)QVERIFY(doc->applyMasterPage(page->pageName(),0));
	if(fault==10||fault==11)doc->typographicPrefs().valueSmallCaps=fault==10?0:101;
	const auto sax=frame->getItemTextSaxed(0,frame->itemText.length());const auto* box=frame->textLayout.box();frame->itemText.select(0,3);frame->itemText.setCursorPosition(1);const auto* undo=UndoManager::instance()->getLastUndo();doc->setModified(false);
	EpubExport::FixedLayoutBook metadata;metadata.identifier="urn:apscribe:allcaps-guard";metadata.title="Guarded all caps";metadata.language=QLocale().toUpper("i")==QStringLiteral("I")?"tr":"en";metadata.allowReaderFonts=true;
	const auto result=EpubDocument::extractFixedLayout(*doc,metadata);QVERIFY(!result.ready());
	QVERIFY(std::any_of(result.issues.cbegin(),result.issues.cend(),[source,fault,contextual,expands](const auto& issue){return issue.code=="fixed-text-unsupported"&&issue.severity==EpubDocument::PreflightSeverity::Error&&issue.location.item==source&&issue.detail.contains(fault==10||fault==11?"small-caps scaling":fault==2?"font effects":fault==7||contextual?"Contextual all-caps":expands?"one-to-one":"all-caps",Qt::CaseInsensitive);}));
	QCOMPARE(frame->textLayout.box(),box);QCOMPARE(frame->itemText.selectionLength(),3);QCOMPARE(frame->itemText.cursorPosition(),1);QCOMPARE(frame->getItemTextSaxed(0,frame->itemText.length()),sax);QCOMPARE(UndoManager::instance()->getLastUndo(),undo);QVERIFY(!doc->isModified());
}

void TestEpubRealWorkflow::fixedDropCaps_data()
{
	QTest::addColumn<bool>("otf"); QTest::addColumn<int>("scope"); QTest::addColumn<int>("mode");
	for (bool otf : {false,true}) for (int scope=0;scope<4;++scope) for (int mode=0;mode<6;++mode)
		QTest::newRow(qPrintable(QStringLiteral("cap-%1-scope%2-mode%3").arg(otf?"otf":"ttf").arg(scope).arg(mode))) << otf << scope << mode;
}

void TestEpubRealWorkflow::fixedDropCaps()
{
	QFETCH(bool,otf); QFETCH(int,scope); QFETCH(int,mode);
	auto* window=ScCore->primaryMainWindow(); QVERIFY(window);
	auto& fonts=PrefsManager::instance().appPrefs.fontPrefs.AvailFonts;
	const auto path=QDir(qEnvironmentVariable("APSCRIBE_EPUB_REAL_FONT_DIR")).filePath(otf?"OTF/SourceSerif4-Regular.otf":"TTF/SourceSerif4-Regular.ttf");
	const auto face=fonts.loadScalableFont(path); QVERIFY(!face.isNone()); QVERIFY(face.usable());
	const bool had=fonts.contains(face.scName()); const auto previous=fonts.value(face.scName()); fonts.insert(face.scName(),face);
	const auto restore=qScopeGuard([&]{if(had)fonts.insert(face.scName(),previous);else fonts.remove(face.scName());});
	auto* doc=window->doFileNew(595,842,20,20,20,20,0,1,false,0,0,0,0,1,QSizeF(),true); QVERIFY(doc);
	const auto close=qScopeGuard([&]{if(window->HaveDoc){window->doc->setMasterPageMode(false);window->doc->setCurrentPage(window->doc->DocPages[0]);window->doc->setModified(false);window->slotFileClose();}});
	QTemporaryDir temp; QVERIFY(temp.isValid()); doc->HasCMS=false;
	QVERIFY(doc->addPage(1,doc->MasterPages[0]->pageName())); doc->reformPages();
	const bool master=scope>=2,table=scope%2;
	const auto text=QString(QStringLiteral("A\u00c9\u03a9\u0416AA").at(mode))+QStringLiteral(" chapter begins with selectable text. The enlarged initial keeps its own width while following lines flow around the reserved paragraph band. More words verify that the following lines return to the normal left margin after the initial ends.");
	ParagraphStyle paragraph; paragraph.charStyle().setFont(face); paragraph.charStyle().setFontSize(140);
	paragraph.setLineSpacingMode(ParagraphStyle::FixedLineSpacing); paragraph.setLineSpacing(20); paragraph.setHasDropCap(true); paragraph.setDropCapLines(mode==0?2:mode==2?4:3); paragraph.setParEffectOffset(mode==0?0:mode==1?8:mode==2?15:4);
	if(mode==4)paragraph.setParEffectOffset(-8);
	if(mode==5){paragraph.setParEffectOffset(-4);paragraph.setLeftMargin(18);paragraph.setFirstIndent(-6);paragraph.setParEffectIndent(true);}
	if(mode==3){CharStyle cap;cap.setName("Authored initial");cap.setFont(face);cap.setFontSize(180);cap.setTracking(200);StyleSet<CharStyle> styles;styles.create(cap);doc->redefineCharStyles(styles,false);paragraph.setPeCharStyleName(cap.name());}
	for(int p=0;p<(master?1:2);++p){
		doc->setMasterPageMode(master);auto* page=master?doc->MasterPages[0]:doc->DocPages[p];doc->setCurrentPage(page);
		QVERIFY(doc->itemAdd(table?PageItem::Table:PageItem::TextFrame,table?PageItem::Unspecified:PageItem::Rectangle,page->xOffset()+40,page->yOffset()+80,480,270,0,CommonStrings::None,CommonStrings::None)>=0);
		auto* source=doc->Items->last();source->setItemName(QStringLiteral("Drop cap source %1").arg(p));auto* frame=source;
		if(table){source->asTable()->resize(480,270);source->asTable()->adjustFrameToTable();if(master)source->asTable()->setMasterPage(0,page->pageName());frame=source->asTable()->cellAt(0,0).textFrame();}
		else if(master){source->OwnPage=0;source->OnMasterPage=page->pageName();}
		frame->itemText.setDefaultStyle(paragraph);frame->itemText.insertChars(0,text);frame->itemText.setStyle(0,paragraph);
		if(table)source->asTable()->layout();else frame->asTextFrame()->layout();QVERIFY(!frame->frameOverflows());
	}
	doc->setMasterPageMode(false);doc->setCurrentPage(doc->DocPages[0]);if(master)for(int p=0;p<2;++p)QVERIFY(doc->applyMasterPage(doc->MasterPages[0]->pageName(),p));
	const auto sla=temp.filePath("caps.sla");QVERIFY(window->DoFileSave(sla));
	auto font=EpubExport::readFont(path,face.family(),face.isBold(),face.isItalic(),true);QVERIFY2(font.ready(),qPrintable(font.detail));
	struct Run{int first,last;QString text;QPointF baseline;double advance,size,reserved;bool cap;};
	struct Probe final:TextLayoutPainter{
		QVector<Run> runs;
		void drawGlyph(const GlyphCluster& g)override{
			if(g.isControlGlyphs()||g.isEmpty())return;const bool cap=g.hasFlag(ScLayout_DropCap);
			QPointF point(x(),y());double advance=g.width();
			if(cap){const auto& glyph=g.glyphs().first();point+=QPointF(glyph.xoffset,glyph.yoffset);advance=g.style().font().glyphWidth(glyph.glyph,fontSize())*g.scaleH();}
			runs.append({g.firstChar(),g.lastChar(),g.getText(),point,advance,fontSize()*g.scaleV(),g.width(),cap});
		}
		void drawGlyphOutline(const GlyphCluster&,bool)override{}void drawRect(const QRectF&)override{}void drawLine(const QPointF&,const QPointF&)override{}void drawObject(PageItem*)override{}void drawObjectDecoration(PageItem*)override{}
	};
	for(int pass=0;pass<2;++pass){
		if(pass){doc->setModified(false);QVERIFY(window->slotFileClose());QVERIFY(window->loadDoc(sla));doc=window->doc;doc->HasCMS=false;}
		QVector<PageItem*> frames;for(auto* source:master?doc->MasterItems:doc->DocItems){if(table)source->asTable()->layout();else source->asTextFrame()->layout();frames.append(table?source->asTable()->cellAt(0,0).textFrame():source);}
		QVector<QVector<Run>> oracles;QVector<const Box*> boxes;QVector<QString> sax;
		for(auto* frame:frames){if(mode==3){QCOMPARE(frame->itemText.paragraphStyle(0).peCharStyleName(),QStringLiteral("Authored initial"));QCOMPARE(frame->itemText.charStyle(0).tracking(),200);QCOMPARE(frame->itemText.charStyle(0).fontSize(),180);}Probe probe;frame->textLayout.render(&probe);std::stable_sort(probe.runs.begin(),probe.runs.end(),[](const auto& a,const auto& b){return a.first<b.first;});
			QVector<Run> runs;for(const auto& part:probe.runs){if(!runs.isEmpty()&&!part.cap&&!runs.last().cap&&runs.last().last+1==part.first&&runs.last().baseline.y()==part.baseline.y()&&runs.last().size==part.size){auto& last=runs.last();last.text+=part.text;last.advance=part.baseline.x()+part.advance-last.baseline.x();last.last=part.last;}else runs.append(part);}
			QVERIFY(runs.size()>3);QVERIFY(runs.first().cap);QCOMPARE(runs.first().text,text.left(1));QVERIFY(runs.first().size>14);if(mode>0&&mode<4)QVERIFY(runs.first().reserved-runs.first().advance>1);if(mode>=4)QVERIFY(runs.first().reserved-runs.first().advance< -1);
			if(mode>=4){QCOMPARE(frame->itemText.paragraphStyle(0).parEffectOffset(),mode==4?-8.0:-4.0);if(mode==5){QCOMPARE(frame->itemText.paragraphStyle(0).leftMargin(),18.0);QCOMPARE(frame->itemText.paragraphStyle(0).firstIndent(),-6.0);QVERIFY(frame->itemText.paragraphStyle(0).parEffectIndent());}}
			oracles.append(runs);boxes.append(frame->textLayout.box());sax.append(frame->getItemTextSaxed(0,frame->itemText.length()));frame->itemText.select(0,4);frame->itemText.setCursorPosition(1);
		}
		const auto* undo=UndoManager::instance()->getLastUndo();const auto used=doc->usedFonts();const auto watches=ScCore->fileWatcher->files();const int total=doc->TotalItems;doc->setModified(false);
		for(auto* frame:frames){QCOMPARE(frame->itemText.selectionLength(),4);QCOMPARE(frame->itemText.cursorPosition(),1);}
		EpubExport::FixedLayoutBook metadata;metadata.identifier="urn:apscribe:fixed-cap:"+QString::fromLatin1(QTest::currentDataTag());metadata.title="Native drop caps "+QString::fromLatin1(QTest::currentDataTag());metadata.language="en";metadata.spread=EpubExport::FixedSpread::None;metadata.fonts.append(*font.font);
		const auto result=EpubDocument::extractFixedLayout(*doc,metadata);QStringList errors;for(const auto& issue:result.issues)if(issue.severity==EpubDocument::PreflightSeverity::Error)errors.append(issue.detail);QVERIFY2(result.ready(),qPrintable(errors.join('\n')));QCOMPARE(result.book.pages.size(),2);
		for(int p=0;p<2;++p){QVector<const EpubExport::FixedText*> actual;for(const auto& element:result.book.pages[p].elements)if(const auto* t=std::get_if<EpubExport::FixedText>(&element.content))actual.append(t);
			const auto& expected=oracles[master?0:p];QCOMPARE(actual.size(),expected.size());QString exported;
			for(int n=0;n<actual.size();++n){const auto& t=*actual[n];const auto& oracle=expected[n];exported+=t.text;QCOMPARE(t.text,oracle.text);QVERIFY(QLineF(t.baseline,oracle.baseline).length()<1e-7);QVERIFY(std::abs(t.advance-oracle.advance)<1e-7);QVERIFY(std::abs(t.appearance.size-oracle.size)<1e-7);if(oracle.cap)QCOMPARE(t.appearance.tracking,0);}
			QCOMPARE(exported,text);
		}
		for(int n=0;n<frames.size();++n){auto* f=frames[n];QCOMPARE(f->textLayout.box(),boxes[n]);QCOMPARE(f->itemText.selectionLength(),4);QCOMPARE(f->itemText.cursorPosition(),1);QCOMPARE(f->getItemTextSaxed(0,f->itemText.length()),sax[n]);QVERIFY(!f->invalid);}
		QCOMPARE(UndoManager::instance()->getLastUndo(),undo);QCOMPARE(doc->usedFonts(),used);QCOMPARE(ScCore->fileWatcher->files(),watches);QCOMPARE(doc->TotalItems,total);QVERIFY(!doc->isModified());
		const auto out=temp.filePath(QStringLiteral("cap-%1.epub").arg(pass));QVERIFY(EpubExport::writeFixedLayoutBook(result.book,out).exported());const auto root=qEnvironmentVariable("APSCRIBE_EPUB_FIXED_CAP_PROOFS");if(!root.isEmpty())QVERIFY(QFile::copy(out,QDir(root).filePath(QString::fromLatin1(QTest::currentDataTag())+QStringLiteral("-pass%1.epub").arg(pass))));
	}
}

void TestEpubRealWorkflow::fixedDropCapGuards_data()
{
	QTest::addColumn<int>("scope");QTest::addColumn<int>("fault");
	for(int scope=0;scope<4;++scope)for(int fault=0;fault<10;++fault)QTest::newRow(qPrintable(QStringLiteral("cap-guard-scope%1-fault%2").arg(scope).arg(fault)))<<scope<<fault;
}

void TestEpubRealWorkflow::fixedDropCapGuards()
{
	QFETCH(int,scope);QFETCH(int,fault);auto* window=ScCore->primaryMainWindow();auto* doc=window->doFileNew(595,842,20,20,20,20,0,1,false,0,0,0,0,1,QSizeF(),true);QVERIFY(doc);
	const auto close=qScopeGuard([&]{window->doc->setMasterPageMode(false);window->doc->setCurrentPage(window->doc->DocPages[0]);window->doc->setModified(false);window->slotFileClose();});
	const bool master=scope>=2,table=scope%2;doc->setMasterPageMode(master);auto* page=master?doc->MasterPages[0]:doc->DocPages[0];doc->setCurrentPage(page);
	QVERIFY(doc->itemAdd(table?PageItem::Table:PageItem::TextFrame,table?PageItem::Unspecified:PageItem::Rectangle,page->xOffset()+40,page->yOffset()+80,480,270,0,CommonStrings::None,CommonStrings::None)>=0);auto* source=doc->Items->last();auto* frame=source;
	if(table){source->asTable()->resize(480,270);source->asTable()->adjustFrameToTable();if(master)source->asTable()->setMasterPage(0,page->pageName());frame=source->asTable()->cellAt(0,0).textFrame();}else if(master){source->OwnPage=0;source->OnMasterPage=page->pageName();}
	ParagraphStyle paragraph;paragraph.charStyle().setFontSize(140);paragraph.setHasDropCap(true);paragraph.setDropCapLines(3);paragraph.setParEffectOffset(4);
	QString text="A selectable paragraph for guarded drop caps and its following lines of text.";
	if(fault==5)text=QStringLiteral("A\u0301")+text.mid(1);if(fault==6)text.prepend('(');if(fault==7)text.prepend(' ');
	frame->itemText.setDefaultStyle(paragraph);frame->itemText.insertChars(0,text);frame->itemText.setStyle(0,paragraph);
	if(fault==8){CharStyle hidden;hidden.setFillColor(CommonStrings::None);frame->itemText.applyCharStyle(0,1,hidden);}
	if(table)source->asTable()->layout();else frame->asTextFrame()->layout();QVERIFY(!frame->frameOverflows());
	doc->setMasterPageMode(false);doc->setCurrentPage(doc->DocPages[0]);if(master)QVERIFY(doc->applyMasterPage(page->pageName(),0));
	if(fault==0)paragraph.setDirection(ParagraphStyle::RTL);if(fault==1)paragraph.setDropCapLines(1);if(fault==2)paragraph.setDropCapLines(11);if(fault==3)paragraph.setParEffectOffset(-1001);if(fault==4)paragraph.setParEffectOffset(std::numeric_limits<double>::quiet_NaN());if(fault==9)paragraph.setParEffectOffset(1001);
	// Deliberately inconsistent cache: malformed style metadata must be rejected
	// before reading/relaying out its native boxes, even if validity is stale.
	if(fault<5||fault==9){frame->itemText.setStyle(0,paragraph);frame->invalid=false;}
	const auto sax=frame->getItemTextSaxed(0,frame->itemText.length());const auto* box=frame->textLayout.box();frame->itemText.select(0,3);frame->itemText.setCursorPosition(1);const auto* undo=UndoManager::instance()->getLastUndo();doc->setModified(false);
	QCOMPARE(frame->itemText.selectionLength(),3);QCOMPARE(frame->itemText.cursorPosition(),1);
	EpubExport::FixedLayoutBook metadata;metadata.identifier="urn:apscribe:cap-guard";metadata.title="Guarded drop caps";metadata.language="en";metadata.allowReaderFonts=true;
	const auto result=EpubDocument::extractFixedLayout(*doc,metadata);QVERIFY(!result.ready());
	QVERIFY(std::any_of(result.issues.cbegin(),result.issues.cend(),[source](const auto& issue){return issue.severity==EpubDocument::PreflightSeverity::Error&&issue.location.item==source&&issue.detail.contains("drop cap",Qt::CaseInsensitive);}));
	QCOMPARE(frame->textLayout.box(),box);QCOMPARE(frame->itemText.selectionLength(),3);QCOMPARE(frame->itemText.cursorPosition(),1);QCOMPARE(frame->getItemTextSaxed(0,frame->itemText.length()),sax);QCOMPARE(UndoManager::instance()->getLastUndo(),undo);QVERIFY(!doc->isModified());
}

void TestEpubRealWorkflow::fixedLineSpacing_data()
{
	QTest::addColumn<int>("alignment"); QTest::addColumn<int>("variant");
	const QStringList alignments {"left","right","centred","justified","forced"};
	const QStringList variants {"plain","tracking","word-tracking","glyph-scale","glyph-extension","double-spaces","rtl"};
	for (int alignment=0;alignment<alignments.size();++alignment) for (int variant=0;variant<variants.size();++variant)
		QTest::newRow(qPrintable(alignments[alignment]+"-"+variants[variant])) << alignment << variant;
}

void TestEpubRealWorkflow::fixedLineSpacing()
{
	QFETCH(int,alignment); QFETCH(int,variant);
	auto* window=ScCore->primaryMainWindow(); QVERIFY(window);
	auto& fonts=PrefsManager::instance().appPrefs.fontPrefs.AvailFonts;
	const auto face=fonts.loadScalableFont(QDir(qEnvironmentVariable("APSCRIBE_EPUB_REAL_FONT_DIR")).filePath("TTF/SourceSerif4-Regular.ttf")); QVERIFY(face.usable());
	const bool had=fonts.contains(face.scName()); const auto previous=fonts.value(face.scName()); fonts.insert(face.scName(),face);
	const auto restore=qScopeGuard([&]{if(had)fonts.insert(face.scName(),previous);else fonts.remove(face.scName());});
	auto* doc=window->doFileNew(595,842,20,20,20,20,0,1,false,0,0,0,0,1,QSizeF(),true); QVERIFY(doc);
	const auto close=qScopeGuard([&]{window->doc->setModified(false);window->slotFileClose();});
	auto* page=doc->DocPages[0];
	QVERIFY(doc->itemAdd(PageItem::TextFrame,PageItem::Rectangle,page->xOffset()+40,page->yOffset()+60,190,500,0,CommonStrings::None,CommonStrings::None)>=0);
	auto* frame=doc->Items->last()->asTextFrame();
	QString text=QStringLiteral("The quick brown fox jumps over a lazy dog in the old garden and then it runs home to its den by a wide river.");
	if(variant==5)text.replace(QStringLiteral(" "),QStringLiteral("  "));
	ParagraphStyle paragraph; paragraph.charStyle().setFont(face); paragraph.charStyle().setFontSize(160); paragraph.charStyle().setLanguage("en");
	paragraph.setAlignment(QVector<ParagraphStyle::AlignmentType>{ParagraphStyle::LeftAligned,ParagraphStyle::RightAligned,ParagraphStyle::Centered,ParagraphStyle::Justified,ParagraphStyle::Extended}[alignment]);
	if(variant==1)paragraph.charStyle().setTracking(40);
	if(variant==2)paragraph.charStyle().setWordTracking(1.5);
	if(variant==3)paragraph.charStyle().setScaleH(800);
	if(variant==4){paragraph.setMinGlyphExtension(0.95);paragraph.setMaxGlyphExtension(1.05);}
	if(variant==6){paragraph.setDirection(ParagraphStyle::RTL);text.chop(1);} // A final stop would be a separate bidi run.
	frame->itemText.setDefaultStyle(paragraph); frame->itemText.insertChars(0,text); frame->itemText.setStyle(0,paragraph); frame->layout(); QVERIFY(!frame->frameOverflows());

	// Predict what a reader does with a declared SVG length: it lays the run
	// out with the font's own advances, letter-spacing and word-spacing, then
	// stretches everything by one factor. That factor must be the horizontal
	// scale native layout gave the letters, whatever happened to the spaces.
	struct Line { QString text; double letters {0}, scale {0}, right {0}, left {1e9}; int characters {0}; };
	struct Probe final : TextLayoutPainter
	{
		const PageItem* frame; QMap<int,Line> lines;
		void drawGlyph(const GlyphCluster& gc) override
		{
			if (gc.isEmpty() || gc.isControlGlyphs()) return;
			auto& line=lines[frame->textLayout.startOfLine(gc.firstChar())];
			line.text+=gc.getText(); line.characters+=gc.getText().size();
			if (gc.getText().trimmed().isEmpty()) return;
			for (const auto& glyph : gc.glyphs()) line.letters+=glyph.xadvance;
			line.scale=gc.scaleH(); line.left=std::min(line.left,x()); line.right=std::max(line.right,x()+gc.width());
		}
		void drawGlyphOutline(const GlyphCluster&,bool) override {}
		void drawRect(const QRectF&) override {}
		void drawLine(const QPointF&,const QPointF&) override {}
		void drawObject(PageItem*) override {}
		void drawObjectDecoration(PageItem*) override {}
	} probe;
	probe.frame=frame; frame->textLayout.render(&probe); QVERIFY(probe.lines.size()>3);

	EpubExport::FixedLayoutBook metadata; metadata.identifier="urn:apscribe:fixed-line-spacing"; metadata.title=QString::fromLatin1(QTest::currentDataTag()); metadata.language="en"; metadata.allowReaderFonts=true;
	const auto result=EpubDocument::extractFixedLayout(*doc,metadata); QVERIFY(result.ready());
	QVector<const EpubExport::FixedText*> runs; QString exported;
	for (const auto& element : result.book.pages[0].elements) if (const auto* run=std::get_if<EpubExport::FixedText>(&element.content)) { runs.append(run); exported+=run->text; }
	QCOMPARE(exported,text); QCOMPARE(runs.size(),probe.lines.size());
	const double size=16, space=face.glyphWidth(face.char2CMap(QChar(' ').unicode()),size), tracking=variant==1?size*0.04:0;
	int index=0, widened=0, trailing=0;
	for (const auto& line : std::as_const(probe.lines))
	{
		const auto& run=*runs[index++]; QCOMPARE(run.text,line.text);
		const int spaces=line.text.count(QLatin1Char(' '));
		const double natural=line.letters+line.characters*tracking+spaces*(space+run.wordSpacing);
		const double factor=(run.advance+run.trailingAdvance)/natural;
		QVERIFY2(std::abs(factor/line.scale-1)<0.004,qPrintable(QStringLiteral("'%1' letters stretched %2, native %3").arg(line.text).arg(factor).arg(line.scale)));
		QVERIFY2(std::abs(run.advance-(line.right-line.left))<tracking+1e-6,qPrintable(line.text)); // Visible ink keeps its native extent.
		QCOMPARE(run.trailingAdvance>0,line.text.endsWith(QLatin1Char(' ')));
		if (run.trailingAdvance>0) ++trailing;
		if (std::abs(run.wordSpacing)>1e-3) ++widened;
	}
	QVERIFY(trailing>=2);
	if (alignment>=3 || variant==2) QVERIFY(widened>=2);
	else if (variant!=4) QCOMPARE(widened,0); // Glyph extension may fit one more word on a line.
	QTemporaryDir directory; QVERIFY(directory.isValid());
	const auto output=directory.filePath("spacing.epub"); QVERIFY(EpubExport::writeFixedLayoutBook(result.book,output).exported());
	const auto proofs=qEnvironmentVariable("APSCRIBE_EPUB_FIXED_LINE_SPACING_PROOFS");
	if(!proofs.isEmpty())QVERIFY(QFile::copy(output,QDir(proofs).filePath(QString::fromLatin1(QTest::currentDataTag())+".epub")));
}

void TestEpubRealWorkflow::fixedTabs()
{
	QFETCH(bool, otf); QFETCH(int, scope); QFETCH(int, mode);
	auto* window = ScCore->primaryMainWindow(); QVERIFY(window);
	auto& fonts = PrefsManager::instance().appPrefs.fontPrefs.AvailFonts;
	const auto path = QDir(qEnvironmentVariable("APSCRIBE_EPUB_REAL_FONT_DIR")).filePath(otf ? "OTF/SourceSerif4-Regular.otf" : "TTF/SourceSerif4-Regular.ttf");
	const auto face = fonts.loadScalableFont(path); QVERIFY(!face.isNone()); QVERIFY(face.usable());
	const bool had = fonts.contains(face.scName()); const auto previous = fonts.value(face.scName()); fonts.insert(face.scName(), face);
	const auto restore = qScopeGuard([&] { if (had) fonts.insert(face.scName(), previous); else fonts.remove(face.scName()); });
	auto* doc = window->doFileNew(595, 842, 20, 20, 20, 20, 0, 1, false, 0, 0, 0, 0, 1, QSizeF(), true); QVERIFY(doc);
	const auto close = qScopeGuard([&] { if (window->HaveDoc) { window->doc->setMasterPageMode(false); window->doc->setCurrentPage(window->doc->DocPages[0]); window->doc->setModified(false); window->slotFileClose(); } });
	QTemporaryDir temp; QVERIFY(temp.isValid()); doc->HasCMS = false;
	QVERIFY(doc->addPage(1, doc->MasterPages[0]->pageName())); doc->reformPages();
	const bool master = scope >= 2, table = scope % 2;
	const QString text = mode == 5 ? QString(QChar(9))+QChar(9)+QStringLiteral("Item")+QChar(9)+QStringLiteral("12.34") : QStringLiteral("Item")+QChar(9)+QStringLiteral("12.34")+QChar(9)+QStringLiteral("End");
	ParagraphStyle style; style.setLineSpacingMode(ParagraphStyle::AutomaticLineSpacing); style.charStyle().setFont(face); style.charStyle().setFontSize(180); style.charStyle().setFontFeatures(mode == 1 ? QStringLiteral("-liga,+kern") : QString());
	if (mode > 0 && mode < 5) { QList<ParagraphStyle::TabRecord> stops; for (int n = 0; n < 2; ++n) { ParagraphStyle::TabRecord stop; stop.tabPosition = n ? 330 : 180; stop.tabType = mode == 1 ? ParagraphStyle::LeftTab : mode == 2 ? ParagraphStyle::RightTab : mode == 3 ? ParagraphStyle::PeriodTab : ParagraphStyle::CenterTab; stops.append(stop); } style.setTabValues(stops); }
	if (mode >= 6) {
		QList<ParagraphStyle::TabRecord> stops;
		for (int n = 0; n < 2; ++n) { ParagraphStyle::TabRecord stop; stop.tabPosition = n ? 330 : 180; stop.tabType = mode == 6 ? ParagraphStyle::LeftTab : mode == 7 ? ParagraphStyle::RightTab : mode == 8 ? ParagraphStyle::PeriodTab : ParagraphStyle::CenterTab; stop.tabFillChar = QStringLiteral(".-_\u00b7").at(mode-6); stops.append(stop); }
		style.setTabValues(stops);
		if (mode == 8) { style.charStyle().setScaleH(1250); style.charStyle().setScaleV(800); style.charStyle().setBaselineOffset(100); }
		if (mode == 9) style.charStyle().setFontFeatures("-liga,+kern");
	}
	for (int p = 0; p < (master ? 1 : 2); ++p)
	{
		doc->setMasterPageMode(master); auto* page = master ? doc->MasterPages[0] : doc->DocPages[p]; doc->setCurrentPage(page);
		QVERIFY(doc->itemAdd(table ? PageItem::Table : PageItem::TextFrame, table ? PageItem::Unspecified : PageItem::Rectangle, page->xOffset()+40, page->yOffset()+80, 480, 200, 0, CommonStrings::None, CommonStrings::None) >= 0);
		auto* item = doc->Items->last(); item->setItemName(QStringLiteral("Tab source %1").arg(p)); auto* frame = item;
		if (table) { item->asTable()->resize(480, 200); item->asTable()->adjustFrameToTable(); if (master) item->asTable()->setMasterPage(0, page->pageName()); frame = item->asTable()->cellAt(0, 0).textFrame(); }
		else if (master) { item->OwnPage = 0; item->OnMasterPage = page->pageName(); }
		frame->itemText.setDefaultStyle(style); frame->itemText.insertChars(0, text); frame->itemText.setStyle(0, style); frame->itemText.applyCharStyle(0, text.size(), style.charStyle());
		if (table) item->asTable()->layout(); else frame->asTextFrame()->layout(); QVERIFY(!frame->frameOverflows());
	}
	doc->setMasterPageMode(false); doc->setCurrentPage(doc->DocPages[0]);
	if (master) for (int p = 0; p < 2; ++p) QVERIFY(doc->applyMasterPage(doc->MasterPages[0]->pageName(), p));
	const auto sla = temp.filePath("tabs.sla"); QVERIFY(window->DoFileSave(sla));
	auto loaded = EpubExport::readFont(path, face.family(), face.isBold(), face.isItalic(), true); QVERIFY2(loaded.ready(), qPrintable(loaded.detail));
	struct Run { QString text, features; QPointF baseline; double right; int last; QVector<QPointF> leaderOffsets; double leaderAdvance {0}; };
	struct Probe final : TextLayoutPainter {
		QVector<Run> runs; int glyphs = 0;
		void drawGlyph(const GlyphCluster& g) override {
			if ((g.isControlGlyphs() && g.getText() != QString(QChar(9))) || g.isEmpty()) return;
			glyphs += g.glyphs().size(); const auto f = g.style().fontFeatures();
			if (!runs.isEmpty() && g.getText() != QString(QChar(9)) && runs.last().text != QString(QChar(9)) && runs.last().features == f && runs.last().baseline.y() == y() && runs.last().last+1 == g.firstChar()) { auto& r = runs.last(); r.text += g.getText(); r.right = x()+g.width(); r.last = g.lastChar(); }
			else {
				Run run{g.getText(), f, {x(), y()}, x()+g.width(), g.lastChar(), {}, 0};
				if (g.hasFlag(ScLayout_TabLeaders)) { double pen = 0; for (const auto& mark : g.glyphs()) { run.leaderOffsets.append({pen+mark.xoffset,mark.yoffset}); pen += mark.xadvance*g.scaleH(); } run.leaderAdvance = g.style().font().glyphWidth(g.glyphs().first().glyph,fontSize())*g.scaleH(); }
				runs.append(run);
			}
		}
		void drawGlyphOutline(const GlyphCluster&, bool) override {}
		void drawRect(const QRectF&) override {} void drawLine(const QPointF&, const QPointF&) override {}
		void drawObject(PageItem*) override {} void drawObjectDecoration(PageItem*) override {}
	};
	const auto proofRoot = qEnvironmentVariable("APSCRIBE_EPUB_FIXED_TAB_PROOFS");
	for (int pass = 0; pass < 2; ++pass)
	{
		if (pass) { doc->setModified(false); QVERIFY(window->slotFileClose()); QVERIFY(window->loadDoc(sla)); doc = window->doc; doc->HasCMS = false; }
		QVector<PageItem*> frames;
		for (auto* item : master ? doc->MasterItems : doc->DocItems) { if (table) item->asTable()->layout(); else item->asTextFrame()->layout(); auto* frame = table ? item->asTable()->cellAt(0, 0).textFrame() : item; frame->itemText.select(0, 3); frame->itemText.setCursorPosition(1); frames.append(frame); }
		QVector<Probe> probes; QVector<const Box*> boxes;
		for (auto* frame : frames) { Probe probe; frame->textLayout.render(&probe); probes.append(probe); boxes.append(frame->textLayout.box()); }
		QCOMPARE(probes[0].runs.size(), 5);
		const auto* undo = UndoManager::instance()->getLastUndo(); const auto used = doc->usedFonts(); const auto watches = ScCore->fileWatcher->files(); const int total = doc->TotalItems; doc->setModified(false);
		EpubExport::FixedLayoutBook metadata; metadata.identifier = "urn:apscribe:fixed-tabs:" + QString::fromLatin1(QTest::currentDataTag()); metadata.title = "Native tab stops " + QString::fromLatin1(QTest::currentDataTag()); metadata.language = "en"; metadata.spread = EpubExport::FixedSpread::None; metadata.fonts.append(*loaded.font);
		const auto result = EpubDocument::extractFixedLayout(*doc, metadata); QStringList errors; for (const auto& issue : result.issues) if (issue.severity == EpubDocument::PreflightSeverity::Error) errors.append(issue.detail); QVERIFY2(result.ready(), qPrintable(errors.join('\n')));
		QCOMPARE(result.book.pages.size(), 2);
		for (int p = 0; p < 2; ++p)
		{
			QVector<const EpubExport::FixedText*> actual;
			for (const auto& e : result.book.pages[p].elements) if (const auto* run = std::get_if<EpubExport::FixedText>(&e.content)) actual.append(run);
			const auto& oracle = probes[master ? 0 : p].runs; QCOMPARE(actual.size(), oracle.size()); QString exported;
			for (int n = 0; n < actual.size(); ++n) {
				const auto& t = *actual[n]; exported += t.text; QCOMPARE(t.text, oracle[n].text); QCOMPARE(t.fontFeatures, (mode == 1 || mode == 9) ? (QMap<QString, quint32>{{"kern", 1}, {"liga", 0}}) : (QMap<QString, quint32>{})); QVERIFY(QLineF(t.baseline, oracle[n].baseline).length() < 1e-7); QVERIFY(std::abs(t.advance-(oracle[n].right-oracle[n].baseline.x())) < 1e-7);
				QCOMPARE(bool(t.tabLeader), !oracle[n].leaderOffsets.isEmpty());
				if (t.tabLeader) { QCOMPARE(t.text, QString(QChar(9))); QCOMPARE(t.tabLeader->character, QString(QStringLiteral(".-_\u00b7").at(mode-6))); QCOMPARE(t.tabLeader->offsets, oracle[n].leaderOffsets); QVERIFY(std::abs(t.tabLeader->glyphAdvance-oracle[n].leaderAdvance)<1e-7); }
			}
			QCOMPARE(exported, text);
		}
		for (int n = 0; n < frames.size(); ++n) { auto* f = frames[n]; QCOMPARE(f->itemText.text(0, f->itemText.length()), text); QCOMPARE(f->textLayout.box(), boxes[n]); QCOMPARE(f->itemText.selectionLength(), 3); QCOMPARE(f->itemText.cursorPosition(), 1); QVERIFY(!f->invalid); }
		QCOMPARE(UndoManager::instance()->getLastUndo(), undo); QCOMPARE(doc->usedFonts(), used); QCOMPARE(ScCore->fileWatcher->files(), watches); QCOMPARE(doc->TotalItems, total); QVERIFY(!doc->isModified());
		const auto out = temp.filePath(QStringLiteral("tabs-%1.epub").arg(pass)); QVERIFY(EpubExport::writeFixedLayoutBook(result.book, out).exported());
		if (!proofRoot.isEmpty()) QVERIFY(QFile::copy(out, QDir(proofRoot).filePath(QString::fromLatin1(QTest::currentDataTag())+QStringLiteral("-pass%1.epub").arg(pass))));
	}
}

void TestEpubRealWorkflow::fixedTabGuards_data()
{
	QTest::addColumn<int>("scope"); QTest::addColumn<int>("fault");
	for (int scope = 0; scope < 4; ++scope) for (int fault = 0; fault < 5; ++fault)
		QTest::newRow(qPrintable(QStringLiteral("tab-guard-scope%1-fault%2").arg(scope).arg(fault))) << scope << fault;
}

void TestEpubRealWorkflow::fixedTabGuards()
{
	QFETCH(int, scope); QFETCH(int, fault);
	auto* window = ScCore->primaryMainWindow(); QVERIFY(window);
	auto* doc = window->doFileNew(595, 842, 20, 20, 20, 20, 0, 1, false, 0, 0, 0, 0, 1, QSizeF(), true); QVERIFY(doc);
	const auto close = qScopeGuard([&] { window->doc->setMasterPageMode(false); window->doc->setCurrentPage(window->doc->DocPages[0]); window->doc->setModified(false); window->slotFileClose(); });
	const bool master = scope >= 2, table = scope % 2;
	doc->setMasterPageMode(master); auto* page = master ? doc->MasterPages[0] : doc->DocPages[0]; doc->setCurrentPage(page);
	QVERIFY(doc->itemAdd(table ? PageItem::Table : PageItem::TextFrame, table ? PageItem::Unspecified : PageItem::Rectangle, page->xOffset()+40, page->yOffset()+80, 480, 200, 0, CommonStrings::None, CommonStrings::None) >= 0);
	auto* source = doc->Items->last(); auto* frame = source;
	if (table) { source->asTable()->resize(480, 200); source->asTable()->adjustFrameToTable(); if (master) source->asTable()->setMasterPage(0, page->pageName()); frame = source->asTable()->cellAt(0, 0).textFrame(); }
	else if (master) { source->OwnPage = 0; source->OnMasterPage = page->pageName(); }
	ParagraphStyle style; style.charStyle().setFontSize(140); ParagraphStyle::TabRecord stop; stop.tabPosition = 180;
	if (fault != 1) stop.tabFillChar = fault >= 3 ? QLatin1Char('.') : QLatin1Char('A'); style.setTabValues({stop});
	if (fault == 3) style.setDirection(ParagraphStyle::RTL);
	const auto text = QStringLiteral("Item")+QChar(9)+QStringLiteral("12.34")+(fault == 2 ? QString(QChar(9))+QStringLiteral("End") : QString());
	frame->itemText.setDefaultStyle(style); frame->itemText.insertChars(0, text); frame->itemText.setStyle(0, style); frame->itemText.applyCharStyle(0, text.size(), style.charStyle());
	if (fault == 1 || fault == 4) { CharStyle hidden; hidden.setFillColor(CommonStrings::None); frame->itemText.applyCharStyle(4, 1, hidden); }
	if (table) source->asTable()->layout(); else frame->asTextFrame()->layout(); QVERIFY(!frame->frameOverflows());
	doc->setMasterPageMode(false); doc->setCurrentPage(doc->DocPages[0]); if (master) QVERIFY(doc->applyMasterPage(doc->MasterPages[0]->pageName(), 0));
	frame->itemText.select(0, 3); frame->itemText.setCursorPosition(1); const auto* box = frame->textLayout.box(); const auto* undo = UndoManager::instance()->getLastUndo(); doc->setModified(false);
	EpubExport::FixedLayoutBook metadata; metadata.identifier = "urn:apscribe:tab-guard"; metadata.title = "Guarded tabs"; metadata.language = "en"; metadata.allowReaderFonts = true;
	const auto result = EpubDocument::extractFixedLayout(*doc, metadata); QVERIFY(!result.ready());
	QVERIFY(std::any_of(result.issues.cbegin(), result.issues.cend(), [source, fault](const auto& issue) { return issue.code == "fixed-text-unsupported" && issue.severity == EpubDocument::PreflightSeverity::Error && issue.location.item == source && issue.detail.contains(fault == 1 || fault == 4 ? "was not painted" : "tab-leader", Qt::CaseInsensitive); }));
	QCOMPARE(frame->itemText.text(0, frame->itemText.length()), text); QCOMPARE(frame->textLayout.box(), box); QCOMPARE(frame->itemText.selectionLength(), 3); QCOMPARE(frame->itemText.cursorPosition(), 1); QCOMPARE(UndoManager::instance()->getLastUndo(), undo); QVERIFY(!doc->isModified());
}

void TestEpubRealWorkflow::fixedFontFeatures_data()
{
	QTest::addColumn<bool>("otf"); QTest::addColumn<int>("scope"); QTest::addColumn<int>("mode");
	for (bool otf : {false, true}) for (int scope = 0; scope < 4; ++scope) for (int mode = 0; mode < 4; ++mode)
		QTest::newRow(qPrintable(QStringLiteral("features-%1-scope%2-mode%3").arg(otf ? "otf" : "ttf").arg(scope).arg(mode))) << otf << scope << mode;
}

void TestEpubRealWorkflow::fixedFontFeatures()
{
	QFETCH(bool, otf); QFETCH(int, scope); QFETCH(int, mode);
	auto* window = ScCore->primaryMainWindow(); QVERIFY(window);
	auto& fonts = PrefsManager::instance().appPrefs.fontPrefs.AvailFonts;
	const auto path = QDir(qEnvironmentVariable("APSCRIBE_EPUB_REAL_FONT_DIR")).filePath(otf ? "OTF/SourceSerif4-Regular.otf" : "TTF/SourceSerif4-Regular.ttf");
	const auto face = fonts.loadScalableFont(path); QVERIFY(!face.isNone()); QVERIFY(face.usable());
	const bool had = fonts.contains(face.scName()); const auto previous = fonts.value(face.scName()); fonts.insert(face.scName(), face);
	const auto restore = qScopeGuard([&] { if (had) fonts.insert(face.scName(), previous); else fonts.remove(face.scName()); });
	auto* doc = window->doFileNew(595, 842, 20, 20, 20, 20, 0, 1, false, 0, 0, 0, 0, 1, QSizeF(), true); QVERIFY(doc);
	const auto close = qScopeGuard([&] { if (window->HaveDoc) { window->doc->setMasterPageMode(false); window->doc->setCurrentPage(window->doc->DocPages[0]); window->doc->setModified(false); window->slotFileClose(); } });
	QTemporaryDir temp; QVERIFY(temp.isValid()); doc->HasCMS = false;
	QVERIFY(doc->addPage(1, doc->MasterPages[0]->pageName())); doc->reformPages();
	const bool master = scope >= 2, table = scope % 2;
	const QString text = QStringLiteral("AV office ffi 0123456789 office");
	const QStringList settings {QStringLiteral("-liga,+kern"), QStringLiteral("+liga,-kern"), QStringLiteral("onum=1,tnum=1"), QStringLiteral("-liga")};
	const QVector<QMap<QString, quint32>> wanted {{{"kern", 1}, {"liga", 0}}, {{"kern", 0}, {"liga", 1}}, {{"onum", 1}, {"tnum", 1}}, {{"liga", 0}}};
	ParagraphStyle style; style.setLineSpacingMode(ParagraphStyle::AutomaticLineSpacing); style.charStyle().setFont(face); style.charStyle().setFontSize(180); style.charStyle().setFontFeatures(settings[mode]);
	for (int p = 0; p < (master ? 1 : 2); ++p)
	{
		doc->setMasterPageMode(master); auto* page = master ? doc->MasterPages[0] : doc->DocPages[p]; doc->setCurrentPage(page);
		QVERIFY(doc->itemAdd(table ? PageItem::Table : PageItem::TextFrame, table ? PageItem::Unspecified : PageItem::Rectangle, page->xOffset()+40, page->yOffset()+80, 480, 200, 0, CommonStrings::None, CommonStrings::None) >= 0);
		auto* item = doc->Items->last(); item->setItemName(QStringLiteral("OpenType source %1").arg(p)); auto* frame = item;
		if (table) { item->asTable()->resize(480, 200); item->asTable()->adjustFrameToTable(); if (master) item->asTable()->setMasterPage(0, page->pageName()); frame = item->asTable()->cellAt(0, 0).textFrame(); }
		else if (master) { item->OwnPage = 0; item->OnMasterPage = page->pageName(); }
		frame->itemText.setDefaultStyle(style); frame->itemText.insertChars(0, text); frame->itemText.setStyle(0, style); frame->itemText.applyCharStyle(0, text.size(), style.charStyle());
		if (mode == 3) { CharStyle second; second.setFontFeatures("+liga"); frame->itemText.applyCharStyle(14, text.size()-14, second); }
		if (table) item->asTable()->layout(); else frame->asTextFrame()->layout(); QVERIFY(!frame->frameOverflows());
	}
	doc->setMasterPageMode(false); doc->setCurrentPage(doc->DocPages[0]);
	if (master) for (int p = 0; p < 2; ++p) QVERIFY(doc->applyMasterPage(doc->MasterPages[0]->pageName(), p));
	const auto sla = temp.filePath("features.sla"); QVERIFY(window->DoFileSave(sla));
	auto loaded = EpubExport::readFont(path, face.family(), face.isBold(), face.isItalic(), true); QVERIFY2(loaded.ready(), qPrintable(loaded.detail));
	struct Run { QString text, features; QPointF baseline; double right; int last; };
	struct Probe final : TextLayoutPainter {
		QVector<Run> runs; int glyphs = 0;
		void drawGlyph(const GlyphCluster& g) override {
			if (g.isControlGlyphs() || g.isEmpty()) return;
			glyphs += g.glyphs().size(); const auto f = g.style().fontFeatures();
			if (!runs.isEmpty() && runs.last().features == f && runs.last().baseline.y() == y() && runs.last().last+1 == g.firstChar()) { auto& r = runs.last(); r.text += g.getText(); r.right = x()+g.width(); r.last = g.lastChar(); }
			else runs.append({g.getText(), f, {x(), y()}, x()+g.width(), g.lastChar()});
		}
		void drawGlyphOutline(const GlyphCluster&, bool) override {}
		void drawRect(const QRectF&) override {} void drawLine(const QPointF&, const QPointF&) override {}
		void drawObject(PageItem*) override {} void drawObjectDecoration(PageItem*) override {}
	};
	const auto proofRoot = qEnvironmentVariable("APSCRIBE_EPUB_FIXED_FEATURE_PROOFS");
	for (int pass = 0; pass < 2; ++pass)
	{
		if (pass) { doc->setModified(false); QVERIFY(window->slotFileClose()); QVERIFY(window->loadDoc(sla)); doc = window->doc; doc->HasCMS = false; }
		QVector<PageItem*> frames;
		for (auto* item : master ? doc->MasterItems : doc->DocItems) { if (table) item->asTable()->layout(); else item->asTextFrame()->layout(); auto* frame = table ? item->asTable()->cellAt(0, 0).textFrame() : item; frame->itemText.select(0, 3); frame->itemText.setCursorPosition(1); frames.append(frame); }
		QVector<Probe> probes; QVector<const Box*> boxes;
		for (auto* frame : frames) { Probe probe; frame->textLayout.render(&probe); probes.append(probe); boxes.append(frame->textLayout.box()); }
		QCOMPARE(probes[0].runs.size(), mode == 3 ? 2 : 1);
		if (mode == 0 || mode == 1) { if (mode == 1) QVERIFY(probes[0].glyphs < text.size()); else QCOMPARE(probes[0].glyphs, text.size()); }
		const auto* undo = UndoManager::instance()->getLastUndo(); const auto used = doc->usedFonts(); const auto watches = ScCore->fileWatcher->files(); const int total = doc->TotalItems; doc->setModified(false);
		EpubExport::FixedLayoutBook metadata; metadata.identifier = "urn:apscribe:fixed-features:" + QString::fromLatin1(QTest::currentDataTag()); metadata.title = "OpenType features " + QString::fromLatin1(QTest::currentDataTag()); metadata.language = "en"; metadata.spread = EpubExport::FixedSpread::None; metadata.fonts.append(*loaded.font);
		const auto result = EpubDocument::extractFixedLayout(*doc, metadata); QStringList errors; for (const auto& issue : result.issues) if (issue.severity == EpubDocument::PreflightSeverity::Error) errors.append(issue.detail); QVERIFY2(result.ready(), qPrintable(errors.join('\n')));
		QCOMPARE(result.book.pages.size(), 2);
		for (int p = 0; p < 2; ++p)
		{
			QVector<const EpubExport::FixedText*> actual;
			for (const auto& e : result.book.pages[p].elements) if (const auto* run = std::get_if<EpubExport::FixedText>(&e.content)) actual.append(run);
			const auto& oracle = probes[master ? 0 : p].runs; QCOMPARE(actual.size(), oracle.size()); QString exported;
			for (int n = 0; n < actual.size(); ++n) { const auto& t = *actual[n]; exported += t.text; QCOMPARE(t.text, oracle[n].text); QCOMPARE(t.fontFeatures, mode == 3 && n == 1 ? (QMap<QString, quint32>{{"liga", 1}}) : wanted[mode]); QVERIFY(QLineF(t.baseline, oracle[n].baseline).length() < 1e-7); QVERIFY(std::abs(t.advance-(oracle[n].right-oracle[n].baseline.x())) < 1e-7); }
			QCOMPARE(exported, text);
		}
		for (int n = 0; n < frames.size(); ++n) { auto* f = frames[n]; QCOMPARE(f->itemText.text(0, f->itemText.length()), text); QCOMPARE(f->textLayout.box(), boxes[n]); QCOMPARE(f->itemText.selectionLength(), 3); QCOMPARE(f->itemText.cursorPosition(), 1); QVERIFY(!f->invalid); }
		QCOMPARE(UndoManager::instance()->getLastUndo(), undo); QCOMPARE(doc->usedFonts(), used); QCOMPARE(ScCore->fileWatcher->files(), watches); QCOMPARE(doc->TotalItems, total); QVERIFY(!doc->isModified());
		const auto out = temp.filePath(QStringLiteral("features-%1.epub").arg(pass)); QVERIFY(EpubExport::writeFixedLayoutBook(result.book, out).exported());
		if (!proofRoot.isEmpty()) QVERIFY(QFile::copy(out, QDir(proofRoot).filePath(QString::fromLatin1(QTest::currentDataTag())+QStringLiteral("-pass%1.epub").arg(pass))));
	}
}

void TestEpubRealWorkflow::fixedFontFeatureGuards_data()
{
	QTest::addColumn<int>("fault"); for (int i = 0; i < 8; ++i) QTest::newRow(qPrintable(QStringLiteral("feature-guard%1").arg(i))) << i;
}

void TestEpubRealWorkflow::fixedFontFeatureGuards()
{
	QFETCH(int, fault); auto* window = ScCore->primaryMainWindow(); QVERIFY(window);
	auto* doc = window->doFileNew(595, 842, 20, 20, 20, 20, 0, 1, false, 0, 0, 0, 0, 1, QSizeF(), true); QVERIFY(doc);
	const auto close = qScopeGuard([&] { window->doc->setModified(false); window->slotFileClose(); });
	QVERIFY(doc->itemAdd(PageItem::TextFrame, PageItem::Rectangle, 40, 80, 480, 600, 0, CommonStrings::None, CommonStrings::None) >= 0); auto* frame = doc->Items->last();
	const QStringList bad {QStringLiteral("liga[1:3]=0"), QStringLiteral("not-a-feature"), QStringLiteral("liga=0,liga=1"), QStringLiteral("liga=65536"), QStringLiteral("liga,,kern"), QString(), QString(2049, QLatin1Char(' ')), QString()};
	QString setting = bad[fault];
	if (fault == 5) { QStringList tags; for (int i = 0; i < 33; ++i) tags.append(QStringLiteral("A%1=1").arg(i, 3, 10, QLatin1Char('0'))); setting = tags.join(','); }
	frame->itemText.insertChars(0, QString(fault == 7 ? 257 : 30, QLatin1Char('A')));
	CharStyle style; style.setFontSize(fault == 7 ? 30 : 120); style.setFontFeatures(setting); frame->itemText.applyCharStyle(0, frame->itemText.length(), style);
	if (fault == 7) for (int i = 0; i < 257; ++i) { CharStyle s; s.setFontFeatures(QStringLiteral("ss01=%1").arg(i)); frame->itemText.applyCharStyle(i, 1, s); }
	frame->asTextFrame()->layout(); QVERIFY(!frame->frameOverflows()); frame->itemText.select(0, 3); frame->itemText.setCursorPosition(1);
	const auto text = frame->itemText.text(0, frame->itemText.length()); const auto* box = frame->textLayout.box(); const auto* undo = UndoManager::instance()->getLastUndo(); doc->setModified(false);
	EpubExport::FixedLayoutBook metadata; metadata.identifier = "urn:apscribe:feature-guards"; metadata.title = "Features guarded"; metadata.language = "en"; metadata.allowReaderFonts = true;
	const auto result = EpubDocument::extractFixedLayout(*doc, metadata); QVERIFY(!result.ready());
	QVERIFY(std::any_of(result.issues.cbegin(), result.issues.cend(), [frame](const auto& issue) { return issue.code == "fixed-text-unsupported" && issue.location.item == frame && issue.detail.contains("OpenType"); }));
	QCOMPARE(frame->itemText.text(0, frame->itemText.length()), text); QCOMPARE(frame->textLayout.box(), box); QCOMPARE(frame->itemText.selectionLength(), 3); QCOMPARE(frame->itemText.cursorPosition(), 1); QCOMPARE(UndoManager::instance()->getLastUndo(), undo); QVERIFY(!doc->isModified());
}

void TestEpubRealWorkflow::fixedFontIdentity_data()
{
	QTest::addColumn<bool>("otf");QTest::addColumn<int>("style");QTest::addColumn<int>("scope");
	for(bool otf:{false,true})for(int style=0;style<4;++style)for(int scope=0;scope<4;++scope)
		QTest::newRow(qPrintable(QStringLiteral("native%1-style%2-scope%3").arg(otf?"otf":"ttf").arg(style).arg(scope)))<<otf<<style<<scope;
}

void TestEpubRealWorkflow::fixedFontIdentity()
{
	QFETCH(bool,otf);QFETCH(int,style);QFETCH(int,scope);
	auto* window=ScCore->primaryMainWindow();QVERIFY(window);auto& fonts=PrefsManager::instance().appPrefs.fontPrefs.AvailFonts;
	const QString root=qEnvironmentVariable("APSCRIBE_EPUB_REAL_FONT_DIR");QVERIFY(QDir(root).exists());
	const QStringList styles{"Regular","Bold","It","BoldIt"};const QString fontPath=QDir(root).filePath(QStringLiteral("%1/SourceSerif4-%2.%3").arg(otf?"OTF":"TTF",styles[style],otf?"otf":"ttf"));
	const ScFace face=fonts.loadScalableFont(fontPath);QVERIFY(!face.isNone());QVERIFY(face.usable());QCOMPARE(face.family(),QString("Source Serif 4"));QCOMPARE(face.isBold(),style==1||style==3);QCOMPARE(face.isItalic(),style>=2);
	const bool had=fonts.contains(face.scName());const auto original=fonts.value(face.scName());fonts.insert(face.scName(),face);
	const auto restoreFont=qScopeGuard([&](){if(had)fonts.insert(face.scName(),original);else fonts.remove(face.scName());});
	auto* doc=window->doFileNew(595,842,20,20,20,20,0,1,false,0,0,0,0,1,QSizeF(),true);QVERIFY(doc);
	const auto close=qScopeGuard([&](){if(window->HaveDoc){window->doc->setMasterPageMode(false);window->doc->setCurrentPage(window->doc->DocPages[0]);window->doc->setModified(false);window->slotFileClose();}});
	QTemporaryDir temp;QVERIFY(temp.isValid());doc->HasCMS=false;QVERIFY(doc->addPage(1,doc->MasterPages[0]->pageName()));doc->reformPages();doc->sections().clear();doc->addSection(0,QStringLiteral("Font pages"),0,1,Type_1_2_3,1,false,true);
	const bool master=scope>=2,table=scope%2;const QString sample=QStringLiteral("Exact ")+styles[style]+QString::fromUtf8(" AV office café — Ελληνικά Русский 0123456789");
	ParagraphStyle paragraph;paragraph.setLineSpacingMode(ParagraphStyle::AutomaticLineSpacing);paragraph.charStyle().setFont(face);paragraph.charStyle().setFontSize(140);
	for(int p=0;p<(master?1:2);++p){
		doc->setMasterPageMode(master);auto* page=master?doc->MasterPages[0]:doc->DocPages[p];doc->setCurrentPage(page);
		QVERIFY(doc->itemAdd(table?PageItem::Table:PageItem::TextFrame,table?PageItem::Unspecified:PageItem::Rectangle,page->xOffset()+40,page->yOffset()+80,460,200,0,CommonStrings::None,CommonStrings::None)>=0);
		auto* item=doc->Items->last();item->setItemName(QStringLiteral("Exact font source %1").arg(p));PageItem* frame=item;
		if(table){auto* grid=item->asTable();grid->resize(460,200);grid->adjustFrameToTable();if(master)grid->setMasterPage(0,page->pageName());frame=grid->cellAt(0,0).textFrame();}
		else if(master){item->OwnPage=0;item->OnMasterPage=page->pageName();}
		frame->itemText.setDefaultStyle(paragraph);frame->itemText.insertChars(0,sample+(master?QStringLiteral(" Folio ")+SpecialChars::PAGENUMBER:QStringLiteral(" Page %1").arg(p+1)));frame->itemText.setStyle(0,paragraph);frame->itemText.applyCharStyle(0,frame->itemText.length(),paragraph.charStyle());
		if(table)item->asTable()->layout();else frame->asTextFrame()->layout();QVERIFY(!frame->frameOverflows());
	}
	doc->setMasterPageMode(false);doc->setCurrentPage(doc->DocPages[0]);if(master)for(int p=0;p<2;++p)QVERIFY(doc->applyMasterPage(doc->MasterPages[0]->pageName(),p));
	const auto sla=temp.filePath("font-identity.sla");QVERIFY(window->DoFileSave(sla));const auto font=EpubExport::readFont(fontPath,face.family(),face.isBold(),face.isItalic(),true);QVERIFY2(font.ready(),qPrintable(font.detail));
	const auto proofs=qEnvironmentVariable("APSCRIBE_EPUB_FIXED_FONT_PROOFS");
	for(int pass=0;pass<2;++pass){
		if(pass){doc->setModified(false);QVERIFY(window->slotFileClose());QVERIFY(window->loadDoc(sla));doc=window->doc;doc->HasCMS=false;}
		QVector<PageItem*> frames;const auto& items=master?doc->MasterItems:doc->DocItems;
		for(auto* item:items){auto* f=table?item->asTable()->cellAt(0,0).textFrame():item;if(table)item->asTable()->layout();else f->asTextFrame()->layout();f->itemText.select(0,3);f->itemText.setCursorPosition(1);frames.append(f);}
		struct State{PageItem* item;QString text;const Box* box;bool invalid;int cursor,selection;};QVector<State> states;
		for(auto* f:frames)states.append({f,f->itemText.text(0,f->itemText.length()),f->textLayout.box(),f->invalid,f->itemText.cursorPosition(),f->itemText.selectionLength()});
		const auto* undo=UndoManager::instance()->getLastUndo();const bool undoEnabled=UndoManager::undoEnabled();const auto used=doc->usedFonts();const auto watches=ScCore->fileWatcher->files();const int total=doc->TotalItems;doc->setModified(false);
		EpubExport::FixedLayoutBook metadata;metadata.identifier="urn:apscribe:exact-native-font:"+QString::fromLatin1(QTest::currentDataTag());metadata.title="Exact Native Font "+QString::fromLatin1(QTest::currentDataTag());metadata.language="en";metadata.fonts.append(*font.font);metadata.spread=EpubExport::FixedSpread::None;
		const auto result=EpubDocument::extractFixedLayout(*doc,metadata);QStringList errors;for(const auto& i:result.issues)if(i.severity==EpubDocument::PreflightSeverity::Error)errors.append(i.code+": "+i.detail);QVERIFY2(result.ready(),qPrintable(errors.join('\n')));QCOMPARE(result.book.pages.size(),2);QCOMPARE(result.book.fonts.size(),1);QCOMPARE(result.book.fonts[0].data,read(fontPath));
		for(int p=0;p<2;++p){QString text;for(const auto& e:result.book.pages[p].elements)if(const auto* t=std::get_if<EpubExport::FixedText>(&e.content)){text+=t->text;QCOMPARE(t->appearance.family,face.family());QCOMPARE(t->appearance.bold,face.isBold());QCOMPARE(t->appearance.italic,face.isItalic());}QCOMPARE(text,sample+(master?QStringLiteral(" Folio %1").arg(p+1):QStringLiteral(" Page %1").arg(p+1)));}
		QVERIFY(std::none_of(result.issues.cbegin(),result.issues.cend(),[](const auto& issue){return issue.code=="fixed-font-substitution";}));
		for(const auto& s:states){QCOMPARE(s.item->itemText.text(0,s.item->itemText.length()),s.text);QCOMPARE(s.item->textLayout.box(),s.box);QCOMPARE(s.item->invalid,s.invalid);QCOMPARE(s.item->itemText.cursorPosition(),s.cursor);QCOMPARE(s.item->itemText.selectionLength(),s.selection);}QCOMPARE(UndoManager::instance()->getLastUndo(),undo);QCOMPARE(UndoManager::undoEnabled(),undoEnabled);QCOMPARE(doc->usedFonts(),used);QCOMPARE(ScCore->fileWatcher->files(),watches);QCOMPARE(doc->TotalItems,total);QVERIFY(!doc->isModified());
		const auto output=temp.filePath(QStringLiteral("exact-%1.epub").arg(pass));QVERIFY(EpubExport::writeFixedLayoutBook(result.book,output).exported());UnZip archive;QCOMPARE(archive.openArchive(output),UnZip::Ok);QStringList fontEntries;for(const auto& name:archive.fileList())if(name.startsWith("OEBPS/fonts/"))fontEntries.append(name);QCOMPARE(fontEntries.size(),1);QCOMPARE(entry(archive,fontEntries[0]),font.font->data);archive.closeArchive();
		if(!proofs.isEmpty())QVERIFY(QFile::copy(output,QDir(proofs).filePath(QString::fromLatin1(QTest::currentDataTag())+QStringLiteral("-pass%1.epub").arg(pass))));
	}
}

void TestEpubRealWorkflow::fixedFontIdentityGuards_data()
{
	QTest::addColumn<int>("fault");for(int f=0;f<14;++f)QTest::newRow(qPrintable(QStringLiteral("font-identity-guard%1").arg(f)))<<f;
}

void TestEpubRealWorkflow::fixedFontIdentityGuards()
{
	QFETCH(int,fault);auto* window=ScCore->primaryMainWindow();auto& fonts=PrefsManager::instance().appPrefs.fontPrefs.AvailFonts;const QString root=qEnvironmentVariable("APSCRIBE_EPUB_REAL_FONT_DIR");QTemporaryDir temp;QVERIFY(temp.isValid());QString path=QDir(root).filePath("TTF/SourceSerif4-Regular.ttf");if(fault==11){const auto copy=temp.filePath("native.ttf");QVERIFY(QFile::copy(path,copy));path=copy;}const ScFace face=fonts.loadScalableFont(path);QVERIFY(!face.isNone());
	const bool had=fonts.contains(face.scName());const auto old=fonts.value(face.scName());fonts.insert(face.scName(),face);const auto restore=qScopeGuard([&](){if(had)fonts.insert(face.scName(),old);else fonts.remove(face.scName());});
	auto* doc=window->doFileNew(595,842,20,20,20,20,0,1,false,0,0,0,0,1,QSizeF(),true);QVERIFY(doc);const auto close=qScopeGuard([&](){if(window->HaveDoc){window->doc->setModified(false);window->slotFileClose();}});
	if(fault==13){doc->setMasterPageMode(true);doc->setCurrentPage(doc->MasterPages[0]);}
	QVERIFY(doc->itemAdd(fault>=12?PageItem::Table:PageItem::TextFrame,fault>=12?PageItem::Unspecified:PageItem::Rectangle,40,80,460,200,0,CommonStrings::None,CommonStrings::None)>=0);auto* source=doc->Items->last();auto* item=source;if(fault>=12){source->asTable()->resize(460,200);source->asTable()->adjustFrameToTable();if(fault==13)source->asTable()->setMasterPage(0,doc->MasterPages[0]->pageName());item=source->asTable()->cellAt(0,0).textFrame();}ParagraphStyle p;p.charStyle().setFont(face);p.charStyle().setFontSize(140);item->itemText.setDefaultStyle(p);item->itemText.insertChars(0,QStringLiteral("Repeated exact native font identity checks AV office"));item->asTextFrame()->layout();if(fault==13){doc->setMasterPageMode(false);doc->setCurrentPage(doc->DocPages[0]);QVERIFY(doc->applyMasterPage(doc->MasterPages[0]->pageName(),0));}
	EpubExport::FixedLayoutBook metadata;metadata.identifier="urn:apscribe:font-identity-guard";metadata.title="Font identity guard";metadata.language="en";
	const bool alternate=fault==1||fault==2||fault>=12;auto loaded=EpubExport::readFont(QDir(root).filePath(alternate?"OTF/SourceSerif4-Regular.otf":"TTF/SourceSerif4-Regular.ttf"),face.family(),false,false,true);QVERIFY(loaded.ready());metadata.fonts.append(*loaded.font);
	if(fault==2||fault==4||fault==6||fault>=12)metadata.allowReaderFonts=true;
	if(fault==3||fault==4){metadata.fonts[0].data[metadata.fonts[0].data.size()-1]^=1;QVERIFY(EpubExport::fontValidationError(metadata.fonts[0]).isEmpty());}
	if(fault==5||fault==6)metadata.fonts.clear();if(fault==7)metadata.fonts[0].licenceConfirmed=false;if(fault==8)metadata.fonts.append(metadata.fonts[0]);if(fault==9)for(int n=1;n<33;++n)metadata.fonts.append(metadata.fonts[0]);if(fault==10)metadata.fonts[0].data=QByteArray(32*1024*1024+1,'x');
	bool swapped=false;
	if(fault==11)
	{
		// Change only a synthetic font revision, maintaining SFNT checksums.
		// The real pinned font is untouched. Existing open native faces may
		// retain the old inode while the path now resolves to the new file.
		auto changed=metadata.fonts[0].data;
		const auto u16=[&](int n){return qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(changed.constData()+n));};
		const auto u32=[&](int n){return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(changed.constData()+n));};
		const auto put=[&](int n,quint32 value){qToBigEndian(value,reinterpret_cast<uchar*>(changed.data()+n));};
		const auto sum=[&](int offset,int length){quint32 value=0;for(int n=0;n<length;n+=4){quint32 word=0;for(int b=0;b<4;++b)word=(word<<8)|(n+b<length?quint8(changed[offset+n+b]):0);value+=word;}return value;};
		int head=-1,headEntry=-1,headLength=0;
		for(int n=0;n<u16(4);++n){const int entry=12+16*n;if(changed.mid(entry,4)=="head"){head=u32(entry+8);headLength=u32(entry+12);headEntry=entry;break;}}
		QVERIFY(head>=0&&headLength>=54);put(head+4,u32(head+4)+1);put(head+8,0);put(headEntry+4,sum(head,headLength));put(head+8,quint32(0xB1B0AFBA)-sum(0,changed.size()));
		auto alternate=metadata.fonts[0];alternate.data=changed;QVERIFY(EpubExport::fontValidationError(alternate).isEmpty());
		QSaveFile update(path);QVERIFY(update.open(QIODevice::WriteOnly));QCOMPARE(update.write(changed),qint64(changed.size()));swapped=update.commit();
		if(swapped){metadata.fonts[0]=alternate;qInfo()<<"LIVE_FONT_ATOMIC_REPLACEMENT exercised";}
		else{QCOMPARE(read(path),metadata.fonts[0].data);qInfo()<<"Native font is locked against atomic replacement on this platform; unchanged-source identity control only";}
	}

	item->itemText.select(0,4);item->itemText.setCursorPosition(1);const auto text=item->itemText.text(0,item->itemText.length());const auto* box=item->textLayout.box();const auto nativeBytes=read(path);const auto* undo=UndoManager::instance()->getLastUndo();const int total=doc->TotalItems;doc->setModified(false);
	const auto result=EpubDocument::extractFixedLayout(*doc,metadata);
	const bool accepted=fault==0||fault==2||fault==4||fault==6||fault>=12||(fault==11&&!swapped);QCOMPARE(result.ready(),accepted);
	if(fault!=9&&fault!=10)
	{
		QString diagnosticText;EpubExport::Book plan;plan.preserveTextAppearance=true;
		for(const auto& page:result.book.pages)for(const auto& element:page.elements)if(const auto* value=std::get_if<EpubExport::FixedText>(&element.content)){diagnosticText+=value->text;EpubExport::Block block;EpubExport::InlineRun run;run.text=value->text;run.appearance=value->appearance;block.runs.append(run);block.text=value->text;plan.blocks.append(block);}
		QCOMPARE(diagnosticText,text);
		EpubFontPanel panel(nullptr,true);panel.setPublication(plan,true);auto* selector=panel.findChild<QComboBox*>(QStringLiteral("epubFontFace"));QVERIFY(selector);QCOMPARE(selector->count(),1);
		if(fault==1||fault==3)
		{
			panel.findChild<QLineEdit*>(QStringLiteral("epubFontPath"))->setText(path);
			panel.findChild<QCheckBox*>(QStringLiteral("epubFontLicence"))->setChecked(true);
			auto* add=panel.findChild<QPushButton*>(QStringLiteral("epubFontAdd"));QVERIFY(add->isEnabled());add->click();QCOMPARE(panel.selectedFonts().size(),1);
			auto repaired=metadata;repaired.fonts=panel.selectedFonts();QVERIFY(EpubDocument::extractFixedLayout(*doc,repaired).ready());
		}
	}
	const auto errors=std::count_if(result.issues.cbegin(),result.issues.cend(),[](const auto& i){return i.severity==EpubDocument::PreflightSeverity::Error;});QCOMPARE(errors==0,accepted);
	if(fault==11&&swapped)QVERIFY(std::any_of(result.issues.cbegin(),result.issues.cend(),[](const auto& i){return i.code=="fixed-font-identity"&&i.detail.contains("live native shaping face differs");}));
	if(fault==1||fault==3||fault==7)QVERIFY(std::any_of(result.issues.cbegin(),result.issues.cend(),[item](const auto& i){return i.code=="fixed-font-identity"&&i.location.item==item;}));
	if(fault==2||fault==4||fault>=12)QCOMPARE(std::count_if(result.issues.cbegin(),result.issues.cend(),[source](const auto& i){return i.code=="fixed-font-substitution"&&i.location.item==source;}),1);
	QCOMPARE(item->itemText.text(0,item->itemText.length()),text);QCOMPARE(item->itemText.selectionLength(),4);QCOMPARE(item->itemText.cursorPosition(),1);QCOMPARE(item->textLayout.box(),box);QCOMPARE(doc->TotalItems,total);QCOMPARE(UndoManager::instance()->getLastUndo(),undo);QCOMPARE(read(path),nativeBytes);QVERIFY(!doc->isModified());
}
