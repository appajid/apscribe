/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#include "epubreadingorder.h"

#include <QtTest>

#include <limits>

class EpubReadingOrderTests : public QObject
{
	Q_OBJECT

private slots:
	void preservesLinkedFrameRanges();
	void preservesGroupCompositing();
	void preservesSeparateMarkerStyles();
	void keepsPromotedBlocksInsideListItems_data();
	void keepsPromotedBlocksInsideListItems();
	void validatesSemanticListContainers();
	void promotesBlocksAtMaximumListDepth();
	void preservesTextContainers();
	void oneLinkedStoryIsReadOnce();
	void explicitOrderPlacesIndependentStories();
	void rejectsAmbiguousOrBrokenOrder();
	void rejectsIncompleteOrInvalidExplicitOrder();
	void savedRanksSurviveFrameListReordering();
	void rejectsInvalidSavedRanks();
	void scansNestedGroupsWithoutDuplicatingFrames();
	void rejectsMalformedOrUnsupportedHierarchy();
	void rejectsUnsupportedAndEmptyContent();
	void mapsNamedParagraphStylesOnlyWhenExplicit();
	void mapsCharacterRunsOnlyWhenExplicit();
	void groupsFlatBulletItemsWithoutCrossingStories();
	void nestsOneLevelOfStandardBullets();
	void preservesCustomBulletSymbols();
	void nestsLocalDecimalCounters();
	void nestsMixedLocalCounters();
	void preservesInlineImagesInMixedOrder();
	void promotesIsolatedAboveLineImages();
	void preservesAboveLineHeadingImages_data();
	void preservesAboveLineHeadingImages();
	void preservesHeadingBlocks_data();
	void preservesHeadingBlocks();
	void preservesTableNoteCalls();
	void preservesNoteBodyObjects();
	void preservesIsolatedAnchoredTables();
	void preservesAndValidatesTableAppearance();
	void preservesResolvedTableBorders();
	void preservesParagraphShading();
	void preservesDropCaps();
	void preservesCharacterPositions();
	void preservesTextLanguages();
	void preservesStandaloneExternalLinks();
	void preservesInternalReferencesAcrossStories();
	void preservesNativeNoteCalls();
	void preservesDeepMixedLists();
	void groupsLocalDecimalListsAndPreservesStart();
	void keepsRomanRunsSeparateAndBounded();
	void keepsAlphabeticRunsSeparateAndBounded();
	void preservesParagraphDirections();
	void preservesParagraphAlignments();
	void preservesParagraphMetrics();
	void interleavesRankedStoriesAndImages();
	void permitsOneUnrankedImage();
	void rejectsIncompleteMixedOrderAndBadImages();
	void expandsAnchoredGroupsAndRebasesAssets();
	void rejectsInvalidAnchoredGroupSnapshots();
	void splitsBodyAroundPromotedObjects_data();
	void splitsBodyAroundPromotedObjects();
	void preservesInlineImagesAndNotesAcrossSplit();
	void resolvesGroupReferencesAcrossScopes();
};

void EpubReadingOrderTests::keepsPromotedBlocksInsideListItems_data()
{
	QTest::addColumn<int>("kind");QTest::addColumn<bool>("ordered");QTest::addColumn<bool>("nested");QTest::addColumn<bool>("rtl");QTest::addColumn<int>("placement");
	for(int kind=0;kind<3;++kind)for(bool ordered:{false,true})for(bool nested:{false,true})for(bool rtl:{false,true})for(int placement=0;placement<4;++placement)
		QTest::newRow(qPrintable(QString("kind%1-ordered%2-nested%3-rtl%4-place%5").arg(kind).arg(ordered).arg(nested).arg(rtl).arg(placement)))<<kind<<ordered<<nested<<rtl<<placement;
}

void EpubReadingOrderTests::keepsPromotedBlocksInsideListItems()
{
	using namespace EpubReadingOrder;using namespace EpubExport;
	QFETCH(int,kind);QFETCH(bool,ordered);QFETCH(bool,nested);QFETCH(bool,rtl);QFETCH(int,placement);
	const QString token(QChar::ObjectReplacementCharacter);
	const QString prefix=placement==1||placement==2 ? QStringLiteral("Before తెలుగు ") : QString();
	const QString suffix=placement==0||placement==1 ? QStringLiteral(" After العربية") : QString();
	Frame frame{0,-1,-1,"Parent\n"+prefix+token+suffix+"\nSibling\nOutside"};
	frame.scopeKey="opaque-scope";frame.allowListMetrics=true;
	frame.paragraphDirections.fill(rtl?TextDirection::Rtl:TextDirection::Ltr,4);
	frame.bulletParagraphLevels={0,nested?1:0,nested?1:0,0};
	frame.paragraphMetrics={{18,5,-3,4,2},{30,8,-2,3,1},{30,8,-2,3,1},{}};
	frame.paragraphBackgrounds={QString(),"#ddeeff",QString(),QString()};
	frame.paragraphBaseFontSizes={24,8,10,12};
	if(ordered) {
		frame.orderedParagraphStarts={3,nested?2:3,nested?2:3,0};
		frame.nativeListLabels={"3.",nested?"3.2.":"4.",nested?"3.3.":"5.",QString()};
	} else {
		frame.bulletParagraphs={true,true,true,false};
		frame.bulletSymbols={QString(QChar(0x25aa)),QString(QChar(0x25aa)),QString(QChar(0x25aa)),QString()};
	}
	const int offset=frame.rootText.indexOf(token);
	if(kind==0)frame.inlineImages.insert(offset,{{QByteArray("pixels"),"image/png"},"Blue square",false,0,{},TextAlignment::Left,0,true});
	else if(kind==1) {TableData table;table.columns=1;table.cells={{{{"Semantic cell"}}}};frame.anchoredTables.insert(offset,table);}
	else frame.anchoredGroups.insert(offset,{{{BlockKind::Paragraph,"Group words"}}, {}, {}});
	frame.characterStyleNames.fill(QString(),frame.rootText.size());
	for(int pos=7;pos<7+prefix.size();++pos)frame.characterStyleNames[pos]="Strong";
	const auto source=frame.rootText;
	const auto result=extractSingleStory({frame},{},{{"Strong",InlineKind::Strong}});QVERIFY2(result.ready(),qPrintable(result.detail));
	QVERIFY(validTextContainers(result.blocks));QCOMPARE(frame.rootText,source);
	const int parts=1+!prefix.isEmpty()+!suffix.isEmpty();QCOMPARE(result.blocks.size(),3+parts);
	QVERIFY(result.blocks.last().containers.isEmpty());QCOMPARE(result.blocks.last().text,QString("Outside"));
	const int listDepth=nested?1:0;
	const auto hostPath=result.blocks[1].containers;
	QCOMPARE(hostPath[2*listDepth].role,ordered?ContainerRole::OrderedList:ContainerRole::BulletList);
	QCOMPARE(hostPath[2*listDepth+1].role,ContainerRole::ListItem);
	QCOMPARE(hostPath[2*listDepth+1].baseFontSize,8.0);
	if (nested) QCOMPARE(hostPath[1].baseFontSize,24.0);
	QCOMPARE(hostPath[2*listDepth+1].listValue,ordered?(nested?2:4):0);
	QCOMPARE(hostPath[2*listDepth+1].listLabel,ordered?(nested?QString("3.2."):QString("4.")):QString(QChar(0x25aa)));
	const auto margins=hostPath[2*listDepth+1].margins;
	QCOMPARE(margins.leftIndent,nested?(rtl?3.0:12.0):(rtl?8.0:30.0));
	QCOMPARE(margins.rightIndent,nested?(rtl?12.0:3.0):(rtl?30.0:8.0));
	for(int i=1;i<1+parts;++i) {
		QVERIFY(result.blocks[i].containers.size()>=2*(listDepth+1));
		for(int j=0;j<2*(listDepth+1);++j)QCOMPARE(result.blocks[i].containers[j],hostPath[j]);
		QCOMPARE(result.blocks[i].kind,kind==0&&i==1+!prefix.isEmpty()?BlockKind::Image:kind==1&&i==1+!prefix.isEmpty()?BlockKind::Table:BlockKind::Paragraph);
	}
	const auto sibling=result.blocks[1+parts].containers;
	QCOMPARE(sibling[2*listDepth].key,hostPath[2*listDepth].key);
	QVERIFY(sibling[2*listDepth+1].key!=hostPath[2*listDepth+1].key);
	QCOMPARE(sibling[2*listDepth+1].listValue,ordered?(nested?3:5):0);
	QCOMPARE(sibling[2*listDepth+1].baseFontSize,10.0);
	if(!prefix.isEmpty()) {QCOMPARE(result.blocks[1].metrics.firstLineIndent,-2.0);QCOMPARE(result.blocks[1].runs.first().kind,InlineKind::Strong);}
	if(!suffix.isEmpty())QCOMPARE(result.blocks[parts].metrics.firstLineIndent,0.0);
	auto bad=frame;bad.characterStyleNames[offset]="Strong";
	QCOMPARE(extractSingleStory({bad},{},{{"Strong",InlineKind::Strong}}).status,EpubReadingOrder::Status::UnsupportedContent);
	bad=frame;bad.bulletParagraphLevels[1]=2;
	QCOMPARE(extractSingleStory({bad},{},{{"Strong",InlineKind::Strong}}).status,EpubReadingOrder::Status::UnsupportedContent);
	bad=frame;bad.scopeKey=QString(257,'s');
	QCOMPARE(extractSingleStory({bad},{},{{"Strong",InlineKind::Strong}}).status,EpubReadingOrder::Status::UnsupportedContent);
}

void EpubReadingOrderTests::promotesBlocksAtMaximumListDepth()
{
	using namespace EpubReadingOrder;using namespace EpubExport;
	Frame frame{0,-1,-1};QStringList lines;
	for(int depth=0;depth<maxListDepth;++depth) {
		lines.append(QString("Level %1").arg(depth));
		frame.bulletParagraphLevels.append(depth);frame.orderedParagraphStarts.append(1);
	}
	lines.last()+=QChar::ObjectReplacementCharacter;frame.rootText=lines.join('\n');
	TableData table;table.columns=1;table.cells={{{{"Deep cell"}}}};
	frame.anchoredTables.insert(frame.rootText.size()-1,table);
	const auto extracted=extractSingleStory({frame});QVERIFY2(extracted.ready(),qPrintable(extracted.detail));
	QCOMPARE(extracted.blocks.size(),maxListDepth+1);QVERIFY(validTextContainers(extracted.blocks));
	const auto& path=extracted.blocks.last().containers;QCOMPARE(path.size(),2*maxListDepth);
	for(int depth=0;depth<maxListDepth;++depth) {
		QCOMPARE(path[2*depth].role,ContainerRole::OrderedList);
		QCOMPARE(path[2*depth+1].role,ContainerRole::ListItem);
		QCOMPARE(path[2*depth+1].listValue,1);QVERIFY(path[2*depth+1].listLabel.isEmpty());
	}
	QCOMPARE(extracted.blocks.last().kind,BlockKind::Table);
}

void EpubReadingOrderTests::preservesSeparateMarkerStyles()
{
	using namespace EpubReadingOrder;using namespace EpubExport;
	for(bool ordered:{false,true})for(int anchor:{0,1,2,3}){
		const QString token(QChar::ObjectReplacementCharacter);Frame frame{0,-1,-1,QString("First\nSecond ")+(anchor?token:QString("words"))+" tail\nOutside"};
		ListMarkerStyle first;first.appearance={"Marker",18,.1,"#aa0033"};first.gap=2;first.hanging=true;first.language="te";auto second=first;second.appearance.size=10;second.appearance.color="#0033aa";
		frame.paragraphMarkerStyles={first,second,{}};frame.allowListMetrics=true;
		if(ordered){frame.orderedParagraphStarts={3,3,0};frame.nativeListLabels={"§ 3)","§ 4)",QString()};}else frame.bulletParagraphs={true,true,false};
		const int offset=frame.rootText.indexOf(token);
		if(anchor==1)frame.inlineImages.insert(offset,{{QByteArray("pixels"),"image/png"},"Blue",false,55,{},TextAlignment::Left,0,true});
		if(anchor==2){TableData table;table.columns=1;table.cells={{{{"Cell"}}}};frame.anchoredTables.insert(offset,table);}
		if(anchor==3)frame.anchoredGroups.insert(offset,{{{BlockKind::Paragraph,"Group text"}},{},{}});
		const auto result=extractSingleStory({frame});QVERIFY2(result.ready(),qPrintable(result.detail));QVERIFY(validTextContainers(result.blocks));QVERIFY(result.blocks.last().markerStyle.isEmpty());QVERIFY(result.blocks.last().containers.isEmpty());
		if(!anchor){QVERIFY(result.blocks[0].markerStyle==first);QVERIFY(result.blocks[1].markerStyle==second);}else{
			for(const auto& block:result.blocks){QVERIFY(block.markerStyle.isEmpty());for(const auto& box:block.containers)if(box.role==ContainerRole::ListItem)QVERIFY(box.markerStyle==(box.key.endsWith(":0")?first:second));}
		}
		auto bad=frame;bad.paragraphMarkerStyles.removeLast();QVERIFY(!extractSingleStory({bad}).ready());bad=frame;bad.paragraphMarkerStyles[2]=first;QVERIFY(!extractSingleStory({bad}).ready());
		for(int fault=0;fault<4;++fault){bad=frame;auto& style=bad.paragraphMarkerStyles[0];if(fault==0)style.gap=std::numeric_limits<double>::quiet_NaN();if(fault==1)style.language="te_IN";if(fault==2)style.appearance.family="bad\nfont";if(fault==3)style.position=static_cast<TextPosition>(99);QVERIFY(!extractSingleStory({bad}).ready());}
		Frame continuation{1,0,-1,{},false};continuation.paragraphMarkerStyles={first};bad=frame;bad.nextId=1;QVERIFY(!extractSingleStory({bad,continuation}).ready());
	}
}

void EpubReadingOrderTests::validatesSemanticListContainers()
{
	using namespace EpubExport;
	TextContainer list;list.key="list";list.role=ContainerRole::OrderedList;list.listStart=3;
	TextContainer item;item.key="item";item.role=ContainerRole::ListItem;item.listValue=3;item.listLabel="3.";
	Block before{BlockKind::Paragraph,"Before"},table{BlockKind::Table},after{BlockKind::Paragraph,"After"};
	for (auto* part : {&before,&table,&after}) part->containers={list,item};
	QVector<Block> blocks{before,table,after};QVERIFY(validTextContainers(blocks));
	auto next=item;next.key="next";next.listValue=4;next.listLabel="4.";
	blocks.append({BlockKind::Paragraph,"Next"});blocks.last().containers={list,next};QVERIFY(validTextContainers(blocks));
	auto bad=blocks;bad[0].containers.removeLast();QVERIFY(!validTextContainers(bad));
	bad=blocks;bad[0].containers.removeFirst();QVERIFY(!validTextContainers(bad));
	bad=blocks;bad[0].containers[1].listValue=0;QVERIFY(!validTextContainers(bad));
	bad=blocks;bad[0].containers[1].listLabel="bad\nlabel";QVERIFY(!validTextContainers(bad));
	bad=blocks;bad[0].containers[1].appearance.backgroundColor="#112233";QVERIFY(!validTextContainers(bad));
	bad=blocks;bad[0].containers[1].margins.firstLineIndent=1;QVERIFY(!validTextContainers(bad));
	bad=blocks;bad[1].containers[1].listLabel="changed";QVERIFY(!validTextContainers(bad));
	bad=blocks;bad[1].containers[1].baseFontSize=24;QVERIFY(!validTextContainers(bad));
	for (double points : {-1.0,0.01,1000.01,std::numeric_limits<double>::quiet_NaN(),std::numeric_limits<double>::infinity()}) {
		auto invalid=item;invalid.baseFontSize=points;QVERIFY(!validTextContainer(invalid));
	}
	auto sized=item;sized.baseFontSize=24;QVERIFY(validTextContainer(sized));QVERIFY(!(sized==item));
	auto invalidList=list;invalidList.baseFontSize=12;QVERIFY(!validTextContainer(invalidList));
	TextContainer invalidBox;invalidBox.key="box";invalidBox.baseFontSize=12;QVERIFY(!validTextContainer(invalidBox));
	bad=blocks;bad.append(before);bad.last().containers={list,item};QVERIFY(!validTextContainers(bad));
	TextContainer bullets=list;bullets.role=ContainerRole::BulletList;bullets.listStart=1;
	auto bullet=item;bullet.listValue=0;bullet.listLabel=QString(QChar(0x2022));
	before.containers={bullets,bullet};QVERIFY(validTextContainers({before}));
	before.containers[1].listLabel="word";QVERIFY(!validTextContainers({before}));
	before.containers.clear();
	for (int level=0;level<8;++level) {
		auto box=TextContainer();box.key=QString("box%1").arg(level);before.containers.append(box);
	}
	for (int level=0;level<maxListDepth;++level) {
		auto container=list;container.key=QString("list%1").arg(level);
		auto child=item;child.key=QString("item%1").arg(level);
		before.containers<<container<<child;
	}
	QVERIFY(validTextContainers({before}));
	auto extra=list;extra.key="overflow-list";auto extraItem=item;extraItem.key="overflow-item";
	before.containers<<extra<<extraItem;QVERIFY(!validTextContainers({before}));
	for (const auto style : {OrderedStyle::LowerAlpha,OrderedStyle::LowerRoman}) {
		auto limited=list;limited.listStyle=style;limited.listStart=style==OrderedStyle::LowerAlpha ? 27 : 4000;
		QVERIFY(!validTextContainer(limited));limited.listStart=1;
		before.containers={limited,item};before.containers[1].listValue=style==OrderedStyle::LowerAlpha ? 27 : 4000;
		QVERIFY(!validTextContainers({before}));
	}
	TextContainer ordinary;ordinary.key="ordinary";ordinary.listValue=1;QVERIFY(!validTextContainer(ordinary));
}

