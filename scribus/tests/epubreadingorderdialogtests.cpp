/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#include "ui/epubreadingorderdialog.h"

#include <QAbstractButton>
#include <QDialogButtonBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QtTest>

class EpubReadingOrderDialogTests : public QObject
{
	Q_OBJECT

private slots:
	void proposesPageOrderWithoutSaving();
	void loadsCompleteSavedOrder();
	void incompleteRanksDoNotImplyOrder();
	void moveControlsAndExplicitAccept();
	void mixedTextAndImageOrder();
	void emptyListCannotAssign();
	void explicitInclusionAndArtwork();
	void groupOrderAndNaturalReset();
};

void EpubReadingOrderDialogTests::groupOrderAndNaturalReset()
{
	QVector<EpubStoryEntry> members {{"Later", {}, 0}, {"First", {}, -1}};
	members[0].y = 200; members[0].isTable = true;
	members[1].y = 20;
	EpubReadingOrderDialog dialog(members, nullptr, true);
	QVERIFY(dialog.windowTitle().contains("Group"));
	QCOMPARE(dialog.orderedIndices(), (QVector<int>{1, 0})); // Ignore source page ownership.
	auto* list = dialog.findChild<QListWidget*>("epubStoryList");
	QVERIFY(list);
	QVERIFY(!(list->item(0)->flags() & Qt::ItemIsUserCheckable));
	QVERIFY(list->item(1)->text().contains("Table"));
	dialog.findChild<QPushButton*>("epubMoveDown")->click();
	QCOMPARE(dialog.orderedIndices(), (QVector<int>{0, 1}));
	QVERIFY(dialog.excludedIndices().isEmpty());
	QVERIFY(!dialog.useNaturalGroupOrder());
	QCOMPARE(dialog.result(), int(QDialog::Rejected)); // Draft/cancel writes no native metadata.
	dialog.findChild<QPushButton*>("epubGroupNaturalOrder")->click();
	QCOMPARE(dialog.result(), int(QDialog::Accepted));
	QVERIFY(dialog.useNaturalGroupOrder());
}

void EpubReadingOrderDialogTests::proposesPageOrderWithoutSaving()
{
	EpubReadingOrderDialog dialog({{"Later", {}, 2}, {"Pasteboard", {}, -1},
		{"First", {}, 0}, {"Same page", {}, 0, -1, false, false, true, true}});
	dialog.findChild<QPushButton*>("epubOrderByPage")->click();
	QCOMPARE(dialog.orderedIndices(), (QVector<int>{2, 0, 1}));
	QCOMPARE(dialog.excludedIndices(), (QVector<int>{3}));
	QCOMPARE(dialog.result(), int(QDialog::Rejected)); // Proposal alone does not save.
	auto* list = dialog.findChild<QListWidget*>("epubStoryList");
	QVERIFY(list->item(1)->text().contains(QStringLiteral("Artwork")));
}

void EpubReadingOrderDialogTests::loadsCompleteSavedOrder()
{
	EpubReadingOrderDialog dialog({ { QStringLiteral("Later"), {}, 2, 2 },
		{ QStringLiteral("Earlier"), {}, 0, 1 } });
	QCOMPARE(dialog.orderedIndices(), (QVector<int> { 1, 0 }));
	auto* list = dialog.findChild<QListWidget*>(QStringLiteral("epubStoryList"));
	QVERIFY(list);
	QVERIFY(list->item(0)->text().contains(QStringLiteral("Earlier")));
}

void EpubReadingOrderDialogTests::incompleteRanksDoNotImplyOrder()
{
	EpubReadingOrderDialog dialog({ { QStringLiteral("First"), {}, 0, 2 },
		{ QStringLiteral("Second"), {}, 1, -1 } });
	QCOMPARE(dialog.orderedIndices(), (QVector<int> { 0, 1 }));
	bool warningShown = false;
	for (const QLabel* label : dialog.findChildren<QLabel*>())
		warningShown |= label->text().contains(QStringLiteral("document item order"));
	QVERIFY(warningShown);
}

void EpubReadingOrderDialogTests::moveControlsAndExplicitAccept()
{
	EpubReadingOrderDialog dialog({ { QStringLiteral("A"), {}, 0, 1 },
		{ QStringLiteral("B"), {}, 0, 2 }, { QStringLiteral("C"), {}, 0, 3 } });
	auto* up = dialog.findChild<QPushButton*>(QStringLiteral("epubMoveUp"));
	auto* down = dialog.findChild<QPushButton*>(QStringLiteral("epubMoveDown"));
	QVERIFY(up);
	QVERIFY(down);
	QVERIFY(!up->isEnabled());
	QVERIFY(down->isEnabled());
	dialog.show();
	QTest::mouseClick(down, Qt::LeftButton);
	QCOMPARE(dialog.orderedIndices(), (QVector<int> { 1, 0, 2 }));
	QVERIFY(up->isEnabled());
	QTest::mouseClick(down, Qt::LeftButton);
	QCOMPARE(dialog.orderedIndices(), (QVector<int> { 1, 2, 0 }));
	QVERIFY(!down->isEnabled());
	auto* buttons = dialog.findChild<QDialogButtonBox*>();
	QVERIFY(buttons);
	QPushButton* assign = nullptr;
	for (QAbstractButton* button : buttons->buttons())
	{
		if (buttons->buttonRole(button) == QDialogButtonBox::AcceptRole)
			assign = qobject_cast<QPushButton*>(button);
	}
	QVERIFY(assign);
	QTest::mouseClick(assign, Qt::LeftButton);
	QCOMPARE(dialog.result(), int(QDialog::Accepted));
}

