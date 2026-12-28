/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#include "ui/epubfontpanel.h"
#include "epubfontfixture.h"
#include "third_party/zip/unzip.h"
#include <QBuffer>
#include <QTemporaryDir>
#include <QScrollArea>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextLayout>
#include <QtTest>

namespace
{
EpubExport::Book publication()
{
	EpubExport::Book book {QStringLiteral("urn:test:font-panel"), QStringLiteral("Font proof"), QStringLiteral("en"), {}, {}};
	book.preserveTextAppearance = true;
	EpubExport::Block block {EpubExport::BlockKind::Paragraph, {}, 0};
	EpubExport::InlineRun run {EpubExport::InlineKind::Plain, QStringLiteral("Proof")};
	run.appearance.family = QStringLiteral("Test Face");
	block.text = run.text;
	block.runs.append(run);
	book.blocks.append(block);
	return book;
}
QByteArray entry(UnZip& zip, const QString& name)
{
	QByteArray bytes;
	QBuffer buffer(&bytes);
	if (!buffer.open(QIODevice::WriteOnly) || zip.extractFile(name, &buffer) != UnZip::Ok) return {};
	return bytes;
}
}

class EpubFontPanelTests : public QObject
{
	Q_OBJECT
private slots:
	void defaultAndBindings();
	void explicitPermissionAndSnapshotPackage();
	void rejectionKeepsExistingSelection();
	void changedPublicationAndReset();
	void displaysCachedFindingsAndInvalidates();
	void scrollGeometry();
	void responsive_data();
	void responsive();
};

void EpubFontPanelTests::defaultAndBindings()
{
	EpubFontPanel panel;
	QVERIFY(panel.selectedFonts().isEmpty());
	QVERIFY(!panel.findChild<QPushButton*>("epubFontAdd")->isEnabled());
	auto book = publication();
	// Exactly one occurrence per CSS binding, not per size or colour.
	auto duplicate = book.blocks.first().runs.first();
	duplicate.appearance.size = 24;
	book.blocks.first().runs.append(duplicate);
	auto image = duplicate;
	image.imageIndex = 0;
	image.appearance.family = QStringLiteral("Not a text face");
	book.blocks.first().runs.append(image);
	auto empty = duplicate;
	empty.text.clear();
	empty.appearance.family = QStringLiteral("Empty run");
	book.blocks.first().runs.append(empty);
	EpubExport::TableParagraph paragraph;
	duplicate.appearance.bold = true;
	EpubExport::TableRun tableRun {duplicate.kind, duplicate.text};
	tableRun.appearance = duplicate.appearance;
	paragraph.runs.append(tableRun);
	EpubExport::TableCell cell;
	cell.paragraphs.append(paragraph);
	book.blocks.first().table.cells.append(cell);
	EpubExport::Note note;
	EpubExport::NoteParagraph noteParagraph;
	tableRun.appearance.italic = true;
	noteParagraph.runs.append(tableRun);
	note.paragraphs.append(noteParagraph);
	book.notes.append(note);
	const auto faces = EpubExport::usedFontFaces(book);
	QCOMPARE(faces.size(), 3);
	QCOMPARE(faces.first().size, 0.0);
	panel.setPublication(book, true);
	auto* choice = panel.findChild<QComboBox*>("epubFontFace");
	QCOMPARE(choice->count(), 3);
	QVERIFY(choice->itemText(1).contains("Bold"));
	QVERIFY(choice->itemText(2).contains("Italic"));
	QVERIFY(panel.findChild<QLabel*>("epubFontSummary")->text().contains("0 of 3"));
}