void EpubReadingOrderTests::preservesTextLanguages()
{
	using namespace EpubReadingOrder;
	Frame frame {0,-1,-1,QStringLiteral("English తెలుగు 😀")};
	frame.characterLanguages.fill(QString(),frame.rootText.size());
	for (int unit = 8; unit < 14; ++unit) frame.characterLanguages[unit] = "te";
	const auto result = extractSingleStory({frame}); QVERIFY2(result.ready(),qPrintable(result.detail));
	QCOMPARE(result.blocks.size(),1); QCOMPARE(result.blocks[0].text,frame.rootText);
	QString combined; int tagged = 0;
	for (const auto& run : result.blocks[0].runs) {combined += run.text; if(run.language == "te") ++tagged;}
	QCOMPARE(combined,frame.rootText); QCOMPARE(tagged,1);
	auto bad = frame; bad.characterLanguages.removeLast();
	QCOMPARE(extractSingleStory({bad}).status,Status::UnsupportedContent);
	bad = frame; bad.characterLanguages[8] = "te_IN";
	QCOMPARE(extractSingleStory({bad}).status,Status::UnsupportedContent);
	bad = frame; bad.characterLanguages.last() = "te"; // low surrogate cannot have a different language
	QCOMPARE(extractSingleStory({bad}).status,Status::UnsupportedContent);
	Frame call {0,-1,-1,QStringLiteral("(1)")};
	call.characterLanguages = {"en","te","en"};
	EpubExport::NoteParagraph note {"Note"};
	call.noteCalls.insert(0,{"note","(1)",false,{note}});
	QCOMPARE(extractSingleStory({call}).status,Status::UnsupportedContent);
	call.characterLanguages.fill("te");
	const auto good = extractSingleStory({call}); QVERIFY(good.ready());
	QCOMPARE(good.blocks[0].runs[0].language,QString("te"));
}

void EpubReadingOrderTests::preservesTextContainers()
{
	using namespace EpubReadingOrder;
	Frame root {0, -1, -1, QStringLiteral("First\nSecond\n")};
	EpubExport::TextContainer box; box.key = "root"; box.appearance.backgroundColor = "#336699";
	root.container = box;
	const auto result = extractSingleStory({root}); QVERIFY2(result.ready(), qPrintable(result.detail)); QCOMPARE(result.blocks.size(), 3);
	for (const auto& block : result.blocks) QCOMPARE(block.containers, QVector<EpubExport::TextContainer>{box});
	auto empty = root; empty.rootText.clear(); QVERIFY(extractSingleStory({empty}).ready());
	auto bad = root; bad.container->appearance.leftPadding = -1;
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	Frame continuation {1, 0, -1}; root.nextId = 1; continuation.container = box;
	QCOMPARE(extractSingleStory({root, continuation}).status, Status::UnsupportedContent);
	continuation.container.reset(); QVERIFY(extractSingleStory({root, continuation}).ready());
	Frame table {2, -1, -1, QString(QChar::ObjectReplacementCharacter)}; table.container = box;
	EpubExport::TableData grid; grid.columns = 1; grid.cells = {{{{QStringLiteral("Cell")}}}};
	table.anchoredTables.insert(0, grid);
	const auto promoted = extractSingleStory({table}); QVERIFY(promoted.ready());
	QCOMPARE(promoted.blocks.first().kind, EpubExport::BlockKind::Table); QCOMPARE(promoted.blocks.first().containers.first().key, box.key);
}

void EpubReadingOrderTests::preservesCustomBulletSymbols()
{
	using namespace EpubReadingOrder;
	Frame root {0, -1, -1, QStringLiteral("Parent\nChild\nSibling\nAfter")};
	root.bulletParagraphs = {true, true, true, false};
	root.bulletParagraphLevels = {0, 1, 0, 0};
	root.bulletSymbols = {QStringLiteral("\u25AA"), QStringLiteral("\U0001F539"), QString(), QString()};
	root.paragraphDirections = {EpubExport::TextDirection::Ltr, EpubExport::TextDirection::Rtl,
		EpubExport::TextDirection::Ltr, EpubExport::TextDirection::Ltr};
	const auto result = extractSingleStory({root});
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 4);
	QCOMPARE(result.blocks[0].text, QStringLiteral("Parent"));
	QCOMPARE(result.blocks[0].bulletLabel, QStringLiteral("\u25AA"));
	QCOMPARE(result.blocks[1].bulletLabel, QStringLiteral("\U0001F539"));
	QCOMPARE(result.blocks[1].listLevel, 1);
	QCOMPARE(result.blocks[1].direction, EpubExport::TextDirection::Rtl);
	QVERIFY(result.blocks[2].bulletLabel.isEmpty());
	QVERIFY(result.blocks[3].bulletLabel.isEmpty());
	for (const auto& symbol : {QStringLiteral("**"), QStringLiteral("word"), QStringLiteral("\ue000"),
		QStringLiteral("\u25AA\ufe0f"), QString(QChar(0xd800))})
	{
		auto bad = root;
		bad.bulletSymbols[0] = symbol;
		QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	}
	auto bad = root;
	bad.bulletSymbols.removeLast();
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = root;
	bad.bulletSymbols[3] = QStringLiteral("*");
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = root;
	bad.bulletParagraphs.clear();
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::preservesNativeNoteCalls()
{
	using namespace EpubReadingOrder;
	EpubExport::Note note {QStringLiteral("note-key"), QStringLiteral("(3)"), false, {{QStringLiteral("Live note body 😀")}}};
	note.paragraphs[0].externalLink = QStringLiteral("https://example.com/notes?a=1&b=2");
	note.paragraphs.append({QStringLiteral("Bullet"), EpubExport::TextDirection::Ltr, EpubExport::TextAlignment::Left, {}, {}, 0});
	note.paragraphs.append({QStringLiteral("Nested bullet"), EpubExport::TextDirection::Rtl, EpubExport::TextAlignment::Right, {}, {}, 1});
	note.paragraphs.last().bulletLabel = QStringLiteral("\u25AA");
	note.paragraphs.append({QStringLiteral("Native numbered child"), EpubExport::TextDirection::Ltr, EpubExport::TextAlignment::Left, {}, {}, 1, true, QStringLiteral("IV.2.")});
	Frame first {0, -1, -1, QStringLiteral("Before (3) after"), false, 1};
	first.noteCalls.insert(7, note);
	Frame second {1, -1, -1, QStringLiteral("End [7]"), false, 2};
	second.noteCalls.insert(4, {QStringLiteral("other"), QStringLiteral("[7]"), true, {{QStringLiteral("Endnote body")}}});
	const auto result = extractMixedSavedOrder({first, second}, {});
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.notes.size(), 2);
	QCOMPARE(result.notes[0].paragraphs[0].externalLink, note.paragraphs[0].externalLink);
	QCOMPARE(result.notes[0].paragraphs[1].listLevel, 0);
	QCOMPARE(result.notes[0].paragraphs[2].listLevel, 1);
	QCOMPARE(result.notes[0].paragraphs[2].direction, EpubExport::TextDirection::Rtl);
	QCOMPARE(result.notes[0].paragraphs[2].bulletLabel, QStringLiteral("\u25AA"));
	QVERIFY(result.notes[0].paragraphs[3].ordered);
	QCOMPARE(result.notes[0].paragraphs[3].listLabel, QStringLiteral("IV.2."));
	QCOMPARE(result.blocks[0].runs.size(), 3);
	QCOMPARE(result.blocks[0].runs[1].noteTarget, note.key);
	QVERIFY(result.blocks[0].runs.last().noteTarget.isEmpty());
	QCOMPARE(result.notes[1].endnote, true);
	auto bad = first;
	bad.noteCalls[7].paragraphs[2].bulletLabel = QStringLiteral("**");
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = first;
	bad.noteCalls[7].paragraphs[0].externalLink = QStringLiteral("javascript:alert(1)");
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = first;
	bad.noteCalls[7].paragraphs[1].listLevel = 1;
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = first;
	bad.noteCalls[7].paragraphs[3].listLabel.clear();
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = first;
	bad.noteCalls[7].label = QStringLiteral("mismatch");
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = first;
	bad.noteCalls.insert(8, note);
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = first;
	bad.anchors.insert(8, {QStringLiteral("inside-call")});
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = first;
	bad.characterTargets = QVector<QString>(bad.rootText.size());
	bad.characterTargets[7] = QStringLiteral("nested");
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = first;
	bad.externalLink = QStringLiteral("https://example.com");
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	second.noteCalls[4].key = note.key;
	QCOMPARE(extractMixedSavedOrder({first, second}, {}).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::preservesInternalReferencesAcrossStories()
{
	using namespace EpubReadingOrder;
	Frame source {0, -1, -1, QStringLiteral("See title 😀"), false, 1};
	source.characterTargets = QVector<QString>(source.rootText.size(), QStringLiteral("title"));
	Frame target {1, -1, -1, QStringLiteral("Title\nAfter"), false, 2};
	target.anchors.insert(0, {QStringLiteral("title"), QStringLiteral("alias")});
	target.anchors.insert(5, {QStringLiteral("paragraph-end")});
	target.anchors.insert(target.rootText.size(), {QStringLiteral("story-end")});
	const auto result = extractMixedSavedOrder({source, target}, {});
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 3);
	QCOMPARE(result.blocks[0].runs[0].internalTarget, QStringLiteral("title"));
	QCOMPARE(result.blocks[1].runs[0].anchor, QStringLiteral("title"));
	QCOMPARE(result.blocks[1].runs[1].anchor, QStringLiteral("alias"));
	QCOMPARE(result.blocks[1].runs.last().anchor, QStringLiteral("paragraph-end"));
	QCOMPARE(result.blocks[2].runs.last().anchor, QStringLiteral("story-end"));
	QCOMPARE(extractStories({source, target}, {1, 0}).status, Status::Ready);
	QCOMPARE(extractSingleStory({source}).status, Status::UnsupportedContent);
	auto bad = target;
	bad.anchors[bad.rootText.size()].append(QStringLiteral("title"));
	QCOMPARE(extractMixedSavedOrder({source, bad}, {}).status, Status::UnsupportedContent);
	bad = target;
	bad.anchors.insert(-1, {QStringLiteral("bad")});
	QCOMPARE(extractStories({source, bad}, {0, 1}).status, Status::UnsupportedContent);
	bad = source;
	bad.anchors.insert(bad.rootText.size() - 1, {QStringLiteral("split-emoji")});
	QCOMPARE(extractStories({bad, target}, {0, 1}).status, Status::UnsupportedContent);
	bad = source;
	bad.characterTargets.removeLast();
	QCOMPARE(extractStories({bad, target}, {0, 1}).status, Status::UnsupportedContent);
	bad = source;
	bad.externalLink = QStringLiteral("https://example.com");
	QCOMPARE(extractStories({bad, target}, {0, 1}).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::preservesStandaloneExternalLinks()
{
	using namespace EpubReadingOrder;
	Frame frame {0, -1, -1, QStringLiteral("Heading\n\nLinked body\nChild"), false};
	frame.externalLink = QStringLiteral("https://example.com/?a=1&b=2");
	frame.paragraphStyleNames = {QStringLiteral("Title"), {}, {}, {}};
	frame.bulletParagraphs = {false, false, true, true};
	frame.bulletParagraphLevels = {0, 0, 0, 1};
	const auto result = extractSingleStory({frame}, {{QStringLiteral("Title"), 1}});
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 4);
	for (int i = 0; i < result.blocks.size(); ++i)
		QCOMPARE(result.blocks[i].externalLink, i == 1 ? QString() : frame.externalLink);
	frame.externalLink = QStringLiteral("javascript:alert(1)");
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	frame.externalLink = QStringLiteral("https://example.com");
	frame.paragraphStyleNames.clear();
	frame.nextId = 1;
	QCOMPARE(extractSingleStory({frame, {1, 0, -1, {}, false}}).status, Status::UnsupportedContent);
	frame.externalLink.clear();
	Frame continuation {1, 0, -1, {}, false};
	continuation.externalLink = QStringLiteral("https://example.com");
	QCOMPARE(extractSingleStory({frame, continuation}).status, Status::UnsupportedContent);
	frame.nextId = -1;
	frame.externalLink = continuation.externalLink;
	frame.rootText = QString(QChar::ObjectReplacementCharacter);
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	frame.rootText = QStringLiteral(" \n ");
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::nestsLocalDecimalCounters()
{
	using namespace EpubReadingOrder;
	Frame frame { 0, -1, -1, QStringLiteral("Parent\nChild\nChild two\nNext parent\nNew child"), false };
	frame.orderedParagraphStarts = { 3, 2, 2, 3, 2 };
	frame.bulletParagraphLevels = { 0, 1, 1, 0, 1 };
	const auto result = extractSingleStory({ frame });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 5);
	for (int i = 0; i < 5; ++i)
	{
		QCOMPARE(result.blocks[i].kind, EpubExport::BlockKind::OrderedItem);
		QCOMPARE(result.blocks[i].listLevel, frame.bulletParagraphLevels[i]);
		QCOMPARE(result.blocks[i].startsList, i == 0 || i == 1 || i == 4);
	}
	frame.bulletParagraphLevels[0] = 1;
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.bulletParagraphLevels[0] = 0;
	frame.bulletParagraphLevels[2] = EpubExport::maxListDepth;
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.bulletParagraphLevels[2] = 1;
	frame.orderedParagraphStyles = QVector<EpubExport::OrderedStyle>(5, EpubExport::OrderedStyle::Decimal);
	frame.orderedParagraphStarts[2] = 5;
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.orderedParagraphStarts[2] = 2;
	frame.orderedParagraphStarts[3] = 5;
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.orderedParagraphStarts = { std::numeric_limits<int>::max(), 2, 2, std::numeric_limits<int>::max(), 2 };
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.orderedParagraphStarts = { 3, std::numeric_limits<int>::max(), std::numeric_limits<int>::max(), 3, 2 };
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	// A child cannot borrow a parent from another independently ranked story.
	frame.rootText = QStringLiteral("Child");
	frame.bulletParagraphLevels = { 1 };
	frame.orderedParagraphStarts = { 1 };
	frame.orderedParagraphStyles.clear();
	QCOMPARE(extractStories({ { 5, -1, -1, QStringLiteral("Parent"), false }, frame }, {5, 0}).status,
		Status::UnsupportedContent);
}

void EpubReadingOrderTests::nestsMixedLocalCounters()
{
	using namespace EpubReadingOrder;
	using EpubExport::OrderedStyle;
	const OrderedStyle formats[] = { OrderedStyle::Decimal, OrderedStyle::LowerRoman,
		OrderedStyle::UpperRoman, OrderedStyle::LowerAlpha, OrderedStyle::UpperAlpha };
	Frame frame { 0, -1, -1, QStringLiteral("Parent\nChild\nChild two\nNext parent\nNew child"), false };
	frame.orderedParagraphStarts = { 3, 2, 2, 3, 2 };
	frame.bulletParagraphLevels = { 0, 1, 1, 0, 1 };
	for (auto parent : formats)
		for (auto child : formats)
		{
			frame.orderedParagraphStyles = { parent, child, child, parent, child };
			const auto result = extractSingleStory({ frame });
			QVERIFY2(result.ready(), qPrintable(result.detail));
			for (int i = 0; i < 5; ++i)
			{
				QCOMPARE(result.blocks[i].orderedStyle, frame.orderedParagraphStyles[i]);
				QCOMPARE(result.blocks[i].startsList, i == 0 || i == 1 || i == 4 || (i == 3 && parent != child));
			}
		}
	// Changing format within a child list restarts that depth, not the parent.
	frame.orderedParagraphStyles = { OrderedStyle::UpperRoman, OrderedStyle::LowerAlpha,
		OrderedStyle::Decimal, OrderedStyle::UpperRoman, OrderedStyle::Decimal };
	const auto changed = extractSingleStory({ frame });
	QVERIFY(changed.ready());
	QVERIFY(changed.blocks[2].startsList);
	QVERIFY(changed.blocks[3].startsList);
	frame.orderedParagraphStyles = QVector<OrderedStyle>(5, OrderedStyle::UpperAlpha);
	frame.orderedParagraphStarts = { 26, 25, 25, 26, 25 };
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent); // parent AA blocked
	frame.orderedParagraphStyles[1] = frame.orderedParagraphStyles[2] = OrderedStyle::LowerRoman;
	QVERIFY(extractSingleStory({ frame }).ready()); // parent resets to Z after Roman children
	frame.orderedParagraphStarts[1] = frame.orderedParagraphStarts[2] = 3999;
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent); // child overflow
}

