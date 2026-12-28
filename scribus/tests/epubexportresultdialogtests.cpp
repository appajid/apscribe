/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#include "ui/epubexportresultdialog.h"

#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScopeGuard>
#include <QScrollArea>
#include <QScrollBar>
#include <QTemporaryDir>
#include <QUrl>
#include <QtTest>

class EpubDesktopUrlRecorder : public QObject
{
	Q_OBJECT
public:
	QList<QUrl> urls;
public slots:
	void record(const QUrl& url) { urls.append(url); }
};

class EpubExportResultDialogTests : public QObject
{
	Q_OBJECT
private slots:
	void layoutAndKeyboard_data();
	void layoutAndKeyboard();
	void explicitLocalOpenActions();
	void movedOutputIsNotOpened();
};

void EpubExportResultDialogTests::layoutAndKeyboard_data()
{
	QTest::addColumn<bool>("dark");
	QTest::addColumn<bool>("largeFont");
	QTest::newRow("light") << false << false;
	QTest::newRow("dark") << true << false;
	QTest::newRow("light-large") << false << true;
	QTest::newRow("dark-large") << true << true;
}

void EpubExportResultDialogTests::layoutAndKeyboard()
{
	QFETCH(bool, dark);
	QFETCH(bool, largeFont);
	EpubDesktopUrlRecorder recorder;
	QDesktopServices::setUrlHandler("file", &recorder, "record");
	const auto resetHandler = qScopeGuard([] { QDesktopServices::unsetUrlHandler("file"); });
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	const QString path = directory.filePath(QStringLiteral("Book & తెలుగు #1.epub"));
	EpubExportResultDialog dialog(path);
	QPalette palette = dialog.palette();
	palette.setColor(QPalette::Window, dark ? QColor("#202124") : QColor("#ffffff"));
	palette.setColor(QPalette::WindowText, dark ? QColor("#ffffff") : QColor("#202124"));
	palette.setColor(QPalette::Base, palette.color(QPalette::Window));
	palette.setColor(QPalette::Text, palette.color(QPalette::WindowText));
	dialog.setPalette(palette);
	if (largeFont)
	{
		auto font = dialog.font();
		font.setPointSizeF(font.pointSizeF() * 2);
		dialog.setFont(font);
	}
	dialog.show();
	QCoreApplication::processEvents();
	QVERIFY(!dialog.isModal());
	QVERIFY(!QApplication::activeModalWidget());
	auto* location = dialog.findChild<QLineEdit*>("epubSavedPath");
	auto* validation = dialog.findChild<QLabel*>("epubExportValidationNotice");
	auto* buttons = dialog.findChild<QDialogButtonBox*>();
	auto* open = dialog.findChild<QPushButton*>("epubOpenSavedFile");
	auto* folder = dialog.findChild<QPushButton*>("epubOpenSavedFolder");
	auto* scroll = dialog.findChild<QScrollArea*>("epubExportResultScroll");
	auto* help = dialog.findChild<QPushButton*>("epubReaderHelp");
	auto* instructions = dialog.findChild<QLabel*>("epubReaderInstructions");
	QVERIFY(location && validation && buttons && open && folder && scroll && help && instructions);
	QVERIFY(help->isCheckable() && !help->isChecked() && !help->autoDefault());
	QVERIFY(!instructions->isVisible());
	QCOMPARE(instructions->textFormat(), Qt::PlainText);
	QVERIFY(instructions->textInteractionFlags().testFlag(Qt::TextSelectableByKeyboard));
	QCOMPARE(location->text(), QDir::toNativeSeparators(path));
	QVERIFY(location->isReadOnly());
	QVERIFY(!location->accessibleName().isEmpty());
	location->selectAll();
	QCOMPARE(location->selectedText(), location->text());
	location->deselect();
	location->setCursorPosition(location->text().size());
	QVERIFY(validation->text().contains(QStringLiteral("not been performed")));
	QVERIFY(buttons->button(QDialogButtonBox::Close)->isDefault());
	QVERIFY(!open->autoDefault() && !folder->autoDefault());
	for (auto* button : {open, folder, buttons->button(QDialogButtonBox::Close)})
		QVERIFY(dialog.rect().contains(button->mapTo(&dialog, button->rect().bottomRight())));
	QVERIFY(!open->geometry().intersects(folder->geometry()));
	for (auto* label : scroll->findChildren<QLabel*>())
		if (label->isVisible() && label->wordWrap() && !label->text().isEmpty())
			QVERIFY2(label->height() >= label->heightForWidth(label->width()),
				qPrintable(QStringLiteral("%1: height %2, required %3, width %4")
					.arg(label->text()).arg(label->height()).arg(label->heightForWidth(label->width())).arg(label->width())));
	if (largeFont)
		QVERIFY(scroll->verticalScrollBar()->maximum() > 0); // Messages scroll, not overlap.
	QVERIFY(recorder.urls.isEmpty());
	const auto screenshots = qEnvironmentVariable("APSCRIBE_EPUB_RESULT_SCREENSHOTS");
	if (!screenshots.isEmpty())
	{
		const QString screenshot = QDir(screenshots).filePath(QString::fromLatin1(QTest::currentDataTag()) + QStringLiteral(".png"));
		QVERIFY(!QFileInfo::exists(screenshot));
		QVERIFY(dialog.grab().save(screenshot));
	}
	// Explicit local help is keyboard-operable and never opens a reader/link or
	// changes preferences. Expanded text scrolls, leaving the bottom actions usable.
	scroll->ensureWidgetVisible(help);
	help->setFocus();
	QTest::keyClick(help, Qt::Key_Space);
	QTRY_VERIFY(instructions->isVisible());
	QTRY_VERIFY(instructions->height() >= instructions->heightForWidth(instructions->width()));
	QTRY_COMPARE(scroll->verticalScrollBar()->value(), qMin(scroll->verticalScrollBar()->maximum(), help->y()));
	QTRY_VERIFY(scroll->viewport()->rect().contains(help->mapTo(scroll->viewport(), help->rect().center())));
	QTRY_VERIFY(instructions->mapTo(scroll->viewport(), QPoint(0, 0)).y() >= 0);
	QTRY_VERIFY(instructions->mapTo(scroll->viewport(), QPoint(0, 0)).y() < scroll->viewport()->height());
	QVERIFY(instructions->text().contains(QStringLiteral("reader workaround, not a repair")));
	QVERIFY(instructions->text().contains(QStringLiteral("restore them after testing")));
	QVERIFY(instructions->text().contains(QStringLiteral("return-arrow link")));
	QVERIFY(instructions->text().contains(QStringLiteral("operating-system settings")));
	QVERIFY(instructions->text().contains(QStringLiteral("Other links inside a note")));
	QVERIFY(instructions->text().contains(QStringLiteral("do not verify reader appearance")));
	QVERIFY(scroll->verticalScrollBar()->maximum() > 0);
	for (auto* button : {open, folder, buttons->button(QDialogButtonBox::Close)})
		QVERIFY(dialog.rect().contains(button->mapTo(&dialog, button->rect().bottomRight())));
	QVERIFY(recorder.urls.isEmpty());
	if (!screenshots.isEmpty())
	{
		const QString screenshot = QDir(screenshots).filePath(QString::fromLatin1(QTest::currentDataTag()) + QStringLiteral("-reader-help.png"));
		QVERIFY(!QFileInfo::exists(screenshot));
		QVERIFY(dialog.grab().save(screenshot));
	}
	scroll->ensureWidgetVisible(help);
	help->setFocus();
	QTest::keyClick(help, Qt::Key_Space);
	QVERIFY(!instructions->isVisible());
	QVERIFY(recorder.urls.isEmpty());
	// Return defaults to Close, never opening or syncing a book accidentally.
	buttons->button(QDialogButtonBox::Close)->setFocus();
	QTest::keyClick(&dialog, Qt::Key_Return);
	QVERIFY(!dialog.isVisible());
	QVERIFY(recorder.urls.isEmpty());
	dialog.show();
	QTest::keyClick(&dialog, Qt::Key_Escape);
	QVERIFY(!dialog.isVisible());
	QVERIFY(recorder.urls.isEmpty());
}

