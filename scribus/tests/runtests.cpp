
#include <QTest>
//#include "testGlyphStore.h"
//#include "testIndex.h"
#include "testStoryText.h"
#include "runtests.h"
#include "testTableParagraphStyle.h"
#include "testDocumentZoom.h"
#include "testStyleCleanup.h"
#include "testStyleSettings.h"
#include "testTOCAlignment.h"
#include "testSLALoadValidation.h"
#include "testWorkspaceVerification.h"
#include "testScriptShaping.h"
#include "workspacepartition.h"
#include "testEpubRealWorkflow.h"

int RunTests::runDocumentTests(const QStringList& arguments)
{
	// Leave QtTest's function/output options intact; select the initialized
	// document suite separately from those options.
	QStringList testArguments = arguments;
	if (testArguments.removeAll("--suite=epub-real-fonts") > 0)
	{
		TestEpubRealWorkflow tests;
		return QTest::qExec(&tests, testArguments);
	}
	if (testArguments.removeAll("--suite=script-shaping") > 0)
	{
		TestScriptShaping tests;
		return QTest::qExec(&tests, testArguments);
	}
	if (testArguments.removeAll("--suite=workspace") > 0)
	{
		TestWorkspaceVerification tests;
		QString part;
		for (qsizetype index = testArguments.size() - 1; index >= 1; --index)
		{
			if (!testArguments.at(index).startsWith(QLatin1String("--workspace-part=")))
				continue;
			if (!part.isEmpty())
			{
				qCritical("Only one workspace partition may be selected");
				return 2;
			}
			part = testArguments.takeAt(index).mid(QStringLiteral("--workspace-part=").size());
			if (part.isEmpty())
			{
				qCritical("Workspace partition must be core, core-a, core-b, epub, epub-a, epub-b or epub-c");
				return 2;
			}
		}
		if (!part.isEmpty())
		{
			// Partition mode owns the case list. The existing unpartitioned command
			// remains available for arbitrary QtTest functions, data tags and options.
			const auto selected = WorkspacePartition::functions(tests.staticMetaObject, part);
			if (!WorkspacePartition::validPart(part) || part == QLatin1String("all") || selected.isEmpty() || testArguments.size() != 1)
			{
				qCritical("Use --workspace-part=core, core-a, core-b, epub, epub-a, epub-b or epub-c without additional QtTest arguments; use unpartitioned --suite=workspace for individual functions/options");
				return 2;
			}
			qInfo() << "Workspace partition" << part << "selects" << selected.size() << "of"
				<< WorkspacePartition::functions(tests.staticMetaObject, "all").size() << "test functions (data rows and lifecycle retained)";
			testArguments.append(selected);
		}
		return QTest::qExec(&tests, testArguments);
	}
	if (testArguments.removeAll("--suite=zoom") > 0)
	{
		TestDocumentZoom tests;
		return QTest::qExec(&tests, testArguments);
	}
	if (testArguments.removeAll("--suite=style-cleanup") > 0)
	{
		TestStyleCleanup tests;
		return QTest::qExec(&tests, testArguments);
	}
	if (testArguments.removeAll("--suite=style-settings") > 0)
	{
		TestStyleSettings tests;
		return QTest::qExec(&tests, testArguments);
	}
	if (testArguments.removeAll("--suite=toc-alignment") > 0)
	{
		TestTOCAlignment tocTests;
		return QTest::qExec(&tocTests, testArguments);
	}
	if (testArguments.removeAll("--suite=sla-validation") > 0)
	{
		TestSLALoadValidation slaTests;
		return QTest::qExec(&slaTests, testArguments);
	}
	TestTableParagraphStyle tests;
	return QTest::qExec(&tests, testArguments);
}

int RunTests::runTests(const QStringList& arguments)
{ 
	QList<QObject *> testObjects;
//	testObjects << new TestGlyphStore();
	testObjects << new TestStoryText();
//	testObjects << new TestIndex();
	int failed = 0;
	for (int i = 0; i < testObjects.count(); ++i)
	{
		int rc = QTest::qExec(testObjects[i], arguments);
		if (rc != 0)
		{
			qDebug() << "          <<<<<<<<<< FAIL!" << rc << ">>>>>>>>>";
			++failed;
		}
	}
	return failed;
}