void EpubReadingOrderTests::preservesInlineImagesInMixedOrder()
{
	using namespace EpubReadingOrder;
	using EpubExport::ImageAsset;
	using EpubExport::InlineKind;
	const QString token(QChar::ObjectReplacementCharacter);
	const ImageAsset asset { QByteArray("pixels"), "image/png" };
	Frame first { 0, -1, 1, "A" + token + "B\n" + token + "C", false, 1 };
	first.inlineImages.insert(1, { asset, "Picture & తెలుగు", false, 35 });
	first.inlineImages[1].altLanguage = "te";
	first.inlineImages[1].asset.displayWidth = 19.5;
	first.inlineImages.insert(4, { asset, {}, true, 0 });
	first.characterStyleNames = QVector<QString>(first.rootText.size(), "Bold");
	Frame continuation { 1, 0, -1, {}, false };
	Frame last = first;
	last.id = 2;
	last.nextId = -1;
	last.savedOrder = 3;
	Image between { 0, 2, "Between", asset };
	between.altLanguage = "en-US";
	const auto result = extractMixedSavedOrder({ first, continuation, last }, { between }, {}, { { "Bold", InlineKind::Strong } });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.images.size(), 5);
	QCOMPARE(result.images[0].displayWidth, 19.5);
	QCOMPARE(result.images[3].displayWidth, 19.5);
	QCOMPARE(result.blocks.size(), 5);
	QCOMPARE(result.blocks[0].runs.size(), 3);
	QCOMPARE(result.blocks[0].runs[1].imageIndex, 0);
	QCOMPARE(result.blocks[0].runs[1].imageAlt, QString("Picture & తెలుగు"));
	QCOMPARE(result.blocks[0].runs[1].imageAltLanguage, QString("te"));
	QCOMPARE(result.blocks[2].imageAltLanguage, QString("en-US"));
	QCOMPARE(result.blocks[0].runs[1].kind, InlineKind::Strong);
	QCOMPARE(result.blocks[0].runs[1].imageWidthPercent, 35);
	QCOMPARE(result.blocks[0].runs[2].text, QString("B"));
	QVERIFY(result.blocks[1].runs[0].decorative);
	QCOMPARE(result.blocks[1].runs[0].imageIndex, 1);
	QCOMPARE(result.blocks[2].imageIndex, 2);
	QCOMPARE(result.blocks[3].runs[1].imageIndex, 3);
	QCOMPARE(result.blocks[4].runs[0].imageIndex, 4);
	first.characterStyleNames.clear();
	QCOMPARE(extractSingleStory({first, continuation}).images.size(), 2);
	for(double invalid : {-1.0, 0.000001, 8192.1, std::numeric_limits<double>::infinity(), std::numeric_limits<double>::quiet_NaN()})
	{
		first.inlineImages[1].asset.displayWidth = invalid;
		QVERIFY(!extractSingleStory({first, continuation}).ready());
	}
	first.inlineImages[1].asset.displayWidth = 19.5;
	first.inlineImages[1].altLanguage = "te_IN";
	QVERIFY(!extractSingleStory({first, continuation}).ready());
	first.inlineImages[1].altLanguage = "te";
	between.altLanguage = "en-a";
	QVERIFY(!extractMixedSavedOrder({first, continuation, last}, {between}).ready());
	first.inlineImages.remove(1);
	QCOMPARE(extractSingleStory({first, continuation}).status, Status::UnsupportedContent);
	first.inlineImages.insert(1, { asset, "", false });
	QVERIFY(extractSingleStory({first, continuation}).ready());
	QVERIFY(!extractSingleStory({first, continuation}).blocks[0].runs[1].decorative);
	first.inlineImages[1].altText = "Image";
	first.inlineImages[1].widthPercent = 101;
	QCOMPARE(extractSingleStory({first, continuation}).status, Status::UnsupportedContent);
	first.inlineImages[1].widthPercent = 0;
	first.inlineImages.insert(0, { asset, "Stray" });
	QCOMPARE(extractSingleStory({first, continuation}).status, Status::UnsupportedContent);
	first.inlineImages.remove(0);
	continuation.inlineImages = first.inlineImages;
	QCOMPARE(extractSingleStory({first, continuation}).status, Status::UnsupportedContent);
	Frame heading { 9, -1, -1, token, false };
	heading.paragraphStyleNames = { "Title" };
	heading.inlineImages.insert(0, { asset, {}, true });
	QCOMPARE(extractSingleStory({heading}, {{"Title", 1}}).status, Status::UnsupportedContent);
	heading.inlineImages[0] = { asset, "Illustrated title" };
	QVERIFY(extractSingleStory({heading}, {{"Title", 1}}).ready());
}

void EpubReadingOrderTests::promotesIsolatedAboveLineImages()
{
	using namespace EpubReadingOrder;
	using EpubExport::BlockKind;
	using EpubExport::TextAlignment;
	using EpubExport::TextDirection;
	const QString token(QChar::ObjectReplacementCharacter);
	const EpubExport::ImageAsset asset { QByteArray("pixels"), "image/png" };
	Frame frame { 0, -1, -1, "Before\n" + token + "\nAfter" + token, false, 2 };
	InlineImage image { asset, "Alt", false, 50, "Caption & తెలుగు", TextAlignment::Center, 125, true };
	image.altLanguage = "te-IN";
	frame.inlineImages.insert(7, image);
	frame.inlineImages.insert(14, { asset, "Later inline" });
	frame.characterStyleNames = QVector<QString>(frame.rootText.size());
	frame.paragraphDirections = { TextDirection::Ltr, TextDirection::Rtl, TextDirection::Ltr };
	frame.paragraphAlignments = { TextAlignment::Left, TextAlignment::Center, TextAlignment::Left };
	const auto result = extractMixedSavedOrder({frame}, { { 0, 1, "First", asset } });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.images.size(), 3);
	QCOMPARE(result.blocks.size(), 4);
	QCOMPARE(result.blocks[2].kind, BlockKind::Image);
	QCOMPARE(result.blocks[2].imageIndex, 1);
	QCOMPARE(result.blocks[2].caption, image.caption);
	QCOMPARE(result.blocks[2].imageAltLanguage, QString("te-IN"));
	QCOMPARE(result.blocks[2].captionAlignment, TextAlignment::Center);
	QCOMPARE(result.blocks[2].captionSizePercent, 125);
	QCOMPARE(result.blocks[2].direction, TextDirection::Rtl);
	QCOMPARE(result.blocks[2].alignment, TextAlignment::Center);
	QCOMPARE(result.blocks[3].runs.last().imageIndex, 2);
	QCOMPARE(result.blocks[3].runs.last().imageAlt, QString("Later inline"));
	frame.rootText = token;
	frame.inlineImages.clear();
	frame.inlineImages.insert(0, image);
	frame.paragraphDirections.clear();
	frame.paragraphAlignments.clear();
	frame.characterStyleNames.clear();
	frame.paragraphStyleNames = { "Heading" };
	const auto headingImage = extractSingleStory({frame}, {{"Heading", 1}});
	QVERIFY(headingImage.ready()); QCOMPARE(headingImage.blocks.size(), 1);
	QCOMPARE(headingImage.blocks[0].kind, BlockKind::Heading); QVERIFY(headingImage.blocks[0].runs[0].headingImageBlock);
	frame.paragraphStyleNames.clear();
	frame.orderedParagraphStarts = { 1 };
	const auto listImage=extractSingleStory({frame});QVERIFY(listImage.ready());
	QCOMPARE(listImage.blocks[0].kind,EpubExport::BlockKind::Image);
	QCOMPARE(listImage.blocks[0].containers.last().role,EpubExport::ContainerRole::ListItem);
	frame.orderedParagraphStarts.clear();
	frame.paragraphMetrics = { {1, 0, 0, 0, 0} };
	QVERIFY(extractSingleStory({frame}).ready());
	frame.paragraphMetrics.clear();
	frame.rootText += "Text";
	QVERIFY(extractSingleStory({frame}).ready());
	frame.rootText = token;
	frame.inlineImages[0] = { asset, {}, true, 0, {}, TextAlignment::Left, 0, true };
	const auto decorative = extractSingleStory({frame});
	QVERIFY(decorative.ready());
	QVERIFY(decorative.blocks[0].decorative);
	frame.inlineImages[0].caption = "Forbidden";
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	frame.inlineImages[0] = image;
	frame.inlineImages[0].captionSizePercent = 201;
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::preservesIsolatedAnchoredTables()
{
	using namespace EpubReadingOrder;
	const QString token(QChar::ObjectReplacementCharacter);
	EpubExport::TableData table;
	table.columns = 2;
	table.headerRows = 1;
	table.caption = "Data & తెలుగు";
	for (const auto& text : {"Head", "Value", "Row", "42"})
	{
		EpubExport::TableCell cell;
		cell.paragraphs.append({text});
		table.cells.append(cell);
	}
	Frame frame { 0, -1, -1, "Before\n" + token + "\nAfter" + token, false };
	frame.anchoredTables.insert(7, table);
	frame.anchoredTables[7].cells[2].paragraphs[0].runs = { {EpubExport::InlineKind::Strong, "Row"} };
	frame.anchoredTables[7].cells[2].paragraphs[0].metrics = {18, 7, -4, 6, 3};
	frame.inlineImages.insert(14, { {QByteArray("pixels"), "image/png"}, "Later" });
	frame.characterStyleNames = QVector<QString>(frame.rootText.size());
	const auto result = extractSingleStory({frame});
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 3);
	QCOMPARE(result.blocks[1].kind, EpubExport::BlockKind::Table);
	QCOMPARE(result.blocks[1].table.cells.size(), 4);
	QCOMPARE(result.blocks[1].table.caption, table.caption);
	QCOMPARE(result.blocks[1].table.cells[2].paragraphs[0].runs[0].kind, EpubExport::InlineKind::Strong);
	QCOMPARE(result.blocks[1].table.cells[2].paragraphs[0].metrics.firstLineIndent, -4.0);
	frame.anchoredTables[7].cells[2].paragraphs[0].metrics.spaceAfter = 10001;
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	frame.anchoredTables[7].cells[2].paragraphs[0].metrics.spaceAfter = 3;
	QCOMPARE(result.blocks[2].runs.last().imageIndex, 0);
	frame.anchoredTables[7].cells.removeLast();
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	frame.anchoredTables[7] = table;
	frame.inlineImages.insert(7, { {QByteArray("pixels"), "image/png"}, "Conflicting" });
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	frame.inlineImages.clear();
	frame.rootText = token;
	frame.characterStyleNames.clear();
	frame.anchoredTables.clear();
	frame.anchoredTables.insert(0, table);
	QVERIFY(extractSingleStory({frame}).ready());
	frame.rootText += "Prose";
	QVERIFY(extractSingleStory({frame}).ready());
	frame.rootText = token;
	frame.orderedParagraphStarts = {1};
	const auto listTable=extractSingleStory({frame});QVERIFY(listTable.ready());
	QCOMPARE(listTable.blocks[0].kind,EpubExport::BlockKind::Table);
	QCOMPARE(listTable.blocks[0].containers.last().role,EpubExport::ContainerRole::ListItem);
	frame.orderedParagraphStarts.clear();
	frame.paragraphStyleNames = {"Heading"};
	QCOMPARE(extractSingleStory({frame}, {{"Heading", 1}}).status, Status::UnsupportedContent);
	frame.paragraphStyleNames.clear();
	frame.anchoredTables[0].cells[2].columnSpan = 2;
	frame.anchoredTables[0].cells[3] = { {}, 0, 0 };
	const auto merged = extractSingleStory({frame});
	QVERIFY(merged.ready());
	QCOMPARE(merged.blocks[0].table.cells[2].columnSpan, 2);
	QCOMPARE(merged.blocks[0].table.cells[3].rowSpan, 0);
	frame.anchoredTables[0].cells[3].paragraphs.append({"Must not disappear"});
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	frame.anchoredTables[0] = table;
	frame.anchoredTables[0].cells[0].columnSpan = 2;
	frame.anchoredTables[0].cells[1] = { {}, 0, 0 };
	const auto mergedHeader = extractSingleStory({frame});
	QVERIFY(mergedHeader.ready());
	QCOMPARE(mergedHeader.blocks[0].table.cells[0].columnSpan, 2);
	frame.anchoredTables[0].cells[0].paragraphs[0].text = QStringLiteral("   ");
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	frame.anchoredTables[0] = table;
	frame.anchoredTables[0].headerRows = 2;
	QVERIFY(extractSingleStory({frame}).ready());
	frame.anchoredTables[0].headerRows = 3;
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	frame.anchoredTables[0] = table;
	frame.anchoredTables[0].headerColumns = 1;
	frame.anchoredTables[0].rtl = true;
	const auto rowHeaders = extractSingleStory({frame});
	QVERIFY(rowHeaders.ready());
	QCOMPARE(rowHeaders.blocks[0].table.headerColumns, 1);
	QVERIFY(rowHeaders.blocks[0].table.rtl);
	for (int invalid : {-1, 3}) {
		frame.anchoredTables[0].headerColumns = invalid;
		QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	}
	frame.anchoredTables[0].headerColumns = 1;
	frame.anchoredTables[0].cells[2].columnSpan = 2;
	frame.anchoredTables[0].cells[3] = {{}, 0, 0};
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::preservesAndValidatesTableAppearance()
{
	using namespace EpubReadingOrder;
	using namespace EpubExport;
	Frame frame; frame.id = 0; frame.rootText = QString(QChar::ObjectReplacementCharacter);
	TableData table; table.columns = 2; table.headerRows = 1; table.rtl = true; table.backgroundColor = "#123456";
	table.cells = {{{{"Header"}}, 1, 2, TableCellAppearance {"#abcdef", 1, 2, 3, 4, 1}}, {{}, 0, 0}};
	frame.anchoredTables.insert(0, table);
	auto result = extractSingleStory({frame}); QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks[0].table.backgroundColor, table.backgroundColor);
	QCOMPARE(result.blocks[0].table.cells[0].appearance->leftPadding, 4.0);
	QCOMPARE(result.blocks[0].table.cells[0].appearance->verticalAlignment, 1);
	QVERIFY(!result.blocks[0].table.cells[1].appearance);
	frame.anchoredTables[0].cells[1].appearance = TableCellAppearance();
	QCOMPARE(extractSingleStory({frame}).status, EpubReadingOrder::Status::UnsupportedContent);
	frame.anchoredTables[0] = table;
	frame.anchoredTables[0].cells[0].appearance->topPadding = std::numeric_limits<double>::quiet_NaN();
	QCOMPARE(extractSingleStory({frame}).status, EpubReadingOrder::Status::UnsupportedContent);
	frame.anchoredTables.clear();
	Block block {BlockKind::Table}; block.table = table;
	frame.anchoredGroups.insert(0, {{block}, {}, {}});
	result = extractSingleStory({frame}); QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks[0].table.cells[0].appearance->backgroundColor, QStringLiteral("#abcdef"));
	frame.anchoredGroups[0].blocks[0].table.backgroundColor = "url(external)";
	QCOMPARE(extractSingleStory({frame}).status, EpubReadingOrder::Status::UnsupportedContent);
	QCOMPARE(table.cells[0].appearance->topPadding, 1.0); // Original input still intact.
}

