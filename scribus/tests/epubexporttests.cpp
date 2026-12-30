/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#include "epubexport.h"
#include "epubfont.h"
#include "epubfontfixture.h"
#include "third_party/zip/unzip.h"

#include <QBuffer>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QImage>
#include <QTemporaryDir>
#include <QXmlStreamReader>
#include <QTransform>
#include <QLineF>
#include <QtEndian>
#include <zlib.h>

#include <limits>
#include <QtTest>
#include <unicode/uchar.h>

namespace
{
EpubExport::Book sampleBook()
{
	return { QStringLiteral("urn:uuid:8f6ea24b-1c8d-4973-878e-ea00431d790a"),
		QStringLiteral("A & B"), QStringLiteral("te-IN"), QStringLiteral("Appaji"),
		{ { EpubExport::BlockKind::Heading, QStringLiteral("First <chapter>"), 1 },
		  { EpubExport::BlockKind::Paragraph, QStringLiteral("తెలుగు & English"), 0 },
		  { EpubExport::BlockKind::Heading, QStringLiteral("Second chapter"), 2 } } };
}

QByteArray archiveEntry(UnZip& archive, const QString& name)
{
	QByteArray bytes;
	QBuffer buffer(&bytes);
	if (!buffer.open(QIODevice::WriteOnly) || archive.extractFile(name, &buffer) != UnZip::Ok)
		return {};
	return bytes;
}

bool isWellFormed(const QByteArray& bytes)
{
	QXmlStreamReader xml(bytes);
	while (!xml.atEnd())
		xml.readNext();
	return !xml.hasError();
}

struct NavigationOutline
{
	QVector<QPair<QString, int>> entries;
	bool listsInsideEntries { true };
};

NavigationOutline navigationOutline(const QByteArray& bytes)
{
	NavigationOutline outline;
	QXmlStreamReader xml(bytes);
	QVector<QString> elements;
	int listDepth = 0;
	while (!xml.atEnd())
	{
		xml.readNext();
		if (xml.isStartElement())
		{
			const QString name = xml.name().toString();
			if (name == QLatin1String("ol"))
			{
				if (listDepth > 0 && (elements.isEmpty() || elements.last() != QLatin1String("li")))
					outline.listsInsideEntries = false;
				++listDepth;
			}
			if (name == QLatin1String("a"))
				outline.entries.append({ xml.attributes().value(QStringLiteral("href")).toString(), listDepth });
			elements.append(name);
		}
		else if (xml.isEndElement())
		{
			if (xml.name() == QLatin1String("ol"))
				--listDepth;
			elements.removeLast();
		}
	}
	if (xml.hasError() || listDepth != 0 || !elements.isEmpty())
		outline.listsInsideEntries = false;
	return outline;
}
}

class EpubExportTests : public QObject
{
	Q_OBJECT

private slots:
	void fixedLayoutPackage_data();
	void fixedLayoutPackage();
	void fixedLayoutGuards_data();
	void fixedLayoutGuards();
	void fixedLayoutFontFeatures_data();
	void fixedLayoutFontFeatures();
	void fixedLayoutContinuity_data();
	void fixedLayoutContinuity();
	void fixedLayoutLinkAnchors_data();
	void fixedLayoutLinkAnchors();
	void fixedLayoutPaths_data();
	void fixedLayoutPaths();
	void fixedLayoutTextSpacing_data();
	void fixedLayoutTextSpacing();
	void fixedLayoutTabs_data();
	void fixedLayoutTabs();
	void fixedLayoutTabLeaders_data();
	void fixedLayoutTabLeaders();
	void fixedLayoutOutputSafety();
	void fixedLayoutFontConsent();
	void fixedLayoutIdentifierNamespaces();
	void fixedLayoutAffineMath();
	void fixedLayoutClips();
	void writesLinkedFrameFragments();
	void writesSampledImageWidths();
	void writesSeparateListMarkerStyles();
	void writesGroupCompositing_data();
	void writesGroupCompositing();
	void writesListFlowContainers();
	void writesListItemFontBases();
	void preservesDirectionsInsideListContainers();
	void writesTableCellLists();
	void writesSemanticTextContainers();
	void writesRelativeLeading();
	void writesParagraphFontBases();
	void writesImageDescriptionLanguages();
	void packagesExplicitFullFonts();
	void rejectsUnapprovedUnreferencedAndInvalidFonts();
	void recognizesFontsInTableAndNoteRuns();
	void reportsBoundedFontCoverage();
	void distinguishesDefaultIgnorablesFromVisibleFormats();
	void inspectsRunLocalVariationMappings();
	void writesSafeVectorRectangles();
	void writesReflowablePackage();
	void rejectsInvalidInputAndPreservesExistingOutput();
	void writesSemanticInlineRuns();
	void preservesTextLanguages();
	void writesFlatBulletLists();
	void writesNestedStandardBullets();
	void writesCustomBulletSymbols();
	void writesNestedDecimalLists();
	void writesNestedMixedLists();
	void writesLocalDecimalLists();
	void writesBoundedRomanLists();
	void writesBoundedAlphabeticLists();
	void writesParagraphBaseDirections();
	void writesParagraphAlignmentStyles();
	void preservesParagraphSpacingAndIndents();
	void packagesIllustrationsWithAltText();
	void writesInlineImagesWithoutLeakingTokens();
	void writesOwnLineHeadingImages_data();
	void writesOwnLineHeadingImages();
	void writesHeadingBlockFlow_data();
	void writesHeadingBlockFlow();
	void writesTableNoteCalls_data();
	void writesTableNoteCalls();
	void writesNoteBodyBlocks_data();
	void writesNoteBodyBlocks();
	void writesPopupSafeNoteFlow_data();
	void writesPopupSafeNoteFlow();
	void writesInlineCaptionsAsPhrasingContent();
	void writesSemanticTables();
	void writesBodyTableSpans();
	void associatesMergedColumnHeaders();
	void associatesMultipleHeaderTiers();
	void associatesRowHeaders();
	void preservesBreaksAndTextPositions();
	void preservesTabsAsWhitespace();
	void writesSafeTextAppearance();
	void writesParagraphShading();
	void writesAndValidatesDropCaps();
	void writesStyledDropCaps();
	void writesClusterDropCaps();
	void rejectsUnsafeParagraphShading();
	void writesSafeExternalLinks();
	void resolvesInternalLinksAcrossChapters();
	void writesFootnotesAndEndnotes();
	void writesNoteBullets();
	void writesCustomNoteBullets();
	void writesNumberedNotes();
	void writesNoteFrameLinks();
	void writesPublicationDetails();
	void writesDeepMixedLists();
	void mapsAuthoredListDistances();
	void writesTableCharacterSemantics();
	void preservesTableParagraphDistances();
	void writesTableCellAppearance();
	void rejectsInvalidTableCellAppearance();
	void writesResolvedTableBorders();
	void writesVectorTableBorders();
	void writesWholeSidePaginationProofs();
	void writesInterleavedTableBorders();
	void rejectsInvalidTableBorders();
	void rejectsInvalidImageAssets();
	void writesHierarchicalNavigation();
	void splitsTopLevelChaptersIntoSpineFiles();
	void plansConfiguredChapterDepths();
	void preservesLinksAndNotesAtConfiguredDepths();
	void writesExplicitCovers();
	void rejectsInvalidCovers();
};

void EpubExportTests::writesTableCellAppearance()
{
	using namespace EpubExport;
	QTemporaryDir directory; QVERIFY(directory.isValid());
	Book book {"urn:apscribe:table-appearance", "Cell appearance", "en"};
	Block grid {BlockKind::Table};
	grid.table.columns = 2;
	grid.table.headerRows = 1;
	grid.table.rtl = true;
	grid.table.backgroundColor = "#123456";
	grid.table.caption = "Caption & తెలుగు";
	grid.table.cells = {{{{"Name"}}}, {{{"Value"}}}, {{{"Merged العربية"}}, 1, 2}, {{}, 0, 0}};
	for (int index = 0; index < 3; ++index)
		grid.table.cells[index].appearance = TableCellAppearance {
			index == 0 ? QStringLiteral("#abcdef") : QStringLiteral("transparent"), 1.25, 2.5, 3.75, 0, index};
	book.blocks = {grid};
	const auto target = directory.filePath("appearance.epub");
	QVERIFY(writeBook(book, target).exported());
	UnZip zip; QCOMPARE(zip.openArchive(target), UnZip::Ok);
	const auto bytes = archiveEntry(zip, "OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(bytes));
	QVERIFY(bytes.contains("<table dir=\"rtl\" role=\"table\" style=\"background-color: #123456;\">"));
	QVERIFY(bytes.contains("<th role=\"columnheader\" scope=\"col\" style=\"background-color: #abcdef; padding: 1.25pt 2.5pt 3.75pt 0pt; vertical-align: top;\">"));
	QVERIFY(bytes.contains("background-color: transparent; padding: 1.25pt 2.5pt 3.75pt 0pt; vertical-align: middle;"));
	QVERIFY(bytes.contains("<td role=\"cell\" colspan=\"2\" style=\"background-color: transparent; padding: 1.25pt 2.5pt 3.75pt 0pt; vertical-align: bottom;\">"));
	QCOMPARE(bytes.count("padding:"), 3); // No extra cell for a covered slot.
	QVERIFY(bytes.contains(QString::fromUtf8("Merged العربية").toUtf8()));
	zip.closeArchive();
	QCOMPARE(book.blocks[0].table.cells[2].appearance->verticalAlignment, 2);
	QCOMPARE(writeBook(book, target).status, Status::OutputExists);
	book.blocks[0].table.backgroundColor.clear();
	for (auto& cell : book.blocks[0].table.cells) cell.appearance.reset();
	const auto plain = directory.filePath("plain.epub");
	QVERIFY(writeBook(book, plain).exported());
	QCOMPARE(zip.openArchive(plain), UnZip::Ok);
	const auto plainBytes = archiveEntry(zip, "OEBPS/chapter.xhtml");
	QVERIFY(!plainBytes.contains("padding:") && !plainBytes.contains("background-color:") && !plainBytes.contains("vertical-align:"));
}

void EpubExportTests::rejectsInvalidTableCellAppearance()
{
	using namespace EpubExport;
	QTemporaryDir directory; QVERIFY(directory.isValid());
	Book book {"urn:apscribe:table-appearance-invalid", "Invalid appearance", "en"};
	Block grid {BlockKind::Table}; grid.table.columns = 2;
	grid.table.cells = {{{{"Merged"}}, 1, 2, TableCellAppearance()}, {{}, 0, 0}};
	const auto reject = [&] {
		book.blocks = {grid};
		QVERIFY(!validTable(grid.table));
		const auto target = directory.filePath("must-not-exist.epub");
		QCOMPARE(writeBook(book, target).status, Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(target));
	};
	for (const auto& color : {"red", "#123", "#zzzzzz", "#abcdef; color: red", "url(https://example.com/x)", "#112233\n"})
	{
		grid.table.backgroundColor = color; reject(); grid.table.backgroundColor.clear();
		grid.table.cells[0].appearance->backgroundColor = color; reject();
		grid.table.cells[0].appearance = TableCellAppearance();
	}
	for (double value : {-1.0, 1000.01, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()})
		for (auto field : {&TableCellAppearance::topPadding, &TableCellAppearance::rightPadding,
			&TableCellAppearance::bottomPadding, &TableCellAppearance::leftPadding})
		{
			(*grid.table.cells[0].appearance).*field = value; reject();
			grid.table.cells[0].appearance = TableCellAppearance();
		}
	for (int alignment : {-1, 3}) { grid.table.cells[0].appearance->verticalAlignment = alignment; reject(); }
	grid.table.cells[0].appearance = TableCellAppearance();
	grid.table.cells[1].appearance = TableCellAppearance(); reject(); // Hidden covered-cell metadata is not dropped.
	grid.table.cells[1].appearance.reset();
	grid.table.cells[0].appearance = TableCellAppearance {"transparent", 0, 1000, 0, 0, 2};
	QVERIFY(validTable(grid.table));
	book.blocks = {grid};
	QVERIFY(writeBook(book, directory.filePath("bounded.epub")).exported());
}

void EpubExportTests::writesResolvedTableBorders()
{
	using namespace EpubExport;
	QTemporaryDir dir; QVERIFY(dir.isValid());
	Book book {"urn:apscribe:table-borders", "Resolved borders", "en"};
	Block grid {BlockKind::Table}; grid.table.columns = 2; grid.table.headerRows = 1;
	grid.table.cells = {{{{"Name"}}}, {{{"Value"}}}, {{{"Merged తెలుగు"}}, 1, 2}, {{}, 0, 0}};
	const TableEdge dotted {0.75, TableEdgeStyle::Dotted, "#123456"}, dashed {2.5, TableEdgeStyle::Dashed, "#abcdef"};
	for (int index = 0; index < 3; ++index) { grid.table.cells[index].appearance = TableCellAppearance(); grid.table.cells[index].appearance->borders = TableEdges {dotted, dashed, dotted, dashed}; }
	for (bool rtl : {false, true})
	{
		grid.table.rtl = rtl; book.blocks = {grid};
		const auto target = dir.filePath(rtl ? "rtl.epub" : "ltr.epub");
		QVERIFY(validTable(grid.table)); QVERIFY(writeBook(book, target).exported());
		UnZip zip; QCOMPARE(zip.openArchive(target), UnZip::Ok);
		const auto bytes = archiveEntry(zip, "OEBPS/chapter.xhtml"); QVERIFY(isWellFormed(bytes));
		QCOMPARE(bytes.count("border-collapse: collapse; border-spacing: 0; border: none;"), 1);
		QCOMPARE(bytes.count("border-top: 0.75pt dotted #123456;"), 3);
		QCOMPARE(bytes.count("border-right: 2.5pt dashed #abcdef;"), 3);
		QCOMPARE(bytes.count("border-bottom: 0.75pt dotted #123456;"), 3);
		QCOMPARE(bytes.count("border-left: 2.5pt dashed #abcdef;"), 3);
		QCOMPARE(bytes.count("scope=\"col\""), 2); QVERIFY(bytes.contains("colspan=\"2\""));
		QCOMPARE(writeBook(book, target).status, Status::OutputExists);
	}
	for (int index = 0; index < 3; ++index) grid.table.cells[index].appearance->borders = TableEdges();
	book.blocks = {grid}; const auto none = dir.filePath("none.epub"); QVERIFY(writeBook(book, none).exported());
	UnZip zip; QCOMPARE(zip.openArchive(none), UnZip::Ok);
	const auto bytes = archiveEntry(zip, "OEBPS/chapter.xhtml");
	QCOMPARE(bytes.count("border-top: none;"), 3); QVERIFY(!bytes.contains("0pt solid"));
	QVERIFY(grid.table.cells[0].appearance->borders->top == TableEdge());
}

void EpubExportTests::writesVectorTableBorders()
{
	using namespace EpubExport;
	QTemporaryDir directory; QVERIFY(directory.isValid());
	for (bool rtl : {false,true}) {
		TableData table; table.columns = 2; table.headerRows = 1; table.rtl = rtl; table.backgroundColor = "#fff3cd";
		table.cells = {{{{"Name"}}},{{{"Value"}}},{{{"Merged selectable తెలుగు"}},2,1},
			{{{"Short"}}},{{},0,0},{{{"Longer text changes the reflowed row height without moving a border onto the wrong row."}}}};
		for (auto& cell : table.cells) if (cell.rowSpan) { cell.appearance = TableCellAppearance(); cell.appearance->borders = TableEdges(); }
		const int left = rtl ? 1 : 3, right = rtl ? 3 : 1;
		const TableBorderStroke blue{6,"#1464b4",{}}, white{2,"#ffffff",{}}, dash{2,"#b42814",{8,4,2,4}},
			red{3,"#b42814",{}}, deep{5,"#1464b4",{}}, dots{3,"#288c50",{3,6}};
		table.borderArtwork = {{0,0,{blue,white}},{1,0,{blue,white}},{0,right,{dash}},
			{3,left,{red}},{5,left,{deep}},{2,2,{dots}},{5,2,{dots}}};
		const auto reserve = [&](int cell, int side, double width) {
			auto& b = *table.cells[cell].appearance->borders;
			TableEdge* sides[] {&b.top,&b.right,&b.bottom,&b.left};
			*sides[side] = {width,TableEdgeStyle::Solid,"#000000"};
		};
		reserve(0,0,6); reserve(1,0,6); reserve(0,right,2); reserve(1,left,2);
		reserve(2,right,5); reserve(3,left,3); reserve(5,left,5); reserve(2,2,3); reserve(5,2,3);
		QVERIFY(validTable(table));
		Book book{"urn:apscribe:vector-border-test",rtl ? "Semantic Vector Borders RTL" : "Semantic Vector Borders LTR","en"};
		book.preserveTextAppearance = true; Block grid{BlockKind::Table}; grid.table = table; book.blocks = {grid};
		const auto path = directory.filePath(rtl ? "rtl.epub" : "ltr.epub");
		const auto written = writeBook(book,path); QVERIFY2(written.exported(),qPrintable(written.detail));
		UnZip archive; QCOMPARE(archive.openArchive(path),UnZip::Ok);
		const auto bytes = archiveEntry(archive,"OEBPS/chapter.xhtml"); QVERIFY(isWellFormed(bytes));
		QCOMPARE(bytes.count("<table "),1); QCOMPARE(bytes.count("scope=\"col\""),2); QCOMPARE(bytes.count(" rowspan=\"2\""),1);
		QCOMPARE(bytes.count("class=\"scribus-grid-border\""),table.borderArtwork.size());
		QCOMPARE(bytes.count("aria-hidden=\"true\""),table.borderArtwork.size());
		QVERIFY(!bytes.contains("<svg") && bytes.contains("repeating-linear-gradient"));
		QVERIFY(bytes.contains("#b42814 8pt, transparent 8pt, transparent 12pt, #b42814 12pt, #b42814 14pt, transparent 14pt, transparent 18pt"));
		QVERIFY(bytes.contains("border-collapse: separate; border-spacing: 0; border: none;"));
		QVERIFY(bytes.contains("pointer-events: none;")); QVERIFY(!bytes.contains("viewBox"));
		QVERIFY(bytes.contains(QStringLiteral("Merged selectable తెలుగు").toUtf8()));
		QXmlStreamReader opf(archiveEntry(archive,"OEBPS/content.opf")); bool marked = false;
		while (!opf.atEnd()) { opf.readNext(); if (opf.isStartElement() && opf.name() == QLatin1String("item") && opf.attributes().value("href") == QLatin1String("chapter.xhtml")) marked = opf.attributes().value("properties") == QLatin1String("svg"); }
		QVERIFY(!marked); QCOMPARE(writeBook(book,path).status,Status::OutputExists);
		const auto root = qEnvironmentVariable("APSCRIBE_EPUB_VECTOR_BORDER_PROOFS");
		if (!root.isEmpty()) { const auto proof = QDir(root).filePath(rtl ? "writer-rtl.epub" : "writer-ltr.epub"); QVERIFY(!QFileInfo::exists(proof)); QVERIFY(QFile::copy(path,proof)); }
		const auto reject = [&](const TableData& bad) {
			QVERIFY(!validTable(bad)); auto invalid = book; invalid.blocks[0].table = bad;
			const auto target = directory.filePath("invalid.epub"); QCOMPARE(writeBook(invalid,target).status,Status::InvalidInput); QVERIFY(!QFileInfo::exists(target));
		};
		for (int invalid = 0; invalid < 19; ++invalid) {
			auto bad = table; auto& edge = bad.borderArtwork[0]; auto& stroke = edge.strokes[0];
			switch (invalid) {
			case 0: edge.cellIndex = -1; break; case 1: edge.cellIndex = 4; break;
			case 2: edge.side = 4; break; case 3: bad.borderArtwork.append(edge); break;
			case 4: edge.strokes.clear(); break; case 5: edge.strokes.resize(17); break;
			case 6: stroke.width = 0; break; case 7: stroke.width = std::numeric_limits<double>::quiet_NaN(); break;
			case 8: stroke.width = 1000.1; break; case 9: edge.strokes[1].width = 7; break;
			case 10: stroke.color = "#123456; fill:red"; break; case 11: stroke.dashes = {0,1}; break;
			case 12: stroke.dashes = {1,std::numeric_limits<double>::infinity()}; break;
			case 13: stroke.dashes = {1}; break; case 14: stroke.dashes = QVector<double>(66,1); break;
			case 15: stroke.dashes = {10001,1}; break;
			case 16: bad.borderArtwork.append({2,right,{red}}); break; // Overlapping shared paint.
			case 17: bad.cells[0].appearance->borders->top.width = 1; break;
			case 18: bad.cells[0].appearance->borders.reset(); break;
			}
			reject(bad);
		}
		auto optOut = book; optOut.preserveTextAppearance = false;
		QCOMPARE(writeBook(optOut,directory.filePath("opt-out.epub")).status,Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(directory.filePath("opt-out.epub")));
	}
}

void EpubExportTests::writesWholeSidePaginationProofs()
{
	using namespace EpubExport;
	QTemporaryDir directory; QVERIFY(directory.isValid());
	const auto retained = qEnvironmentVariable("APSCRIBE_EPUB_WHOLE_BORDER_PROOFS");
	for (bool rtl : {false,true}) for (int spanMode = 0; spanMode < 3; ++spanMode) for (bool tall : {false,true}) {
		const bool merged = spanMode == 1, wide = spanMode == 2;
		TableData table; table.columns = 2; table.headerRows = 1; table.rtl = rtl; table.backgroundColor = "#fff3cd";
		table.caption = "Selectable whole-side border proof";
		table.cells = {{{{"Name"}}},{{{"Value"}}},{{{"Left origin తెలుగు"}},merged?2:1,1},{{{"Short neighbor"}}},
			merged ? TableCell{{},0,0} : TableCell{{{"End left origin"}}},{{{"Last neighbor"}}}};
		if (wide) { table.cells[2].columnSpan = 2; table.cells[3] = {{},0,0}; table.caption.clear(); }
		if (tall) {
			auto& text = table.cells[2].paragraphs[0].text; text = "Start of tall origin. ";
			for (int word = 1; word <= 200; ++word) text += QString("word%1 ").arg(word);
			text += "End of tall origin.";
			auto& neighbor = table.cells[5].paragraphs[0].text;
			for (int word = 1; word <= 90; ++word) neighbor += QString(" neighbor%1").arg(word);
			neighbor += " End of last neighbor.";
		}
		for (auto& cell : table.cells) if (cell.rowSpan) { cell.appearance = TableCellAppearance(); cell.appearance->borders = TableEdges(); }
		const int left = rtl ? 1 : 3, right = rtl ? 3 : 1;
		const TableBorderStroke blue{6,"#1464b4",{}}, white{2,"#ffffff",{}}, dash{2,"#b42814",{8,4,2,4}}, red{3,"#b42814",{}}, deep{5,"#1464b4",{}}, dots{3,"#288c50",{3,6}};
		table.borderArtwork = {{0,0,{blue,white}},{1,0,{blue,white}},{2,left,{blue,white}},
			{wide?2:3,right,{dash}},{5,right,{dash}},{5,left,{deep}},
			{merged?2:4,2,{dots}},{5,2,{dots}}};
		if (!wide) table.borderArtwork.append({3,left,{red}});
		const auto reserve = [&](int index,int side,double width) {
			auto& b = *table.cells[index].appearance->borders; TableEdge* edges[]{&b.top,&b.right,&b.bottom,&b.left}; *edges[side] = {width,TableEdgeStyle::Solid,"#000000"};
		};
		reserve(0,0,6); reserve(1,0,6); reserve(2,left,6); reserve(wide?2:3,right,2); reserve(5,right,2);
		if (!wide) { reserve(2,right,merged?5:3); reserve(3,left,3); }
		reserve(5,left,5); if (!merged) reserve(4,right,5);
		reserve(merged?2:4,2,3); reserve(5,2,3);
		QVERIFY(validTable(table));
		const QString tag = QString("%1-%2-%3").arg(rtl?"rtl":"ltr",merged?"rowspan":wide?"colspan":"rows",tall?"long":"short");
		Book book{"urn:apscribe:whole-border:"+tag, "Whole Borders "+tag+" "+QDir(retained).dirName(),"en"};
		book.identifier += ":"+QDir(retained).dirName(); book.preserveTextAppearance = true;
		Block grid{BlockKind::Table}; grid.table = table; book.blocks = {grid};
		const auto path = directory.filePath(tag+".epub"); QVERIFY(writeBook(book,path).exported());
		UnZip archive; QCOMPARE(archive.openArchive(path),UnZip::Ok);
		const auto bytes = archiveEntry(archive,"OEBPS/chapter.xhtml"); QVERIFY(isWellFormed(bytes));
		QCOMPARE(bytes.count("<table "),1); QCOMPARE(bytes.count("scope=\"col\""),2);
		QCOMPARE(bytes.count(" rowspan=\"2\""),merged?1:0);
		QCOMPARE(bytes.count(" colspan=\"2\""),wide?1:0);
		QVERIFY(bytes.contains("class=\"scribus-interleaved-grid\""));
		QCOMPARE(bytes.count("class=\"scribus-grid-border\""),table.borderArtwork.size());
		QVERIFY(!bytes.contains("<svg"));
		QVERIFY(bytes.contains("End of tall origin.") == tall);
		QVERIFY(!bytes.contains("<img") && !bytes.contains("<script"));
		QVERIFY(bytes.contains("CSS Grid and display: contents"));
		QXmlStreamReader notices(bytes); int noticeCount = 0;
		while (!notices.atEnd()) {
			notices.readNext();
			if (notices.isStartElement() && notices.attributes().value("class") == QLatin1String("scribus-grid-compatibility-note")) {
				QCOMPARE(notices.attributes().value("dir"),QStringLiteral("ltr"));
				QCOMPARE(notices.attributes().value("lang"),QStringLiteral("en"));
				QCOMPARE(notices.attributes().value("http://www.w3.org/XML/1998/namespace","lang"),QStringLiteral("en"));
				++noticeCount;
			}
		}
		QCOMPARE(noticeCount,wide?2:1);
		QCOMPARE(writeBook(book,path).status,Status::OutputExists);
		archive.closeArchive();
		if (!retained.isEmpty()) { const auto target = QDir(retained).filePath(tag+".epub"); QVERIFY(!QFileInfo::exists(target)); QVERIFY(QFile::copy(path,target)); }
	}
}

void EpubExportTests::writesInterleavedTableBorders()
{
	using namespace EpubExport;
	QTemporaryDir directory; QVERIFY(directory.isValid());
	for (bool rtl : {false,true}) for (bool caption : {false,true}) {
		TableData table; table.columns = 2; table.headerRows = 1; table.rtl = rtl; table.gridBorders = true; table.backgroundColor = "#fff3cd";
		if (caption) table.caption = "Interleaved semantic table";
		table.cells = {{{{"Name"}}},{{{"Value"}}},{{{"Merged selectable తెలుగు. Left spanning text has two readable lines."}},2,1},
			{{{"Short cell"}}},{{},0,0},{{{"Right spanning text changes the reflowed row heights without stretching either the border widths or their dash lengths. It remains selectable."}},2,1},
			{{{"Bottom left. End of semantic table."}}},{{},0,0}};
		for (auto& cell : table.cells) if (cell.rowSpan) { cell.appearance = TableCellAppearance(); cell.appearance->borders = TableEdges(); }
		const int left = rtl ? 1 : 3, right = rtl ? 3 : 1;
		const TableBorderStroke blue{6,"#1464b4",{}}, white{2,"#ffffff",{}}, red{2,"#b42814",{}}, mid{4,"#1464b4",{16,8,4,8}}, green{6,"#288c50",{}};
		table.borderArtwork = {{0,0,{blue,white}},{1,0,{blue,white}},
			{3,left,{red},0,1},{5,left,{mid},0,1},{5,left,{green},1,1}};
		const auto reserve = [&](int index,int side,double width) { auto& b = *table.cells[index].appearance->borders; TableEdge* sides[]{&b.top,&b.right,&b.bottom,&b.left}; *sides[side] = {width,TableEdgeStyle::Solid,"#000000"}; };
		reserve(0,0,6); reserve(1,0,6); reserve(2,right,4); reserve(3,left,2); reserve(5,left,6); reserve(6,right,6);
		QVERIFY(validTable(table));
		Book book{"urn:apscribe:interleaved-grid-test",QString("Interleaved Grid %1 %2").arg(rtl?"RTL":"LTR",caption?"caption":"plain"),"en"};
		book.identifier += rtl ? ":rtl" : ":ltr"; book.identifier += caption ? ":caption" : ":plain";
		const auto proofLabel = qEnvironmentVariable("APSCRIBE_EPUB_INTERLEAVED_PROOFS");
		if (!proofLabel.isEmpty()) { book.identifier += ":"+QDir(proofLabel).dirName(); book.title += " "+QDir(proofLabel).dirName(); }
		book.preserveTextAppearance = true; Block grid{BlockKind::Table}; grid.table = table; book.blocks = {grid};
		const auto path = directory.filePath("proof.epub"); const auto written = writeBook(book,path); QVERIFY2(written.exported(),qPrintable(written.detail));
		UnZip archive; QCOMPARE(archive.openArchive(path),UnZip::Ok);
		const auto bytes = archiveEntry(archive,"OEBPS/chapter.xhtml"); QVERIFY(isWellFormed(bytes));
		QCOMPARE(bytes.count("role=\"table\""),1); QCOMPARE(bytes.count("role=\"columnheader\""),2); QCOMPARE(bytes.count("role=\"cell\""),4);
		QCOMPARE(bytes.count("class=\"scribus-grid-cell-content\""),6); QCOMPARE(bytes.count("aria-rowspan=\"2\""),2);
		QVERIFY(bytes.contains("CSS Grid and display: contents")); QVERIFY(bytes.contains("scope=\"col\""));
		QVERIFY(bytes.contains(QStringLiteral("Merged selectable తెలుగు").toUtf8()));
		const auto css = archiveEntry(archive,"OEBPS/styles.css");
		QVERIFY(css.contains("@supports (display: grid) and (display: contents)"));
		QVERIFY(css.contains("grid-auto-rows: minmax(1em, auto)"));
		QVERIFY(css.contains(".scribus-grid-border { display: none; }"));
		QVERIFY(css.contains("caption.scribus-grid-compatibility-note { display: table-caption; }"));
		QVERIFY(css.contains(".scribus-grid-compatibility-note, caption.scribus-grid-compatibility-note { display: none; }"));
		QCOMPARE(bytes.count("class=\"scribus-grid-border\""),table.borderArtwork.size());
		QVERIFY(!bytes.contains("<svg") && !archiveEntry(archive,"OEBPS/content.opf").contains("properties=\"svg\""));
		QVERIFY(bytes.contains("repeating-linear-gradient(to bottom, #1464b4 0pt, #1464b4 16pt, transparent 16pt, transparent 24pt, #1464b4 24pt, #1464b4 28pt, transparent 28pt, transparent 36pt)"));
		QVERIFY(bytes.contains("linear-gradient(#ffffff, #ffffff), linear-gradient(#1464b4, #1464b4)"));
		QVERIFY(bytes.contains(rtl ? "class=\"scribus-interleaved-grid\" dir=\"rtl\"" : "class=\"scribus-interleaved-grid\" dir=\"ltr\""));
		QVERIFY(!bytes.contains("<script") && !bytes.contains("viewBox") && !bytes.contains("<img"));
		const auto root = qEnvironmentVariable("APSCRIBE_EPUB_INTERLEAVED_PROOFS");
		if (!root.isEmpty()) { const auto target = QDir(root).filePath(QString("writer-%1-%2.epub").arg(rtl?"rtl":"ltr",caption?"caption":"plain")); QVERIFY(!QFileInfo::exists(target)); QVERIFY(QFile::copy(path,target)); }
		QCOMPARE(writeBook(book,path).status,Status::OutputExists);
		for (int bad = 0; bad < 9; ++bad) {
			auto invalid = table;
			switch (bad) {
			case 0: invalid.gridBorders = false; break;
			case 1: invalid.borderArtwork[4].offset = -1; break;
			case 2: invalid.borderArtwork[4].offset = 2; break;
			case 3: invalid.borderArtwork[4].span = -1; break;
			case 4: invalid.borderArtwork[4].span = 2; break;
			case 5: invalid.borderArtwork[4].span = 0; break;
			case 6: invalid.borderArtwork[4].offset = 0; break;
			case 7: invalid.borderArtwork.append({2,right,{mid},1,1}); break;
			case 8: invalid.borderArtwork.clear(); break;
			}
			QVERIFY(!validTable(invalid)); auto rejected = book; rejected.blocks[0].table = invalid;
			const auto noOutput = directory.filePath("invalid.epub"); QCOMPARE(writeBook(rejected,noOutput).status,Status::InvalidInput); QVERIFY(!QFileInfo::exists(noOutput));
		}
		archive.closeArchive(); QVERIFY(QFile::remove(path));
		if (!rtl && caption) {
			auto longBook = book; longBook.identifier += ":long"; longBook.title += " Long";
			longBook.blocks[0].table.cells[2].paragraphs[0].text = "Start of long merged cell. ";
			for (int word = 1; word <= 320; ++word) longBook.blocks[0].table.cells[2].paragraphs[0].text += QString("word%1 ").arg(word);
			longBook.blocks[0].table.cells[2].paragraphs[0].text += "End of long merged cell.";
			const auto longPath = directory.filePath("long.epub"); QVERIFY(writeBook(longBook,longPath).exported());
			if (!root.isEmpty()) QVERIFY(QFile::copy(longPath,QDir(root).filePath("writer-long.epub")));
		}
	}
}

void EpubExportTests::rejectsInvalidTableBorders()
{
	using namespace EpubExport;
	QTemporaryDir dir; QVERIFY(dir.isValid());
	Book book {"urn:apscribe:bad-borders", "Invalid borders", "en"};
	Block base {BlockKind::Table}; base.table.columns = 2;
	base.table.cells = {{{{"One"}}, 1, 1, TableCellAppearance()}, {{{"Two"}}, 1, 1, TableCellAppearance()}};
	for (auto& cell : base.table.cells) cell.appearance->borders = TableEdges();
	const auto reject = [&](const Block& grid) {
		QVERIFY(!validTable(grid.table)); book.blocks = {grid};
		const auto target = dir.filePath("invalid.epub");
		QCOMPARE(writeBook(book, target).status, Status::InvalidInput); QVERIFY(!QFileInfo::exists(target));
	};
	for (auto member : {&TableEdges::top, &TableEdges::right, &TableEdges::bottom, &TableEdges::left})
	{
		for (const TableEdge& edge : QVector<TableEdge> {
			{-1, TableEdgeStyle::Solid, "#123456"}, {1000.1, TableEdgeStyle::Solid, "#123456"},
			{std::numeric_limits<double>::quiet_NaN(), TableEdgeStyle::Solid, "#123456"},
			{std::numeric_limits<double>::infinity(), TableEdgeStyle::Solid, "#123456"},
			{0, TableEdgeStyle::Solid, "#123456"}, {1, TableEdgeStyle::None, "transparent"},
			{1, TableEdgeStyle::Solid, "transparent"}, {1, TableEdgeStyle::Solid, "#123456; color: red"},
			{1, static_cast<TableEdgeStyle>(99), "#123456"}, {0, TableEdgeStyle::None, "#123456"}})
		{
			auto bad = base; (*bad.table.cells[0].appearance->borders).*member = edge; reject(bad);
		}
	}
	auto bad = base; bad.table.cells[1].appearance->borders.reset(); reject(bad);
	bad = base; bad.table.cells[1].appearance.reset(); reject(bad);
	bad = base; bad.table.cells[0].appearance->borders->right = {1, TableEdgeStyle::Solid, "#123456"}; reject(bad);
	bad = base; bad.table.rtl = true; bad.table.cells[0].appearance->borders->left = {1, TableEdgeStyle::Solid, "#123456"}; reject(bad);
	bad = base; bad.table.cells[0].columnSpan = 2; bad.table.cells[1] = {{}, 0, 0, TableCellAppearance()}; reject(bad);
	base.table.cells = {{{{"One"}}, 1, 1, TableCellAppearance()}, {{{"Two"}}, 1, 1, TableCellAppearance()}};
	base.table.columns = 1;
	for (auto& cell : base.table.cells) cell.appearance->borders = TableEdges();
	bad = base; bad.table.cells[0].appearance->borders->bottom = {1, TableEdgeStyle::Solid, "#123456"}; reject(bad);
	base.table.cells.resize(1); base.table.cells[0].appearance->borders->top = {1000, TableEdgeStyle::Solid, "#123456"};
	book.blocks = {base}; QVERIFY(writeBook(book, dir.filePath("boundary.epub")).exported());
}

void EpubExportTests::writesTableCellLists()
{
	using namespace EpubExport;
	QTemporaryDir dir; QVERIFY(dir.isValid());
	for (bool rtl : {false,true}) for (bool appearance : {false,true}) {
		Book book {"urn:apscribe:cell-lists","Semantic cell lists","en"};book.preserveTextAppearance=appearance;
		TableData table;table.columns=2;table.headerRows=1;table.rtl=rtl;
		table.cells={{{{"Name"}}},{{{"Values"}}},{{{"Before"},{"Root"},{"Child"},{"Next"},{"After"}}},{{{"Seven"},{"Eight"}}}};
		auto& p=table.cells[2].paragraphs;
		p[1].listLevel=0;p[1].listLabel=QString(QChar(0x2022));
		p[2].listLevel=1;p[2].ordered=true;p[2].listLabel="IV.";
		p[3].listLevel=0;p[3].listLabel=QString(QChar(0x25c7));
		for (int i=0;i<2;++i) {auto& q=table.cells[3].paragraphs[i];q.listLevel=0;q.ordered=true;q.listLabel=QString::number(7+i)+".";}
		p[2].runs={{InlineKind::Strong,"Child"}};p[2].runs[0].language="te";p[2].runs[0].position=TextPosition::Superscript;
		for(auto& cell:table.cells)for(auto& q:cell.paragraphs)q.direction=rtl?TextDirection::Rtl:TextDirection::Ltr;
		if (appearance) {p[2].metrics.leftIndent=12;p[2].metrics.firstLineIndent=-3;p[2].backgroundColor="#abcdef";p[2].lineHeight=1.4;}
		Block block;block.kind=BlockKind::Table;block.table=table;book.blocks={block};QVERIFY(validTable(table));
		const auto target=dir.filePath(QString("lists-%1-%2.epub").arg(rtl).arg(appearance));
		const auto result=writeBook(book,target);QVERIFY2(result.exported(),qPrintable(result.detail));
		UnZip archive;QCOMPARE(archive.openArchive(target),UnZip::Ok);const auto chapter=archiveEntry(archive,"OEBPS/chapter.xhtml");
		QVERIFY(isWellFormed(chapter));QVERIFY(chapter.contains("<sup>Child</sup>"));QVERIFY(chapter.contains("lang=\"te\""));
		QVERIFY(chapter.contains("scope=\"col\""));QVERIFY(chapter.contains("scribus-table-cell"));
		QStringList labels;QXmlStreamReader xml(chapter);int lists=0,items=0,headers=0;
		while(!xml.atEnd()) {xml.readNext();if(!xml.isStartElement())continue;
			if(xml.name()==QLatin1String("ul")||xml.name()==QLatin1String("ol")){++lists;QCOMPARE(xml.attributes().value("role").toString(),QString("list"));}
			if(xml.name()==QLatin1String("li"))++items;
			if(xml.name()==QLatin1String("th"))++headers;
			if(xml.name()==QLatin1String("bdi")){QCOMPARE(xml.attributes().value("dir").toString(),QString("ltr"));labels<<xml.readElementText();}
		}
		QVERIFY(!xml.hasError());QCOMPARE(lists,3);QCOMPARE(items,5);QCOMPARE(headers,2);
		QCOMPARE(labels,QStringList({QString(QChar(0x2022)),"IV.",QString(QChar(0x25c7)),"7.","8."}));
		QVERIFY(archiveEntry(archive,"OEBPS/styles.css").contains(".scribus-cell-list { list-style: none;"));
		const auto root=qEnvironmentVariable("APSCRIBE_EPUB_TABLE_LIST_WRITER_PROOFS");
		if(!root.isEmpty()){QVERIFY(QDir::isAbsolutePath(root)&&QDir(root).exists());const auto out=QDir(root).filePath(QFileInfo(target).fileName());QVERIFY(!QFileInfo::exists(out));QVERIFY(QFile::copy(target,out));}
		for(int invalid=0;invalid<14;++invalid) {
			auto bad=book;auto& q=bad.blocks[0].table.cells[2].paragraphs[1];
			switch(invalid){
				case 0:q.listLevel=1;break;case 1:q.listLevel=8;break;case 2:q.listLevel=-2;break;
				case 3:q.listLabel.clear();break;case 4:q.listLabel="text bullet";break;case 5:q.text=" ";q.runs.clear();break;
				case 6:q.dropCap={3,0};break;case 7:q.listLabel=QString(QChar(0x19));break;
				case 8:q.listLabel=QString(QChar(0xd800));break;case 9:q.listLevel=-1;break;
				case 10:q.listLevel=-1;q.listLabel.clear();q.ordered=true;break;
				case 11:bad.blocks[0].table.cells[3].paragraphs[0].listLevel=1;break;
				case 12:q.ordered=true;q.listLabel="?";break;
				case 13:q.ordered=true;q.listLabel=QString(513,'1');break;
			}
			QVERIFY(!validTable(bad.blocks[0].table));const auto rejected=dir.filePath(QString("invalid-%1.epub").arg(invalid));
			QCOMPARE(writeBook(bad,rejected).status,Status::InvalidInput);QVERIFY(!QFileInfo::exists(rejected));
		}
		if(appearance){auto bad=book;bad.preserveTextAppearance=false;QCOMPARE(writeBook(bad,dir.filePath("optout.epub")).status,Status::InvalidInput);}
		QFile existing(target);QVERIFY(existing.open(QIODevice::ReadOnly));const auto original=existing.readAll();existing.close();
		QCOMPARE(writeBook(book,target).status,Status::OutputExists);QVERIFY(existing.open(QIODevice::ReadOnly));QCOMPARE(existing.readAll(),original);
	}
}

void EpubExportTests::writesListFlowContainers()
{
	using namespace EpubExport;
	QTemporaryDir temp;QVERIFY(temp.isValid());
	QImage pixels(8,8,QImage::Format_RGB32);pixels.fill(Qt::blue);
	QByteArray png;QBuffer buffer(&png);QVERIFY(buffer.open(QIODevice::WriteOnly));QVERIFY(pixels.save(&buffer,"PNG"));
	for (bool appearance : {false,true}) for (bool rtl : {false,true}) {
		Book book{"urn:apscribe:list-flow",QString("List Flow css%1-rtl%2").arg(appearance).arg(rtl),"en"};book.preserveTextAppearance=appearance;book.chapterSplitLevel=2;
		TextContainer list;list.key="private-list";list.role=ContainerRole::OrderedList;list.listStyle=OrderedStyle::LowerRoman;list.listStart=3;list.direction=rtl ? TextDirection::Rtl : TextDirection::Ltr;
		TextContainer item;item.key="private-item-1";item.role=ContainerRole::ListItem;item.listValue=3;item.listLabel="iii.";item.direction=list.direction;
		if (appearance) item.margins={24,8,0,3,2};
		auto next=item;next.key="private-item-2";next.listValue=4;next.listLabel="iv.";
		book.images={{png,"image/png"}};
		book.blocks={{BlockKind::Heading,"Chapter one",1},{BlockKind::Paragraph,"Before తెలుగు"},{BlockKind::Image,"Blue square"},
			{BlockKind::Table},{BlockKind::Heading,"Member heading",2},{BlockKind::BulletItem,"Nested member list"},
			{BlockKind::Paragraph,"After العربية"},{BlockKind::Paragraph,"Next item"},{BlockKind::Heading,"Chapter two",1}};
		book.blocks[2].imageIndex=0;book.blocks[3].table.columns=1;book.blocks[3].table.cells={{{{"Semantic cell"}}}};
		book.blocks[5].startsList=true;
		for (int i=1;i<=6;++i) {book.blocks[i].containers={list,item};book.blocks[i].direction=list.direction;}
		book.blocks[7].containers={list,next};book.blocks[7].direction=list.direction;
		for (int i : {1,6,7}) book.blocks[i].anchorFragment=true;
		const auto root=qEnvironmentVariable("APSCRIBE_EPUB_LIST_FLOW_PROOFS");
		if (!root.isEmpty()) QVERIFY(QDir::isAbsolutePath(root)&&QDir(root).exists());
		const auto path=QDir(root.isEmpty()?temp.path():root).filePath(QString("writer-css%1-rtl%2.epub").arg(appearance).arg(rtl));
		QVERIFY(!QFileInfo::exists(path));const auto written=writeBook(book,path);QVERIFY2(written.exported(),qPrintable(written.detail));
		UnZip zip;QCOMPARE(zip.openArchive(path),UnZip::Ok);
		const auto chapter=archiveEntry(zip,"OEBPS/chapter.xhtml"),second=archiveEntry(zip,"OEBPS/chapter-2.xhtml");
		QVERIFY(isWellFormed(chapter));QVERIFY(isWellFormed(second));QVERIFY(archiveEntry(zip,"OEBPS/chapter-3.xhtml").isEmpty());
		QVERIFY(chapter.contains("Member heading"));QVERIFY(!chapter.contains("Chapter two"));QVERIFY(second.contains("Chapter two"));
		QCOMPARE(chapter.count("scribus-flow-labelled"),2);QCOMPARE(chapter.count("scribus-flow-label\""),2);
		QVERIFY(chapter.contains("start=\"3\""));QVERIFY(chapter.contains("type=\"i\""));QVERIFY(chapter.contains("value=\"3\""));QVERIFY(chapter.contains("value=\"4\""));
		QVERIFY(!chapter.contains("private-"));QVERIFY(chapter.contains("Semantic cell"));QVERIFY(archiveEntry(zip,"OEBPS/styles.css").contains(".scribus-flow-label"));
		QVERIFY(archiveEntry(zip,"OEBPS/styles.css").contains(".scribus-flow-list.scribus-authored-list"));
		QVERIFY(archiveEntry(zip,"OEBPS/styles.css").contains("position: absolute; right: 100%;"));
		QVERIFY(chapter.contains("<bdi dir=\"ltr\" class=\"scribus-flow-label\""));
		QXmlStreamReader xml(chapter);QStringList stack;int tables=0,figures=0,items=0,memberHeadings=0;
		while (!xml.atEnd()) {
			xml.readNext();if (xml.isStartElement()) {
				const auto name=xml.name().toString();
				if (name=="li") {QVERIFY(!stack.isEmpty()&&(stack.last()=="ol"||stack.last()=="ul"));++items;}
				if (name=="table"||name=="figure"||name=="h2") {
					QVERIFY(stack.contains("li"));QVERIFY(!stack.contains("p"));
					if(name=="table")++tables;else if(name=="figure")++figures;else ++memberHeadings;
				}
				stack.append(name);
			} else if (xml.isEndElement()) {QVERIFY(!stack.isEmpty());stack.removeLast();}
		}
		QVERIFY(!xml.hasError());QCOMPARE(tables,1);QCOMPARE(figures,1);QCOMPARE(memberHeadings,1);QCOMPARE(items,3);
		zip.closeArchive();QFile file(path);QVERIFY(file.open(QIODevice::ReadOnly));const auto bytes=file.readAll();file.close();
		QCOMPARE(writeBook(book,path).status,Status::OutputExists);QVERIFY(file.open(QIODevice::ReadOnly));QCOMPARE(file.readAll(),bytes);
		auto invalid=book;invalid.blocks[3].containers.removeLast();const auto rejected=temp.filePath(QString("bad-%1-%2.epub").arg(appearance).arg(rtl));
		QCOMPARE(writeBook(invalid,rejected).status,Status::InvalidInput);QVERIFY(!QFileInfo::exists(rejected));
	}
	Book deep{"urn:apscribe:list-flow-deep","Deep list flow","en"};
	QVector<TextContainer> path;
	for(int depth=0;depth<maxListDepth;++depth) {
		TextContainer list;list.key=QString("deep-list%1").arg(depth);list.role=ContainerRole::OrderedList;
		TextContainer item;item.key=QString("deep-item%1").arg(depth);item.role=ContainerRole::ListItem;item.listValue=1;
		path<<list<<item;Block paragraph{BlockKind::Paragraph,QString("Depth %1").arg(depth)};
		paragraph.containers=path;paragraph.anchorFragment=true;deep.blocks.append(paragraph);
	}
	Block table{BlockKind::Table};table.containers=path;table.table.columns=1;table.table.cells={{{{"Deep cell"}}}};deep.blocks.append(table);
	const auto deepOutput=temp.filePath("deep-list.epub");QVERIFY(writeBook(deep,deepOutput).exported());
	UnZip deepZip;QCOMPARE(deepZip.openArchive(deepOutput),UnZip::Ok);
	const auto chapter=archiveEntry(deepZip,"OEBPS/chapter.xhtml");QVERIFY(isWellFormed(chapter));
	QVERIFY(chapter.contains("1.1.1.1.1.1.1.1.</bdi>"));QCOMPARE(chapter.count("scribus-flow-labelled"),maxListDepth-1);
	QCOMPARE(chapter.count("<ol"),maxListDepth);QVERIFY(chapter.contains("Deep cell"));
}

void EpubExportTests::writesListItemFontBases()
{
	using namespace EpubExport; QTemporaryDir dir; QVERIFY(dir.isValid());
	for (int parentPoints : {8,24}) for (bool ordered : {false,true}) for (bool rtl : {false,true}) {
		const int childPoints=parentPoints==8?24:8;
		const auto tag=QString("size%1-ordered%2-rtl%3").arg(parentPoints).arg(ordered).arg(rtl);
		Book book {"urn:apscribe:list-font:"+tag,"List Font Bases "+tag,"en"};book.preserveTextAppearance=true;
		TextContainer root;root.key="root-list";root.role=ordered?ContainerRole::OrderedList:ContainerRole::BulletList;root.direction=rtl?TextDirection::Rtl:TextDirection::Ltr;
		TextContainer item;item.key="root-item";item.role=ContainerRole::ListItem;item.direction=root.direction;item.listValue=ordered?1:0;
		item.listLabel=ordered?QString("1."):QString(QChar(0x2022));item.baseFontSize=parentPoints;item.margins.leftIndent=12;
		auto childList=root;childList.key="child-list";auto child=item;child.key="child-item";child.baseFontSize=childPoints;child.listLabel=ordered?QString("1.1."):QString(QChar(0x2022));
		auto next=item;next.key="next-root";next.baseFontSize=10;next.listValue=ordered?2:0;next.listLabel=ordered?QString("2."):QString(QChar(0x2022));
		book.blocks={{BlockKind::Paragraph,"Parent"},{BlockKind::Paragraph,"Child before"},{BlockKind::Table},{BlockKind::Paragraph,"Child after"},{BlockKind::Paragraph,"Next root"}};
		book.blocks[0].containers={root,item};book.blocks[0].baseFontSize=parentPoints;
		for(int i=1;i<4;++i)book.blocks[i].containers={root,item,childList,child};
		book.blocks[1].baseFontSize=childPoints;book.blocks[3].baseFontSize=childPoints;
		book.blocks[2].table.columns=1;book.blocks[2].table.cells={{{{"Independent cell"}}}};book.blocks[2].table.cells[0].paragraphs[0].baseFontSize=12;
		book.blocks[4].containers={root,next};book.blocks[4].baseFontSize=10;
		const auto path=dir.filePath(tag+".epub");const auto written=writeBook(book,path);QVERIFY2(written.exported(),qPrintable(written.detail));
		UnZip zip;QCOMPARE(zip.openArchive(path),UnZip::Ok);const auto xml=archiveEntry(zip,"OEBPS/chapter.xhtml");QVERIFY(isWellFormed(xml));
		QVector<QString> itemStyles;QXmlStreamReader reader(xml);
		while(!reader.atEnd()) {reader.readNext();if(reader.isStartElement()&&reader.name()==QLatin1String("li"))itemStyles.append(reader.attributes().value("style").toString());}
		QVERIFY(!reader.hasError());QCOMPARE(itemStyles.size(),3);
		for(int i=0;i<3;++i) {QVERIFY(itemStyles[i].contains(QString("font-size:%1pt").arg(QList<int>{parentPoints,childPoints,10}[i])));QVERIFY(itemStyles[i].contains("margin-left"));}
		QVERIFY(xml.contains("Independent cell"));zip.closeArchive();QCOMPARE(writeBook(book,path).status,Status::OutputExists);
		const auto reject=[&](const Book& invalid) {const auto target=dir.filePath("invalid.epub");QCOMPARE(writeBook(invalid,target).status,Status::InvalidInput);QVERIFY(!QFileInfo::exists(target));};
		for(double points:{-1.0,0.01,1000.01,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()}) {
			auto bad=book;for(auto& block:bad.blocks)for(auto& box:block.containers)if(box.role==ContainerRole::ListItem)box.baseFontSize=points;reject(bad);
		}
		auto plain=book;plain.preserveTextAppearance=false;
		for(auto& block:plain.blocks) {block.baseFontSize=0;for(auto& cell:block.table.cells)for(auto& p:cell.paragraphs)p.baseFontSize=0;for(auto& box:block.containers)box.margins={};}
		reject(plain); // Container-only appearance must not leak into reader-default mode.
		for(auto& block:plain.blocks)for(auto& box:block.containers)box.baseFontSize=0;
		const auto plainPath=dir.filePath(tag+"-plain.epub");QVERIFY(writeBook(plain,plainPath).exported());
		QCOMPARE(zip.openArchive(plainPath),UnZip::Ok);QVERIFY(!archiveEntry(zip,"OEBPS/chapter.xhtml").contains("font-size:"));zip.closeArchive();
		const auto proofRoot=qEnvironmentVariable("APSCRIBE_EPUB_LIST_FONT_PROOFS");
		if(!proofRoot.isEmpty()) {QVERIFY(QDir(proofRoot).exists());QVERIFY(QFile::copy(path,QDir(proofRoot).filePath(tag+"-writer.epub")));QVERIFY(QFile::copy(plainPath,QDir(proofRoot).filePath(tag+"-writer-plain.epub")));}
	}
}

void EpubExportTests::preservesDirectionsInsideListContainers()
{
	using namespace EpubExport; QTemporaryDir dir; QVERIFY(dir.isValid());
	QImage pixels(8,8,QImage::Format_RGB32);pixels.fill(Qt::blue);QByteArray png;QBuffer buffer(&png);QVERIFY(buffer.open(QIODevice::WriteOnly));QVERIFY(pixels.save(&buffer,"PNG"));
	for(bool parentRtl:{false,true})for(bool childRtl:{false,true}) {
		const auto childDirection=childRtl?TextDirection::Rtl:TextDirection::Ltr;
		TextContainer list;list.key="outer-list";list.role=ContainerRole::OrderedList;list.direction=parentRtl?TextDirection::Rtl:TextDirection::Ltr;
		TextContainer item;item.key="outer-item";item.role=ContainerRole::ListItem;item.listValue=1;item.direction=list.direction;
		Book book{QString("urn:list-direction:%1:%2").arg(parentRtl).arg(childRtl),"List child direction","en"};
		book.images={{png,"image/png"}};
		book.blocks={{BlockKind::Heading,"Group heading",2},{BlockKind::Paragraph,QString::fromUtf8("ABC العربية (123)")},
			{BlockKind::Image,"Blue image"},{BlockKind::BulletItem,"Member list",0,{},true},{BlockKind::Table},{BlockKind::Paragraph,"After member list"}};
		book.blocks[2].imageIndex=0;book.blocks[2].caption="English caption";
		book.blocks[4].table.columns=1;book.blocks[4].table.rtl=childRtl;book.blocks[4].table.cells={{{{"Semantic cell"}}}};
		book.blocks[4].table.cells[0].paragraphs[0].direction=childDirection;
		for(auto& block:book.blocks) {block.direction=childDirection;block.containers={list,item};}
		const auto path=dir.filePath(QString("dir%1-%2.epub").arg(parentRtl).arg(childRtl));QVERIFY(writeBook(book,path).exported());
		UnZip zip;QCOMPARE(zip.openArchive(path),UnZip::Ok);const auto xml=archiveEntry(zip,"OEBPS/chapter.xhtml");QVERIFY(isWellFormed(xml));zip.closeArchive();
		QXmlStreamReader reader(xml);QStringList directions;int checked=0;
		while(!reader.atEnd()) {
			reader.readNext();if(reader.isStartElement()) {
				const auto authored=reader.attributes().value("dir").toString();
				const auto inherited=directions.isEmpty()?QString("ltr"):directions.last();const auto effective=authored.isEmpty()?inherited:authored;
				directions.append(effective);const auto name=reader.name();const auto classes=reader.attributes().value("class");
				if(name==QLatin1String("h2")||name==QLatin1String("p")||name==QLatin1String("figure")||name==QLatin1String("figcaption")||
					name==QLatin1String("img")||name==QLatin1String("table")||
					((name==QLatin1String("ul")||name==QLatin1String("li"))&&!classes.contains(QLatin1String("scribus-flow")))) {
					if(effective!=(childRtl?QString("rtl"):QString("ltr")))qWarning()<<"Direction mismatch"<<parentRtl<<childRtl<<name<<classes<<authored;
					QCOMPARE(effective,childRtl?QString("rtl"):QString("ltr"));++checked;
				}
			} else if(reader.isEndElement()) {QVERIFY(!directions.isEmpty());directions.removeLast();}
		}
		QVERIFY(!reader.hasError());QVERIFY(directions.isEmpty());QVERIFY(checked>=9);
		const auto root=qEnvironmentVariable("APSCRIBE_EPUB_LIST_FONT_PROOFS");
		if(!root.isEmpty())QVERIFY(QFile::copy(path,QDir(root).filePath(QString("direction-parent%1-child%2-writer.epub").arg(parentRtl).arg(childRtl))));
	}
}

void EpubExportTests::writesSemanticTextContainers()
{
	using namespace EpubExport;
	QTemporaryDir files; QVERIFY(files.isValid());
	Book book {"container-proof", "Semantic boxes", "en"}; book.preserveTextAppearance = true;
	TextContainer outer; outer.key = "private/<opaque>";
	outer.appearance.backgroundColor = "#336699"; outer.fillOpacity = 0.5; outer.borderOpacity = 0.25;
	outer.appearance.topPadding = 4; outer.appearance.rightPadding = 6; outer.appearance.bottomPadding = 8; outer.appearance.leftPadding = 10;
	TableEdge edge {2, TableEdgeStyle::Solid, "#112233"}; outer.appearance.borders = TableEdges{edge, edge, edge, edge}; outer.cornerRadius = 3;
	TextContainer inner; inner.key = "nested"; inner.appearance.backgroundColor = "#ffeecc";
	book.blocks = {{BlockKind::Heading, "Chapter one", 1}, {BlockKind::Paragraph, QString::fromUtf8("Selectable తెలుగు العربية")},
		{BlockKind::BulletItem, "Parent"}, {BlockKind::BulletItem, "Child"}, {BlockKind::Table},
		{BlockKind::Heading, "Chapter two", 1}, {BlockKind::Paragraph, "After boxes"}};
	book.blocks[2].startsList = true; book.blocks[3].startsList = true; book.blocks[3].listLevel = 1;
	book.blocks[4].table.columns = 1; book.blocks[4].table.cells = {{{{QStringLiteral("Semantic cell")}}}};
	for (auto& block : book.blocks) block.containers = {outer};
	for (int i = 1; i < 4; ++i) book.blocks[i].containers.append(inner);
	const auto output = files.filePath("containers.epub"); const auto written = writeBook(book, output);
	QVERIFY2(written.exported(), qPrintable(written.detail));
	UnZip zip; QCOMPARE(zip.openArchive(output), UnZip::Ok);
	const auto first = archiveEntry(zip, "OEBPS/chapter.xhtml"), second = archiveEntry(zip, "OEBPS/chapter-2.xhtml");
	QVERIFY(isWellFormed(first)); QVERIFY(isWellFormed(second));
	QCOMPARE(first.count("class=\"scribus-text-container\""), 2); QCOMPARE(second.count("class=\"scribus-text-container\""), 1);
	QVERIFY(first.contains("rgba(51, 102, 153, 0.5)")); QVERIFY(first.contains("padding: 4pt 6pt 8pt 10pt;"));
	QVERIFY(first.contains("border-top: 2pt solid rgba(17, 34, 51, 0.25);")); QVERIFY(first.contains("border-radius: 3pt;"));
	QVERIFY(first.contains("<li>Child</li>")); QVERIFY(first.contains("Semantic cell"));
	QVERIFY(!first.contains("private/") && !second.contains("private/") && !archiveEntry(zip, "OEBPS/styles.css").contains("private/"));
	zip.closeArchive();
	auto bad = book; bad.preserveTextAppearance = false;
	QCOMPARE(writeBook(bad, files.filePath("off.epub")).status, Status::InvalidInput);
	bad = book; bad.blocks[1].containers[0].appearance.topPadding = std::numeric_limits<double>::quiet_NaN();
	QCOMPARE(writeBook(bad, files.filePath("nan.epub")).status, Status::InvalidInput);
	bad = book; bad.blocks[1].containers[0].appearance.backgroundColor = "red; background-image:url(file:///private)";
	QCOMPARE(writeBook(bad, files.filePath("css.epub")).status, Status::InvalidInput);
	bad = book; bad.blocks[1].containers[0].fillOpacity = 2;
	QCOMPARE(writeBook(bad, files.filePath("opacity.epub")).status, Status::InvalidInput);
	bad = book; bad.blocks[1].containers[0].key = "different-root";
	QCOMPARE(writeBook(bad, files.filePath("repeated.epub")).status, Status::InvalidInput);
	bad = book; bad.blocks[1].containers.append(outer);
	QCOMPARE(writeBook(bad, files.filePath("duplicate.epub")).status, Status::InvalidInput);
	bad = book; bad.blocks[1].containers[0].appearance.leftPadding += 1;
	QCOMPARE(writeBook(bad, files.filePath("inconsistent.epub")).status, Status::InvalidInput);
	Book empty {"empty-painted", "Empty painted box", "en"}; empty.preserveTextAppearance = true;
	empty.blocks = {{BlockKind::Paragraph}}; empty.blocks[0].containers = {outer};
	QVERIFY(writeBook(empty, files.filePath("empty.epub")).exported());
	const auto original = QFileInfo(output).size(); QCOMPARE(writeBook(book, output).status, Status::OutputExists); QCOMPARE(QFileInfo(output).size(), original);
	for (const auto& name : {"off", "nan", "css", "opacity", "repeated", "duplicate", "inconsistent"}) QVERIFY(!QFileInfo::exists(files.filePath(QString(name) + ".epub")));
	// Authored paragraph distances still apply with appearance off. They must
	// be shared once around promoted content, never copied onto each fragment.
	Book flow {"paragraph-flow", "Paragraph flow", "en"};
	TextContainer spacing; spacing.key = "flow"; spacing.paragraphFlow = true; spacing.margins = {18, 7, 0, 6, 3};
	flow.blocks = {{BlockKind::Paragraph, "Before"}, {BlockKind::Table}, {BlockKind::Paragraph, "After"}};
	flow.blocks[1].table.columns = 1; flow.blocks[1].table.cells = {{{{"Semantic cell"}}}};
	for (auto& part : flow.blocks) part.containers = {spacing};
	flow.blocks[0].anchorFragment = true; flow.blocks[0].metrics.firstLineIndent = -4;
	flow.blocks[2].anchorFragment = true;
	const auto flowPath = files.filePath("flow.epub"); QVERIFY(writeBook(flow, flowPath).exported());
	QVERIFY(zip.openArchive(flowPath) == UnZip::Ok);
	const auto flowXml = archiveEntry(zip, "OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(flowXml)); QCOMPARE(flowXml.count("margin-left: 18pt"), 1);
	QCOMPARE(flowXml.count("margin-top: 6pt"), 1); QCOMPARE(flowXml.count("text-indent:-4.000000pt"), 1);
	QCOMPARE(flowXml.count("scribus-anchor-fragment"), 2); QVERIFY(flowXml.contains("Semantic cell"));
	QVERIFY(archiveEntry(zip, "OEBPS/styles.css").contains("p.scribus-anchor-fragment { margin-top: 0; margin-bottom: 0; }")); zip.closeArchive();
	for (int invalid = 0; invalid < 6; ++invalid) {
		auto changed = flow;
		if (invalid == 0) changed.blocks[0].containers[0].margins.leftIndent = std::numeric_limits<double>::quiet_NaN();
		if (invalid == 1) changed.blocks[0].containers[0].margins.firstLineIndent = 1;
		if (invalid == 2) changed.blocks[0].containers[0].paragraphFlow = false;
		if (invalid == 3) changed.blocks[0].containers[0].appearance.backgroundColor = "#abcdef";
		if (invalid == 4) changed.blocks[1].anchorFragment = true;
		if (invalid == 5) for (auto& part : changed.blocks) part.containers[0].margins.leftIndent = 10001;
		const auto failedPath = files.filePath(QString("invalid-flow-%1.epub").arg(invalid));
		QCOMPARE(writeBook(changed, failedPath).status, Status::InvalidInput); QVERIFY(!QFileInfo::exists(failedPath));
	}
}

void EpubExportTests::writesRelativeLeading()
{
	using namespace EpubExport;
	QTemporaryDir dir; QVERIFY(dir.isValid());
	Book book {"relative-leading", "Relative Leading Proof", "en"}; book.preserveTextAppearance = true;
	book.blocks = {{BlockKind::Heading, "Relative leading", 1}, {BlockKind::Paragraph, "Selectable body1"},
		{BlockKind::BulletItem, "List leading"}, {BlockKind::Table}};
	book.blocks[0].lineHeight = 1.75; book.blocks[1].lineHeight = 1.5; book.blocks[2].lineHeight = 1.25;
	book.blocks[1].runs = {{InlineKind::Plain, "Selectable body"}, {InlineKind::Plain, "1"}};
	book.blocks[1].runs[1].noteTarget = "leading-note";
	book.blocks[3].table.columns = 1; book.blocks[3].table.cells = {{{{"Cell leading"}}}};
	book.blocks[3].table.cells[0].paragraphs[0].lineHeight = 2.25;
	Note note; note.key = "leading-note"; note.label = "1"; note.paragraphs = {{"Note leading"}};
	note.paragraphs[0].lineHeight = 1.2; book.notes = {note};
	const auto path = dir.filePath("leading.epub"); QVERIFY(writeBook(book, path).exported());
	UnZip zip; QVERIFY(zip.openArchive(path) == UnZip::Ok);
	const auto xml = archiveEntry(zip, "OEBPS/chapter.xhtml"); QVERIFY(isWellFormed(xml));
	for (const auto& value : {"line-height:1.75", "line-height:1.5", "line-height:1.25", "line-height:2.25", "line-height:1.2"}) QVERIFY(xml.contains(value));
	QVERIFY(xml.contains("Cell leading") && xml.contains("Note leading")); zip.closeArchive();
	for (int context = 0; context < 4; ++context) for (const double value : {-1.0, 0.01, 101.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
		auto bad = book;
		if (context == 0) bad.blocks[0].lineHeight = value;
		if (context == 1) bad.blocks[2].lineHeight = value;
		if (context == 2) bad.blocks[3].table.cells[0].paragraphs[0].lineHeight = value;
		if (context == 3) bad.notes[0].paragraphs[0].lineHeight = value;
		const auto invalid = dir.filePath("invalid.epub"); QCOMPARE(writeBook(bad, invalid).status, Status::InvalidInput); QVERIFY(!QFileInfo::exists(invalid));
	}
	auto bad = book; bad.blocks[3].lineHeight = 1.5;
	QCOMPARE(writeBook(bad, dir.filePath("table-block.epub")).status, Status::InvalidInput);
	const auto root = qEnvironmentVariable("APSCRIBE_EPUB_LEADING_PROOFS");
	if (!root.isEmpty()) { const auto kept = QDir(root).filePath("writer-leading.epub"); QVERIFY(QDir::isAbsolutePath(root)); QVERIFY(QFile::copy(path, kept)); }
}

void EpubExportTests::writesParagraphFontBases()
{
	using namespace EpubExport;
	QTemporaryDir dir; QVERIFY(dir.isValid());
	Book book {"font-base", "Paragraph font bases", "en"}; book.preserveTextAppearance = true;
	book.blocks = {{BlockKind::Heading, "Opening heading", 1}, {BlockKind::Paragraph, "Body1"},
		{BlockKind::BulletItem, "Bullet"}, {BlockKind::Table}};
	book.blocks[0].baseFontSize = 12; book.blocks[0].dropCap = {2, 2.5};
	book.blocks[1].baseFontSize = 24; book.blocks[1].lineHeight = 1.5;
	book.blocks[1].runs = {{InlineKind::Plain, "Body"}, {InlineKind::Plain, "1"}};
	book.blocks[1].runs[1].noteTarget = "font-note";
	book.blocks[1].runs[0].appearance.size = 18; // A local override must not redefine the parent base.
	book.blocks[2].baseFontSize = 8;
	book.blocks[3].table.columns = 1; book.blocks[3].table.cells = {{{{"Cell"}, {"Cell list"}}}};
	book.blocks[3].table.cells[0].paragraphs[0].baseFontSize = 14;
	book.blocks[3].table.cells[0].paragraphs[1].baseFontSize = 9;
	book.blocks[3].table.cells[0].paragraphs[1].listLevel = 0;
	book.blocks[3].table.cells[0].paragraphs[1].listLabel = QString(QChar(0x2022));
	Note note; note.key = "font-note"; note.label = "1"; note.paragraphs = {{"Note"}};
	note.paragraphs[0].baseFontSize = 10; book.notes = {note};
	const auto path = dir.filePath("font-base.epub"); QVERIFY(writeBook(book, path).exported());
	UnZip zip; QCOMPARE(zip.openArchive(path), UnZip::Ok);
	const auto xml = archiveEntry(zip, "OEBPS/chapter.xhtml"); QVERIFY(isWellFormed(xml));
	QMap<int, QString> baseTags;
	QString bodyStyle;
	QXmlStreamReader reader(xml);
	while (!reader.atEnd()) {
		reader.readNext();
		if (!reader.isStartElement()) continue;
		if (reader.name() == QLatin1String("h1") || reader.name() == QLatin1String("p") || reader.name() == QLatin1String("li")) {
			const auto style = reader.attributes().value("style").toString();
			for (int size : {8, 9, 10, 12, 14, 24}) if (style.contains(QString("font-size:%1pt").arg(size))) {
				baseTags.insert(size, reader.name().toString());
				if (size == 24) bodyStyle = style;
			}
		}
	}
	QVERIFY(!reader.hasError());
	QCOMPARE(baseTags.size(), 6); QCOMPARE(baseTags.value(12), QString("h1")); QCOMPARE(baseTags.value(8), QString("li"));
	for (int size : {9, 10, 14, 24}) QCOMPARE(baseTags.value(size), QString("p"));
	QVERIFY(xml.contains("font-size: 18pt")); QVERIFY(xml.contains("font-size:10pt"));
	QVERIFY(bodyStyle.contains("line-height:1.5")); zip.closeArchive();
	QCOMPARE(writeBook(book, path).status, Status::OutputExists);
	const auto reject = [&](const Book& bad) { const auto invalid = dir.filePath("invalid.epub");
		QCOMPARE(writeBook(bad, invalid).status, Status::InvalidInput); QVERIFY(!QFileInfo::exists(invalid)); };
	for (int context = 0; context < 5; ++context)
		for (double points : {-1.0, 0.01, 1000.01, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
			auto bad = book;
			if (context == 0) bad.blocks[0].baseFontSize = points;
			if (context == 1) bad.blocks[2].baseFontSize = points;
			if (context == 2) bad.blocks[3].table.cells[0].paragraphs[0].baseFontSize = points;
			if (context == 3) bad.blocks[3].table.cells[0].paragraphs[1].baseFontSize = points;
			if (context == 4) bad.notes[0].paragraphs[0].baseFontSize = points;
			reject(bad);
		}
	auto bad = book; bad.blocks[3].baseFontSize = 12; reject(bad);
	bad = book; bad.preserveTextAppearance = false; reject(bad);
	for (auto& block : book.blocks) { block.baseFontSize = 0; block.dropCap = {}; block.lineHeight = 0;
		for (auto& run : block.runs) run.appearance = {};
		for (auto& cell : block.table.cells) for (auto& p : cell.paragraphs) p.baseFontSize = 0; }
	book.notes[0].paragraphs[0].baseFontSize = 0; book.preserveTextAppearance = false;
	const auto plain = dir.filePath("plain.epub"); QVERIFY(writeBook(book, plain).exported());
	QCOMPARE(zip.openArchive(plain), UnZip::Ok); QVERIFY(!archiveEntry(zip, "OEBPS/chapter.xhtml").contains("font-size:")); zip.closeArchive();
	QVERIFY(validBaseFontSize(0)); QVERIFY(validBaseFontSize(0.1)); QVERIFY(validBaseFontSize(1000));
	const auto root = qEnvironmentVariable("APSCRIBE_EPUB_FONT_BASE_PROOFS");
	if (!root.isEmpty()) { QVERIFY(QDir(root).exists()); QVERIFY(QFile::copy(path, QDir(root).filePath("writer-font-base.epub"))); }
}

void EpubExportTests::writesStyledDropCaps()
{
	using namespace EpubExport;
	QTemporaryDir dir; QVERIFY(dir.isValid());
	const auto root = qEnvironmentVariable("APSCRIBE_EPUB_DROPCAP_STYLE_PROOFS");
	Book book {"urn:apscribe:styled-initials", "Styled initials", "en"}; book.preserveTextAppearance = true;
	TextAppearance red; red.family = "Test Face"; red.color = "#a02040"; red.tracking = 0.1; red.underline = true;
	TextAppearance blue = red; blue.color = "#0044bb"; blue.underline = false; blue.strike = true; blue.italic = true;
	Block body {BlockKind::Paragraph, "Opening intact text"}; body.dropCap = {3, 2.5, red};
	Block heading {BlockKind::Heading, "Another intact heading", 1}; heading.dropCap = {3, 2.5, blue};
	Block table {BlockKind::Table}; table.table.columns = 1; table.table.cells = {{{{"Cell intact text"}}}};
	table.table.cells[0].paragraphs[0].dropCap = {3, 2.5, red};
	NoteParagraph note {"Note intact text"}; note.dropCap = {3, 2.5, blue};
	InlineRun call {InlineKind::Plain, "1"}; call.noteTarget = "n";
	book.blocks = {body, heading, table, {BlockKind::Paragraph, "1", 0, {call}}}; book.notes = {{"n", "1", false, {note}}};
	QCOMPARE(usedFontFaces(book).size(), 2);
	const auto path = dir.filePath("styled.epub"); QVERIFY(writeBook(book, path).exported());
	UnZip zip; QCOMPARE(zip.openArchive(path), UnZip::Ok);
	const auto css = archiveEntry(zip, "OEBPS/styles.css");
	QCOMPARE(css.count("initial-letter: 3; }"), 2); // Equal geometry, distinct appearances.
	QCOMPARE(css.count("color: #a02040;"), 1); QCOMPARE(css.count("color: #0044bb;"), 1);
	QVERIFY(css.contains("text-decoration: underline;")); QVERIFY(css.contains("text-decoration: line-through;"));
	QVERIFY(css.contains("text-transform: none;")); QVERIFY(css.contains("font-variant: normal;"));
	QVERIFY(css.contains("letter-spacing: 0.1em;")); QVERIFY(!css.contains("font-size: 0"));
	QByteArray xml; for (const auto& name : zip.fileList()) if (name.endsWith(".xhtml")) { const auto data = archiveEntry(zip, name); QVERIFY(isWellFormed(data)); xml += data; }
	QVERIFY(xml.contains("Opening intact text</p>")); QVERIFY(xml.contains("Another intact heading</h1>"));
	QVERIFY(xml.contains("Cell intact text</p>")); QVERIFY(xml.contains("Note intact text</p>"));
	QVERIFY(!xml.contains("<svg")); QVERIFY(!xml.contains("<img")); zip.closeArchive();
	QCOMPARE(writeBook(book, path).status, Status::OutputExists);
	if (!root.isEmpty()) QVERIFY(QFile::copy(path, QDir(root).filePath("writer-styled.epub")));
	// Same effect/geometry on different hosts must not share the wrong size.
	book.blocks[0].baseFontSize = 12; book.blocks[1].baseFontSize = 24;
	book.blocks[2].table.cells[0].paragraphs[0].baseFontSize = 10; book.notes[0].paragraphs[0].baseFontSize = 18;
	book.blocks[0].runs = {{InlineKind::Plain, book.blocks[0].text}};
	book.blocks[0].runs[0].appearance.size = 36; // Large native effect run, not the host's sizing base.
	const auto sized = dir.filePath("styled-bases.epub"); QVERIFY(writeBook(book, sized).exported());
	QCOMPARE(zip.openArchive(sized), UnZip::Ok); const auto sizedCss = archiveEntry(zip, "OEBPS/styles.css");
	for (int points : {30,36,54,72}) QVERIFY(sizedCss.contains(QString("font-size: %1pt;").arg(points).toUtf8()));
	QCOMPARE(sizedCss.count("initial-letter: 3; }"), 4); zip.closeArchive();
	if (!root.isEmpty()) QVERIFY(QFile::copy(sized, QDir(root).filePath("writer-styled-bases.epub")));
	for (int scope = 0; scope < 3; ++scope) for (int fault = 0; fault < 11; ++fault) {
		auto bad = book; auto& cap = scope == 0 ? bad.blocks[0].dropCap : scope == 1 ? bad.blocks[2].table.cells[0].paragraphs[0].dropCap : bad.notes[0].paragraphs[0].dropCap;
		if (fault == 0) cap.appearance.size = 12;
		if (fault == 1) cap.appearance.color = "red;display:none";
		if (fault == 2) cap.appearance.tracking = std::numeric_limits<double>::quiet_NaN();
		if (fault == 3) cap.appearance.family = "Bad\nFace";
		if (fault == 4) cap.lines = 0;
		if(fault==5)cap.hangLimit=std::numeric_limits<double>::infinity();
		if(fault==6)cap.hangAdvance=std::numeric_limits<double>::quiet_NaN();
		if(fault==7){cap.lines=0;cap.hangLimit=24;cap.hangAdvance=.5;}
		if(fault==8)cap.hangLimit=-1;
		if(fault==9){cap.hangLimit=24;cap.hangAdvance=257;}
		if(fault==10)cap.hangLimit=24;
		const auto out = dir.filePath("invalid.epub"); QCOMPARE(writeBook(bad, out).status, Status::InvalidInput); QVERIFY(!QFileInfo::exists(out));
	}
	// A face used only by an initial must be embeddable, but its CSS-selected
	// typographic unit must not get a fabricated complete coverage result.
	book.blocks = {body}; book.notes.clear(); book.fonts = {{EpubFontFixture::make(), "Test Face", false, false, true}};
	QVERIFY(fontAssetsValidationError(book).isEmpty());
	const auto warnings = fontCoverageWarnings(book);
	QVERIFY(std::any_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-coverage-incomplete"; }));
	QVERIFY(std::none_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-missing-glyphs"; }));
	QVERIFY(writeBook(book, dir.filePath("styled-font.epub")).exported());
}

void EpubExportTests::writesClusterDropCaps()
{
	using namespace EpubExport;
	const QStringList samples{QStringLiteral("Opening intact text"),QStringLiteral("E\u0301lan intact text"),QStringLiteral("క్షి intact text"),QStringLiteral("క్\u200dషి intact text"),QStringLiteral("క్\u200cషి intact text"),QStringLiteral("العربية intact text"),QStringLiteral("“Opening intact text"),QStringLiteral(" \tOpening intact text")};
	QTemporaryDir dir;QVERIFY(dir.isValid());const auto root=qEnvironmentVariable("APSCRIBE_EPUB_CLUSTER_INITIAL_PROOFS");
	for(int scope=0;scope<5;++scope)for(int sample=0;sample<samples.size();++sample)for(bool rtl:{false,true}){
		const auto text=samples[sample];const int end=dropCapInitialEnd(text);QVERIFY(end>0);DropCap cap{3,2.5};cap.preserveCluster=true;cap.appearance.color="#a02040";cap.appearance.family="Test Face";
		Book book{"urn:apscribe:cluster-initial","Whole cluster initial","en"};book.preserveTextAppearance=true;
		Block body{scope==1?BlockKind::Heading:BlockKind::Paragraph,text,scope==1?1:0};body.dropCap=cap;body.baseFontSize=12;body.direction=rtl?TextDirection::Rtl:TextDirection::Ltr;
		// Deliberately split a valid Unicode combining sequence between equal
		// semantic/style runs: the emitted initial must still be one shaping box.
		body.runs={{InlineKind::Strong,text.left(1)},{InlineKind::Strong,text.mid(1)}};
		body.runs[0].appearance.family="Test Face";body.runs[0].appearance.size=36;body.runs[1].appearance.family="Body Face";body.runs[1].appearance.size=12;
		if(scope<2)book.blocks={body};
		else{TableParagraph p;p.text=text;p.dropCap=cap;p.baseFontSize=12;p.direction=body.direction;p.runs={{InlineKind::Strong,text.left(1)},{InlineKind::Strong,text.mid(1)}};
			p.runs[0].appearance.family="Test Face";p.runs[0].appearance.size=36;p.runs[1].appearance.family="Body Face";p.runs[1].appearance.size=12;
			if(scope==2){Block table{BlockKind::Table};table.table.columns=1;TableCell cell;cell.paragraphs={p};table.table.cells={cell};book.blocks={table};}
			else{Note note;note.key="note";note.label="1";note.endnote=scope==4;NoteParagraph n;n.text=text;n.dropCap=cap;n.baseFontSize=12;n.direction=p.direction;n.runs=p.runs;note.paragraphs={n};book.notes={note};InlineRun call;call.text="1";call.noteTarget="note";Block owner{BlockKind::Paragraph,"1"};owner.runs={call};book.blocks={owner};}
		}
		const auto tag=QString("scope%1-sample%2-rtl%3").arg(scope).arg(sample).arg(rtl),path=dir.filePath(tag+".epub");
		const auto written=writeBook(book,path);QVERIFY2(written.exported(),qPrintable(written.detail));UnZip zip;QCOMPARE(zip.openArchive(path),UnZip::Ok);const auto xml=archiveEntry(zip,scope==4?"OEBPS/notes.xhtml":"OEBPS/chapter.xhtml");QVERIFY(isWellFormed(xml));QXmlStreamReader reader(xml);QString initial,plain;int count=0;while(!reader.atEnd()){reader.readNext();if(reader.isStartElement()&&reader.attributes().value("class")=="scribus-dropcap-initial"){initial=reader.readElementText(QXmlStreamReader::IncludeChildElements);plain+=initial;++count;}else if(reader.isCharacters())plain+=reader.text();}
		QVERIFY(!reader.hasError());QCOMPARE(count,1);QCOMPARE(initial,text.left(end));QVERIFY(plain.contains(text));const auto css=archiveEntry(zip,"OEBPS/styles.css");QVERIFY(css.contains(".scribus-dropcap-initial"));QVERIFY(!css.contains("::first-letter"));QVERIFY(css.contains("font-size: 36pt;"));zip.closeArchive();
		QXmlStreamReader layout(xml);QStringList parents;bool inInitial=false;int initialDepth=0;
		while(!layout.atEnd()){layout.readNext();if(layout.isStartElement()){
			if(layout.attributes().value("class")=="scribus-dropcap-initial"){QVERIFY(!parents.isEmpty());QVERIFY(parents.last()=="p"||parents.last()=="h1");inInitial=true;initialDepth=parents.size();}
			if(inInitial)QVERIFY(!layout.attributes().value("style").contains(QStringLiteral("font-size:")));
			parents.append(layout.name().toString());
		}else if(layout.isEndElement()){parents.removeLast();if(parents.size()==initialDepth)inInitial=false;}}
		QVERIFY(!layout.hasError());
		if(scope<2){QCOMPARE(book.blocks[0].text,text);QCOMPARE(book.blocks[0].runs[0].text,text.left(1));QCOMPARE(book.blocks[0].runs[1].text,text.mid(1));}
		if(!root.isEmpty())QVERIFY(QFile::copy(path,QDir(root).filePath(tag+".epub")));
	}
	Block bad{BlockKind::Paragraph,QStringLiteral("E\u0301lan")};bad.dropCap={3,0};bad.dropCap.preserveCluster=true;bad.runs={{InlineKind::Strong,"E"},{InlineKind::Emphasis,QStringLiteral("\u0301lan")}};
	Book rejected{"urn:apscribe:split-initial","Split initial semantics","en"};rejected.blocks={bad};const auto path=dir.filePath("bad.epub");QCOMPARE(writeBook(rejected,path).status,Status::InvalidInput);QVERIFY(!QFileInfo::exists(path));QCOMPARE(rejected.blocks[0].runs[1].kind,InlineKind::Emphasis);
}

void EpubExportTests::writesAndValidatesDropCaps()
{
	using namespace EpubExport;
	QTemporaryDir dir; QVERIFY(dir.isValid());
	Book book {"urn:apscribe:dropcaps", "Drop caps", "en"}; book.preserveTextAppearance = true;
	Block heading {BlockKind::Heading, "Opening", 1}; heading.dropCap = {2, 1.25};
	Block body {BlockKind::Paragraph, QString::fromUtf8("క్షి E\u0301 😀 text 1")};
	body.dropCap = {3, 2.5}; body.backgroundColor = "#fff3cd";
	body.runs = {{InlineKind::Strong, QString::fromUtf8("క్షి E\u0301 😀 text ")}, {InlineKind::Plain, "1"}};
	body.runs[1].noteTarget = "n";
	Block rtl {BlockKind::Paragraph, QString::fromUtf8("العربية 123")}; rtl.dropCap = {4, 0}; rtl.direction = TextDirection::Rtl;
	Block table {BlockKind::Table}; table.table.columns = 1; table.table.cells = {{{{"Cell content"}}}};
	table.table.cells[0].paragraphs[0].dropCap = {2, 1.25};
	NoteParagraph note {"Note text"}; note.dropCap = {3, 2.5};
	book.notes = {{"n", "1", false, {note}}};
	book.blocks = {heading, body, rtl, table};
	const auto path = dir.filePath("dropcaps.epub"); QVERIFY(writeBook(book, path).exported());
	UnZip zip; QCOMPARE(zip.openArchive(path), UnZip::Ok);
	const auto css = archiveEntry(zip, "OEBPS/styles.css");
	QVERIFY(css.contains(".dc-3-2_500000::first-letter { float: left; font-size: 3em; line-height: 1; margin-right: 2.500000pt; -webkit-initial-letter: 3; initial-letter: 3; }"));
	QVERIFY(css.contains(".dc-4-0_000000[dir=rtl]::first-letter { float: right; margin-right: 0; margin-left: 0.000000pt; }"));
	QVERIFY(css.contains("clear: both;")); QCOMPARE(css.count(".dc-2-1_250000::first-letter"), 1);
	QByteArray all;
	for (const auto& name : zip.fileList()) if (name.endsWith(".xhtml")) { auto data = archiveEntry(zip, name); QVERIFY(isWellFormed(data)); all += data; }
	QVERIFY(all.contains(QString::fromUtf8("క్షి E\u0301 😀 text ").toUtf8()));
	QVERIFY(all.contains("scribus-table-cell scribus-align-left scribus-dropcap dc-2-1_250000"));
	QVERIFY(all.contains("class=\"scribus-dropcap-table\" style=\"width: 100%; table-layout: fixed;"));
	QVERIFY(all.contains("role=\"doc-noteref\"")); QVERIFY(all.contains("role=\"doc-backlink\""));
	QCOMPARE(book.blocks[1].text, body.text); QCOMPARE(writeBook(book, path).status, Status::OutputExists);
	zip.closeArchive();
	const auto reject = [&](Book bad) { const auto p = dir.filePath("invalid.epub"); QCOMPARE(writeBook(bad, p).status, Status::InvalidInput); QVERIFY(!QFileInfo::exists(p)); };
	for (const DropCap cap : {DropCap{-1, 0}, {1, 0}, {100, 0}, {0, 1}, {3, -1}, {3, 1001}, {3, std::numeric_limits<double>::infinity()}, {3, std::numeric_limits<double>::quiet_NaN()}}) {
		auto bad = book; bad.blocks[1].dropCap = cap; reject(bad);
		bad = book; bad.blocks[3].table.cells[0].paragraphs[0].dropCap = cap; reject(bad);
		bad = book; bad.notes[0].paragraphs[0].dropCap = cap; reject(bad);
	}
	auto bad = book; bad.blocks[3].dropCap = {2, 0}; reject(bad);
	bad = book; bad.blocks[2].kind = BlockKind::BulletItem; reject(bad);
	bad = book; bad.notes[0].paragraphs[0].listLevel = 0; reject(bad);
	QVERIFY(validDropCap({99, 1000})); QVERIFY(validDropCap({0, 0}));
	for (auto& block : book.blocks) { block.dropCap = {}; for (auto& cell : block.table.cells) for (auto& p : cell.paragraphs) p.dropCap = {}; }
	for (auto& n : book.notes) for (auto& p : n.paragraphs) p.dropCap = {};
	QVERIFY(writeBook(book, dir.filePath("plain.epub")).exported());
	QCOMPARE(zip.openArchive(dir.filePath("plain.epub")), UnZip::Ok);
	QVERIFY(!archiveEntry(zip, "OEBPS/styles.css").contains("dropcap"));
	QVERIFY(!archiveEntry(zip, "OEBPS/chapter.xhtml").contains("scribus-dropcap-table"));
	zip.closeArchive();
	QImage pixels(2,2,QImage::Format_RGB32); pixels.fill(Qt::blue);
	QByteArray png; QBuffer buffer(&png); QVERIFY(buffer.open(QIODevice::WriteOnly)); QVERIFY(pixels.save(&buffer,"PNG"));
	InlineRun image {InlineKind::Plain,QString(QChar::ObjectReplacementCharacter),0,"Blue inline image"};
	for (bool heading : {false,true}) for (bool rtl : {false,true}) {
		const QString prefix=rtl ? QString::fromUtf8("العربية ") : QString::fromUtf8("క్షి E\u0301 ");
		Block mixed {heading ? BlockKind::Heading : BlockKind::Paragraph,prefix+image.text+" tail",heading ? 1 : 0,
			{{InlineKind::Strong,prefix},image,{InlineKind::Plain," tail"}}};
		mixed.dropCap={3,2.5}; mixed.direction=rtl ? TextDirection::Rtl : TextDirection::Ltr;
		Book inlineBook {"urn:apscribe:dropcap-inline","Drop cap inline image","en"};
		inlineBook.preserveTextAppearance=true; inlineBook.blocks={mixed}; inlineBook.images={{png,"image/png"}};
		const auto output=dir.filePath(QString("inline-%1-%2.epub").arg(heading).arg(rtl));
		QVERIFY(writeBook(inlineBook,output).exported()); QCOMPARE(zip.openArchive(output),UnZip::Ok);
		QByteArray xml; for (const auto& name:zip.fileList()) if(name.endsWith(".xhtml")) xml+=archiveEntry(zip,name);
		QVERIFY(xml.contains("scribus-dropcap")); QVERIFY(xml.contains("<img "));
		QVERIFY(xml.contains(prefix.toUtf8())); QVERIFY(!xml.contains(QString(QChar::ObjectReplacementCharacter).toUtf8()));
		QCOMPARE(writeBook(inlineBook,output).status,Status::OutputExists); zip.closeArchive();
		for (const auto& first : {QString(),QString(" \t"),QString(QChar(0x201c)),QString(QChar(0x200d))}) {
			auto bad=inlineBook; bad.blocks[0].text=first+image.text+" tail";
			bad.blocks[0].runs={{InlineKind::Plain,first},image,{InlineKind::Plain," tail"}}; reject(bad);
		}
		auto bad=inlineBook; bad.blocks[0].runs.removeAt(1); reject(bad); // No unresolved image token.
	}
}

void EpubExportTests::writesParagraphShading()
{
	using namespace EpubExport;
	QTemporaryDir dir; QVERIFY(dir.isValid());
	Book book {"urn:apscribe:paragraph-shading", "Paragraph shading", "en"};
	book.preserveTextAppearance = true;
	Block heading {BlockKind::Heading, "Chapter one", 1}; heading.backgroundColor = "#d1e7ff";
	Block body {BlockKind::Paragraph, "Body 1", 0, {{InlineKind::Plain, "Body "}, {InlineKind::Plain, "1"}}};
	body.runs[1].noteTarget = "shade-note"; body.backgroundColor = "#fff3cd"; body.metrics.spaceAfter = 3;
	Block empty {BlockKind::Paragraph, ""}; empty.backgroundColor = "#eeeeee";
	Block parent {BlockKind::BulletItem, "Parent"}; parent.startsList = true; parent.backgroundColor = "#d1e7ff";
	Block child {BlockKind::BulletItem, "Child"}; child.listLevel = 1; child.startsList = true;
	Block sibling {BlockKind::BulletItem, "Sibling"}; sibling.backgroundColor = "#fff3cd";
	Block table {BlockKind::Table}; table.table.columns = 1; table.table.cells = {{{{"Cell", TextDirection::Rtl, TextAlignment::Right, {}, {}, "#d1e7dd"}, {"", TextDirection::Ltr, TextAlignment::Left, {}, {}, "#eeeeee"}}}};
	Block second = heading; second.text = "Chapter two"; second.backgroundColor = "#f8d7da";
	book.blocks = {heading, body, empty, parent, child, sibling, table, second, {BlockKind::Paragraph, "After"}};
	NoteParagraph note {"Note తెలుగు"}; note.backgroundColor = "#d1e7dd";
	NoteParagraph noteParent {"Note parent"}; noteParent.listLevel = 0; noteParent.backgroundColor = "#f8d7da";
	NoteParagraph noteChild {"Note child"}; noteChild.listLevel = 1;
	book.notes = {{"shade-note", "1", false, {note, noteParent, noteChild}}};
	const auto target = dir.filePath("shading.epub"); QVERIFY(writeBook(book, target).exported());
	UnZip zip; QCOMPARE(zip.openArchive(target), UnZip::Ok);
	QByteArray combined;
	for (const auto& name : zip.fileList())
		if (name.startsWith("OEBPS/") && name.endsWith(".xhtml")) { const auto data = archiveEntry(zip, name); QVERIFY(isWellFormed(data)); combined += data; }
	QVERIFY(combined.contains("background-color: #d1e7ff;"));
	QVERIFY(combined.contains("background-color: #f8d7da;"));
	QVERIFY(combined.contains("margin-bottom:3.000000pt; background-color: #fff3cd;"));
	QVERIFY(combined.contains("<p style=\"background-color: #eeeeee; min-height: 1em;\"/>") ||
		combined.contains("<p style=\"background-color: #eeeeee; min-height: 1em;\"></p>"));
	QVERIFY(combined.contains("<div class=\"scribus-list-paragraph\" style=\"background-color: #d1e7ff;\">Parent</div><ul"));
	QVERIFY(combined.contains("<li style=\"list-style-position: outside;\"><div class=\"scribus-list-paragraph\""));
	QVERIFY(!combined.contains("Child</div>")); // Unshaded child stays outside the shaded parent's wrapper.
	QVERIFY(combined.contains("<div class=\"scribus-list-paragraph\" style=\"background-color: #fff3cd;\">Sibling</div>"));
	QVERIFY(combined.contains("role=\"doc-noteref\"")); QVERIFY(combined.contains("role=\"doc-backlink\""));
	QCOMPARE(book.blocks[3].backgroundColor, QStringLiteral("#d1e7ff"));
	QCOMPARE(writeBook(book, target).status, Status::OutputExists);
	zip.closeArchive();
	for (auto& block : book.blocks) {
		block.backgroundColor.clear();
		for (auto& cell : block.table.cells) for (auto& p : cell.paragraphs) p.backgroundColor.clear();
	}
	for (auto& n : book.notes) for (auto& p : n.paragraphs) p.backgroundColor.clear();
	const auto plain = dir.filePath("no-shading.epub"); QVERIFY(writeBook(book, plain).exported());
	QCOMPARE(zip.openArchive(plain), UnZip::Ok);
	for (const auto& name : zip.fileList()) if (name.endsWith(".xhtml")) {
		const auto data = archiveEntry(zip, name); QVERIFY(!data.contains("background-color:") && !data.contains("scribus-list-paragraph"));
	}
}

void EpubExportTests::rejectsUnsafeParagraphShading()
{
	using namespace EpubExport;
	QTemporaryDir dir; QVERIFY(dir.isValid());
	Book base {"urn:apscribe:unsafe-shading", "Unsafe shading", "en"};
	Block body {BlockKind::Paragraph, "Call 1", 0, {{InlineKind::Plain, "Call "}, {InlineKind::Plain, "1"}}};
	body.runs[1].noteTarget = "n";
	Block table {BlockKind::Table}; table.table.columns = 1; table.table.cells = {{{{"Cell"}}}};
	base.blocks = {body, table}; base.notes = {{"n", "1", false, {{"Note"}}}};
	const auto reject = [&](const Book& book) { const auto path = dir.filePath("no-file.epub"); QCOMPARE(writeBook(book, path).status, Status::InvalidInput); QVERIFY(!QFileInfo::exists(path)); };
	for (const QString& color : {QStringLiteral("red"), QStringLiteral("#fff"), QStringLiteral("#112233; color:red"), QStringLiteral("url(https://example.com)"), QStringLiteral("#123456\n"), QString(QChar(0xd800))})
	{
		auto bad = base; bad.blocks[0].backgroundColor = color; reject(bad);
		bad = base; bad.blocks[1].table.cells[0].paragraphs[0].backgroundColor = color; reject(bad);
		bad = base; bad.notes[0].paragraphs[0].backgroundColor = color; reject(bad);
	}
	auto bad = base; bad.blocks[1].backgroundColor = "#ffffff"; reject(bad); // No hidden paragraph colour on a table block.
	QVERIFY(!validParagraphBackground("None")); QVERIFY(validParagraphBackground("")); QVERIFY(validParagraphBackground("transparent"));
}

void EpubExportTests::writesImageDescriptionLanguages()
{
	using namespace EpubExport;
	for (const auto& tag : {"", "te", "te-IN", "ar", "en-US", "zh-Hant-TW", "de-CH-1901", "en-u-ca-gregory", "x-proof", "i-klingon"})
		QVERIFY2(validImageAltLanguage(tag), tag);
	for (const auto& tag : {"English language", "te_IN", "te\n", " te", "te-", "en-a", "en-a-foo-a-bar", "sl-rozaj-rozaj", "x", "en-123456789", "t", "te<script>"})
		QVERIFY2(!validImageAltLanguage(tag), tag);
	QVERIFY(!validImageAltLanguage(QString::fromUtf8("Ka")));
	QTemporaryDir temp; QVERIFY(temp.isValid());
	QImage pixels(2, 2, QImage::Format_RGB32); pixels.fill(Qt::blue);
	QByteArray png; QBuffer buffer(&png); QVERIFY(buffer.open(QIODevice::WriteOnly)); QVERIFY(pixels.save(&buffer, "PNG"));
	Book book {"urn:test:alt-language", "English publication", "en"};
	book.images = {{png, "image/png"}};
	InlineRun image {InlineKind::Plain, QString(QChar::ObjectReplacementCharacter), 0, QString::fromUtf8("తెలుగు చిత్రం")};
	image.imageAltLanguage = "te";
	image.caption = "English caption";
	Block standalone {BlockKind::Image, image.imageAlt}; standalone.imageIndex = 0; standalone.imageAltLanguage = "te-IN";
	book.blocks = {{BlockKind::Paragraph, "English before " + image.text + " English after", 0,
		{{InlineKind::Plain, "English before "}, image, {InlineKind::Plain, " English after"}}}, standalone};
	const auto path = temp.filePath("language.epub"); QVERIFY(writeBook(book, path).exported());
	UnZip zip; QCOMPARE(zip.openArchive(path), UnZip::Ok);
	const auto bytes = archiveEntry(zip, "OEBPS/chapter.xhtml");
	QVERIFY(bytes.contains("lang=\"en\" xml:lang=\"en\""));
	QXmlStreamReader xml(bytes); int images = 0;
	while (!xml.atEnd()) {
		xml.readNext();
		if (!xml.isStartElement()) continue;
		if (xml.name() == QLatin1String("img")) {
			const QString tag = images++ == 0 ? "te" : "te-IN";
			QCOMPARE(xml.attributes().value("lang"), tag);
			QCOMPARE(xml.attributes().value("http://www.w3.org/XML/1998/namespace", "lang"), tag);
		} else if (xml.name() != QLatin1String("html")) QVERIFY(!xml.attributes().hasAttribute("lang"));
	}
	QVERIFY(!xml.hasError()); QCOMPARE(images, 2); zip.closeArchive();
	book.blocks[0].runs[1].imageAltLanguage.clear(); book.blocks[1].imageAltLanguage.clear();
	QVERIFY(writeBook(book, temp.filePath("inherit.epub")).exported());
	QCOMPARE(zip.openArchive(temp.filePath("inherit.epub")), UnZip::Ok);
	QCOMPARE(archiveEntry(zip, "OEBPS/chapter.xhtml").count("xml:lang="), 1); zip.closeArchive();
	book.blocks[0].runs[1].imageAltLanguage = "te_IN";
	QVERIFY(!writeBook(book, temp.filePath("invalid.epub")).exported());
	QVERIFY(!QFileInfo::exists(temp.filePath("invalid.epub")));
}

void EpubExportTests::packagesExplicitFullFonts()
{
	using namespace EpubExport;
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	const auto data = EpubFontFixture::make(QStringLiteral("Test ' \\ Face"), 0x0100);
	const QString source = directory.filePath(QStringLiteral("Private name & తెలుగు.ttf"));
	QFile file(source);
	QVERIFY(file.open(QIODevice::WriteOnly)); QCOMPARE(file.write(data), data.size()); file.close();
	QVERIFY(!readFont(source, QStringLiteral("Test ' \\ Face"), false, false, false).ready());
	const auto read = readFont(source, QStringLiteral("Test ' \\ Face"), false, false, true);
	QVERIFY2(read.ready(), qPrintable(read.detail));
	QCOMPARE(read.font->data, data);
	auto book = sampleBook();
	book.preserveTextAppearance = true;
	InlineRun run {InlineKind::Plain, book.blocks[1].text};
	run.appearance.family = read.font->family;
	run.appearance.size = 12;
	book.blocks[1].runs = {run};
	book.fonts = {*read.font};
	const QString destination = directory.filePath(QStringLiteral("Fonts.epub"));
	QVERIFY(writeBook(book, destination).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(destination), UnZip::Ok);
	QVERIFY(archive.fileList().contains("OEBPS/fonts/font-1.ttf"));
	QCOMPARE(archiveEntry(archive, "OEBPS/fonts/font-1.ttf"), data);
	const auto manifest = archiveEntry(archive, "OEBPS/content.opf");
	QVERIFY(isWellFormed(manifest));
	QVERIFY(manifest.contains("id=\"font-1\" href=\"fonts/font-1.ttf\" media-type=\"font/ttf\""));
	QVERIFY(manifest.contains("prefix=\"ibooks: http://vocabulary.itunes.apple.com/rdf/ibooks/vocabulary-extensions-1.0/\""));
	QCOMPARE(manifest.count("<meta property=\"ibooks:specified-fonts\">true</meta>"), 1);
	const auto css = archiveEntry(archive, "OEBPS/styles.css");
	QVERIFY(css.contains("@font-face { font-family: 'Test \\27  \\5c  Face';"));
	QVERIFY(css.contains("src: url('fonts/font-1.ttf') format('truetype'); font-weight: 400; font-style: normal;"));
	QVERIFY(!manifest.contains("Private")); QVERIFY(!css.contains("Private"));
	QVERIFY(!manifest.contains(source.toUtf8())); QVERIFY(!css.contains(source.toUtf8()));
	QVERIFY(!archive.fileList().contains("META-INF/encryption.xml")); // No unimplemented obfuscation claim.
	archive.closeArchive();
	QCOMPARE(writeBook(book, destination).status, Status::OutputExists);
	QVERIFY(file.open(QIODevice::ReadOnly)); QCOMPARE(file.readAll(), data); file.close();
	QCOMPARE(book.fonts[0].data, data); // OS/2/other original bytes are never rewritten.
	book.fonts.clear();
	const auto defaultPath = directory.filePath("No fonts.epub");
	QVERIFY(writeBook(book, defaultPath).exported());
	QCOMPARE(archive.openArchive(defaultPath), UnZip::Ok);
	QVERIFY(!archiveEntry(archive, "OEBPS/styles.css").contains("@font-face"));
	QVERIFY(!archiveEntry(archive, "OEBPS/content.opf").contains("ibooks:")); // Even with appearance on: no unembedded-font claim.
	for (const auto& name : archive.fileList()) QVERIFY(!name.startsWith("OEBPS/fonts/"));
	archive.closeArchive();
	book.preserveTextAppearance = false;
	QVERIFY(writeBook(book, directory.filePath("Default appearance.epub")).exported());
	QCOMPARE(archive.openArchive(directory.filePath("Default appearance.epub")), UnZip::Ok);
	QVERIFY(!archiveEntry(archive, "OEBPS/content.opf").contains("ibooks:"));
}

void EpubExportTests::rejectsUnapprovedUnreferencedAndInvalidFonts()
{
	using namespace EpubExport;
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	auto book = sampleBook();
	book.preserveTextAppearance = true;
	book.blocks[1].runs = {{InlineKind::Plain, book.blocks[1].text}};
	book.blocks[1].runs[0].appearance.family = "Test Face";
	const FontAsset good {EpubFontFixture::make(), "Test Face", false, false, true};
	QVERIFY2(fontValidationError(good).isEmpty(), qPrintable(fontValidationError(good)));
	book.fonts = {good};
	auto reject = [&](const QString& name) {
		const auto path = directory.filePath(name + ".epub");
		QCOMPARE(writeBook(book, path).status, Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(path));
		QVERIFY(QDir(directory.path()).entryList({".scribus-epub-*"}, QDir::Dirs | QDir::Hidden | QDir::NoDotAndDotDot).isEmpty());
		book.fonts = {good};
	};
	book.fonts[0].licenceConfirmed = false; reject("not-confirmed");
	book.fonts[0].data = EpubFontFixture::make("Test Face", 2); reject("restricted");
	book.fonts[0].data = EpubFontFixture::make("Test Face", 4); reject("preview-print-not-implemented");
	book.fonts[0].data = "invalid"; reject("malformed");
	book.fonts[0].family = "Incorrect family"; reject("wrong-family");
	book.fonts[0].bold = true; reject("wrong-style");
	book.fonts.append(good); reject("duplicate-binding");
	book.fonts.fill(good, EpubFont::maxBookFonts + 1); reject("too-many-fonts");
	book.fonts[0].data = QByteArray(EpubFont::maxFontBytes + 1, 'x'); reject("oversized-font");
	book.fonts[0].data = EpubFontFixture::make("Test Face", 0, false, false, true); reject("invalid-cff-engine-check");
	book.preserveTextAppearance = false; reject("appearance-off"); book.preserveTextAppearance = true;
	book.blocks[1].runs[0].appearance.family = "Other"; reject("not-referenced");
	book.blocks[1].runs[0].appearance.family = "Test Face";
	QVERIFY(!readFont(QStringLiteral("relative.ttf"), "Test Face", false, false, true).ready());
	QVERIFY(!readFont(directory.filePath("missing.ttf"), "Test Face", false, false, true).ready());
	for (bool bold : {false, true}) for (bool italic : {false, true})
	{
		book.fonts = {{EpubFontFixture::make("Test Face", 0, bold, italic), "Test Face", bold, italic, true}};
		book.blocks[1].runs[0].appearance.bold = bold;
		book.blocks[1].runs[0].appearance.italic = italic;
		QVERIFY(writeBook(book, directory.filePath(QStringLiteral("face-%1-%2.epub").arg(bold).arg(italic))).exported());
	}
}

void EpubExportTests::recognizesFontsInTableAndNoteRuns()
{
	using namespace EpubExport;
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	const FontAsset font {EpubFontFixture::make(), "Test Face", false, false, true};
	TableRun styled {InlineKind::Plain, "Cell"};
	styled.appearance.family = font.family;
	TableParagraph paragraph {styled.text}; paragraph.runs = {styled};
	Block table; table.kind = BlockKind::Table; table.table.columns = 1; table.table.cells = {{{paragraph}}};
	auto book = sampleBook(); book.blocks = {table}; book.fonts = {font}; book.preserveTextAppearance = true;
	QVERIFY(writeBook(book, directory.filePath("table-font.epub")).exported());
	InlineRun call {InlineKind::Plain, "1"}; call.noteTarget = "note";
	book.blocks = {{BlockKind::Paragraph, call.text, 0, {call}}};
	NoteParagraph note {styled.text}; note.runs = {styled};
	book.notes = {{call.noteTarget, call.text, true, {note}}};
	QVERIFY(writeBook(book, directory.filePath("note-font.epub")).exported());
}

void EpubExportTests::reportsBoundedFontCoverage()
{
	using namespace EpubExport;
	Book book;
	book.preserveTextAppearance = true;
	book.fonts = {{EpubFontFixture::make(), "Test Face", false, false, true}};
	InlineRun run {InlineKind::Plain, QStringLiteral("AA\U0001f600 \t\n\u200c\ufe0f")};
	run.appearance.family = "Test Face";
	book.blocks = {{BlockKind::Paragraph, run.text, 0, {run}}};
	TableRun cellRun {InlineKind::Plain, QStringLiteral("క")}; cellRun.appearance = run.appearance;
	TableParagraph paragraph {cellRun.text}; paragraph.runs = {cellRun};
	Block table; table.kind = BlockKind::Table; table.table.columns = 1; table.table.cells = {{{paragraph}}};
	book.blocks.append(table);
	NoteParagraph note {cellRun.text}; note.runs = {cellRun};
	book.notes = {{"note", "1", true, {note}}};
	const auto bytes = book.fonts.first().data;
	auto warnings = fontCoverageWarnings(book);
	QCOMPARE(warnings.size(), 3);
	QCOMPARE(warnings.first().code, QStringLiteral("font-missing-glyphs"));
	QCOMPARE(warnings.at(1).code, QStringLiteral("font-sequence-review"));
	QCOMPARE(warnings.last().code, QStringLiteral("font-variation-context"));
	QVERIFY(warnings.first().detail.contains("4 distinct")); // A, emoji, space, Telugu; dedup across body/table/note.
	for (const auto& code : {"U+0041", "U+1F600", "U+0020", "U+0C15"}) QVERIFY(warnings.first().detail.contains(code));
	QVERIFY(!warnings.first().detail.contains("U+D83D")); // Surrogate halves are never reported as characters.
	QVERIFY(!warnings.first().detail.contains("U+200C")); // Joiner/variation selectors are shaping, not standalone glyphs.
	QVERIFY(!warnings.first().detail.contains("U+FE0F"));
	QCOMPARE(book.fonts.first().data, bytes);
	QCOMPARE(book.blocks.first().text, run.text);
	book.blocks[0].runs[0].appearance.bold = true;
	warnings = fontCoverageWarnings(book);
	QVERIFY(std::any_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-reader-fallback"; }));
	book.blocks[0].runs[0].appearance = run.appearance;
	book.blocks[0].runs[0].appearance.allCaps = true;
	warnings = fontCoverageWarnings(book);
	QVERIFY(std::any_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-coverage-incomplete"; }));
	book.blocks[0].runs[0].appearance.allCaps = false;
	book.blocks[0].runs[0].appearance.smallCaps = true;
	warnings = fontCoverageWarnings(book);
	QVERIFY(std::any_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-coverage-incomplete"; }));
	book.blocks[0].runs[0].appearance.smallCaps = false;
	book.blocks[0].runs[0].text = QString(1024 * 1024 + 1, QLatin1Char('A'));
	warnings = fontCoverageWarnings(book);
	QVERIFY(std::any_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.detail.contains("1,048,576"); }));
	book.blocks[0].runs[0].text.clear();
	for (char32_t scalar = 0x10000; scalar < 0x10000 + 20000; ++scalar)
		book.blocks[0].runs[0].text += QString::fromUcs4(&scalar, 1);
	warnings = fontCoverageWarnings(book);
	QVERIFY(std::any_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-coverage-incomplete"; }));
	QVERIFY(warnings.first().detail.size() < 1500); // Missing examples stay bounded.
	book.blocks[0].runs[0].text = "A";
	book.blocks = {book.blocks.first()}; book.notes.clear();
	auto& data = book.fonts[0].data;
	const auto cmap = EpubFontFixture::tableOffset(data, "cmap");
	EpubFontFixture::put16(data, cmap + 4, 1); // Macintosh-only map, no usable Unicode charmap.
	EpubFontFixture::put16(data, cmap + 6, 0);
	QVERIFY(fontAssetsValidationError(book).isEmpty());
	warnings = fontCoverageWarnings(book);
	QCOMPARE(warnings.size(), 1);
	QCOMPARE(warnings.first().code, QStringLiteral("font-coverage-incomplete"));
	book.fonts[0].licenceConfirmed = false;
	QVERIFY(fontCoverageWarnings(book).isEmpty()); // Asset error owns invalid input; no fake coverage claim.
	book.fonts.clear();
	QVERIFY(fontCoverageWarnings(book).isEmpty());
}

void EpubExportTests::distinguishesDefaultIgnorablesFromVisibleFormats()
{
	using namespace EpubExport;
	Book book;
	book.preserveTextAppearance = true;
	book.fonts = {{EpubFontFixture::make(), "Test Face", false, false, true}};
	InlineRun run {InlineKind::Plain, {}};
	run.appearance.family = "Test Face";
	const QVector<char32_t> examples {0x00ad, 0x034f, 0x061c, 0x115f, 0x1160, 0x17b4, 0x180b,
		0x180f, 0x200c, 0x200d, 0x202e, 0x2066, 0x2069, 0x3164, 0xfe0f, 0xfeff, 0xffa0,
		0xfff0, 0x1bca0, 0x1d173, 0xe0020, 0xe007f, 0xe0100, 0xe0fff};
	for (auto scalar : examples)
	{
		QVERIFY(u_hasBinaryProperty(scalar, UCHAR_DEFAULT_IGNORABLE_CODE_POINT));
		run.text += QString::fromUcs4(&scalar, 1);
	}
	book.blocks = {{BlockKind::Paragraph, run.text, 0, {run}}};
	const auto original = run.text;
	const auto fontBytes = book.fonts.first().data;
	auto warnings = fontCoverageWarnings(book);
	QCOMPARE(warnings.size(), 2);
	QCOMPARE(warnings.first().code, QStringLiteral("font-sequence-review"));
	QCOMPARE(warnings.last().code, QStringLiteral("font-variation-context"));
	QVERIFY(warnings.first().detail.contains("U+034F"));
	QVERIFY(warnings.first().detail.contains("preserved"));
	QVERIFY(warnings.first().detail.contains("Export is allowed"));
	QCOMPARE(book.blocks.first().text, original);
	QCOMPARE(book.fonts.first().data, fontBytes);
	// Full scalar-space sweep, not just the examples: ICU is the versioned
	// property source, with no hand-maintained runtime ranges or category guess.
	run.text.clear();
	int defaultIgnorables = 0;
	for (char32_t scalar = 0; scalar <= 0x10ffff; ++scalar)
		if (u_hasBinaryProperty(scalar, UCHAR_DEFAULT_IGNORABLE_CODE_POINT))
		{
			run.text += QString::fromUcs4(&scalar, 1);
			++defaultIgnorables;
		}
	QVERIFY(defaultIgnorables > 4000);
	book.blocks[0].runs = {run}; book.blocks[0].text = run.text;
	warnings = fontCoverageWarnings(book);
	QCOMPARE(warnings.size(), 2);
	QCOMPARE(warnings.first().code, QStringLiteral("font-sequence-review"));
	QCOMPARE(warnings.last().code, QStringLiteral("font-variation-context"));
	QVERIFY(warnings.first().detail.size() < 1200);
	QCOMPARE(warnings.first().detail.count("U+"), 8);
	qInfo() << "ICU default-ignorable scalar count" << defaultIgnorables;
	// Visible format characters and actual combining marks must NOT be hidden
	// by a blanket Cf/Mn rule. The empty-glyph fixture is missing all of these.
	const QVector<char32_t> required {0x0020, 0x00a0, 0x0301, 0x0600, 0x064e, 0x06dd,
		0x070f, 0x0c4d, 0x094d, 0xfff9, 0x13430, 0x20e3};
	run.text.clear();
	for (auto scalar : required)
	{
		QVERIFY(!u_hasBinaryProperty(scalar, UCHAR_DEFAULT_IGNORABLE_CODE_POINT));
		run.text += QString::fromUcs4(&scalar, 1);
	}
	book.blocks[0].runs = {run}; book.blocks[0].text = run.text;
	warnings = fontCoverageWarnings(book);
	QCOMPARE(warnings.size(), 1);
	QCOMPARE(warnings.first().code, QStringLiteral("font-missing-glyphs"));
	QVERIFY(warnings.first().detail.contains("12 distinct"));
	QVERIFY(warnings.first().detail.contains("U+0600"));
	QVERIFY(warnings.first().detail.contains("U+0C4D"));
	// Property controls survive actual package writing, not just diagnostics.
	run.text = original;
	book.blocks[0].runs = {run}; book.blocks[0].text = original;
	book.identifier = "urn:test:default-ignorable"; book.title = "Sequence preservation"; book.language = "en";
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	const auto path = directory.filePath("sequences.epub");
	const auto result = writeBook(book, path);
	QVERIFY2(result.exported(), qPrintable(result.detail));
	UnZip archive;
	QCOMPARE(archive.openArchive(path), UnZip::Ok);
	QXmlStreamReader xml(archiveEntry(archive, "OEBPS/chapter.xhtml"));
	QString text;
	while (!xml.atEnd()) if (xml.readNext() == QXmlStreamReader::Characters) text += xml.text();
	QVERIFY(!xml.hasError());
	QVERIFY(text.contains(original));
	QCOMPARE(archiveEntry(archive, "OEBPS/fonts/font-1.ttf"), fontBytes);
}

void EpubExportTests::inspectsRunLocalVariationMappings()
{
	using namespace EpubExport;
	Book book;
	book.preserveTextAppearance = true;
	book.fonts = {{EpubFontFixture::make("Test Face", 0, false, false, false, true), "Test Face", false, false, true}};
	InlineRun run {InlineKind::Plain, QStringLiteral("A\ufe00B\ufe01\U0001f600\U000e0100")};
	run.appearance.family = "Test Face";
	book.blocks = {{BlockKind::Paragraph, run.text, 0, {run}}};
	QVERIFY2(fontAssetsValidationError(book).isEmpty(), qPrintable(fontAssetsValidationError(book)));
	auto warnings = fontCoverageWarnings(book);
	QCOMPARE(warnings.size(), 1); // Default and non-default BMP/supplementary mappings are declared.
	QCOMPARE(warnings.first().code, QStringLiteral("font-sequence-review")); // Not reader certification.
	const auto original = book.fonts.first().data;
	// A genuinely ordinary B still lacks its ordinary cmap entry, even after
	// a supported variation using the same base was inspected earlier.
	book.blocks[0].runs[0].text += "B";
	warnings = fontCoverageWarnings(book);
	QVERIFY(std::any_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-missing-glyphs" && w.detail.contains("U+0042"); }));
	book.blocks[0].runs[0].text = QStringLiteral("A\ufe01A\ufe01");
	warnings = fontCoverageWarnings(book);
	QCOMPARE(warnings.size(), 2);
	QCOMPARE(warnings.last().code, QStringLiteral("font-variation-mapping"));
	QVERIFY(warnings.last().detail.contains("U+0041, U+FE01"));
	QVERIFY(warnings.last().detail.contains("not proof"));
	QCOMPARE(warnings.last().detail.count("U+0041"), 1); // Repeated pairs do not grow the report.
	book.blocks[0].runs = {{InlineKind::Plain, "A"}, {InlineKind::Plain, QStringLiteral("\ufe00")}};
	for (auto& item : book.blocks[0].runs) item.appearance = run.appearance;
	warnings = fontCoverageWarnings(book);
	QCOMPARE(warnings.size(), 1);
	QCOMPARE(warnings.first().code, QStringLiteral("font-sequence-review"));
	// Declared non-default mapping can supply B across identical text spans,
	// without hiding a genuinely ordinary B later in the same paragraph.
	book.blocks[0].runs[0].text = "B"; book.blocks[0].runs[1].text = QStringLiteral("\ufe01");
	QCOMPARE(fontCoverageWarnings(book).size(), 1);
	book.blocks[0].runs.append({InlineKind::Plain, "B"}); book.blocks[0].runs.last().appearance = run.appearance;
	warnings = fontCoverageWarnings(book);
	QVERIFY(std::any_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-missing-glyphs"; }));
	book.blocks[0].runs.removeLast();
	// Different size/position remains a context warning, not invented coverage.
	book.blocks[0].runs[1].appearance.size = 16;
	warnings = fontCoverageWarnings(book);
	QVERIFY(std::any_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-variation-context"; }));
	book.blocks[0].runs[1].appearance = run.appearance;
	book.blocks[0].runs[1].position = TextPosition::Superscript;
	warnings = fontCoverageWarnings(book);
	QVERIFY(std::any_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-variation-context"; }));
	// The same bounded span logic applies inside individual cells and notes,
	// without carrying context between those independent paragraphs.
	TableRun base {InlineKind::Plain, "B"}; base.appearance = run.appearance;
	TableRun selector {InlineKind::Plain, QStringLiteral("\ufe01")}; selector.appearance = run.appearance;
	TableParagraph joined {base.text + selector.text}; joined.runs = {base, selector};
	Block joinedTable; joinedTable.kind = BlockKind::Table; joinedTable.table.columns = 1; joinedTable.table.cells = {{{joined}}};
	NoteParagraph joinedNote {joined.text}; joinedNote.runs = joined.runs;
	book.blocks = {joinedTable}; book.notes = {{"joined-note", "1", true, {joinedNote}}};
	warnings = fontCoverageWarnings(book);
	QCOMPARE(warnings.size(), 1); QCOMPARE(warnings.first().code, QStringLiteral("font-sequence-review"));
	book.notes.clear(); book.blocks = {{BlockKind::Paragraph, run.text, 0, {run}}};
	book.blocks[0].runs = {run};
	book.blocks[0].runs[0].text = QStringLiteral("A\u034f\ufe00\ufe01");
	warnings = fontCoverageWarnings(book);
	QVERIFY(std::any_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-variation-context"; }));
	QVERIFY(std::none_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-variation-mapping"; }));
	// Compatible-span context never carries between paragraphs/cells/notes.
	book.blocks = {{BlockKind::Paragraph, "A", 0, {{InlineKind::Plain, "A"}}}};
	book.blocks[0].runs[0].appearance = run.appearance;
	TableRun cell {InlineKind::Plain, QStringLiteral("\ufe00")}; cell.appearance = run.appearance;
	TableParagraph paragraph {cell.text}; paragraph.runs = {cell};
	Block table; table.kind = BlockKind::Table; table.table.columns = 1; table.table.cells = {{{paragraph}}};
	book.blocks.append(table);
	NoteParagraph note {cell.text}; note.runs = {cell};
	book.notes = {{"note", "1", true, {note}}};
	warnings = fontCoverageWarnings(book);
	QCOMPARE(warnings.size(), 2);
	QCOMPARE(warnings.last().code, QStringLiteral("font-variation-context"));
	book.notes.clear(); book.blocks = {{BlockKind::Paragraph, run.text, 0, {run}}};
	book.blocks[0].runs[0].text.clear();
	for (char32_t scalar = 0x4000; scalar < 0x4000 + 4097; ++scalar)
		book.blocks[0].runs[0].text += QString::fromUcs4(&scalar, 1) + QStringLiteral("\ufe00");
	warnings = fontCoverageWarnings(book);
	QVERIFY(std::any_of(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-coverage-incomplete"; }));
	const auto variation = std::find_if(warnings.cbegin(), warnings.cend(), [](const auto& w) { return w.code == "font-variation-mapping"; });
	QVERIFY(variation != warnings.cend());
	QCOMPARE(variation->detail.count("U+"), 16); // Eight pair examples, regardless of input size.
	QCOMPARE(book.fonts.first().data, original);
	book.blocks = {{BlockKind::Paragraph, QString(QChar(0x2028)), 0, {{InlineKind::Plain, QString(QChar(0x2028))}}}};
	book.blocks[0].runs[0].appearance = run.appearance;
	QVERIFY(fontCoverageWarnings(book).isEmpty()); // HTML line break, not a missing font glyph.
}

void EpubExportTests::writesFootnotesAndEndnotes()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	InlineRun foot {InlineKind::Plain, QStringLiteral("(3)")};
	foot.noteTarget = QStringLiteral("foot <&>");
	foot.position = TextPosition::Superscript;
	InlineRun end {InlineKind::Strong, QStringLiteral("[7]")};
	end.noteTarget = QStringLiteral("end తెలుగు");
	book.blocks[1].text += foot.text;
	book.blocks[1].runs = {{InlineKind::Plain, QStringLiteral("తెలుగు & English")}, foot};
	book.blocks[2].headingLevel = 1;
	book.blocks.append({BlockKind::Paragraph, end.text, 0, {end}});
	NoteParagraph body {QStringLiteral("A note\u2028continued"), TextDirection::Rtl, TextAlignment::Right};
	body.runs = {{InlineKind::Emphasis, body.text, TextPosition::Normal}};
	book.notes = {{foot.noteTarget, foot.text, false, {body, {QStringLiteral("Second paragraph")}}},
		{end.noteTarget, end.text, true, {{QStringLiteral("End note & text")}}}};
	const auto path = temp.filePath(QStringLiteral("notes.epub"));
	QVERIFY(writeBook(book, path).exported());
	UnZip archive;
	QVERIFY(archive.openArchive(path) == UnZip::Ok);
	const auto first = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	const auto second = archiveEntry(archive, QStringLiteral("OEBPS/chapter-2.xhtml"));
	const auto notes = archiveEntry(archive, QStringLiteral("OEBPS/notes.xhtml"));
	QVERIFY2(!notes.isEmpty(), "The endnotes spine resource must be included in the archive");
	for (const auto& bytes : {first, second, notes})
		QVERIFY(isWellFormed(bytes));
	QVERIFY(first.contains("role=\"doc-noteref\""));
	QVERIFY(first.contains("epub:type=\"noteref\""));
	QVERIFY(first.contains("id=\"epub-noteref-1\""));
	QVERIFY(first.contains("href=\"chapter.xhtml#epub-note-1\""));
	QVERIFY(first.contains("<aside id=\"epub-note-1\""));
	QVERIFY(first.contains("epub:type=\"footnote\""));
	QVERIFY(first.contains("role=\"doc-footnote\""));
	QXmlStreamReader headingXml(first);
	bool hiddenFootnoteHeading = false;
	while (!headingXml.atEnd())
	{
		headingXml.readNext();
		if (headingXml.isStartElement() && headingXml.name() == QLatin1String("h2"))
			hiddenFootnoteHeading = headingXml.attributes().hasAttribute(QStringLiteral("hidden"));
	}
	QVERIFY(hiddenFootnoteHeading);
	QVERIFY(first.contains("href=\"chapter.xhtml#epub-noteref-1\""));
	QVERIFY(first.contains("<em>A note<br/>continued</em>"));
	QVERIFY(first.contains("Second paragraph"));
	QVERIFY(second.contains("href=\"notes.xhtml#epub-note-2\""));
	QVERIFY(second.contains("id=\"epub-noteref-2\""));
	QVERIFY(!second.contains("End note &amp; text"));
	QVERIFY(notes.contains("role=\"doc-endnotes\""));
	QVERIFY(notes.contains("href=\"chapter-2.xhtml#epub-noteref-2\""));
	QVERIFY(notes.contains("id=\"epub-note-2\""));
	QVERIFY(notes.contains("role=\"doc-backlink\""));
	QVERIFY(!notes.contains("role=\"doc-footnote\""));
	QVERIFY(!notes.contains("epub:type=\"endnote\""));
	const auto opf = archiveEntry(archive, QStringLiteral("OEBPS/content.opf"));
	QVERIFY(opf.contains("idref=\"endnotes\""));
	QVERIFY(archiveEntry(archive, QStringLiteral("OEBPS/nav.xhtml")).contains("notes.xhtml#endnotes"));
	auto bad = book;
	bad.notes.removeLast();
	QCOMPARE(writeBook(bad, temp.filePath(QStringLiteral("missing.epub"))).status, Status::InvalidInput);
	bad = book;
	bad.notes.append(book.notes.first());
	QCOMPARE(writeBook(bad, temp.filePath(QStringLiteral("duplicate.epub"))).status, Status::InvalidInput);
	bad = book;
	bad.blocks[1].runs.append(foot);
	bad.blocks[1].text += foot.text;
	QCOMPARE(writeBook(bad, temp.filePath(QStringLiteral("repeat.epub"))).status, Status::InvalidInput);
	bad = book;
	bad.notes[0].paragraphs[0].text.clear();
	bad.notes[0].paragraphs[0].runs.clear();
	bad.notes[0].paragraphs.removeLast();
	QCOMPARE(writeBook(bad, temp.filePath(QStringLiteral("empty.epub"))).status, Status::InvalidInput);
	bad = book;
	bad.blocks[1].externalLink = QStringLiteral("https://example.com");
	QCOMPARE(writeBook(bad, temp.filePath(QStringLiteral("nested.epub"))).status, Status::InvalidInput);
}

void EpubExportTests::writesPublicationDetails()
{
	using namespace EpubExport;
	QTemporaryDir files;
	QVERIFY(files.isValid());
	auto book = sampleBook();
	const PublicationDetails details {QStringLiteral("Example & తెలుగు Press"),
		QStringLiteral("Plain <description> & 😀\nSecond line"), QStringLiteral("© 2026 Example — rights text"),
		QStringLiteral("Design, typography & نشر")};
	book.details = details;
	const auto path = files.filePath(QStringLiteral("details.epub"));
	QVERIFY(writeBook(book, path).exported());
	UnZip zip;
	QVERIFY(zip.openArchive(path) == UnZip::Ok);
	const auto bytes = archiveEntry(zip, QStringLiteral("OEBPS/content.opf"));
	QVERIFY(isWellFormed(bytes));
	QVERIFY(bytes.contains("Plain &lt;description&gt; &amp;"));
	QMap<QString, QString> fields;
	QXmlStreamReader xml(bytes);
	while (!xml.atEnd())
	{
		xml.readNext();
		if (xml.isStartElement() && xml.namespaceUri() == QLatin1String("http://purl.org/dc/elements/1.1/"))
		{
			const auto name = xml.name().toString();
			QVERIFY(!fields.contains(name));
			fields.insert(name, xml.readElementText());
		}
	}
	QCOMPARE(fields.value(QStringLiteral("publisher")), details.publisher);
	QCOMPARE(fields.value(QStringLiteral("description")), details.description);
	QCOMPARE(fields.value(QStringLiteral("rights")), details.rights);
	QCOMPARE(fields.value(QStringLiteral("subject")), details.subject);
	for (const auto& bad : {QString(QChar::Null), QString(QChar(0xd800)), QStringLiteral("\ufffc"), QString(4097, QLatin1Char('x'))})
	{
		book.details->subject = bad;
		const auto rejected = files.filePath(QStringLiteral("bad.epub"));
		QCOMPARE(writeBook(book, rejected).status, Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(rejected));
	}
	book.details = details;
	book.details->description = QString(16385, QLatin1Char('x'));
	QCOMPARE(writeBook(book, files.filePath(QStringLiteral("long.epub"))).status, Status::InvalidInput);
	book.details->description = QString(16384, QLatin1Char('x'));
	QVERIFY(writeBook(book, files.filePath(QStringLiteral("limit.epub"))).exported());
	book.details = PublicationDetails{};
	const auto empty = files.filePath(QStringLiteral("clear.epub"));
	QVERIFY(writeBook(book, empty).exported());
	UnZip cleared;
	QVERIFY(cleared.openArchive(empty) == UnZip::Ok);
	const auto emptyBytes = archiveEntry(cleared, QStringLiteral("OEBPS/content.opf"));
	QVERIFY(!emptyBytes.contains("dc:publisher") && !emptyBytes.contains("dc:description") &&
		!emptyBytes.contains("dc:rights") && !emptyBytes.contains("dc:subject"));
}

void EpubExportTests::writesNoteBullets()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	InlineRun call {InlineKind::Plain, QStringLiteral("1")};
	call.noteTarget = QStringLiteral("bullet-note");
	book.blocks[1] = {BlockKind::Paragraph, call.text, 0, {call}};
	NoteParagraph top {QStringLiteral("Top & bullet")};
	top.listLevel = 0;
	NoteParagraph child {QStringLiteral("Child\u2028continued"), TextDirection::Rtl, TextAlignment::Right};
	child.listLevel = 1;
	child.runs = {{InlineKind::Strong, child.text, TextPosition::Subscript}};
	book.notes = {{call.noteTarget, call.text, false, {{QStringLiteral("Introduction")}, top, child, top,
		{QStringLiteral("After list")}, top}}};
	for (bool endnote : {false, true})
	{
		book.notes[0].endnote = endnote;
		const QString path = temp.filePath(endnote ? QStringLiteral("end.epub") : QStringLiteral("foot.epub"));
		QVERIFY(writeBook(book, path).exported());
		UnZip archive;
		QVERIFY(archive.openArchive(path) == UnZip::Ok);
		const auto bytes = archiveEntry(archive, endnote ? QStringLiteral("OEBPS/notes.xhtml") : QStringLiteral("OEBPS/chapter.xhtml"));
		QVERIFY(isWellFormed(bytes));
		QVERIFY(bytes.contains("Top &amp; bullet"));
		QVERIFY(archiveEntry(archive, QStringLiteral("OEBPS/styles.css")).contains("ul.scribus-note-list { list-style-type: disc; }"));
		QVERIFY(bytes.contains("<strong><sub>Child<br/>continued</sub></strong>"));
		QXmlStreamReader xml(bytes);
		QStringList ancestors;
		int lists = 0, items = 0;
		while (!xml.atEnd())
		{
			xml.readNext();
			if (xml.isStartElement())
			{
				if (xml.name() == QLatin1String("ul"))
				{
					++lists;
					QVERIFY(!ancestors.isEmpty());
					QVERIFY(ancestors.last() == QLatin1String("li") || ancestors.last() == QLatin1String("aside"));
					QCOMPARE(xml.attributes().value(QStringLiteral("role")), QLatin1String("list"));
				}
				if (xml.name() == QLatin1String("li") && ancestors.last() == QLatin1String("ul"))
					++items;
				ancestors.append(xml.name().toString());
			}
			else if (xml.isEndElement())
				ancestors.removeLast();
		}
		QCOMPARE(lists, 3); // Root list, child list, and a new list after ordinary text.
		QCOMPARE(items, 4);
	}
	auto invalid = book;
	for (int level : {-2, 1, maxListDepth})
	{
		invalid = book;
		invalid.notes[0].paragraphs[1].listLevel = level;
		QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("bad-level.epub"))).status, Status::InvalidInput);
	}
	invalid = book;
	invalid.notes[0].paragraphs.last().listLevel = 1; // Ordinary text ended the previous list.
	QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("bad-restart.epub"))).status, Status::InvalidInput);
	invalid = book;
	invalid.notes[0].paragraphs[1].text = QStringLiteral(" ");
	QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("empty-item.epub"))).status, Status::InvalidInput);
	invalid = book;
	invalid.notes[0].paragraphs[1].metrics.leftIndent = 12;
	QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("missing-css.epub"))).status, Status::InvalidInput);
	invalid.preserveTextAppearance = true;
	const auto cssPath = temp.filePath(QStringLiteral("authored.epub"));
	QVERIFY(writeBook(invalid, cssPath).exported());
	UnZip styled;
	QVERIFY(styled.openArchive(cssPath) == UnZip::Ok);
	const auto bytes = archiveEntry(styled, QStringLiteral("OEBPS/notes.xhtml"));
	QVERIFY(bytes.contains("scribus-authored-list"));
	QVERIFY(bytes.contains("margin-left:12.000000pt;"));
	invalid.notes[0].paragraphs[2].runs[0].text = QStringLiteral("Mismatched run");
	QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("bad-runs.epub"))).status, Status::InvalidInput);
	invalid = book;
	invalid.notes[0].paragraphs.clear();
	for (int level = 0; level < maxListDepth; ++level)
	{
		auto item = top;
		item.listLevel = level;
		invalid.notes[0].paragraphs.append(item);
	}
	QVERIFY(writeBook(invalid, temp.filePath(QStringLiteral("max-depth.epub"))).exported());
}

void EpubExportTests::writesCustomNoteBullets()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	InlineRun call {InlineKind::Plain, QStringLiteral("1")};
	call.noteTarget = QStringLiteral("symbol-note");
	book.blocks[1] = {BlockKind::Paragraph, call.text, 0, {call}};
	NoteParagraph top {QStringLiteral("Top & custom bullet")};
	top.listLevel = 0;
	top.bulletLabel = QStringLiteral("*");
	top.externalLink = QStringLiteral("https://example.com/note");
	NoteParagraph child {QStringLiteral("Child\u2028continued"), TextDirection::Rtl, TextAlignment::Right};
	child.listLevel = 1;
	child.bulletLabel = QStringLiteral("\U0001F539"); // One supplementary-plane symbol, not two bullets.
	child.runs = {{InlineKind::Strong, child.text, TextPosition::Subscript}};
	NoteParagraph disc {QStringLiteral("Standard disc sibling")};
	disc.listLevel = 0;
	NoteParagraph square = top;
	square.bulletLabel = QStringLiteral("\u25AA");
	book.notes = {{call.noteTarget, call.text, false, {top, child, disc, {QStringLiteral("After list")}, square}}};
	for (bool endnote : {false, true})
	{
		book.notes[0].endnote = endnote;
		const auto path = temp.filePath(endnote ? QStringLiteral("end.epub") : QStringLiteral("foot.epub"));
		QVERIFY(writeBook(book, path).exported());
		UnZip zip;
		QVERIFY(zip.openArchive(path) == UnZip::Ok);
		const auto bytes = archiveEntry(zip, endnote ? QStringLiteral("OEBPS/notes.xhtml") : QStringLiteral("OEBPS/chapter.xhtml"));
		QVERIFY(isWellFormed(bytes));
		QCOMPARE(bytes.count("class=\"scribus-note-custom-bullet\""), 3);
		QVERIFY(bytes.contains("<bdi class=\"scribus-note-bullet-label\" dir=\"ltr\">*</bdi> <a href=\"https://example.com/note\">Top &amp; custom bullet</a>"));
		QVERIFY(bytes.contains(child.bulletLabel.toUtf8()));
		QVERIFY(bytes.contains(square.bulletLabel.toUtf8()));
		QVERIFY(bytes.contains("<strong><sub>Child<br/>continued</sub></strong>"));
		QVERIFY(archiveEntry(zip, QStringLiteral("OEBPS/styles.css")).contains("li.scribus-note-custom-bullet { list-style-type: none; }"));
		QXmlStreamReader xml(bytes);
		int lists = 0, labels = 0;
		while (!xml.atEnd())
		{
			xml.readNext();
			if (!xml.isStartElement())
				continue;
			if (xml.name() == QLatin1String("ul"))
			{
				++lists;
				QCOMPARE(xml.attributes().value(QStringLiteral("role")), QLatin1String("list"));
			}
			if (xml.name() == QLatin1String("bdi") && xml.attributes().value(QStringLiteral("class")) == QLatin1String("scribus-note-bullet-label"))
				++labels;
		}
		QCOMPARE(lists, 3);
		QCOMPARE(labels, 3);
	}
	for (const auto& label : {QStringLiteral("**"), QStringLiteral("a"), QStringLiteral("1"), QStringLiteral(" "),
		QStringLiteral("\t"), QStringLiteral("\u202e"), QStringLiteral("\u0301"), QStringLiteral("\ue000"),
		QStringLiteral("\ufffc"), QStringLiteral("\ufffd"), QStringLiteral("\u2800"),
		QStringLiteral("\u25AA\ufe0f"), QStringLiteral("\U0001F469\u200d\U0001F4BB"), QString(QChar(0xd800))})
	{
		QVERIFY(!validBulletSymbol(label));
		auto invalid = book;
		invalid.notes[0].paragraphs[0].bulletLabel = label;
		QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("bad.epub"))).status, Status::InvalidInput);
	}
	QVERIFY(!validBulletSymbol(QString()));
	auto invalid = book;
	invalid.notes[0].paragraphs[0].ordered = true;
	invalid.notes[0].paragraphs[0].listLabel = QStringLiteral("1.");
	QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("ordered.epub"))).status, Status::InvalidInput);
	invalid = book;
	invalid.notes[0].paragraphs.last().listLevel = -1;
	QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("plain.epub"))).status, Status::InvalidInput);
}

void EpubExportTests::writesNumberedNotes()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	InlineRun call {InlineKind::Plain, QStringLiteral("[8]")};
	call.noteTarget = QStringLiteral("numbered-note");
	book.blocks[1] = {BlockKind::Paragraph, call.text, 0, {call}};
	NoteParagraph parent {QStringLiteral("Parent"), TextDirection::Rtl, TextAlignment::Right, {}, {}, 0, true, QStringLiteral("3.")};
	NoteParagraph child {QStringLiteral("Child\u2028continued"), TextDirection::Ltr, TextAlignment::Left, {}, {}, 1, true, QStringLiteral("3.2.")};
	child.runs = {{InlineKind::Emphasis, child.text, TextPosition::Superscript}};
	NoteParagraph bullet {QStringLiteral("Mixed bullet"), TextDirection::Ltr, TextAlignment::Left, {}, {}, 1};
	NoteParagraph restart = parent;
	restart.listLabel = QStringLiteral("iv.");
	book.notes = {{call.noteTarget, call.text, false, {parent, child, bullet, child,
		{QStringLiteral("After numbering")}, restart}}};
	for (bool endnote : {false, true})
	{
		book.notes[0].endnote = endnote;
		const auto path = temp.filePath(endnote ? QStringLiteral("end.epub") : QStringLiteral("foot.epub"));
		QVERIFY(writeBook(book, path).exported());
		UnZip zip;
		QVERIFY(zip.openArchive(path) == UnZip::Ok);
		const auto bytes = archiveEntry(zip, endnote ? QStringLiteral("OEBPS/notes.xhtml") : QStringLiteral("OEBPS/chapter.xhtml"));
		QVERIFY(isWellFormed(bytes));
		QVERIFY(bytes.contains("<em><sup>Child<br/>continued</sup></em>"));
		QXmlStreamReader xml(bytes);
		QStringList ancestors, labels;
		int ordered = 0, unordered = 0;
		while (!xml.atEnd())
		{
			xml.readNext();
			if (xml.isStartElement())
			{
				const auto name = xml.name().toString();
				if (xml.attributes().value(QStringLiteral("class")).toString().contains(QLatin1String("scribus-note-numbered")))
				{
					QCOMPARE(name, QStringLiteral("ol"));
					QCOMPARE(xml.attributes().value(QStringLiteral("role")), QLatin1String("list"));
					++ordered;
				}
				if (name == QLatin1String("ul"))
				{
					QCOMPARE(ancestors.last(), QStringLiteral("li"));
					++unordered;
				}
				if (name == QLatin1String("bdi") && xml.attributes().value(QStringLiteral("class")) == QLatin1String("scribus-note-number-label"))
				{
					QCOMPARE(xml.attributes().value(QStringLiteral("dir")), QLatin1String("ltr"));
					labels.append(xml.readElementText());
				}
				else
					ancestors.append(name);
			}
			else if (xml.isEndElement())
				ancestors.removeLast();
		}
		QCOMPARE(ordered, 4); // Root, nested, switch back from bullet, and restart after prose.
		QCOMPARE(unordered, 1);
		QCOMPARE(labels, QStringList({QStringLiteral("3."), QStringLiteral("3.2."), QStringLiteral("3.2."), QStringLiteral("iv.")}));
		QVERIFY(bytes.contains("dir=\"ltr\">3.2.</bdi> <em>"));
		QVERIFY(archiveEntry(zip, QStringLiteral("OEBPS/styles.css")).contains("ol.scribus-note-numbered { list-style: none; }"));
		QVERIFY(!archiveEntry(zip, QStringLiteral("OEBPS/styles.css")).contains("unicode-bidi"));
	}
	for (int fault = 0; fault < 6; ++fault)
	{
		auto bad = book;
		auto& item = bad.notes[0].paragraphs[0];
		if (fault == 0) item.listLabel.clear();
		if (fault == 1) item.listLabel = QString(513, QLatin1Char('1'));
		if (fault == 2) item.listLabel = QStringLiteral("1.\n");
		if (fault == 3) item.listLevel = -1;
		if (fault == 4) item.ordered = false;
		if (fault == 5) item.listLevel = 1;
		QCOMPARE(writeBook(bad, temp.filePath(QStringLiteral("bad.epub"))).status, Status::InvalidInput);
	}
	auto escaped = book;
	escaped.notes[0].paragraphs[0].listLabel = QStringLiteral("3<&>.");
	const auto escapedPath = temp.filePath(QStringLiteral("escaped-label.epub"));
	QVERIFY(writeBook(escaped, escapedPath).exported());
	UnZip escapedZip;
	QVERIFY(escapedZip.openArchive(escapedPath) == UnZip::Ok);
	QVERIFY(archiveEntry(escapedZip, QStringLiteral("OEBPS/notes.xhtml")).contains("3&lt;&amp;&gt;.</bdi> "));
	auto oversized = book;
	parent.listLabel = QString(512, QLatin1Char('1'));
	oversized.notes[0].paragraphs.clear();
	for (int i = 0; i < 300; ++i)
		oversized.notes[0].paragraphs.append(parent);
	QCOMPARE(writeBook(oversized, temp.filePath(QStringLiteral("expanded-labels.epub"))).status, Status::InvalidInput);
}

void EpubExportTests::writesNoteFrameLinks()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	InlineRun foot {InlineKind::Plain, QStringLiteral("1")};
	foot.noteTarget = QStringLiteral("linked-foot");
	InlineRun end {InlineKind::Plain, QStringLiteral("2")};
	end.noteTarget = QStringLiteral("linked-end");
	book.blocks[1] = {BlockKind::Paragraph, QStringLiteral("1 2"), 0, {foot, {InlineKind::Plain, QStringLiteral(" ")}, end}};
	NoteParagraph body {QStringLiteral("Linked & text\u2028continued"), TextDirection::Rtl, TextAlignment::Right};
	body.runs = {{InlineKind::Strong, body.text, TextPosition::Subscript}};
	body.listLevel = 0;
	body.ordered = true;
	body.listLabel = QStringLiteral("3.");
	body.externalLink = QStringLiteral("https://example.com/తెలుగు?a=1&b=2#note");
	book.notes = {{foot.noteTarget, foot.text, false, {body, {QString()}}}, {end.noteTarget, end.text, true, {body}}};
	book.notes[1].paragraphs[0].externalLink = QStringLiteral("mailto:editor@example.com");
	const auto path = temp.filePath(QStringLiteral("linked-notes.epub"));
	QVERIFY(writeBook(book, path).exported());
	UnZip zip;
	QVERIFY(zip.openArchive(path) == UnZip::Ok);
	int bodyLinks = 0;
	for (const auto& name : {QStringLiteral("OEBPS/chapter.xhtml"), QStringLiteral("OEBPS/notes.xhtml")})
	{
		const auto bytes = archiveEntry(zip, name);
		QVERIFY(isWellFormed(bytes));
		QVERIFY(bytes.contains("<strong><sub>Linked &amp; text<br/>continued</sub></strong>"));
		QXmlStreamReader xml(bytes);
		QStringList ancestors;
		while (!xml.atEnd())
		{
			xml.readNext();
			if (xml.isStartElement())
			{
				if (xml.name() == QLatin1String("a"))
				{
					QVERIFY(!ancestors.contains(QStringLiteral("a"))); // No nested links, including note calls/returns.
					const auto href = xml.attributes().value(QStringLiteral("href")).toString();
					if (href.startsWith(QLatin1String("http")) || href.startsWith(QLatin1String("mailto:")))
					{
						++bodyLinks;
						QCOMPARE(href, name.contains(QLatin1String("notes.xhtml")) ? book.notes[1].paragraphs[0].externalLink : body.externalLink);
						QCOMPARE(ancestors.last(), QStringLiteral("p"));
						QVERIFY(!xml.attributes().hasAttribute(QStringLiteral("role")));
					}
				}
				if (xml.name() == QLatin1String("bdi"))
					QVERIFY(!ancestors.contains(QStringLiteral("a"))); // Native list labels are not external links.
				ancestors.append(xml.name().toString());
			}
			else if (xml.isEndElement())
				ancestors.removeLast();
		}
	}
	QCOMPARE(bodyLinks, 2);
	for (const auto& uri : {QStringLiteral("javascript:alert(1)"), QStringLiteral("file:///tmp/file"), QStringLiteral("relative.xhtml"),
		QStringLiteral("https://user:secret@example.com"), QStringLiteral("https://example.com/%0a"),
		QStringLiteral("mailto:editor@example.com?subject=private"), QStringLiteral("https://exa mple.com")})
	{
		auto invalid = book;
		invalid.notes[0].paragraphs[0].externalLink = uri;
		QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("invalid.epub"))).status, Status::InvalidInput);
	}
	auto invalid = book;
	invalid.notes[0].paragraphs[1].externalLink = body.externalLink; // Blank paragraphs are never linked.
	QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("blank.epub"))).status, Status::InvalidInput);
	invalid = book;
	body.externalLink = QStringLiteral("https://example.com/") + QString(4000, QLatin1Char('x'));
	invalid.notes[0].paragraphs.clear();
	for (int i = 0; i < 30; ++i)
		invalid.notes[0].paragraphs.append(body);
	QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("expanded-links.epub"))).status, Status::InvalidInput);
}

void EpubExportTests::resolvesInternalLinksAcrossChapters()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	Book book = sampleBook();
	const QString target = QStringLiteral("తెలుగు / target <&> #1");
	InlineRun anchor;
	anchor.anchor = target;
	InlineRun reference {InlineKind::Strong, QStringLiteral("See Chapter Two")};
	reference.internalTarget = target;
	book.blocks = {{BlockKind::Heading, QStringLiteral("Chapter One"), 1},
		{BlockKind::Paragraph, reference.text, 0, {reference}},
		{BlockKind::Heading, QStringLiteral("Chapter Two"), 1, {anchor, {InlineKind::Plain, QStringLiteral("Chapter Two")}}},
		{BlockKind::Paragraph, QStringLiteral("Back"), 0, {{InlineKind::Plain, QStringLiteral("Back")}, {}}}};
	book.blocks[3].runs.last().anchor = QStringLiteral("end");
	book.blocks[1].runs.append({InlineKind::Plain, QStringLiteral("; end")});
	book.blocks[1].runs.last().internalTarget = QStringLiteral("end");
	book.blocks[1].text += QStringLiteral("; end");
	const QString path = temp.filePath(QStringLiteral("internal.epub"));
	QVERIFY(writeBook(book, path).exported());
	UnZip archive;
	QVERIFY(archive.openArchive(path) == UnZip::Ok);
	const auto first = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	const auto second = archiveEntry(archive, QStringLiteral("OEBPS/chapter-2.xhtml"));
	QVERIFY(isWellFormed(first));
	QVERIFY(isWellFormed(second));
	QVERIFY(first.contains("href=\"chapter-2.xhtml#epub-target-1\""));
	QVERIFY(first.contains("href=\"chapter-2.xhtml#epub-target-2\""));
	QVERIFY(first.contains("<strong>See Chapter Two</strong>"));
	QVERIFY(second.contains("id=\"epub-target-1\""));
	QVERIFY(second.contains("id=\"epub-target-2\""));
	QVERIFY(!second.contains(target.toUtf8())); // Opaque names are not raw ids or markup.
	auto invalid = book;
	invalid.blocks[1].runs[0].internalTarget = QStringLiteral("absent");
	QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("missing.epub"))).status, Status::InvalidInput);
	invalid = book;
	invalid.blocks[3].runs.last().anchor = target;
	QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("duplicate.epub"))).status, Status::InvalidInput);
	invalid = book;
	invalid.blocks[2].runs[0].text = QStringLiteral("hidden");
	QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("anchor-text.epub"))).status, Status::InvalidInput);
	invalid = book;
	invalid.blocks[1].externalLink = QStringLiteral("https://example.com");
	QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("nested.epub"))).status, Status::InvalidInput);
	invalid = book;
	invalid.blocks[1].runs[0].text.clear();
	QCOMPARE(writeBook(invalid, temp.filePath(QStringLiteral("empty-link.epub"))).status, Status::InvalidInput);
}

void EpubExportTests::writesSafeExternalLinks()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks[0].externalLink = QStringLiteral("https://example.com/తెలుగు?q=one&next=two#part");
	book.blocks[1].externalLink = QStringLiteral("mailto:editor@example.com");
	book.blocks[1].runs = {{InlineKind::Strong, book.blocks[1].text}};
	const QString output = temp.filePath(QStringLiteral("links.epub"));
	QVERIFY(writeBook(book, output).exported());
	UnZip archive;
	QVERIFY(archive.openArchive(output) == UnZip::Ok);
	const auto bytes = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(isWellFormed(bytes));
	QXmlStreamReader xml(bytes);
	QStringList targets;
	while (!xml.atEnd())
	{
		xml.readNext();
		if (xml.isStartElement() && xml.name() == QLatin1String("a"))
			targets.append(xml.attributes().value(QStringLiteral("href")).toString());
	}
	QCOMPARE(targets, QStringList({QString::fromLatin1(QUrl(book.blocks[0].externalLink).toEncoded()), book.blocks[1].externalLink}));
	QVERIFY(bytes.contains("&amp;next=two"));
	QVERIFY(bytes.contains("<strong>"));
	QVERIFY(!bytes.contains("target=\"_blank\""));
	const QStringList bad {QStringLiteral("javascript:alert(1)"), QStringLiteral("data:text/html,hi"),
		QStringLiteral("file:///tmp/private"), QStringLiteral("../local.xhtml#x"), QStringLiteral("//example.com"),
		QStringLiteral("http:/relative"), QStringLiteral("https://user:secret@example.com"),
		QStringLiteral("https://example.com/%zz"), QStringLiteral("https://example.com/a b"),
		QStringLiteral("https://example.com/%0d%0aX"), QStringLiteral("mailto:a@example.com?subject=test"),
		QStringLiteral("mailto://example.com"), QStringLiteral("mailto:missing"),
		QStringLiteral("mailto:a@example.com,b@example.com"), QStringLiteral("mailto:a@b%3Fsubject=hidden"),
		QStringLiteral("mailto:a@-invalid.com"), QStringLiteral("mailto:a..b@example.com"),
		QStringLiteral("https://example.com/\\x"), QString(4097, QLatin1Char('a'))};
	for (const auto& target : bad)
	{
		QVERIFY2(!validExternalLink(target), qPrintable(target));
		book.blocks[0].externalLink = target;
		const QString rejected = temp.filePath(QStringLiteral("rejected.epub"));
		QCOMPARE(writeBook(book, rejected).status, Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(rejected));
	}
	book.blocks[0].externalLink = QStringLiteral("https://example.com");
	book.blocks[0].kind = BlockKind::Paragraph;
	book.blocks[0].headingLevel = 0;
	book.blocks[0].text = QStringLiteral(" ");
	QCOMPARE(writeBook(book, temp.filePath(QStringLiteral("empty.epub"))).status, Status::InvalidInput);
	QVERIFY(validExternalLink(QStringLiteral("HTTP://example.com/a%20b?q=%22quoted%22")));
	QVERIFY(validExternalLink(QStringLiteral("mailto:editor+books@example.com")));
	book.blocks = {{BlockKind::BulletItem, QStringLiteral("Parent"), 0},
		{BlockKind::BulletItem, QStringLiteral("Child"), 0}};
	book.blocks[0].startsList = true;
	book.blocks[1].startsList = true;
	book.blocks[1].listLevel = 1;
	for (auto& block : book.blocks)
		block.externalLink = QStringLiteral("https://example.com");
	const QString nested = temp.filePath(QStringLiteral("nested.epub"));
	QVERIFY(writeBook(book, nested).exported());
	UnZip nestedArchive;
	QVERIFY(nestedArchive.openArchive(nested) == UnZip::Ok);
	const auto nestedBytes = archiveEntry(nestedArchive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(isWellFormed(nestedBytes));
	QXmlStreamReader nestedXml(nestedBytes);
	bool insideLink = false;
	int linkCount = 0;
	while (!nestedXml.atEnd())
	{
		nestedXml.readNext();
		if (nestedXml.isStartElement())
		{
			if (nestedXml.name() == QLatin1String("ul") || nestedXml.name() == QLatin1String("li"))
				QVERIFY(!insideLink); // A parent link must end before its child list.
			if (nestedXml.name() == QLatin1String("a"))
			{
				QVERIFY(!insideLink);
				insideLink = true;
				++linkCount;
			}
		}
		else if (nestedXml.isEndElement() && nestedXml.name() == QLatin1String("a"))
			insideLink = false;
	}
	QCOMPARE(linkCount, 2);
}

void EpubExportTests::writesReflowablePackage()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	const QString output = temp.filePath(QStringLiteral("sample.epub"));
	QVERIFY(EpubExport::writeBook(sampleBook(), output).exported());
	QFile file(output);
	QVERIFY(file.open(QIODevice::ReadOnly));
	const QByteArray prefix = file.read(60);
	QVERIFY(prefix.size() >= 50);
	QCOMPARE(prefix.left(4), QByteArray::fromHex("504b0304"));
	QCOMPARE(quint8(prefix[8]), quint8(0)); // The first entry is stored.
	QCOMPARE(quint8(prefix[9]), quint8(0));
	QCOMPARE(quint8(prefix[28]), quint8(0)); // No local ZIP extra field.
	QCOMPARE(quint8(prefix[29]), quint8(0));
	QCOMPARE(prefix.mid(30, 8), QByteArrayLiteral("mimetype"));
	QCOMPARE(prefix.mid(38, 20), QByteArrayLiteral("application/epub+zip"));
	file.close();

	UnZip archive;
	QCOMPARE(archive.openArchive(output), UnZip::Ok);
	const QStringList names = archive.fileList();
	QCOMPARE(names.size(), 6);
	QVERIFY(names.contains(QStringLiteral("mimetype")));
	QVERIFY(names.contains(QStringLiteral("META-INF/container.xml")));
	QVERIFY(names.contains(QStringLiteral("OEBPS/content.opf")));
	QVERIFY(names.contains(QStringLiteral("OEBPS/nav.xhtml")));
	QVERIFY(names.contains(QStringLiteral("OEBPS/styles.css")));
	QVERIFY(names.contains(QStringLiteral("OEBPS/chapter.xhtml")));
	for (const QString& name : names)
	{
		if (name == QLatin1String("mimetype") || name == QLatin1String("OEBPS/styles.css"))
			continue;
		QVERIFY2(isWellFormed(archiveEntry(archive, name)), qPrintable(name));
	}
	const QByteArray package = archiveEntry(archive, QStringLiteral("OEBPS/content.opf"));
	QVERIFY(package.contains("version=\"3.0\""));
	QVERIFY(package.contains("dcterms:modified"));
	QVERIFY(package.contains("properties=\"nav\""));
	QVERIFY(package.contains("href=\"styles.css\" media-type=\"text/css\""));
	QVERIFY(package.contains("te-IN"));
	const QByteArray chapter = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(chapter.contains("<title>First &lt;chapter&gt;</title>"));
	QVERIFY(chapter.contains("href=\"styles.css\""));
	QVERIFY(chapter.contains("First &lt;chapter&gt;"));
	QVERIFY(chapter.contains(QStringLiteral("తెలుగు &amp; English").toUtf8()));
	QVERIFY(chapter.contains("id=\"h1\""));
	QVERIFY(chapter.contains("id=\"h3\""));
	const QByteArray nav = archiveEntry(archive, QStringLiteral("OEBPS/nav.xhtml"));
	QVERIFY(nav.contains("<title>A &amp; B</title>"));
	QVERIFY(nav.contains("chapter.xhtml#h1"));
	QVERIFY(nav.contains("chapter.xhtml#h3"));
	QVERIFY(!nav.contains("chapter.xhtml#h2"));
	archive.closeArchive();
	const QString sampleOutput = qEnvironmentVariable("SCRIBUS_EPUB_SAMPLE_OUTPUT");
	if (!sampleOutput.isEmpty())
	{
		QVERIFY(!QFileInfo::exists(sampleOutput));
		QVERIFY(QFile::copy(output, sampleOutput));
	}
}

void EpubExportTests::rejectsInvalidInputAndPreservesExistingOutput()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	const QString output = temp.filePath(QStringLiteral("sample.epub"));
	auto book = sampleBook();
	book.title.clear();
	QCOMPARE(EpubExport::writeBook(book, output).status, EpubExport::Status::InvalidInput);
	QVERIFY(!QFileInfo::exists(output));
	book = sampleBook();
	book.language = QStringLiteral("not a language tag");
	QCOMPARE(EpubExport::writeBook(book, output).status, EpubExport::Status::InvalidInput);
	book = sampleBook();
	book.blocks[0].headingLevel = 7;
	QCOMPARE(EpubExport::writeBook(book, output).status, EpubExport::Status::InvalidInput);
	book = sampleBook();
	book.blocks[1].text.append(QChar(1));
	QCOMPARE(EpubExport::writeBook(book, output).status, EpubExport::Status::InvalidInput);
	book = sampleBook();
	book.blocks[1].text.append(QChar(0xd800));
	QCOMPARE(EpubExport::writeBook(book, output).status, EpubExport::Status::InvalidInput);
	book = sampleBook();
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("missing/book.epub"))).status,
		EpubExport::Status::IoError);
	QFile existing(output);
	QVERIFY(existing.open(QIODevice::WriteOnly));
	QCOMPARE(existing.write("keep"), qint64(4));
	existing.close();
	QCOMPARE(EpubExport::writeBook(book, output).status, EpubExport::Status::OutputExists);
	QVERIFY(existing.open(QIODevice::ReadOnly));
	QCOMPARE(existing.readAll(), QByteArrayLiteral("keep"));
}

void EpubExportTests::preservesTextLanguages()
{
	using namespace EpubExport;
	QTemporaryDir temp; QVERIFY(temp.isValid());
	Book book = sampleBook(); book.language = "en";
	InlineRun te {InlineKind::Strong, QStringLiteral("తెలుగు")}; te.language = "te-IN";
	InlineRun ar {InlineKind::Emphasis, QStringLiteral("العربية")}; ar.language = "ar";
	InlineRun call {InlineKind::Plain, "1"}; call.noteTarget = "note";
	Block body {BlockKind::Paragraph, QStringLiteral("English తెలుగుالعربية1")};
	body.runs = {{InlineKind::Plain,"English "}, te, ar, call};
	TableRun header {InlineKind::Plain, te.text}; header.language = "te";
	TableRun arabic {InlineKind::Plain, ar.text}; arabic.language = "ar";
	Block grid; grid.kind = BlockKind::Table; grid.table.columns = 1; grid.table.headerRows = 1;
	TableParagraph head {te.text}; head.runs = {header};
	TableParagraph cell {ar.text}; cell.runs = {arabic};
	grid.table.cells = {{{head}},{{cell}}};
	NoteParagraph note {te.text}; note.runs = {header};
	book.notes = {{"note","1",false,{note}}}; book.blocks = {body,grid};
	for (bool appearance : {false,true}) {
		book.preserveTextAppearance = appearance;
		const auto path = temp.filePath(appearance ? "appearance.epub" : "semantic.epub");
		const auto result = writeBook(book,path); QVERIFY2(result.exported(),qPrintable(result.detail));
		UnZip zip; QCOMPARE(zip.openArchive(path),UnZip::Ok);
		const auto xml = archiveEntry(zip,"OEBPS/chapter.xhtml"); QVERIFY(isWellFormed(xml));
		QVERIFY(xml.contains("<strong><span lang=\"te-IN\" xml:lang=\"te-IN\">"));
		QVERIFY(xml.contains("<em><span lang=\"ar\" xml:lang=\"ar\">"));
		QCOMPARE(xml.count("lang=\"te\" xml:lang=\"te\""),2); // header and live note
		QCOMPARE(xml.count("role=\"table\""),1); QCOMPARE(xml.count("role=\"rowgroup\""),2);
		QCOMPARE(xml.count("role=\"row\""),2); QCOMPARE(xml.count("role=\"columnheader\""),1);
		QCOMPARE(xml.count("role=\"cell\""),1); QVERIFY(xml.contains("scope=\"col\""));
		QVERIFY(!xml.contains("style=\"\"")); zip.closeArchive();
	}
	int index = 0;
	for (const auto& invalid : {QString("te_IN"),QString(" te"),QString("ar-"),QString("en-a"),QString("te<script>"),QString(256,'a')})
		for (int place = 0; place < 3; ++place) {
			auto bad = book;
			if (place == 0) bad.blocks[0].runs[1].language = invalid;
			if (place == 1) bad.blocks[1].table.cells[0].paragraphs[0].runs[0].language = invalid;
			if (place == 2) bad.notes[0].paragraphs[0].runs[0].language = invalid;
			const auto path = temp.filePath(QString::number(index++)+"-invalid.epub");
			QCOMPARE(writeBook(bad,path).status,Status::InvalidInput); QVERIFY(!QFileInfo::exists(path));
		}
	auto bad = book; InlineRun anchor; anchor.anchor = "target"; anchor.language = "te";
	bad.blocks[0].runs.prepend(anchor); QVERIFY(!validInternalLinks(bad.blocks));
}

void EpubExportTests::writesSemanticInlineRuns()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks[1].text = QStringLiteral("Before bold & italic after");
	book.blocks[1].runs = {
		{ EpubExport::InlineKind::Plain, QStringLiteral("Before ") },
		{ EpubExport::InlineKind::Strong, QStringLiteral("bold & ") },
		{ EpubExport::InlineKind::Emphasis, QStringLiteral("italic") },
		{ EpubExport::InlineKind::Plain, QStringLiteral(" after") }
	};
	const QString output = temp.filePath(QStringLiteral("inline.epub"));
	QVERIFY(EpubExport::writeBook(book, output).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(output), UnZip::Ok);
	const QByteArray chapter = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(isWellFormed(chapter));
	QVERIFY(chapter.contains("Before <strong>bold &amp; </strong><em>italic</em> after"));
	archive.closeArchive();
	book.blocks[1].runs[1].text = QStringLiteral("wrong");
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("invalid.epub"))).status,
		EpubExport::Status::InvalidInput);
}

void EpubExportTests::writesFlatBulletLists()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks = {
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("Intro"), 0 },
		{ EpubExport::BlockKind::BulletItem, QStringLiteral("First & item"), 0, {}, true },
		{ EpubExport::BlockKind::BulletItem, QStringLiteral("Second item"), 0 },
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("Bridge"), 0 },
		{ EpubExport::BlockKind::BulletItem, QStringLiteral("Third item"), 0, {}, true }
	};
	const QString output = temp.filePath(QStringLiteral("bullets.epub"));
	QVERIFY(EpubExport::writeBook(book, output).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(output), UnZip::Ok);
	const QByteArray chapter = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(isWellFormed(chapter));
	QCOMPARE(chapter.count("<ul role=\"list\">"), 2);
	QCOMPARE(chapter.count("<li>"), 3);
	QVERIFY(chapter.contains("<ul role=\"list\"><li>First &amp; item</li><li>Second item</li></ul><p>Bridge</p>"));
	archive.closeArchive();
	book.blocks[1].text.clear();
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("invalid-bullets.epub"))).status,
		EpubExport::Status::InvalidInput);
}

void EpubExportTests::writesNestedStandardBullets()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks = {
		{ EpubExport::BlockKind::BulletItem, QStringLiteral("Parent"), 0, {}, true },
		{ EpubExport::BlockKind::BulletItem, QStringLiteral("Child & one"), 0, {}, true },
		{ EpubExport::BlockKind::BulletItem, QStringLiteral("Child two"), 0 },
		{ EpubExport::BlockKind::BulletItem, QStringLiteral("Next parent"), 0 }
	};
	book.blocks[1].listLevel = 1;
	book.blocks[2].listLevel = 1;
	const QString output = temp.filePath(QStringLiteral("nested-bullets.epub"));
	QVERIFY(EpubExport::writeBook(book, output).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(output), UnZip::Ok);
	const QByteArray chapter = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(isWellFormed(chapter));
	QVERIFY(chapter.contains("<ul role=\"list\"><li>Parent<ul role=\"list\"><li>Child &amp; one</li><li>Child two</li></ul></li><li>Next parent</li></ul>"));
	archive.closeArchive();
	book.blocks[0].listLevel = 1;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("orphan-nested.epub"))).status,
		EpubExport::Status::InvalidInput);
}

void EpubExportTests::writesCustomBulletSymbols()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks = {{BlockKind::BulletItem, QStringLiteral("Parent & text"), 0, {}, true},
		{BlockKind::BulletItem, QStringLiteral("Nested తెలుగు"), 0, {}, true},
		{BlockKind::BulletItem, QStringLiteral("Standard sibling")},
		{BlockKind::BulletItem, QStringLiteral("RTL star")}};
	book.blocks[0].bulletLabel = QStringLiteral("<");
	book.blocks[0].externalLink = QStringLiteral("https://example.com/bullets?a=1&b=2");
	book.blocks[1].bulletLabel = QStringLiteral("\U0001F539");
	book.blocks[1].listLevel = 1;
	book.blocks[1].runs = {{InlineKind::Strong, book.blocks[1].text}};
	book.blocks[3].bulletLabel = QStringLiteral("*");
	book.blocks[3].direction = TextDirection::Rtl;
	book.blocks[3].alignment = TextAlignment::Right;
	for (bool appearance : {false, true})
	{
		book.preserveTextAppearance = appearance;
		const auto path = temp.filePath(appearance ? QStringLiteral("appearance.epub") : QStringLiteral("plain.epub"));
		QVERIFY(writeBook(book, path).exported());
		UnZip archive;
		QCOMPARE(archive.openArchive(path), UnZip::Ok);
		const auto chapter = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
		QVERIFY(isWellFormed(chapter));
		QCOMPARE(chapter.count("class=\"scribus-bullet-label\""), 3);
		QVERIFY(chapter.contains("<bdi class=\"scribus-bullet-label\" dir=\"ltr\">&lt;</bdi> <a href=\"https://example.com/bullets?a=1&amp;b=2\">Parent &amp; text</a>"));
		QVERIFY(chapter.contains(QStringLiteral("<bdi class=\"scribus-bullet-label\" dir=\"ltr\">🔹</bdi> <strong>Nested తెలుగు</strong>").toUtf8()));
		QVERIFY(chapter.contains("<li>Standard sibling</li>"));
		QVERIFY(chapter.contains("<li dir=\"rtl\" class=\"scribus-align-right scribus-custom-bullet\">"));
		QVERIFY(archiveEntry(archive, QStringLiteral("OEBPS/styles.css")).contains("li.scribus-custom-bullet { list-style-type: none; }"));
		archive.closeArchive();
		QCOMPARE(writeBook(book, path).status, Status::OutputExists);
	}
	for (const auto& label : {QStringLiteral("**"), QStringLiteral("word"), QStringLiteral("1"), QStringLiteral("\ue000"),
		QStringLiteral("\u202e"), QStringLiteral("\u25AA\ufe0f"), QStringLiteral("\ufffc"), QStringLiteral("\ufffd"),
		QStringLiteral("\u2800"), QString(QChar(0xd800))})
	{
		auto bad = book;
		bad.blocks[0].bulletLabel = label;
		const auto path = temp.filePath(QStringLiteral("bad.epub"));
		QCOMPARE(writeBook(bad, path).status, Status::InvalidInput);
		QVERIFY(!QFile::exists(path));
	}
	for (const auto kind : {BlockKind::Paragraph, BlockKind::Heading, BlockKind::OrderedItem})
	{
		auto bad = sampleBook();
		bad.blocks = {{kind, QStringLiteral("Not a bullet"), kind == BlockKind::Heading ? 1 : 0}};
		bad.blocks[0].bulletLabel = QStringLiteral("*");
		QCOMPARE(writeBook(bad, temp.filePath(QStringLiteral("wrong-kind.epub"))).status, Status::InvalidInput);
	}
}

void EpubExportTests::writesNestedDecimalLists()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks = {
		{ BlockKind::OrderedItem, QStringLiteral("Parent"), 0, {}, true, 3 },
		{ BlockKind::OrderedItem, QStringLiteral("Child & one"), 0, {}, true, 2 },
		{ BlockKind::OrderedItem, QStringLiteral("Child two"), 0, {}, false, 2 },
		{ BlockKind::OrderedItem, QStringLiteral("Next parent"), 0, {}, false, 3 },
		{ BlockKind::OrderedItem, QStringLiteral("New child"), 0, {}, true, 5 },
		{ BlockKind::Paragraph, QStringLiteral("After list") },
		{ BlockKind::OrderedItem, QStringLiteral("Separate list"), 0, {}, true, 1 }
	};
	for (int index : {1, 2, 4})
		book.blocks[index].listLevel = 1;
	book.blocks[0].direction = TextDirection::Rtl;
	book.blocks[2].runs = { { InlineKind::Strong, QStringLiteral("Child two") } };
	const QString output = temp.filePath("nested-decimal.epub");
	QVERIFY(writeBook(book, output).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(output), UnZip::Ok);
	const QByteArray bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(bytes));
	QVERIFY(navigationOutline(bytes).listsInsideEntries);
	QVERIFY(bytes.contains("<ol dir=\"rtl\" start=\"3\">"));
	QVERIFY(bytes.contains("<ol dir=\"ltr\" role=\"list\" start=\"2\">"));
	QVERIFY(bytes.contains("<li style=\"list-style-type: none;\"><span dir=\"ltr\" aria-hidden=\"true\">3.2.</span> Child &amp; one</li>"));
	QVERIFY(bytes.contains("3.3.</span> <strong>Child two</strong></li>"));
	QVERIFY(bytes.contains("4.5.</span> New child</li>"));
	QCOMPARE(bytes.count("<ol"), 4);
	QVERIFY(bytes.contains("</ol></li></ol><p>After list</p><ol>"));
	archive.closeArchive();
	auto rejected = [&](const QString& name) {
		const QString path = temp.filePath(name + ".epub");
		QCOMPARE(writeBook(book, path).status, Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(path));
	};
	book.blocks[0].listLevel = 1;
	rejected("orphan");
	book.blocks[0].listLevel = 0;
	book.blocks[1].listLevel = 2;
	rejected("too-deep");
	book.blocks[1].listLevel = 1;
	book.blocks[2].startsList = true;
	rejected("child-restart");
	book.blocks[2].startsList = false;
	book.blocks[2].listStart = 4;
	rejected("child-start-change");
	book.blocks[2].listStart = 2;
	book.blocks[0].listStart = book.blocks[3].listStart = std::numeric_limits<int>::max();
	rejected("parent-overflow");
}

void EpubExportTests::writesNestedMixedLists()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	const OrderedStyle formats[] = { OrderedStyle::Decimal, OrderedStyle::LowerRoman,
		OrderedStyle::UpperRoman, OrderedStyle::LowerAlpha, OrderedStyle::UpperAlpha };
	const QString third[] = { "3", "iii", "III", "c", "C" };
	const QString fourth[] = { "4", "iv", "IV", "d", "D" };
	const QString second[] = { "2", "ii", "II", "b", "B" };
	auto book = sampleBook();
	for (int parent = 0; parent < 5; ++parent)
		for (int child = 0; child < 5; ++child)
		{
			book.blocks = {
				{ BlockKind::OrderedItem, "Parent", 0, {}, true, 3, formats[parent] },
				{ BlockKind::OrderedItem, "Child one", 0, {}, true, 2, formats[child] },
				{ BlockKind::OrderedItem, "Child two", 0, {}, false, 2, formats[child] },
				{ BlockKind::OrderedItem, "Next parent", 0, {}, parent != child, 3, formats[parent] },
				{ BlockKind::OrderedItem, "Child three", 0, {}, true, 2, formats[child] }
			};
			for (int index : {1, 2, 4})
				book.blocks[index].listLevel = 1;
			const QString output = temp.filePath(QStringLiteral("mixed-%1-%2.epub").arg(parent).arg(child));
			QVERIFY(writeBook(book, output).exported());
			UnZip archive;
			QCOMPARE(archive.openArchive(output), UnZip::Ok);
			const QByteArray bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
			QVERIFY(isWellFormed(bytes));
			QVERIFY(navigationOutline(bytes).listsInsideEntries);
			QCOMPARE(bytes.count("<ol"), parent == child ? 3 : 4);
			for (const QString& label : { third[parent] + "." + second[child] + ".",
				third[parent] + "." + third[child] + ".",
				(parent == child ? fourth[parent] : third[parent]) + "." + second[child] + "." })
				QVERIFY2(bytes.contains((">" + label + "</span>").toUtf8()), qPrintable(label));
			archive.closeArchive();
		}
	// Replace the second child's format; only its nested ol should reopen.
	book.blocks[2].orderedStyle = OrderedStyle::UpperRoman;
	book.blocks[2].startsList = true;
	book.blocks[3].startsList = true;
	const QString switched = temp.filePath("child-switch.epub");
	QVERIFY(writeBook(book, switched).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(switched), UnZip::Ok);
	const auto bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(bytes));
	QVERIFY(navigationOutline(bytes).listsInsideEntries);
	QVERIFY(bytes.contains("C.II.</span> Child two"));
	QVERIFY(bytes.contains("</ol><ol role=\"list\" start=\"2\" type=\"I\">"));
	archive.closeArchive();
	book.blocks[2].startsList = false;
	const QString invalid = temp.filePath("missing-child-restart.epub");
	QCOMPARE(writeBook(book, invalid).status, Status::InvalidInput);
	QVERIFY(!QFileInfo::exists(invalid));
	book.blocks = {
		{ BlockKind::OrderedItem, "Roman boundary", 0, {}, true, 3999, OrderedStyle::UpperRoman },
		{ BlockKind::OrderedItem, "Alpha boundary", 0, {}, true, 26, OrderedStyle::LowerAlpha }
	};
	book.blocks[1].listLevel = 1;
	const QString edge = temp.filePath("mixed-boundaries.epub");
	QVERIFY(writeBook(book, edge).exported());
	QCOMPARE(archive.openArchive(edge), UnZip::Ok);
	QVERIFY(archiveEntry(archive, "OEBPS/chapter.xhtml").contains("MMMCMXCIX.z.</span>"));
	archive.closeArchive();
	book.blocks[1].listStart = 27;
	QCOMPARE(writeBook(book, temp.filePath("alpha-overflow.epub")).status, Status::InvalidInput);
	book.blocks[0].listStart = 4000;
	book.blocks[1].listStart = 1;
	QCOMPARE(writeBook(book, temp.filePath("roman-overflow.epub")).status, Status::InvalidInput);
	book.blocks[0].listStart = 1;
	const QString defaults = temp.filePath("mixed-default-start.epub");
	QVERIFY(writeBook(book, defaults).exported());
	QCOMPARE(archive.openArchive(defaults), UnZip::Ok);
	const auto defaultBytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QVERIFY(defaultBytes.contains("<ol role=\"list\" type=\"a\">"));
	QVERIFY(defaultBytes.contains("I.a.</span>"));
	archive.closeArchive();
}

void EpubExportTests::writesLocalDecimalLists()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks = {
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("Intro"), 0 },
		{ EpubExport::BlockKind::OrderedItem, QStringLiteral("First & item"), 0, {}, true, 3 },
		{ EpubExport::BlockKind::OrderedItem, QStringLiteral("Second item"), 0, {}, false, 3 },
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("Bridge"), 0 },
		{ EpubExport::BlockKind::OrderedItem, QStringLiteral("Fresh item"), 0, {}, true, 1 }
	};
	const QString output = temp.filePath(QStringLiteral("numbers.epub"));
	QVERIFY(EpubExport::writeBook(book, output).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(output), UnZip::Ok);
	const QByteArray chapter = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(isWellFormed(chapter));
	QCOMPARE(chapter.count("<ol"), 2);
	QVERIFY(chapter.contains("<ol start=\"3\"><li>First &amp; item</li><li>Second item</li></ol>"));
	QVERIFY(chapter.contains("<p>Bridge</p><ol><li>Fresh item</li></ol>"));
	archive.closeArchive();
	book.blocks[1].listStart = 0;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("invalid-start.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[1].listStart = 3;
	book.blocks[2].listStart = 4;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("inconsistent-start.epub"))).status,
		EpubExport::Status::InvalidInput);
}

void EpubExportTests::writesBoundedRomanLists()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks = {
		{ EpubExport::BlockKind::OrderedItem, QStringLiteral("Lower first"), 0, {}, true, 3,
			EpubExport::OrderedStyle::LowerRoman },
		{ EpubExport::BlockKind::OrderedItem, QStringLiteral("Lower second"), 0, {}, false, 3,
			EpubExport::OrderedStyle::LowerRoman },
		{ EpubExport::BlockKind::OrderedItem, QStringLiteral("Upper first"), 0, {}, true, 7,
			EpubExport::OrderedStyle::UpperRoman }
	};
	const QString output = temp.filePath(QStringLiteral("roman.epub"));
	QVERIFY(EpubExport::writeBook(book, output).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(output), UnZip::Ok);
	const QByteArray chapter = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(isWellFormed(chapter));
	QVERIFY(chapter.contains("<ol start=\"3\" type=\"i\"><li>Lower first</li><li>Lower second</li></ol>"));
	QVERIFY(chapter.contains("<ol start=\"7\" type=\"I\"><li>Upper first</li></ol>"));
	archive.closeArchive();
	book.blocks[1].orderedStyle = EpubExport::OrderedStyle::UpperRoman;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("mixed-run.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks.removeAt(1);
	book.blocks[0].listStart = 4000;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("roman-overflow.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].listStart = 3999;
	QVERIFY(EpubExport::writeBook(book, temp.filePath(QStringLiteral("roman-edge.epub"))).exported());
}

void EpubExportTests::writesBoundedAlphabeticLists()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks = {
		{ EpubExport::BlockKind::OrderedItem, QStringLiteral("Lower Y"), 0, {}, true, 25,
			EpubExport::OrderedStyle::LowerAlpha },
		{ EpubExport::BlockKind::OrderedItem, QStringLiteral("Lower Z"), 0, {}, false, 25,
			EpubExport::OrderedStyle::LowerAlpha },
		{ EpubExport::BlockKind::OrderedItem, QStringLiteral("Upper A"), 0, {}, true, 1,
			EpubExport::OrderedStyle::UpperAlpha }
	};
	const QString output = temp.filePath(QStringLiteral("alphabetic.epub"));
	QVERIFY(EpubExport::writeBook(book, output).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(output), UnZip::Ok);
	const QByteArray chapter = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(isWellFormed(chapter));
	QVERIFY(chapter.contains("<ol start=\"25\" type=\"a\"><li>Lower Y</li><li>Lower Z</li></ol>"));
	QVERIFY(chapter.contains("<ol type=\"A\"><li>Upper A</li></ol>"));
	archive.closeArchive();
	const QString sampleOutput = qEnvironmentVariable("SCRIBUS_EPUB_ALPHA_SAMPLE_OUTPUT");
	if (!sampleOutput.isEmpty())
	{
		QVERIFY(!QFileInfo::exists(sampleOutput));
		QVERIFY(QFile::copy(output, sampleOutput));
	}
	book.blocks[0].listStart = 26;
	book.blocks[1].listStart = 26;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("alphabetic-overflow.epub"))).status,
		EpubExport::Status::InvalidInput);
}

void EpubExportTests::writesParagraphBaseDirections()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks = {
		{ EpubExport::BlockKind::Heading, QStringLiteral("שלום"), 1 },
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("مرحبا"), 0 },
		{ EpubExport::BlockKind::BulletItem, QStringLiteral("ראשון"), 0, {}, true },
		{ EpubExport::BlockKind::BulletItem, QStringLiteral("Second"), 0 },
		{ EpubExport::BlockKind::Heading, QStringLiteral("English section"), 2 },
	};
	book.blocks[0].direction = EpubExport::TextDirection::Rtl;
	book.blocks[1].direction = EpubExport::TextDirection::Rtl;
	book.blocks[2].direction = EpubExport::TextDirection::Rtl;
	const QString output = temp.filePath(QStringLiteral("direction.epub"));
	QVERIFY(EpubExport::writeBook(book, output).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(output), UnZip::Ok);
	const QByteArray chapter = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	const QByteArray nav = archiveEntry(archive, QStringLiteral("OEBPS/nav.xhtml"));
	QVERIFY(isWellFormed(chapter));
	QVERIFY(isWellFormed(nav));
	QVERIFY(chapter.contains("<h1 dir=\"rtl\" class=\"scribus-align-left\" id=\"h1\">"));
	QVERIFY(chapter.contains("<p dir=\"rtl\" class=\"scribus-align-left\">"));
	QVERIFY(chapter.contains("<ul role=\"list\" dir=\"rtl\"><li dir=\"rtl\" class=\"scribus-align-left\">"));
	QVERIFY(chapter.contains("<li dir=\"ltr\">Second</li>"));
	QVERIFY(nav.contains("<li dir=\"rtl\">"));
	QVERIFY(nav.contains("<li dir=\"ltr\">"));
	QVERIFY(nav.contains("href=\"chapter.xhtml#h1\""));
	archive.closeArchive();
	book.blocks[0].direction = static_cast<EpubExport::TextDirection>(-1);
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("invalid-direction.epub"))).status,
		EpubExport::Status::InvalidInput);
}

void EpubExportTests::writesParagraphAlignmentStyles()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks = {
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("Left"), 0 },
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("Center"), 0 },
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("Right"), 0 },
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("Justify"), 0 }
	};
	book.blocks[1].alignment = EpubExport::TextAlignment::Center;
	book.blocks[2].alignment = EpubExport::TextAlignment::Right;
	book.blocks[3].alignment = EpubExport::TextAlignment::Justify;
	const QString output = temp.filePath(QStringLiteral("alignment.epub"));
	QVERIFY(EpubExport::writeBook(book, output).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(output), UnZip::Ok);
	const QByteArray chapter = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(isWellFormed(chapter));
	QVERIFY(chapter.contains("<p>Left</p>"));
	QVERIFY(chapter.contains("<p class=\"scribus-align-center\">Center</p>"));
	QVERIFY(chapter.contains("<p class=\"scribus-align-right\">Right</p>"));
	QVERIFY(chapter.contains("<p class=\"scribus-align-justify\">Justify</p>"));
	const QByteArray css = archiveEntry(archive, QStringLiteral("OEBPS/styles.css"));
	QVERIFY(css.contains(".scribus-align-left { text-align: left; }"));
	QVERIFY(css.contains(".scribus-align-center { text-align: center; }"));
	QVERIFY(css.contains(".scribus-align-right { text-align: right; }"));
	QVERIFY(css.contains(".scribus-align-justify { text-align: justify; }"));
	archive.closeArchive();
	book.blocks[1].alignment = static_cast<EpubExport::TextAlignment>(-1);
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("invalid-alignment.epub"))).status,
		EpubExport::Status::InvalidInput);
}

void EpubExportTests::preservesParagraphSpacingAndIndents()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks = {
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("LTR text"), 0 },
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("RTL text"), 0 }
	};
	book.blocks[0].metrics = { 18.0, 7.0, -4.0, 6.0, 3.0 };
	book.blocks[1].metrics = book.blocks[0].metrics;
	book.blocks[1].direction = EpubExport::TextDirection::Rtl;
	const QString output = temp.filePath(QStringLiteral("paragraph-metrics.epub"));
	QVERIFY(EpubExport::writeBook(book, output).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(output), UnZip::Ok);
	const QByteArray chapter = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(isWellFormed(chapter));
	QVERIFY(chapter.contains("style=\"margin-left:18.000000pt; margin-right:7.000000pt; text-indent:-4.000000pt; margin-top:6.000000pt; margin-bottom:3.000000pt\""));
	QVERIFY(chapter.contains("style=\"margin-left:7.000000pt; margin-right:18.000000pt; text-indent:-4.000000pt; margin-top:6.000000pt; margin-bottom:3.000000pt\""));
	archive.closeArchive();
	book.blocks[0].metrics.leftIndent = std::numeric_limits<double>::infinity();
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("infinite-indent.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].metrics.leftIndent = 18.0;
	book.blocks[0].kind = EpubExport::BlockKind::BulletItem;
	book.blocks[0].startsList = true;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("styled-list.epub"))).status,
		EpubExport::Status::InvalidInput);
}

void EpubExportTests::writesInlineImagesWithoutLeakingTokens()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	QImage pixels(2, 2, QImage::Format_RGB32);
	pixels.fill(Qt::red);
	QByteArray png, jpeg;
	QBuffer pngBuffer(&png), jpegBuffer(&jpeg);
	QVERIFY(pngBuffer.open(QIODevice::WriteOnly));
	QVERIFY(jpegBuffer.open(QIODevice::WriteOnly));
	QVERIFY(pixels.save(&pngBuffer, "PNG"));
	QVERIFY(pixels.save(&jpegBuffer, "JPEG"));
	const QString token(QChar::ObjectReplacementCharacter);
	InlineRun image { InlineKind::Strong, token, 0, "Red & తెలుగు", false, 35 };
	InlineRun decorative { InlineKind::Plain, token, 1, {}, true };
	auto book = sampleBook();
	book.images = { { png, "image/png" }, { jpeg, "image/jpeg" } };
	book.blocks = {
		{ BlockKind::Heading, "Title " + token, 1, { {InlineKind::Plain, "Title "}, image } },
		{ BlockKind::Paragraph, "Before" + token + "After", 0,
			{ {InlineKind::Plain, "Before"}, image, {InlineKind::Emphasis, "After"} } },
		{ BlockKind::BulletItem, token, 0, {decorative}, true },
		{ BlockKind::Heading, "Second", 1 },
		{ BlockKind::Paragraph, token, 0, {image} }
	};
	const QString path = temp.filePath("inline.epub");
	QVERIFY(writeBook(book, path).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(path), UnZip::Ok);
	const auto chapter = archiveEntry(archive, "OEBPS/chapter.xhtml");
	const auto nav = archiveEntry(archive, "OEBPS/nav.xhtml");
	QVERIFY(isWellFormed(chapter));
	QVERIFY(isWellFormed(nav));
	QVERIFY(!chapter.contains(token.toUtf8()));
	QVERIFY(!nav.contains(token.toUtf8()));
	QVERIFY(nav.contains("Title Red &amp;"));
	QVERIFY(chapter.contains("<p>Before<strong><img class=\"scribus-inline-image\""));
	QVERIFY(chapter.contains("alt=\"Red &amp;"));
	QVERIFY(chapter.contains("style=\"width: 35%;\"/></strong><em>After</em></p>"));
	QVERIFY(chapter.contains("alt=\"\" role=\"presentation\""));
	QVERIFY(archiveEntry(archive, "OEBPS/chapter-2.xhtml").contains("src=\"images/image-1.png\""));
	QCOMPARE(archiveEntry(archive, "OEBPS/images/image-1.png"), png);
	QCOMPARE(archiveEntry(archive, "OEBPS/images/image-2.jpg"), jpeg);
	archive.closeArchive();
	auto rejected = [&](const QString& name) {
		const auto destination = temp.filePath(name + ".epub");
		QCOMPARE(writeBook(book, destination).status, Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(destination));
	};
	book.blocks[1].runs[1].imageIndex = 2;
	rejected("missing-asset");
	book.blocks[1].runs[1].imageIndex = 0;
	book.blocks[1].runs[1].imageAlt.clear();
	const auto optionalPath = temp.filePath(QStringLiteral("optional-inline-alt.epub"));
	QVERIFY(writeBook(book, optionalPath).exported());
	UnZip optionalArchive;
	QCOMPARE(optionalArchive.openArchive(optionalPath), UnZip::Ok);
	const auto optionalMarkup = archiveEntry(optionalArchive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(optionalMarkup.contains("alt=\"\""));
	QVERIFY(optionalMarkup.contains("alt=\"\" role=\"presentation\"")); // The separate explicit decoration remains.
	book.blocks[1].runs[1].imageAlt = "Image";
	book.blocks[1].runs[1].imageWidthPercent = 101;
	rejected("invalid-width");
	book.blocks[1].runs[1].imageWidthPercent = 0;
	book.blocks[1].runs.clear();
	rejected("unresolved-token");
}

void EpubExportTests::writesOwnLineHeadingImages_data()
{
	QTest::addColumn<int>("level"); QTest::addColumn<bool>("rtl"); QTest::addColumn<bool>("caption");
	for (int level = 1; level <= 6; ++level) for (bool rtl : {false,true}) for (bool caption : {false,true})
		QTest::newRow(qPrintable(QString("h%1-rtl%2-caption%3").arg(level).arg(rtl).arg(caption))) << level << rtl << caption;
}

void EpubExportTests::writesOwnLineHeadingImages()
{
	using namespace EpubExport; QFETCH(int,level); QFETCH(bool,rtl); QFETCH(bool,caption);
	QTemporaryDir dir; QVERIFY(dir.isValid());
	QImage pixels(8,8,QImage::Format_RGB32); pixels.fill(Qt::blue); QByteArray png; QBuffer buffer(&png);
	QVERIFY(buffer.open(QIODevice::WriteOnly)); QVERIFY(pixels.save(&buffer,"PNG"));
	const QString token(QChar::ObjectReplacementCharacter);
	InlineRun image {InlineKind::Plain,token,0,QString::fromUtf8("తెలుగు చిత్రం"),false,35}; image.headingImageBlock = true; image.imageAltLanguage = "te";
	if (caption) { image.caption = "Caption & words"; image.captionSizePercent = 80; image.captionAlignment = TextAlignment::Right; }
	Book book {QString("urn:heading:h%1:rtl%2:caption%3").arg(level).arg(rtl).arg(caption),"Heading image proof","en"};
	Block heading {BlockKind::Heading,"Before "+token+" middle "+token+" end",level,
		{{InlineKind::Strong,"Before "},image,{InlineKind::Emphasis," middle "},image,{InlineKind::Plain," end"}}};
	heading.direction = rtl ? TextDirection::Rtl : TextDirection::Ltr; book.blocks = {heading}; book.images = {{png,"image/png"}};
	const auto path = dir.filePath("heading.epub"); const auto output = writeBook(book,path); QVERIFY2(output.exported(),qPrintable(output.detail));
	UnZip zip; QCOMPARE(zip.openArchive(path),UnZip::Ok); const auto xml = archiveEntry(zip,"OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(xml)); QVERIFY(!xml.contains("<figure") && !xml.contains("<div") && !xml.contains("<table"));
	QCOMPARE(xml.count("scribus-inline-figure scribus-heading-image"),2); QCOMPARE(xml.count("lang=\"te\" xml:lang=\"te\""),2);
	QVERIFY(xml.contains(QString("<h%1").arg(level).toUtf8())); QCOMPARE(xml.count(QString("</h%1>").arg(level).toUtf8()),1);
	QVERIFY(xml.contains("<strong>Before </strong>") && xml.contains("<em> middle </em>"));
	QVERIFY(xml.contains("width: 35%;\"><img") && xml.contains("width: 100%;"));
	QVERIFY(archiveEntry(zip,"OEBPS/styles.css").contains(".scribus-inline-figure.scribus-heading-image { display: block; clear: both; max-width: 100%; }"));
	const auto nav = archiveEntry(zip,"OEBPS/nav.xhtml"); QVERIFY(nav.contains("Before middle end")); QVERIFY(!nav.contains(QString::fromUtf8("తెలుగు చిత్రం").toUtf8())); QVERIFY(!nav.contains("Caption"));
	QCOMPARE(xml.count("role=\"figure\""),caption ? 2 : 0); QCOMPARE(archiveEntry(zip,"OEBPS/images/image-1.png"),png); zip.closeArchive();
	QCOMPARE(writeBook(book,path).status,Status::OutputExists);
	const auto reject = [&](Book invalid) { const auto target = dir.filePath("invalid.epub"); QCOMPARE(writeBook(invalid,target).status,Status::InvalidInput); QVERIFY(!QFileInfo::exists(target)); };
	auto invalid = book; invalid.blocks[0].kind = BlockKind::Paragraph; invalid.blocks[0].headingLevel = 0; reject(invalid);
	invalid = book; invalid.blocks[0].runs[1].kind = InlineKind::Strong; reject(invalid);
	invalid = book; invalid.blocks[0].runs[0].headingImageBlock = true; reject(invalid);
	auto vector = book; vector.identifier += ":vector"; vector.title += " vector";
	vector.images[0] = rectangleImageAsset({24,16,"#1969cd","none",0,0.75,1});
	const auto vectorPath = dir.filePath("vector.epub"); QVERIFY(writeBook(vector,vectorPath).exported());
	QCOMPARE(zip.openArchive(vectorPath),UnZip::Ok); QCOMPARE(archiveEntry(zip,"OEBPS/images/image-1.svg"),vector.images[0].data);
	QVERIFY(archiveEntry(zip,"OEBPS/content.opf").contains("properties=\"svg\"")); zip.closeArchive();
	auto imageOnly = book; imageOnly.blocks[0].text = token; imageOnly.blocks[0].runs = {image};
	const auto imageOnlyPath = dir.filePath("image-only.epub"); QVERIFY(writeBook(imageOnly,imageOnlyPath).exported());
	QCOMPARE(zip.openArchive(imageOnlyPath),UnZip::Ok); QVERIFY(archiveEntry(zip,"OEBPS/nav.xhtml").contains(image.imageAlt.toUtf8())); zip.closeArchive();
	imageOnly.blocks[0].runs[0].imageAlt.clear(); reject(imageOnly);
	for (auto& run : book.blocks[0].runs) run.headingImageBlock = false;
	const auto legacy = dir.filePath("inline.epub"); QVERIFY(writeBook(book,legacy).exported());
	QCOMPARE(zip.openArchive(legacy),UnZip::Ok); QVERIFY(!archiveEntry(zip,"OEBPS/styles.css").contains("scribus-heading-image")); zip.closeArchive();
	const auto root = qEnvironmentVariable("APSCRIBE_EPUB_HEADING_IMAGE_PROOFS");
	if (!root.isEmpty()) {
		QVERIFY(QDir(root).exists()); QVERIFY(QFile::copy(path,QDir(root).filePath(QString::fromLatin1(QTest::currentDataTag())+"-writer.epub")));
		QVERIFY(QFile::copy(vectorPath,QDir(root).filePath(QString::fromLatin1(QTest::currentDataTag())+"-vector.epub")));
		QVERIFY(QFile::copy(imageOnlyPath,QDir(root).filePath(QString::fromLatin1(QTest::currentDataTag())+"-image-only.epub")));
	}
}

void EpubExportTests::writesHeadingBlockFlow_data()
{
	QTest::addColumn<int>("level");QTest::addColumn<int>("placement");QTest::addColumn<bool>("group");QTest::addColumn<bool>("rtl");QTest::addColumn<bool>("appearance");
	for(int level:{1,3,6})for(int placement=0;placement<4;++placement)for(bool group:{false,true})for(bool rtl:{false,true})for(bool appearance:{false,true})
		QTest::newRow(qPrintable(QString("h%1-place%2-group%3-rtl%4-css%5").arg(level).arg(placement).arg(group).arg(rtl).arg(appearance)))<<level<<placement<<group<<rtl<<appearance;
}
void EpubExportTests::writesHeadingBlockFlow()
{
	using namespace EpubExport;QFETCH(int,level);QFETCH(int,placement);QFETCH(bool,group);QFETCH(bool,rtl);QFETCH(bool,appearance);
	TextContainer flow;flow.key="source-heading";flow.paragraphFlow=true;flow.headingLevel=level;
	flow.headingLabel=placement==0||placement==2?"Title తెలుగు":placement==1?"Title العربية":"Title middle end";
	if(appearance){flow.margins={12,6,0,7,3};flow.appearance.backgroundColor="#ddeeff";}
	QVector<Block> parts;bool primary=false;
	const auto text=[&](const QString& words){Block b{primary?BlockKind::Paragraph:BlockKind::Heading,words,primary?0:level};b.headingOwner=flow.key;b.headingContinuationLevel=primary?level:0;b.direction=rtl?TextDirection::Rtl:TextDirection::Ltr;b.baseFontSize=appearance?12:0;b.containers={flow};parts.append(b);primary=true;};
	const auto object=[&](){
		if(group){Block member{BlockKind::Heading,"Member heading",qMin(6,level+1)};member.containers={flow};parts.append(member);Block prose{BlockKind::Paragraph,"Group words"};prose.containers={flow};parts.append(prose);}
		Block table{BlockKind::Table};table.table.columns=2;table.table.headerRows=1;table.table.rtl=rtl;
		table.table.cells={{{{"Name"}}},{{{"Value"}}},{{{"One"}}},{{{"Two"}}}};table.containers={flow};parts.append(table);
	};
	if(placement==0){object();text("Title తెలుగు");}else if(placement==1){text("Title ");object();text("العربية");}
	else if(placement==2){text("Title తెలుగు");object();}else{text("Title ");object();text("middle ");object();text("end");}
	Book book{"urn:apscribe:heading-flow:"+QString::fromLatin1(QTest::currentDataTag()),"Heading Flow "+QString::fromLatin1(QTest::currentDataTag()),"en"};
	book.preserveTextAppearance=appearance;book.chapterSplitLevel=level;book.blocks={{BlockKind::Heading,"Previous",1},{BlockKind::Paragraph,"Previous body"}};book.blocks+=parts;book.blocks.append({BlockKind::Heading,"Next",1});
	QVERIFY(validTextContainers(book.blocks));const auto outline=chapterOutline(book);QCOMPARE(outline.size(),3);QCOMPARE(outline[1].title,flow.headingLabel);
	QTemporaryDir dir;QVERIFY(dir.isValid());const auto path=dir.filePath("heading.epub");const auto written=writeBook(book,path);QVERIFY2(written.exported(),qPrintable(written.detail));QCOMPARE(writeBook(book,path).status,Status::OutputExists);
	UnZip zip;QCOMPARE(zip.openArchive(path),UnZip::Ok);const auto xml=archiveEntry(zip,"OEBPS/chapter-2.xhtml");QVERIFY(isWellFormed(xml));QVERIFY(xml.contains("scribus-heading-flow"));
	const auto nav=archiveEntry(zip,"OEBPS/nav.xhtml");QVERIFY(isWellFormed(nav));QCOMPARE(nav.count(flow.headingLabel.toUtf8()),1);QVERIFY(nav.indexOf(flow.headingLabel.toUtf8())<nav.indexOf("Member heading")||!group);
	QStringList stack,labels;QSet<QString> ids;QString actual;bool inMain=false;int tables=0,hostHeadings=0;QXmlStreamReader reader(xml);
	while(!reader.atEnd()){reader.readNext();if(reader.isStartElement()){
		const auto name=reader.name().toString(),id=reader.attributes().value("id").toString();if(!id.isEmpty()){QVERIFY(!ids.contains(id));ids.insert(id);}
		const auto refs=reader.attributes().value("aria-labelledby").toString();if(!refs.isEmpty())labels+=refs.split(' ');
		if(name=="main")inMain=true;
		if(name=="table"){++tables;QVERIFY(stack.contains("section"));for(const auto& tag:stack)QVERIFY(!QRegularExpression("^h[1-6]$").match(tag).hasMatch());}
		if(QRegularExpression("^h[1-6]$").match(name).hasMatch()&&!refs.isEmpty())++hostHeadings;
		stack.append(name);
	}else if(reader.isEndElement()){if(reader.name()=="main")inMain=false;stack.removeLast();}else if(reader.isCharacters()&&inMain)actual+=reader.text();}
	QVERIFY(!reader.hasError());QCOMPARE(hostHeadings,1);QCOMPARE(tables,placement==3?2:1);for(const auto& ref:labels)QVERIFY2(ids.contains(ref),qPrintable(ref));
	QString expected;for(const auto& b:parts){expected+=b.text;for(const auto& cell:b.table.cells)for(const auto& p:cell.paragraphs)expected+=p.text;}QCOMPARE(actual,expected);
	QVERIFY(archiveEntry(zip,"OEBPS/styles.css").contains("scribus-heading-fragment"));zip.closeArchive();
	QCOMPARE(zip.openArchive(path),UnZip::Ok);QHash<QString,int> positions;int serial=0;
	for(const auto& chapter:outline){QXmlStreamReader dom(archiveEntry(zip,"OEBPS/"+chapter.fileName));while(!dom.atEnd()){dom.readNext();if(dom.isStartElement()){++serial;const auto id=dom.attributes().value("id").toString();if(!id.isEmpty())positions.insert(chapter.fileName+"#"+id,serial);}}QVERIFY(!dom.hasError());}
	int previous=0;for(const auto& entry:navigationOutline(nav).entries){QVERIFY(positions.contains(entry.first));QVERIFY2(positions.value(entry.first)>=previous,qPrintable(entry.first));previous=positions.value(entry.first);}zip.closeArchive();
	for(int fault=0;fault<5;++fault){auto bad=book;
		if(fault==0)for(auto& b:bad.blocks)for(auto& box:b.containers)if(box.headingLevel)box.headingLabel="Forged title";
		if(fault==1)for(auto& b:bad.blocks)if(!b.headingOwner.isEmpty()){b.headingOwner="missing";break;}
		if(fault==2)for(auto& b:bad.blocks)if(!b.headingOwner.isEmpty()){b.headingContinuationLevel=7;break;}
		if(fault==3)for(auto& b:bad.blocks)if(!b.headingOwner.isEmpty()){b.headingOwner.clear();b.headingContinuationLevel=0;break;}
		if(fault==4)for(auto& b:bad.blocks)for(auto& box:b.containers)if(box.headingLevel)box.role=ContainerRole::BulletList;
		const auto invalid=dir.filePath(QString("invalid%1.epub").arg(fault));QCOMPARE(writeBook(bad,invalid).status,Status::InvalidInput);QVERIFY(!QFileInfo::exists(invalid));
	}
	const auto root=qEnvironmentVariable("APSCRIBE_EPUB_HEADING_BLOCK_PROOFS");if(!root.isEmpty())QVERIFY(QFile::copy(path,QDir(root).filePath(QString::fromLatin1(QTest::currentDataTag())+"-writer.epub")));
}

void EpubExportTests::writesPopupSafeNoteFlow_data()
{
	QTest::addColumn<bool>("rtl");QTest::addColumn<bool>("endnote");
	for(bool rtl:{false,true})for(bool endnote:{false,true})QTest::newRow(qPrintable(QString("rtl%1-endnote%2").arg(rtl).arg(endnote)))<<rtl<<endnote;
}

void EpubExportTests::writesPopupSafeNoteFlow()
{
	using namespace EpubExport;QFETCH(bool,rtl);QFETCH(bool,endnote);
	Book book{"urn:apscribe:popup-flow:"+QString::fromLatin1(QTest::currentDataTag()),"Popup Flow "+QString::fromLatin1(QTest::currentDataTag()),"en"};
	Note note;note.key="popup-note";note.label="1)";note.endnote=endnote;
	TextContainer list;list.key="note-list";list.role=ContainerRole::OrderedList;list.listStart=3;list.direction=rtl?TextDirection::Rtl:TextDirection::Ltr;
	TextContainer item;item.key="note-item";item.role=ContainerRole::ListItem;item.listValue=3;item.listLabel="3.";item.direction=list.direction;
	Block before{BlockKind::Paragraph,"Before table"};before.anchorFragment=true;before.direction=list.direction;Block table{BlockKind::Table};table.table.columns=2;table.table.headerRows=1;table.table.rtl=rtl;table.table.cells={{{{"Name"}}},{{{"Value"}}},{{{"One"}}},{{{"Two"}}}};
	note.blocks={before,table,{BlockKind::Paragraph,"After table"}};for(auto& block:note.blocks)block.containers={list,item};
	InlineRun call;call.text=note.label;call.noteTarget=note.key;book.blocks={{BlockKind::Heading,"Popup note",1},{BlockKind::Paragraph,call.text,0,{call}}};book.notes={note};
	QTemporaryDir dir;QVERIFY(dir.isValid());const auto path=dir.filePath("popup.epub");const auto result=writeBook(book,path);QVERIFY2(result.exported(),qPrintable(result.detail));
	UnZip zip;QCOMPARE(zip.openArchive(path),UnZip::Ok);const auto bytes=archiveEntry(zip,endnote?"OEBPS/notes.xhtml":"OEBPS/chapter.xhtml"),css=archiveEntry(zip,"OEBPS/styles.css");
	QVERIFY(bytes.contains("<div class=\"scribus-note-content\"><ol"));QCOMPARE(bytes.count(">3.</bdi>"),1);QVERIFY(css.contains(".scribus-note-content .scribus-flow-label { position: static; float: left;"));QVERIFY(css.contains(".scribus-note-content li[dir=rtl] > .scribus-flow-label { float: right;"));QVERIFY(!css.contains(".scribus-note .scribus-flow-label"));zip.closeArchive();
	const auto root=qEnvironmentVariable("APSCRIBE_EPUB_POPUP_FLOW_PROOFS");if(!root.isEmpty())QVERIFY(QFile::copy(path,QDir(root).filePath(QString::fromLatin1(QTest::currentDataTag())+"-writer.epub")));
}

void EpubExportTests::writesLinkedFrameFragments()
{
	using namespace EpubExport;
	QTemporaryDir dir; QVERIFY(dir.isValid());
	for (int semantic=0; semantic<3; ++semantic) for (bool rtl : {false,true}) for (bool note : {false,true}) {
		Book book {"urn:apscribe:frame-fragments", "Linked Frame Fragments", "en"}; book.preserveTextAppearance = true;
		TextContainer blue; blue.key="first"; blue.appearance.backgroundColor="#336699"; blue.fillOpacity=.5;
		blue.appearance.leftPadding=3; blue.appearance.topPadding=2; blue.appearance.borders=TableEdges{}; blue.appearance.borders->top={2,TableEdgeStyle::Dashed,"#000000"};
		TextContainer white=blue;white.key="second";white.appearance.backgroundColor="#ffffff";white.appearance.leftPadding=6;
		InlineRun a{InlineKind::Plain,"First "},b{InlineKind::Strong,QString::fromUtf8("తెలుగు العربية")},c{InlineKind::Plain," last"};
		a.frameBox.reset(new TextContainer(blue)); b.frameBox.reset(new TextContainer(white)); c.frameBox=b.frameBox;
		b.language="te";
		Block text{semantic==1?BlockKind::Heading:semantic==2?BlockKind::BulletItem:BlockKind::Paragraph,a.text+b.text+c.text,semantic==1?1:0,{a,b,c}};
		text.direction=rtl?TextDirection::Rtl:TextDirection::Ltr;
		if(note) {Note body{"frame-note","1",false,{}};body.blocks={text};book.notes={body};InlineRun call{InlineKind::Plain,"1"};call.noteTarget=body.key;book.blocks={{BlockKind::Paragraph,"1",0,{call}}};}
		else book.blocks={text};
		const auto tag=QString("kind%1-rtl%2-note%3").arg(semantic).arg(rtl).arg(note);
		const auto path=dir.filePath(tag+".epub");const auto output=writeBook(book,path);QVERIFY2(output.exported(),qPrintable(output.detail));
		UnZip zip;QCOMPARE(zip.openArchive(path),UnZip::Ok);const auto xml=archiveEntry(zip,"OEBPS/chapter.xhtml");QVERIFY(isWellFormed(xml));
		QCOMPARE(xml.count("class=\"scribus-frame-fragment\""),2);QVERIFY(xml.contains("rgba(51, 102, 153, 0.5)"));QVERIFY(xml.contains("border-top: 2pt dashed #000000;"));
		QVERIFY(xml.contains("<strong><span lang=\"te\" xml:lang=\"te\">"));
		QVERIFY(xml.contains(QString::fromUtf8("తెలుగు العربية").toUtf8()));
		if(semantic==1) QCOMPARE(xml.count("<h1"),note?2:1);
		if(semantic==2) {QCOMPARE(xml.count("<ul"),1);QCOMPARE(xml.count("<li>")+xml.count("<li "),1);}
		zip.closeArchive();QCOMPARE(writeBook(book,path).status,Status::OutputExists);
		const auto root=qEnvironmentVariable("APSCRIBE_EPUB_FRAME_WRITER_PROOFS");if(!root.isEmpty())QVERIFY(QFile::copy(path,QDir(root).filePath(tag+".epub")));
		for(int fault=0;fault<3;++fault){auto bad=book;auto& block=note?bad.notes[0].blocks[0]:bad.blocks[0];auto box=*block.runs[0].frameBox;
			if(fault==0)bad.preserveTextAppearance=false;if(fault==1)box.fillOpacity=2;if(fault==2){box.paragraphFlow=true;box.headingLevel=1;box.headingLabel="Invalid inline flow";}
			block.runs[0].frameBox.reset(new TextContainer(box));QVERIFY(!writeBook(bad,dir.filePath(tag+QString::number(fault)+"-bad.epub")).exported());}
	}
}

void EpubExportTests::writesGroupCompositing_data()
{
	QTest::addColumn<int>("effect");
	QTest::addColumn<bool>("nested");
	QTest::addColumn<bool>("inNote");
	for (int effect = 0; effect < 18; ++effect)
		for (bool nested : {false, true}) for (bool inNote : {false, true})
			QTest::newRow(qPrintable(QString("effect%1-nested%2-note%3").arg(effect).arg(nested).arg(inNote))) << effect << nested << inNote;
}

void EpubExportTests::writesGroupCompositing()
{
	using namespace EpubExport;
	QFETCH(int, effect); QFETCH(bool, nested); QFETCH(bool, inNote);
	TextContainer outer; outer.key = "outer"; outer.groupPaint = GroupPaint{}; outer.groupPaint->opacity = .8;
	TextContainer group; group.key = "painted"; group.groupPaint = GroupPaint{};
	if (effect < 16) { group.groupPaint->opacity = .5; group.groupPaint->blendMode = effect; }
	if (effect == 16) {
		group.groupPaint->shadow = true; group.groupPaint->shadowX = 3; group.groupPaint->shadowY = 4;
		group.groupPaint->shadowBlur = 2; group.groupPaint->shadowOpacity = .6;
	}
	if (effect == 17) {
		QImage pixels(32, 8, QImage::Format_ARGB32); pixels.fill(Qt::transparent);
		for (int y = 0; y < 8; ++y) for (int x = 0; x < 32; ++x) pixels.setPixelColor(x, y, QColor(255,255,255,x * 8));
		QBuffer encoded(&group.groupPaint->maskPng); QVERIFY(encoded.open(QIODevice::WriteOnly)); QVERIFY(pixels.save(&encoded,"PNG"));
	}
	QVERIFY(validTextContainer(group));
	Book book {"urn:apscribe:group-paint:" + QString::fromLatin1(QTest::currentDataTag()), "Semantic Group " + QString::fromLatin1(QTest::currentDataTag()), "en"};
	book.preserveTextAppearance = true;
	QVector<Block> members {{BlockKind::Paragraph,"Selectable group English తెలుగు العربية"}, {BlockKind::Heading,"Member heading",1}, {BlockKind::Table}, {BlockKind::Heading,"Later member heading",1}};
	members[2].table.columns = 1; members[2].table.headerRows = 1; members[2].table.cells = {{{{"Name"}}}, {{{"Value"}}}};
	for (auto& block : members) { if (nested) block.containers.append(outer); block.containers.append(group); }
	if (inNote) {
		Note note {"group-note","(1)",true,{}}; note.blocks = members;
		InlineRun call; call.text = note.label; call.noteTarget = note.key;
		book.blocks = {{BlockKind::Paragraph,call.text,0,{call}}}; book.notes = {note};
	} else {
		book.blocks = {{BlockKind::Heading,"Opening chapter",1}}; book.blocks += members;
		book.blocks.append({BlockKind::Heading,"Next chapter",1}); book.chapterSplitLevel = 1;
	}
	QTemporaryDir dir; QVERIFY(dir.isValid()); const auto path = dir.filePath("group.epub");
	const auto result = writeBook(book,path); QVERIFY2(result.exported(),qPrintable(result.detail));
	UnZip zip; QCOMPARE(zip.openArchive(path),UnZip::Ok);
	const auto xml = archiveEntry(zip,inNote ? "OEBPS/notes.xhtml" : "OEBPS/chapter-2.xhtml");
	QVERIFY(xml.contains("Selectable group English")); QVERIFY(xml.contains(QStringLiteral("తెలుగు العربية").toUtf8()));
	QCOMPARE(xml.count("mix-blend-mode:"),nested ? 2 : 1); QCOMPARE(xml.count("<table"),1);
	QVERIFY(xml.contains("role=\"columnheader\"")); QVERIFY(xml.contains("Later member heading"));
	if (effect < 16) QVERIFY(xml.contains("opacity: 0.5;"));
	if (effect == 16) QVERIFY(xml.contains("filter: drop-shadow(3pt 4pt 2pt rgba(0, 0, 0, 0.6));"));
	if (effect == 17) QVERIFY(xml.contains("data:image/png;base64,") && xml.contains("mask-size: 100% 100%"));
	if (!inNote) { QVERIFY(archiveEntry(zip,"OEBPS/chapter-3.xhtml").contains("Next chapter")); QVERIFY(!xml.contains("Next chapter")); }
	zip.closeArchive();
	const auto root = qEnvironmentVariable("APSCRIBE_EPUB_GROUP_PAINT_WRITER_PROOFS");
	if (!root.isEmpty()) QVERIFY(QFile::copy(path,QDir(root).filePath(QString::fromLatin1(QTest::currentDataTag())+"-writer.epub")));
	for (int fault = 0; fault < 7; ++fault) {
		auto invalid = book; auto& blocks = inNote ? invalid.notes[0].blocks : invalid.blocks;
		auto& paint = blocks[inNote ? 0 : 1].containers.last().groupPaint.value();
		if (fault == 0) paint.opacity = std::numeric_limits<double>::quiet_NaN();
		if (fault == 1) paint.blendMode = 16;
		if (fault == 2) paint.shadowBlur = 101;
		if (fault == 3) paint.shadowColor = "url(unsafe)";
		if (fault == 4) paint.maskPng = "not-png";
		if (fault == 5) paint.maskPng = QByteArray(4 * 1024 * 1024 + 1, 'x');
		if (fault == 6) blocks[inNote ? 0 : 1].containers.last().role = ContainerRole::ListItem;
		QVERIFY(!writeBook(invalid,dir.filePath(QString("bad%1.epub").arg(fault))).exported());
	}
}

void EpubExportTests::writesNoteBodyBlocks_data()
{
	QTest::addColumn<int>("kind");QTest::addColumn<bool>("endnote");QTest::addColumn<bool>("rtl");QTest::addColumn<bool>("appearance");
	for(int kind=0;kind<5;++kind)for(bool endnote:{false,true})for(bool rtl:{false,true})for(bool appearance:{false,true})
		QTest::newRow(qPrintable(QString("kind%1-endnote%2-rtl%3-css%4").arg(kind).arg(endnote).arg(rtl).arg(appearance)))<<kind<<endnote<<rtl<<appearance;
}

void EpubExportTests::writesNoteBodyBlocks()
{
	using namespace EpubExport;QFETCH(int,kind);QFETCH(bool,endnote);QFETCH(bool,rtl);QFETCH(bool,appearance);
	Book book{"urn:apscribe:note-blocks:"+QString::fromLatin1(QTest::currentDataTag()),"Note body objects "+QString::fromLatin1(QTest::currentDataTag()),"en"};book.preserveTextAppearance=appearance;
	book.blocks={{BlockKind::Heading,"Note body objects",1}};Block calls{BlockKind::Paragraph};
	QImage image(8,6,QImage::Format_ARGB32);image.fill(QColor(20,80,180,160));QByteArray png;QBuffer buffer(&png);QVERIFY(buffer.open(QIODevice::WriteOnly));QVERIFY(image.save(&buffer,"PNG"));
	for(int n=0;n<2;++n){
		Note note;note.key=QString("note-%1").arg(n+1);note.label=QString("[%1]").arg(n+3);note.endnote=endnote;
		InlineRun call;call.text=note.label;call.noteTarget=note.key;calls.runs.append(call);calls.text+=note.label;
		Block before{BlockKind::Paragraph,QString("Before note %1 తెలుగు ").arg(n+1)};before.direction=rtl?TextDirection::Rtl:TextDirection::Ltr;
		if(appearance){before.baseFontSize=12;before.backgroundColor="#fff3cd";}
		note.blocks={before};
		if(kind==0){note.images={{png,"image/png"}};InlineRun inlineImage;inlineImage.text=QString(QChar::ObjectReplacementCharacter);inlineImage.imageIndex=0;inlineImage.imageAlt="తెలుగు చిత్రం";inlineImage.imageAltLanguage="te";inlineImage.caption="English caption";note.blocks[0].text+=inlineImage.text;note.blocks[0].runs={{InlineKind::Plain,before.text},inlineImage};}
		if(kind==1||kind==3||kind==4){note.images={{png,"image/png"}};if(kind==4){RectangleStyle rectangle;rectangle.width=40;rectangle.height=30;rectangle.fill="#98ee00";note.images={rectangleImageAsset(rectangle)};}Block figure{BlockKind::Image,n==0?QStringLiteral("Meaningful picture"):QString()};figure.imageIndex=0;figure.decorative=n==1;figure.caption=n==0?QStringLiteral("Styled caption"):QString();figure.captionSizePercent=n==0?125:0;note.blocks.append(figure);}
		if(kind>=2){Block table{BlockKind::Table};table.table.columns=2;table.table.headerRows=2;table.table.rtl=rtl;table.table.cells={{{{"Name"}}},{{{"Kind"}}},{{{"Alpha"}}},{{{"12"}}},{{{"One"}}},{{{"Two"}}}};note.blocks.append(table);}
		if(kind==3){note.blocks.append({BlockKind::Heading,"Local note heading",2});TextContainer box;box.key="group-box";box.paragraphFlow=true;box.appearance.backgroundColor=appearance?"#d1e7ff":"transparent";for(auto& block:note.blocks)block.containers={box};}
		note.blocks.append({BlockKind::Paragraph,QString("After note %1 العربية").arg(n+1)});QVERIFY(validNote(note));book.notes.append(note);
	}
	book.blocks.append(calls);QTemporaryDir dir;QVERIFY(dir.isValid());const auto path=dir.filePath("note-body.epub");const auto result=writeBook(book,path);QVERIFY2(result.exported(),qPrintable(result.detail));QCOMPARE(writeBook(book,path).status,Status::OutputExists);
	UnZip zip;QCOMPARE(zip.openArchive(path),UnZip::Ok);const auto bytes=archiveEntry(zip,endnote?"OEBPS/notes.xhtml":"OEBPS/chapter.xhtml");QVERIFY(isWellFormed(bytes));QCOMPARE(bytes.count("role=\"doc-backlink\""),2);QVERIFY(bytes.contains("Before note 1")&&bytes.contains("After note 2"));
	QXmlStreamReader xml(bytes);QSet<QString> ids;QStringList references;
	while(!xml.atEnd()){xml.readNext();if(!xml.isStartElement())continue;const auto attrs=xml.attributes();const auto id=attrs.value("id").toString();if(!id.isEmpty()){QVERIFY2(!ids.contains(id),qPrintable(id));ids.insert(id);}for(const auto& name:{"headers","aria-labelledby"})references+=attrs.value(QLatin1String(name)).toString().split(' ',Qt::SkipEmptyParts);}
	QVERIFY(!xml.hasError());for(const auto& reference:references)QVERIFY2(ids.contains(reference),qPrintable(reference));
	if(kind<2||kind==3){QCOMPARE(archiveEntry(zip,"OEBPS/images/epub-note-1-image-1.png"),png);QCOMPARE(archiveEntry(zip,"OEBPS/images/epub-note-2-image-1.png"),png);QVERIFY(bytes.contains("images/epub-note-1-image-1.png"));}
	if(kind==4){QVERIFY(bytes.contains("images/epub-note-1-image-1.svg"));QCOMPARE(archiveEntry(zip,"OEBPS/images/epub-note-1-image-1.svg"),book.notes[0].images[0].data);const auto opf=archiveEntry(zip,"OEBPS/content.opf");QVERIFY(opf.contains("properties=\"svg\""));}
	if(kind==0){QVERIFY(bytes.contains("lang=\"te\""));QVERIFY(bytes.contains("epub-note-1-inline-caption-1-2"));}
	if(kind>=2){QVERIFY(bytes.contains("epub-note-1-table-header-")&&bytes.contains("epub-note-2-table-header-"));}
	zip.closeArchive();
	for(int fault=0;fault<6;++fault){auto bad=book;auto& note=bad.notes[0];if(fault==0)note.paragraphs={{"Duplicate representation"}};if(fault==1){InlineRun nested;nested.text="[9]";nested.noteTarget=note.key;note.blocks[0].text=nested.text;note.blocks[0].runs={nested};}if(fault==2){note.blocks[0].kind=BlockKind::Heading;note.blocks[0].headingLevel=99;}if(fault==3)note.images.append({png,"image/png"});if(fault==4)note.blocks[0].externalLink="javascript:alert(1)";if(fault==5){note.blocks[0].runs={{InlineKind::Plain,"mismatch"}};}
		const auto invalid=dir.filePath(QString("bad%1.epub").arg(fault));QCOMPARE(writeBook(bad,invalid).status,Status::InvalidInput);QVERIFY(!QFileInfo::exists(invalid));}
	const auto root=qEnvironmentVariable("APSCRIBE_EPUB_NOTE_BODY_PROOFS");if(!root.isEmpty())QVERIFY(QFile::copy(path,QDir(root).filePath(QString::fromLatin1(QTest::currentDataTag())+"-writer.epub")));
}

void EpubExportTests::writesTableNoteCalls_data()
{
	QTest::addColumn<bool>("header");QTest::addColumn<bool>("merged");QTest::addColumn<bool>("listed");QTest::addColumn<bool>("endnote");QTest::addColumn<bool>("rtl");
	for(bool header:{false,true})for(bool merged:{false,true})for(bool listed:{false,true})for(bool endnote:{false,true})for(bool rtl:{false,true})
		QTest::newRow(qPrintable(QString("header%1-merge%2-list%3-endnote%4-rtl%5").arg(header).arg(merged).arg(listed).arg(endnote).arg(rtl)))<<header<<merged<<listed<<endnote<<rtl;
}
void EpubExportTests::writesTableNoteCalls()
{
	using namespace EpubExport;QFETCH(bool,header);QFETCH(bool,merged);QFETCH(bool,listed);QFETCH(bool,endnote);QFETCH(bool,rtl);
	Book book{"urn:apscribe:table-note:"+QString::fromLatin1(QTest::currentDataTag()),"Table Notes "+QString::fromLatin1(QTest::currentDataTag()),"en"};book.chapterSplitLevel=1;
	Note note{"native-table-note",endnote?"[7]":"(3)",endnote,{{"Table note తెలుగు العربية"}}};book.notes={note};
	TableRun call{InlineKind::Strong,note.label,TextPosition::Superscript,{},"te",note.key};
	TableParagraph paragraph;paragraph.text="Cell "+note.label;paragraph.runs={{InlineKind::Plain,"Cell "},call};paragraph.direction=rtl?TextDirection::Rtl:TextDirection::Ltr;
	if(listed){paragraph.listLevel=0;paragraph.ordered=true;paragraph.listLabel="4.";}
	Block block{BlockKind::Table};auto& table=block.table;table.columns=2;table.headerRows=1;table.rtl=rtl;
	table.cells={{{{"Header"}}},{{{"Other"}}},{{{"Body"}}},{{{"Tail"}}}};const int cell=header?0:2;table.cells[cell].paragraphs={paragraph};
	if(merged){table.cells[cell].columnSpan=2;table.cells[cell+1]={{},0,0};}
	book.blocks={{BlockKind::Heading,"Previous",1},{BlockKind::Paragraph,"Before table"},{BlockKind::Heading,"Notes in cells",1},block};
	QVERIFY(validNotes(book.blocks,book.notes));QTemporaryDir dir;QVERIFY(dir.isValid());const auto path=dir.filePath("table-notes.epub");
	const auto result=writeBook(book,path);QVERIFY2(result.exported(),qPrintable(result.detail));QCOMPARE(writeBook(book,path).status,Status::OutputExists);
	UnZip zip;QCOMPARE(zip.openArchive(path),UnZip::Ok);const auto chapter=archiveEntry(zip,"OEBPS/chapter-2.xhtml"),body=endnote?archiveEntry(zip,"OEBPS/notes.xhtml"):chapter;
	QVERIFY(isWellFormed(chapter));QVERIFY(isWellFormed(body));QCOMPARE(chapter.count("epub:type=\"noteref\""),1);QCOMPARE(chapter.count("id=\"epub-noteref-1\""),1);
	QVERIFY(chapter.contains(endnote?"href=\"notes.xhtml#epub-note-1\"":"href=\"chapter-2.xhtml#epub-note-1\""));
	QVERIFY(body.contains("href=\"chapter-2.xhtml#epub-noteref-1\""));QVERIFY(chapter.contains("lang=\"te\""));QVERIFY(chapter.contains("<strong>")&&chapter.contains("<sup>"));QVERIFY(body.contains(QString::fromUtf8("Table note తెలుగు العربية").toUtf8()));
	if(listed)QVERIFY(chapter.contains("scribus-cell-list"));zip.closeArchive();
	for(int fault=0;fault<6;++fault){auto bad=book;auto& runs=bad.blocks.last().table.cells[cell].paragraphs[0].runs;
		if(fault==0)runs[1].noteTarget="missing";if(fault==1){runs[1].text="(9)";bad.blocks.last().table.cells[cell].paragraphs[0].text="Cell (9)";}
		if(fault==2){bad.blocks.last().table.cells[cell].paragraphs.append(paragraph);}if(fault==3)bad.notes.clear();if(fault==4){bad.notes[0].paragraphs[0].text=note.label;bad.notes[0].paragraphs[0].runs={call};}
		if(fault==5){bad.blocks[0].table=bad.blocks.last().table;bad.blocks.removeLast();}
		const auto invalid=dir.filePath(QString("invalid%1.epub").arg(fault));QCOMPARE(writeBook(bad,invalid).status,Status::InvalidInput);QVERIFY(!QFileInfo::exists(invalid));
	}
	const auto root=qEnvironmentVariable("APSCRIBE_EPUB_TABLE_NOTE_PROOFS");if(!root.isEmpty())QVERIFY(QFile::copy(path,QDir(root).filePath(QString::fromLatin1(QTest::currentDataTag())+"-writer.epub")));
}

void EpubExportTests::writesInlineCaptionsAsPhrasingContent()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	QImage pixels(2, 2, QImage::Format_RGB32);
	pixels.fill(Qt::blue);
	QByteArray png;
	QBuffer buffer(&png);
	QVERIFY(buffer.open(QIODevice::WriteOnly));
	QVERIFY(pixels.save(&buffer, "PNG"));
	const QString token(QChar::ObjectReplacementCharacter);
	InlineRun image { InlineKind::Emphasis, token, 0, "Alt", false, 40,
		"Caption & తెలుగు", TextAlignment::Right, 125 };
	auto book = sampleBook();
	book.images = { {png, "image/png"} };
	book.blocks = {
		{ BlockKind::Heading, "Title " + token, 1, {{InlineKind::Plain, "Title "}, image} },
		{ BlockKind::Paragraph, "Before" + token + "After" + token, 0,
			{{InlineKind::Plain, "Before"}, image, {InlineKind::Strong, "After"}, image} }
	};
	const auto path = temp.filePath("captions.epub");
	QVERIFY(writeBook(book, path).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(path), UnZip::Ok);
	const auto bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(bytes));
	QVERIFY(!bytes.contains("<figure"));
	QCOMPARE(bytes.count("role=\"figure\""), 3);
	for (const auto& id : {"inline-caption-1-2", "inline-caption-2-2", "inline-caption-2-4"})
	{
		QCOMPARE(bytes.count(QByteArray("id=\"") + id + "\""), 1);
		QCOMPARE(bytes.count(QByteArray("aria-labelledby=\"") + id + "\""), 1);
	}
	QVERIFY(bytes.contains("class=\"scribus-inline-caption scribus-align-right\" style=\"font-size: 125%;\""));
	QVERIFY(bytes.contains("style=\"width: 40%;\"><img"));
	QVERIFY(bytes.contains("style=\"width: 100%;\"/><span"));
	QVERIFY(bytes.contains("</span></span></em><strong>After</strong>"));
	const auto nav = archiveEntry(archive, "OEBPS/nav.xhtml");
	QVERIFY(nav.contains("Title Alt"));
	QVERIFY(!nav.contains("Caption"));
	archive.closeArchive();
	auto reject = [&](const QString& name) {
		const auto destination = temp.filePath(name + ".epub");
		QCOMPARE(writeBook(book, destination).status, Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(destination));
	};
	book.blocks[1].runs[1].captionSizePercent = 201;
	reject("bad-size");
	book.blocks[1].runs[1].captionSizePercent = 125;
	book.blocks[1].runs[1].captionAlignment = static_cast<TextAlignment>(99);
	reject("bad-align");
	book.blocks[1].runs[1].captionAlignment = TextAlignment::Right;
	book.blocks[1].runs[1].caption.clear();
	reject("orphan-caption-style");
	book.blocks[1].runs[1] = image;
	book.blocks[1].runs[1].decorative = true;
	book.blocks[1].runs[1].imageAlt.clear();
	reject("decorative-caption");
}

void EpubExportTests::writesSemanticTables()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	TableData table;
	table.columns = 2;
	table.headerRows = 1;
	table.rtl = true;
	table.caption = "Data & తెలుగు";
	for (const auto& text : {"Head", "Value", "  Arabic العربية  ", "42"})
	{
		TableCell cell;
		cell.paragraphs.append({QString::fromUtf8(text), TextDirection::Rtl, TextAlignment::Right});
		table.cells.append(cell);
	}
	table.cells[2].paragraphs.append({"Second paragraph"});
	auto book = sampleBook();
	Block grid;
	grid.kind = BlockKind::Table;
	grid.table = table;
	book.blocks = { {BlockKind::OrderedItem, "Before", 0, {}, true}, grid, {BlockKind::Paragraph, "After"} };
	const auto path = temp.filePath("table.epub");
	QVERIFY(writeBook(book, path).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(path), UnZip::Ok);
	const auto bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(bytes));
	QVERIFY(bytes.contains("</ol><table dir=\"rtl\" role=\"table\"><caption>Data &amp;"));
	QVERIFY(bytes.contains("<thead role=\"rowgroup\"><tr role=\"row\"><th role=\"columnheader\" scope=\"col\"><p dir=\"rtl\" class=\"scribus-table-cell scribus-align-right\">Head</p>"));
	QCOMPARE(bytes.count("<th role=\"columnheader\" scope=\"col\">"), 2);
	QCOMPARE(bytes.count("<td role=\"cell\">"), 2);
	QVERIFY(bytes.contains("Second paragraph</p></td>"));
	QVERIFY(bytes.contains("</table><p>After</p>"));
	archive.closeArchive();
	auto reject = [&](const QString& name) {
		const auto target = temp.filePath(name + ".epub");
		QCOMPARE(writeBook(book, target).status, Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(target));
	};
	book.blocks[1].table.cells.removeLast();
	reject("ragged");
	book.blocks[1].table = table;
	book.blocks[1].table.headerRows = 3;
	reject("complex-headers");
	book.blocks[1].table = table;
	book.blocks[1].table.cells[0].paragraphs[0].text = QString(QChar(0xd800));
	reject("invalid-unicode");
	book.blocks[1].table = table;
	book.blocks[1].table.cells[0].paragraphs[0].text = QString(QChar::ObjectReplacementCharacter);
	reject("unresolved-object");
	book.blocks[1].table = table;
	book.blocks[1].kind = BlockKind::Paragraph;
	reject("orphan-grid");
	book.blocks = {grid};
	book.blocks[0].table.headerRows = 0;
	const auto noHeader = temp.filePath("no-header.epub");
	QVERIFY(writeBook(book, noHeader).exported());
	QCOMPARE(archive.openArchive(noHeader), UnZip::Ok);
	const auto plain = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QVERIFY(!plain.contains("<thead"));
	QCOMPARE(plain.count("<td role=\"cell\">"), 4);
	archive.closeArchive();
}

void EpubExportTests::writesBodyTableSpans()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	TableData table;
	table.columns = 3;
	table.headerRows = 1;
	for (int i = 0; i < 12; ++i)
		table.cells.append({ { { QStringLiteral("Cell %1").arg(i) } } });
	table.cells[3].rowSpan = 2;
	table.cells[3].columnSpan = 2;
	for (int covered : {4, 6, 7})
		table.cells[covered] = { {}, 0, 0 };
	table.cells[9].columnSpan = 3;
	table.cells[10] = table.cells[11] = { {}, 0, 0 };
	Block grid;
	grid.kind = BlockKind::Table;
	grid.table = table;
	auto book = sampleBook();
	book.blocks = { grid };
	const auto path = temp.filePath("merged.epub");
	QVERIFY(writeBook(book, path).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(path), UnZip::Ok);
	const auto bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(bytes));
	QCOMPARE(bytes.count("<th role=\"columnheader\" scope=\"col\">"), 3);
	QCOMPARE(bytes.count("<td"), 4);
	QCOMPARE(bytes.count("Cell 3</p>"), 1);
	QVERIFY(bytes.contains("<td role=\"cell\" rowspan=\"2\" colspan=\"2\">"));
	QVERIFY(bytes.contains("<td role=\"cell\" colspan=\"3\">"));
	for (int covered : {4, 6, 7, 10, 11})
		QVERIFY(!bytes.contains(QStringLiteral("Cell %1</p>").arg(covered).toUtf8()));
	archive.closeArchive();
	auto reject = [&](const QString& name) {
		const auto target = temp.filePath(name + ".epub");
		QCOMPARE(writeBook(book, target).status, Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(target));
		book.blocks[0].table = table;
	};
	book.blocks[0].table.cells[3].rowSpan = 1001;
	reject("span-outside-rows");
	book.blocks[0].table.cells[9].columnSpan = 4;
	reject("span-outside-columns");
	book.blocks[0].table.cells[4] = { { { "Hidden text" } }, 0, 0 };
	reject("covered-content");
	book.blocks[0].table.cells[4] = { { { "Overlapping origin" } }, 1, 1 };
	reject("overlapping-origin");
	book.blocks[0].table.cells[5] = { {}, 0, 0 };
	reject("uncovered-hole");
	book.blocks[0].table.cells[3].columnSpan = 0;
	reject("partial-zero-span");
	book.blocks[0].table.cells[3].rowSpan = -1;
	reject("negative-span");
	book.blocks[0].table.cells[5].rowSpan = 2;
	book.blocks[0].table.cells[8] = { {}, 0, 0 };
	book.blocks[0].table.cells[3].columnSpan = 3;
	reject("overlapping-rectangle");
	book.blocks[0].table.cells[0].columnSpan = 2;
	book.blocks[0].table.cells[1] = { {}, 0, 0 };
	book.blocks[0].table.cells[0].paragraphs[0].text = QStringLiteral("   ");
	reject("empty-merged-header");
	book.blocks[0].table.cells[0].columnSpan = 2;
	book.blocks[0].table.cells[1] = { {}, 0, 0 };
	book.blocks[0].table.cells[2].paragraphs[0].text.clear();
	reject("empty-adjacent-header");
	book.blocks[0].table.cells[0].rowSpan = 2;
	reject("header-body-crossing");
	// A body merge can cover an entire later row, without inventing a cell.
	book.blocks[0].table.cells[3].rowSpan = 3;
	book.blocks[0].table.cells[3].columnSpan = 3;
	for (int covered = 4; covered < 12; ++covered)
		book.blocks[0].table.cells[covered] = { {}, 0, 0 };
	const auto fullBody = temp.filePath("merged-full-body.epub");
	QVERIFY(writeBook(book, fullBody).exported());
	QCOMPARE(archive.openArchive(fullBody), UnZip::Ok);
	const auto fullBytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QCOMPARE(fullBytes.count("<td"), 1);
	QCOMPARE(fullBytes.count("<tr"), 4);
	QVERIFY(fullBytes.contains("rowspan=\"3\" colspan=\"3\""));
	archive.closeArchive();
}

void EpubExportTests::associatesMergedColumnHeaders()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	Block grid;
	grid.kind = BlockKind::Table;
	grid.table.columns = 4;
	grid.table.headerRows = 1;
	for (int index = 0; index < 16; ++index)
		grid.table.cells.append({ { { QStringLiteral("Label %1").arg(index) } } });
	grid.table.cells[0].columnSpan = 2;
	grid.table.cells[4].rowSpan = 2;
	grid.table.cells[4].columnSpan = 2;
	grid.table.cells[10].columnSpan = 2;
	grid.table.cells[12].columnSpan = 3;
	for (int covered : {1, 5, 8, 9, 11, 13, 14})
		grid.table.cells[covered] = { {}, 0, 0 };
	const QVector<QVector<int>> origins { {0, 2, 3}, {0, 2, 3}, {2}, {0, 3} };
	for (bool split : {false, true})
		for (bool rtl : {false, true})
		{
			grid.table.rtl = rtl;
			auto book = sampleBook();
			book.blocks = {grid, grid};
			if (split)
				book.blocks = { {BlockKind::Heading, "First", 1}, grid, grid,
					{BlockKind::Heading, "Second", 1}, grid };
			const auto path = temp.filePath(QStringLiteral("headers-%1-%2.epub").arg(split).arg(rtl));
			QVERIFY(writeBook(book, path).exported());
			UnZip archive;
			QCOMPARE(archive.openArchive(path), UnZip::Ok);
			QStringList allIds;
			int tableCount = 0;
			for (int chapter = 0; chapter < (split ? 2 : 1); ++chapter)
			{
				const QString name = chapter > 0 ? QStringLiteral("OEBPS/chapter-%1.xhtml").arg(chapter + 1)
					: QStringLiteral("OEBPS/chapter.xhtml");
				const auto bytes = archiveEntry(archive, name);
				QVERIFY(!bytes.isEmpty());
				QVERIFY(isWellFormed(bytes));
				QXmlStreamReader xml(bytes);
				QStringList columnHeaders;
				int row = -1;
				int ordinal = 0;
				while (!xml.atEnd())
				{
					xml.readNext();
					if (!xml.isStartElement())
						continue;
					const auto attributes = xml.attributes();
					if (xml.name() == QLatin1String("table"))
					{
						const int block = split ? (tableCount < 2 ? tableCount + 2 : 5) : tableCount + 1;
						const auto prefix = QStringLiteral("table-header-%1-").arg(block);
						columnHeaders = {prefix + "1", prefix + "1", prefix + "3", prefix + "4"};
						QCOMPARE(attributes.value("dir").toString(), rtl ? QStringLiteral("rtl") : QStringLiteral("ltr"));
						row = -1;
						++tableCount;
					}
					else if (xml.name() == QLatin1String("tr"))
					{
						++row;
						ordinal = 0;
					}
					else if (xml.name() == QLatin1String("th") || xml.name() == QLatin1String("td"))
					{
						QVERIFY(row >= 0 && row < origins.size());
						QVERIFY(ordinal < origins.at(row).size());
						const int column = origins.at(row).at(ordinal++);
						const int span = grid.table.cells.at(row * 4 + column).columnSpan;
						if (row == 0)
						{
							QCOMPARE(xml.name(), QLatin1String("th"));
							const QString id = attributes.value("id").toString();
							QCOMPARE(id, columnHeaders.at(column));
							QVERIFY(!allIds.contains(id));
							allIds.append(id);
							QCOMPARE(attributes.value("scope").toString(), span == 1 ? QStringLiteral("col") : QString());
							QVERIFY(!attributes.hasAttribute("headers"));
						}
						else
						{
							QCOMPARE(xml.name(), QLatin1String("td"));
							QStringList expected;
							for (int offset = 0; offset < span; ++offset)
								if (!expected.contains(columnHeaders.at(column + offset)))
									expected.append(columnHeaders.at(column + offset));
							QCOMPARE(attributes.value("headers").toString(), expected.join(QLatin1Char(' ')));
							QVERIFY(!attributes.hasAttribute("id"));
						}
					}
				}
				QVERIFY(!xml.hasError());
			}
			QCOMPARE(tableCount, split ? 3 : 2);
			QCOMPARE(allIds.size(), tableCount * 3);
			archive.closeArchive();
		}
}

void EpubExportTests::associatesRowHeaders()
{
	using namespace EpubExport;
	QTemporaryDir dir; QVERIFY(dir.isValid());
	for (int rows : {0,2}) for (int columns : {1,2}) for (bool rtl : {false,true}) for (bool appearance : {false,true})
	{
		TableData table; table.columns=4; table.headerRows=rows; table.headerColumns=columns; table.rtl=rtl;
		for (int index=0;index<16;++index) table.cells.append({{{QString("Cell %1").arg(index)}}});
		// Two row-header tiers, with the outer tier shared by both body rows.
		const int body=rows==0?0:2;
		table.cells[body*4].rowSpan=2; table.cells[(body+1)*4]={{},0,0};
		QVERIFY(validTable(table));
		Book book {"urn:apscribe:row-headers","Row header tiers","en"};book.preserveTextAppearance=appearance;
		Block block{BlockKind::Table};block.table=table;book.blocks={block};
		const auto tag=QString("rows%1-cols%2-rtl%3-css%4").arg(rows).arg(columns).arg(rtl).arg(appearance);
		book.identifier+=":"+tag;book.title+=" "+tag;
		const auto path=dir.filePath(tag+".epub");QVERIFY(writeBook(book,path).exported());
		UnZip zip;QCOMPARE(zip.openArchive(path),UnZip::Ok);const auto bytes=archiveEntry(zip,"OEBPS/chapter.xhtml");QVERIFY(isWellFormed(bytes));
		QMap<QString,QStringList> associations; QSet<QString> ids; QStringList dataHeaders;
		QXmlStreamReader xml(bytes);int rowHeaderCount=0;
		while(!xml.atEnd()) {xml.readNext();if(!xml.isStartElement())continue;
			const auto attr=xml.attributes();const auto id=attr.value("id").toString();
			if(!id.isEmpty()){QVERIFY(!ids.contains(id));ids.insert(id);associations[id]=attr.value("headers").toString().split(' ',Qt::SkipEmptyParts);}
			if(attr.value("role")==QLatin1String("rowheader")){++rowHeaderCount;QCOMPARE(xml.name(),QStringView(u"th"));}
			if(xml.name()==QLatin1String("td"))dataHeaders<<attr.value("headers").toString();
		}
		QVERIFY(!xml.hasError());QCOMPARE(rowHeaderCount,(4-rows)*columns-1);
		QCOMPARE(bytes.contains("scope=\"row\""),rows==0||columns==2);
		QVERIFY(bytes.contains("rowspan=\"2\"")); // Explicit IDs label merged rows; do not invent a rowgroup scope.
		for(auto it=associations.cbegin();it!=associations.cend();++it)for(const auto& header:it.value()){QVERIFY(header!=it.key());QVERIFY(ids.contains(header));}
		for(const auto& value:dataHeaders){const auto labels=value.split(' ',Qt::SkipEmptyParts);QCOMPARE(labels.size(),rows+columns);for(const auto& label:labels)QVERIFY(ids.contains(label));}
		const auto root=qEnvironmentVariable("APSCRIBE_EPUB_ROW_HEADER_WRITER_PROOFS");if(!root.isEmpty())QVERIFY(QFile::copy(path,QDir(root).filePath(tag+".epub")));
		for(int fault=0;fault<5;++fault){auto bad=table;
			if(fault==0)bad.headerColumns=-1;
			if(fault==1)bad.headerColumns=5;
			if(fault==2){bad.cells[body*4].columnSpan=columns+1;for(int c=1;c<=columns;++c)bad.cells[body*4+c]={{},0,0};}
			if(fault==3)bad.cells[body*4].paragraphs[0].text=" ";
			if(fault==4)bad.cells[(body+1)*4].paragraphs={{{"Hidden"}}};
			QVERIFY(!validTable(bad));auto invalid=book;invalid.blocks[0].table=bad;const auto target=dir.filePath(tag+QString("-bad%1.epub").arg(fault));QCOMPARE(writeBook(invalid,target).status,Status::InvalidInput);QVERIFY(!QFileInfo::exists(target));}
	}
}

void EpubExportTests::associatesMultipleHeaderTiers()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	Block grid;
	grid.kind = BlockKind::Table;
	grid.table.columns = 4;
	grid.table.headerRows = 3;
	for (int index = 0; index < 20; ++index)
		grid.table.cells.append({ { {QStringLiteral("Cell %1").arg(index)} } });
	grid.table.cells[0].rowSpan = 3;
	grid.table.cells[1].columnSpan = 3;
	grid.table.cells[5].rowSpan = 2;
	grid.table.cells[6].columnSpan = 2;
	grid.table.cells[16].columnSpan = 4;
	for (int index : {2, 3, 4, 7, 8, 9, 17, 18, 19})
		grid.table.cells[index] = {{}, 0, 0};
	const QHash<QString, QString> expected {
		{"Cell 0", ""}, {"Cell 1", ""}, {"Cell 5", "table-header-1-2"},
		{"Cell 6", "table-header-1-2"}, {"Cell 10", "table-header-1-2 table-header-1-7"},
		{"Cell 11", "table-header-1-2 table-header-1-7"}, {"Cell 12", "table-header-1-1"},
		{"Cell 13", "table-header-1-2 table-header-1-6"},
		{"Cell 14", "table-header-1-2 table-header-1-7 table-header-1-11"},
		{"Cell 15", "table-header-1-2 table-header-1-7 table-header-1-12"},
		{"Cell 16", "table-header-1-1 table-header-1-2 table-header-1-6 table-header-1-7 table-header-1-11 table-header-1-12"}
	};
	for (bool rtl : {false, true})
	{
		grid.table.rtl = rtl;
		auto book = sampleBook();
		book.blocks = {grid};
		const auto path = temp.filePath(QStringLiteral("tiers-%1.epub").arg(rtl));
		QVERIFY(writeBook(book, path).exported());
		UnZip archive;
		QCOMPARE(archive.openArchive(path), UnZip::Ok);
		const auto bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
		QVERIFY(isWellFormed(bytes));
		QXmlStreamReader xml(bytes);
		int count = 0;
		QStringList ids;
		QStringList references;
		while (!xml.atEnd())
		{
			xml.readNext();
			if (!xml.isStartElement() || (xml.name() != QLatin1String("th") && xml.name() != QLatin1String("td")))
				continue;
			const auto attributes = xml.attributes();
			const bool header = xml.name() == QLatin1String("th");
			const auto identity = attributes.value("id").toString();
			const auto headers = attributes.value("headers").toString();
			QVERIFY(!attributes.hasAttribute("scope"));
			if (header)
			{
				QVERIFY(!identity.isEmpty() && !ids.contains(identity));
				QVERIFY(!headers.split(QLatin1Char(' ')).contains(identity));
				ids.append(identity);
			}
			else
				QVERIFY(identity.isEmpty());
			xml.readNextStartElement();
			const auto label = xml.readElementText();
			QVERIFY(expected.contains(label));
			QCOMPARE(headers, expected.value(label));
			references.append(headers.split(QLatin1Char(' '), Qt::SkipEmptyParts));
			++count;
		}
		QVERIFY(!xml.hasError());
		QCOMPARE(count, expected.size());
		QCOMPARE(ids.size(), 6);
		for (const auto& id : references)
			QVERIFY(ids.contains(id));
		archive.closeArchive();
		book.blocks[0].table.cells[10].paragraphs[0].text.clear();
		QCOMPARE(writeBook(book, temp.filePath(QStringLiteral("blank-tier-%1.epub").arg(rtl))).status, Status::InvalidInput);
		book.blocks[0].table = grid.table;
		book.blocks[0].table.headerRows = 2;
		QCOMPARE(writeBook(book, temp.filePath(QStringLiteral("cross-tier-%1.epub").arg(rtl))).status, Status::InvalidInput);
		book.blocks[0].table.headerRows = 6;
		QCOMPARE(writeBook(book, temp.filePath(QStringLiteral("bad-tier-count-%1.epub").arg(rtl))).status, Status::InvalidInput);
	}
}

void EpubExportTests::preservesBreaksAndTextPositions()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	Block title {BlockKind::Heading, QStringLiteral("One\u2028Two"), 1};
	Block formula {BlockKind::Paragraph, "H2O x2"};
	InlineRun sub {InlineKind::Emphasis, "2"};
	sub.position = TextPosition::Subscript;
	InlineRun sup {InlineKind::Strong, "2"};
	sup.position = TextPosition::Superscript;
	formula.runs = {{InlineKind::Plain, "H"}, sub, {InlineKind::Plain, "O x"}, sup};
	Block list {BlockKind::BulletItem, QStringLiteral("First\u2028\u2028last\u2028")};
	list.startsList = true;
	Block grid;
	grid.kind = BlockKind::Table;
	grid.table.columns = 1;
	grid.table.cells = {{{{QStringLiteral("A\u2028B"), TextDirection::Rtl, TextAlignment::Right,
		{{InlineKind::Emphasis, QStringLiteral("A\u2028"), TextPosition::Superscript}, {InlineKind::Plain, "B", TextPosition::Subscript}}}}}};
	auto book = sampleBook();
	book.blocks = {title, formula, list, grid};
	const auto path = temp.filePath("text-content.epub");
	QVERIFY(writeBook(book, path).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(path), UnZip::Ok);
	const auto bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(bytes));
	QVERIFY(bytes.contains("One<br/>Two</h1>"));
	QVERIFY(bytes.contains("H<em><sub>2</sub></em>O x<strong><sup>2</sup></strong>"));
	QVERIFY(bytes.contains("First<br/><br/>last<br/></li>"));
	QVERIFY(bytes.contains("<em><sup>A<br/></sup></em><sub>B</sub>"));
	QVERIFY(!bytes.contains(QString(QChar::LineSeparator).toUtf8()));
	QVERIFY(archiveEntry(archive, "OEBPS/nav.xhtml").contains(">One Two</a>"));
	archive.closeArchive();
	book.blocks[1].runs[1].position = static_cast<TextPosition>(99);
	QCOMPARE(writeBook(book, temp.filePath("bad-text-position.epub")).status, Status::InvalidInput);
	book.blocks[1] = formula;
	book.blocks[3].table.cells[0].paragraphs[0].runs[0].position = static_cast<TextPosition>(99);
	QCOMPARE(writeBook(book, temp.filePath("bad-cell-position.epub")).status, Status::InvalidInput);
}

void EpubExportTests::preservesTabsAsWhitespace()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	Block prose {BlockKind::Paragraph, QStringLiteral("\tA\t\tతెలుగు\u2028B\t")};
	InlineRun strong {InlineKind::Strong, prose.text};
	strong.position = TextPosition::Superscript;
	prose.runs = {strong};
	book.blocks = {prose};
	const auto path = temp.filePath("tabs.epub");
	QVERIFY(writeBook(book, path).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(path), UnZip::Ok);
	const auto bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(bytes));
	QCOMPARE(bytes.count("<span class=\"scribus-tab\">\t</span>"), 4);
	QVERIFY(bytes.contains("<strong><sup><span class=\"scribus-tab\">\t</span>A"));
	QVERIFY(bytes.contains("<br/>B<span class=\"scribus-tab\">\t</span></sup></strong>"));
	QVERIFY(archiveEntry(archive, "OEBPS/styles.css").contains(".scribus-tab { white-space: pre-wrap; }"));
	archive.closeArchive();
	QCOMPARE(writeBook(book, path).status, Status::OutputExists);
}

void EpubExportTests::writesSafeTextAppearance()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	TextAppearance appearance;
	appearance.family = QStringLiteral("O'Brien\\Family; test");
	appearance.size = 17.5;
	appearance.tracking = -0.02;
	appearance.color = QStringLiteral("#123abc");
	appearance.bold = appearance.italic = appearance.underline = appearance.strike = appearance.smallCaps = true;
	InlineRun run {InlineKind::Strong, QStringLiteral("Text & తెలుగు\u2028Next")};
	run.appearance = appearance;
	run.position = TextPosition::Superscript;
	Block paragraph {BlockKind::Paragraph, run.text};
	paragraph.runs = {run};
	Block grid;
	grid.kind = BlockKind::Table;
	grid.table.columns = 1;
	grid.table.cells = {{{{run.text, TextDirection::Rtl, TextAlignment::Right, {{InlineKind::Emphasis, run.text, TextPosition::Subscript, appearance}}}}}};
	auto book = sampleBook();
	book.blocks = {paragraph, grid};
	const auto path = temp.filePath("appearance.epub");
	QVERIFY(writeBook(book, path).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(path), UnZip::Ok);
	const auto bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(bytes));
	QVERIFY(bytes.contains("font-family: 'O\\27 Brien\\5c Family; test';"));
	QVERIFY(bytes.contains("font-size: 17.5pt; letter-spacing: -0.02em; color: #123abc;"));
	QVERIFY(bytes.contains("font-weight: bold; font-style: italic; text-decoration: underline line-through; font-variant: small-caps;"));
	QVERIFY(bytes.contains("<strong><span style="));
	QVERIFY(bytes.contains("<em><span style="));
	QVERIFY(bytes.contains("><sup>Text &amp;") && bytes.contains("><sub>Text &amp;"));
	QCOMPARE(bytes.count("<br/>"), 2);
	archive.closeArchive();
	int rejection = 0;
	for (auto invalid : {QStringLiteral("#123abg"), QStringLiteral("red; display:none"), QStringLiteral("#123"), QStringLiteral("url(x)")})
	{
		book.blocks[0].runs[0].appearance.color = invalid;
		const auto target = temp.filePath(QStringLiteral("invalid-color-%1.epub").arg(rejection++));
		QCOMPARE(writeBook(book, target).status, Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(target));
	}
	book.blocks[0] = paragraph;
	book.blocks[0].runs[0].appearance.family = QStringLiteral("Bad\nFont");
	QCOMPARE(writeBook(book, temp.filePath("invalid-family.epub")).status, Status::InvalidInput);
	book.blocks[0] = paragraph;
	book.blocks[0].runs[0].appearance.size = std::numeric_limits<double>::quiet_NaN();
	QCOMPARE(writeBook(book, temp.filePath("invalid-size.epub")).status, Status::InvalidInput);
	book.blocks[0] = paragraph;
	book.blocks[1].table.cells[0].paragraphs[0].runs[0].appearance.tracking = std::numeric_limits<double>::infinity();
	QCOMPARE(writeBook(book, temp.filePath("invalid-tracking.epub")).status, Status::InvalidInput);
}

void EpubExportTests::writesDeepMixedLists()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks.clear();
	for (int depth = 0; depth < maxListDepth; ++depth)
	{
		Block item {BlockKind::OrderedItem, QStringLiteral("Depth %1").arg(depth)};
		item.listLevel = depth;
		item.startsList = true;
		book.blocks.append(item);
	}
	book.blocks.append({BlockKind::Paragraph, "Between"});
	Block bullet {BlockKind::BulletItem, "Bullet parent"};
	bullet.startsList = true;
	book.blocks.append(bullet);
	Block number {BlockKind::OrderedItem, "Numbered child"};
	number.startsList = true;
	number.listLevel = 1;
	number.listLabel = "0.1.";
	book.blocks.append(number);
	bullet.listLevel = 2;
	book.blocks.append(bullet);
	bullet.listLevel = 0;
	bullet.startsList = false;
	bullet.direction = TextDirection::Rtl;
	book.blocks.append(bullet);
	bullet.listLevel = 1;
	bullet.startsList = true;
	bullet.direction = TextDirection::Ltr;
	book.blocks.append(bullet);
	const auto path = temp.filePath("deep-mixed.epub");
	QVERIFY(writeBook(book, path).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(path), UnZip::Ok);
	const auto bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(bytes));
	QVERIFY(bytes.contains(">1.1.1.1.1.1.1.1.</span> Depth 7"));
	QVERIFY(bytes.contains(">0.1.</span> Numbered child"));
	QVERIFY(bytes.contains("<ul role=\"list\" dir=\"ltr\">")); // LTR child of a later RTL li in an initially LTR list.
	QXmlStreamReader xml(bytes);
	QStringList parents;
	int depth = 0, deepest = 0;
	while (!xml.atEnd())
	{
		xml.readNext();
		const auto name = xml.name().toString();
		if (xml.isStartElement())
		{
			if (name == "ul" || name == "ol")
			{
				QVERIFY(!parents.isEmpty() && (parents.last() == "main" || parents.last() == "li"));
				deepest = qMax(deepest, ++depth);
			}
			if (name == "li")
				QVERIFY(parents.last() == "ul" || parents.last() == "ol");
			parents.append(name);
		}
		else if (xml.isEndElement())
		{
			if (name == "ul" || name == "ol")
				--depth;
			QCOMPARE(parents.takeLast(), name);
		}
	}
	QCOMPARE(deepest, maxListDepth);
	QCOMPARE(depth, 0);
	archive.closeArchive();
	book.blocks[7].listLevel = maxListDepth;
	QCOMPARE(writeBook(book, temp.filePath("too-deep.epub")).status, Status::InvalidInput);
	book.blocks[7].listLevel = 7;
	book.blocks[10].listLabel.clear();
	QCOMPARE(writeBook(book, temp.filePath("unknown-mixed-label.epub")).status, Status::InvalidInput);
}

void EpubExportTests::mapsAuthoredListDistances()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	Block parent {BlockKind::OrderedItem, "Parent"};
	parent.startsList = true;
	parent.direction = TextDirection::Rtl;
	parent.metrics = {18, 7, -4, 6, 3};
	Block child {BlockKind::OrderedItem, "Child"};
	child.startsList = true;
	child.listLevel = 1;
	child.metrics = {36, 7, -2, 5, 2};
	auto book = sampleBook();
	book.blocks = {parent, child};
	QCOMPARE(writeBook(book, temp.filePath("not-opted-in.epub")).status, Status::InvalidInput);
	book.preserveTextAppearance = true;
	for (bool rtl : {false, true})
	{
		book.blocks[1].direction = rtl ? TextDirection::Rtl : TextDirection::Ltr;
		const auto path = temp.filePath(QStringLiteral("list-distances-%1.epub").arg(rtl));
		QVERIFY(writeBook(book, path).exported());
		UnZip archive;
		QCOMPARE(archive.openArchive(path), UnZip::Ok);
		const auto bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
		QVERIFY(isWellFormed(bytes));
		QCOMPARE(bytes.count("class=\"scribus-authored-list\""), 2);
		QXmlStreamReader xml(bytes);
		QStringList styles;
		while (!xml.atEnd())
		{
			xml.readNext();
			if (xml.isStartElement() && xml.name() == QLatin1String("li"))
				styles.append(xml.attributes().value("style").toString());
		}
		QCOMPARE(styles.size(), 2);
		QVERIFY(styles[0].contains("margin-left:7.000000pt;") && styles[0].contains("margin-right:18.000000pt;"));
		if (rtl)
			QVERIFY(styles[1].contains("margin-right:18.000000pt;") && styles[1].contains("margin-left:0.000000pt;"));
		else
			QVERIFY(styles[1].contains("margin-left:29.000000pt;") && styles[1].contains("margin-right:-11.000000pt;"));
		QVERIFY(styles[1].contains("text-indent:-2.000000pt;") && styles[1].contains("margin-top:5.000000pt;") && styles[1].contains("margin-bottom:2.000000pt;"));
		QCOMPARE(styles[1].count("list-style-type: none;"), 1);
		archive.closeArchive();
	}
}

void EpubExportTests::writesTableCharacterSemantics()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	Block grid;
	grid.kind = BlockKind::Table;
	grid.table.columns = 1;
	TableParagraph paragraph { "Plain & bold తెలుగు 😀", TextDirection::Rtl, TextAlignment::Right };
	paragraph.runs = { {InlineKind::Plain, "Plain & "}, {InlineKind::Strong, "bold"},
		{InlineKind::Emphasis, " తెలుగు 😀"} };
	grid.table.cells.append({ {paragraph, {"Second paragraph"}, {""}} });
	auto book = sampleBook();
	book.blocks = {grid};
	const auto path = temp.filePath("table-semantics.epub");
	QVERIFY(writeBook(book, path).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(path), UnZip::Ok);
	const auto bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(bytes));
	QVERIFY(bytes.contains(QStringLiteral("Plain &amp; <strong>bold</strong><em> తెలుగు 😀</em></p>").toUtf8()));
	QVERIFY(bytes.contains("Second paragraph</p>"));
	archive.closeArchive();
	auto reject = [&](const QString& name) {
		const auto target = temp.filePath(name + ".epub");
		QCOMPARE(writeBook(book, target).status, Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(target));
		book.blocks = {grid};
	};
	book.blocks[0].table.cells[0].paragraphs[0].runs[1].text = "Missing text";
	reject("mismatched-table-runs");
	book.blocks[0].table.cells[0].paragraphs[0].runs[1].text.clear();
	reject("empty-table-run");
	book.blocks[0].table.cells[0].paragraphs[0].runs[1].kind = static_cast<InlineKind>(99);
	reject("unknown-table-semantic");
	book.blocks[0].table.cells[0].paragraphs[0].runs[1].text = QString(QChar(0xd800));
	reject("invalid-table-run-unicode");
	book.blocks[0].table.cells[0].paragraphs[0].runs[1].text = QString(QChar::ObjectReplacementCharacter);
	reject("table-run-object");
}

void EpubExportTests::preservesTableParagraphDistances()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	Block grid;
	grid.kind = BlockKind::Table;
	grid.table.columns = 1;
	TableParagraph paragraph { "Cell text", TextDirection::Ltr, TextAlignment::Left };
	paragraph.runs = { {InlineKind::Strong, "Cell text"} };
	paragraph.metrics = {18, 7, -4, 6, 3};
	TableParagraph rtl = paragraph;
	rtl.direction = TextDirection::Rtl;
	grid.table.cells.append({ {paragraph, rtl, {"Default"}, {""}} });
	auto book = sampleBook();
	book.blocks = {grid};
	const auto path = temp.filePath("cell-metrics.epub");
	QVERIFY(writeBook(book, path).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(path), UnZip::Ok);
	const auto bytes = archiveEntry(archive, "OEBPS/chapter.xhtml");
	QVERIFY(isWellFormed(bytes));
	QCOMPARE(bytes.count("text-indent:"), 2);
	QVERIFY(bytes.contains("style=\"margin-left:18.000000pt; margin-right:7.000000pt; text-indent:-4.000000pt; margin-top:6.000000pt; margin-bottom:3.000000pt\"><strong>Cell text</strong>"));
	QVERIFY(bytes.contains("style=\"margin-left:7.000000pt; margin-right:18.000000pt; text-indent:-4.000000pt; margin-top:6.000000pt; margin-bottom:3.000000pt\"><strong>Cell text</strong>"));
	archive.closeArchive();
	double ParagraphMetrics::* const fields[] = { &ParagraphMetrics::leftIndent, &ParagraphMetrics::rightIndent,
		&ParagraphMetrics::firstLineIndent, &ParagraphMetrics::spaceBefore, &ParagraphMetrics::spaceAfter };
	int index = 0;
	for (auto field : fields)
		for (double invalid : {std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity(), 10000.01, -10000.01})
		{
			book.blocks = {grid};
			book.blocks[0].table.cells[0].paragraphs[0].metrics.*field = invalid;
			const auto target = temp.filePath(QStringLiteral("invalid-cell-distance-%1.epub").arg(index++));
			QCOMPARE(writeBook(book, target).status, Status::InvalidInput);
			QVERIFY(!QFileInfo::exists(target));
		}
	book.blocks = {grid};
	book.blocks[0].table.cells[0].paragraphs[0].metrics = {10000, -10000, 10000, -10000, 10000};
	QVERIFY(writeBook(book, temp.filePath("cell-distance-boundary.epub")).exported());
}

void EpubExportTests::packagesIllustrationsWithAltText()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	QImage pixels(2, 2, QImage::Format_RGB32);
	pixels.fill(Qt::red);
	QByteArray png;
	QByteArray jpeg;
	QBuffer pngBuffer(&png);
	QBuffer jpegBuffer(&jpeg);
	QVERIFY(pngBuffer.open(QIODevice::WriteOnly));
	QVERIFY(jpegBuffer.open(QIODevice::WriteOnly));
	QVERIFY(pixels.save(&pngBuffer, "PNG"));
	QVERIFY(pixels.save(&jpegBuffer, "JPEG"));
	auto book = sampleBook();
	book.images = { { png, QStringLiteral("image/png") }, { jpeg, QStringLiteral("image/jpeg") } };
	book.blocks = {
		{ EpubExport::BlockKind::Heading, QStringLiteral("First"), 1 },
		{ EpubExport::BlockKind::Image, QStringLiteral("Red square & sample"), 0 },
		{ EpubExport::BlockKind::Image, QStringLiteral("Another red square"), 0 },
		{ EpubExport::BlockKind::Heading, QStringLiteral("Second"), 1 },
		{ EpubExport::BlockKind::Image, QStringLiteral("Repeated PNG"), 0 }
	};
	book.blocks[1].imageIndex = 0;
	book.blocks[1].caption = QStringLiteral("Figure 1 — red & blue");
	book.blocks[1].captionAlignment = EpubExport::TextAlignment::Center;
	book.blocks[1].captionSizePercent = 125;
	book.blocks[2].imageIndex = 1;
	book.blocks[4].imageIndex = 0;
	const QString output = temp.filePath(QStringLiteral("illustrated.epub"));
	QVERIFY(EpubExport::writeBook(book, output).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(output), UnZip::Ok);
	const QStringList names = archive.fileList();
	QCOMPARE(names.size(), 9);
	QVERIFY(names.contains(QStringLiteral("OEBPS/images/image-1.png")));
	QVERIFY(names.contains(QStringLiteral("OEBPS/images/image-2.jpg")));
	QCOMPARE(archiveEntry(archive, QStringLiteral("OEBPS/images/image-1.png")), png);
	QCOMPARE(archiveEntry(archive, QStringLiteral("OEBPS/images/image-2.jpg")), jpeg);
	const QByteArray package = archiveEntry(archive, QStringLiteral("OEBPS/content.opf"));
	QVERIFY(isWellFormed(package));
	QVERIFY(package.contains("href=\"images/image-1.png\" media-type=\"image/png\""));
	QVERIFY(package.contains("href=\"images/image-2.jpg\" media-type=\"image/jpeg\""));
	const QByteArray first = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	const QByteArray second = archiveEntry(archive, QStringLiteral("OEBPS/chapter-2.xhtml"));
	QVERIFY(isWellFormed(first));
	QVERIFY(isWellFormed(second));
	QVERIFY(first.contains("<figure><img src=\"images/image-1.png\" alt=\"Red square &amp; sample\""));
	QVERIFY(first.contains("<figcaption class=\"scribus-align-center\" style=\"font-size: 125%;\">Figure 1 — red &amp; blue</figcaption>"));
	QVERIFY(first.contains("<figure><img src=\"images/image-2.jpg\" alt=\"Another red square\""));
	QCOMPARE(first.count("<figcaption"), 1);
	QVERIFY(second.contains("<figure><img src=\"images/image-1.png\" alt=\"Repeated PNG\""));
	archive.closeArchive();
	const QString sampleOutput = qEnvironmentVariable("SCRIBUS_EPUB_IMAGE_SAMPLE_OUTPUT");
	if (!sampleOutput.isEmpty())
	{
		QVERIFY(!QFileInfo::exists(sampleOutput));
		QVERIFY(QFile::copy(output, sampleOutput));
	}
}

void EpubExportTests::writesSafeVectorRectangles()
{
	using namespace EpubExport;
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	RectangleStyle rectangle {120, 80, QStringLiteral("#fe1913"), QStringLiteral("#000000"), 2, 0.75, 1};
	auto image = rectangleImageAsset(rectangle);
	QVERIFY(!image.data.isEmpty());
	QVERIFY(isWellFormed(image.data));
	auto book = sampleBook();
	book.blocks = {{BlockKind::Image, {}, 0}};
	book.blocks[0].imageIndex = 0;
	book.images = {image};
	const auto path = directory.filePath(QStringLiteral("rectangle.epub"));
	QVERIFY(writeBook(book, path).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(path), UnZip::Ok);
	QCOMPARE(archiveEntry(archive, QStringLiteral("OEBPS/images/image-1.svg")), image.data);
	QVERIFY(archiveEntry(archive, QStringLiteral("OEBPS/content.opf")).contains("image/svg+xml"));
	QVERIFY(image.data.contains("fill=\"#fe1913\"") && image.data.contains("stroke-width=\"2\""));
	QVERIFY(image.data.contains("fill-opacity=\"0.75\""));
	const QString token(QChar::ObjectReplacementCharacter);
	book.blocks = {{BlockKind::Paragraph, token, 0, {{InlineKind::Plain, token, 0}}}};
	const auto inlinePath = directory.filePath(QStringLiteral("inline-rectangle.epub"));
	QVERIFY(writeBook(book, inlinePath).exported());
	UnZip inlineArchive;
	QCOMPARE(inlineArchive.openArchive(inlinePath), UnZip::Ok);
	QVERIFY(archiveEntry(inlineArchive, QStringLiteral("OEBPS/chapter.xhtml")).contains("scribus-inline-image"));
	QVERIFY(archiveEntry(inlineArchive, QStringLiteral("OEBPS/content.opf")).contains("properties=\"svg\""));
	book.images[0].data.replace("<rect", "<script/><rect");
	QCOMPARE(writeBook(book, directory.filePath(QStringLiteral("tampered.epub"))).status, Status::InvalidInput);
	book.images[0] = image;
	book.images[0].rectangle.reset();
	QCOMPARE(writeBook(book, directory.filePath(QStringLiteral("arbitrary-svg.epub"))).status, Status::InvalidInput);
	rectangle.fill = QStringLiteral("url(https://example.invalid/)");
	QVERIFY(rectangleImageAsset(rectangle).data.isEmpty());
	rectangle.fill = QStringLiteral("#fe1913");
	rectangle.width = std::numeric_limits<double>::infinity();
	QVERIFY(rectangleImageAsset(rectangle).data.isEmpty());
}

void EpubExportTests::writesSeparateListMarkerStyles()
{
	using namespace EpubExport;
	QTemporaryDir dir;QVERIFY(dir.isValid());
	for(int scope=0;scope<10;++scope)for(bool rtl:{false,true})for(bool hanging:{false,true}){
		const bool ordered=scope%2;
		ListMarkerStyle marker;marker.appearance={"Marker Face",18,.15,"#b41040",true,false,false,false,false,false};marker.language="te";marker.gap=2.5;marker.hanging=hanging;marker.position=hanging?TextPosition::Superscript:TextPosition::Normal;
		Book book{"urn:apscribe:marker-style","Separate marker typography","en"};Block body{ordered?BlockKind::OrderedItem:BlockKind::BulletItem,"Body తెలుగు العربية"};body.direction=rtl?TextDirection::Rtl:TextDirection::Ltr;body.startsList=true;body.listStart=5;body.listLabel=ordered?QString("§ 5)"):QString();body.markerStyle=marker;
		if(!ordered)body.listStart=1;
		book.blocks={body};
		if(scope==2||scope==3){TextContainer list;list.key="list";list.role=ordered?ContainerRole::OrderedList:ContainerRole::BulletList;list.direction=body.direction;list.listStart=ordered?5:1;TextContainer item;item.key="item";item.role=ContainerRole::ListItem;item.direction=body.direction;item.listValue=ordered?5:0;item.listLabel=ordered?QString("§ 5)"):QString(QChar(0x2022));item.markerStyle=marker;body.kind=BlockKind::Paragraph;body.startsList=false;body.listStart=1;body.listLabel.clear();body.markerStyle={};body.containers={list,item};book.blocks={body};}
		if(scope==4||scope==5){TableData table;table.columns=1;TableCell cell;TableParagraph paragraph;paragraph.text=body.text;paragraph.direction=body.direction;paragraph.listLevel=0;paragraph.ordered=ordered;paragraph.listLabel=ordered?QString("§ 5)"):QString(QChar(0x2022));paragraph.markerStyle=marker;cell.paragraphs={paragraph};table.cells={cell};Block block{BlockKind::Table,{}};block.table=table;book.blocks={block};}
		if(scope==6||scope==7){Note note;note.key="note";note.label="1";NoteParagraph paragraph;paragraph.text=body.text;paragraph.direction=body.direction;paragraph.listLevel=0;paragraph.ordered=ordered;paragraph.listLabel=ordered?QString("§ 5)"):QString();paragraph.markerStyle=marker;note.paragraphs={paragraph};book.notes={note};Block call{BlockKind::Paragraph,"1"};InlineRun mark;mark.text="1";mark.noteTarget="note";call.runs={mark};book.blocks={call};}
		if(scope>=8){book.preserveTextAppearance=true;book.blocks[0].backgroundColor="#ffeedd";auto child=body;child.text="Nested selectable body";child.listLevel=1;book.blocks.append(child);book.blocks.append({BlockKind::Paragraph,"After marker list"});}
		const auto tag=QString("scope%1-rtl%2-hanging%3").arg(scope).arg(rtl).arg(hanging),path=dir.filePath(tag+".epub");const auto result=writeBook(book,path);QVERIFY2(result.exported(),qPrintable(result.detail));UnZip zip;QCOMPARE(zip.openArchive(path),UnZip::Ok);const auto xml=archiveEntry(zip,"OEBPS/chapter.xhtml");QVERIFY(isWellFormed(xml));QVERIFY(xml.contains("font-family: 'Marker Face'; font-size: 18pt; letter-spacing: 0.15em; color: #b41040; font-weight: bold;"));QVERIFY(xml.contains("lang=\"te\""));QVERIFY(xml.contains(ordered?QString("§ 5)").toUtf8():QString(QChar(0x2022)).toUtf8()));QVERIFY(xml.contains("Body తెలుగు العربية"));QCOMPARE(xml.count("font-family: 'Marker Face';"),scope>=8?2:1);if(hanging){QVERIFY(xml.contains("display: grid;"));QVERIFY(xml.contains("scribus-marker-body"));QVERIFY(!xml.contains("position: absolute;"));QVERIFY(xml.contains("<sup>"));}else QVERIFY(xml.contains("position: static;"));
		const auto faces=usedFontFaces(book);QVERIFY(std::any_of(faces.cbegin(),faces.cend(),[](const auto& face){return face.family=="Marker Face"&&face.bold;}));
		const auto root=qEnvironmentVariable("APSCRIBE_EPUB_MARKER_STYLE_PROOFS");if(!root.isEmpty())QVERIFY(QFile::copy(path,QDir(root).filePath(tag+".epub")));
	}
	for(const double gap:{-1001.0,1000.1,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}){ListMarkerStyle style;style.gap=gap;QVERIFY(!validListMarkerStyle(style));}
	Book invalid{"urn:apscribe:invalid-marker","Invalid marker owner","en"};Block paragraph{BlockKind::Paragraph,"Body"};paragraph.markerStyle.gap=1;invalid.blocks={paragraph};const auto path=dir.filePath("bad-owner.epub");QCOMPARE(writeBook(invalid,path).status,Status::InvalidInput);QVERIFY(!QFileInfo::exists(path));
}

void EpubExportTests::writesSampledImageWidths()
{
	using namespace EpubExport;
	QTemporaryDir dir;QVERIFY(dir.isValid());QImage pixels(120,80,QImage::Format_RGB32);pixels.fill(Qt::blue);QByteArray png;QBuffer buffer(&png);QVERIFY(buffer.open(QIODevice::WriteOnly));QVERIFY(pixels.save(&buffer,"PNG"));
	for(int scope:{0,1,2})for(int percent:{0,55})for(double width:{3.0,19.5,8192.0}){
		Book book{"urn:apscribe:sampled-image-widths","Sampled vector image widths","en"};ImageAsset asset{png,"image/png",{},width};book.images={asset};Block image{BlockKind::Image,"Blue artwork"};image.imageIndex=0;image.imageWidthPercent=percent;
		Block body{BlockKind::Paragraph,QStringLiteral("Before ")+QChar::ObjectReplacementCharacter+QStringLiteral(" After")};InlineRun run;run.text=QString(QChar::ObjectReplacementCharacter);run.imageIndex=0;run.imageAlt="Blue artwork";run.imageWidthPercent=percent;body.runs={{InlineKind::Plain,"Before "},run,{InlineKind::Plain," After"}};
		book.blocks=scope==0?QVector<Block>{image}:QVector<Block>{body};
		if(scope==2){Note note;note.key="note";note.label="1";note.blocks={image,body};note.images={asset};book.notes={note};book.images.clear();Block call{BlockKind::Paragraph,"1"};InlineRun mark;mark.text="1";mark.noteTarget="note";call.runs={mark};book.blocks={call};}
		const auto tag=QString("scope%1-percent%2-width%3").arg(scope).arg(percent).arg(width);const auto path=dir.filePath(tag+".epub");QVERIFY(writeBook(book,path).exported());UnZip zip;QCOMPARE(zip.openArchive(path),UnZip::Ok);const auto bytes=archiveEntry(zip,"OEBPS/chapter.xhtml");QVERIFY(isWellFormed(bytes));
		const auto css=QString("width: %1px; max-width: 100%; height: auto;").arg(QString::number(width,'g',17)).toUtf8();QCOMPARE(bytes.count(css),percent==0?(scope==2?2:1):0);if(percent)QVERIFY(bytes.contains("width: 55%;"));
		const auto root=qEnvironmentVariable("APSCRIBE_EPUB_SAMPLED_WIDTH_PROOFS");if(!root.isEmpty())QVERIFY(QFile::copy(path,QDir(root).filePath(tag+".epub")));
		for(double invalid:{-1.0,0.000001,8192.1,std::numeric_limits<double>::infinity(),std::numeric_limits<double>::quiet_NaN()}){auto bad=book;if(scope==2)bad.notes[0].images[0].displayWidth=invalid;else bad.images[0].displayWidth=invalid;const auto target=dir.filePath(tag+QString("-bad%1.epub").arg(QString::number(invalid)));QCOMPARE(writeBook(bad,target).status,Status::InvalidInput);QVERIFY(!QFileInfo::exists(target));}
	}
}

void EpubExportTests::rejectsInvalidImageAssets()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	QImage pixels(1, 1, QImage::Format_RGB32);
	pixels.fill(Qt::blue);
	QByteArray png;
	QBuffer buffer(&png);
	QVERIFY(buffer.open(QIODevice::WriteOnly));
	QVERIFY(pixels.save(&buffer, "PNG"));
	auto book = sampleBook();
	book.blocks = { { EpubExport::BlockKind::Image, QStringLiteral("Blue square"), 0 } };
	book.blocks[0].imageIndex = 0;
	book.images = { { png, QStringLiteral("image/png") } };
	book.blocks[0].text.clear();
	const auto optionalPath = temp.filePath(QStringLiteral("optional-alt.epub"));
	QVERIFY(EpubExport::writeBook(book, optionalPath).exported());
	UnZip optionalArchive;
	QCOMPARE(optionalArchive.openArchive(optionalPath), UnZip::Ok);
	const auto optionalMarkup = archiveEntry(optionalArchive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(optionalMarkup.contains("alt=\"\""));
	QVERIFY(!optionalMarkup.contains("role=\"presentation\""));
	book.blocks[0].decorative = true;
	const QString decorativePath = temp.filePath(QStringLiteral("decorative.epub"));
	QVERIFY(EpubExport::writeBook(book, decorativePath).exported());
	UnZip decorativeArchive;
	QCOMPARE(decorativeArchive.openArchive(decorativePath), UnZip::Ok);
	const QByteArray decorativeChapter = archiveEntry(decorativeArchive, QStringLiteral("OEBPS/chapter.xhtml"));
	QVERIFY(decorativeChapter.contains("alt=\"\" role=\"presentation\""));
	decorativeArchive.closeArchive();
	book.blocks[0].caption = QStringLiteral("Visible caption");
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("decorative-caption.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].caption.clear();
	book.blocks[0].text = QStringLiteral("Blue square");
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("decorative-alt.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].decorative = false;
	book.blocks[0].text = QStringLiteral("Blue square");
	book.blocks[0].imageWidthPercent = 55;
	const QString sizedPath = temp.filePath(QStringLiteral("sized-image.epub"));
	QVERIFY(EpubExport::writeBook(book, sizedPath).exported());
	UnZip sizedArchive;
	QCOMPARE(sizedArchive.openArchive(sizedPath), UnZip::Ok);
	QVERIFY(archiveEntry(sizedArchive, QStringLiteral("OEBPS/chapter.xhtml"))
		.contains("<figure style=\"width: 55%; max-width: 100%;\""));
	QVERIFY(archiveEntry(sizedArchive, QStringLiteral("OEBPS/chapter.xhtml"))
		.contains("alt=\"Blue square\" style=\"width: 100%;\""));
	sizedArchive.closeArchive();
	book.blocks[0].imageWidthPercent = 101;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("oversize-image.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].imageWidthPercent = -1;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("negative-width.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].imageWidthPercent = 0;
	auto invalidTextWidth = sampleBook();
	invalidTextWidth.blocks[0].imageWidthPercent = 50;
	QCOMPARE(EpubExport::writeBook(invalidTextWidth, temp.filePath(QStringLiteral("text-width.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].imageIndex = 2;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("bad-index.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].imageIndex = 0;
	book.images[0].data = QByteArrayLiteral("not a PNG");
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("corrupt-image.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.images[0].data = png;
	book.images[0].mediaType = QStringLiteral("image/jpeg");
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("wrong-media-type.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.images[0].mediaType = QStringLiteral("image/png");
	book.images.append({ png, QStringLiteral("image/png") });
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("unreferenced-image.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.images.removeLast();
	book.blocks[0].runs = { { EpubExport::InlineKind::Plain, QStringLiteral("Blue square") } };
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("image-runs.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].runs.clear();
	book.blocks[0].caption = QStringLiteral(" \t ");
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("blank-caption.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].caption = QStringLiteral("Invalid") + QChar::Null;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("invalid-caption.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].caption = QStringLiteral("A visible caption");
	book.blocks[0].captionSizePercent = 49;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("invalid-caption-size.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].captionSizePercent = 201;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("oversize-caption.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].captionSizePercent = 125;
	book.blocks[0].caption.clear();
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("orphan-caption-size.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].caption = QStringLiteral("A visible caption");
	book.blocks[0].captionAlignment = static_cast<EpubExport::TextAlignment>(7);
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("invalid-caption-alignment.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].captionAlignment = EpubExport::TextAlignment::Right;
	book.blocks[0].caption.clear();
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("orphan-caption-alignment.epub"))).status,
		EpubExport::Status::InvalidInput);
	book.blocks[0].caption = QStringLiteral("A visible caption");
	book.blocks[0].kind = EpubExport::BlockKind::Paragraph;
	QCOMPARE(EpubExport::writeBook(book, temp.filePath(QStringLiteral("wrong-block-kind.epub"))).status,
		EpubExport::Status::InvalidInput);
}

void EpubExportTests::writesHierarchicalNavigation()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks = {
		{ EpubExport::BlockKind::Heading, QStringLiteral("Opening"), 2 },
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("Body"), 0 },
		{ EpubExport::BlockKind::Heading, QStringLiteral("Deep"), 4 },
		{ EpubExport::BlockKind::Heading, QStringLiteral("Sibling"), 3 },
		{ EpubExport::BlockKind::Heading, QStringLiteral("Deeper"), 5 },
		{ EpubExport::BlockKind::Heading, QStringLiteral("New chapter"), 1 },
		{ EpubExport::BlockKind::Heading, QStringLiteral("Section"), 2 },
		{ EpubExport::BlockKind::Heading, QStringLiteral("Second section"), 2 },
		{ EpubExport::BlockKind::Heading, QStringLiteral("Next chapter"), 1 }
	};
	QVERIFY(EpubExport::writeBook(book, temp.filePath(QStringLiteral("outline.epub"))).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(temp.filePath(QStringLiteral("outline.epub"))), UnZip::Ok);
	const QByteArray nav = archiveEntry(archive, QStringLiteral("OEBPS/nav.xhtml"));
	QVERIFY(isWellFormed(nav));
	QVERIFY(archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml")).contains("<title>Opening</title>"));
	const NavigationOutline outline = navigationOutline(nav);
	QVERIFY(outline.listsInsideEntries);
	QCOMPARE(outline.entries, (QVector<QPair<QString, int>> {
		{ QStringLiteral("chapter.xhtml#h1"), 1 },
		{ QStringLiteral("chapter.xhtml#h3"), 2 },
		{ QStringLiteral("chapter.xhtml#h4"), 2 },
		{ QStringLiteral("chapter.xhtml#h5"), 3 },
		{ QStringLiteral("chapter.xhtml#h6"), 1 },
		{ QStringLiteral("chapter.xhtml#h7"), 2 },
		{ QStringLiteral("chapter.xhtml#h8"), 2 },
		{ QStringLiteral("chapter-2.xhtml#h9"), 1 }
	}));
	archive.closeArchive();
	book.blocks = { { EpubExport::BlockKind::Paragraph, QStringLiteral("No headings"), 0 } };
	QVERIFY(EpubExport::writeBook(book, temp.filePath(QStringLiteral("fallback.epub"))).exported());
	QCOMPARE(archive.openArchive(temp.filePath(QStringLiteral("fallback.epub"))), UnZip::Ok);
	QVERIFY(archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml")).contains("<title>A &amp; B</title>"));
	const NavigationOutline fallback = navigationOutline(archiveEntry(archive, QStringLiteral("OEBPS/nav.xhtml")));
	QVERIFY(fallback.listsInsideEntries);
	QCOMPARE(fallback.entries, (QVector<QPair<QString, int>> {
		{ QStringLiteral("chapter.xhtml#book-title"), 1 }
	}));
	archive.closeArchive();
}

void EpubExportTests::writesExplicitCovers()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	QImage pixels(24, 36, QImage::Format_RGB32);
	pixels.fill(Qt::darkBlue);
	pixels.setText(QStringLiteral("Description"), QStringLiteral("Original metadata is retained"));
	const QString alt = QStringLiteral("Title <&> తెలుగు 😀 — illustrated blue cover");
	for (const auto& format : {QByteArrayLiteral("PNG"), QByteArrayLiteral("JPEG")})
	{
		QByteArray data;
		QBuffer buffer(&data);
		QVERIFY(buffer.open(QIODevice::WriteOnly));
		QVERIFY(pixels.save(&buffer, format.constData()));
		buffer.close();
		const auto media = format == "PNG" ? QStringLiteral("image/png") : QStringLiteral("image/jpeg");
		const auto imageName = format == "PNG" ? QStringLiteral("cover.png") : QStringLiteral("cover.jpg");
		const auto source = temp.filePath(QString::fromLatin1(format) + QStringLiteral("-misleading-extension.dat"));
		QFile file(source);
		QVERIFY(file.open(QIODevice::WriteOnly));
		QCOMPARE(file.write(data), data.size());
		file.close();
		const auto loaded = readCover(source, alt);
		QVERIFY2(loaded.ready(), qPrintable(loaded.detail));
		QCOMPARE(loaded.pixelSize, pixels.size());
		QCOMPARE(loaded.cover->image.mediaType, media);
		QCOMPARE(loaded.cover->image.data, data);
		QCOMPARE(loaded.cover->altText, alt);
		for (int depth : {0, 2})
		{
			auto book = sampleBook();
			book.cover = loaded.cover;
			book.chapterSplitLevel = depth;
			// Cover selection must not exclude an independently authored body image,
			// even if its bytes happen to match the precomposed cover.
			book.images = {{data, media}};
			Block illustration {BlockKind::Image, QStringLiteral("Body illustration"), 0};
			illustration.imageIndex = 0;
			book.blocks.insert(1, illustration);
			const auto plan = chapterOutline(book);
			const auto path = temp.filePath(QString::fromLatin1(format) + QString::number(depth) + QStringLiteral(".epub"));
			QVERIFY(writeBook(book, path).exported());
			UnZip archive;
			QCOMPARE(archive.openArchive(path), UnZip::Ok);
			QCOMPARE(archiveEntry(archive, QStringLiteral("OEBPS/images/") + imageName), data);
			QCOMPARE(archiveEntry(archive, QStringLiteral("OEBPS/images/image-1.") + (format == "PNG" ? QStringLiteral("png") : QStringLiteral("jpg"))), data);
			const auto opf = archiveEntry(archive, QStringLiteral("OEBPS/content.opf"));
			QVERIFY(isWellFormed(opf));
			QCOMPARE(opf.count("properties=\"cover-image\""), 1);
			QVERIFY(opf.indexOf("idref=\"cover\"") < opf.indexOf("idref=\"chapter\""));
			const auto cover = archiveEntry(archive, QStringLiteral("OEBPS/cover.xhtml"));
			QVERIFY(isWellFormed(cover));
			QXmlStreamReader xml(cover);
			int images = 0;
			while (!xml.atEnd())
			{
				xml.readNext();
				if (xml.isStartElement() && xml.name() == QLatin1String("img"))
				{
					++images;
					QCOMPARE(xml.attributes().value("alt").toString(), alt);
					QCOMPARE(xml.attributes().value("role").toString(), QStringLiteral("doc-cover"));
					QCOMPARE(xml.attributes().value("src").toString(), QStringLiteral("images/") + imageName);
				}
			}
			QCOMPARE(images, 1);
			QVERIFY(archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml")).contains("Body illustration"));
			const auto nav = archiveEntry(archive, QStringLiteral("OEBPS/nav.xhtml"));
			QVERIFY(isWellFormed(nav));
			QCOMPARE(nav.count("epub:type=\"landmarks\""), 1);
			QCOMPARE(nav.count("href=\"cover.xhtml\""), 1);
			QVERIFY(nav.contains("epub:type=\"cover\""));
			QVERIFY(archiveEntry(archive, QStringLiteral("OEBPS/styles.css")).contains("max-height: 100vh"));
			QCOMPARE(chapterOutline(book).size(), plan.size());
			archive.closeArchive();
			QCOMPARE(writeBook(book, path).status, Status::OutputExists);
		}
	}
}

void EpubExportTests::rejectsInvalidCovers()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	QImage pixels(2, 3, QImage::Format_RGB32);
	pixels.fill(Qt::red);
	QByteArray png;
	QBuffer buffer(&png);
	QVERIFY(buffer.open(QIODevice::WriteOnly));
	QVERIFY(pixels.save(&buffer, "PNG"));
	const Cover original {{png, QStringLiteral("image/png")}, QStringLiteral("Descriptive cover")};
	QVERIFY(coverValidationError(original).isEmpty());
	QVector<Cover> invalid;
	auto optional = original;
	optional.altText.clear();
	QVERIFY(coverValidationError(optional).isEmpty());
	for (const auto& alt : {QString(4097, QLatin1Char('a')),
		QString(QChar(1)), QString(QChar(0xd800)), QString(QChar::ObjectReplacementCharacter), QString(QChar(0xfffe))})
	{
		auto bad = original;
		bad.altText = alt;
		invalid.append(bad);
	}
	for (const auto& media : {QStringLiteral("image/jpeg"), QStringLiteral("image/gif"), QString()})
	{
		auto bad = original;
		bad.image.mediaType = media;
		invalid.append(bad);
	}
	for (const auto& bytes : {QByteArray(), QByteArrayLiteral("not a PNG"), png.left(40), QByteArray(32 * 1024 * 1024 + 1, 'x')})
	{
		auto bad = original;
		bad.image.data = bytes;
		invalid.append(bad);
	}
	// Valid IHDR CRC, oversized declared dimensions: reject before pixel allocation.
	for (const auto& size : {QSize(16385, 1), QSize(10000, 5000)})
	{
		auto bad = original;
		qToBigEndian<quint32>(size.width(), reinterpret_cast<uchar*>(bad.image.data.data() + 16));
		qToBigEndian<quint32>(size.height(), reinterpret_cast<uchar*>(bad.image.data.data() + 20));
		const auto crc = crc32(0, reinterpret_cast<const Bytef*>(bad.image.data.constData() + 12), 17);
		qToBigEndian<quint32>(crc, reinterpret_cast<uchar*>(bad.image.data.data() + 29));
		QVERIFY(coverValidationError(bad).contains(QStringLiteral("dimensions")));
		invalid.append(bad);
	}
	int index = 0;
	for (const auto& cover : invalid)
	{
		QVERIFY(!coverValidationError(cover).isEmpty());
		auto book = sampleBook();
		book.cover = cover;
		const auto path = temp.filePath(QStringLiteral("bad-%1.epub").arg(index++));
		QCOMPARE(writeBook(book, path).status, Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(path));
	}
	QVERIFY(!readCover(QStringLiteral("relative.png"), original.altText).ready());
	QVERIFY(!readCover(temp.path(), original.altText).ready());
	QVERIFY(!readCover(temp.filePath(QStringLiteral("absent.png")), original.altText).ready());
	QFile empty(temp.filePath(QStringLiteral("empty.png")));
	QVERIFY(empty.open(QIODevice::WriteOnly));
	empty.close();
	QVERIFY(!readCover(empty.fileName(), original.altText).ready());
	QFile oversized(temp.filePath(QStringLiteral("too-large.png")));
	QVERIFY(oversized.open(QIODevice::WriteOnly));
	QVERIFY(oversized.resize(32 * 1024 * 1024 + 1));
	oversized.close();
	QVERIFY(!readCover(oversized.fileName(), original.altText).ready());
	auto noCover = sampleBook();
	const auto normal = temp.filePath(QStringLiteral("no-cover.epub"));
	QVERIFY(writeBook(noCover, normal).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(normal), UnZip::Ok);
	QVERIFY(!archive.fileList().contains(QStringLiteral("OEBPS/cover.xhtml")));
	QVERIFY(!archiveEntry(archive, QStringLiteral("OEBPS/content.opf")).contains("cover-image"));
}

void EpubExportTests::plansConfiguredChapterDepths()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks = {{BlockKind::Paragraph, QStringLiteral("Preface"), 0}};
	for (int level = 1; level <= 6; ++level)
		book.blocks.append({BlockKind::Heading, QStringLiteral("Heading %1 తెలుగు & <>").arg(level), level});
	book.blocks.append({BlockKind::Paragraph, QStringLiteral("Body"), 0});
	book.blocks.append({BlockKind::Heading, QStringLiteral("Last"), 1});
	for (int level = 0; level <= 6; ++level)
	{
		book.chapterSplitLevel = level;
		const auto plan = chapterOutline(book);
		QCOMPARE(plan.size(), level == 0 ? 1 : level + 1);
		const auto path = temp.filePath(QStringLiteral("depth-%1.epub").arg(level));
		QVERIFY(writeBook(book, path).exported());
		UnZip archive;
		QCOMPARE(archive.openArchive(path), UnZip::Ok);
		qsizetype consumed = 0;
		const auto opf = archiveEntry(archive, QStringLiteral("OEBPS/content.opf"));
		const auto nav = navigationOutline(archiveEntry(archive, QStringLiteral("OEBPS/nav.xhtml")));
		QVERIFY(nav.listsInsideEntries);
		for (qsizetype index = 0; index < plan.size(); ++index)
		{
			const auto& chapter = plan[index];
			QCOMPARE(chapter.firstBlock, consumed);
			QVERIFY(chapter.blockCount > 0);
			QCOMPARE(chapter.fileName, index == 0 ? QStringLiteral("chapter.xhtml") : QStringLiteral("chapter-%1.xhtml").arg(index + 1));
			const auto bytes = archiveEntry(archive, QStringLiteral("OEBPS/") + chapter.fileName);
			QVERIFY(isWellFormed(bytes));
			QXmlStreamReader xml(bytes);
			QString title;
			while (!xml.atEnd())
			{
				xml.readNext();
				if (xml.isStartElement() && xml.name() == QLatin1String("title"))
					title = xml.readElementText();
			}
			QCOMPARE(title, chapter.title);
			for (qsizetype block = 0; block < book.blocks.size(); ++block)
			{
				if (book.blocks[block].kind != BlockKind::Heading)
					continue;
				const auto target = QStringLiteral("h%1").arg(block + 1);
				const bool belongs = block >= chapter.firstBlock && block < chapter.firstBlock + chapter.blockCount;
				QCOMPARE(bytes.contains((QStringLiteral("id=\"") + target + QStringLiteral("\"")).toUtf8()), belongs);
				if (belongs)
					QVERIFY(nav.entries.contains({chapter.fileName + QLatin1Char('#') + target, book.blocks[block].headingLevel}));
			}
			QVERIFY(opf.contains((QStringLiteral("href=\"") + chapter.fileName + QStringLiteral("\"")).toUtf8()));
			consumed += chapter.blockCount;
		}
		QCOMPARE(consumed, book.blocks.size());
		QVERIFY(archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml")).contains("Preface"));
		QVERIFY(archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml")).contains("id=\"book-title\""));
		QVERIFY(!archive.fileList().contains(QStringLiteral("OEBPS/chapter-%1.xhtml").arg(plan.size() + 1)));
		archive.closeArchive();
		QCOMPARE(writeBook(book, path).status, Status::OutputExists);
	}
	for (int bad : {-1, 7, std::numeric_limits<int>::max()})
	{
		book.chapterSplitLevel = bad;
		QVERIFY(chapterOutline(book).isEmpty());
		const auto path = temp.filePath(QStringLiteral("invalid-%1.epub").arg(bad));
		QCOMPARE(writeBook(book, path).status, Status::InvalidInput);
		QVERIFY(!QFileInfo::exists(path));
	}
	book.chapterSplitLevel = 6;
	book.blocks = {{BlockKind::Paragraph, QStringLiteral("No headings"), 0}};
	QCOMPARE(chapterOutline(book).size(), 1);
	QCOMPARE(chapterOutline(book).first().title, book.title);
	book.blocks.clear();
	QVERIFY(chapterOutline(book).isEmpty());
}

void EpubExportTests::preservesLinksAndNotesAtConfiguredDepths()
{
	using namespace EpubExport;
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	InlineRun anchor;
	anchor.anchor = QStringLiteral("Target తెలుగు");
	InlineRun reference {InlineKind::Strong, QStringLiteral("See target")};
	reference.internalTarget = anchor.anchor;
	InlineRun foot {InlineKind::Plain, QStringLiteral("1")};
	foot.noteTarget = QStringLiteral("foot");
	InlineRun end {InlineKind::Plain, QStringLiteral("2")};
	end.noteTarget = QStringLiteral("end");
	book.blocks = {{BlockKind::Heading, QStringLiteral("Part"), 1},
		{BlockKind::Paragraph, reference.text, 0, {reference}},
		{BlockKind::Heading, QStringLiteral("Chapter"), 2},
		{BlockKind::Paragraph, QStringLiteral("12"), 0, {foot, end}},
		{BlockKind::Heading, QStringLiteral("Section"), 3, {anchor, {InlineKind::Plain, QStringLiteral("Section")}}}};
	book.notes = {{foot.noteTarget, foot.text, false, {{QStringLiteral("Footnote")}}},
		{end.noteTarget, end.text, true, {{QStringLiteral("Endnote")}}}};
	for (int level : {0, 1, 2, 3, 6})
	{
		book.chapterSplitLevel = level;
		const auto path = temp.filePath(QStringLiteral("links-%1.epub").arg(level));
		QVERIFY(writeBook(book, path).exported());
		UnZip archive;
		QCOMPARE(archive.openArchive(path), UnZip::Ok);
		QHash<QString, QSet<QString>> ids;
		QVector<QPair<QString, QString>> links;
		for (const auto& name : archive.fileList())
		{
			if (!name.startsWith(QLatin1String("OEBPS/")) || !name.endsWith(QLatin1String(".xhtml")))
				continue;
			const auto local = name.mid(6);
			QXmlStreamReader xml(archiveEntry(archive, name));
			while (!xml.atEnd())
			{
				xml.readNext();
				if (!xml.isStartElement())
					continue;
				const auto attrs = xml.attributes();
				if (attrs.hasAttribute("id"))
				{
					const auto id = attrs.value("id").toString();
					QVERIFY(!ids[local].contains(id));
					ids[local].insert(id);
				}
				if (xml.name() == QLatin1String("a") && attrs.value("href").contains(QLatin1Char('#')))
					links.append({local, attrs.value("href").toString()});
			}
			QVERIFY(!xml.hasError());
		}
		QVERIFY(links.size() >= 8); // TOC, target, note calls and return links.
		for (const auto& link : links)
		{
			const auto parts = link.second.split(QLatin1Char('#'));
			QCOMPARE(parts.size(), 2);
			QVERIFY2(ids.value(parts[0].isEmpty() ? link.first : parts[0]).contains(parts[1]), qPrintable(link.second));
		}
	}
}

void EpubExportTests::splitsTopLevelChaptersIntoSpineFiles()
{
	QTemporaryDir temp;
	QVERIFY(temp.isValid());
	auto book = sampleBook();
	book.blocks = {
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("Preface"), 0 },
		{ EpubExport::BlockKind::Heading, QStringLiteral("One"), 1 },
		{ EpubExport::BlockKind::Heading, QStringLiteral("One section"), 2 },
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("First body"), 0 },
		{ EpubExport::BlockKind::Heading, QStringLiteral("Two"), 1 },
		{ EpubExport::BlockKind::Paragraph, QStringLiteral("Second body"), 0 },
		{ EpubExport::BlockKind::Heading, QStringLiteral("Three"), 1 }
	};
	const QString output = temp.filePath(QStringLiteral("chapters.epub"));
	QVERIFY(EpubExport::writeBook(book, output).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(output), UnZip::Ok);
	const QStringList names = archive.fileList();
	QCOMPARE(names.size(), 8);
	for (const QString& name : { QStringLiteral("OEBPS/chapter.xhtml"),
		QStringLiteral("OEBPS/chapter-2.xhtml"), QStringLiteral("OEBPS/chapter-3.xhtml") })
	{
		QVERIFY(names.contains(name));
		QVERIFY(isWellFormed(archiveEntry(archive, name)));
	}
	const QByteArray first = archiveEntry(archive, QStringLiteral("OEBPS/chapter.xhtml"));
	const QByteArray second = archiveEntry(archive, QStringLiteral("OEBPS/chapter-2.xhtml"));
	const QByteArray third = archiveEntry(archive, QStringLiteral("OEBPS/chapter-3.xhtml"));
	QVERIFY(first.contains("<title>One</title>"));
	QVERIFY(second.contains("<title>Two</title>"));
	QVERIFY(third.contains("<title>Three</title>"));
	QVERIFY(first.contains("id=\"book-title\""));
	QVERIFY(first.contains("Preface"));
	QVERIFY(first.contains("id=\"h2\""));
	QVERIFY(!first.contains("Second body"));
	QVERIFY(second.contains("id=\"h5\""));
	QVERIFY(second.contains("Second body"));
	QVERIFY(!second.contains("book-title"));
	QVERIFY(!second.contains("First body"));
	QVERIFY(third.contains("id=\"h7\""));
	QVERIFY(!third.contains("Second body"));
	const QByteArray package = archiveEntry(archive, QStringLiteral("OEBPS/content.opf"));
	QVERIFY(isWellFormed(package));
	const auto firstRef = package.indexOf("idref=\"chapter\"");
	const auto secondRef = package.indexOf("idref=\"chapter-2\"");
	const auto thirdRef = package.indexOf("idref=\"chapter-3\"");
	QVERIFY(firstRef >= 0 && firstRef < secondRef && secondRef < thirdRef);
	const QByteArray nav = archiveEntry(archive, QStringLiteral("OEBPS/nav.xhtml"));
	QVERIFY(isWellFormed(nav));
	QVERIFY(nav.contains("<title>A &amp; B</title>"));
	QVERIFY(nav.contains("chapter.xhtml#h2"));
	QVERIFY(nav.contains("chapter.xhtml#h3"));
	QVERIFY(nav.contains("chapter-2.xhtml#h5"));
	QVERIFY(nav.contains("chapter-3.xhtml#h7"));
	archive.closeArchive();
}

namespace
{
EpubExport::FixedLayoutBook fixedSampleBook()
{
	using namespace EpubExport;
	FixedLayoutBook book;
	book.identifier = QStringLiteral("urn:apscribe:fxl-qa");
	book.title = QStringLiteral("Apscribe fixed-layout proof");
	book.language = QStringLiteral("en");
	book.author = QStringLiteral("Synthetic QA");
	book.allowReaderFonts = true;
	QImage pixels(80, 40, QImage::Format_ARGB32);
	pixels.fill(QColor(25, 90, 210, 192));
	QByteArray png;
	QBuffer buffer(&png);
	buffer.open(QIODevice::WriteOnly);
	pixels.save(&buffer, "PNG");
	book.images.append({png, QStringLiteral("image/png")});
	FixedText heading;
	heading.text = QStringLiteral("Fixed layout — selectable text");
	heading.baseline = QPointF(40, 90);
	heading.appearance.family = QStringLiteral("serif");
	heading.appearance.size = 30;
	heading.appearance.color = QStringLiteral("#203050");
	FixedElement title;
	title.key = QStringLiteral("heading");
	title.zOrder = 2;
	title.content = heading;
	FixedRectangle paint;
	paint.appearance = {520, 140, QStringLiteral("#e5efff"), QStringLiteral("#405080"), 2};
	FixedElement background;
	background.key = QStringLiteral("background");
	background.transform.translate(30, 30);
	background.content = paint;
	FixedElement image;
	image.key = QStringLiteral("image");
	image.zOrder = 1;
	image.content = FixedImage{0, QRectF(100, 220, 240, 120), QStringLiteral("నీలి బొమ్మ"), QStringLiteral("te"), false};
	image.transform.rotate(-8);
	FixedElement forward;
	forward.key = QStringLiteral("next");
	auto forwardText = heading;
	forwardText.text = QStringLiteral("Go to page 2");
	forwardText.baseline = QPointF(40, 700);
	forwardText.appearance.size = 22;
	forward.content = forwardText;
	forward.link.page = 1;
	forward.link.target = QStringLiteral("arabic");
	book.pages.append({QStringLiteral("1"), 600, 800, FixedPageSide::Right, {title, background, image, forward}});
	FixedElement arabic;
	arabic.key = QStringLiteral("arabic");
	auto arabicText = heading;
	arabicText.text = QStringLiteral("العربية 123 (ABC)");
	arabicText.baseline = QPointF(740, 100);
	arabicText.direction = TextDirection::Rtl;
	arabicText.language = QStringLiteral("ar");
	arabic.content = arabicText;
	FixedElement telugu;
	telugu.key = QStringLiteral("telugu");
	auto teluguText = heading;
	teluguText.text = QStringLiteral("క్షి శ్రీ తెలుగు కీ క్రై కౌ E\u0301 😀");
	teluguText.baseline = QPointF(40, 220);
	teluguText.language = QStringLiteral("te");
	telugu.content = teluguText;
	FixedElement back;
	back.key = QStringLiteral("return");
	forwardText.text = QStringLiteral("Return to page 1");
	forwardText.baseline = QPointF(40, 500);
	back.content = forwardText;
	back.link.page = 0;
	back.link.target = title.key;
	book.pages.append({QStringLiteral("2"), 800, 600, FixedPageSide::Left, {arabic, telugu, back}});
	book.pages.append({QStringLiteral("3 — intentionally blank"), 400, 600, FixedPageSide::Center, {}});
	return book;
}
}

void EpubExportTests::fixedLayoutPackage_data()
{
	QTest::addColumn<int>("progression");
	QTest::addColumn<int>("spread");
	QTest::addColumn<int>("orientation");
	for (int rtl = 0; rtl < 2; ++rtl)
		for (int spread = 0; spread < 4; ++spread)
			for (int orientation = 0; orientation < 3; ++orientation)
				QTest::newRow(qPrintable(QStringLiteral("rtl%1-spread%2-orientation%3").arg(rtl).arg(spread).arg(orientation))) << rtl << spread << orientation;
}

void EpubExportTests::fixedLayoutPackage()
{
	using namespace EpubExport;
	QFETCH(int, progression); QFETCH(int, spread); QFETCH(int, orientation);
	auto book = fixedSampleBook();
	book.progression = static_cast<TextDirection>(progression);
	book.spread = static_cast<FixedSpread>(spread);
	book.orientation = static_cast<FixedOrientation>(orientation);
	book.title += QStringLiteral(" rtl%1-spread%2-orientation%3").arg(progression).arg(spread).arg(orientation);
	const auto revision = qEnvironmentVariable("APSCRIBE_EPUB_FIXED_REVISION", QStringLiteral("model-v2"));
	book.title += QLatin1Char(' ') + revision;
	book.identifier += QStringLiteral(":%1:%2:%3:").arg(progression).arg(spread).arg(orientation) + revision;
	const auto before = book.pages;
	QVERIFY2(fixedLayoutValidationError(book).isEmpty(), qPrintable(fixedLayoutValidationError(book)));
	QTemporaryDir directory;
	QVERIFY(directory.isValid());
	const auto target = directory.filePath(QStringLiteral("fixed.epub"));
	const auto result = writeFixedLayoutBook(book, target);
	QVERIFY2(result.exported(), qPrintable(result.detail));
	UnZip archive;
	QCOMPARE(archive.openArchive(target), UnZip::Ok);
	QCOMPARE(archiveEntry(archive, QStringLiteral("mimetype")), QByteArray("application/epub+zip"));
	const auto opf = archiveEntry(archive, QStringLiteral("OEBPS/content.opf"));
	QVERIFY(isWellFormed(opf));
	QVERIFY(opf.contains("rendition:layout\">pre-paginated"));
	QVERIFY(opf.contains(progression ? "page-progression-direction=\"rtl\"" : "page-progression-direction=\"ltr\""));
	for (const auto& property : {"page-spread-left", "page-spread-right", "rendition:page-spread-center"})
		QCOMPARE(opf.contains(property), book.spread != FixedSpread::None);
	const auto first = archiveEntry(archive, QStringLiteral("OEBPS/page-1.xhtml"));
	const auto second = archiveEntry(archive, QStringLiteral("OEBPS/page-2.xhtml"));
	const auto blank = archiveEntry(archive, QStringLiteral("OEBPS/page-3.xhtml"));
	const auto nav = archiveEntry(archive, QStringLiteral("OEBPS/nav.xhtml"));
	for (const auto& xml : {first, second, blank, nav, archiveEntry(archive, QStringLiteral("META-INF/container.xml"))}) QVERIFY(isWellFormed(xml));
	QVERIFY(first.contains("width=600, height=800"));
	QVERIFY(second.contains("width=800, height=600"));
	QVERIFY(blank.contains("width=400, height=600"));
	QVERIFY(first.contains("<body style=\"width:600px;height:800px;\""));
	QVERIFY(second.contains("<body style=\"width:800px;height:600px;\""));
	QVERIFY(blank.contains("<body style=\"width:400px;height:600px;\""));
	QVERIFY(!blank.contains("<text"));
	QVERIFY(first.indexOf("fxl-heading") < first.indexOf("fxl-background"));
	QVERIFY(first.contains("z-index:2;") && first.contains("z-index:0;"));
	QVERIFY(first.contains("<text x=\"40\" y=\"90\""));
	QVERIFY(first.contains("font-size:30px;") && !first.contains("font-size:30pt;"));
	QVERIFY(first.contains("page-2.xhtml#fxl-arabic"));
	QVERIFY(second.contains("page-1.xhtml#fxl-heading"));
	QVERIFY(second.contains(QStringLiteral("العربية 123 (ABC)").toUtf8()));
	QVERIFY(second.contains(QStringLiteral("క్షి శ్రీ తెలుగు కీ క్రై కౌ E\u0301 😀").toUtf8()));
	QVERIFY(first.contains(QStringLiteral("నీలి బొమ్మ").toUtf8()) && first.contains("xml:lang=\"te\""));
	QVERIFY(nav.contains("epub:type=\"page-list\""));
	QCOMPARE(nav.count("page-3.xhtml#page"), 2);
	QVERIFY(!opf.contains("chapter.xhtml") && !first.contains("data:image"));
	QCOMPARE(archiveEntry(archive, QStringLiteral("OEBPS/images/image-1.png")), book.images[0].data);
	archive.closeArchive();
	QCOMPARE(book.pages.size(), before.size());
	QCOMPARE(std::get<FixedText>(book.pages[1].elements[1].content).text, std::get<FixedText>(before[1].elements[1].content).text);
	const auto root = qEnvironmentVariable("APSCRIBE_EPUB_FIXED_PROOFS");
	if (!root.isEmpty())
	{
		QVERIFY(QFileInfo(root).isAbsolute() && QDir(root).exists());
		QVERIFY(QFile::copy(target, QDir(root).filePath(QStringLiteral("rtl%1-spread%2-orientation%3.epub").arg(progression).arg(spread).arg(orientation))));
	}
}

void EpubExportTests::fixedLayoutLinkAnchors_data()
{
	QTest::addColumn<int>("kind");
	QTest::addColumn<bool>("samePage");
	const QStringList names {"text", "coalesced-head", "coalesced-middle", "coalesced-tail",
		"image", "rectangle", "unlinked-text", "unlinked-continuation"};
	for (int kind = 0; kind < names.size(); ++kind)
		for (bool samePage : {false, true})
			QTest::newRow(qPrintable(names[kind] + (samePage ? "-self" : "-cross"))) << kind << samePage;
}

void EpubExportTests::fixedLayoutLinkAnchors()
{
	using namespace EpubExport;
	QFETCH(int, kind); QFETCH(bool, samePage);
	auto book = fixedSampleBook();
	book.pages.resize(samePage ? 1 : 2);
	for (auto& page : book.pages) page.elements.clear();
	book.fonts.clear();
	const bool linked = kind != 6 && kind != 7;
	FixedText text;
	text.text = "Source "; text.baseline = {40, 100}; text.advance = 100;
	text.appearance.family = "serif"; text.appearance.size = 24;
	text.continuityGroup = 10;
	FixedElement source;
	source.key = "source-a"; source.zOrder = 10; source.content = text;
	source.transform = {1, 0.1, 0, 1, 7, 9};
	source.clips = {{QRectF(0, 0, 550, 700), {}}};
	if (linked) source.link.page = samePage ? 0 : 1;
	if (kind == 4) source.content = FixedImage{0, QRectF(40, 80, 200, 100), "Image link", "en", false};
	if (kind == 5) source.content = FixedRectangle{{200, 100, "#123456", "#abcdef", 2}, "Box link", false};
	if (kind != 4) book.images.clear();
	book.pages[0].elements.append(source);
	const bool coalesced = (kind >= 1 && kind <= 3) || kind == 7;
	if (coalesced)
		for (int n = 1; n < 3; ++n)
		{
			auto part = source; part.key = n == 1 ? "source-b" : "source-c"; part.zOrder += n;
			auto& run = std::get<FixedText>(part.content);
			run.text = n == 1 ? "middle " : "end"; run.baseline.rx() += n * 100;
			book.pages[0].elements.append(part);
		}
	auto back = source; back.key = "return"; back.zOrder = 99; back.clips.clear();
	text.text = "Return to source"; text.baseline = {40, 500}; text.continuityGroup = -1;
	back.content = text; back.link.page = 0;
	back.link.target = kind == 2 || kind == 7 ? "source-b" : kind == 3 ? "source-c" : "source-a";
	book.pages[samePage ? 0 : 1].elements.append(back);
	const auto before = book.pages[0].elements;
	QTemporaryDir directory; QVERIFY(directory.isValid());
	const auto path = directory.filePath("anchors.epub");
	const auto result = writeFixedLayoutBook(book, path); QVERIFY2(result.exported(), qPrintable(result.detail));
	const auto focusProofs = qEnvironmentVariable("APSCRIBE_EPUB_FOCUS_PROOFS");
	if (!focusProofs.isEmpty() && !samePage && (kind == 0 || kind == 4 || kind == 5))
	{
		const auto proof = QDir(focusProofs).filePath(QStringLiteral("focus-%1.epub").arg(kind));
		QVERIFY(!QFileInfo::exists(proof));
		QVERIFY(QFile::copy(path, proof));
	}
	UnZip zip; QCOMPARE(zip.openArchive(path), UnZip::Ok);
	const auto focusCss = archiveEntry(zip, "OEBPS/fixed.css");
	QVERIFY(focusCss.contains("a:focus text{text-decoration-line:underline"));
	QVERIFY(focusCss.contains("a:focus .fxl-focus-ring{visibility:visible;}"));
	QHash<QString, QString> tags, hrefs;
	int focusRings = 0;
	for (int p = 0; p < book.pages.size(); ++p)
	{
		QSet<QString> ids;
		QXmlStreamReader xml(archiveEntry(zip, QStringLiteral("OEBPS/page-%1.xhtml").arg(p + 1)));
		while (!xml.atEnd())
		{
			if (!xml.readNextStartElement()) continue;
			if (xml.attributes().value("class") == QLatin1String("fxl-focus-ring"))
			{
				++focusRings;
				QCOMPARE(xml.attributes().value("visibility"), QLatin1String("hidden"));
				QCOMPARE(xml.attributes().value("aria-hidden"), QLatin1String("true"));
				QCOMPARE(xml.attributes().value("pointer-events"), QLatin1String("none"));
			}
			const auto id = xml.attributes().value("id").toString();
			if (id.isEmpty()) continue;
			QVERIFY2(!ids.contains(id), qPrintable(id)); ids.insert(id);
			tags.insert(QString::number(p) + "#" + id, xml.name().toString());
			if (xml.name() == QLatin1String("a"))
			{
				QCOMPARE(xml.namespaceUri(), QLatin1String("http://www.w3.org/2000/svg"));
				hrefs.insert(id, xml.attributes().value("http://www.w3.org/1999/xlink", "href").toString());
				QVERIFY(!xml.attributes().hasAttribute("tabindex"));
			}
		}
		QVERIFY(!xml.hasError());
	}
	QCOMPARE(tags.value("0#fxl-source-a"), linked ? "a" : "svg");
	QCOMPARE(focusRings, kind == 4 || kind == 5 ? 1 : 0);
	if (coalesced)
	{
		QCOMPARE(tags.value("0#fxl-source-b"), "tspan");
		QCOMPARE(tags.value("0#fxl-source-c"), "tspan");
	}
	const auto target = linked && coalesced ? QString("source-a") : back.link.target;
	QCOMPARE(hrefs.value("fxl-return"), "page-1.xhtml#fxl-" + target);
	if (linked) QCOMPARE(hrefs.value("fxl-source-a"), samePage ? "page-1.xhtml#page" : "page-2.xhtml#page");
	// Focus metadata must not alter paint, clips, layout or text coalescing.
	const auto paint = [](const QByteArray& bytes) {
		QStringList tokens; QXmlStreamReader xml(bytes); int depth = 0;
		while (!xml.atEnd())
		{
			xml.readNext();
			if (xml.isStartElement())
			{
				// Focus-only overlays are not part of the artwork's paint.
				if (xml.attributes().value("class") == QLatin1String("fxl-focus-ring"))
				{ xml.skipCurrentElement(); continue; }
				if (xml.name() == QLatin1String("svg")) depth = 1; else if (depth) ++depth;
				if (!depth || xml.name() == QLatin1String("a")) continue;
				QStringList attrs;
				for (const auto& attr : xml.attributes()) if (attr.name() != QLatin1String("id"))
					attrs.append(attr.qualifiedName().toString() + "=" + attr.value().toString());
				attrs.sort(); tokens.append(xml.qualifiedName().toString() + ":" + attrs.join(";"));
			}
			else if (xml.isEndElement() && depth)
			{
				if (xml.name() != QLatin1String("a")) tokens.append("/" + xml.qualifiedName().toString());
				--depth;
			}
			else if (xml.isCharacters() && depth) tokens.append(xml.text().toString());
		}
		return tokens;
	};
	auto unlinked = book;
	for (auto& page : unlinked.pages) for (auto& element : page.elements) element.link = {};
	const auto plainPath = directory.filePath("paint.epub");
	QVERIFY(writeFixedLayoutBook(unlinked, plainPath).exported());
	UnZip plainZip; QCOMPARE(plainZip.openArchive(plainPath), UnZip::Ok);
	for (int p = 0; p < book.pages.size(); ++p)
	{
		const auto name = QStringLiteral("OEBPS/page-%1.xhtml").arg(p + 1);
		QCOMPARE(paint(archiveEntry(zip, name)), paint(archiveEntry(plainZip, name)));
	}
	QCOMPARE(book.pages[0].elements.size(), before.size());
	QCOMPARE(book.pages[0].elements[0].key, before[0].key);
	QCOMPARE(book.pages[0].elements[0].link.page, before[0].link.page);
}

void EpubExportTests::fixedLayoutClips()
{
	using namespace EpubExport;
	auto book=fixedSampleBook();
	auto& element=book.pages[0].elements[0];
	element.clips={{QRectF(10,20,200,150),{1,0,0,1,5,7}}, {QRectF(0,0,120,80),{0,1,-1,0,200,20}}};
	const auto original=element.clips;
	QTemporaryDir directory;QVERIFY(directory.isValid());
	const auto target=directory.filePath("clipped.epub");
	QVERIFY(writeFixedLayoutBook(book,target).exported());
	UnZip archive;QCOMPARE(archive.openArchive(target),UnZip::Ok);
	const auto xml=archiveEntry(archive,"OEBPS/page-1.xhtml");QVERIFY(isWellFormed(xml));
	QCOMPARE(xml.count("<clipPath "),2);QCOMPARE(xml.count("clipPathUnits=\"userSpaceOnUse\""),2);
	QVERIFY(xml.contains("id=\"clip-0-fxl-heading\"")&&xml.contains("clip-path=\"url(#clip-0-fxl-heading)\""));
	QVERIFY(xml.contains("id=\"clip-1-fxl-heading\"")&&xml.contains("clip-path=\"url(#clip-1-fxl-heading)\""));
	QVERIFY(xml.contains("matrix(1 0 0 1 5 7)")&&xml.contains("matrix(0 1 -1 0 200 20)"));
	QVERIFY(xml.contains("<text")&&xml.contains("<image"));archive.closeArchive();
	QCOMPARE(element.clips.size(),original.size());QCOMPARE(element.clips[1].bounds,original[1].bounds);
	for(int fault=0;fault<8;++fault)
	{
		auto bad=book;auto& clips=bad.pages[0].elements[0].clips;
		if(fault==0)clips[0].bounds.setWidth(0);
		if(fault==1)clips[0].bounds.setX(std::numeric_limits<double>::quiet_NaN());
		if(fault==2)clips[0].transform.a=std::numeric_limits<double>::infinity();
		if(fault==3)clips[0].transform={0,0,0,1,0,0};
		if(fault==4)clips[0].bounds.setHeight(1e12);
		if(fault==5)clips.fill(original[0],17);
		if(fault==6)clips[0].transform.tx=1e12;
		if(fault==7)clips[0].bounds.setHeight(-1);
		QVERIFY(!fixedLayoutValidationError(bad).isEmpty());
		const auto output=directory.filePath(QStringLiteral("bad%1.epub").arg(fault));
		QVERIFY(!writeFixedLayoutBook(bad,output).exported());QVERIFY(!QFileInfo::exists(output));
		QFile sentinel(output);QVERIFY(sentinel.open(QIODevice::WriteOnly));QCOMPARE(sentinel.write("keep"),4);sentinel.close();
		QVERIFY(!writeFixedLayoutBook(bad,output).exported());QVERIFY(sentinel.open(QIODevice::ReadOnly));QCOMPARE(sentinel.readAll(),QByteArray("keep"));
	}
}

void EpubExportTests::fixedLayoutTabs_data()
{
	QTest::addColumn<int>("scenario");
	for (int i = 0; i < 6; ++i) QTest::newRow(qPrintable(QStringLiteral("tab-%1").arg(i))) << i;
}

void EpubExportTests::fixedLayoutTabLeaders_data()
{
	QTest::addColumn<int>("scenario");
	for (int i = 0; i < 19; ++i) QTest::newRow(qPrintable(QStringLiteral("leader-%1").arg(i))) << i;
}

void EpubExportTests::fixedLayoutTabLeaders()
{
	using namespace EpubExport; QFETCH(int, scenario);
	auto book = fixedSampleBook(); auto& text = std::get<FixedText>(book.pages[0].elements[0].content);
	text.text = QString(QChar(9)); text.advance = 120;
	text.tabLeader = FixedTabLeader{QStringLiteral("."), {{0, 0}, {30, 0}, {60, 0}}, 6};
	auto& leader = *text.tabLeader;
	if (scenario == 1) leader.character = QStringLiteral("-");
	if (scenario == 2) leader.character = QStringLiteral("_");
	if (scenario == 3) leader.character = QString(QChar(0x00b7));
	if (scenario == 4) leader.character = QStringLiteral("A");
	if (scenario == 5) leader.character = QStringLiteral("..");
	if (scenario == 6) leader.offsets.clear();
	if (scenario == 7) leader.offsets.resize(1025);
	if (scenario == 8) leader.offsets[1].setX(-1);
	if (scenario == 9) leader.offsets[1].setX(120);
	if (scenario == 10) leader.offsets[1] = leader.offsets[0];
	if (scenario == 11) leader.offsets[1].setY(std::numeric_limits<double>::quiet_NaN());
	if (scenario == 12) leader.glyphAdvance = 0;
	if (scenario == 13) leader.glyphAdvance = std::numeric_limits<double>::infinity();
	if (scenario == 14) text.direction = TextDirection::Rtl;
	if (scenario == 15) text.text = QStringLiteral("ordinary text");
	if (scenario == 16) { leader.offsets.clear(); for (int i = 0; i < 1024; ++i) leader.offsets.append({i/10.0, 0}); }
	if (scenario == 17) { auto element = book.pages[0].elements[0]; for (int i = 0; i < 100; ++i) { element.key = QStringLiteral("extra-%1").arg(i); auto& t = std::get<FixedText>(element.content); t.tabLeader->offsets.clear(); for (int j = 0; j < 1024; ++j) t.tabLeader->offsets.append({j/10.0,0}); book.pages[0].elements.append(element); } }
	if (scenario == 18) text.advance = 0;
	const bool valid = scenario < 4 || scenario == 16;
	QCOMPARE(fixedLayoutValidationError(book).isEmpty(), valid);
	QTemporaryDir temp; QVERIFY(temp.isValid()); const auto path = temp.filePath("leaders.epub");
	QCOMPARE(writeFixedLayoutBook(book, path).exported(), valid);
	if (!valid) { QVERIFY(!QFileInfo::exists(path)); return; }
	UnZip archive; QCOMPARE(archive.openArchive(path), UnZip::Ok);
	QXmlStreamReader xml(archiveEntry(archive, "OEBPS/page-1.xhtml")); int marks = 0; bool hidden = false, logicalTab = false;
	while (!xml.atEnd()) {
		xml.readNext(); if (!xml.isStartElement()) continue;
		if (xml.name() == QLatin1String("g") && xml.attributes().value("class") == QLatin1String("fxl-tab-leader")) {
			hidden = true; QCOMPARE(xml.attributes().value("aria-hidden").toString(), QStringLiteral("true")); QCOMPARE(xml.attributes().value("role").toString(), QStringLiteral("presentation"));
		} else if (xml.name() == QLatin1String("text") && !hidden) { logicalTab |= xml.readElementText() == QString(QChar(9)); }
		else if (xml.name() == QLatin1String("text") && marks < leader.offsets.size()) {
			QCOMPARE(xml.attributes().value("x").toDouble(), text.baseline.x()+leader.offsets[marks].x());
			QCOMPARE(xml.attributes().value("y").toDouble(), text.baseline.y()+leader.offsets[marks].y());
			QCOMPARE(xml.attributes().value("textLength").toDouble(), leader.glyphAdvance);
			QVERIFY(xml.attributes().value("style").toString().contains("pointer-events:none!important"));
			QCOMPARE(xml.readElementText(), leader.character); ++marks;
		}
	}
	QVERIFY(!xml.hasError()); QVERIFY(logicalTab); QVERIFY(hidden); QCOMPARE(marks, leader.offsets.size());
}

void EpubExportTests::fixedLayoutTabs()
{
	using namespace EpubExport; QFETCH(int, scenario);
	auto book = fixedSampleBook(); auto& text = std::get<FixedText>(book.pages[0].elements[0].content);
	text.text = QString(QChar(9)); text.advance = 120;
	if (scenario == 1) text.advance = 0;
	if (scenario == 2) text.text = QStringLiteral("Before") + QChar(9) + QStringLiteral("after");
	if (scenario == 3) text.text += QChar(9);
	if (scenario == 4) text.advance = -1;
	if (scenario == 5) text.advance = std::numeric_limits<double>::quiet_NaN();
	QCOMPARE(fixedLayoutValidationError(book).isEmpty(), scenario == 0);
	QTemporaryDir temp; QVERIFY(temp.isValid()); const auto path = temp.filePath("tab.epub");
	QCOMPARE(writeFixedLayoutBook(book, path).exported(), scenario == 0);
	if (scenario) { QVERIFY(!QFileInfo::exists(path)); return; }
	UnZip archive; QCOMPARE(archive.openArchive(path), UnZip::Ok);
	QXmlStreamReader xml(archiveEntry(archive, "OEBPS/page-1.xhtml")); bool found = false;
	while (!xml.atEnd()) {
		xml.readNext(); if (!xml.isStartElement() || xml.name() != QLatin1String("text") || found) continue;
		found = true; QCOMPARE(xml.attributes().value("textLength").toString(), QStringLiteral("120"));
		QVERIFY(xml.attributes().value("style").toString().contains("white-space:pre;"));
		QCOMPARE(xml.readElementText(), QString(QChar(9)));
	}
	QVERIFY(found); QVERIFY(!xml.hasError());
}

void EpubExportTests::fixedLayoutContinuity_data()
{
	QTest::addColumn<int>("scenario");
	for(int i=0;i<27;++i)QTest::newRow(qPrintable(QStringLiteral("continuity-%1").arg(i)))<<i;
}

void EpubExportTests::fixedLayoutContinuity()
{
	using namespace EpubExport;QFETCH(int,scenario);
	auto book=fixedSampleBook();book.pages.resize(1);book.images.clear();book.fonts.clear();book.allowReaderFonts=true;
	auto a=book.pages[0].elements[0];a.key="first";a.zOrder=10;a.link={};
	auto& left=std::get<FixedText>(a.content);left.text="M";left.baseline={40,90};left.advance=20;left.appearance.size=30;left.continuityGroup=7;
	auto b=a;b.key="second";b.zOrder=11;auto& right=std::get<FixedText>(b.content);right.text="ini";right.baseline.setX(60);right.advance=28;right.appearance.size=18;
	if(scenario==1){left.continuityGroup=-1;right.continuityGroup=-1;}
	if(scenario==2)right.continuityGroup=8;
	if(scenario==3)b.transform.translate(1,0);
	if(scenario==4)right.baseline.setY(91);
	if(scenario==5)right.language="fr";
	if(scenario==6){left.direction=TextDirection::Rtl;right.direction=TextDirection::Rtl;}
	if(scenario==7)b.zOrder=12;
	if(scenario==8){a.opacity=0.5;b.opacity=0.5;}
	if(scenario==9)b.clips.append({QRectF(0,0,500,500),{}});
	if(scenario==10)b.link.external="https://example.com/";
	if(scenario==11)right.text=QString(QChar(9));
	if(scenario==12)left.continuityGroup=-2;
	if(scenario==13)left.continuityGroup=100001;
	if(scenario==14){a.link.external="https://example.com/";b.link=a.link;}
	if(scenario==15){a.link.page=0;a.link.target="second";b.link=a.link;}
	if(scenario==16){a.clips.append({QRectF(0,0,500,500),{}});b.clips=a.clips;}
	if(scenario==19)b.opacity=0.9;
	if(scenario==20){right.text=" ";right.advance=0;}
	if(scenario==21)right.fontFeatures.insert("kern",0);
	if(scenario==22)right.appearance.family="sans-serif";
	if(scenario==23)right.baseline.setX(10);
	if(scenario==25)right.appearance.bold=true;
	if(scenario==26){left.continuityGroup=100000;right.continuityGroup=100000;}
	book.pages[0].elements={a,b};
	if(scenario==17||scenario==18||scenario==24){auto extra=a;extra.key="paint";extra.zOrder=scenario==17?10:11;extra.link={};FixedRectangle r;r.appearance={20,20,"#123456","none",0};extra.content=r;if(scenario==18){book.pages[0].elements.insert(1,extra);book.pages[0].elements[2].zOrder=12;}else book.pages[0].elements.append(extra);}
	const bool valid=scenario!=12&&scenario!=13;
	QCOMPARE(fixedLayoutValidationError(book).isEmpty(),valid);QTemporaryDir temp;QVERIFY(temp.isValid());const auto path=temp.filePath("continuity.epub");QCOMPARE(writeFixedLayoutBook(book,path).exported(),valid);
	if(!valid){QVERIFY(!QFileInfo::exists(path));return;}
	const bool grouped=scenario==0||scenario==14||scenario==15||scenario==16||scenario==20||scenario==21||scenario==22||scenario==25||scenario==26;
	UnZip zip;QCOMPARE(zip.openArchive(path),UnZip::Ok);const auto bytes=archiveEntry(zip,"OEBPS/page-1.xhtml");QXmlStreamReader xml(bytes);int svg=0,texts=0,spans=0,parts=0;QString characters;QSet<QString> ids;
	while(!xml.atEnd()){
		xml.readNext();if(!xml.isStartElement())continue;
		const auto id=xml.attributes().value("id").toString();if(!id.isEmpty()){QVERIFY(!ids.contains(id));ids.insert(id);}
		if(xml.name()==QLatin1String("svg"))++svg;
		if(xml.name()==QLatin1String("text"))++texts;
		if(xml.name()==QLatin1String("tspan"))++spans;
		if(xml.name()!=QLatin1String("tspan")&&(xml.name()!=QLatin1String("text")||grouped))continue;
		QVERIFY(parts<2);const auto& expected=parts==0?left:right;
		QCOMPARE(xml.attributes().value("x").toDouble(),expected.baseline.x());QCOMPARE(xml.attributes().value("y").toDouble(),expected.baseline.y());
		QCOMPARE(xml.attributes().value("lang").toString(),expected.language);
		if(expected.advance>0)QCOMPARE(xml.attributes().value("textLength").toDouble(),expected.advance);else QVERIFY(!xml.attributes().hasAttribute("textLength"));
		const auto style=xml.attributes().value("style").toString();QVERIFY(style.contains(QStringLiteral("font-size:%1px;").arg(expected.appearance.size)));
		QVERIFY(style.contains(expected.appearance.bold?QStringLiteral("font-weight: bold;"):QStringLiteral("font-weight: normal;")));
		QVERIFY(style.contains(QStringLiteral("color: %1;").arg(expected.appearance.color)));
		QCOMPARE(style.contains("font-feature-settings:"),!expected.fontFeatures.isEmpty());
		const auto value=xml.readElementText();QCOMPARE(value,expected.text);characters+=value;++parts;
	}
	QVERIFY(!xml.hasError());QCOMPARE(parts,2);QCOMPARE(characters,left.text+right.text);QCOMPARE(texts,grouped?1:2);QCOMPARE(spans,grouped?2:0);QCOMPARE(svg,grouped?1:book.pages[0].elements.size());
	QVERIFY(ids.contains("fxl-first"));QVERIFY(ids.contains("fxl-second"));
	if(scenario==15)QVERIFY(bytes.contains("page-1.xhtml#fxl-first")); // One continuous link; second span keeps its own ID.
}

void EpubExportTests::fixedLayoutFontFeatures_data()
{
	QTest::addColumn<int>("scenario");
	for (int i = 0; i < 10; ++i) QTest::newRow(qPrintable(QStringLiteral("feature-%1").arg(i))) << i;
}

void EpubExportTests::fixedLayoutPaths_data()
{
	QTest::addColumn<int>("fault");
	for (int fault = 0; fault < 22; ++fault) QTest::newRow(qPrintable(QStringLiteral("path-%1").arg(fault))) << fault;
}

void EpubExportTests::fixedLayoutPaths()
{
	using namespace EpubExport;
	QFETCH(int, fault);
	const double nan = std::numeric_limits<double>::quiet_NaN();
	auto book = fixedSampleBook();
	FixedPath path;
	path.segments = {{FixedPathCommand::Move, QPointF(1, 2), {}, {}}, {FixedPathCommand::Line, QPointF(30, 2), {}, {}},
		{FixedPathCommand::Cubic, QPointF(1, 40), QPointF(30, 20), QPointF(20.5, 40)}, {FixedPathCommand::Close, {}, {}, {}}};
	path.fill = QStringLiteral("#112233"); path.evenOdd = true; path.fillOpacity = 0.5; path.strokeOpacity = 0.25;
	path.strokes = {{QStringLiteral("#445566"), 8, 1, 2, {4, 2}, 1}, {QStringLiteral("#778899"), 3, 2, 1, {}, 0}};
	if (fault == 1) { path.description = QStringLiteral("Leaf <mark>"); path.language = QStringLiteral("te"); path.decorative = false; }
	if (fault == 2) { path.strokes.clear(); path.evenOdd = false; }
	if (fault == 3) path.fill = QStringLiteral("none");
	if (fault == 4) { path.decorative = false; }
	if (fault == 5) path.segments.clear();
	if (fault == 6) path.segments.removeFirst();
	if (fault == 7) path.segments[1].end.setX(nan);
	if (fault == 8) path.segments[2].control1.setY(std::numeric_limits<double>::infinity());
	if (fault == 9) path.fill = QStringLiteral("url(#x)");
	if (fault == 10) path.strokes[0].color = QStringLiteral("red\" onload=\"x");
	if (fault == 11) path.fillOpacity = 1.1;
	if (fault == 12) path.strokes[1].width = 0;
	if (fault == 13) path.strokes[0].dashes = {0, 0};
	if (fault == 14) path.strokes[0].dashes = {3, -1};
	if (fault == 15) { path.fill = QStringLiteral("none"); path.strokes.clear(); }
	if (fault == 16) path.description = QStringLiteral("Described yet decorative");
	if (fault == 17) path.segments.append({FixedPathCommand::Line, QPointF(5, 5), {}, {}}); // No new contour start.
	if (fault == 18) path.segments = {path.segments[0]};
	if (fault == 19) path.strokes[0].cap = 3;
	if (fault == 20) path.segments = QVector<FixedPathSegment>(16385, path.segments[0]);
	if (fault == 21) path.strokes[0].dashOffset = nan;
	FixedElement element; element.key = QStringLiteral("leaf"); element.zOrder = 40; element.content = path;
	if (fault == 4) element.link.page = 1;
	book.pages[0].elements.append(element);
	QTemporaryDir directory; QVERIFY(directory.isValid());
	const auto output = directory.filePath("paths.epub");
	const auto result = writeFixedLayoutBook(book, output);
	QCOMPARE(result.exported(), fault < 5); QCOMPARE(QFileInfo::exists(output), fault < 5);
	if (fault >= 5) { QVERIFY(result.detail.contains(QStringLiteral("leaf"))); return; }
	UnZip zip; QCOMPARE(zip.openArchive(output), UnZip::Ok);
	const auto page = QString::fromUtf8(archiveEntry(zip, "OEBPS/page-1.xhtml"));
	const auto start = page.indexOf(QStringLiteral("fxl-leaf")); QVERIFY(start > 0);
	const auto svg = page.mid(page.lastIndexOf(QStringLiteral("<svg"), start), page.indexOf(QStringLiteral("</svg>"), start) - page.lastIndexOf(QStringLiteral("<svg"), start));
	QCOMPARE(svg.count(QStringLiteral("<path ")), fault == 2 ? 1 : 2);
	QVERIFY(svg.contains(QStringLiteral("d=\"M1 2 L30 2 C30 20 20.5 40 1 40 Z\"")));
	QCOMPARE(svg.count(QStringLiteral("fill=\"#112233\"")), fault == 3 ? 0 : 1); // One fill below every border.
	if (fault != 3) QVERIFY(svg.contains(fault == 2 ? QStringLiteral("fill-rule=\"nonzero\" fill-opacity=\"0.5\"") : QStringLiteral("fill-rule=\"evenodd\" fill-opacity=\"0.5\"")));
	if (fault != 2)
	{
		QVERIFY(svg.indexOf(QStringLiteral("#445566")) < svg.indexOf(QStringLiteral("#778899")));
		QVERIFY(svg.contains(QStringLiteral("stroke-width=\"8\" stroke-opacity=\"0.25\" stroke-linecap=\"round\" stroke-linejoin=\"bevel\" stroke-miterlimit=\"10\" stroke-dasharray=\"4 2\" stroke-dashoffset=\"1\"")));
		QVERIFY(svg.contains(QStringLiteral("stroke-width=\"3\" stroke-opacity=\"0.25\" stroke-linecap=\"square\" stroke-linejoin=\"round\" stroke-miterlimit=\"10\"")));
	}
	QCOMPARE(svg.contains(QStringLiteral("aria-hidden=\"true\"")), fault != 1); // Decorative, or the hidden focus ring.
	QCOMPARE(svg.contains(QStringLiteral("role=\"img\"")), fault == 1 || fault == 4);
	if (fault == 1) { QVERIFY(svg.contains(QStringLiteral("Leaf &lt;mark&gt;"))); QVERIFY(svg.contains(QStringLiteral("xml:lang=\"te\""))); }
	QCOMPARE(svg.contains(QStringLiteral("fxl-focus-ring")), fault == 4);
	if (fault == 4) QVERIFY(svg.contains(QStringLiteral("x=\"1\" y=\"2\" width=\"29\" height=\"38\"")));
}

void EpubExportTests::fixedLayoutTextSpacing_data()
{
	QTest::addColumn<QString>("text"); QTest::addColumn<double>("advance"); QTest::addColumn<double>("word"); QTest::addColumn<double>("trailing"); QTest::addColumn<bool>("valid");
	const double nan = std::numeric_limits<double>::quiet_NaN(), infinity = std::numeric_limits<double>::infinity();
	QTest::newRow("plain") << "Two words" << 80.0 << 0.0 << 0.0 << true;
	QTest::newRow("wider") << "Two words" << 80.0 << 6.25 << 0.0 << true;
	QTest::newRow("narrower") << "Two words" << 80.0 << -0.5 << 0.0 << true;
	QTest::newRow("trailing") << "Two words " << 80.0 << 0.0 << 3.5 << true;
	QTest::newRow("both") << "Two words " << 80.0 << 6.25 << 9.75 << true;
	QTest::newRow("word-nan") << "Two words" << 80.0 << nan << 0.0 << false;
	QTest::newRow("word-infinite") << "Two words" << 80.0 << infinity << 0.0 << false;
	QTest::newRow("trailing-nan") << "Two words " << 80.0 << 0.0 << nan << false;
	QTest::newRow("trailing-negative") << "Two words " << 80.0 << 0.0 << -1.0 << false;
	QTest::newRow("trailing-without-space") << "Two words" << 80.0 << 0.0 << 3.5 << false;
	QTest::newRow("trailing-without-advance") << "Two words " << 0.0 << 0.0 << 3.5 << false;
}

void EpubExportTests::fixedLayoutTextSpacing()
{
	using namespace EpubExport;
	QFETCH(QString, text); QFETCH(double, advance); QFETCH(double, word); QFETCH(double, trailing); QFETCH(bool, valid);
	auto book = fixedSampleBook();
	auto& run = std::get<FixedText>(book.pages[0].elements[0].content);
	run.text = text; run.advance = advance; run.wordSpacing = word; run.trailingAdvance = trailing;
	const auto key = QStringLiteral("fxl-") + book.pages[0].elements[0].key;
	QTemporaryDir directory; QVERIFY(directory.isValid());
	const auto path = directory.filePath("spacing.epub");
	const auto result = writeFixedLayoutBook(book, path);
	QCOMPARE(result.exported(), valid); QCOMPARE(QFileInfo::exists(path), valid);
	if (!valid) return;
	UnZip zip; QCOMPARE(zip.openArchive(path), UnZip::Ok);
	QXmlStreamReader xml(archiveEntry(zip, "OEBPS/page-1.xhtml"));
	bool inside = false, found = false;
	while (!xml.atEnd())
	{
		if (!xml.readNextStartElement()) continue;
		if (xml.attributes().value("id") == key) inside = true;
		if (!inside || found || xml.name() != QLatin1String("text")) continue;
		found = true;
		QCOMPARE(xml.attributes().value("textLength").toDouble(), advance + trailing);
		const auto style = xml.attributes().value("style").toString();
		QCOMPARE(style.contains("word-spacing:"), word != 0);
		if (word != 0) QVERIFY(style.contains(QStringLiteral("word-spacing:%1px;").arg(word)));
		QCOMPARE(xml.readElementText(), text); // Original spaces stay selectable.
	}
	QVERIFY(!xml.hasError()); QVERIFY(found);
}

void EpubExportTests::fixedLayoutFontFeatures()
{
	using namespace EpubExport;
	QFETCH(int, scenario);
	auto book = fixedSampleBook();
	auto& text = std::get<FixedText>(book.pages[0].elements[0].content);
	if (scenario == 0) text.fontFeatures = {{"liga", 0}, {"kern", 1}};
	if (scenario == 1) text.fontFeatures = {{"cv01", 65535}, {"PKRN", 2}};
	if (scenario == 2 || scenario == 9)
		for (int i = 0; i < (scenario == 9 ? 33 : 32); ++i) text.fontFeatures.insert(QStringLiteral("A%1").arg(i, 3, 10, QLatin1Char('0')), i);
	if (scenario == 4) text.fontFeatures.insert("bad", 1);
	if (scenario == 5) text.fontFeatures.insert("toolong", 1);
	if (scenario == 6) text.fontFeatures.insert("l'ga", 1);
	if (scenario == 7) text.fontFeatures.insert(QString::fromUtf8("క్లా"), 1);
	if (scenario == 8) text.fontFeatures.insert("liga", 65536);
	const bool accepted = scenario <= 3;
	QCOMPARE(fixedLayoutValidationError(book).isEmpty(), accepted);
	QTemporaryDir temp; QVERIFY(temp.isValid());
	const auto path = temp.filePath("features.epub");
	QCOMPARE(writeFixedLayoutBook(book, path).exported(), accepted);
	if (!accepted) { QVERIFY(!QFileInfo::exists(path)); return; }
	UnZip archive; QCOMPARE(archive.openArchive(path), UnZip::Ok);
	QXmlStreamReader xml(archiveEntry(archive, "OEBPS/page-1.xhtml"));
	bool found = false;
	while (!xml.atEnd())
	{
		xml.readNext();
		if (!xml.isStartElement() || xml.name() != QLatin1String("text")) continue;
		const auto style = xml.attributes().value("style").toString();
		if (found) continue;
		found = true;
		QCOMPARE(style.contains("font-feature-settings:"), !text.fontFeatures.isEmpty());
		for (auto it = text.fontFeatures.cbegin(); it != text.fontFeatures.cend(); ++it)
			QVERIFY(style.contains(QStringLiteral("'%1' %2").arg(it.key()).arg(it.value())));
		QCOMPARE(xml.readElementText(), text.text);
	}
	QVERIFY(found); QVERIFY(!xml.hasError());
}

void EpubExportTests::fixedLayoutGuards_data()
{
	QTest::addColumn<int>("fault");
	for (int fault = 0; fault < 41; ++fault) QTest::newRow(qPrintable(QStringLiteral("invalid-%1").arg(fault))) << fault;
}

void EpubExportTests::fixedLayoutGuards()
{
	using namespace EpubExport;
	QFETCH(int, fault);
	auto book = fixedSampleBook();
	auto& page = book.pages[0];
	auto& element = page.elements[0];
	auto& text = std::get<FixedText>(element.content);
	const auto nan = std::numeric_limits<double>::quiet_NaN();
	switch (fault)
	{
		case 0: book.identifier.clear(); break;
		case 1: book.language = QStringLiteral("not a tag"); break;
		case 2: book.title = QString(QChar(1)); break;
		case 3: page.width = 0; break;
		case 4: page.height = nan; break;
		case 5: page.width = 100001; break;
		case 6: page.label.clear(); break;
		case 7: element.key = QStringLiteral("../unsafe"); break;
		case 8: page.elements[1].key = element.key; break;
		case 9: element.transform.scale(0, 1); break;
		case 10: element.transform.a = 10000000; break;
		case 11: element.transform.translate(nan, 0); break;
		case 12: element.opacity = -0.1; break;
		case 13: element.opacity = nan; break;
		case 14: element.opacity = 1.1; break;
		case 15: element.zOrder = std::numeric_limits<int>::min(); break;
		case 16: text.baseline.setX(nan); break;
		case 17: text.appearance.size = 0; break;
		case 18: text.appearance.family.clear(); break;
		case 19: text.text = QString(QChar(0xd800)); break;
		case 20: text.text += QChar::ObjectReplacementCharacter; break;
		case 21: text.text += QLatin1Char('\n'); break;
		case 22: text.text += QLatin1Char('\t'); break;
		case 23: text.language = QStringLiteral("te<script>"); break;
		case 24: text.advance = -1; break;
		case 25: element.link.external = QStringLiteral("javascript:alert(1)"); break;
		case 26: element.link.external = QStringLiteral("file:///private/tmp/private.txt"); break;
		case 27: element.link.page = 100; break;
		case 28: element.link.page = 1; element.link.target = QStringLiteral("absent"); break;
		case 29: element.link.target = QStringLiteral("orphan"); break;
		case 30: element.link.page = 1; element.link.external = QStringLiteral("https://example.invalid/"); break;
		case 31: std::get<FixedImage>(page.elements[2].content).asset = 9; break;
		case 32: std::get<FixedImage>(page.elements[2].content).bounds.setWidth(-1); break;
		case 33: std::get<FixedImage>(page.elements[2].content).decorative = true; break;
		case 34: std::get<FixedRectangle>(page.elements[1].content).appearance.fill = QStringLiteral("url(https://example.invalid/)"); break;
		case 35: book.images[0].data = "not an image"; break;
		case 36: book.images.append(book.images[0]); break;
		case 37: book.progression = static_cast<TextDirection>(99); break;
		case 38: book.pages.clear(); break;
		case 39: book.spread = static_cast<FixedSpread>(99); break;
		case 40: book.orientation = static_cast<FixedOrientation>(99); break;
	}
	const auto error = fixedLayoutValidationError(book);
	QVERIFY2(!error.isEmpty(), qPrintable(QStringLiteral("Unrejected fault %1").arg(fault)));
	QTemporaryDir directory;
	const auto target = directory.filePath(QStringLiteral("must-not-exist.epub"));
	QCOMPARE(writeFixedLayoutBook(book, target).status, Status::InvalidInput);
	QVERIFY(!QFileInfo::exists(target));
	QCOMPARE(QDir(directory.path()).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).size(), 0);
}

void EpubExportTests::fixedLayoutOutputSafety()
{
	using namespace EpubExport;
	const auto book = fixedSampleBook();
	QTemporaryDir directory;
	const auto path = directory.filePath(QStringLiteral("existing.epub"));
	QFile file(path);
	QVERIFY(file.open(QIODevice::WriteOnly));
	QCOMPARE(file.write("original"), qint64(8));
	file.close();
	QCOMPARE(writeFixedLayoutBook(book, path).status, Status::OutputExists);
	QVERIFY(file.open(QIODevice::ReadOnly));
	QCOMPARE(file.readAll(), QByteArray("original"));
	file.close();
	QCOMPARE(writeFixedLayoutBook(book, directory.path()).status, Status::OutputExists);
	QCOMPARE(writeFixedLayoutBook(book, directory.filePath(QStringLiteral("missing/book.epub"))).status, Status::IoError);
	QCOMPARE(writeFixedLayoutBook(book, {}).status, Status::InvalidInput);
	QCOMPARE(QDir(directory.path()).entryList(QDir::NoDotAndDotDot | QDir::AllEntries).size(), 1);
#ifdef Q_OS_UNIX
	const auto link = directory.filePath(QStringLiteral("linked.epub"));
	QVERIFY(QFile::link(path, link));
	QCOMPARE(writeFixedLayoutBook(book, link).status, Status::OutputExists);
	QVERIFY(QFile::remove(path)); // Only the synthetic sentinel in QTemporaryDir.
	QVERIFY(QFileInfo(link).isSymLink());
	QCOMPARE(writeFixedLayoutBook(book, link).status, Status::OutputExists);
#endif
}

void EpubExportTests::fixedLayoutFontConsent()
{
	using namespace EpubExport;
	auto book = fixedSampleBook();
	book.allowReaderFonts = false;
	QVERIFY(fixedLayoutValidationError(book).contains(QStringLiteral("licensed font")));
	FontAsset font {EpubFontFixture::make(QStringLiteral("serif")), QStringLiteral("serif"), false, false, true};
	book.fonts.append(font);
	QVERIFY2(fixedLayoutValidationError(book).isEmpty(), qPrintable(fixedLayoutValidationError(book)));
	QTemporaryDir directory;
	const auto structural = directory.filePath(QStringLiteral("font-structure.epub"));
	QVERIFY(writeFixedLayoutBook(book, structural).exported());
	UnZip archive; QCOMPARE(archive.openArchive(structural), UnZip::Ok);
	QCOMPARE(archiveEntry(archive, QStringLiteral("OEBPS/fonts/font-1.ttf")), font.data);
	QVERIFY(archiveEntry(archive, QStringLiteral("OEBPS/fixed.css")).contains("@font-face"));
	QVERIFY(archiveEntry(archive, QStringLiteral("OEBPS/content.opf")).contains("ibooks:specified-fonts"));
	archive.closeArchive(); // Structural .notdef fixture is never a reader proof.
	book.fonts[0].licenceConfirmed = false;
	QVERIFY(!fixedLayoutValidationError(book).isEmpty());
	book.fonts[0] = font;
	book.fonts.append(font);
	QVERIFY(!fixedLayoutValidationError(book).isEmpty());
	book.fonts = {font};
	book.fonts[0].family = QStringLiteral("wrong face");
	QVERIFY(!fixedLayoutValidationError(book).isEmpty());
	const auto proofs = qEnvironmentVariable("APSCRIBE_EPUB_FIXED_REAL_PROOFS");
	if (!proofs.isEmpty())
	{
		const auto latin = qEnvironmentVariable("APSCRIBE_EPUB_FIXED_LATIN_FONT");
		const auto scripts = qEnvironmentVariable("APSCRIBE_EPUB_FIXED_SCRIPT_FONTS");
		QVERIFY(QFileInfo(proofs).isAbsolute() && QDir(proofs).exists());
		QVERIFY(QFileInfo(latin).isAbsolute() && QFileInfo(scripts).isAbsolute());
		QVERIFY(QFileInfo::exists(QDir(scripts).filePath(QStringLiteral("telugu/OFL.txt"))));
		QVERIFY(QFileInfo::exists(QDir(scripts).filePath(QStringLiteral("arabic/OFL.txt"))));
		const auto english = readFont(latin, QStringLiteral("Source Serif 4"), false, false, true);
		const auto telugu = readFont(QDir(scripts).filePath(QStringLiteral("telugu/NotoSansTelugu-Regular.ttf")), QStringLiteral("Noto Sans Telugu"), false, false, true);
		const auto arabic = readFont(QDir(scripts).filePath(QStringLiteral("arabic/NotoNaskhArabic-Regular.ttf")), QStringLiteral("Noto Naskh Arabic"), false, false, true);
		QVERIFY2(english.ready(),qPrintable(english.detail));QVERIFY2(telugu.ready(),qPrintable(telugu.detail));QVERIFY2(arabic.ready(),qPrintable(arabic.detail));
		for(int rtl=0;rtl<2;++rtl)for(int facing=0;facing<2;++facing)
		{
			auto real=fixedSampleBook();real.allowReaderFonts=false;real.fonts={*english.font,*telugu.font,*arabic.font};
			real.progression=static_cast<TextDirection>(rtl);real.spread=facing?FixedSpread::Both:FixedSpread::None;
			real.title=QStringLiteral("Apscribe FXL embedded fonts rtl%1-facing%2 model-v4").arg(rtl).arg(facing);real.identifier=QStringLiteral("urn:apscribe:fxl:fonts:rtl%1:facing%2:model-v4").arg(rtl).arg(facing);
			for(auto& page:real.pages)for(auto& element:page.elements)if(auto* text=std::get_if<FixedText>(&element.content))text->appearance.family=QStringLiteral("Source Serif 4");
			auto& ar=std::get<FixedText>(real.pages[1].elements[0].content);ar.appearance.family=QStringLiteral("Noto Naskh Arabic");ar.text=QStringLiteral("العربية 123");
			auto& te=std::get<FixedText>(real.pages[1].elements[1].content);te.appearance.family=QStringLiteral("Noto Sans Telugu");te.text=QStringLiteral("క్షి శ్రీ తెలుగు కీ క్రై కౌ");
			Book coverage;coverage.preserveTextAppearance=true;coverage.fonts=real.fonts;
			for(const auto& page:real.pages)for(const auto& element:page.elements)if(const auto* text=std::get_if<FixedText>(&element.content)){Block block;block.text=text->text;InlineRun run;run.text=text->text;run.appearance=text->appearance;block.runs.append(run);coverage.blocks.append(block);}
			QVERIFY(fontCoverageWarnings(coverage).isEmpty());
			const auto result=writeFixedLayoutBook(real,QDir(proofs).filePath(QStringLiteral("fonts-rtl%1-facing%2.epub").arg(rtl).arg(facing)));
			QVERIFY2(result.exported(),qPrintable(result.detail));
			if(facing)
			{
				// Keep the original mixed-size diagnostic above. A separate
				// uniform-size facing control tests Apple's documented constraint
				// without altering authored dimensions in the production writer.
				for(auto& page:real.pages){page.width=600;page.height=800;}
				std::get<FixedText>(real.pages[1].elements[0].content).baseline.setX(540);
				real.title+=QStringLiteral(" uniform");real.identifier+=QStringLiteral(":uniform");
				const auto uniform=writeFixedLayoutBook(real,QDir(proofs).filePath(QStringLiteral("fonts-rtl%1-uniform-facing.epub").arg(rtl)));
				QVERIFY2(uniform.exported(),qPrintable(uniform.detail));
			}
		}
	}
}

void EpubExportTests::fixedLayoutIdentifierNamespaces()
{
	auto book = fixedSampleBook();
	auto extra = book.pages[0].elements[0];
	extra.key = QStringLiteral("title-image");
	book.pages[0].elements.append(extra);
	QTemporaryDir directory;
	const auto target = directory.filePath(QStringLiteral("ids.epub"));
	QVERIFY(EpubExport::writeFixedLayoutBook(book, target).exported());
	UnZip archive;
	QCOMPARE(archive.openArchive(target), UnZip::Ok);
	QXmlStreamReader xml(archiveEntry(archive, QStringLiteral("OEBPS/page-1.xhtml")));
	QSet<QString> ids;
	QStringList labelledBy;
	while (!xml.atEnd())
	{
		xml.readNext();
		if (!xml.isStartElement()) continue;
		const auto id = xml.attributes().value(QStringLiteral("id")).toString();
		if (!id.isEmpty()) { QVERIFY2(!ids.contains(id), qPrintable(id)); ids.insert(id); }
		const auto label = xml.attributes().value(QStringLiteral("aria-labelledby")).toString();
		if (!label.isEmpty()) labelledBy.append(label);
	}
	QVERIFY(!xml.hasError());
	for (const auto& label : labelledBy) QVERIFY(ids.contains(label));
}

void EpubExportTests::fixedLayoutAffineMath()
{
	for (int index = 0; index < 1000; ++index)
	{
		EpubExport::FixedTransform actual;
		QTransform expected;
		const double x = (index % 53) - 26.25, y = (index % 29) - 14.5;
		actual.translate(x,y); expected.translate(x,y);
		actual.scale(0.25+(index%11)/7.0,0.5+(index%13)/5.0); expected.scale(0.25+(index%11)/7.0,0.5+(index%13)/5.0);
		actual.rotate(index%359-179.5); expected.rotate(index%359-179.5);
		actual.translate(y,-x); expected.translate(y,-x);
		const QPointF point(index%71,index%37);
		const QPointF mapped(point.x()*actual.a+point.y()*actual.c+actual.tx,point.x()*actual.b+point.y()*actual.d+actual.ty);
		QVERIFY(QLineF(mapped,expected.map(point)).length()<0.000000001);
		QVERIFY(actual.isInvertible());
	}
}

QTEST_APPLESS_MAIN(EpubExportTests)
#include "epubexporttests.moc"