void EpubFontPanelTests::explicitPermissionAndSnapshotPackage()
{
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	const auto bytes = EpubFontFixture::make();
	const auto path = directory.filePath(QStringLiteral("private-source-font.ttf"));
	QFile source(path);
	QVERIFY(source.open(QIODevice::WriteOnly));
	QCOMPARE(source.write(bytes), bytes.size());
	source.close();
	EpubFontPanel panel;
	auto book = publication();
	panel.setPublication(book, true);
	int changes = 0;
	panel.fontsChanged = [&]() { ++changes; panel.setPublication(book, true); };
	auto* file = panel.findChild<QLineEdit*>("epubFontPath");
	auto* confirm = panel.findChild<QCheckBox*>("epubFontLicence");
	auto* add = panel.findChild<QPushButton*>("epubFontAdd");
	file->setText(path);
	QVERIFY(!confirm->isChecked());
	QVERIFY(!add->isEnabled());
	confirm->setChecked(true);
	QVERIFY(add->isEnabled());
	add->click();
	QCOMPARE(changes, 1);
	QCOMPARE(panel.selectedFonts().size(), 1);
	QCOMPARE(panel.selectedFonts().first().data, bytes);
	QVERIFY(!confirm->isChecked());
	QVERIFY(file->text().isEmpty());
	QVERIFY(panel.findChild<QLabel*>("epubFontSummary")->text().contains("1 of 1"));
	// This export uses the reviewed snapshot, not a silently replaced disk file.
	QVERIFY(source.open(QIODevice::WriteOnly | QIODevice::Truncate));
	QCOMPARE(source.write("changed", 7), 7);
	source.close();
	book.fonts = panel.selectedFonts();
	const auto output = directory.filePath(QStringLiteral("snapshot.epub"));
	const auto result = EpubExport::writeBook(book, output);
	QVERIFY2(result.exported(), qPrintable(result.detail));
	UnZip zip;
	QCOMPARE(zip.openArchive(output), UnZip::Ok);
	QCOMPARE(entry(zip, QStringLiteral("OEBPS/fonts/font-1.ttf")), bytes);
	QVERIFY(entry(zip, QStringLiteral("OEBPS/styles.css")).contains("@font-face"));
	QVERIFY(entry(zip, QStringLiteral("OEBPS/content.opf")).contains("font/ttf"));
	zip.closeArchive();
	panel.findChild<QPushButton*>("epubFontRemove")->click();
	QVERIFY(panel.selectedFonts().isEmpty());
	QCOMPARE(changes, 2);
}

void EpubFontPanelTests::rejectionKeepsExistingSelection()
{
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	EpubFontPanel panel;
	panel.setPublication(publication(), true);
	auto* file = panel.findChild<QLineEdit*>("epubFontPath");
	auto* confirm = panel.findChild<QCheckBox*>("epubFontLicence");
	auto* add = panel.findChild<QPushButton*>("epubFontAdd");
	auto* feedback = panel.findChild<QLabel*>("epubFontFeedback");
	const auto path = directory.filePath(QStringLiteral("candidate.ttf"));
	auto attempt = [&](const QByteArray& bytes) {
		QFile source(path);
		if (!source.open(QIODevice::WriteOnly | QIODevice::Truncate) || source.write(bytes) != bytes.size()) return false;
		source.close();
		file->setText(path);
		confirm->setChecked(true);
		add->click();
		return !confirm->isChecked();
	};
	QVERIFY(attempt(EpubFontFixture::make()));
	QCOMPARE(panel.selectedFonts().size(), 1);
	QVERIFY(attempt(EpubFontFixture::make()));
	QVERIFY(feedback->text().contains("Duplicate"));
	for (const auto& bytes : {QByteArray("malformed"), EpubFontFixture::make(QStringLiteral("Different family")),
		EpubFontFixture::make(QStringLiteral("Test Face"), 2), EpubFontFixture::make(QStringLiteral("Test Face"), 0, true)})
	{
		QVERIFY(attempt(bytes));
		QCOMPARE(panel.selectedFonts().size(), 1);
		QVERIFY(!feedback->text().isEmpty());
		QCOMPARE(feedback->textFormat(), Qt::PlainText);
	}
	confirm->setChecked(true);
	file->setText(directory.filePath(QStringLiteral("missing.ttf")));
	QVERIFY(!confirm->isChecked()); // A changed path cancels previous permission.
	confirm->setChecked(true);
	add->click();
	QCOMPARE(panel.selectedFonts().size(), 1);
	QVERIFY(!confirm->isChecked());
}

void EpubFontPanelTests::changedPublicationAndReset()
{
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	QFile source(directory.filePath(QStringLiteral("font.ttf")));
	QVERIFY(source.open(QIODevice::WriteOnly));
	source.write(EpubFontFixture::make());
	source.close();
	EpubFontPanel panel;
	auto book = publication();
	panel.setPublication(book, true);
	panel.findChild<QLineEdit*>("epubFontPath")->setText(source.fileName());
	panel.findChild<QCheckBox*>("epubFontLicence")->setChecked(true);
	panel.findChild<QPushButton*>("epubFontAdd")->click();
	book.fonts = panel.selectedFonts();
	QVERIFY(EpubExport::fontAssetsValidationError(book).isEmpty());
	book.blocks.first().runs.first().appearance.family = QStringLiteral("Changed family");
	panel.setPublication(book, true);
	QVERIFY(EpubExport::fontAssetsValidationError(book).contains("no longer used"));
	QCOMPARE(panel.selectedFonts().size(), 1); // No silent discard or remapping.
	book.preserveTextAppearance = false;
	panel.setPublication(book, true);
	QVERIFY(!panel.findChild<QComboBox*>("epubFontFace")->isEnabled());
	QVERIFY(EpubExport::fontAssetsValidationError(book).contains("require"));
	QVERIFY(panel.findChild<QPushButton*>("epubFontClear")->isEnabled());
	panel.findChild<QPushButton*>("epubFontClear")->click();
	QVERIFY(panel.selectedFonts().isEmpty());
	QVERIFY(panel.findChild<QLineEdit*>("epubFontPath")->text().isEmpty());
	QVERIFY(!panel.findChild<QCheckBox*>("epubFontLicence")->isChecked());
	panel.setPublication({}, false);
	QCOMPARE(panel.findChild<QComboBox*>("epubFontFace")->count(), 0);
}