void EpubReadingOrderTests::preservesResolvedTableBorders()
{
	using namespace EpubReadingOrder;
	using namespace EpubExport;
	Frame frame; frame.id = 0; frame.rootText = QString(QChar::ObjectReplacementCharacter);
	TableData table; table.columns = 2;
	table.cells = {{{{"One"}}, 1, 1, TableCellAppearance()}, {{{"Two"}}, 1, 1, TableCellAppearance()}};
	for (auto& cell : table.cells) cell.appearance->borders = TableEdges();
	const TableEdge seam {2.5, TableEdgeStyle::Dashed, "#123456"};
	for (bool rtl : {false, true})
	{
		table.rtl = rtl;
		for (auto& cell : table.cells) cell.appearance->borders = TableEdges();
		(rtl ? table.cells[0].appearance->borders->left : table.cells[0].appearance->borders->right) = seam;
		(rtl ? table.cells[1].appearance->borders->right : table.cells[1].appearance->borders->left) = seam;
		frame.anchoredTables = {{0, table}};
		auto result = extractSingleStory({frame}); QVERIFY2(result.ready(), qPrintable(result.detail));
		QVERIFY(result.blocks[0].table.cells[0].appearance->borders->top == TableEdge());
		QVERIFY((rtl ? result.blocks[0].table.cells[0].appearance->borders->left : result.blocks[0].table.cells[0].appearance->borders->right) == seam);
		frame.anchoredTables.clear(); Block block {BlockKind::Table}; block.table = table;
		frame.anchoredGroups = {{0, {{block}, {}, {}}}};
		QVERIFY(extractSingleStory({frame}).ready());
		frame.anchoredGroups[0].blocks[0].table.cells[1].appearance->borders.reset();
		QCOMPARE(extractSingleStory({frame}).status, EpubReadingOrder::Status::UnsupportedContent);
		frame.anchoredGroups.clear();
		const int side = rtl ? 3 : 1;
		table.borderArtwork = {{0,side,{{2.5,"#123456",{10,5,2.5,5}},{1,"#ffffff",{}}}}};
		const TableEdge reservation{2.5,TableEdgeStyle::Solid,"#000000"};
		(rtl ? table.cells[0].appearance->borders->left : table.cells[0].appearance->borders->right) = reservation;
		(rtl ? table.cells[1].appearance->borders->right : table.cells[1].appearance->borders->left) = reservation;
		frame.anchoredTables = {{0,table}}; auto vector = extractSingleStory({frame}); QVERIFY(vector.ready());
		QCOMPARE(vector.blocks[0].table.borderArtwork[0].strokes,table.borderArtwork[0].strokes);
		frame.anchoredTables.clear(); block.table = table; frame.anchoredGroups = {{0,{{block},{},{}}}};
		QVERIFY(extractSingleStory({frame}).ready());
		frame.anchoredGroups[0].blocks[0].table.borderArtwork.append({1,rtl?1:3,table.borderArtwork[0].strokes});
		QCOMPARE(extractSingleStory({frame}).status,EpubReadingOrder::Status::UnsupportedContent);
		table.gridBorders = true;
		table.borderArtwork[0].span = 1;
		frame.anchoredGroups.clear(); frame.anchoredTables = {{0,table}};
		auto segmented = extractSingleStory({frame}); QVERIFY(segmented.ready());
		QVERIFY(segmented.blocks[0].table.gridBorders);
		QCOMPARE(segmented.blocks[0].table.borderArtwork[0].span,1);
		frame.anchoredTables.clear(); block.table = table; frame.anchoredGroups = {{0,{{block},{},{}}}};
		QVERIFY(extractSingleStory({frame}).ready());
		frame.anchoredGroups[0].blocks[0].table.gridBorders = false;
		QCOMPARE(extractSingleStory({frame}).status,EpubReadingOrder::Status::UnsupportedContent);
		table.gridBorders = false;
		frame.anchoredGroups.clear(); table.borderArtwork.clear();
	}
}

void EpubReadingOrderTests::preservesDropCaps()
{
	using namespace EpubReadingOrder;
	Frame root; root.id = 0; root.rootText = QString::fromUtf8("క్షి\nالعربية\n"); root.paragraphDropCaps = {{3, 1.5}, {2, 0}, {}};
	auto result = extractSingleStory({root}); QVERIFY(result.ready()); QCOMPARE(result.blocks[0].dropCap.lines, 3);
	QCOMPARE(result.blocks[0].dropCap.gap, 1.5); QVERIFY(!result.blocks[2].dropCap.enabled());
	auto bad = root; bad.paragraphDropCaps.removeLast(); QVERIFY(!extractSingleStory({bad}).ready());
	bad = root; bad.paragraphDropCaps[0] = {1, 0}; QVERIFY(!extractSingleStory({bad}).ready());
	bad = root; bad.bulletParagraphs = {true, false, false}; QVERIFY(!extractSingleStory({bad}).ready());
	Frame outer; outer.id = 1; outer.rootText = QString(QChar::ObjectReplacementCharacter); outer.anchoredGroups.insert(0, {result.blocks, {}, {}});
	QCOMPARE(extractSingleStory({outer}).blocks[0].dropCap.lines, 3);
	outer.paragraphDropCaps = {{2, 0}}; QVERIFY(!extractSingleStory({outer}).ready());
	Frame continuation; continuation.id = 2; continuation.previousId = 0; continuation.paragraphDropCaps = {{3, 0}};
	root.nextId = 2; QVERIFY(!extractSingleStory({root, continuation}).ready());
	InlineImage image; image.asset={"pixels","image/png"}; image.altText="Inline picture";
	for (const QString& prefix : {QString::fromUtf8("క్షి "),QString::fromUtf8("E\u0301 "),QString::fromUtf8("العربية "),QString::fromUtf8("𐐀 ")}) {
		Frame mixed; mixed.id=3; mixed.rootText=prefix+QString(QChar::ObjectReplacementCharacter)+" tail";
		mixed.paragraphDropCaps={{3,2}}; mixed.inlineImages.insert(prefix.size(),image);
		auto output=extractSingleStory({mixed}); QVERIFY2(output.ready(),qPrintable(output.detail));
		QCOMPARE(output.blocks.size(),1); QCOMPARE(output.blocks[0].text,mixed.rootText);
		QCOMPARE(output.blocks[0].dropCap.lines,3); QCOMPARE(output.blocks[0].runs[1].imageIndex,0);
		Frame container; container.id=4; container.rootText=QString(QChar::ObjectReplacementCharacter);
		container.anchoredGroups.insert(0,{output.blocks,output.images,{}});
		QVERIFY(extractSingleStory({container}).ready());
		auto promoted=mixed; promoted.inlineImages[prefix.size()].aboveLine=true;
		auto split=extractSingleStory({promoted}); QVERIFY2(split.ready(),qPrintable(split.detail)); QCOMPARE(split.blocks.size(),3);
		QCOMPARE(split.blocks[0].text,prefix); QCOMPARE(split.blocks[0].dropCap.lines,3);
		QCOMPARE(split.blocks[1].kind,EpubExport::BlockKind::Image); QVERIFY(!split.blocks[1].dropCap.enabled());
		QCOMPARE(split.blocks[2].text,QString(" tail")); QVERIFY(!split.blocks[2].dropCap.enabled());
		auto missing=mixed; missing.inlineImages.clear(); QVERIFY(!extractSingleStory({missing}).ready());
	}
	for (const QString& prefix : {QString(),QString(" \t"),QString(QChar(0x201c)),QString(QChar(0x200d))}) {
		Frame leading; leading.id=5; leading.rootText=prefix+QString(QChar::ObjectReplacementCharacter)+" body";
		leading.paragraphDropCaps={{3,0}}; leading.inlineImages.insert(prefix.size(),image);
		QVERIFY(!extractSingleStory({leading}).ready());
	}
	for (int kind=0;kind<3;++kind) {
		Frame flow;flow.id=6;flow.rootText="Opening "+QString(QChar::ObjectReplacementCharacter)+" middle "+QString(QChar::ObjectReplacementCharacter)+" ending";
		flow.paragraphDropCaps={{3,2}};flow.paragraphMetrics={{18,7,-4,6,3}};flow.paragraphBackgrounds={"#abcdef"};
		flow.paragraphDropCaps[0].appearance.family="Initial face";
		flow.paragraphDropCaps[0].appearance.color="#a02040";
		flow.paragraphDropCaps[0].hangLimit=18;flow.paragraphDropCaps[0].hangAdvance=.75;
		flow.paragraphDropCaps[0].preserveCluster=true;flow.paragraphDropCaps[0].language="en";
		EpubExport::TableData table;table.columns=1;table.cells={{{{"Cell text"}}}};
		for(int offset:{8,17}) {
			if(kind==0){auto im=image;im.aboveLine=true;flow.inlineImages.insert(offset,im);}
			else if(kind==1)flow.anchoredTables.insert(offset,table);
			else {EpubExport::Block text;text.text="Group text";flow.anchoredGroups.insert(offset,{{text},{},{}});}
		}
		const auto split=extractSingleStory({flow});QVERIFY2(split.ready(),qPrintable(split.detail));QCOMPARE(split.blocks.size(),5);
		QCOMPARE(split.blocks[0].dropCap.lines,3);QVERIFY(split.blocks[0].anchorFragment);QCOMPARE(split.blocks[0].metrics.firstLineIndent,-4.0);
		QVERIFY(split.blocks[0].dropCap.appearance==flow.paragraphDropCaps[0].appearance);
		QCOMPARE(split.blocks[0].dropCap.hangLimit,18.0);QCOMPARE(split.blocks[0].dropCap.hangAdvance,.75);
		QVERIFY(split.blocks[0].dropCap.preserveCluster);QCOMPARE(split.blocks[0].dropCap.language,QString("en"));
		for(int i=1;i<split.blocks.size();++i) { QVERIFY(!split.blocks[i].dropCap.enabled()); QVERIFY(split.blocks[i].dropCap.appearance.isEmpty());QCOMPARE(split.blocks[i].dropCap.hangLimit,0.0);QCOMPARE(split.blocks[i].dropCap.hangAdvance,0.0); }
		Frame grouped; grouped.id=9; grouped.rootText=QString(QChar::ObjectReplacementCharacter);
		grouped.anchoredGroups.insert(0,{split.blocks,split.images,{}});
		const auto nested=extractSingleStory({grouped}); QVERIFY(nested.ready());
		QVERIFY(nested.blocks[0].dropCap.appearance==flow.paragraphDropCaps[0].appearance);
		QCOMPARE(split.blocks[0].text,QString("Opening "));QCOMPARE(split.blocks[2].text,QString(" middle "));QCOMPARE(split.blocks[4].text,QString(" ending"));
		QCOMPARE(split.blocks[0].containers.size(),1);QCOMPARE(split.blocks[4].containers[0].key,split.blocks[0].containers[0].key);
	}
	const auto text=QStringLiteral("క్షి ending");EpubExport::DropCap cap{3,2.5};cap.preserveCluster=true;cap.language="te";cap.appearance.family="Initial face";
	QVector<EpubExport::InlineRun> runs{{EpubExport::InlineKind::Plain,text.left(1)},{EpubExport::InlineKind::Plain,text.mid(1)}};
	runs[0].appearance.family="Initial face";runs[0].appearance.size=36;runs[1].appearance.family="Body face";runs[1].appearance.size=12;runs[1].language="te";
	QVector<EpubExport::InlineRun> normalized;QVERIFY(EpubExport::normalizeInitialRuns(text,runs,cap,&normalized));QCOMPARE(normalized.size(),2);
	QCOMPARE(normalized[0].text,QStringLiteral("క్షి"));QCOMPARE(normalized[0].appearance.size,0.0);QCOMPARE(normalized[0].language,QString("te"));QCOMPARE(normalized[1].text,QString(" ending"));QCOMPARE(normalized[1].appearance.size,12.0);QCOMPARE(runs[0].appearance.size,36.0);QCOMPARE(runs[0].text,text.left(1));
	runs[1].kind=EpubExport::InlineKind::Emphasis;QVERIFY(!EpubExport::normalizeInitialRuns(text,runs,cap,&normalized));QCOMPARE(normalized[0].text,QStringLiteral("క్షి"));
}

void EpubReadingOrderTests::preservesAboveLineHeadingImages_data()
{
	QTest::addColumn<int>("level"); QTest::addColumn<int>("placement"); QTest::addColumn<bool>("rtl");
	for (int level = 1; level <= 6; ++level) for (int placement = 0; placement < 4; ++placement) for (bool rtl : {false,true})
		QTest::newRow(qPrintable(QString("h%1-place%2-rtl%3").arg(level).arg(placement).arg(rtl))) << level << placement << rtl;
}

void EpubReadingOrderTests::preservesAboveLineHeadingImages()
{
	using namespace EpubReadingOrder; using namespace EpubExport;
	QFETCH(int,level); QFETCH(int,placement); QFETCH(bool,rtl);
	const QString token(QChar::ObjectReplacementCharacter);
	Frame frame; frame.id = 0;
	frame.rootText = placement == 0 ? token + "Opening end" : placement == 1 ? "Opening " + token + "end" :
		placement == 2 ? "Opening end" + token : "Opening " + token + "middle" + token + "end";
	frame.paragraphStyleNames = {"Heading"}; frame.paragraphDirections = {rtl ? TextDirection::Rtl : TextDirection::Ltr};
	frame.paragraphBackgrounds = {"#abcdef"}; frame.paragraphMetrics = {{12,6,-2,7,3}}; frame.paragraphBaseFontSizes = {12};
	for (int offset = 0; offset < frame.rootText.size(); ++offset) if (frame.rootText[offset] == QChar::ObjectReplacementCharacter) {
		InlineImage image {{"pixels","image/png"},"Meaningful picture",false,35,"Caption",TextAlignment::Right,80,true,"te"};
		frame.inlineImages.insert(offset,image);
	}
	frame.anchors.insert(0,{"heading-start"}); frame.anchors.insert(frame.rootText.size(),{"heading-end"});
	const auto result = extractSingleStory({frame},{{"Heading",level}}); QVERIFY2(result.ready(),qPrintable(result.detail));
	QCOMPARE(result.blocks.size(),1); const auto& heading = result.blocks[0];
	QCOMPARE(heading.kind,BlockKind::Heading); QCOMPARE(heading.headingLevel,level); QCOMPARE(heading.text,frame.rootText);
	QCOMPARE(heading.backgroundColor,QString("#abcdef")); QCOMPARE(heading.metrics.leftIndent,12.0); QCOMPARE(heading.metrics.rightIndent,6.0);
	QCOMPARE(heading.metrics.firstLineIndent,-2.0); QCOMPARE(heading.metrics.spaceBefore,7.0); QCOMPARE(heading.metrics.spaceAfter,3.0); QCOMPARE(heading.baseFontSize,12.0);
	QVERIFY(heading.containers.isEmpty()); QVERIFY(!heading.anchorFragment); QVERIFY(validInternalLinks(result.blocks));
	int images=0,anchors=0; QString text;
	for (const auto& run : heading.runs) {
		text += run.text; if (!run.anchor.isEmpty()) ++anchors;
		if (run.imageIndex >= 0) { ++images; QVERIFY(run.headingImageBlock); QCOMPARE(run.caption,QString("Caption")); QCOMPARE(run.imageAltLanguage,QString("te")); }
	}
	QCOMPARE(text,frame.rootText); QCOMPARE(anchors,2); QCOMPARE(images,placement == 3 ? 2 : 1);
	Frame outer; outer.id = 1; outer.rootText = token; outer.anchoredGroups.insert(0,{result.blocks,result.images,{}});
	QVERIFY(extractSingleStory({outer}).ready());
	auto invalid = outer; invalid.anchoredGroups[0].blocks[0].baseFontSize = std::numeric_limits<double>::quiet_NaN();
	QVERIFY(!extractSingleStory({invalid}).ready());
	invalid = outer; invalid.anchoredGroups[0].blocks[0].kind = BlockKind::Paragraph;
	QVERIFY(!extractSingleStory({invalid}).ready());
	frame.paragraphDropCaps = {{2,2.5}};
	QCOMPARE(extractSingleStory({frame},{{"Heading",level}}).ready(),placement != 0);
	frame.paragraphDropCaps.clear(); frame.characterStyleNames = QVector<QString>(frame.rootText.size());
	frame.characterStyleNames[frame.rootText.indexOf(token)] = "Strong";
	QVERIFY(!extractSingleStory({frame},{{"Heading",level}},{{"Strong",InlineKind::Strong}}).ready());
}

