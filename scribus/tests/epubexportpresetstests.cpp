/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#include "epubexportpresets.h"
#include "epubfixedexportpresets.h"
#include <QJsonArray>
#include <QtTest>

class EpubExportPresetsTests : public QObject
{
	Q_OBJECT
private slots:
	void roundTrip();
	void rejectsMalformedTransactionally();
	void enforcesBounds();
	void storesOnlyReusableSettings();
	void fixedRoundTrip_data();
	void fixedRoundTrip();
	void fixedMalformed_data();
	void fixedMalformed();
	void fixedBoundsAndModeIsolation();
};

void EpubExportPresetsTests::roundTrip()
{
	using namespace EpubExportPresets;
	Preset preset;
	preset.chapterSplit = 3;
	preset.appearance = true;
	preset.paragraphs = {{QStringLiteral("Body"), 0}, {QStringLiteral("శీర్షిక"), 1}, {QStringLiteral("Unset"), -1}};
	preset.characters = {{QStringLiteral("Colour"), 0}, {QStringLiteral("Italic"), 1}, {QStringLiteral("Strong"), 2}, {QStringLiteral("Mask"), -1}};
	const Presets original {{QStringLiteral("తెలుగు & <Neutral>"), preset}};
	Presets decoded;
	const auto json = encode(original);
	QVERIFY(!json.isEmpty());
	QVERIFY(decode(json, decoded));
	QCOMPARE(encode(decoded), json);
	QCOMPARE(decoded.first().chapterSplit, 3);
	QVERIFY(decoded.first().appearance);
	QCOMPARE(decoded.first().paragraphs, preset.paragraphs);
	QCOMPARE(decoded.first().characters, preset.characters);
	QVERIFY(decode(QString(), decoded));
	QVERIFY(decoded.isEmpty());
	QVERIFY(decode(encode({}), decoded));
}

void EpubExportPresetsTests::rejectsMalformedTransactionally()
{
	using namespace EpubExportPresets;
	const QString good = encode({{QStringLiteral("Original"), Preset()}});
	Presets kept;
	QVERIFY(decode(good, kept));
	for (const QString& invalid : {QStringLiteral("{"), QStringLiteral("[]"), QStringLiteral("null"),
		QStringLiteral("{\"version\":true,\"presets\":{}}"), QStringLiteral("{\"version\":1.1,\"presets\":{}}"),
		QStringLiteral("{\"version\":2,\"presets\":{}}"), QStringLiteral("{\"version\":1,\"presets\":[]}")})
	{
		QVERIFY(!decode(invalid, kept));
		QCOMPARE(encode(kept), good);
	}
	const auto base = QJsonDocument::fromJson(good.toUtf8()).object();
	for (const QString& field : {QStringLiteral("chapterSplit"), QStringLiteral("appearance"), QStringLiteral("paragraphs"), QStringLiteral("characters")})
	{
		for (const QJsonValue& invalid : {QJsonValue(), QJsonValue("false"), QJsonValue(QJsonArray())})
		{
			auto root = base;
			auto entries = root.value("presets").toObject();
			auto preset = entries.value("Original").toObject();
			preset.insert(field, invalid);
			entries.insert("Original", preset);
			root.insert("presets", entries);
			QVERIFY(!decode(QString::fromUtf8(QJsonDocument(root).toJson()), kept));
			QCOMPARE(encode(kept), good);
		}
	}
	for (const QJsonValue& invalid : {QJsonValue(true), QJsonValue("1"), QJsonValue(1.5), QJsonValue(-2), QJsonValue(7)})
	{
		auto root = base;
		auto entries = root.value("presets").toObject();
		auto preset = entries.value("Original").toObject();
		preset.insert("paragraphs", QJsonObject {{"Heading", invalid}});
		entries.insert("Original", preset);
		root.insert("presets", entries);
		QVERIFY(!decode(QString::fromUtf8(QJsonDocument(root).toJson()), kept));
		QCOMPARE(encode(kept), good);
	}
}