void EpubFontPanelTests::displaysCachedFindingsAndInvalidates()
{
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	QFile file(directory.filePath("cached-font.ttf"));
	QVERIFY(file.open(QIODevice::WriteOnly));
	const auto bytes = EpubFontFixture::make();
	QCOMPARE(file.write(bytes), bytes.size()); file.close();
	EpubFontPanel panel;
	auto book = publication();
	panel.setPublication(book, true);
	auto* summary = panel.findChild<QLabel*>("epubFontCheckSummary");
	auto* details = panel.findChild<QTextEdit*>("epubFontCheckDetails");
	auto* toggle = panel.findChild<QToolButton*>("epubFontCheckToggle");
	QVERIFY(summary && details && toggle);
	QVERIFY(summary->text().contains("No font snapshots"));
	QVERIFY(toggle->isHidden());
	panel.findChild<QLineEdit*>("epubFontPath")->setText(file.fileName());
	panel.findChild<QCheckBox*>("epubFontLicence")->setChecked(true);
	panel.findChild<QPushButton*>("epubFontAdd")->click();
	QCOMPARE(panel.selectedFonts().size(), 1);
	QVERIFY(summary->text().contains("Refresh Preflight"));
	// These must be displayed verbatim, not rescanned or interpreted as HTML.
	const QVector<EpubExport::FontCoverageWarning> findings {
		{"font-missing-glyphs", "Cached <img src='file:///never-read'> finding U+0C15"},
		{"font-variation-context", "Cached style-boundary finding"}
	};
	panel.setFindings(findings);
	QVERIFY(summary->text().contains("Errors: 0 · Warnings: 2"));
	QVERIFY(!toggle->isHidden());
	QVERIFY(details->isHidden());
	toggle->click();
	QVERIFY(!details->isHidden());
	QVERIFY(!details->acceptRichText());
	QVERIFY(details->toPlainText().contains("<img src='file:///never-read'>"));
	QVERIFY(details->toPlainText().contains("[font-variation-context]"));
	QVERIFY(details->textInteractionFlags().testFlag(Qt::TextSelectableByKeyboard));
	QCOMPARE(toggle->arrowType(), Qt::DownArrow);
	// A file change does not trigger an unrequested read on expansion/refresh.
	QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
	QCOMPARE(file.write("replaced", 8), 8); file.close();
	toggle->click(); toggle->click();
	QVERIFY(details->toPlainText().contains("Cached"));
	QCOMPARE(panel.selectedFonts().first().data, bytes);
	panel.setPublication(book, true);
	QVERIFY(details->toPlainText().isEmpty());
	QVERIFY(details->isHidden());
	QVERIFY(summary->text().contains("Refresh Preflight"));
	panel.setFindings(findings, "Cached blocking asset error");
	QVERIFY(!details->isHidden()); // Disclosure survives a current-publication refresh.
	QVERIFY(details->toPlainText().contains("Error [font-assets] Cached blocking"));
	QVERIFY(summary->text().contains("Errors: 1 · Warnings: 2"));
	panel.setFindings({});
	QVERIFY(summary->text().contains("No font-specific findings"));
	QVERIFY(summary->text().contains("not verified"));
	QVERIFY(toggle->isHidden());
	QVERIFY(details->toPlainText().isEmpty());
	panel.setFindings(findings);
	book.preserveTextAppearance = false;
	panel.setPublication(book, true);
	QVERIFY(summary->text().contains("Inactive"));
	QVERIFY(details->isHidden() && details->toPlainText().isEmpty());
	QVERIFY(!toggle->isChecked());
	book.preserveTextAppearance = true;
	panel.setPublication(book, false);
	panel.setFindings(findings);
	QVERIFY(summary->text().contains("Not checked"));
	QVERIFY(details->isHidden() && details->toPlainText().isEmpty());
	panel.setPublication(book, true);
	panel.setFindings(findings);
	panel.findChild<QPushButton*>("epubFontClear")->click();
	QVERIFY(summary->text().contains("No font snapshots"));
	QVERIFY(details->toPlainText().isEmpty() && toggle->isHidden());
	QVERIFY(panel.selectedFonts().isEmpty());
}