void EpubReadingOrderTests::preservesHeadingBlocks_data()
{
	QTest::addColumn<int>("level");QTest::addColumn<int>("placement");QTest::addColumn<bool>("rtl");QTest::addColumn<bool>("group");QTest::addColumn<bool>("appearance");
	for(int level=1;level<=6;++level)for(int placement=0;placement<4;++placement)for(bool rtl:{false,true})for(bool group:{false,true})for(bool appearance:{false,true})
		QTest::newRow(qPrintable(QString("h%1-place%2-rtl%3-group%4-appearance%5").arg(level).arg(placement).arg(rtl).arg(group).arg(appearance)))<<level<<placement<<rtl<<group<<appearance;
}
void EpubReadingOrderTests::preservesHeadingBlocks()
{
	using namespace EpubReadingOrder;using namespace EpubExport;
	QFETCH(int,level);QFETCH(int,placement);QFETCH(bool,rtl);QFETCH(bool,group);QFETCH(bool,appearance);
	const QString token(QChar::ObjectReplacementCharacter);
	Frame frame;frame.id=7;frame.scopeKey="host";
	frame.rootText=placement==0?token+"Title తెలుగు":placement==1?"Title "+token+"العربية":placement==2?"Title తెలుగు"+token:"Title "+token+"middle "+token+"end";
	frame.paragraphStyleNames={"Heading"};frame.paragraphDirections={rtl?TextDirection::Rtl:TextDirection::Ltr};
	if(appearance){frame.paragraphBackgrounds={"#abcdef"};frame.paragraphMetrics={{12,6,-2,7,3}};frame.paragraphBaseFontSizes={12};}
	TableData table;table.columns=1;table.cells={{{{"Semantic cell"}}}};
	for(int n=0;n<frame.rootText.size();++n)if(frame.rootText[n]==QChar::ObjectReplacementCharacter){
		if(group)frame.anchoredGroups.insert(n,{{{BlockKind::Paragraph,"Group words"},{BlockKind::Table,QString(),0}}, {}, {}});
		else frame.anchoredTables.insert(n,table);
		if(group)frame.anchoredGroups[n].blocks[1].table=table;
	}
	frame.anchors.insert(0,{"host-start"});frame.anchors.insert(frame.rootText.size(),{"host-end"});
	const auto source=frame.rootText;const auto result=extractSingleStory({frame},{{"Heading",level}});QVERIFY2(result.ready(),qPrintable(result.detail));QCOMPARE(frame.rootText,source);
	QVERIFY(validTextContainers(result.blocks));QVERIFY(validInternalLinks(result.blocks));
	int headings=0,tables=0,continuations=0;QString text,title;QString owner;
	for(const auto& b:result.blocks){
		if(b.kind==BlockKind::Heading){++headings;owner=b.headingOwner;QCOMPARE(b.headingLevel,level);QVERIFY(!owner.isEmpty());}
		if(b.kind==BlockKind::Table){++tables;QCOMPARE(b.headingLevel,0);QVERIFY(validTable(b.table));}
		if(b.headingContinuationLevel){++continuations;QCOMPARE(b.kind,BlockKind::Paragraph);QCOMPARE(b.headingContinuationLevel,level);QVERIFY(!b.dropCap.enabled());}
		if(!b.headingOwner.isEmpty()){text+=b.text;for(const auto& box:b.containers)if(box.key==b.headingOwner)title=box.headingLabel;}
	}
	QCOMPARE(headings,1);QCOMPARE(tables,placement==3?2:1);
	auto expected=source;expected.remove(QChar::ObjectReplacementCharacter);QCOMPARE(text,expected);
	expected=source;expected.replace(QChar::ObjectReplacementCharacter,QLatin1Char(' '));QCOMPARE(title,expected.simplified());
	QVERIFY(continuations>=int(placement==1||placement==3));
	Frame outer;outer.id=9;outer.rootText=token;outer.anchoredGroups.insert(0,{result.blocks,result.images,result.notes});QVERIFY(extractSingleStory({outer}).ready());
	Frame nestedHeading=outer;nestedHeading.rootText="Outer "+token+" tail";nestedHeading.paragraphStyleNames={"Outer heading"};nestedHeading.anchoredGroups.clear();nestedHeading.anchoredGroups.insert(6,{result.blocks,result.images,result.notes});
	const auto nested=extractSingleStory({nestedHeading},{{"Outer heading",1}});QVERIFY2(nested.ready(),qPrintable(nested.detail));QVERIFY(validTextContainers(nested.blocks));
	int nestedHeadings=0;for(const auto& b:nested.blocks)if(b.kind==BlockKind::Heading)++nestedHeadings;QCOMPARE(nestedHeadings,2);
	auto invalid=outer;for(auto& b:invalid.anchoredGroups[0].blocks)for(auto& box:b.containers)if(box.key==owner)box.headingLabel="Forged title";QVERIFY(!extractSingleStory({invalid}).ready());
	invalid=frame;invalid.rootText=token;invalid.anchors.clear();invalid.anchoredTables.clear();invalid.anchoredGroups.clear();invalid.anchoredTables.insert(0,table);QVERIFY(!extractSingleStory({invalid},{{"Heading",level}}).ready());
}

void EpubReadingOrderTests::preservesLinkedFrameRanges()
{
	using namespace EpubReadingOrder; using namespace EpubExport;
	TextContainer blue; blue.key = "first"; blue.appearance.backgroundColor = "#336699"; blue.appearance.leftPadding = 3; blue.fillOpacity = .5;
	TextContainer white = blue; white.key = "second"; white.appearance.backgroundColor = "#ffffff"; white.appearance.leftPadding = 6;
	const auto a = QSharedPointer<const TextContainer>(new TextContainer(blue));
	const auto b = QSharedPointer<const TextContainer>(new TextContainer(white));
	for (int semantic : {0,1,2}) for (bool rtl : {false,true}) {
		Frame root {0,-1,1,QString::fromUtf8("One తెలుగు العربية two\nLast")}; Frame follower {1,0,-1};
		root.framePaintRanges = {{0,4,a},{4,int(root.rootText.size()),b}};
		root.paragraphDirections = {rtl ? TextDirection::Rtl : TextDirection::Ltr, TextDirection::Ltr};
		ParagraphStyleMap styles;
		if (semantic == 1) { root.paragraphStyleNames = {"Heading",""}; styles.insert("Heading",1); }
		if (semantic == 2) { root.bulletParagraphs = {true,false}; root.bulletParagraphLevels = {0,0}; }
		const auto result = extractSingleStory({root,follower},styles); QVERIFY2(result.ready(),qPrintable(result.detail));
		QCOMPARE(result.blocks.size(),2); const auto& first = result.blocks.first();
		QCOMPARE(first.text,root.rootText.section('\n',0,0)); QCOMPARE(first.runs.size(),2);
		QCOMPARE(first.runs[0].text,QString("One ")); QCOMPARE(first.runs[0].frameBox,a); QCOMPARE(first.runs[1].frameBox,b);
		QCOMPARE(first.direction,rtl ? TextDirection::Rtl : TextDirection::Ltr);
		QCOMPARE(first.kind,semantic == 1 ? BlockKind::Heading : semantic == 2 ? BlockKind::BulletItem : BlockKind::Paragraph);
		QCOMPARE(result.blocks[1].runs.first().frameBox,b);
		auto nested = Frame{2,-1,-1,QString(QChar::ObjectReplacementCharacter)}; nested.anchoredGroups.insert(0,{result.blocks,{},{}});
		QVERIFY(extractSingleStory({nested}).ready());
	}
	Frame root {0,-1,-1,QString::fromUtf8("aక్షిb")}; root.framePaintRanges = {{0,1,a},{1,int(root.rootText.size()),b}};
	QVERIFY(extractSingleStory({root}).ready());
	for (int fault=0;fault<8;++fault) {
		auto bad=root;
		if(fault==0) bad.framePaintRanges[1].start=0;
		if(fault==1) bad.framePaintRanges[0].start=-1;
		if(fault==2) bad.framePaintRanges[1].end++;
		if(fault==3) bad.framePaintRanges[0].end=bad.framePaintRanges[1].start=2;
		if(fault==4) bad.container=blue;
		if(fault==5) {auto invalid=white;invalid.fillOpacity=2;bad.framePaintRanges[1].box.reset(new TextContainer(invalid));}
		if(fault==6) {auto inconsistent=white;inconsistent.key=blue.key;bad.framePaintRanges[1].box.reset(new TextContainer(inconsistent));}
		if(fault==7) bad.framePaintRanges[1].end=bad.framePaintRanges[1].start;
		QVERIFY(!extractSingleStory({bad}).ready());
	}
	// An image/table/group retains its own semantics and paints only its source frame range.
	for(int object=0;object<4;++object) {
		Frame host {3,-1,-1,"Before " + QString(QChar::ObjectReplacementCharacter) + " after"};
		host.framePaintRanges={{0,7,a},{7,8,b}};
		if(object<2) {InlineImage image;image.asset={"pixels","image/png"};image.altText="Description";image.aboveLine=object;host.inlineImages.insert(7,image);}
		if(object==2) {TableData table;table.columns=1;table.cells={{{{"Cell"}}}};host.anchoredTables.insert(7,table);}
		if(object==3) host.anchoredGroups.insert(7,{{{BlockKind::Paragraph,"Grouped text"},{BlockKind::Paragraph,"Next member"}},{},{}});
		const auto result=extractSingleStory({host});QVERIFY2(result.ready(),qPrintable(result.detail));
		if(object==0) {QCOMPARE(result.blocks.size(),1);QCOMPARE(result.blocks[0].runs[1].frameBox,b);QVERIFY(!result.blocks[0].runs.last().frameBox);}
		else {QCOMPARE(result.blocks[1].containers.first().appearance.backgroundColor,white.appearance.backgroundColor);QVERIFY(result.blocks.last().containers.isEmpty());}
	}
}

void EpubReadingOrderTests::preservesGroupCompositing()
{
	using namespace EpubReadingOrder; using namespace EpubExport;
	TextContainer group; group.key = "group"; group.groupPaint = GroupPaint{}; group.groupPaint->opacity = .5;
	for (int blend = 0; blend < 16; ++blend) {
		group.groupPaint->blendMode = blend; QVERIFY(validTextContainer(group));
		Frame first {0,-1,-1,"First\nSecond"}, last {1,-1,-1,"Last"}; first.savedOrder = 1; last.savedOrder = 3;
		first.enclosingGroups = {group}; last.enclosingGroups = {group};
		Image image; image.id = 30; image.savedOrder = 2; image.altText = "Image"; image.asset = {"pixels","image/png"}; image.enclosingGroups = {group};
		const auto result = extractMixedSavedOrder({first,last},{image}); QVERIFY2(result.ready(),qPrintable(result.detail));
		QCOMPARE(result.blocks.size(),4); for (const auto& block : result.blocks) QCOMPARE(block.containers,QVector<TextContainer>{group});
		Frame host {2,-1,-1,QString(QChar::ObjectReplacementCharacter)}; host.anchoredGroups.insert(0,{result.blocks,result.images,{}});
		QVERIFY(extractSingleStory({host}).ready());
		Note note {"group-body","1",true,{}}; note.blocks = result.blocks; note.images = result.images;
		Frame call {3,-1,-1,"1"}; call.noteCalls.insert(0,note); QVERIFY(extractSingleStory({call}).ready());
		auto bad = first; bad.enclosingGroups[0].groupPaint->opacity = -1; QVERIFY(!extractSingleStory({bad}).ready());
		bad = first; bad.enclosingGroups[0].groupPaint->blendMode = 16; QVERIFY(!extractSingleStory({bad}).ready());
		auto splitImage = image; splitImage.enclosingGroups.clear(); QVERIFY(!extractMixedSavedOrder({first,last},{splitImage}).ready());
		last.enclosingGroups[0].groupPaint->opacity = .6; QVERIFY(!extractMixedSavedOrder({first,last},{image}).ready());
		bad = first; bad.previousId = 4; Frame predecessor {4,-1,0}; QVERIFY(!extractSingleStory({predecessor,bad}).ready());
	}
	for (int fault = 0; fault < 8; ++fault) {
		auto bad = group;
		if (fault == 0) bad.groupPaint->opacity = std::numeric_limits<double>::infinity();
		if (fault == 1) bad.groupPaint->shadowBlur = 101;
		if (fault == 2) bad.groupPaint->shadowX = 1001;
		if (fault == 3) bad.groupPaint->shadowOpacity = -1;
		if (fault == 4) bad.groupPaint->shadowColor = "url(unsafe)";
		if (fault == 5) bad.groupPaint->maskPng = "invalid";
		if (fault == 6) bad.appearance.backgroundColor = "#123456";
		if (fault == 7) bad.role = ContainerRole::ListItem;
		QVERIFY(!validTextContainer(bad));
	}
	// Neutral validation is QtCore-only; pixel decoding remains a writer check.
	// These deliberately undecodable payloads exercise the pre-decode byte cap.
	QVector<Block> bounded;
	for (int index = 0; index < 5; ++index) {
		auto box = group; box.key = QString::number(index);
		box.groupPaint->maskPng = QByteArray::fromHex("89504e470d0a1a0a0000000d4948445200000001000000010806000000");
		box.groupPaint->maskPng.resize(4 * 1024 * 1024);
		QVERIFY(validGroupPaint(*box.groupPaint));
		Block block {BlockKind::Paragraph,"Text"}; block.containers = {box}; bounded.append(block);
		QCOMPARE(validTextContainers(bounded), index < 4);
	}
}

void EpubReadingOrderTests::preservesNoteBodyObjects()
{
	using namespace EpubReadingOrder;using namespace EpubExport;
	for(bool endnote:{false,true})for(int kind=0;kind<3;++kind){
		Note note;note.key="object-note";note.label="(3)";note.endnote=endnote;note.blocks={{BlockKind::Paragraph,"Before"}};
		if(kind<2){Block image{BlockKind::Image,"Description"};image.imageIndex=0;note.blocks.append(image);note.images={{"pixels","image/png"}};}
		if(kind>0){Block table{BlockKind::Table};table.table.columns=1;table.table.cells={{{{"Cell"}}}};note.blocks.append(table);}
		note.blocks.append({BlockKind::Paragraph,"After"});Frame root;root.id=0;root.rootText="Call (3)";root.noteCalls.insert(5,note);
		const auto result=extractSingleStory({root});QVERIFY2(result.ready(),qPrintable(result.detail));QCOMPARE(result.notes.size(),1);QCOMPARE(result.notes[0].images.size(),note.images.size());QCOMPARE(result.notes[0].blocks.size(),note.blocks.size());QVERIFY(result.images.isEmpty());
		Frame host;host.id=1;host.rootText=QString(QChar::ObjectReplacementCharacter);host.anchoredGroups.insert(0,{result.blocks,result.images,result.notes});QVERIFY(extractSingleStory({host}).ready());
		for(int fault=0;fault<5;++fault){auto bad=root;auto& body=bad.noteCalls[5];if(fault==0)body.paragraphs={{"Duplicate"}};if(fault==1){InlineRun nested;nested.text="(3)";nested.noteTarget=body.key;body.blocks[0].text=nested.text;body.blocks[0].runs={nested};}if(fault==2)body.images.append(ImageAsset{"unused","image/png"});if(fault==3){InlineRun unresolved;unresolved.text="Missing";unresolved.internalTarget="missing";body.blocks[0].text=unresolved.text;body.blocks[0].runs={unresolved};}if(fault==4)body.blocks[0].text=QString(QChar(1));QVERIFY(!extractSingleStory({bad}).ready());}
	}
}

void EpubReadingOrderTests::preservesTableNoteCalls()
{
	using namespace EpubReadingOrder;using namespace EpubExport;
	for(bool header:{false,true})for(bool endnote:{false,true}){
		Note note{"table-note","(3)",endnote,{{"Live note body"}}};QVERIFY(validNote(note));
		TableRun call{InlineKind::Strong,note.label,TextPosition::Superscript,{},"te",note.key};
		TableParagraph paragraph;paragraph.text="Cell "+note.label;paragraph.runs={{InlineKind::Plain,"Cell "},call};
		TableData table;table.columns=1;table.headerRows=header?1:0;table.cells={{{paragraph}}};
		Frame source;source.id=1;source.rootText=QString(QChar::ObjectReplacementCharacter);source.anchoredTables.insert(0,table);source.tableNotes={note};
		const auto extracted=extractSingleStory({source});QVERIFY2(extracted.ready(),qPrintable(extracted.detail));QCOMPARE(extracted.notes.size(),1);QCOMPARE(extracted.blocks[0].table.cells[0].paragraphs[0].runs[1].noteTarget,note.key);
		Frame outer;outer.id=2;outer.rootText=source.rootText;outer.anchoredGroups.insert(0,{extracted.blocks,extracted.images,extracted.notes});QVERIFY(extractSingleStory({outer}).ready());
		auto bad=source;bad.tableNotes.clear();QVERIFY(!extractSingleStory({bad}).ready());
		bad=source;bad.tableNotes[0].label="[7]";QVERIFY(!extractSingleStory({bad}).ready());
		bad=source;bad.anchoredTables[0].cells[0].paragraphs[0].runs[1].noteTarget="missing";QVERIFY(!extractSingleStory({bad}).ready());
		bad=source;bad.anchoredTables[0].cells[0].paragraphs.append(paragraph);QVERIFY(!extractSingleStory({bad}).ready());
		bad=source;bad.tableNotes[0].paragraphs[0].runs={call};bad.tableNotes[0].paragraphs[0].text=call.text;QVERIFY(!extractSingleStory({bad}).ready());
	}
}