void EpubExportPresetsTests::enforcesBounds()
{
	using namespace EpubExportPresets;
	for (const QString& name : {QString(), QStringLiteral(" leading"), QStringLiteral("trailing "),
		QStringLiteral("new\nline"), QString(81, QLatin1Char('a')), QString(QChar(0xd800)),
		QString(QChar(0x0085)), QString(QChar(0x009f)), QString(QChar::ObjectReplacementCharacter)})
		QVERIFY(encode({{name, Preset()}}).isEmpty());
	Presets presets;
	for (int index = 0; index < maximumPresets; ++index)
		presets.insert(QString::number(index), Preset());
	QVERIFY(!encode(presets).isEmpty());
	presets.insert(QStringLiteral("Overflow"), Preset());
	QVERIFY(encode(presets).isEmpty());
	Preset preset;
	for (int index = 0; index < maximumStyles; ++index)
		preset.paragraphs.insert(QString::number(index), index % 7);
	QVERIFY(valid(preset));
	preset.paragraphs.insert(QStringLiteral("Overflow"), 0);
	QVERIFY(!valid(preset));
	preset.paragraphs.clear();
	for (int split : {-1, 7})
	{
		preset.chapterSplit = split;
		QVERIFY(encode({{QStringLiteral("Invalid"), preset}}).isEmpty());
	}
	preset.chapterSplit = 1;
	preset.characters.insert(QStringLiteral("Not a heading"), 3);
	QVERIFY(!valid(preset));
	Presets unchanged {{QStringLiteral("Keep"), Preset()}};
	QVERIFY(!decode(QString(maximumJsonSize + 1, QLatin1Char(' ')), unchanged));
	QVERIFY(unchanged.contains(QStringLiteral("Keep")));
}

void EpubExportPresetsTests::storesOnlyReusableSettings()
{
	using namespace EpubExportPresets;
	auto root = QJsonDocument::fromJson(encode({{QStringLiteral("Clean"), Preset()}}).toUtf8()).object();
	auto entries = root.value("presets").toObject();
	auto value = entries.value("Clean").toObject();
	value.insert("path", "/private/publication.epub");
	value.insert("title", "Private publication title");
	value.insert("identifier", "private-identifier");
	value.insert("coverPath", "/private/cover.png");
	entries.insert("Clean", value);
	root.insert("presets", entries);
	Presets decoded;
	QVERIFY(decode(QString::fromUtf8(QJsonDocument(root).toJson()), decoded));
	const auto encoded = encode(decoded);
	QVERIFY(!encoded.contains("private", Qt::CaseInsensitive));
	QCOMPARE(QJsonDocument::fromJson(encoded.toUtf8()).object().value("presets").toObject().value("Clean").toObject().size(), 4);
}