void EpubFontPanelTests::scrollGeometry()
{
	QScrollArea scroll;
	scroll.setWidgetResizable(true);
	auto* content = new QWidget;
	auto* layout = new QVBoxLayout(content);
	layout->setSizeConstraint(QLayout::SetMinAndMaxSize);
	QLabel heading(QStringLiteral("Optional Font Embedding"));
	layout->addWidget(&heading);
	auto* panel = new EpubFontPanel(content);
	panel->setPublication(publication(), true);
	layout->addWidget(panel);
	layout->addStretch();
	scroll.setWidget(content);
	scroll.resize(570, 430);
	scroll.show();
	int checks = 0;
	QVERIFY2(QTest::qWaitFor([&]() { return ++checks > 1 && scroll.horizontalScrollBar()->maximum() == 0; }, 1000),
		qPrintable(QStringLiteral("overflow %1, viewport %2, content %3, panel %4, min %5")
			.arg(scroll.horizontalScrollBar()->maximum()).arg(scroll.viewport()->width()).arg(content->width())
			.arg(panel->width()).arg(panel->minimumSizeHint().width())));
}

void EpubFontPanelTests::responsive_data()
{
	QTest::addColumn<bool>("dark");
	QTest::addColumn<int>("fontSize");
	QTest::newRow("light") << false << 13;
	QTest::newRow("dark") << true << 13;
	QTest::newRow("light-large") << false << 24;
	QTest::newRow("dark-large") << true << 24;
}