void EpubReadingOrderTests::preservesParagraphShading()
{
	using namespace EpubReadingOrder;
	Frame frame; frame.id = 0; frame.rootText = "Parent\nChild\n"; frame.paragraphBackgrounds = {"#d1e7ff", "", "#fff3cd"};
	auto result = extractSingleStory({frame}); QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 3); QCOMPARE(result.blocks[0].backgroundColor, QStringLiteral("#d1e7ff"));
	QVERIFY(result.blocks[1].backgroundColor.isEmpty()); QCOMPARE(result.blocks[2].backgroundColor, QStringLiteral("#fff3cd"));
	auto bad = frame; bad.paragraphBackgrounds.removeLast(); QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = frame; bad.paragraphBackgrounds[1] = "#fff; color:red"; QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	Frame outer; outer.id = 1; outer.rootText = QString(QChar::ObjectReplacementCharacter);
	outer.anchoredGroups.insert(0, {result.blocks, {}, {}});
	QCOMPARE(extractSingleStory({outer}).blocks[0].backgroundColor, QStringLiteral("#d1e7ff"));
	outer.paragraphBackgrounds = {"#ffffff"};
	auto promoted = extractSingleStory({outer}); QVERIFY(promoted.ready());
	QCOMPARE(promoted.blocks[0].backgroundColor, QStringLiteral("#d1e7ff"));
	for (const auto& block : promoted.blocks) QCOMPARE(block.containers.last().appearance.backgroundColor, QStringLiteral("#ffffff"));
	outer.anchoredGroups.clear(); EpubExport::TableData table; table.columns = 1; table.cells = {{{{"Cell"}}}};
	outer.anchoredTables.insert(0, table); promoted = extractSingleStory({outer}); QVERIFY(promoted.ready());
	QVERIFY(promoted.blocks[0].backgroundColor.isEmpty()); QCOMPARE(promoted.blocks[0].containers.last().appearance.backgroundColor, QStringLiteral("#ffffff"));
	outer.anchoredTables.clear(); InlineImage image; image.asset = {"pixels", "image/png"}; image.aboveLine = true;
	outer.inlineImages.insert(0, image); promoted = extractSingleStory({outer}); QVERIFY(promoted.ready());
	QCOMPARE(promoted.blocks[0].kind, EpubExport::BlockKind::Image); QCOMPARE(promoted.blocks[0].containers.last().appearance.backgroundColor, QStringLiteral("#ffffff"));
	outer.inlineImages[0].aboveLine = false; QVERIFY(extractSingleStory({outer}).ready());
	Frame continuation; continuation.id = 2; continuation.previousId = 0; continuation.paragraphBackgrounds = {"#ffffff"};
	frame.nextId = 2; QCOMPARE(extractSingleStory({frame, continuation}).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::preservesCharacterPositions()
{
	using namespace EpubReadingOrder;
	using EpubExport::TextPosition;
	Frame frame {0, -1, -1, QStringLiteral("H2O\u2028x2\nAfter"), false};
	frame.characterPositions = QVector<TextPosition>(frame.rootText.size(), TextPosition::Normal);
	frame.characterPositions[1] = TextPosition::Subscript;
	frame.characterPositions[5] = TextPosition::Superscript;
	frame.characterStyleNames = QVector<QString>(frame.rootText.size());
	frame.characterStyleNames[1] = "Em";
	const auto result = extractSingleStory({frame}, {}, {{"Em", EpubExport::InlineKind::Emphasis}});
	QVERIFY(result.ready());
	QCOMPARE(result.blocks.size(), 2);
	QCOMPARE(result.blocks[0].runs[1].position, TextPosition::Subscript);
	QCOMPARE(result.blocks[0].runs[1].kind, EpubExport::InlineKind::Emphasis);
	QCOMPARE(result.blocks[0].runs.last().position, TextPosition::Superscript);
	QCOMPARE(result.blocks[0].text, QStringLiteral("H2O\u2028x2"));
	QVERIFY(result.blocks[1].runs.isEmpty());
	frame.characterPositions[0] = static_cast<TextPosition>(99);
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	frame.characterPositions.removeLast();
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	Frame styled {0, -1, -1, "Styled text", false};
	EpubExport::TextAppearance appearance;
	appearance.family = "Example Font";
	appearance.size = 14;
	styled.characterAppearances = QVector<EpubExport::TextAppearance>(styled.rootText.size(), appearance);
	const auto styledResult = extractSingleStory({styled});
	QVERIFY(styledResult.ready());
	QCOMPARE(styledResult.blocks[0].runs.size(), 1);
	QCOMPARE(styledResult.blocks[0].runs[0].appearance.family, appearance.family);
	styled.characterAppearances[0].color = "red; display:none";
	QCOMPARE(extractSingleStory({styled}).status, Status::UnsupportedContent);
	styled.characterAppearances.removeLast();
	QCOMPARE(extractSingleStory({styled}).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::preservesDeepMixedLists()
{
	using namespace EpubReadingOrder;
	Frame frame {0, -1, -1, "Root\nOne\nTwo\nThree\nRoot again", false};
	frame.bulletParagraphs = {true, false, true, false, true};
	frame.bulletParagraphLevels = {0, 1, 2, 3, 0};
	frame.orderedParagraphStarts = {0, 1, 0, 1, 0};
	frame.nativeListLabels = {"", "0.1.", "", "0.1.0.1.", ""};
	const auto result = extractSingleStory({frame});
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 5);
	QVERIFY(!result.blocks.last().startsList);
	QCOMPARE(result.blocks[3].listLevel, 3);
	QCOMPARE(result.blocks[3].listLabel, QStringLiteral("0.1.0.1."));
	frame.nativeListLabels.clear();
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	frame.nativeListLabels = {"", "0.1.", "", "bad\nlabel", ""};
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
	frame.nativeListLabels.removeLast();
	QCOMPARE(extractSingleStory({frame}).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::oneLinkedStoryIsReadOnce()
{
	using namespace EpubReadingOrder;
	// Deliberately shuffled frame-list order: chain links, not list order, win.
	const QVector<Frame> frames {
		{ 2, 1, -1, QStringLiteral("duplicate view must not be read"), false },
		{ 0, -1, 1, QStringLiteral("First paragraph\nతెలుగు & English\nThird"), false },
		{ 1, 0, 2, QStringLiteral("duplicate view must not be read"), false }
	};
	const Result result = extractSingleStory(frames);
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 3);
	QCOMPARE(result.blocks.at(0).text, QStringLiteral("First paragraph"));
	QCOMPARE(result.blocks.at(1).text, QStringLiteral("తెలుగు & English"));
	QCOMPARE(result.blocks.at(2).text, QStringLiteral("Third"));
	for (const auto& block : result.blocks)
	{
		QCOMPARE(block.kind, EpubExport::BlockKind::Paragraph);
		QCOMPARE(block.headingLevel, 0);
	}
}

void EpubReadingOrderTests::explicitOrderPlacesIndependentStories()
{
	using namespace EpubReadingOrder;
	// Canvas order is B, A-next, A-root. Explicit roots choose A then B.
	const QVector<Frame> frames {
		{ 20, -1, -1, QStringLiteral("Second story"), false },
		{ 11, 10, -1, QStringLiteral("repeated view"), false },
		{ 10, -1, 11, QStringLiteral("First story\ncontinued"), false }
	};
	const Result result = extractStories(frames, { 10, 20 });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 3);
	QCOMPARE(result.blocks.at(0).text, QStringLiteral("First story"));
	QCOMPARE(result.blocks.at(1).text, QStringLiteral("continued"));
	QCOMPARE(result.blocks.at(2).text, QStringLiteral("Second story"));
	const Result reversed = extractStories(frames, { 20, 10 });
	QVERIFY2(reversed.ready(), qPrintable(reversed.detail));
	QCOMPARE(reversed.blocks.at(0).text, QStringLiteral("Second story"));
	QCOMPARE(reversed.blocks.at(1).text, QStringLiteral("First story"));
}

void EpubReadingOrderTests::rejectsAmbiguousOrBrokenOrder()
{
	using namespace EpubReadingOrder;
	QCOMPARE(extractSingleStory({ { 0, -1, -1, QStringLiteral("A"), false },
		{ 1, -1, -1, QStringLiteral("B"), false } }).status, Status::Ambiguous);
	QCOMPARE(extractSingleStory({ { 0, -1, 1, QStringLiteral("A"), false },
		{ 1, 0, -1, {}, false }, { 1, 0, -1, {}, false } }).status, Status::InvalidChain);
	QCOMPARE(extractSingleStory({ { 0, -1, 1, QStringLiteral("A"), false },
		{ 1, -2, -1, {}, false } }).status, Status::InvalidChain);
	QCOMPARE(extractSingleStory({ { 0, 1, 1, QStringLiteral("A"), false },
		{ 1, 0, 0, {}, false } }).status, Status::InvalidChain);
	QCOMPARE(extractSingleStory({ { 0, -1, 1, QStringLiteral("A"), false },
		{ 1, 0, 2, {}, false } }).status, Status::InvalidChain);
}

void EpubReadingOrderTests::rejectsIncompleteOrInvalidExplicitOrder()
{
	using namespace EpubReadingOrder;
	const QVector<Frame> frames {
		{ 0, -1, 1, QStringLiteral("A"), false },
		{ 1, 0, -1, {}, false },
		{ 2, -1, -1, QStringLiteral("B"), false }
	};
	QCOMPARE(extractStories(frames, {}).status, Status::Ambiguous);
	QCOMPARE(extractStories(frames, { 0 }).status, Status::InvalidOrder);
	QCOMPARE(extractStories(frames, { 0, 0 }).status, Status::InvalidOrder);
	QCOMPARE(extractStories(frames, { 0, 1 }).status, Status::InvalidOrder);
	QCOMPARE(extractStories(frames, { 0, 99 }).status, Status::InvalidOrder);
	QCOMPARE(extractStories({ { 0, -1, 1, QStringLiteral("A"), false },
		{ 1, -2, -1, {}, false }, { 2, -1, -1, QStringLiteral("B"), false } },
		{ 0, 2 }).status, Status::InvalidChain);
}

void EpubReadingOrderTests::savedRanksSurviveFrameListReordering()
{
	using namespace EpubReadingOrder;
	const QVector<Frame> frames {
		{ 7, -1, -1, QStringLiteral("Second"), false, 2 },
		{ 4, 3, -1, QStringLiteral("repeated view"), false, -1 },
		{ 3, -1, 4, QStringLiteral("First"), false, 1 }
	};
	const Result result = extractSavedOrder(frames);
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 2);
	QCOMPARE(result.blocks.at(0).text, QStringLiteral("First"));
	QCOMPARE(result.blocks.at(1).text, QStringLiteral("Second"));
	QCOMPARE(extractSavedOrder({ { 3, -1, -1, QStringLiteral("Only"), false, -1 } }).status,
		Status::Ready);
}

void EpubReadingOrderTests::preservesParagraphMetrics()
{
	using namespace EpubReadingOrder;
	Frame frame { 0, -1, -1, QStringLiteral("First\nSecond"), false };
	frame.paragraphMetrics = { { 18.0, 7.0, -4.0, 6.0, 3.0 }, {} };
	const Result result = extractSingleStory({ frame });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.at(0).metrics.leftIndent, 18.0);
	QCOMPARE(result.blocks.at(0).metrics.firstLineIndent, -4.0);
	QVERIFY(result.blocks.at(1).metrics.isDefault());
	frame.paragraphMetrics.removeLast();
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.paragraphMetrics.append(EpubExport::ParagraphMetrics {});
	frame.paragraphMetrics[0].spaceBefore = std::numeric_limits<double>::infinity();
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.paragraphMetrics[0].spaceBefore = 6.0;
	frame.bulletParagraphs = { true, false };
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::interleavesRankedStoriesAndImages()
{
	using namespace EpubReadingOrder;
	const QVector<Frame> frames {
		{ 20, -1, -1, QStringLiteral("After image"), false, 3 },
		{ 11, 10, -1, QStringLiteral("linked view must not repeat"), false, -1 },
		{ 10, -1, 11, QStringLiteral("Before image\nSecond paragraph"), false, 1 }
	};
	const Image illustration { 7, 2, QStringLiteral("Blue illustration"),
		{ QByteArrayLiteral("image bytes"), QStringLiteral("image/png") },
		EpubExport::TextDirection::Rtl, EpubExport::TextAlignment::Center };
	const Result result = extractMixedSavedOrder(frames, { illustration });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 4);
	QCOMPARE(result.blocks.at(0).text, QStringLiteral("Before image"));
	QCOMPARE(result.blocks.at(1).text, QStringLiteral("Second paragraph"));
	QCOMPARE(result.blocks.at(2).kind, EpubExport::BlockKind::Image);
	QCOMPARE(result.blocks.at(2).text, QStringLiteral("Blue illustration"));
	QCOMPARE(result.blocks.at(2).imageIndex, 0);
	QCOMPARE(result.blocks.at(2).direction, EpubExport::TextDirection::Rtl);
	QCOMPARE(result.blocks.at(2).alignment, EpubExport::TextAlignment::Center);
	QCOMPARE(result.blocks.at(3).text, QStringLiteral("After image"));
	QCOMPARE(result.images.size(), 1);
	QCOMPARE(result.images.first().data, illustration.asset.data);
	// Text-only extraction must not reinterpret the new cross-type ranks.
	QCOMPARE(extractSavedOrder(frames).status, Status::InvalidOrder);

	Image second = illustration;
	second.id = 8;
	second.savedOrder = 3;
	second.altText = QStringLiteral("Second illustration");
	QVector<Frame> twoStories = frames;
	twoStories[0].savedOrder = 4;
	const Result twoImages = extractMixedSavedOrder(twoStories, { illustration, second });
	QVERIFY2(twoImages.ready(), qPrintable(twoImages.detail));
	QCOMPARE(twoImages.blocks.at(3).kind, EpubExport::BlockKind::Image);
	QCOMPARE(twoImages.blocks.at(3).imageIndex, 1);
	QCOMPARE(twoImages.images.size(), 2);
}

void EpubReadingOrderTests::permitsOneUnrankedImage()
{
	using namespace EpubReadingOrder;
	const Image image { 1, -1, QStringLiteral("A map"),
		{ QByteArrayLiteral("image bytes"), QStringLiteral("image/jpeg") },
		EpubExport::TextDirection::Ltr, EpubExport::TextAlignment::Left,
		QStringLiteral("Map of the coast") };
	const Result result = extractMixedSavedOrder({}, { image });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 1);
	QCOMPARE(result.blocks.first().kind, EpubExport::BlockKind::Image);
	QCOMPARE(result.blocks.first().imageIndex, 0);
	QCOMPARE(result.blocks.first().caption, QStringLiteral("Map of the coast"));
	Image centeredCaption = image;
	centeredCaption.captionAlignment = EpubExport::TextAlignment::Center;
	const Result centered = extractMixedSavedOrder({}, { centeredCaption });
	QVERIFY(centered.ready());
	QCOMPARE(centered.blocks.first().captionAlignment, EpubExport::TextAlignment::Center);
	centeredCaption.captionSizePercent = 125;
	const Result sizedCaption = extractMixedSavedOrder({}, { centeredCaption });
	QVERIFY(sizedCaption.ready());
	QCOMPARE(sizedCaption.blocks.first().captionSizePercent, 125);
	centeredCaption.caption.clear();
	QCOMPARE(extractMixedSavedOrder({}, { centeredCaption }).status, Status::UnsupportedContent);
	centeredCaption.caption = image.caption;
	centeredCaption.captionSizePercent = 49;
	QCOMPARE(extractMixedSavedOrder({}, { centeredCaption }).status, Status::UnsupportedContent);
	QCOMPARE(result.images.first().mediaType, QStringLiteral("image/jpeg"));
	Image sized = image;
	sized.widthPercent = 55;
	const Result sizedResult = extractMixedSavedOrder({}, { sized });
	QVERIFY(sizedResult.ready());
	QCOMPARE(sizedResult.blocks.first().imageWidthPercent, 55);
	sized.widthPercent = 101;
	QCOMPARE(extractMixedSavedOrder({}, { sized }).status, Status::UnsupportedContent);
	Image decorative = image;
	decorative.altText.clear();
	decorative.caption.clear();
	decorative.decorative = true;
	const Result decoration = extractMixedSavedOrder({}, { decorative });
	QVERIFY2(decoration.ready(), qPrintable(decoration.detail));
	QVERIFY(decoration.blocks.first().decorative);
	QVERIFY(decoration.blocks.first().text.isEmpty());
	decorative.caption = QStringLiteral("Visible caption");
	QCOMPARE(extractMixedSavedOrder({}, { decorative }).status, Status::UnsupportedContent);
	QCOMPARE(extractMixedSavedOrder({}, {}).status, Status::Empty);
}

void EpubReadingOrderTests::rejectsIncompleteMixedOrderAndBadImages()
{
	using namespace EpubReadingOrder;
	const Frame story { 1, -1, -1, QStringLiteral("Story"), false, 1 };
	const Image image { 2, 2, QStringLiteral("Illustration"),
		{ QByteArrayLiteral("image bytes"), QStringLiteral("image/png") } };
	QCOMPARE(extractMixedSavedOrder({ story }, { image }).status, Status::Ready);
	Frame unranked = story;
	unranked.savedOrder = -1;
	QCOMPARE(extractMixedSavedOrder({ unranked }, { image }).status, Status::InvalidOrder);
	Image duplicateRank = image;
	duplicateRank.savedOrder = 1;
	QCOMPARE(extractMixedSavedOrder({ story }, { duplicateRank }).status, Status::InvalidOrder);
	Image gap = image;
	gap.savedOrder = 3;
	QCOMPARE(extractMixedSavedOrder({ story }, { gap }).status, Status::InvalidOrder);
	Image invalid = image;
	invalid.savedOrder = -2;
	QCOMPARE(extractMixedSavedOrder({ story }, { invalid }).status, Status::InvalidOrder);
	invalid = image;
	invalid.id = -1;
	QCOMPARE(extractMixedSavedOrder({ story }, { invalid }).status, Status::InvalidOrder);
	QCOMPARE(extractMixedSavedOrder({}, { image, image }).status, Status::InvalidOrder);
	invalid = image;
	invalid.altText = QStringLiteral("  ");
	QCOMPARE(extractMixedSavedOrder({ story }, { invalid }).status, Status::UnsupportedContent);
	invalid.altText = QStringLiteral("bad") + QChar::Null;
	QCOMPARE(extractMixedSavedOrder({ story }, { invalid }).status, Status::UnsupportedContent);
	invalid = image;
	invalid.caption = QStringLiteral("bad") + QChar::Null;
	QCOMPARE(extractMixedSavedOrder({ story }, { invalid }).status, Status::UnsupportedContent);
	invalid = image;
	invalid.asset.data.clear();
	QCOMPARE(extractMixedSavedOrder({ story }, { invalid }).status, Status::UnsupportedContent);
	invalid = image;
	invalid.asset.mediaType = QStringLiteral("image/tiff");
	QCOMPARE(extractMixedSavedOrder({ story }, { invalid }).status, Status::UnsupportedContent);
	invalid = image;
	invalid.direction = static_cast<EpubExport::TextDirection>(123);
	QCOMPARE(extractMixedSavedOrder({ story }, { invalid }).status, Status::UnsupportedContent);
	Frame nonRoot { 3, 1, -1, {}, false, 2 };
	Frame linkedRoot = story;
	linkedRoot.nextId = 3;
	QCOMPARE(extractMixedSavedOrder({ linkedRoot, nonRoot }, { image }).status, Status::InvalidOrder);
	nonRoot.savedOrder = -1;
	nonRoot.previousId = 999;
	QCOMPARE(extractMixedSavedOrder({ linkedRoot, nonRoot }, { image }).status, Status::InvalidChain);
}