void EpubExportPresetsTests::fixedRoundTrip_data()
{
	QTest::addColumn<int>("progression");QTest::addColumn<int>("spread");QTest::addColumn<int>("orientation");
	for(int p=0;p<2;++p)for(int s=0;s<4;++s)for(int o=0;o<3;++o)QTest::newRow(qPrintable(QStringLiteral("fixed-%1-%2-%3").arg(p).arg(s).arg(o)))<<p<<s<<o;
}
void EpubExportPresetsTests::fixedRoundTrip()
{
	using namespace EpubFixedExportPresets;QFETCH(int,progression);QFETCH(int,spread);QFETCH(int,orientation);
	const auto name=QStringLiteral("తెలుగు & <Facing> \"Pages\"");const Presets original{{name,{progression,spread,orientation}}};
	const auto encoded=encode(original);QVERIFY(!encoded.isEmpty());Presets restored;QVERIFY(decode(encoded,restored));QCOMPARE(encode(restored),encoded);
	QCOMPARE(restored[name].progression,progression);QCOMPARE(restored[name].spread,spread);QCOMPARE(restored[name].orientation,orientation);
	QVERIFY(decode(QString(),restored));QVERIFY(restored.isEmpty());QVERIFY(decode(encode({}),restored));
	const auto root=QJsonDocument::fromJson(encoded.toUtf8()).object();QCOMPARE(root.size(),3);QCOMPARE(root["format"].toString(),QStringLiteral("fixed-layout"));
	QCOMPARE(root["presets"].toObject()[name].toObject().size(),3);
}
void EpubExportPresetsTests::fixedMalformed_data()
{
	QTest::addColumn<QString>("json");using namespace EpubFixedExportPresets;
	for(const QString& json:{QStringLiteral("{"),QStringLiteral("[]"),QStringLiteral("null"),QStringLiteral("true"),QStringLiteral("{\"version\":1}")})QTest::newRow(qPrintable("syntax-"+json))<<json;
	const auto base=QJsonDocument::fromJson(encode({{"Keep",{1,2,2}}}).toUtf8()).object();
	const auto row=[&](const QString& name,const QJsonObject& object){QTest::newRow(qPrintable(name))<<QString::fromUtf8(QJsonDocument(object).toJson(QJsonDocument::Compact));};
	for(const QString& field:{QStringLiteral("version"),QStringLiteral("format"),QStringLiteral("presets")}){
		auto root=base;root.remove(field);row("missing-"+field,root);
		for(const QJsonValue& value:{QJsonValue(),QJsonValue(true),QJsonValue("invalid"),QJsonValue(QJsonArray()),QJsonValue(1.5)}){root=base;root[field]=value;row("root-"+field+"-"+QString::number(static_cast<int>(value.type())),root);}
	}
	for(const QString& field:{QStringLiteral("progression"),QStringLiteral("spread"),QStringLiteral("orientation")}){
		auto fields=base["presets"].toObject()["Keep"].toObject();auto missing=fields;missing.remove(field);auto root=base;root["presets"]=QJsonObject{{"Keep",missing}};row("missing-"+field,root);
		int n=0;for(const QJsonValue& value:{QJsonValue(),QJsonValue(true),QJsonValue("1"),QJsonValue(QJsonArray()),QJsonValue(QJsonObject()),QJsonValue(0.5),QJsonValue(-1),QJsonValue(4)}){auto bad=fields;bad[field]=value;root=base;root["presets"]=QJsonObject{{"Keep",bad}};row(field+"-bad-"+QString::number(n++),root);}
	}
	for(const QString& field:{QStringLiteral("title"),QStringLiteral("author"),QStringLiteral("language"),QStringLiteral("identifier"),QStringLiteral("path"),QStringLiteral("fonts"),QStringLiteral("licence"),QStringLiteral("allowReaderFonts"),QStringLiteral("coverPath"),QStringLiteral("content"),QStringLiteral("readingOrder")}){
		auto fields=base["presets"].toObject()["Keep"].toObject();fields[field]="must-not-load";auto root=base;root["presets"]=QJsonObject{{"Keep",fields}};row("forbidden-"+field,root);
	}
	for(const QString& name:{QString(),QStringLiteral(" leading"),QStringLiteral("trailing "),QStringLiteral("line\nbreak"),QString(81,QLatin1Char('a')),QString(QChar(0x0085)),QString(QChar::ObjectReplacementCharacter)}){
		auto root=base;root["presets"]=QJsonObject{{name,base["presets"].toObject()["Keep"]}};row("name-"+QString::number(name.size())+"-"+QString::number(name.isEmpty()?0:name[0].unicode()),root);
	}
	auto extra=base;extra["fonts"]=true;row("unknown-root-field",extra);
	auto mode=base;mode["format"]="reflowable";row("wrong-mode",mode);
	auto version=base;version["version"]=2;row("future-version",version);
	QTest::newRow("json-size-bound")<<QString(maximumJsonSize+1,QLatin1Char(' '));
	QTest::newRow("utf8-byte-bound")<<QString(maximumJsonSize/2,QChar(0x0c30));
	QTest::newRow("invalid-utf16")<<QString(QChar(0xd800));
}
void EpubExportPresetsTests::fixedMalformed()
{
	using namespace EpubFixedExportPresets;QFETCH(QString,json);
	Presets kept{{"Original",{1,2,2}}};const auto before=encode(kept);QVERIFY(!decode(json,kept));QCOMPARE(encode(kept),before);
}
void EpubExportPresetsTests::fixedBoundsAndModeIsolation()
{
	using namespace EpubFixedExportPresets;Presets values;
	for(int i=0;i<32;++i)values.insert(QString::number(i),{i%2,i%4,i%3});QVERIFY(!encode(values).isEmpty());Presets output;QVERIFY(decode(encode(values),output));QCOMPARE(output.size(),32);
	values.insert("Overflow",{});QVERIFY(encode(values).isEmpty());
	QJsonObject entries;for(int i=0;i<33;++i)entries.insert(QString::number(i),QJsonObject{{"progression",0},{"spread",0},{"orientation",0}});
	const auto oversized=QString::fromUtf8(QJsonDocument(QJsonObject{{"version",1},{"format","fixed-layout"},{"presets",entries}}).toJson());const auto kept=encode(output);QVERIFY(!decode(oversized,output));QCOMPARE(encode(output),kept);
	QVERIFY(!encode({{QString(80,QLatin1Char('a')),{}}}).isEmpty());QVERIFY(encode({{QString(81,QLatin1Char('a')),{}}}).isEmpty());
	for(const Preset& bad:{Preset{-1,0,0},Preset{2,0,0},Preset{0,-1,0},Preset{0,4,0},Preset{0,0,-1},Preset{0,0,3}})QVERIFY(encode({{"Invalid",bad}}).isEmpty());
	QVERIFY(!decode(EpubExportPresets::encode({{"Reflowable",{}}}),output));QCOMPARE(encode(output),kept);
	EpubExportPresets::Presets reflowable{{"Keep",{}}};const auto previous=EpubExportPresets::encode(reflowable);QVERIFY(!EpubExportPresets::decode(kept,reflowable));QCOMPARE(EpubExportPresets::encode(reflowable),previous);
}

QTEST_GUILESS_MAIN(EpubExportPresetsTests)
#include "epubexportpresetstests.moc"