void EpubExportResultDialogTests::explicitLocalOpenActions()
{
	EpubDesktopUrlRecorder recorder;
	QDesktopServices::setUrlHandler("file", &recorder, "record");
	const auto resetHandler = qScopeGuard([] { QDesktopServices::unsetUrlHandler("file"); });
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	const QString path = directory.filePath(QStringLiteral("Book & తెలుగు #1.epub"));
	QFile file(path);
	QVERIFY(file.open(QIODevice::WriteOnly));
	QCOMPARE(file.write("Synthetic receipt test"), qint64(22));
	file.close();
	EpubExportResultDialog dialog(path);
	dialog.show();
	QVERIFY(recorder.urls.isEmpty());
	auto* open = dialog.findChild<QPushButton*>("epubOpenSavedFile");
	auto* folder = dialog.findChild<QPushButton*>("epubOpenSavedFolder");
	QVERIFY(open && folder);
	open->click();
	QCOMPARE(recorder.urls, QList<QUrl>{QUrl::fromLocalFile(path)});
	QVERIFY(recorder.urls.first().fragment().isEmpty()); // '#' belongs to the filename.
	folder->click();
	QCOMPARE(recorder.urls, (QList<QUrl>{QUrl::fromLocalFile(path), QUrl::fromLocalFile(directory.path())}));
	QVERIFY(dialog.isVisible()); // A hand-off request is not a reader-validation result.
}

void EpubExportResultDialogTests::movedOutputIsNotOpened()
{
	EpubDesktopUrlRecorder recorder;
	QDesktopServices::setUrlHandler("file", &recorder, "record");
	const auto resetHandler = qScopeGuard([] { QDesktopServices::unsetUrlHandler("file"); });
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	const QString path = directory.filePath(QStringLiteral("Moved book.epub"));
	EpubExportResultDialog dialog(path);
	auto font = dialog.font();
	font.setPointSizeF(font.pointSizeF() * 2);
	dialog.setFont(font);
	dialog.show();
	auto* open = dialog.findChild<QPushButton*>("epubOpenSavedFile");
	auto* folder = dialog.findChild<QPushButton*>("epubOpenSavedFolder");
	auto* status = dialog.findChild<QLabel*>("epubOpenStatus");
	QVERIFY(open && folder && status);
	open->click();
	QVERIFY(status->text().contains(QStringLiteral("no longer available")));
	QVERIFY(recorder.urls.isEmpty());
	auto* scroll = dialog.findChild<QScrollArea*>("epubExportResultScroll");
	QVERIFY(scroll);
	QTRY_VERIFY_WITH_TIMEOUT(scroll->viewport()->rect().contains(
		status->mapTo(scroll->viewport(), status->rect().center())), 1000);
	QFile empty(path);
	QVERIFY(empty.open(QIODevice::WriteOnly));
	empty.close();
	open->click();
	QVERIFY(recorder.urls.isEmpty()); // Do not open a truncated/empty file.
	QVERIFY(directory.remove()); // Only this fixture's own temporary directory.
	folder->click();
	QVERIFY(status->text().contains(QStringLiteral("folder is no longer available")));
	QVERIFY(recorder.urls.isEmpty());
}

QTEST_MAIN(EpubExportResultDialogTests)
#include "epubexportresultdialogtests.moc"