void EpubReadingOrderTests::rejectsInvalidSavedRanks()
{
	using namespace EpubReadingOrder;
	QCOMPARE(extractSavedOrder({ { 0, -1, -1, QStringLiteral("A"), false, 1 },
		{ 1, -1, -1, QStringLiteral("B"), false, -1 } }).status, Status::InvalidOrder);
	QCOMPARE(extractSavedOrder({ { 0, -1, -1, QStringLiteral("A"), false, 1 },
		{ 1, -1, -1, QStringLiteral("B"), false, 1 } }).status, Status::InvalidOrder);
	QCOMPARE(extractSavedOrder({ { 0, -1, -1, QStringLiteral("A"), false, 1 },
		{ 1, -1, -1, QStringLiteral("B"), false, 3 } }).status, Status::InvalidOrder);
	QCOMPARE(extractSavedOrder({ { 0, -1, 1, QStringLiteral("A"), false, 1 },
		{ 1, 0, -1, {}, false, 2 } }).status, Status::InvalidOrder);
	QCOMPARE(extractSavedOrder({ { 0, -1, -1, QStringLiteral("A"), false, -2 } }).status,
		Status::InvalidOrder);
}

void EpubReadingOrderTests::scansNestedGroupsWithoutDuplicatingFrames()
{
	using namespace EpubReadingOrder;
	const QVector<ContentNode> nodes {
		{ ContentKind::Group, true, { 1, 2, 6 } },
		{ ContentKind::TextFrame, true, {} },
		{ ContentKind::Group, true, { 3, 1 } },
		{ ContentKind::TextFrame, true, {} },
		{ ContentKind::Group, false, { 5 } },
		{ ContentKind::ImageFrame, true, {} },
		{ ContentKind::ImageFrame, true, {} }
	};
	const ContentScan scan = scanContent(nodes, { 0, 1, 4 });
	QVERIFY2(scan.valid(), qPrintable(scan.detail));
	QCOMPARE(scan.textFrameIndices, (QVector<int> { 1, 3 }));
	QCOMPARE(scan.imageFrameIndices, (QVector<int> { 6 }));
	const Result ordered = extractSavedOrder({
		{ 1, -1, -1, QStringLiteral("Second"), false, 2 },
		{ 3, -1, -1, QStringLiteral("First"), false, 1 }
	});
	QVERIFY(ordered.ready());
	QCOMPARE(ordered.blocks.at(0).text, QStringLiteral("First"));
	QCOMPARE(ordered.blocks.at(1).text, QStringLiteral("Second"));
}

void EpubReadingOrderTests::rejectsMalformedOrUnsupportedHierarchy()
{
	using namespace EpubReadingOrder;
	QCOMPARE(scanContent({ { ContentKind::Group, true, { 1 } },
		{ ContentKind::Group, true, { 0 } } }, { 0 }).status, Status::InvalidChain);
	QCOMPARE(scanContent({ { ContentKind::Group, true, { 42 } } }, { 0 }).status,
		Status::InvalidChain);
	const ContentScan unsupported = scanContent({ { ContentKind::Group, true, { 1, 2 } },
		{ ContentKind::TextFrame, true, {} }, { ContentKind::Unsupported, true, {} } }, { 0 });
	QCOMPARE(unsupported.status, Status::UnsupportedContent);
	QCOMPARE(unsupported.textFrameIndices, (QVector<int> { 1 }));
	QCOMPARE(unsupported.unsupportedIndices, (QVector<int> { 2 }));
	QCOMPARE(scanContent({ { ContentKind::Group, false, { 1 } },
		{ ContentKind::Unsupported, true, {} } }, { 0 }).status, Status::Ready);
}

void EpubReadingOrderTests::rejectsUnsupportedAndEmptyContent()
{
	using namespace EpubReadingOrder;
	QCOMPARE(extractSingleStory({}).status, Status::Empty);
	QCOMPARE(extractSingleStory({ { 0, -1, -1, QStringLiteral("  "), false } }).status, Status::Empty);
	QCOMPARE(extractSingleStory({ { 0, -1, 1, QStringLiteral("A"), false },
		{ 1, 0, -1, {}, true } }).status, Status::UnsupportedContent);
	QCOMPARE(extractStories({ { 0, -1, -1, {}, false },
		{ 1, -1, -1, QStringLiteral("Body"), false } }, { 0, 1 }).status, Status::Ready);
	QCOMPARE(extractStories({ { 0, -1, -1, {}, false },
		{ 1, -1, -1, QStringLiteral("  "), false } }, { 0, 1 }).status, Status::Empty);
}

