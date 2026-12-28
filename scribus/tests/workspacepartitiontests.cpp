/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#include "workspacepartition.h"
#include <QSet>
#include <QtTest>

class PartitionFixture : public QObject
{
	Q_OBJECT
private slots:
	void initTestCase() {}
	void cleanupTestCase() {}
	void init() {}
	void cleanup() {}
	void inspector() {}
	void anchoredResize_data() {}
	void anchoredResize() {}
	void futureCoreFeature() {}
	void epubStyle_data() {}
	void epubStyle() {}
	void epubFutureFeature() {}
	void bodyParagraphDefault() {}
	void liveDocumentPreflight() {}
	void liveEpubPreflight() {}
	void preflightNavigation() {}
	void epubFutureLargeFeature() {}
	int notATest() { return 1; }
	void requiresArgument(int) {}
signals:
	void notASlot();
};

class WorkspacePartitionTests : public QObject
{
	Q_OBJECT
private slots:
	void completeDisjointCoverage()
	{
		const auto& object = PartitionFixture::staticMetaObject;
		const auto all = WorkspacePartition::functions(object, "all");
		const auto core = WorkspacePartition::functions(object, "core");
		const auto epub = WorkspacePartition::functions(object, "epub");
		QCOMPARE(core, QStringList({"inspector", "anchoredResize", "futureCoreFeature"}));
		QCOMPARE(epub, QStringList({"epubStyle", "epubFutureFeature", "bodyParagraphDefault", "liveDocumentPreflight", "liveEpubPreflight", "preflightNavigation", "epubFutureLargeFeature"}));
		QCOMPARE(all.size(), core.size() + epub.size());
		QSet<QString> unionSet(core.cbegin(), core.cend());
		const QSet<QString> epubSet(epub.cbegin(), epub.cend());
		QVERIFY(!unionSet.intersects(epubSet));
		unionSet.unite(epubSet);
		QCOMPARE(unionSet, QSet<QString>(all.cbegin(), all.cend()));
		QVERIFY(!all.contains("anchoredResize_data"));
		QVERIFY(!all.contains("cleanup"));
		QVERIFY(!all.contains("deleteLater"));
		QVERIFY(!all.contains("requiresArgument"));
		QVERIFY(!all.contains("notATest"));
		const auto a = WorkspacePartition::functions(object, "core-a");
		const auto b = WorkspacePartition::functions(object, "core-b");
		QCOMPARE(a, QStringList({"inspector", "futureCoreFeature"}));
		QCOMPARE(b, QStringList({"anchoredResize"}));
		QSet<QString> aSet(a.cbegin(), a.cend()), bSet(b.cbegin(), b.cend());
		QVERIFY(!aSet.intersects(bSet));
		aSet.unite(bSet);
		QCOMPARE(aSet, QSet<QString>(core.cbegin(), core.cend()));
		QCOMPARE(a.size() + b.size(), core.size());
		QVERIFY(a.size() == b.size() || a.size() == b.size() + 1);
		QSet<QString> selected;int total=0;
		for(int shard=0;shard<7;++shard){
			const auto part=WorkspacePartition::functions(object,QStringLiteral("epub-")+QChar('a'+shard));
			const QSet<QString> names(part.cbegin(),part.cend());QVERIFY(!selected.intersects(names));selected.unite(names);total+=part.size();
			QCOMPARE(part,QStringList({epub[shard]}));
		}
		QCOMPARE(selected,epubSet);QCOMPARE(total,epub.size());
	}
	void rejectsUnknownPartition()
	{
		QVERIFY(WorkspacePartition::functions(PartitionFixture::staticMetaObject, "epbu").isEmpty());
		QVERIFY(WorkspacePartition::functions(PartitionFixture::staticMetaObject, "epub-h").isEmpty());
	}
};

QTEST_GUILESS_MAIN(WorkspacePartitionTests)
#include "workspacepartitiontests.moc"