void EpubFontPanelTests::responsive()
{
	QFETCH(bool, dark);
	QFETCH(int, fontSize);
	QScrollArea scroll; // Construct before the stack child it temporarily owns.
	scroll.setFrameShape(QFrame::NoFrame);
	scroll.setWidgetResizable(true);
	EpubFontPanel panel;
	auto book = publication();
	book.blocks.first().runs.first().appearance.family = QString(240, QLatin1Char('W'));
	panel.setPublication(book, true);
	QPalette palette = panel.palette();
	for (auto role : {QPalette::Window, QPalette::Base, QPalette::Button}) palette.setColor(role, dark ? QColor("#202124") : QColor("#ffffff"));
	for (auto role : {QPalette::WindowText, QPalette::Text, QPalette::ButtonText}) palette.setColor(role, dark ? QColor("#f4f4f4") : QColor("#202124"));
	panel.setPalette(palette);
	auto font = panel.font();
	font.setPointSize(fontSize);
	panel.setFont(font);
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	QFile fixture(directory.filePath("long-family.ttf"));
	QVERIFY(fixture.open(QIODevice::WriteOnly));
	const auto bytes = EpubFontFixture::make(book.blocks.first().runs.first().appearance.family);
	QCOMPARE(fixture.write(bytes), bytes.size()); fixture.close();
	panel.findChild<QLineEdit*>("epubFontPath")->setText(fixture.fileName());
	panel.findChild<QCheckBox*>("epubFontLicence")->setChecked(true);
	panel.findChild<QPushButton*>("epubFontAdd")->click();
	QCOMPARE(panel.selectedFonts().size(), 1);
	panel.setPublication(book, true); // Same post-selection refresh as the controller.
	panel.setFindings({{"font-missing-glyphs", QStringLiteral("Long binding %1 — U+0C15. Reader fallback is unverified.").arg(QString(240, QLatin1Char('W')))}});
	panel.findChild<QToolButton*>("epubFontCheckToggle")->click();
	scroll.setWidget(&panel);
	scroll.resize(500, 480);
	scroll.show();
	int layoutChecks = 0;
	QVERIFY(QTest::qWaitFor([&]() {
		return ++layoutChecks > 1 && scroll.horizontalScrollBar()->maximum() == 0 &&
			panel.findChild<QTextEdit*>("epubFontCheckDetails")->height() >=
			panel.findChild<QTextEdit*>("epubFontCheckDetails")->heightForWidth(panel.findChild<QTextEdit*>("epubFontCheckDetails")->width());
	}, 1500));
	const auto captures = qEnvironmentVariable("APSCRIBE_EPUB_FONT_CHECK_SCREENSHOTS");
	if (!captures.isEmpty())
		QVERIFY(panel.grab().save(QDir(captures).filePath(QStringLiteral("%1.png").arg(QTest::currentDataTag()))));
	QVERIFY(panel.minimumSizeHint().width() <= 500);
	for (auto* control : panel.findChildren<QWidget*>())
	{
		if (control->objectName().isEmpty() || !control->isVisible()) continue;
		const auto rectangle = QRect(control->mapTo(&panel, QPoint()), control->size());
		QVERIFY2(panel.rect().contains(rectangle), qPrintable(QStringLiteral("%1: rect %2,%3 %4x%5; panel %6x%7; minimum %8x%9")
			.arg(control->objectName()).arg(rectangle.x()).arg(rectangle.y()).arg(rectangle.width()).arg(rectangle.height())
			.arg(panel.width()).arg(panel.height()).arg(panel.minimumSizeHint().width()).arg(panel.minimumSizeHint().height())));
		if (auto* text = qobject_cast<QLabel*>(control); text && text->wordWrap())
			QVERIFY2(text->height() >= text->heightForWidth(text->width()), qPrintable(control->objectName()));
	}
	QVERIFY(panel.findChild<QTextEdit*>("epubFontCheckDetails")->isVisible());
	auto* findings = panel.findChild<QTextEdit*>("epubFontCheckDetails");
	QCOMPARE(findings->wordWrapMode(), QTextOption::WrapAtWordBoundaryOrAnywhere);
	// Verify rendered lines, not only the enclosing widget rectangles.
	QVERIFY(findings->viewport()->height() >= qCeil(findings->document()->documentLayout()->documentSize().height()));
	for (auto block = findings->document()->begin(); block.isValid(); block = block.next())
		for (int line = 0; line < block.layout()->lineCount(); ++line)
			QVERIFY(block.layout()->lineAt(line).naturalTextWidth() <= findings->viewport()->width() + 1);
	auto* disclosure = panel.findChild<QToolButton*>("epubFontCheckToggle");
	scroll.ensureWidgetVisible(disclosure);
	disclosure->setFocus();
	QTest::keyClick(disclosure, Qt::Key_Tab);
	QCOMPARE(QApplication::focusWidget(), findings);
	QTest::keySequence(findings, QKeySequence(QKeySequence::SelectAll));
	QCOMPARE(findings->textCursor().selectedText().replace(QChar::ParagraphSeparator, QLatin1Char('\n')), findings->toPlainText());
	auto* clear = panel.findChild<QPushButton*>("epubFontClear");
	scroll.ensureWidgetVisible(clear);
	QVERIFY(scroll.viewport()->rect().intersects(QRect(clear->mapTo(scroll.viewport(), QPoint()), clear->size())));
	panel.findChild<QPushButton*>("epubFontClear")->click();
	auto* path = panel.findChild<QLineEdit*>("epubFontPath");
	scroll.ensureWidgetVisible(path);
	path->setText(QStringLiteral("/not/read/without/permission.ttf"));
	path->setFocus();
	QTest::keyClick(path, Qt::Key_Tab);
	QCOMPARE(QApplication::focusWidget(), panel.findChild<QPushButton*>("epubFontBrowse"));
	QTest::keyClick(QApplication::focusWidget(), Qt::Key_Tab);
	auto* confirm = panel.findChild<QCheckBox*>("epubFontLicence");
	QCOMPARE(QApplication::focusWidget(), confirm);
	QVERIFY(!confirm->text().contains(QLatin1Char('\n'))); // Wrapping is visual only.
	QVERIFY(confirm->height() >= confirm->heightForWidth(confirm->width()));
	QVERIFY(confirm->heightForWidth(confirm->minimumSizeHint().width()) > confirm->sizeHint().height());
	QVERIFY(!confirm->isChecked());
	QTest::keyClick(confirm, Qt::Key_Space);
	QVERIFY(confirm->isChecked());
	QTest::keyClick(confirm, Qt::Key_Tab);
	QCOMPARE(QApplication::focusWidget(), panel.findChild<QPushButton*>("epubFontAdd"));
	QTest::keyClick(QApplication::focusWidget(), Qt::Key_Space);
	QVERIFY(!confirm->isChecked());
	QVERIFY(!panel.findChild<QLabel*>("epubFontFeedback")->text().isEmpty());
	QVERIFY(panel.selectedFonts().isEmpty());
}

QTEST_MAIN(EpubFontPanelTests)
#include "epubfontpaneltests.moc"