void EpubReadingOrderDialogTests::mixedTextAndImageOrder()
{
	EpubReadingOrderDialog dialog({
		{ QStringLiteral("Ending"), QStringLiteral("Last paragraph"), 2, 3 },
		{ QStringLiteral("Portrait"), QStringLiteral("A portrait"), 1, 2, true },
		{ QStringLiteral("Opening"), QStringLiteral("First paragraph"), 0, 1 }
	});
	QCOMPARE(dialog.orderedIndices(), (QVector<int> { 2, 1, 0 }));
	auto* list = dialog.findChild<QListWidget*>(QStringLiteral("epubStoryList"));
	QVERIFY(list);
	QVERIFY(list->item(0)->text().contains(QStringLiteral("Text")));
	QVERIFY(list->item(1)->text().contains(QStringLiteral("Image")));
	QVERIFY(list->item(1)->text().contains(QStringLiteral("A portrait")));
	list->setCurrentRow(1);
	QTest::mouseClick(dialog.findChild<QPushButton*>(QStringLiteral("epubMoveUp")), Qt::LeftButton);
	QCOMPARE(dialog.orderedIndices(), (QVector<int> { 1, 2, 0 }));
	EpubReadingOrderDialog incomplete({
		{ QStringLiteral("Opening"), {}, 0, 1 },
		{ QStringLiteral("Portrait"), {}, 0, -1, true },
		{ QStringLiteral("Ending"), {}, 0, 2 }
	});
	QCOMPARE(incomplete.orderedIndices(), (QVector<int> { 0, 1, 2 }));
}

void EpubReadingOrderDialogTests::emptyListCannotAssign()
{
	EpubReadingOrderDialog dialog({});
	QCOMPARE(dialog.orderedIndices().size(), 0);
	auto* buttons = dialog.findChild<QDialogButtonBox*>();
	QVERIFY(buttons);
	for (QAbstractButton* button : buttons->buttons())
	{
		if (buttons->buttonRole(button) == QDialogButtonBox::AcceptRole)
			QVERIFY(!button->isEnabled());
	}
}

void EpubReadingOrderDialogTests::explicitInclusionAndArtwork()
{
	EpubReadingOrderDialog dialog({
		{QStringLiteral("Print image"), {}, 0, -1, true, false},
		{QStringLiteral("Body"), QStringLiteral("తెలుగు"), 0, 1},
		{QStringLiteral("Background"), {}, 0, -1, false, false, false}
	});
	dialog.show();
	QCOMPARE(dialog.orderedIndices(), (QVector<int>{1}));
	QCOMPARE(dialog.excludedIndices(), (QVector<int>{0, 2}));
	auto* list = dialog.findChild<QListWidget*>(QStringLiteral("epubStoryList"));
	auto* summary = dialog.findChild<QLabel*>(QStringLiteral("epubPublicationSummary"));
	QVERIFY(list && summary);
	QVERIFY(summary->text().contains(QStringLiteral("1 included, 2 excluded")));
	QCOMPARE(list->item(0)->checkState(), Qt::Checked);
	QVERIFY(list->item(2)->text().contains(QStringLiteral("Other artwork")));
	list->item(1)->setCheckState(Qt::Checked);
	QCOMPARE(dialog.orderedIndices(), (QVector<int>{1, 0}));
	list->setCurrentRow(1);
	dialog.findChild<QPushButton*>(QStringLiteral("epubMoveUp"))->click();
	QCOMPARE(dialog.orderedIndices(), (QVector<int>{0, 1}));
	for (int row = 0; row < list->count(); ++row)
		list->item(row)->setCheckState(Qt::Unchecked);
	QVERIFY(dialog.orderedIndices().isEmpty());
	QVERIFY(summary->text().contains(QStringLiteral("export will remain blocked")));
	const auto screenshot = qEnvironmentVariable("APSCRIBE_EPUB_INCLUSION_SCREENSHOT");
	if (!screenshot.isEmpty())
	{
		list->item(1)->setCheckState(Qt::Checked);
		QCoreApplication::processEvents();
		QVERIFY(dialog.grab().save(screenshot));
	}
}

QTEST_MAIN(EpubReadingOrderDialogTests)
#include "epubreadingorderdialogtests.moc"