void EpubReadingOrderTests::mapsNamedParagraphStylesOnlyWhenExplicit()
{
	using namespace EpubReadingOrder;
	Frame frame { 0, -1, -1, QStringLiteral("Chapter One\nOpening paragraph"), false };
	frame.paragraphStyleNames = { QStringLiteral("ChapterTitle"), QStringLiteral("BodyCopy") };
	const Result unmapped = extractSingleStory({ frame });
	QCOMPARE(unmapped.status, Status::UnsupportedContent);
	QVERIFY(unmapped.detail.contains(QStringLiteral("ChapterTitle")));
	QCOMPARE(extractSingleStory({ frame }, { { QStringLiteral("ChapterTitle"), 1 } }).status,
		Status::UnsupportedContent);
	const Result mapped = extractSingleStory({ frame }, {
		{ QStringLiteral("ChapterTitle"), 1 }, { QStringLiteral("BodyCopy"), 0 }
	});
	QVERIFY2(mapped.ready(), qPrintable(mapped.detail));
	QCOMPARE(mapped.blocks.size(), 2);
	QCOMPARE(mapped.blocks.at(0).kind, EpubExport::BlockKind::Heading);
	QCOMPARE(mapped.blocks.at(0).headingLevel, 1);
	QCOMPARE(mapped.blocks.at(1).kind, EpubExport::BlockKind::Paragraph);
	QCOMPARE(mapped.blocks.at(1).headingLevel, 0);
	QCOMPARE(extractSingleStory({ frame }, { { QStringLiteral("ChapterTitle"), 7 },
		{ QStringLiteral("BodyCopy"), 0 } }).status, Status::UnsupportedContent);
	frame.paragraphStyleNames.removeLast();
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::mapsCharacterRunsOnlyWhenExplicit()
{
	using namespace EpubReadingOrder;
	Frame frame { 0, -1, -1, QStringLiteral("A bold and italic word"), false };
	frame.characterStyleNames.resize(frame.rootText.size());
	for (int index = 2; index < 6; ++index)
		frame.characterStyleNames[index] = QStringLiteral("BoldText");
	for (int index = 11; index < 17; ++index)
		frame.characterStyleNames[index] = QStringLiteral("ItalicText");
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	QCOMPARE(extractSingleStory({ frame }, {}, {
		{ QStringLiteral("BoldText"), EpubExport::InlineKind::Strong }
	}).status, Status::UnsupportedContent);
	const Result mapped = extractSingleStory({ frame }, {}, {
		{ QStringLiteral("BoldText"), EpubExport::InlineKind::Strong },
		{ QStringLiteral("ItalicText"), EpubExport::InlineKind::Emphasis }
	});
	QVERIFY2(mapped.ready(), qPrintable(mapped.detail));
	QCOMPARE(mapped.blocks.size(), 1);
	const auto& runs = mapped.blocks.first().runs;
	QCOMPARE(runs.size(), 5);
	QCOMPARE(runs.at(0).text, QStringLiteral("A "));
	QCOMPARE(runs.at(1).kind, EpubExport::InlineKind::Strong);
	QCOMPARE(runs.at(1).text, QStringLiteral("bold"));
	QCOMPARE(runs.at(3).kind, EpubExport::InlineKind::Emphasis);
	QCOMPARE(runs.at(3).text, QStringLiteral("italic"));
	const CharacterStyleMap neutral {{QStringLiteral("BoldText"), EpubExport::InlineKind::Plain},
		{QStringLiteral("ItalicText"), EpubExport::InlineKind::Plain}};
	const auto plain = extractSingleStory({frame}, {}, neutral);
	QVERIFY2(plain.ready(), qPrintable(plain.detail));
	QCOMPARE(plain.blocks.first().text, frame.rootText);
	QVERIFY(plain.blocks.first().runs.isEmpty()); // No invented emphasis/span when appearance is absent.
	frame.characterAppearances.resize(frame.rootText.size());
	for (int index = 2; index < 6; ++index)
	{
		frame.characterAppearances[index].size = 18;
		frame.characterAppearances[index].color = QStringLiteral("#aa1446");
	}
	const auto visual = extractSingleStory({frame}, {}, neutral);
	QVERIFY2(visual.ready(), qPrintable(visual.detail));
	QVERIFY(!visual.blocks.first().runs.isEmpty());
	bool keptAppearance = false;
	for (const auto& run : visual.blocks.first().runs)
	{
		QCOMPARE(run.kind, EpubExport::InlineKind::Plain);
		keptAppearance |= run.text == QLatin1String("bold") && run.appearance.size == 18 &&
			run.appearance.color == QLatin1String("#aa1446");
	}
	QVERIFY(keptAppearance);
	QCOMPARE(extractSingleStory({frame}, {}, {{QStringLiteral("BoldText"), static_cast<EpubExport::InlineKind>(3)},
		{QStringLiteral("ItalicText"), EpubExport::InlineKind::Plain}}).status, Status::UnsupportedContent);
	frame.characterStyleNames.removeLast();
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::groupsFlatBulletItemsWithoutCrossingStories()
{
	using namespace EpubReadingOrder;
	Frame first { 0, -1, -1, QStringLiteral("One\nTwo\nBody\nThree"), false, 1 };
	first.bulletParagraphs = { true, true, false, true };
	Frame second { 1, -1, -1, QStringLiteral("Another"), false, 2 };
	second.bulletParagraphs = { true };
	const Result result = extractSavedOrder({ second, first });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 5);
	QCOMPARE(result.blocks.at(0).kind, EpubExport::BlockKind::BulletItem);
	QVERIFY(result.blocks.at(0).startsList);
	QVERIFY(!result.blocks.at(1).startsList);
	QCOMPARE(result.blocks.at(2).kind, EpubExport::BlockKind::Paragraph);
	QVERIFY(result.blocks.at(3).startsList);
	QVERIFY(result.blocks.at(4).startsList);
	first.bulletParagraphs.removeLast();
	QCOMPARE(extractSavedOrder({ first, second }).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::nestsOneLevelOfStandardBullets()
{
	using namespace EpubReadingOrder;
	Frame frame { 0, -1, -1, QStringLiteral("Parent\nChild one\nChild two\nNext parent"), false };
	frame.bulletParagraphs = { true, true, true, true };
	frame.bulletParagraphLevels = { 0, 1, 1, 0 };
	const Result result = extractSingleStory({ frame });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 4);
	QCOMPARE(result.blocks.at(1).listLevel, 1);
	QVERIFY(result.blocks.at(1).startsList);
	QVERIFY(!result.blocks.at(2).startsList);
	QCOMPARE(result.blocks.at(3).listLevel, 0);
	QVERIFY(!result.blocks.at(3).startsList);
	frame.bulletParagraphLevels[0] = 1;
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.bulletParagraphLevels = { 0, 2, 1, 0 };
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.bulletParagraphLevels.removeLast();
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::groupsLocalDecimalListsAndPreservesStart()
{
	using namespace EpubReadingOrder;
	Frame first { 0, -1, -1, QStringLiteral("One\nTwo\nBody\nThree"), false, 1 };
	first.orderedParagraphStarts = { 3, 3, 0, 1 };
	const Result result = extractSavedOrder({ first });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 4);
	QCOMPARE(result.blocks.at(0).kind, EpubExport::BlockKind::OrderedItem);
	QVERIFY(result.blocks.at(0).startsList);
	QCOMPARE(result.blocks.at(0).listStart, 3);
	QVERIFY(!result.blocks.at(1).startsList);
	QCOMPARE(result.blocks.at(2).kind, EpubExport::BlockKind::Paragraph);
	QVERIFY(result.blocks.at(3).startsList);
	QCOMPARE(result.blocks.at(3).listStart, 1);
	first.orderedParagraphStarts[1] = 4;
	QCOMPARE(extractSavedOrder({ first }).status, Status::UnsupportedContent);
	first.orderedParagraphStarts.removeLast();
	QCOMPARE(extractSavedOrder({ first }).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::keepsRomanRunsSeparateAndBounded()
{
	using namespace EpubReadingOrder;
	Frame frame { 0, -1, -1, QStringLiteral("One\nTwo\nThree"), false };
	frame.orderedParagraphStarts = { 3, 3, 7 };
	frame.orderedParagraphStyles = { EpubExport::OrderedStyle::LowerRoman,
		EpubExport::OrderedStyle::LowerRoman, EpubExport::OrderedStyle::UpperRoman };
	const Result result = extractSingleStory({ frame });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 3);
	QVERIFY(result.blocks.at(0).startsList);
	QVERIFY(!result.blocks.at(1).startsList);
	QVERIFY(result.blocks.at(2).startsList);
	QCOMPARE(result.blocks.at(2).orderedStyle, EpubExport::OrderedStyle::UpperRoman);
	frame.orderedParagraphStarts = { 3999, 3999, 7 };
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.orderedParagraphStarts = { 3998, 3998, 7 };
	QCOMPARE(extractSingleStory({ frame }).status, Status::Ready);
	frame.orderedParagraphStyles.removeLast();
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.orderedParagraphStyles.append(EpubExport::OrderedStyle::UpperRoman);
	frame.orderedParagraphStarts = { 0, 0, 0 };
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::keepsAlphabeticRunsSeparateAndBounded()
{
	using namespace EpubReadingOrder;
	Frame frame { 0, -1, -1, QStringLiteral("Y\nZ\nUpper"), false };
	frame.orderedParagraphStarts = { 25, 25, 1 };
	frame.orderedParagraphStyles = { EpubExport::OrderedStyle::LowerAlpha,
		EpubExport::OrderedStyle::LowerAlpha, EpubExport::OrderedStyle::UpperAlpha };
	const Result result = extractSingleStory({ frame });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QVERIFY(result.blocks.at(0).startsList);
	QVERIFY(!result.blocks.at(1).startsList);
	QVERIFY(result.blocks.at(2).startsList);
	QCOMPARE(result.blocks.at(2).orderedStyle, EpubExport::OrderedStyle::UpperAlpha);
	frame.orderedParagraphStarts = { 26, 26, 1 };
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.orderedParagraphStarts = { 25, 25, 1 };
	QCOMPARE(extractSingleStory({ frame }).status, Status::Ready);
}

void EpubReadingOrderTests::preservesParagraphDirections()
{
	using namespace EpubReadingOrder;
	Frame frame { 0, -1, -1, QStringLiteral("שלום\nEnglish"), false };
	frame.paragraphDirections = { EpubExport::TextDirection::Rtl, EpubExport::TextDirection::Ltr };
	const Result result = extractSingleStory({ frame });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.at(0).direction, EpubExport::TextDirection::Rtl);
	QCOMPARE(result.blocks.at(1).direction, EpubExport::TextDirection::Ltr);
	frame.paragraphDirections.removeLast();
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.paragraphDirections.append(static_cast<EpubExport::TextDirection>(-1));
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::preservesParagraphAlignments()
{
	using namespace EpubReadingOrder;
	Frame frame { 0, -1, -1, QStringLiteral("Left\nCenter\nRight\nJustify"), false };
	frame.paragraphAlignments = { EpubExport::TextAlignment::Left,
		EpubExport::TextAlignment::Center, EpubExport::TextAlignment::Right,
		EpubExport::TextAlignment::Justify };
	const Result result = extractSingleStory({ frame });
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.at(0).alignment, EpubExport::TextAlignment::Left);
	QCOMPARE(result.blocks.at(1).alignment, EpubExport::TextAlignment::Center);
	QCOMPARE(result.blocks.at(2).alignment, EpubExport::TextAlignment::Right);
	QCOMPARE(result.blocks.at(3).alignment, EpubExport::TextAlignment::Justify);
	frame.paragraphAlignments.removeLast();
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
	frame.paragraphAlignments.append(static_cast<EpubExport::TextAlignment>(-1));
	QCOMPARE(extractSingleStory({ frame }).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::expandsAnchoredGroupsAndRebasesAssets()
{
	using namespace EpubReadingOrder;
	using namespace EpubExport;
	const QString token(QChar::ObjectReplacementCharacter);
	Frame frame {0, -1, -1, "Before " + token + "\n" + token + "\nAfter\n" + token};
	frame.inlineImages.insert(7, {{"first", "image/png"}, "Before image"});
	Block image {BlockKind::Image, "Grouped image"}; image.imageIndex = 0;
	Block text {BlockKind::Paragraph, QString(600, QLatin1Char('a'))}; text.direction = TextDirection::Rtl;
	AnchoredGroup group {{image, text}, {{"group", "image/png"}}, {}};
	frame.anchoredGroups.insert(9, group);
	frame.anchoredGroups.insert(frame.rootText.size() - 1, group);
	const auto result = extractSingleStory({frame});
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 6);
	QCOMPARE(result.images.size(), 3);
	QCOMPARE(result.blocks[0].runs.last().imageIndex, 0);
	QCOMPARE(result.blocks[1].imageIndex, 1);
	QCOMPARE(result.blocks[4].imageIndex, 2);
	QCOMPARE(result.blocks[2].text.size(), 600);
	QCOMPARE(result.blocks[2].direction, TextDirection::Rtl);
	QCOMPARE(result.blocks[3].text, QStringLiteral("After"));
	QCOMPARE(frame.anchoredGroups[9].blocks[0].imageIndex, 0); // Input snapshot unchanged.
}

void EpubReadingOrderTests::rejectsInvalidAnchoredGroupSnapshots()
{
	using namespace EpubReadingOrder;
	using EpubExport::BlockKind;
	const QString token(QChar::ObjectReplacementCharacter);
	Frame base {0, -1, -1, token};
	base.anchoredGroups.insert(0, {{{BlockKind::Paragraph, "Group text"}}, {}, {}});
	QVERIFY(extractSingleStory({base}).ready());
	auto bad = base; bad.anchoredGroups[0].blocks.clear();
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = base; bad.anchoredGroups[0].blocks[0].imageIndex = 5;
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = base; bad.anchoredGroups[0].blocks[0].kind = BlockKind::Image;
	bad.anchoredGroups[0].blocks[0].imageIndex = 0;
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = base; bad.inlineImages.insert(0, {{"png", "image/png"}, "conflict"});
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = base; bad.rootText = "Prose " + token; bad.anchoredGroups.clear(); bad.anchoredGroups.insert(6, base.anchoredGroups[0]);
	QVERIFY(extractSingleStory({bad}).ready());
	bad = base; bad.paragraphStyleNames = {"Heading"};
	QCOMPARE(extractSingleStory({bad}, {{"Heading", 1}}).status, Status::UnsupportedContent);
	bad = base; bad.anchoredGroups[0].blocks[0].text = QStringLiteral("bad") + QChar::Null;
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
	bad = base; bad.anchoredGroups.insert(-1, base.anchoredGroups[0]);
	QCOMPARE(extractSingleStory({bad}).status, Status::UnsupportedContent);
}

void EpubReadingOrderTests::splitsBodyAroundPromotedObjects_data()
{
	QTest::addColumn<int>("kind");
	QTest::addColumn<int>("placement");
	for (int kind = 0; kind < 4; ++kind)
		for (int placement = 0; placement < 5; ++placement)
			QTest::newRow(qPrintable(QString("kind-%1-placement-%2").arg(kind).arg(placement))) << kind << placement;
}

void EpubReadingOrderTests::splitsBodyAroundPromotedObjects()
{
	using namespace EpubReadingOrder;
	using namespace EpubExport;
	QFETCH(int, kind); QFETCH(int, placement);
	const QString token(QChar::ObjectReplacementCharacter);
	const QString before = QString::fromUtf8("Before 😀 తెలుగు ");
	const QString after = QString::fromUtf8(" After العربية");
	Frame frame; frame.id = 0;
	frame.rootText = (placement == 1 || placement == 3 ? QString() : before) + token +
		(placement == 4 ? token : QString()) + (placement == 2 || placement == 3 ? QString() : after);
	frame.characterStyleNames = QVector<QString>(frame.rootText.size());
	frame.characterPositions = QVector<TextPosition>(frame.rootText.size(), TextPosition::Normal);
	frame.characterTargets = QVector<QString>(frame.rootText.size());
	frame.paragraphDirections = {TextDirection::Rtl};
	frame.paragraphAlignments = {TextAlignment::Right};
	frame.paragraphBackgrounds = {"#f1e2d3"};
	frame.paragraphLineHeights = {1.5};
	frame.paragraphBaseFontSizes = {12};
	TextContainer outer; outer.key = "outer"; outer.appearance.leftPadding = 4; frame.container = outer;
	TableData table; table.columns = 1; table.headerRows = 1; table.cells = {{{{"Editable header"}}}};
	const auto add = [&](int offset, int which) {
		if (which == 0) {
			Block picture {BlockKind::Image, "Group image"}; picture.imageIndex = 0;
			frame.anchoredGroups.insert(offset, {{{BlockKind::Paragraph, "Group text"}, picture}, {{"group", "image/png"}}, {}});
		} else if (which == 1) frame.anchoredTables.insert(offset, table);
		else frame.inlineImages.insert(offset, {{"image", "image/png"}, "Image alt", false, 60, "Caption", TextAlignment::Center, 125, true, "en"});
	};
	const int offset = frame.rootText.indexOf(token);
	add(offset, kind == 3 ? 0 : kind);
	if (placement == 4) add(offset + 1, kind == 3 ? 1 : kind);
	frame.anchors.insert(offset, {"before-object"});
	frame.anchors.insert(frame.rootText.size(), {"story-end"});
	if (offset > 0) {
		frame.characterStyleNames[0] = "Bold";
		frame.characterPositions[0] = TextPosition::Superscript;
		frame.characterTargets[0] = "story-end";
	}
	const auto originalText = frame.rootText;
	const auto originalAnchors = frame.anchors;
	const auto extracted = extractSingleStory({frame}, {}, {{"Bold", InlineKind::Strong}});
	QVERIFY2(extracted.ready(), qPrintable(extracted.detail));
	QCOMPARE(frame.rootText, originalText); QCOMPARE(frame.anchors, originalAnchors);
	QVERIFY(validInternalLinks(extracted.blocks)); QVERIFY(validTextContainers(extracted.blocks));
	QString text; int tables = 0, images = 0, anchors = 0;
	for (const auto& block : extracted.blocks) {
		QVERIFY(!block.text.contains(QChar::ObjectReplacementCharacter));
		QCOMPARE(block.containers.first().key, QString("outer"));
		QCOMPARE(block.containers[1].appearance.backgroundColor, QString("#f1e2d3"));
		if (block.kind == BlockKind::Table) { ++tables; QCOMPARE(block.table.headerRows, 1); QCOMPARE(block.baseFontSize, 0.0); }
		else if (block.kind == BlockKind::Image) { ++images; QVERIFY(block.imageIndex >= 0 && block.imageIndex < extracted.images.size()); QCOMPARE(block.baseFontSize, 0.0); }
		else {
			text += block.text;
			if (!block.text.isEmpty() && block.text != "Group text") {
				QCOMPARE(block.direction, TextDirection::Rtl); QCOMPARE(block.alignment, TextAlignment::Right);
				QCOMPARE(block.lineHeight, 1.5);
				QCOMPARE(block.baseFontSize, 12.0);
			}
		}
		for (const auto& run : block.runs) if (!run.anchor.isEmpty()) ++anchors;
	}
	QCOMPARE(anchors, 2);
	QCOMPARE(tables, (kind == 1 ? (placement == 4 ? 2 : 1) : kind == 3 && placement == 4 ? 1 : 0));
	QCOMPARE(images, kind == 1 ? 0 : (placement == 4 && kind != 3 ? 2 : 1));
	if (offset > 0) {
		QVERIFY(text.startsWith(before));
		QCOMPARE(extracted.blocks.first().runs.first().kind, InlineKind::Strong);
		QCOMPARE(extracted.blocks.first().runs.first().position, TextPosition::Superscript);
		QCOMPARE(extracted.blocks.first().runs.first().internalTarget, QString("story-end"));
	}
	if (placement != 2 && placement != 3) QVERIFY(text.endsWith(after));
	auto spaced = frame; spaced.paragraphMetrics = {{18, 7, -4, 6, 3}};
	const auto withMetrics = extractSingleStory({spaced}, {}, {{"Bold", InlineKind::Strong}});
	QVERIFY2(withMetrics.ready(), qPrintable(withMetrics.detail));
	for (const auto& part : withMetrics.blocks) {
		const auto& box = part.containers.last(); QVERIFY(box.paragraphFlow);
		QCOMPARE(box.margins.leftIndent, 7.0); QCOMPARE(box.margins.rightIndent, 18.0);
		QCOMPARE(box.margins.spaceBefore, 6.0); QCOMPARE(box.margins.spaceAfter, 3.0);
		QCOMPARE(box.margins.firstLineIndent, 0.0);
		QCOMPARE(part.metrics.leftIndent, 0.0); QCOMPARE(part.metrics.rightIndent, 0.0);
		if (part.anchorFragment) QCOMPARE(part.metrics.firstLineIndent, offset > 0 && part.text.startsWith(before) ? -4.0 : 0.0);
	}
	auto bad = frame; bad.paragraphMetrics = {{std::numeric_limits<double>::quiet_NaN(), 0, 0, 0, 0}};
	QCOMPARE(extractSingleStory({bad}, {}, {{"Bold", InlineKind::Strong}}).status, EpubReadingOrder::Status::UnsupportedContent);
	bad = frame; bad.paragraphStyleNames = {"Heading"};
	QCOMPARE(extractSingleStory({bad}, {{"Heading", 1}}, {{"Bold", InlineKind::Strong}}).ready(), kind == 2 || placement != 3);
	bad = frame; bad.characterStyleNames[offset] = "Bold";
	QCOMPARE(extractSingleStory({bad}, {}, {{"Bold", InlineKind::Strong}}).status, EpubReadingOrder::Status::UnsupportedContent);
	for (const double leading : {-1.0, 0.01, 101.0, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
		bad = frame; bad.paragraphLineHeights = {leading};
		QCOMPARE(extractSingleStory({bad}, {}, {{"Bold", InlineKind::Strong}}).status, EpubReadingOrder::Status::UnsupportedContent);
	}
	bad = frame; bad.paragraphLineHeights = {1, 2};
	QCOMPARE(extractSingleStory({bad}, {}, {{"Bold", InlineKind::Strong}}).status, EpubReadingOrder::Status::UnsupportedContent);
	for (double points : {-1.0, 0.01, 1000.01, std::numeric_limits<double>::quiet_NaN(), std::numeric_limits<double>::infinity()}) {
		bad = frame; bad.paragraphBaseFontSizes = {points};
		QCOMPARE(extractSingleStory({bad}, {}, {{"Bold", InlineKind::Strong}}).status, EpubReadingOrder::Status::UnsupportedContent);
	}
	bad = frame; bad.paragraphBaseFontSizes = {12, 24};
	QCOMPARE(extractSingleStory({bad}, {}, {{"Bold", InlineKind::Strong}}).status, EpubReadingOrder::Status::UnsupportedContent);
	Frame follower; follower.id = 1; follower.previousId = 0; frame.nextId = 1; follower.paragraphBaseFontSizes = {12};
	QVERIFY(!extractSingleStory({frame, follower}, {}, {{"Bold", InlineKind::Strong}}).ready());
}

void EpubReadingOrderTests::preservesInlineImagesAndNotesAcrossSplit()
{
	using namespace EpubReadingOrder;
	using namespace EpubExport;
	const QString token(QChar::ObjectReplacementCharacter);
	Frame frame; frame.id = 0; frame.rootText = "A" + token + "1" + token + "B2";
	frame.inlineImages.insert(1, {{"inline", "image/png"}, "Inline image"});
	Block groupedImage {BlockKind::Image, "Group image"}; groupedImage.imageIndex = 0;
	frame.anchoredGroups.insert(3, {{groupedImage, {BlockKind::Paragraph, "Group text"}}, {{"group", "image/png"}}, {}});
	Note first; first.key = "first"; first.label = "1"; first.paragraphs = {{"First note"}};
	Note second; second.key = "second"; second.label = "2"; second.paragraphs = {{"Second note"}};
	frame.noteCalls.insert(2, first); frame.noteCalls.insert(5, second);
	frame.anchors.insert(4, {"after-group"});
	frame.characterTargets = QVector<QString>(frame.rootText.size()); frame.characterTargets[4] = "after-group";
	const auto original = frame.rootText;
	const auto result = extractSingleStory({frame});
	QVERIFY2(result.ready(), qPrintable(result.detail));
	QCOMPARE(result.blocks.size(), 4); QCOMPARE(result.images.size(), 2); QCOMPARE(result.notes.size(), 2);
	QCOMPARE(result.blocks[0].text, "A" + token + "1");
	QCOMPARE(result.blocks[0].runs[1].imageIndex, 0);
	QCOMPARE(result.blocks[0].runs.last().noteTarget, QString("first"));
	QCOMPARE(result.blocks[1].imageIndex, 1);
	QCOMPARE(result.blocks[2].text, QString("Group text"));
	QCOMPARE(result.blocks[3].text, QString("B2"));
	QCOMPARE(result.blocks[3].runs.first().anchor, QString("after-group"));
	QCOMPARE(result.blocks[3].runs.last().noteTarget, QString("second"));
	QVERIFY(validNotes(result.blocks, result.notes)); QVERIFY(validInternalLinks(result.blocks));
	QCOMPARE(frame.rootText, original); QCOMPARE(frame.anchoredGroups[3].blocks[0].imageIndex, 0);
}

void EpubReadingOrderTests::resolvesGroupReferencesAcrossScopes()
{
	using namespace EpubReadingOrder;
	using namespace EpubExport;
	const QString token(QChar::ObjectReplacementCharacter);
	Block target {BlockKind::Paragraph, "Inner destination"};
	InlineRun inner; inner.anchor = "inside";
	target.runs = {inner, {InlineKind::Plain, target.text}};
	Block reference {BlockKind::Paragraph, "Outer destination"};
	reference.runs = {{InlineKind::Strong, reference.text}}; reference.runs[0].internalTarget = "outside";
	Frame first; first.id = 0; first.savedOrder = 1; first.rootText = "Before" + token + "See inside";
	first.anchoredGroups.insert(6, {{target, reference}, {}, {}});
	first.characterTargets = QVector<QString>(first.rootText.size());
	for (int i = 7; i < first.rootText.size(); ++i) first.characterTargets[i] = "inside";
	Frame second; second.id = 1; second.savedOrder = 2; second.rootText = "Outer destination"; second.anchors.insert(0, {"outside"});
	const auto result = extractMixedSavedOrder({first, second}, {});
	QVERIFY2(result.ready(), qPrintable(result.detail)); QVERIFY(validInternalLinks(result.blocks));
	QCOMPARE(result.blocks.size(), 5); QCOMPARE(result.blocks[2].runs[0].internalTarget, QString("outside"));
	QCOMPARE(result.blocks[3].runs[0].internalTarget, QString("inside"));
	auto absent = second; absent.anchors.clear();
	QCOMPARE(extractMixedSavedOrder({first, absent}, {}).status, EpubReadingOrder::Status::UnsupportedContent);
	const auto fragment = extractMixedSavedOrder({first}, {}, {}, {}, true);
	QVERIFY(fragment.ready()); QVERIFY(!validInternalLinks(fragment.blocks)); QVERIFY(validInternalLinks(fragment.blocks, false));
	auto duplicate = second; duplicate.anchors[0].append("inside");
	QCOMPARE(extractMixedSavedOrder({first, duplicate}, {}).status, EpubReadingOrder::Status::UnsupportedContent);
	auto malformed = first; malformed.anchoredGroups[6].blocks[1].runs[0].internalTarget = "bad\nname";
	QCOMPARE(extractMixedSavedOrder({malformed}, {}, {}, {}, true).status, EpubReadingOrder::Status::UnsupportedContent);
	malformed = first; malformed.anchoredGroups[6].blocks[0].runs[0].text = "hidden";
	QCOMPARE(extractMixedSavedOrder({malformed}, {}, {}, {}, true).status, EpubReadingOrder::Status::UnsupportedContent);
	QCOMPARE(first.anchoredGroups[6].blocks[1].runs[0].internalTarget, QString("outside"));
}

QTEST_APPLESS_MAIN(EpubReadingOrderTests)
#include "epubreadingordertests.moc"
