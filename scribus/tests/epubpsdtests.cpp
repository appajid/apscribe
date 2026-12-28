/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#include "epubpsd.h"
#include "epubpsdfixture.h"
#include <QRandomGenerator>
#include <QtTest>

class EpubPsdTests : public QObject
{
	Q_OBJECT
private slots:
	void decodesPlanes_data();
	void decodesPlanes();
	void preservesProfilesAndResources();
	void rejectsUnsafeHeadersAndSections();
	void boundsPackBitsRows();
	void rejectsEveryTruncation();
	void deterministicMutationSmoke();
	void validatesGrayscalePolicy();
	void indexedPalette_data();
	void indexedPalette();
	void validatesIndexedResources();
	void grayProfiles_data();
	void grayProfiles();
	void validatesGrayProfileDirectory();
	void cmykPlanes_data();
	void cmykPlanes();
	void validatesCmykPolicy();
	void validatesPressProfileBounds();
	void grayLutProfiles_data();
	void grayLutProfiles();
	void validatesGrayLutBounds();
	void validatesGrayLabLutBounds();
	void labOutputProfiles_data();
	void labOutputProfiles();
	void validatesLabOutputRange();
	void parametricProfiles_data();
	void parametricProfiles();
	void validatesParametricProfiles();
	void labPlanes_data();
	void labPlanes();
	void validatesLabPolicy();
	void validatesLabProfileStorage();
	void labFloatProfiles_data();
	void labFloatProfiles();
	void rejectsLabFloatProfiles();
	void labFloatCurveSets_data();
	void labFloatCurveSets();
	void rejectsLabFloatCurveSets();
	void repeatedLabCurves_data();
	void repeatedLabCurves();
	void repeatedLabCurveGuards();
	void labAcsProfiles_data();
	void labAcsProfiles();
	void labAcsGuards();
	void zipComposites_data();
	void zipComposites();
	void zipGuards();
	void predictionRows();
	void predictionGuards();
	void higherDepth_data();
	void higherDepth();
	void higherDepthPlain_data();
	void higherDepthPlain();
	void higherDepthPlainGuards();
	void higherDepthGuards();
	void higherDepthVectors();
	void higherDepthGrayPolicy();
	void higherDepthCmyk_data();
	void higherDepthCmyk();
	void higherDepthCmykGuards();
	void higherDepthLab_data();
	void higherDepthLab();
	void higherDepthLabGuards();
};

void EpubPsdTests::decodesPlanes_data()
{
	QTest::addColumn<int>("width"); QTest::addColumn<bool>("rle"); QTest::addColumn<int>("profile"); QTest::addColumn<bool>("grayscale");
	for(bool grayscale : {false,true}) for(int width : {1,2,127,128,129,257}) for(bool rle : {false,true}) for(int profile=0;profile<(grayscale?1:3);++profile)
		QTest::newRow(qPrintable((grayscale ? QString("gray-") : QString())+QString("width%1-rle%2-profile%3").arg(width).arg(rle).arg(profile)))<<width<<rle<<profile<<grayscale;
}

void EpubPsdTests::decodesPlanes()
{
	QFETCH(int,width); QFETCH(bool,rle); QFETCH(int,profile); QFETCH(bool,grayscale);
	const auto image=grayscale ? EpubPsdFixture::grayscalePixels(width,5) : EpubPsdFixture::pixels(width,3);
	const QColorSpace space(profile==2 ? QColorSpace::DisplayP3 : QColorSpace::SRgb);
	const auto resources=profile ? EpubPsdFixture::resource(0x040f,space.iccProfile(),"RGB") : QByteArray();
	const auto bytes=EpubPsdFixture::encode(image,rle,resources,{},grayscale);
	const auto before=bytes; const auto result=EpubPsd::decode(bytes); QVERIFY2(result.ready(),qPrintable(result.detail));
	QCOMPARE(result.grayscale,grayscale);
	auto expected=image; if(profile) expected.setColorSpace(space);
	QCOMPARE(result.image,expected); QCOMPARE(result.image.colorSpace().isValid(),profile!=0);
	if(profile) {QCOMPARE(result.image.colorSpace(),space);QCOMPARE(result.image.convertedToColorSpace(QColorSpace::SRgb),expected.convertedToColorSpace(QColorSpace::SRgb));}
	QCOMPARE(bytes,before);
}

void EpubPsdTests::preservesProfilesAndResources()
{
	const auto pixels=EpubPsdFixture::pixels();
	for(const QByteArray name : {QByteArray(),QByteArray("x"),QByteArray("ab"),QByteArray(255,'n')}) {
		const auto metadata=EpubPsdFixture::resource(0x03f0,"odd",name)+EpubPsdFixture::resource(0x0411,QByteArray(1,1));
		const auto result=EpubPsd::decode(EpubPsdFixture::encode(pixels,true,metadata,QByteArray(8,0)));
		QVERIFY2(result.ready(),qPrintable(result.detail)); QCOMPARE(result.image,pixels); QVERIFY(!result.image.colorSpace().isValid());
	}
	const auto icc=QColorSpace(QColorSpace::SRgb).iccProfile();
	const auto profile=EpubPsdFixture::resource(0x040f,icc);
	for(const auto resources : {profile+profile, EpubPsdFixture::resource(0x040f,"invalid"),
		profile+EpubPsdFixture::resource(0x0411,QByteArray(1,1)), EpubPsdFixture::resource(0x0411,QByteArray(1,2)),
		EpubPsdFixture::resource(0x0411,QByteArray(1,0))+EpubPsdFixture::resource(0x0411,QByteArray(1,0))})
		QVERIFY(!EpubPsd::decode(EpubPsdFixture::encode(pixels,false,resources)).ready());
	for(int field : {0,16,36}) {
		auto bad=icc; bad[field]='X'; QVERIFY(!EpubPsd::decode(EpubPsdFixture::encode(pixels,false,EpubPsdFixture::resource(0x040f,bad))).ready());
	}
	QByteArray excessive; for(int i=0;i<4097;++i) excessive+=EpubPsdFixture::resource(1000,{});
	QVERIFY(!EpubPsd::decode(EpubPsdFixture::encode(pixels,false,excessive)).ready());
}

void EpubPsdTests::rejectsUnsafeHeadersAndSections()
{
	const auto pixels=EpubPsdFixture::pixels(); const auto original=EpubPsdFixture::encode(pixels,false);
	for(int field : {0,4,6,12,22,24}) {auto bad=original;bad[field]^=1; QVERIFY(!EpubPsd::decode(bad).ready());}
	for(int field : {14,18}) for(quint32 value : {quint32(0),quint32(30001),quint32(0xffffffff)}) {
		auto bad=original;EpubPsdFixture::put32(bad,field,value);QVERIFY(!EpubPsd::decode(bad).ready());
	}
	auto huge=original;EpubPsdFixture::put32(huge,14,4001);EpubPsdFixture::put32(huge,18,4000);QVERIFY(!EpubPsd::decode(huge).ready());
	for(int field : {26,30,34}) {auto bad=original;EpubPsdFixture::put32(bad,field,0xffffffff);QVERIFY(!EpubPsd::decode(bad).ready());}
	for(const auto layers : {QByteArray(4,0),QByteArray(8,1),QByteArray("layer data")})
		QVERIFY(!EpubPsd::decode(EpubPsdFixture::encode(pixels,false,{},layers)).ready());
	for(int method : {2,3,255}) {auto bad=original;EpubPsdFixture::put16(bad,38,method);QVERIFY(!EpubPsd::decode(bad).ready());}
	QVERIFY(!EpubPsd::decode(original+"extra").ready());
	QVERIFY(!EpubPsd::decode(QByteArray(EpubPsd::maxInputBytes+1,0)).ready());
	QVERIFY(!EpubPsd::decode(EpubPsdFixture::encode(pixels,false,EpubPsdFixture::resource(0x040f,QByteArray(1024*1024+1,0)))).ready());
	auto badResource=EpubPsdFixture::resource(1000,"x");badResource[0]='X';
	QVERIFY(!EpubPsd::decode(EpubPsdFixture::encode(pixels,false,badResource)).ready());
}

void EpubPsdTests::boundsPackBitsRows()
{
	QImage one(1,1,QImage::Format_RGB32);one.fill(QColor(33,77,121));
	const auto original=EpubPsdFixture::encode(one,true);
	// Three row lengths, then literal/control pairs for the three planes.
	for(char control : {char(1),char(254),char(128)}) {
		auto bad=original;bad[46]=control;QVERIFY(!EpubPsd::decode(bad).ready());
	}
	auto noop=original;noop.insert(46,char(128));EpubPsdFixture::put16(noop,40,3);
	const auto decoded=EpubPsd::decode(noop);QVERIFY(decoded.ready());QCOMPARE(decoded.image,one);
	for(int count : {0,1,3,65535}) {auto bad=original;EpubPsdFixture::put16(bad,40,count);QVERIFY(!EpubPsd::decode(bad).ready());}
	// Each declared row has to decode exactly its own width, not merely the
	// aggregate plane size (the native legacy importer ignores row lengths).
	auto cross=original;EpubPsdFixture::put16(cross,40,3);EpubPsdFixture::put16(cross,42,1);
	QVERIFY(!EpubPsd::decode(cross).ready());
}

void EpubPsdTests::rejectsEveryTruncation()
{
	for(int mode : {1,2,3,4,5,6,7,8,9}) for(bool rle : {false,true}) {
		const auto source=mode==9 ? EpubPsdFixture::encode(EpubPsdFixture::grayscalePixels(),rle,EpubPsdFixture::resource(0x040f,EpubPsdFixture::grayParametricProfile()),{},true)
			: mode==8 ? EpubPsdFixture::encode(EpubPsdFixture::grayscalePixels(),rle,EpubPsdFixture::resource(0x040f,EpubPsdFixture::grayLabOutputProfile()),{},true)
			: mode==7 ? EpubPsdFixture::encode(EpubPsdFixture::grayscalePixels(),rle,EpubPsdFixture::resource(0x040f,EpubPsdFixture::grayLutProfile(256,false,true)),{},true)
			: mode==6 ? EpubPsdFixture::encode(EpubPsdFixture::grayscalePixels(),rle,EpubPsdFixture::resource(0x040f,EpubPsdFixture::grayLutProfile()),{},true)
			: mode==5 ? EpubPsdFixture::cmykEncode(EpubPsdFixture::cmykPixels(),19,11,rle,EpubPsdFixture::cmykProfileScaffold())
			: mode==2 ? EpubPsdFixture::indexedEncode(EpubPsdFixture::indexedPixels(),rle,EpubPsdFixture::indexedMetadata(256,0))
			: EpubPsdFixture::encode(mode==1||mode==4 ? EpubPsdFixture::grayscalePixels() : EpubPsdFixture::pixels(),rle,mode==4 ? EpubPsdFixture::resource(0x040f,EpubPsdFixture::grayProfile()) : EpubPsdFixture::resource(1000,"metadata"),{},mode==1||mode==4);
		for(qsizetype size=0;size<source.size();++size) QVERIFY2(!EpubPsd::decode(source.left(size)).ready(),qPrintable(QString::number(size)));
	}
}

void EpubPsdTests::deterministicMutationSmoke()
{
	QRandomGenerator random(0x50736431);
	for(int mode : {1,2,3,4,5,6,7,8,9}) for(bool rle : {false,true}) {
		const auto source=mode==9 ? EpubPsdFixture::encode(EpubPsdFixture::grayscalePixels(),rle,EpubPsdFixture::resource(0x040f,EpubPsdFixture::grayParametricProfile()),{},true)
			: mode==8 ? EpubPsdFixture::encode(EpubPsdFixture::grayscalePixels(),rle,EpubPsdFixture::resource(0x040f,EpubPsdFixture::grayLabOutputProfile()),{},true)
			: mode==7 ? EpubPsdFixture::encode(EpubPsdFixture::grayscalePixels(),rle,EpubPsdFixture::resource(0x040f,EpubPsdFixture::grayLutProfile(256,false,true)),{},true)
			: mode==6 ? EpubPsdFixture::encode(EpubPsdFixture::grayscalePixels(),rle,EpubPsdFixture::resource(0x040f,EpubPsdFixture::grayLutProfile()),{},true)
			: mode==5 ? EpubPsdFixture::cmykEncode(EpubPsdFixture::cmykPixels(),19,11,rle,EpubPsdFixture::cmykProfileScaffold())
			: mode==2 ? EpubPsdFixture::indexedEncode(EpubPsdFixture::indexedPixels(),rle,EpubPsdFixture::indexedMetadata(256,0))
			: EpubPsdFixture::encode(mode==1||mode==4 ? EpubPsdFixture::grayscalePixels() : EpubPsdFixture::pixels(),rle,mode==4 ? EpubPsdFixture::resource(0x040f,EpubPsdFixture::grayProfile()) : QByteArray(),{},mode==1||mode==4);
		for(int n=0;n<2000;++n) {
			auto input=source;input[int(random.bounded(quint32(input.size())))]^=char(1u<<random.bounded(8u));
			const auto result=EpubPsd::decode(input);
			if(!result.grayIcc.isEmpty()){(void)EpubPsd::grayLut16Problem(result.grayIcc);(void)EpubPsd::grayParametricProblem(result.grayIcc);}
			if(result.ready()) {QVERIFY(result.pixelSize().width()>0);QVERIFY(qint64(result.pixelSize().width())*result.pixelSize().height()<=EpubPsd::maxPixels);}
		}
	}
}
void EpubPsdTests::validatesGrayscalePolicy()
{
	const auto pixels=EpubPsdFixture::grayscalePixels();
	for(bool rle : {false,true}) {
		const auto source=EpubPsdFixture::encode(pixels,rle,{},{},true);
		QCOMPARE(EpubPsd::decode(source).image,pixels);
		for(int channels : {0,2,3,4}) {auto bad=source;EpubPsdFixture::put16(bad,12,channels);QVERIFY(!EpubPsd::decode(bad).ready());}
		const auto profile=QColorSpace(QColorSpace::SRgb).iccProfile();
		for(const auto icc : {profile,QByteArray(128,0)}) {
			const auto tagged=EpubPsd::decode(EpubPsdFixture::encode(pixels,rle,EpubPsdFixture::resource(0x040f,icc),{},true));
			QVERIFY(!tagged.ready());QVERIFY(tagged.detail.contains("ICC profile"));
		}
		for(int flag : {0,1}) {
			const auto untagged=EpubPsd::decode(EpubPsdFixture::encode(pixels,rle,EpubPsdFixture::resource(0x0411,QByteArray(1,char(flag))),{},true));
			QVERIFY(untagged.ready());QCOMPARE(untagged.image,pixels);QVERIFY(!untagged.image.colorSpace().isValid());
		}
	}
}
void EpubPsdTests::indexedPalette_data()
{
	QTest::addColumn<int>("width");QTest::addColumn<bool>("rle");QTest::addColumn<int>("profile");QTest::addColumn<int>("transparent");
	for(int width : {1,2,127,128,129,257})for(bool rle : {false,true})for(int profile : {0,1,2})for(int transparent : {-1,0,255})
		QTest::newRow(qPrintable(QString("width%1-rle%2-profile%3-transparent%4").arg(width).arg(rle).arg(profile).arg(transparent)))<<width<<rle<<profile<<transparent;
}

void EpubPsdTests::indexedPalette()
{
	QFETCH(int,width);QFETCH(bool,rle);QFETCH(int,profile);QFETCH(int,transparent);
	const auto image=EpubPsdFixture::indexedPixels(width,11,256,transparent);
	const QColorSpace space(profile==2 ? QColorSpace::DisplayP3 : QColorSpace::SRgb);
	const auto resources=EpubPsdFixture::indexedMetadata(256,transparent)+(profile ? EpubPsdFixture::resource(0x040f,space.iccProfile()) : QByteArray());
	const auto bytes=EpubPsdFixture::indexedEncode(image,rle,resources),original=bytes;
	const auto result=EpubPsd::decode(bytes);QVERIFY2(result.ready(),qPrintable(result.detail));QVERIFY(!result.grayscale);
	auto expected=image.convertToFormat(transparent>=0 ? QImage::Format_ARGB32 : QImage::Format_RGB32);if(profile)expected.setColorSpace(space);
	QCOMPARE(result.image,expected);QCOMPARE(result.image.hasAlphaChannel(),transparent>=0);
	QCOMPARE(result.image.colorSpace().isValid(),profile!=0);if(profile)QCOMPARE(result.image.colorSpace(),space);
	QCOMPARE(bytes,original);
}

void EpubPsdTests::validatesIndexedResources()
{
	const auto u16=[](quint16 n){QByteArray bytes(2,0);EpubPsdFixture::put16(bytes,0,n);return bytes;};
	for(bool rle : {false,true}) {
		for(int count : {1,2,129,256}) {
			const auto image=EpubPsdFixture::indexedPixels(19,11,count,count-1);
			const auto source=EpubPsdFixture::indexedEncode(image,rle,EpubPsdFixture::indexedMetadata(count,count-1));
			QCOMPARE(EpubPsd::decode(source).image,image.convertToFormat(QImage::Format_ARGB32));
		}
		const auto image=EpubPsdFixture::indexedPixels();const auto good=EpubPsdFixture::indexedEncode(image,rle);
		QVERIFY(EpubPsd::decode(good).ready()); // Absent count means all 256 defined; no transparency assumed.
		for(int bytes : {0,1,767,769,0xffff}) {auto bad=good;EpubPsdFixture::put32(bad,26,bytes);QVERIFY(!EpubPsd::decode(bad).ready());}
		for(int channels : {0,2,3,4}){auto bad=good;EpubPsdFixture::put16(bad,12,channels);QVERIFY(!EpubPsd::decode(bad).ready());}
		for(const auto resources : {
			EpubPsdFixture::resource(0x0416,u16(0)),EpubPsdFixture::resource(0x0416,u16(257)),
			EpubPsdFixture::resource(0x0416,"x"),EpubPsdFixture::resource(0x0417,"xxx"),
			EpubPsdFixture::resource(0x0417,u16(256)),EpubPsdFixture::resource(0x0417,u16(65535)),
			EpubPsdFixture::indexedMetadata(256)+EpubPsdFixture::indexedMetadata(256),
			EpubPsdFixture::indexedMetadata(256,0)+EpubPsdFixture::resource(0x0417,u16(0)),
			EpubPsdFixture::indexedMetadata(2,2), // Undefined transparent entry.
			EpubPsdFixture::indexedMetadata(2), // Pixel references outside its declared palette.
			EpubPsdFixture::resource(0x040f,QByteArray(128,0)),
			EpubPsdFixture::resource(0x040f,QColorSpace(QColorSpace::SRgb).iccProfile())+EpubPsdFixture::resource(0x0411,QByteArray(1,1))})
			QVERIFY(!EpubPsd::decode(EpubPsdFixture::indexedEncode(image,rle,resources)).ready());
		// A shortened table is malformed even when following section bytes exist.
		auto shortPalette=good;shortPalette.remove(30,1);EpubPsdFixture::put32(shortPalette,26,767);QVERIFY(!EpubPsd::decode(shortPalette).ready());
	}
}
void EpubPsdTests::grayProfiles_data()
{
	QTest::addColumn<int>("width");QTest::addColumn<bool>("rle");QTest::addColumn<int>("gamma");QTest::addColumn<bool>("version4");
	for(int width : {1,2,127,128,129,257})for(bool rle : {false,true})for(int gamma : {256,461,563})for(bool version4 : {false,true})
		QTest::newRow(qPrintable(QString("width%1-rle%2-gamma%3-v4%4").arg(width).arg(rle).arg(gamma).arg(version4)))<<width<<rle<<gamma<<version4;
}

void EpubPsdTests::grayProfiles()
{
	QFETCH(int,width);QFETCH(bool,rle);QFETCH(int,gamma);QFETCH(bool,version4);
	const auto image=EpubPsdFixture::grayscalePixels(width,11);const auto profile=EpubPsdFixture::grayProfile(gamma,false,version4);
	const auto source=EpubPsdFixture::encode(image,rle,EpubPsdFixture::resource(0x040f,profile),{},true),before=source;
	const auto result=EpubPsd::decode(source);QVERIFY2(result.ready(),qPrintable(result.detail));
	QCOMPARE(result.image,image);QVERIFY(result.grayscale);QCOMPARE(result.grayIcc,profile);
	QVERIFY(!result.image.colorSpace().isValid()); // Never mislabel RGB-expanded samples with Gray ICC.
	QCOMPARE(source,before);
}

void EpubPsdTests::validatesGrayProfileDirectory()
{
	const auto image=EpubPsdFixture::grayscalePixels();const auto good=EpubPsdFixture::grayProfile();
	for(int fault=0;fault<11;++fault) {
		auto bad=good;
		if(fault==0)EpubPsdFixture::put32(bad,128,4097);
		if(fault==1)EpubPsdFixture::put32(bad,128,0);
		if(fault==2)EpubPsdFixture::put32(bad,136,1);
		if(fault==3)EpubPsdFixture::put32(bad,136,128);
		if(fault==4)EpubPsdFixture::put32(bad,140,0xffffffff);
		if(fault==5)EpubPsdFixture::put32(bad,136,0xfffffffc);
		if(fault==6)EpubPsdFixture::put32(bad,140,7);
		if(fault==7)bad[8]=char(5);
		if(fault==8)bad.replace(16,4,"RGB ");
		if(fault==9)bad.chop(1);
		if(fault==10)bad.replace(144,4,"wtpt");
		QVERIFY(!EpubPsd::decode(EpubPsdFixture::encode(image,true,EpubPsdFixture::resource(0x040f,bad),{},true)).ready());
	}
	for(bool sampled : {false,true}) {
		const auto profile=EpubPsdFixture::grayProfile(563,sampled);
		QVERIFY(EpubPsd::decode(EpubPsdFixture::encode(image,false,EpubPsdFixture::resource(0x040f,profile),{},true)).ready());
	}
	const auto conflicting=EpubPsdFixture::resource(0x040f,good)+EpubPsdFixture::resource(0x0411,QByteArray(1,1));
	QVERIFY(!EpubPsd::decode(EpubPsdFixture::encode(image,false,conflicting,{},true)).ready());
}
void EpubPsdTests::cmykPlanes_data()
{
	QTest::addColumn<int>("width");QTest::addColumn<bool>("rle");QTest::addColumn<bool>("press");
	for(int width : {1,2,127,128,129,257})for(bool rle : {false,true})for(bool press : {false,true})
		QTest::newRow(qPrintable(QString("width%1-rle%2-press%3").arg(width).arg(rle).arg(press)))<<width<<rle<<press;
}

void EpubPsdTests::cmykPlanes()
{
	QFETCH(int,width);QFETCH(bool,rle);QFETCH(bool,press);
	QFile file(press?QFINDTESTDATA("../../resources/profiles/ISOcoated_v2_300_bas.icc"):QFINDTESTDATA("../../resources/profiles/GenericCMYK.icm"));QVERIFY(file.open(QIODevice::ReadOnly));const auto profile=file.readAll();
	if(press){QVERIFY(profile.size()>EpubPsd::maxIccBytes);QVERIFY(profile.size()<EpubPsd::maxCmykIccBytes);}
	const auto pixels=EpubPsdFixture::cmykPixels(width,11);
	const auto source=EpubPsdFixture::cmykEncode(pixels,width,11,rle,profile),before=source;
	const auto result=EpubPsd::decode(source);QVERIFY2(result.ready(),qPrintable(result.detail));
	QVERIFY(result.image.isNull());QVERIFY(!result.grayscale);QVERIFY(result.grayIcc.isEmpty());
	QCOMPARE(result.cmykSamples,pixels);QCOMPARE(result.cmykIcc,profile);QCOMPARE(result.pixelSize(),QSize(width,11));QCOMPARE(source,before);
}

void EpubPsdTests::validatesCmykPolicy()
{
	const auto pixels=EpubPsdFixture::cmykPixels(),profile=EpubPsdFixture::cmykProfileScaffold();
	for(bool rle : {false,true}) {
		const auto good=EpubPsdFixture::cmykEncode(pixels,19,11,rle,profile);
		QVERIFY(EpubPsd::decode(good).ready()); // Storage only; native CMM rejects this scaffold.
		QVERIFY(!EpubPsd::decode(EpubPsdFixture::cmykEncode(pixels,19,11,rle,{})).ready());
		for(int channels : {0,1,3,5,6}){auto bad=good;EpubPsdFixture::put16(bad,12,channels);QVERIFY(!EpubPsd::decode(bad).ready());}
		for(int depth : {1,16,32}){auto bad=good;EpubPsdFixture::put16(bad,22,depth);QVERIFY(!EpubPsd::decode(bad).ready());}
		for(const auto& wrong : {EpubPsdFixture::grayProfile(),QColorSpace(QColorSpace::SRgb).iccProfile(),QByteArray(128,0)})
			QVERIFY(!EpubPsd::decode(EpubPsdFixture::cmykEncode(pixels,19,11,rle,wrong)).ready());
		for(const auto& extra : {EpubPsdFixture::resource(0x0411,QByteArray(1,1)),EpubPsdFixture::resource(0x040f,profile)})
			QVERIFY(!EpubPsd::decode(EpubPsdFixture::cmykEncode(pixels,19,11,rle,profile,extra)).ready());
		auto invalid=profile;EpubPsdFixture::put32(invalid,128,0xffffffff);
		QVERIFY(!EpubPsd::decode(EpubPsdFixture::cmykEncode(pixels,19,11,rle,invalid)).ready());
		QVERIFY(!EpubPsd::decode(EpubPsdFixture::cmykEncode(pixels,19,11,rle,profile,{},QByteArray("layer data"))).ready());
	}
}
void EpubPsdTests::validatesPressProfileBounds()
{
	QCOMPARE(EpubPsd::maxIccBytes,quint32(1048576));QCOMPARE(EpubPsd::maxCmykIccBytes,quint32(2097152));
	QFile file(QFINDTESTDATA("../../resources/profiles/ISOcoated_v2_300_bas.icc"));QVERIFY(file.open(QIODevice::ReadOnly));const auto press=file.readAll();
	// Explicitly marked in-memory QA derivative; original profile/notice files
	// are never edited. Padding does not change colour tables.
	const auto pad=[](QByteArray p,int size){Q_ASSERT(size>=p.size());p+=QByteArray(size-p.size(),0);EpubPsdFixture::put32(p,0,size);p.replace(80,4,"ApsQ");p.replace(84,16,QByteArray(16,0));return p;};
	const auto inks=EpubPsdFixture::cmykPixels();
	for(bool rle : {false,true}) {
		for(int size : {1048576,1048577,2097152}) {
			// Do not truncate a real press profile to manufacture a "valid"
			// fixture: the smaller boundary uses the existing small scaffold.
			const auto profile=pad(size<press.size()?EpubPsdFixture::cmykProfileScaffold():press,size);
			const auto result=EpubPsd::decode(EpubPsdFixture::cmykEncode(inks,19,11,rle,profile));
			QVERIFY2(result.ready(),qPrintable(result.detail));QCOMPARE(result.cmykIcc,profile);QCOMPARE(result.cmykSamples,inks);
		}
		const auto excessive=EpubPsd::decode(EpubPsdFixture::cmykEncode(inks,19,11,rle,pad(press,2097153)));
		QVERIFY(!excessive.ready());QVERIFY(excessive.detail.contains("maximum 2 MiB"));
		const auto gray=pad(EpubPsdFixture::grayProfile(),1048577);
		const auto grayResult=EpubPsd::decode(EpubPsdFixture::encode(EpubPsdFixture::grayscalePixels(),rle,EpubPsdFixture::resource(0x040f,gray),{},true));
		QVERIFY(!grayResult.ready());QVERIFY(grayResult.detail.contains("maximum 1 MiB"));
		const auto rgb=pad(QColorSpace(QColorSpace::SRgb).iccProfile(),1048577);
		const auto rgbResult=EpubPsd::decode(EpubPsdFixture::encode(EpubPsdFixture::pixels(),rle,EpubPsdFixture::resource(0x040f,rgb)));
		QVERIFY(!rgbResult.ready());QVERIFY(rgbResult.detail.contains("maximum 1 MiB"));
		const auto indexedResult=EpubPsd::decode(EpubPsdFixture::indexedEncode(EpubPsdFixture::indexedPixels(),rle,EpubPsdFixture::resource(0x040f,rgb)));
		QVERIFY(!indexedResult.ready());QVERIFY(indexedResult.detail.contains("maximum 1 MiB"));
	}
	const auto full=pad(press,2097152);const int profileResourceBytes=EpubPsdFixture::resource(0x040f,full).size();
	const auto extra=EpubPsdFixture::resource(1000,QByteArray(4*1024*1024-profileResourceBytes-12,0));
	QCOMPARE(profileResourceBytes+extra.size(),4*1024*1024);
	QVERIFY(EpubPsd::decode(EpubPsdFixture::cmykEncode(inks,19,11,false,full,extra)).ready());
	const auto over=EpubPsdFixture::resource(1000,QByteArray(4*1024*1024-profileResourceBytes-10,0));
	const auto resourceResult=EpubPsd::decode(EpubPsdFixture::cmykEncode(inks,19,11,false,full,over));
	QVERIFY(!resourceResult.ready());QVERIFY(resourceResult.detail.contains("exceed 4 MiB"));
}
void EpubPsdTests::grayLutProfiles_data()
{
	QTest::addColumn<int>("width");QTest::addColumn<bool>("rle");QTest::addColumn<int>("gamma");QTest::addColumn<bool>("version4");
	QTest::addColumn<bool>("lab");
	for(int width : {1,2,127,128,129,257})for(bool rle : {false,true})for(int gamma : {256,461,563})for(bool version4 : {false,true})for(bool lab : {false,true})
		QTest::newRow(qPrintable(QString("width%1-rle%2-gamma%3-v4%4-lab%5").arg(width).arg(rle).arg(gamma).arg(version4).arg(lab)))<<width<<rle<<gamma<<version4<<lab;
}
void EpubPsdTests::grayLutProfiles()
{
	QFETCH(int,width);QFETCH(bool,rle);QFETCH(int,gamma);QFETCH(bool,version4);QFETCH(bool,lab);
	const auto pixels=EpubPsdFixture::grayscalePixels(width,11);const auto profile=EpubPsdFixture::grayLutProfile(gamma,version4,lab);
	QVERIFY(EpubPsd::grayLut16Problem(profile).isEmpty());
	const auto bytes=EpubPsdFixture::encode(pixels,rle,EpubPsdFixture::resource(0x040f,profile),{},true),before=bytes;
	const auto result=EpubPsd::decode(bytes);QVERIFY2(result.ready(),qPrintable(result.detail));
	QCOMPARE(result.image,pixels);QCOMPARE(result.grayIcc,profile);QVERIFY(result.grayscale);QCOMPARE(bytes,before);
}
void EpubPsdTests::validatesGrayLutBounds()
{
	const auto original=EpubPsdFixture::grayLutProfile();
	const auto p32=[&](int at){return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(original.constData()+at));};
	const int entry=132+4*12,lut=p32(entry+4);
	QCOMPARE(original.mid(entry,4),QByteArray("A2B1"));
	for(qsizetype size=0;size<original.size();++size)QVERIFY(!EpubPsd::grayLut16Problem(original.left(size)).isEmpty());
	for(int fault=0;fault<23;++fault) {
		auto bad=original;
		if(fault==0)bad.replace(12,4,"mntr");
		if(fault==1)bad.replace(20,4,"RGB ");
		if(fault==2)bad.replace(entry,4,"A2B2");
		if(fault==3)bad.replace(entry-12,4,"D2B1");
		if(fault==4)bad.replace(lut,4,"mft1");
		if(fault==5)bad[lut+4]=1;
		if(fault==6)bad[lut+8]=2;
		if(fault==7)bad[lut+9]=1;
		if(fault==8)bad[lut+10]=1;
		if(fault==9)bad[lut+11]=1;
		if(fault==10)EpubPsdFixture::put32(bad,lut+12,0);
		if(fault==11)EpubPsdFixture::put16(bad,lut+48,1);
		if(fault==12)EpubPsdFixture::put16(bad,lut+48,4097);
		if(fault==13)EpubPsdFixture::put16(bad,lut+50,1);
		if(fault==14)EpubPsdFixture::put16(bad,lut+50,4097);
		if(fault==15)EpubPsdFixture::put32(bad,entry+8,p32(entry+8)-1);
		if(fault==16)EpubPsdFixture::put32(bad,entry+4,0xfffffffc);
		if(fault==17)EpubPsdFixture::put32(bad,128,4097);
		if(fault==18)bad.replace(entry-12,4,"A2B1");
		if(fault==19)bad.replace(16,4,"RGB ");
		if(fault==20)bad[8]=5;
		if(fault==21)bad.replace(36,4,"bad!");
		if(fault==22)EpubPsdFixture::put32(bad,entry+4,132);
		QVERIFY2(!EpubPsd::grayLut16Problem(bad).isEmpty(),qPrintable(QString("fault%1").arg(fault)));
	}
	QRandomGenerator random(0x4c555431);
	for(int n=0;n<4000;++n){auto profile=original;profile[int(random.bounded(quint32(profile.size())))]^=char(1u<<random.bounded(8u));(void)EpubPsd::grayLut16Problem(profile);}
}
void EpubPsdTests::validatesGrayLabLutBounds()
{
	const auto original=EpubPsdFixture::grayLutProfile(256,false,true);
	const int entry=132+4*12,lut=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(original.constData()+entry+4));
	QVERIFY(EpubPsd::grayLut16Problem(original).isEmpty());
	for(qsizetype size=0;size<original.size();++size)QVERIFY(!EpubPsd::grayLut16Problem(original.left(size)).isEmpty());
	for(int inputs : {2,4096})for(int grid : {2,255}) {
		QByteArray table(52+2*inputs+6*grid+12,0);table.replace(0,52,original.mid(lut,52));table[10]=char(grid);EpubPsdFixture::put16(table,48,inputs);
		for(int n=0;n<inputs;++n)EpubPsdFixture::put16(table,52+n*2,qRound(n*65535.0/(inputs-1)));
		for(int n=0;n<grid;++n){const int at=52+2*inputs+n*6;EpubPsdFixture::put16(table,at,qRound(n*65280.0/(grid-1)));EpubPsdFixture::put16(table,at+2,32768);EpubPsdFixture::put16(table,at+4,32768);}
		for(int c=0;c<3;++c)EpubPsdFixture::put16(table,52+2*inputs+6*grid+c*4+2,65535);
		auto profile=original.left(lut)+table;while(profile.size()%4)profile.append(char(0));EpubPsdFixture::put32(profile,0,profile.size());EpubPsdFixture::put32(profile,entry+8,table.size());
		QVERIFY(EpubPsd::grayLut16Problem(profile).isEmpty());
	}
	for(int fault=0;fault<10;++fault) {
		auto profile=original;
		if(fault==0)EpubPsdFixture::put16(profile,lut+570,65281);
		if(fault==1)EpubPsdFixture::put16(profile,lut+570,65535);
		if(fault>=2&&fault<8){const int at=lut+576+(fault-2)*2;EpubPsdFixture::put16(profile,at,(fault%2)?65534:1);}
		if(fault==8)EpubPsdFixture::put16(profile,lut+50,3);
		if(fault==9)profile.replace(20,4,"Luv ");
		if(fault>=3&&fault<8)QVERIFY(EpubPsd::grayLut16Problem(profile).isEmpty()); // Newly supported valid output curves.
		else QVERIFY2(!EpubPsd::grayLut16Problem(profile).isEmpty(),qPrintable(QString("Lab fault%1").arg(fault)));
	}
	QRandomGenerator random(0x4c414231);
	for(int n=0;n<4000;++n){auto profile=original;profile[int(random.bounded(quint32(profile.size())))]^=char(1u<<random.bounded(8u));(void)EpubPsd::grayLut16Problem(profile);}
}
void EpubPsdTests::labOutputProfiles_data()
{
	QTest::addColumn<int>("width");QTest::addColumn<bool>("rle");QTest::addColumn<int>("mode");QTest::addColumn<int>("entries");QTest::addColumn<bool>("version4");
	for(int width : {1,2,127,128,129,257})for(bool rle : {false,true})for(int mode : {0,1,2,3})for(int entries : {2,17,4096})for(bool version4 : {false,true})
		QTest::newRow(qPrintable(QString("width%1-rle%2-mode%3-entries%4-v4%5").arg(width).arg(rle).arg(mode).arg(entries).arg(version4)))<<width<<rle<<mode<<entries<<version4;
}
void EpubPsdTests::labOutputProfiles()
{
	QFETCH(int,width);QFETCH(bool,rle);QFETCH(int,mode);QFETCH(int,entries);QFETCH(bool,version4);
	const auto profile=EpubPsdFixture::grayLabOutputProfile(mode,entries,version4);QVERIFY(EpubPsd::grayLut16Problem(profile).isEmpty());
	const auto pixels=EpubPsdFixture::grayscalePixels(width,11),before=pixels;
	const auto bytes=EpubPsdFixture::encode(pixels,rle,EpubPsdFixture::resource(0x040f,profile),{},true),original=bytes;
	const auto result=EpubPsd::decode(bytes);QVERIFY(result.ready());QCOMPARE(result.image,before);QCOMPARE(result.grayIcc,profile);QCOMPARE(bytes,original);
}
void EpubPsdTests::validatesLabOutputRange()
{
	const auto original=EpubPsdFixture::grayLabOutputProfile();const int entry=180;
	const int at=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(original.constData()+entry+4));
	QVERIFY(EpubPsd::grayLut16Problem(original).isEmpty());
	for(qsizetype size=0;size<original.size();++size)QVERIFY(!EpubPsd::grayLut16Problem(original.left(size)).isEmpty());
	// Interior overshoot must fail even when both endpoints are safe.
	for(int index : {0,1,8,15,16})for(int value : {65281,65535}) {
		auto profile=original;EpubPsdFixture::put16(profile,at+576+index*2,value);QVERIFY(!EpubPsd::grayLut16Problem(profile).isEmpty());
	}
	// The reached CLUT interval may exclude high output-table knots. Check
	// interpolated interval endpoints exactly, not just knot samples.
	auto restricted=original;EpubPsdFixture::put16(restricted,at+564,30000);EpubPsdFixture::put16(restricted,at+570,31000);
	EpubPsdFixture::put16(restricted,at+576,65535);QVERIFY(EpubPsd::grayLut16Problem(restricted).isEmpty());
	auto unsafe=restricted;EpubPsdFixture::put16(unsafe,at+576+7*2,65535);EpubPsdFixture::put16(unsafe,at+576+8*2,65535);QVERIFY(!EpubPsd::grayLut16Problem(unsafe).isEmpty());
	// Constant internal L index exercises a degenerate interval.
	EpubPsdFixture::put16(restricted,at+564,0);EpubPsdFixture::put16(restricted,at+570,0);QVERIFY(!EpubPsd::grayLut16Problem(restricted).isEmpty());
	EpubPsdFixture::put16(restricted,at+576,65280);QVERIFY(EpubPsd::grayLut16Problem(restricted).isEmpty());
	QRandomGenerator random(0x4f555431);
	for(int n=0;n<4000;++n){auto profile=original;profile[int(random.bounded(quint32(profile.size())))]^=char(1u<<random.bounded(8u));(void)EpubPsd::grayLut16Problem(profile);}
}
void EpubPsdTests::parametricProfiles_data()
{
	QTest::addColumn<int>("width");QTest::addColumn<bool>("rle");QTest::addColumn<int>("type");QTest::addColumn<int>("variant");
	for(int width : {1,2,127,128,129,257})for(bool rle : {false,true})for(int type=0;type<5;++type)for(int variant : {0,1})
		QTest::newRow(qPrintable(QString("width%1-rle%2-type%3-variant%4").arg(width).arg(rle).arg(type).arg(variant)))<<width<<rle<<type<<variant;
}
void EpubPsdTests::parametricProfiles()
{
	QFETCH(int,width);QFETCH(bool,rle);QFETCH(int,type);QFETCH(int,variant);
	const auto profile=EpubPsdFixture::grayParametricProfile(type,variant);QVERIFY(EpubPsd::grayParametricProblem(profile).isEmpty());
	const auto pixels=EpubPsdFixture::grayscalePixels(width,11),before=pixels;
	const auto bytes=EpubPsdFixture::encode(pixels,rle,EpubPsdFixture::resource(0x040f,profile),{},true),original=bytes;
	const auto result=EpubPsd::decode(bytes);QVERIFY2(result.ready(),qPrintable(result.detail));QVERIFY(result.grayscale);QCOMPARE(result.image,before);
	QCOMPARE(result.grayIcc,profile);QVERIFY(!result.image.colorSpace().isValid());QCOMPARE(bytes,original);
}
void EpubPsdTests::validatesParametricProfiles()
{
	const auto original=EpubPsdFixture::grayParametricProfile();const int entry=144;
	const int at=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(original.constData()+entry+4));
	for(qsizetype size=0;size<original.size();++size)QVERIFY(!EpubPsd::grayParametricProblem(original.left(size)).isEmpty());
	for(int fault=0;fault<19;++fault){auto bad=original;
		if(fault==0)EpubPsdFixture::put16(bad,at+8,5);
		if(fault==1)EpubPsdFixture::put16(bad,at+8,65535);
		if(fault==2)bad[at+4]=1;
		if(fault==3)bad[at+10]=1;
		if(fault==4)EpubPsdFixture::put32(bad,entry+8,39);
		if(fault==5)EpubPsdFixture::put32(bad,entry+8,41);
		if(fault==6)EpubPsdFixture::put32(bad,entry+8,8);
		if(fault==7)EpubPsdFixture::put32(bad,at+12,0);
		if(fault==8)EpubPsdFixture::put32(bad,at+12,0xffffffff);
		if(fault==9)EpubPsdFixture::put32(bad,at+16,0);
		if(fault==10)EpubPsdFixture::put32(bad,at+16,0xffffffff);
		if(fault==11)EpubPsdFixture::put32(bad,at+28,0xffffffff); // d below -b/a.
		if(fault==12)EpubPsdFixture::put32(bad,128,4097);
		if(fault==13)EpubPsdFixture::put32(bad,128,0);
		if(fault==14)EpubPsdFixture::put32(bad,entry+4,132);
		if(fault==15)EpubPsdFixture::put32(bad,entry+4,0xfffffffc);
		if(fault==16)bad.replace(132,4,"kTRC");
		if(fault==17)EpubPsdFixture::put32(bad,entry+8,0xffffffff);
		if(fault==18)EpubPsdFixture::put32(bad,entry+4,201);
		QVERIFY2(!EpubPsd::grayParametricProblem(bad).isEmpty(),qPrintable(QString("parametric fault%1").arg(fault)));
	}
	for(int type : {3,4}){auto boundary=EpubPsdFixture::grayParametricProfile(type);EpubPsdFixture::put32(boundary,at+20,quint32(qint32(-16384)));
		QVERIFY(EpubPsd::grayParametricProblem(boundary).isEmpty());EpubPsdFixture::put32(boundary,at+28,16383);QVERIFY(!EpubPsd::grayParametricProblem(boundary).isEmpty());}
	// Ordinary curv and LUT policy remains separate. Parametric values above
	// one are legal: the ICC curve domain/range explicitly requires clipping.
	QVERIFY(EpubPsd::grayParametricProblem(EpubPsdFixture::grayProfile()).isEmpty());QVERIFY(EpubPsd::grayParametricProblem(EpubPsdFixture::grayLutProfile()).isEmpty());
	QRandomGenerator random(0x50415231);
	for(int n=0;n<4000;++n){auto profile=original;profile[int(random.bounded(quint32(profile.size())))]^=char(1u<<random.bounded(8u));(void)EpubPsd::grayParametricProblem(profile);}
}
void EpubPsdTests::labPlanes_data()
{
	QTest::addColumn<int>("width");QTest::addColumn<bool>("rle");QTest::addColumn<int>("profile");
	for(int width : {1,2,127,128,129,257})for(bool rle : {false,true})for(int profile : {0,1,2})QTest::newRow(qPrintable(QString("width%1-rle%2-profile%3").arg(width).arg(rle).arg(profile)))<<width<<rle<<profile;
}
void EpubPsdTests::labPlanes()
{
	QFETCH(int,width);QFETCH(bool,rle);QFETCH(int,profile);const auto samples=EpubPsdFixture::labPixels(width,11);
	const auto icc=profile?EpubPsdFixture::labProfileScaffold(profile==2):QByteArray();
	const auto bytes=EpubPsdFixture::labEncode(samples,rle,profile?EpubPsdFixture::resource(0x040f,icc):QByteArray()),before=bytes;const auto result=EpubPsd::decode(bytes);
	QCOMPARE(result.labIcc,icc);
	QVERIFY2(result.ready(),qPrintable(result.detail));QCOMPARE(result.pixelSize(),samples.size());QVERIFY(result.image.isNull());QVERIFY(result.grayIcc.isEmpty());QVERIFY(result.cmykSamples.isEmpty());QVERIFY(!result.grayscale);
	QCOMPARE(result.labSamples.size(),width*11*3);
	for(int y=0;y<11;++y)for(int x=0;x<width;++x){const auto p=samples.pixel(x,y);const int at=(y*width+x)*3;
		QCOMPARE(quint8(result.labSamples[at]),qRed(p));QCOMPARE(quint8(result.labSamples[at+1]),qGreen(p));QCOMPARE(quint8(result.labSamples[at+2]),qBlue(p));}
	QCOMPARE(bytes,before);
}
void EpubPsdTests::validatesLabPolicy()
{
	const auto samples=EpubPsdFixture::labPixels();
	for(bool rle : {false,true}){const auto bytes=EpubPsdFixture::labEncode(samples,rle);
		for(qsizetype size=0;size<bytes.size();++size)QVERIFY(!EpubPsd::decode(bytes.left(size)).ready());
		for(int channels : {0,1,2,4,5}){auto bad=bytes;EpubPsdFixture::put16(bad,12,channels);QVERIFY(!EpubPsd::decode(bad).ready());}
		for(int depth : {1,16,32}){auto bad=bytes;EpubPsdFixture::put16(bad,22,depth);QVERIFY(!EpubPsd::decode(bad).ready());}
		for(const auto profile : {EpubPsdFixture::grayProfile(),QColorSpace(QColorSpace::SRgb).iccProfile()}){
			const auto result=EpubPsd::decode(EpubPsdFixture::labEncode(samples,rle,EpubPsdFixture::resource(0x040f,profile)));QVERIFY(!result.ready());QVERIFY(result.detail.contains("ICC"));}
		QVERIFY(!EpubPsd::decode(EpubPsdFixture::labEncode(samples,rle,{},"layer data")).ready());
		auto extra=bytes+"extra";QVERIFY(!EpubPsd::decode(extra).ready());
		QRandomGenerator random(rle?0x4c414232:0x4c414231);for(int n=0;n<2000;++n){auto input=bytes;input[int(random.bounded(quint32(input.size())))]^=char(1u<<random.bounded(8u));const auto result=EpubPsd::decode(input);if(result.ready())QVERIFY(qint64(result.pixelSize().width())*result.pixelSize().height()<=EpubPsd::maxPixels);}
	}
}
void EpubPsdTests::validatesLabProfileStorage()
{
	const auto samples=EpubPsdFixture::labPixels();const auto profile=EpubPsdFixture::labProfileScaffold();
	for(bool rle : {false,true}){
		const auto source=EpubPsdFixture::labEncode(samples,rle,EpubPsdFixture::resource(0x040f,profile));
		for(qsizetype size=0;size<source.size();++size)QVERIFY(!EpubPsd::decode(source.left(size)).ready());
		for(int fault=0;fault<15;++fault){auto bad=profile;QByteArray extra;
			if(fault==0)EpubPsdFixture::put32(bad,128,4097);
			if(fault==1)EpubPsdFixture::put32(bad,128,0);
			if(fault==2)EpubPsdFixture::put32(bad,136,1);
			if(fault==3)EpubPsdFixture::put32(bad,136,132);
			if(fault==4)EpubPsdFixture::put32(bad,140,0xffffffff);
			if(fault==5)EpubPsdFixture::put32(bad,136,0xfffffffc);
			if(fault==6)bad[8]=5;
			if(fault==7)bad.replace(16,4,"RGB ");
			if(fault==8)bad.replace(36,4,"bad!");
			if(fault==9)bad.chop(1);
			if(fault==10)bad.replace(144,4,"wtpt");
			if(fault==11)extra=EpubPsdFixture::resource(0x040f,bad);
			if(fault==12)extra=EpubPsdFixture::resource(0x0411,QByteArray(1,1));
			if(fault==13)bad.replace(144,4,"D2B1");
			if(fault==14)bad.replace(144,4,"D2B1");
			QVERIFY(!EpubPsd::decode(EpubPsdFixture::labEncode(samples,rle,EpubPsdFixture::resource(0x040f,bad)+extra)).ready());
		}
		QRandomGenerator random(rle?0x4c494332:0x4c494331);for(int n=0;n<2000;++n){auto input=source;input[int(random.bounded(quint32(input.size())))]^=char(1u<<random.bounded(8u));(void)EpubPsd::decode(input);}
	}
	for(int size : {1048576,1048577}){auto padded=profile;padded+=QByteArray(size-padded.size(),0);EpubPsdFixture::put32(padded,0,size);
		const auto result=EpubPsd::decode(EpubPsdFixture::labEncode(samples,false,EpubPsdFixture::resource(0x040f,padded)));QCOMPARE(result.ready(),size==1048576);}
}
void EpubPsdTests::labFloatProfiles_data()
{
	QTest::addColumn<int>("variant");QTest::addColumn<int>("grid");QTest::addColumn<bool>("rle");
	for(int variant=0;variant<4;++variant)for(int grid : {2,3,33})for(bool rle : {false,true})
		QTest::newRow(qPrintable(QString("v%1-grid%2-rle%3").arg(variant).arg(grid).arg(rle)))<<variant<<grid<<rle;
}
void EpubPsdTests::labFloatProfiles()
{
	QFETCH(int,variant);QFETCH(int,grid);QFETCH(bool,rle);
	const auto tag=EpubPsdFixture::labFloatTag(variant,grid);
	const auto profile=EpubPsdFixture::appendIccTag(EpubPsdFixture::labProfileScaffold(true),"D2B1",tag);
	QVERIFY2(EpubPsd::labFloatProblem(profile).isEmpty(),qPrintable(EpubPsd::labFloatProblem(profile)));
	const auto samples=EpubPsdFixture::labPixels();const auto bytes=EpubPsdFixture::labEncode(samples,rle,EpubPsdFixture::resource(0x040f,profile));
	const auto result=EpubPsd::decode(bytes);QVERIFY2(result.ready(),qPrintable(result.detail));QCOMPARE(result.labIcc,profile);QVERIFY(result.image.isNull());
	QCOMPARE(result.labSamples.size(),samples.width()*samples.height()*3);
	for(int y=0;y<samples.height();++y)for(int x=0;x<samples.width();++x)for(int c=0;c<3;++c)
		QCOMPARE(quint8(result.labSamples.at((y*samples.width()+x)*3+c)),quint8(c==0?qRed(samples.pixel(x,y)):c==1?qGreen(samples.pixel(x,y)):qBlue(samples.pixel(x,y))));
}
void EpubPsdTests::rejectsLabFloatProfiles()
{
	const auto base=EpubPsdFixture::labProfileScaffold(true);
	const auto wrap=[&](const QByteArray& tag){return EpubPsdFixture::appendIccTag(base,"D2B1",tag);};
	for(int fault=0;fault<28;++fault){auto tag=EpubPsdFixture::labFloatTag(0);
		if(fault==0)tag.replace(0,4,"mAB ");if(fault==1)tag[4]=1;
		if(fault==2)EpubPsdFixture::put16(tag,8,2);if(fault==3)EpubPsdFixture::put16(tag,10,4);
		if(fault==4)EpubPsdFixture::put32(tag,12,0);if(fault==5)EpubPsdFixture::put32(tag,12,33);
		if(fault==6)EpubPsdFixture::put32(tag,16,25);if(fault==7)EpubPsdFixture::put32(tag,16,16);
		if(fault==8)EpubPsdFixture::put32(tag,20,0xffffffff);if(fault==9)EpubPsdFixture::put32(tag,16,0xfffffffc);
		if(fault==10)tag.replace(24,4,"cvst");if(fault==11)tag[28]=1;
		if(fault==12)EpubPsdFixture::put16(tag,32,2);if(fault==13)EpubPsdFixture::put16(tag,34,2);
		if(fault>=14&&fault<=17)EpubPsdFixture::put32(tag,36,fault==14?0x7fc00000:fault==15?0x7f800000:fault==16?0xff800000:0x7f7fffff);
		if(fault==18)EpubPsdFixture::putFloat(tag,72,1.e11f);
		if(fault>=19){tag=EpubPsdFixture::labFloatTag(1);const int clut=92;
			if(fault==19)tag[clut+12]=1;if(fault==20)tag[clut+12]=34;if(fault==21)tag[clut+15]=1;
			if(fault==22)EpubPsdFixture::put32(tag,clut+28,0x7fc00000);if(fault==23)EpubPsdFixture::putFloat(tag,clut+28,1.e11f);
			if(fault==24)tag.chop(1);if(fault==25)EpubPsdFixture::put32(tag,24,36); // Partial element overlap.
			if(fault==26)EpubPsdFixture::put32(tag,28,12);if(fault==27)tag.replace(clut,4,"bACS");}
		const auto profile=wrap(tag);QVERIFY2(!EpubPsd::labFloatProblem(profile).isEmpty(),qPrintable(QString::number(fault)));
		for(bool rle : {false,true})QVERIFY(!EpubPsd::decode(EpubPsdFixture::labEncode(EpubPsdFixture::labPixels(),rle,EpubPsdFixture::resource(0x040f,profile))).ready());
	}
	const auto tag=EpubPsdFixture::labFloatTag(1),profile=wrap(tag);
	for(int length=0;length<tag.size();++length)QVERIFY(!EpubPsd::labFloatProblem(wrap(tag.left(length))).isEmpty());
	auto v2=profile;v2[8]=2;QVERIFY(!EpubPsd::labFloatProblem(v2).isEmpty());
	// Other intents do not override relative AToB1. Selected bad DToB1 never falls back.
	for(const auto& intent : {QByteArray("D2B0"),QByteArray("D2B2"),QByteArray("D2B3")}){
		const auto other=EpubPsdFixture::appendIccTag(base,intent,"unsupported");QVERIFY(EpubPsd::labFloatProblem(other).isEmpty());}
	// ICC permits sharing exactly the same element storage; process it twice.
	auto shared=EpubPsdFixture::labFloatTag(2);EpubPsdFixture::put32(shared,24,32);QVERIFY(EpubPsd::labFloatProblem(wrap(shared)).isEmpty());
	QByteArray maximal(16+32*8,0);maximal.replace(0,4,"mpet");EpubPsdFixture::put16(maximal,8,3);EpubPsdFixture::put16(maximal,10,3);EpubPsdFixture::put32(maximal,12,32);
	for(int n=0;n<32;++n){EpubPsdFixture::put32(maximal,16+n*8,272);EpubPsdFixture::put32(maximal,20+n*8,60);}maximal+=EpubPsdFixture::floatMatrix(1,1,1,0,0,0);
	QVERIFY(EpubPsd::labFloatProblem(wrap(maximal)).isEmpty());
	auto boundary=EpubPsdFixture::labFloatTag(0);EpubPsdFixture::putFloat(boundary,36,0);EpubPsdFixture::putFloat(boundary,72,1.e10f);QVERIFY(EpubPsd::labFloatProblem(wrap(boundary)).isEmpty());
	EpubPsdFixture::putFloat(boundary,72,std::nextafter(1.e10f,std::numeric_limits<float>::infinity()));QVERIFY(!EpubPsd::labFloatProblem(wrap(boundary)).isEmpty());
	QRandomGenerator random(0x4d504554);for(int n=0;n<6000;++n){auto bad=profile;bad[int(random.bounded(quint32(bad.size())))]^=char(1u<<random.bounded(8u));(void)EpubPsd::labFloatProblem(bad);}
}
void EpubPsdTests::labFloatCurveSets_data()
{
	QTest::addColumn<int>("variant");QTest::addColumn<int>("samples");QTest::addColumn<bool>("rle");
	for(int variant=0;variant<7;++variant)for(int samples : {1,4,4096})for(bool rle : {false,true}){
		if(samples!=4&&variant!=4&&variant!=5)continue;
		QTest::newRow(qPrintable(QString("v%1-samples%2-rle%3").arg(variant).arg(samples).arg(rle)))<<variant<<samples<<rle;}
}
void EpubPsdTests::labFloatCurveSets()
{
	QFETCH(int,variant);QFETCH(int,samples);QFETCH(bool,rle);
	const auto profile=EpubPsdFixture::appendIccTag(EpubPsdFixture::labProfileScaffold(true),"D2B1",EpubPsdFixture::labCurveTag(variant,samples));
	QVERIFY2(EpubPsd::labFloatProblem(profile).isEmpty(),qPrintable(EpubPsd::labFloatProblem(profile)));
	const auto pixels=EpubPsdFixture::labPixels();const auto bytes=EpubPsdFixture::labEncode(pixels,rle,EpubPsdFixture::resource(0x040f,profile));
	const auto result=EpubPsd::decode(bytes);QVERIFY2(result.ready(),qPrintable(result.detail));QCOMPARE(result.labIcc,profile);QVERIFY(result.image.isNull());
	for(int y=0;y<pixels.height();++y)for(int x=0;x<pixels.width();++x)for(int c=0;c<3;++c)
		QCOMPARE(quint8(result.labSamples.at((y*pixels.width()+x)*3+c)),quint8(c==0?qRed(pixels.pixel(x,y)):c==1?qGreen(pixels.pixel(x,y)):qBlue(pixels.pixel(x,y))));
	if(variant>0&&variant<6){const auto curve=EpubPsdFixture::labCurve(variant,samples);double low,high;QVERIFY(EpubPsd::labFloatCurveRange(curve,0,curve.size(),0,1,low,high));
		if(variant<=3){QVERIFY(std::abs(low)<1e-6);QVERIFY(std::abs(high-1)<1e-6);}
		else if(variant==5){QVERIFY(std::abs(low-.2)<1e-6);QVERIFY(std::abs(high-.8)<1e-6);}
		else {QVERIFY(low<=.200001);QVERIFY(high>=.399999);}}
}
void EpubPsdTests::rejectsLabFloatCurveSets()
{
	const auto base=EpubPsdFixture::labProfileScaffold(true);
	const auto wrap=[&](const QByteArray& curve){return EpubPsdFixture::appendIccTag(base,"D2B1",EpubPsdFixture::floatMpet({EpubPsdFixture::floatCurveSet({curve,curve,curve},true)}));};
	for(int fault=0;fault<40;++fault){auto curve=EpubPsdFixture::labCurve(4);
		if(fault==0)curve.replace(0,4,"bad!");if(fault==1)curve[4]=1;if(fault==2)EpubPsdFixture::put16(curve,8,0);if(fault==3)EpubPsdFixture::put16(curve,8,33);if(fault==4)curve[10]=1;
		if(fault==5)EpubPsdFixture::putFloat(curve,16,-std::numeric_limits<float>::min());if(fault==6)EpubPsdFixture::putFloat(curve,16,-1);if(fault==7)EpubPsdFixture::put32(curve,12,0x7fc00000);if(fault==8)EpubPsdFixture::putFloat(curve,12,-1.e11f);
		if(fault==9)curve.replace(20,4,"samf");if(fault==10)curve.replace(76,4,"samf");if(fault==11)curve[24]=1;if(fault==12)curve[30]=1;if(fault==13)EpubPsdFixture::put16(curve,28,3);
		if(fault==14)EpubPsdFixture::put32(curve,32,0x7f800000);if(fault==15)EpubPsdFixture::put32(curve,44,0x7fc00000);
		if(fault==16)curve[52]=1;if(fault==17)EpubPsdFixture::put32(curve,56,0);if(fault==18)EpubPsdFixture::put32(curve,56,4097);if(fault==19)EpubPsdFixture::put32(curve,56,0xffffffff);
		if(fault==20)EpubPsdFixture::put32(curve,60,0x7fc00000);if(fault==21)EpubPsdFixture::put32(curve,68,0xff800000);if(fault==22)EpubPsdFixture::putFloat(curve,68,1.e11f);
		if(fault==23)EpubPsdFixture::putFloat(curve,44,1.e11f);if(fault==24)curve.chop(1);if(fault==25)curve+=QByteArray(4,0);if(fault==26)curve.replace(48,4,"bad!");
		if(fault>=27&&fault<=31){curve=EpubPsdFixture::labCurve(1);if(fault==27)EpubPsdFixture::putFloat(curve,68,-1);if(fault==28)EpubPsdFixture::putFloat(curve,60,-1);if(fault==29)EpubPsdFixture::putFloat(curve,60,33);if(fault==30)EpubPsdFixture::putFloat(curve,60,.5f);if(fault==30)EpubPsdFixture::putFloat(curve,68,-1);if(fault==31)EpubPsdFixture::put32(curve,60,0x7fc00000);}
		if(fault>=32&&fault<=34){curve=EpubPsdFixture::labCurve(2);EpubPsdFixture::putFloat(curve,72,fault==32?-1:0);if(fault==34)EpubPsdFixture::putFloat(curve,64,0);}
		if(fault>=35){curve=EpubPsdFixture::labCurve(3);if(fault==35)EpubPsdFixture::putFloat(curve,64,-2);if(fault==36)EpubPsdFixture::putFloat(curve,64,0);if(fault==37)EpubPsdFixture::putFloat(curve,68,1.e9f);if(fault==38)EpubPsdFixture::put32(curve,76,0x7f800000);if(fault==39)EpubPsdFixture::putFloat(curve,64,1.e11f);}
		const auto profile=wrap(curve);QVERIFY2(!EpubPsd::labFloatProblem(profile).isEmpty(),qPrintable(QString::number(fault)));
		for(bool rle : {false,true})QVERIFY(!EpubPsd::decode(EpubPsdFixture::labEncode(EpubPsdFixture::labPixels(),rle,EpubPsdFixture::resource(0x040f,profile))).ready());
	}
	const auto curve=EpubPsdFixture::labCurve(4);double lo,hi;for(int length=0;length<curve.size();++length)QVERIFY(!EpubPsd::labFloatCurveRange(curve,0,length,0,1,lo,hi));
	for(int fault=0;fault<8;++fault){auto element=EpubPsdFixture::floatCurveSet({curve,curve,curve});
		if(fault==0)EpubPsdFixture::put32(element,12,0);if(fault==1)EpubPsdFixture::put32(element,12,37);if(fault==2)EpubPsdFixture::put32(element,12,0xfffffffc);if(fault==3)EpubPsdFixture::put32(element,16,0xffffffff);
		if(fault==4)EpubPsdFixture::put32(element,20,40);if(fault==5)EpubPsdFixture::put32(element,20,36);if(fault==5)EpubPsdFixture::put32(element,24,curve.size()-4);if(fault==6)EpubPsdFixture::put32(element,16,0);if(fault==7)element.chop(1);
		QVERIFY(!EpubPsd::labFloatProblem(EpubPsdFixture::appendIccTag(base,"D2B1",EpubPsdFixture::floatMpet({element}))).isEmpty());}
	// All segments, not merely current reachable pixels, must have defined math.
	const auto badTail=EpubPsdFixture::floatCurve({0,1},{EpubPsdFixture::floatFormula(0,{.5f,1,0,0}),EpubPsdFixture::floatSamples({.5f,1}),EpubPsdFixture::floatFormula(0,{1,0,0,1})});
	QVERIFY(!EpubPsd::labFloatCurveRange(badTail,0,badTail.size(),.2,.8,lo,hi));
	auto narrow=curve;EpubPsdFixture::putFloat(narrow,16,std::numeric_limits<float>::denorm_min());QVERIFY(!EpubPsd::labFloatCurveRange(narrow,0,narrow.size(),0,1,lo,hi));
	// A non-monotonic sampled interior peak, and an implicit left endpoint,
	// must participate in bounds even when stored endpoints are innocuous.
	QVERIFY(EpubPsd::labFloatCurveRange(curve,0,curve.size(),0,1,lo,hi));QVERIFY(lo<.101&&hi>.899);
	const auto implicit=EpubPsdFixture::floatCurve({0,1},{EpubPsdFixture::floatFormula(0,{1,0,0,.95f}),EpubPsdFixture::floatSamples({.2f}),EpubPsdFixture::floatFormula(0,{1,0,0,.2f})});
	QVERIFY(EpubPsd::labFloatCurveRange(implicit,0,implicit.size(),.1,.9,lo,hi));QVERIFY(hi>.949);
	QList<QByteArray> segments;QList<float> breaks;for(int n=0;n<32;++n){segments<<EpubPsdFixture::floatFormula(0,{1,0,0,.5f});if(n<31)breaks<<float(n);}
	const auto maximal=EpubPsdFixture::floatCurve(breaks,segments);QVERIFY(EpubPsd::labFloatCurveRange(maximal,0,maximal.size(),0,30,lo,hi));
	QVERIFY(EpubPsd::labFloatFormulaBounds(1,{2,1,1,1,0},-1,1,lo,hi));QVERIFY(std::abs(lo)<1e-12);QVERIFY(std::abs(hi-std::log10(2.))<1e-12);
	QVERIFY(!EpubPsd::labFloatFormulaBounds(1,{2,1,1,0,0},-1,1,lo,hi)); // Interior zero, safe-looking endpoints.
	QVERIFY(EpubPsd::labFloatFormulaBounds(2,{-.5,.5,-1,0,1},0,1,lo,hi));QVERIFY(std::abs(lo)<1e-12);QVERIFY(std::abs(hi-.5)<1e-12);
	const auto profile=wrap(curve);QRandomGenerator random(0x43565354);for(int n=0;n<6000;++n){auto bad=profile;bad[int(random.bounded(quint32(bad.size())))]^=char(1u<<random.bounded(8u));(void)EpubPsd::labFloatProblem(bad);}
}
void EpubPsdTests::repeatedLabCurves_data()
{
	QTest::addColumn<int>("variant");QTest::addColumn<int>("samples");QTest::addColumn<bool>("rle");
	for(int variant=0;variant<8;++variant)for(int samples : {1,2,4096})for(bool rle : {false,true}){
		if(samples!=2&&(variant==0||variant==1||variant==6))continue;
		QTest::newRow(qPrintable(QString("v%1-samples%2-rle%3").arg(variant).arg(samples).arg(rle)))<<variant<<samples<<rle;}
}
void EpubPsdTests::repeatedLabCurves()
{
	QFETCH(int,variant);QFETCH(int,samples);QFETCH(bool,rle);
	const auto profile=EpubPsdFixture::appendIccTag(EpubPsdFixture::labProfileScaffold(true),"D2B1",EpubPsdFixture::labRepeatedTag(variant,samples));
	const auto pixels=EpubPsdFixture::labPixels();const auto bytes=EpubPsdFixture::labEncode(pixels,rle,EpubPsdFixture::resource(0x040f,profile));
	const auto result=EpubPsd::decode(bytes);QVERIFY2(result.ready(),qPrintable(result.detail));QCOMPARE(result.labIcc,profile);QVERIFY(result.image.isNull());
	for(int y=0;y<pixels.height();++y)for(int x=0;x<pixels.width();++x)for(int c=0;c<3;++c)
		QCOMPARE(quint8(result.labSamples.at((y*pixels.width()+x)*3+c)),quint8(c==0?qRed(pixels.pixel(x,y)):c==1?qGreen(pixels.pixel(x,y)):qBlue(pixels.pixel(x,y))));
	if(variant!=7){const auto curve=EpubPsdFixture::repeatedLabCurve(variant,samples);double lo,hi;
		QVERIFY(EpubPsd::labFloatCurveRange(curve,0,curve.size(),0,1,lo,hi));QVERIFY(hi<.800001);QVERIFY(lo>.099999);
		QVERIFY(EpubPsd::labFloatCurveRange(curve,0,curve.size(),.5,.5,lo,hi));
		const double expected=variant==5?.2:.5;QVERIFY(std::abs(lo-expected)<1e-6);QVERIFY(std::abs(hi-expected)<1e-6);}
}
void EpubPsdTests::repeatedLabCurveGuards()
{
	const auto base=EpubPsdFixture::labProfileScaffold(true);
	const auto wrap=[&](const QByteArray& curve){return EpubPsdFixture::appendIccTag(base,"D2B1",EpubPsdFixture::floatMpet({EpubPsdFixture::floatCurveSet({curve,curve,curve},true)}));};
	// An empty segment is not a hidden escape from storage/finite-parameter
	// limits; a positive-width neighbor still needs its complete defined domain.
	for(int fault=0;fault<16;++fault){auto curve=EpubPsdFixture::repeatedLabCurve(1);const int dead=84; // Five segments, four breaks; first two parf are28bytes each.
		if(fault==0)EpubPsdFixture::putFloat(curve,20,.25f); // Decrease after repeated half.
		if(fault==1)EpubPsdFixture::put32(curve,20,0x7fc00000);if(fault==2)EpubPsdFixture::put32(curve,20,0x7f800000);
		if(fault==3)curve[dead+4]=1;if(fault==4)EpubPsdFixture::put16(curve,dead+8,3);if(fault==5)curve.replace(dead,4,"bad!");
		if(fault==6)EpubPsdFixture::put32(curve,dead+12,0x7fc00000);if(fault==7)EpubPsdFixture::putFloat(curve,dead+12,33);if(fault==8)EpubPsdFixture::putFloat(curve,dead+24,1.e11f);
		if(fault==9)curve.chop(1);if(fault==10)curve+=QByteArray(4,0);
		if(fault>=11){curve=EpubPsdFixture::repeatedLabCurve(2);if(fault==11)EpubPsdFixture::put32(curve,dead+8,0);if(fault==12)EpubPsdFixture::put32(curve,dead+8,4097);if(fault==13)EpubPsdFixture::put32(curve,dead+12,0x7fc00000);if(fault==14)EpubPsdFixture::putFloat(curve,20,std::nextafter(.5f,0.f));if(fault==15)EpubPsdFixture::putFloat(curve,20,std::nextafter(.5f,1.f));}
		const auto profile=wrap(curve);QVERIFY2(!EpubPsd::labFloatProblem(profile).isEmpty(),qPrintable(QString::number(fault)));
		for(bool rle : {false,true})QVERIFY(!EpubPsd::decode(EpubPsdFixture::labEncode(EpubPsdFixture::labPixels(),rle,EpubPsdFixture::resource(0x040f,profile))).ready());
	}
	const auto curve=EpubPsdFixture::repeatedLabCurve(3);double lo,hi;for(int length=0;length<curve.size();++length)QVERIFY(!EpubPsd::labFloatCurveRange(curve,0,length,0,1,lo,hi));
	// Original duplicate-breakpoint rejection fixture is now an accepted empty
	// sampled segment. Its large samples cannot change the owning endpoint.
	const auto empty=EpubPsdFixture::floatCurve({0,0},{EpubPsdFixture::floatFormula(0,{1,0,0,.2f}),EpubPsdFixture::floatSamples({1.e19f}),EpubPsdFixture::floatFormula(0,{1,0,0,.4f})});
	QVERIFY(EpubPsd::labFloatCurveRange(empty,0,empty.size(),0,0,lo,hi));QVERIFY(std::abs(lo-.2)<1e-6);QVERIFY(std::abs(hi-.2)<1e-6);
	const auto narrow=EpubPsdFixture::floatCurve({0,0,std::numeric_limits<float>::denorm_min()},{EpubPsdFixture::floatFormula(0,{1,0,0,.2f}),EpubPsdFixture::floatSamples({.9f}),EpubPsdFixture::floatSamples({.8f}),EpubPsdFixture::floatFormula(0,{1,0,0,.8f})});
	QVERIFY(!EpubPsd::labFloatCurveRange(narrow,0,narrow.size(),0,1,lo,hi));
	const auto profile=wrap(curve);QRandomGenerator random(0x52505442);for(int n=0;n<6000;++n){auto bad=profile;bad[int(random.bounded(quint32(bad.size())))]^=char(1u<<random.bounded(8u));(void)EpubPsd::labFloatProblem(bad);}
}
void EpubPsdTests::labAcsProfiles_data()
{
	QTest::addColumn<int>("variant");QTest::addColumn<quint32>("signature");QTest::addColumn<bool>("rle");
	for(int variant=0;variant<8;++variant)for(quint32 signature : {0U,0xffffffffU,0x41424344U})for(bool rle : {false,true})
		QTest::newRow(qPrintable(QString("v%1-sig%2-rle%3").arg(variant).arg(signature,8,16,QChar('0')).arg(rle)))<<variant<<signature<<rle;
}
void EpubPsdTests::labAcsProfiles()
{
	QFETCH(int,variant);QFETCH(quint32,signature);QFETCH(bool,rle);
	const auto profile=EpubPsdFixture::appendIccTag(EpubPsdFixture::labProfileScaffold(true),"D2B1",EpubPsdFixture::labAcsTag(variant,signature));
	const auto pixels=EpubPsdFixture::labPixels();const auto bytes=EpubPsdFixture::labEncode(pixels,rle,EpubPsdFixture::resource(0x040f,profile));
	const auto result=EpubPsd::decode(bytes);QVERIFY2(result.ready(),qPrintable(result.detail));QCOMPARE(result.labIcc,profile);QVERIFY(result.image.isNull());
	for(int y=0;y<pixels.height();++y)for(int x=0;x<pixels.width();++x)for(int c=0;c<3;++c)
		QCOMPARE(quint8(result.labSamples.at((y*pixels.width()+x)*3+c)),quint8(c==0?qRed(pixels.pixel(x,y)):c==1?qGreen(pixels.pixel(x,y)):qBlue(pixels.pixel(x,y))));
}
void EpubPsdTests::labAcsGuards()
{
	const auto base=EpubPsdFixture::labProfileScaffold(true),good=EpubPsdFixture::floatAcs(false,0xffffffff);
	const auto wrap=[&](const QByteArray& tag){return EpubPsdFixture::appendIccTag(base,"D2B1",tag);};
	for(bool ending : {false,true})for(int fault=0;fault<14;++fault){auto element=EpubPsdFixture::floatAcs(ending,0x41424344);
		if(fault==0)element[4]=1;if(fault==1)EpubPsdFixture::put16(element,8,2);if(fault==2)EpubPsdFixture::put16(element,10,4);if(fault==3)EpubPsdFixture::put16(element,8,0);
		if(fault==4)element.chop(1);if(fault==5)element.chop(4);if(fault==6)element+=QByteArray(4,0);if(fault==7)element.replace(0,4,"xACS");
		auto tag=EpubPsdFixture::floatMpet({element});if(fault==8)EpubPsdFixture::put32(tag,16,25);if(fault==9)EpubPsdFixture::put32(tag,20,0xffffffff);if(fault==10)EpubPsdFixture::put32(tag,16,0xfffffffc);if(fault==11)EpubPsdFixture::put32(tag,12,33);
		if(fault==12)tag=EpubPsdFixture::floatMpet(QList<QByteArray>(33,element));
		if(fault==13){auto matrix=EpubPsdFixture::floatMatrix(1,1,1,0,0,0);EpubPsdFixture::put32(matrix,12,0x7fc00000);tag=EpubPsdFixture::floatMpet({element,matrix,element});}
		const auto profile=wrap(tag);QVERIFY2(!EpubPsd::labFloatProblem(profile).isEmpty(),qPrintable(QString("%1-%2").arg(ending).arg(fault)));
		for(bool rle : {false,true})QVERIFY(!EpubPsd::decode(EpubPsdFixture::labEncode(EpubPsdFixture::labPixels(),rle,EpubPsdFixture::resource(0x040f,profile))).ready());}
	const auto tag=EpubPsdFixture::floatMpet({good});for(int length=0;length<tag.size();++length)QVERIFY(!EpubPsd::labFloatProblem(wrap(tag.left(length))).isEmpty());
	auto shared=EpubPsdFixture::floatMpet({good,good});EpubPsdFixture::put32(shared,24,32);QVERIFY(EpubPsd::labFloatProblem(wrap(shared)).isEmpty());
	EpubPsdFixture::put32(shared,24,36);QVERIFY(!EpubPsd::labFloatProblem(wrap(shared)).isEmpty());
	const auto maximal=EpubPsdFixture::floatMpet(QList<QByteArray>(32,good));QVERIFY(EpubPsd::labFloatProblem(wrap(maximal)).isEmpty());
	const auto profile=wrap(EpubPsdFixture::labAcsTag());QRandomGenerator random(0x41435350);for(int n=0;n<6000;++n){auto bad=profile;bad[int(random.bounded(quint32(bad.size())))]^=char(1u<<random.bounded(8u));(void)EpubPsd::labFloatProblem(bad);}
}
void EpubPsdTests::zipComposites_data()
{
	QTest::addColumn<int>("mode");QTest::addColumn<int>("width");QTest::addColumn<int>("level");QTest::addColumn<bool>("profile");QTest::addColumn<bool>("alpha");QTest::addColumn<bool>("prediction");
	for(bool prediction:{false,true})for(int mode:{1,2,3,4,9})for(int width:{1,2,127,128,129,257})for(int level:{0,1,9})for(bool profile:{false,true})for(bool alpha:{false,true}) {
		if((mode==4&&!profile)||(alpha&&mode!=2))continue;
		QTest::newRow(qPrintable((prediction?QString("prediction-"):QString())+QString("mode%1-width%2-level%3-profile%4-alpha%5").arg(mode).arg(width).arg(level).arg(profile).arg(alpha)))<<mode<<width<<level<<profile<<alpha<<prediction;
	}
}
void EpubPsdTests::zipComposites()
{
	QFETCH(int,mode);QFETCH(int,width);QFETCH(int,level);QFETCH(bool,profile);QFETCH(bool,alpha);QFETCH(bool,prediction);
	const auto pixels=mode==1?EpubPsdFixture::grayscalePixels(width,5):mode==2?EpubPsdFixture::indexedPixels(width,5,256,alpha?0:-1):mode==9?EpubPsdFixture::labPixels(width,5):EpubPsdFixture::pixels(width,5);
	const auto icc=!profile?QByteArray():mode==1?EpubPsdFixture::grayProfile():mode==4?EpubPsdFixture::cmykProfileScaffold():mode==9?EpubPsdFixture::labProfileScaffold(true):QColorSpace(QColorSpace::DisplayP3).iccProfile();
	const auto resources=profile?EpubPsdFixture::resource(0x040f,icc):QByteArray();
	const auto raw=mode==2?EpubPsdFixture::indexedEncode(pixels,false,EpubPsdFixture::indexedMetadata(256,alpha?0:-1)+resources):mode==4?EpubPsdFixture::cmykEncode(EpubPsdFixture::cmykPixels(width,5),width,5,false,icc):mode==9?EpubPsdFixture::labEncode(pixels,false,resources):EpubPsdFixture::encode(pixels,false,resources,{},mode==1);
	const auto bytes=EpubPsdFixture::zipEncode(raw,level,prediction),before=bytes;const auto result=EpubPsd::decode(bytes),reference=EpubPsd::decode(raw);QVERIFY2(result.ready(),qPrintable(result.detail));QVERIFY(reference.ready());
	QCOMPARE(result.image,reference.image);QCOMPARE(result.image.colorSpace(),reference.image.colorSpace());QCOMPARE(result.grayIcc,reference.grayIcc);QCOMPARE(result.cmykSamples,reference.cmykSamples);QCOMPARE(result.cmykIcc,reference.cmykIcc);QCOMPARE(result.labSamples,reference.labSamples);QCOMPARE(result.labIcc,reference.labIcc);QCOMPARE(result.pixelSize(),QSize(width,5));QCOMPARE(bytes,before);
	if(mode==1||mode==2||mode==3){auto expected=pixels.convertToFormat(QImage::Format_ARGB32);if(profile&&mode!=1)expected.setColorSpace(QColorSpace(QColorSpace::DisplayP3));QCOMPARE(result.image.convertToFormat(QImage::Format_ARGB32),expected);}
}
void EpubPsdTests::zipGuards()
{
	const auto raw=EpubPsdFixture::encode(EpubPsdFixture::pixels(),false),valid=EpubPsdFixture::zipEncode(raw),packed=valid.mid(40);
	for(int length=0;length<valid.size();++length)QVERIFY(!EpubPsd::decode(valid.left(length)).ready());
	for(const auto tail:{QByteArray(1,0),QByteArray("trailing"),packed})QVERIFY(!EpubPsd::decode(valid+tail).ready());
	for(int position:{0,1,2,int(packed.size()-4),int(packed.size()-1)}){auto bad=valid;bad[40+position]^=1;QVERIFY(!EpubPsd::decode(bad).ready());}
	for(int delta:{-1,1,1000}){auto plain=raw.mid(40);plain.resize(plain.size()+delta);QVERIFY(!EpubPsd::decode(valid.left(40)+EpubPsdFixture::zlibBytes(plain)).ready());}
	for(int compression:{4,5,255}){auto bad=valid;EpubPsdFixture::put16(bad,38,compression);QVERIFY(!EpubPsd::decode(bad).ready());}
	// A raw-deflate stream and gzip wrapper must not masquerade as zlib.
	QVERIFY(!EpubPsd::decode(valid.left(40)+packed.mid(2,packed.size()-6)).ready());
	QByteArray gzip;z_stream stream{};QCOMPARE(deflateInit2(&stream,6,Z_DEFLATED,31,8,Z_DEFAULT_STRATEGY),Z_OK);
	const auto plain=raw.mid(40);gzip.resize(compressBound(plain.size())+32);stream.next_in=reinterpret_cast<Bytef*>(const_cast<char*>(plain.constData()));stream.avail_in=plain.size();stream.next_out=reinterpret_cast<Bytef*>(gzip.data());stream.avail_out=gzip.size();QCOMPARE(deflate(&stream,Z_FINISH),Z_STREAM_END);gzip.resize(stream.total_out);QCOMPARE(deflateEnd(&stream),Z_OK);QVERIFY(!EpubPsd::decode(valid.left(40)+gzip).ready());
	const QByteArray dictionary("PSD dictionary");stream={};QCOMPARE(deflateInit(&stream,6),Z_OK);QCOMPARE(deflateSetDictionary(&stream,reinterpret_cast<const Bytef*>(dictionary.constData()),dictionary.size()),Z_OK);
	QByteArray dictPacked(compressBound(plain.size())+32,Qt::Uninitialized);stream.next_in=reinterpret_cast<Bytef*>(const_cast<char*>(plain.constData()));stream.avail_in=plain.size();stream.next_out=reinterpret_cast<Bytef*>(dictPacked.data());stream.avail_out=dictPacked.size();QCOMPARE(deflate(&stream,Z_FINISH),Z_STREAM_END);dictPacked.resize(stream.total_out);QCOMPARE(deflateEnd(&stream),Z_OK);QVERIFY(!EpubPsd::decode(valid.left(40)+dictPacked).ready());
	QByteArray output("stale");for(qsizetype expected:{qsizetype(-1),qsizetype(0),qsizetype(64000001)}){QVERIFY(!PsdZip::inflateComposite(packed,expected,output));QVERIFY(output.isEmpty());}
	QVERIFY(!PsdZip::inflateComposite(QByteArray(128*1024*1024+1,0),3,output));QVERIFY(output.isEmpty());
	const auto bomb=EpubPsdFixture::zlibBytes(QByteArray(8*1024*1024,0));QVERIFY(!PsdZip::inflateComposite(bomb,3,output));QVERIFY(output.isEmpty());
	const QByteArray maximal(64000000,0);QVERIFY(PsdZip::inflateComposite(EpubPsdFixture::zlibBytes(maximal),maximal.size(),output));QCOMPARE(output,maximal);
	QRandomGenerator random(0x5a495050);for(int n=0;n<6000;++n){auto bad=valid;bad[40+int(random.bounded(quint32(packed.size())))]^=char(1u<<random.bounded(8u));(void)EpubPsd::decode(bad);}
}
void EpubPsdTests::predictionRows()
{
	// Hand-authored differences, independent of the fixture encoder: overflow,
	// underflow, high-bit bytes, row/plane resets, and first samples are visible.
	const auto expected=QByteArray::fromHex("fa0aff01" "01ff0080" "0000ffff" "ff00807f");
	auto encoded=QByteArray::fromHex("fa10f502" "01fe0180" "0000ff00" "ff0180ff");
	const auto shared=encoded;QVERIFY(PsdZip::undoPrediction8(encoded,4,4));QCOMPARE(encoded,expected);QCOMPARE(shared,QByteArray::fromHex("fa10f50201fe01800000ff00ff0180ff"));
	auto single=QByteArray::fromHex("00ff0180");QVERIFY(PsdZip::undoPrediction8(single,1,4));QCOMPARE(single,QByteArray::fromHex("00ff0180"));
	QByteArray identity(64000000,0);identity[0]=char(255);QVERIFY(PsdZip::undoPrediction8(identity,1000,64000));QCOMPARE(quint8(identity.at(999)),quint8(255));QCOMPARE(identity.at(1000),char(0));
	for(const auto size:{QPair<qsizetype,qsizetype>(0,1),{-1,1},{1,0},{1,-1},{30001,1},{1,64000001},{30000,std::numeric_limits<qsizetype>::max()},{4,3},{4,5}}){auto bad=expected;QVERIFY(!PsdZip::undoPrediction8(bad,size.first,size.second));QCOMPARE(bad,expected);}
}
void EpubPsdTests::predictionGuards()
{
	const auto raw=EpubPsdFixture::encode(EpubPsdFixture::pixels(),false),valid=EpubPsdFixture::zipEncode(raw,9,true);
	for(int length=0;length<valid.size();++length)QVERIFY(!EpubPsd::decode(valid.left(length)).ready());
	for(int fault=0;fault<12;++fault){auto bad=valid;
		if(fault==0)bad[bad.size()-1]^=1;if(fault==1)bad+='x';if(fault==2)bad+=valid.mid(40);
		if(fault==3)bad=bad.left(40)+EpubPsdFixture::zlibBytes(QByteArray(626,0));if(fault==4)bad=bad.left(40)+EpubPsdFixture::zlibBytes(QByteArray(628,0));
		if(fault==5)bad=bad.left(40)+EpubPsdFixture::zlibBytes(QByteArray(8*1024*1024,0));if(fault==6)EpubPsdFixture::put16(bad,22,16);if(fault==7)EpubPsdFixture::put16(bad,12,4);
		if(fault==8)EpubPsdFixture::put16(bad,4,2);if(fault==9)EpubPsdFixture::put32(bad,18,0);if(fault==10)EpubPsdFixture::put32(bad,18,30001);if(fault==11)bad=bad.left(40)+valid.mid(42,valid.size()-46);
		QVERIFY2(!EpubPsd::decode(bad).ready(),qPrintable(QString::number(fault)));
	}
	QRandomGenerator random(0x50524438);for(int n=0;n<6000;++n){auto bad=valid;bad[40+int(random.bounded(quint32(bad.size()-40)))]^=char(1u<<random.bounded(8u));(void)EpubPsd::decode(bad);}
}
void EpubPsdTests::higherDepth_data()
{
	QTest::addColumn<int>("depth");QTest::addColumn<int>("width");QTest::addColumn<bool>("prediction");QTest::addColumn<bool>("profile");QTest::addColumn<int>("level");QTest::addColumn<bool>("gray");
	for(bool gray:{false,true})for(int depth:{16,32})for(int width:{1,2,127,128,129,257})for(bool prediction:{false,true})for(bool profile:{false,true})for(int level:{0,1,9})
		QTest::newRow(qPrintable((gray?QString("gray-"):QString())+QString("depth%1-width%2-pred%3-profile%4-level%5").arg(depth).arg(width).arg(prediction).arg(profile).arg(level)))<<depth<<width<<prediction<<profile<<level<<gray;
}
void EpubPsdTests::higherDepth()
{
	QFETCH(int,depth);QFETCH(int,width);QFETCH(bool,prediction);QFETCH(bool,profile);QFETCH(int,level);QFETCH(bool,gray);
	const auto space=depth==16?QColorSpace(QColorSpace::DisplayP3):QColorSpace(QColorSpace::DisplayP3).withTransferFunction(QColorSpace::TransferFunction::Linear);
	const auto icc=gray?EpubPsdFixture::grayProfile(depth==32?256:512):space.iccProfile();
	const auto resources=profile?EpubPsdFixture::resource(0x040f,icc):QByteArray();
	const auto bytes=EpubPsdFixture::deepRgbEncode(width,5,depth,prediction,resources,level,{},gray),before=bytes;const auto result=EpubPsd::decode(bytes);QVERIFY2(result.ready(),qPrintable(result.detail));QCOMPARE(result.sourceDepth,depth);QCOMPARE(result.image.size(),QSize(width,5));QCOMPARE(result.grayscale,gray);QCOMPARE(result.grayIcc,gray&&profile?icc:QByteArray());
	QCOMPARE(result.image.colorSpace(),profile?(gray?QColorSpace():space):depth==32?QColorSpace(QColorSpace::SRgbLinear):QColorSpace());
	for(int y=0;y<5;++y)for(int x=0;x<width;++x)for(int c=0;c<3;++c){const quint16 expected=quint16((x*3179+y*12347+(gray?0:c)*19471)%65536);
		if(depth==16){const auto pixel=reinterpret_cast<const QRgba64*>(result.image.constScanLine(y))[x];QCOMPARE(c==0?pixel.red():c==1?pixel.green():pixel.blue(),expected);}
		else QCOMPARE(reinterpret_cast<const float*>(result.image.constScanLine(y))[x*4+c],float(expected)/65535);}
	QCOMPARE(bytes,before);
}
void EpubPsdTests::higherDepthPlain_data()
{
	QTest::addColumn<int>("model");QTest::addColumn<int>("width");QTest::addColumn<bool>("rle");QTest::addColumn<bool>("profile");
	for(int model=0;model<6;++model)for(int width:{1,2,127,128,129,257})for(bool rle:{false,true})for(bool profile:{false,true})
		if(model!=4||profile)QTest::newRow(qPrintable(QString("model%1-width%2-rle%3-profile%4").arg(model).arg(width).arg(rle).arg(profile)))<<model<<width<<rle<<profile;
}

void EpubPsdTests::higherDepthPlain()
{
	QFETCH(int,model);QFETCH(int,width);QFETCH(bool,rle);QFETCH(bool,profile);
	const int depth=model==1||model==3?32:16,channels=model==2||model==3?1:model==4?4:3,height=5;
	QByteArray raw,encoded,icc;
	if(model==4){icc=EpubPsdFixture::cmykProfileScaffold();encoded=EpubPsdFixture::cmyk16Encode(width,height,false,icc);raw.resize(width*height*8);for(int c=0;c<4;++c)for(int y=0;y<height;++y)for(int x=0;x<width;++x)EpubPsdFixture::put16(raw,((c*height+y)*width+x)*2,65535-EpubPsdFixture::cmyk16Ink(x,y,c,width));}
	else if(model==5){icc=profile?EpubPsdFixture::labProfileScaffold():QByteArray();encoded=EpubPsdFixture::lab16Encode(width,height,false,icc);raw.resize(width*height*6);for(int c=0;c<3;++c)for(int y=0;y<height;++y)for(int x=0;x<width;++x)EpubPsdFixture::put16(raw,((c*height+y)*width+x)*2,EpubPsdFixture::lab16Code(x,y,c,width));}
	else{icc=profile?(channels==1?EpubPsdFixture::grayProfile(depth==32?256:512):QColorSpace(depth==32?QColorSpace::SRgbLinear:QColorSpace::DisplayP3).iccProfile()):QByteArray();raw=EpubPsdFixture::deepRgbPlanes(width,height,depth).left(width*height*channels*(depth/8));encoded=EpubPsdFixture::deepRgbEncode(width,height,depth,false,icc.isEmpty()?QByteArray():EpubPsdFixture::resource(0x040f,icc),6,raw,channels==1);}
	const auto bytes=EpubPsdFixture::plainComposite(encoded,raw,rle),before=bytes;const auto result=EpubPsd::decode(bytes),zip=EpubPsd::decode(encoded);QVERIFY2(result.ready(),qPrintable(result.detail));QVERIFY(zip.ready());QCOMPARE(result.sourceDepth,depth);QCOMPARE(result.pixelSize(),QSize(width,height));QCOMPARE(result.image,zip.image);QCOMPARE(result.grayIcc,zip.grayIcc);QCOMPARE(result.cmykSamples,zip.cmykSamples);QCOMPARE(result.labSamples,zip.labSamples);QCOMPARE(result.cmykIcc,zip.cmykIcc);QCOMPARE(result.labIcc,zip.labIcc);
	for(int y=0;y<height;++y)for(int x=0;x<width;++x)for(int c=0;c<channels;++c){
		if(model==4||model==5){quint16 value;const auto& samples=model==4?result.cmykSamples:result.labSamples;std::memcpy(&value,samples.constData()+((y*width+x)*channels+c)*2,2);QCOMPARE(value,model==4?EpubPsdFixture::cmyk16Ink(x,y,c,width):EpubPsdFixture::lab16Code(x,y,c,width));}
		else{const quint16 value=quint16((x*3179+y*12347+c*19471)%65536);if(depth==32)QCOMPARE(reinterpret_cast<const float*>(result.image.constScanLine(y))[x*4+c],float(value)/65535);else{const auto pixel=reinterpret_cast<const QRgba64*>(result.image.constScanLine(y))[x];QCOMPARE(c==0?pixel.red():c==1?pixel.green():pixel.blue(),value);}}
	}
	QCOMPARE(bytes,before);
}

void EpubPsdTests::higherDepthPlainGuards()
{
	for(int depth:{16,32})for(bool rle:{false,true}){
		const auto raw=EpubPsdFixture::deepRgbPlanes(3,2,depth),valid=EpubPsdFixture::plainComposite(EpubPsdFixture::deepRgbEncode(3,2,depth,false),raw,rle);QVERIFY(EpubPsd::decode(valid).ready());
		for(int length=0;length<valid.size();++length)QVERIFY(!EpubPsd::decode(valid.left(length)).ready());QVERIFY(!EpubPsd::decode(valid+'x').ready());
		if(rle)for(int fault=0;fault<7;++fault){auto bad=valid;const int payload=40+12;if(fault==0)EpubPsdFixture::put16(bad,40,0);if(fault==1)EpubPsdFixture::put16(bad,40,65535);if(fault==2)bad[payload]=127;if(fault==3)bad[payload]=char(129);if(fault==4)bad[payload+1]=127;if(fault==5)bad[payload+1]=char(129);if(fault==6){EpubPsdFixture::put16(bad,40,1);bad=bad.left(payload+1);}QVERIFY(!EpubPsd::decode(bad).ready());}
	}
	// Full zero float rows force repeat packets; legal no-ops are bounded.
	const auto raw=QByteArray(3*2*3*4,0);const auto repeated=EpubPsdFixture::plainComposite(EpubPsdFixture::deepRgbEncode(3,2,32,false),raw,true);const auto zero=EpubPsd::decode(repeated);QVERIFY(zero.ready());QCOMPARE(zero.image.pixelColor(2,1),QColor(Qt::black));
}

void EpubPsdTests::higherDepthVectors()
{
	auto words=QByteArray::fromHex("fffa000b7ffb7fff0000ffff0002ffff");QVERIFY(PsdZip::undoPrediction(words,4,2,16));QCOMPARE(words,QByteArray::fromHex("fffa00058000ffff0000ffff00010000"));
	auto floats=QByteArray::fromHex("3f0041800000000080bfc18080000000");QVERIFY(PsdZip::undoPrediction(floats,2,2,32));QCOMPARE(floats,QByteArray::fromHex("3f8000003f000000800000003f800000"));
	for(int depth:{1,8,16,32,64}){auto data=QByteArray(8,0),before=data;QVERIFY(!PsdZip::undoPrediction(data,0,1,depth));QCOMPARE(data,before);QVERIFY(!PsdZip::undoPrediction(data,30000,std::numeric_limits<qsizetype>::max(),depth));QCOMPARE(data,before);}
}
void EpubPsdTests::higherDepthGuards()
{
	for(int depth:{16,32}){const auto valid=EpubPsdFixture::deepRgbEncode(3,2,depth,true);for(int n=0;n<valid.size();++n)QVERIFY(!EpubPsd::decode(valid.left(n)).ready());QVERIFY(!EpubPsd::decode(valid+'x').ready());
		for(int fault=0;fault<8;++fault){auto bad=valid;if(fault==0)bad[bad.size()-1]^=1;if(fault==1)EpubPsdFixture::put16(bad,12,4);if(fault==2)EpubPsdFixture::put16(bad,24,1);if(fault==3)EpubPsdFixture::put16(bad,38,0);if(fault==4)EpubPsdFixture::put32(bad,18,30001);if(fault==5)EpubPsdFixture::put32(bad,18,4000001);if(fault==6)bad=bad.left(40)+EpubPsdFixture::zlibBytes(QByteArray(17*(depth/8),0));if(fault==7)bad=bad.left(40)+EpubPsdFixture::zlibBytes(QByteArray(19*(depth/8),0));QVERIFY(!EpubPsd::decode(bad).ready());}
		// Both sides are legal: assert the precision-buffer pixel cap itself,
		// not a coincidental side limit or compressed-payload mismatch.
		auto excessive=valid;EpubPsdFixture::put32(excessive,14,2000);EpubPsdFixture::put32(excessive,18,2001);
		const auto bounded=EpubPsd::decode(excessive);QVERIFY(!bounded.ready());QVERIFY(bounded.detail.contains("4 million"));
		QRandomGenerator random(0x44455000+depth);for(int n=0;n<3000;++n){auto bad=valid;bad[40+int(random.bounded(quint32(bad.size()-40)))]^=char(1u<<random.bounded(8u));(void)EpubPsd::decode(bad);}
	}
	for(quint32 bits:{0x7fc00000U,0x7f800000U,0xff800000U,0xbf000000U,0x3f800001U}){auto planes=EpubPsdFixture::deepRgbPlanes(3,2,32);EpubPsdFixture::put32(planes,0,bits);QVERIFY(!EpubPsd::decode(EpubPsdFixture::deepRgbEncode(3,2,32,true,{},6,planes)).ready());}
	const auto nonlinear=EpubPsdFixture::resource(0x040f,QColorSpace(QColorSpace::SRgb).iccProfile());QVERIFY(!EpubPsd::decode(EpubPsdFixture::deepRgbEncode(3,2,32,true,nonlinear)).ready());
}
void EpubPsdTests::higherDepthGrayPolicy()
{
	for(bool v4:{false,true}){
		const auto linear=EpubPsdFixture::grayProfile(256,false,v4);QVERIFY(PsdZip::linearGrayProfile(linear));
		for(int fault=0;fault<12;++fault){auto bad=linear;
			if(fault==0)bad.chop(1);if(fault==1)bad.replace(16,4,"RGB ");if(fault==2)bad.replace(20,4,"Lab ");if(fault==3)bad.replace(12,4,"spac");
			if(fault==4)EpubPsdFixture::put32(bad,128,4097);if(fault==5)EpubPsdFixture::put32(bad,148,bad.size());if(fault==6)EpubPsdFixture::put32(bad,152,65535);
			if(fault==7)bad.replace(144,4,"A2B1");if(fault==8)bad.replace(168,4,"D2B1");if(fault==9)bad.replace(168,4,"B2D1");
			if(fault==10)EpubPsdFixture::put16(bad,qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(bad.constData()+148))+12,512);
			if(fault==11)bad.replace(156,4,"kTRC");QVERIFY(!PsdZip::linearGrayProfile(bad));}
	}
	// Explicit identity parametric and zero-count curv encodings.
	auto para=EpubPsdFixture::grayParametricProfile(0);const int at=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(para.constData()+148));EpubPsdFixture::put32(para,at+12,65536);QVERIFY(PsdZip::linearGrayProfile(para));
	auto identity=EpubPsdFixture::grayProfile();const int identityAt=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(identity.constData()+148));EpubPsdFixture::put32(identity,152,12);EpubPsdFixture::put32(identity,identityAt+8,0);QVERIFY(PsdZip::linearGrayProfile(identity));
	for(const auto& profile:{EpubPsdFixture::grayProfile(512),EpubPsdFixture::grayProfile(256,true),EpubPsdFixture::grayLutProfile(),EpubPsdFixture::grayParametricProfile(0)}){
		QVERIFY(!PsdZip::linearGrayProfile(profile));QVERIFY(!EpubPsd::decode(EpubPsdFixture::deepRgbEncode(3,2,32,true,EpubPsdFixture::resource(0x040f,profile),6,{},true)).ready());}
	for(const auto& profile:{identity,para})QVERIFY(EpubPsd::decode(EpubPsdFixture::deepRgbEncode(3,2,32,true,EpubPsdFixture::resource(0x040f,profile),6,{},true)).ready());
	for(int depth:{16,32}){
		const auto valid=EpubPsdFixture::deepRgbEncode(3,2,depth,true,{},6,{},true);
		for(int n=0;n<valid.size();++n)QVERIFY(!EpubPsd::decode(valid.left(n)).ready());
		for(int fault=0;fault<10;++fault){auto bad=valid;
			if(fault==0)bad.chop(1);if(fault==1)bad[bad.size()-1]^=1;if(fault==2)bad+='x';if(fault==3)bad+=valid.mid(40);
			if(fault==4)EpubPsdFixture::put16(bad,12,2);if(fault==5)EpubPsdFixture::put16(bad,24,4);if(fault==6)EpubPsdFixture::put16(bad,38,0);
			if(fault==7){EpubPsdFixture::put32(bad,14,2000);EpubPsdFixture::put32(bad,18,2001);QVERIFY(EpubPsd::decode(bad).detail.contains("4 million"));}
			if(fault==8)bad=bad.left(40)+EpubPsdFixture::zlibBytes(QByteArray(5*(depth/8),0));if(fault==9)bad=bad.left(40)+EpubPsdFixture::zlibBytes(QByteArray(7*(depth/8),0));QVERIFY(!EpubPsd::decode(bad).ready());}
		QRandomGenerator random(0x47524100+depth);for(int n=0;n<3000;++n){auto bad=valid;bad[40+int(random.bounded(quint32(bad.size()-40)))]^=char(1u<<random.bounded(8u));(void)EpubPsd::decode(bad);}
	}
	for(quint32 bits:{0x7fc00000U,0x7f800000U,0xff800000U,0xbf000000U,0x3f800001U}){auto samples=EpubPsdFixture::deepRgbPlanes(3,2,32).left(24);EpubPsdFixture::put32(samples,0,bits);QVERIFY(!EpubPsd::decode(EpubPsdFixture::deepRgbEncode(3,2,32,true,{},6,samples,true)).ready());}
}
void EpubPsdTests::higherDepthCmyk_data()
{
	QTest::addColumn<int>("width");QTest::addColumn<bool>("prediction");QTest::addColumn<bool>("press");QTest::addColumn<int>("level");
	for(int width:{1,2,127,128,129,257})for(bool prediction:{false,true})for(bool press:{false,true})for(int level:{0,1,9})
		QTest::newRow(qPrintable(QString("width%1-pred%2-press%3-level%4").arg(width).arg(prediction).arg(press).arg(level)))<<width<<prediction<<press<<level;
}

void EpubPsdTests::higherDepthCmyk()
{
	QFETCH(int,width);QFETCH(bool,prediction);QFETCH(bool,press);QFETCH(int,level);
	QFile file(press?QFINDTESTDATA("../../resources/profiles/ISOcoated_v2_300_bas.icc"):QFINDTESTDATA("../../resources/profiles/GenericCMYK.icm"));QVERIFY(file.open(QIODevice::ReadOnly));const auto profile=file.readAll();
	const auto bytes=EpubPsdFixture::cmyk16Encode(width,11,prediction,profile,level),before=bytes;
	const auto result=EpubPsd::decode(bytes);QVERIFY2(result.ready(),qPrintable(result.detail));QCOMPARE(result.sourceDepth,16);QCOMPARE(result.pixelSize(),QSize(width,11));QCOMPARE(result.cmykIcc,profile);QVERIFY(result.image.isNull());QVERIFY(!result.grayscale);QVERIFY(result.grayIcc.isEmpty());QCOMPARE(result.cmykSamples.size(),qsizetype(width*11*8));
	for(int y=0;y<11;++y)for(int x=0;x<width;++x)for(int c=0;c<4;++c){quint16 actual;std::memcpy(&actual,result.cmykSamples.constData()+((y*width+x)*4+c)*2,2);QCOMPARE(actual,EpubPsdFixture::cmyk16Ink(x,y,c,width));}
	QCOMPARE(bytes,before);
}

void EpubPsdTests::higherDepthCmykGuards()
{
	const auto profile=EpubPsdFixture::cmykProfileScaffold();
	const auto valid=EpubPsdFixture::cmyk16Encode(3,2,true,profile);
	const int data=40+EpubPsdFixture::resource(0x040f,profile).size();
	for(int n=0;n<valid.size();++n)QVERIFY(!EpubPsd::decode(valid.left(n)).ready());
	QVERIFY(!EpubPsd::decode(EpubPsdFixture::cmyk16Encode(3,2,true,{})).ready());
	for(int fault=0;fault<14;++fault){auto bad=valid;
		if(fault==0)bad.chop(1);if(fault==1)bad[bad.size()-1]^=1;if(fault==2)bad+='x';if(fault==3)bad+=valid.mid(data);
		if(fault==4)EpubPsdFixture::put16(bad,12,5);if(fault==5)EpubPsdFixture::put16(bad,24,9);if(fault==6)EpubPsdFixture::put16(bad,data-2,0);
		if(fault==7){EpubPsdFixture::put32(bad,14,2000);EpubPsdFixture::put32(bad,18,2001);QVERIFY(EpubPsd::decode(bad).detail.contains("4 million"));}
		if(fault==8)bad=bad.left(data)+EpubPsdFixture::zlibBytes(QByteArray(47,0));if(fault==9)bad=bad.left(data)+EpubPsdFixture::zlibBytes(QByteArray(49,0));
		if(fault==10){EpubPsdFixture::put16(bad,22,32);QVERIFY(EpubPsd::decode(bad).detail.contains("32-bit CMYK"));}
		if(fault==11)EpubPsdFixture::put16(bad,data-2,1);if(fault==12)EpubPsdFixture::put32(bad,data-6,8);if(fault==13)EpubPsdFixture::put32(bad,18,30001);QVERIFY(!EpubPsd::decode(bad).ready());
	}
	auto result=EpubPsd::decode(valid);QVERIFY(result.ready());result.cmykSamples.chop(1);QVERIFY(!result.ready());result.cmykSamples.append(char(0));result.sourceDepth=32;QVERIFY(!result.ready());
	QRandomGenerator random(0x434d5931);for(int n=0;n<6000;++n){auto bad=valid;bad[data+int(random.bounded(quint32(bad.size()-data)))]^=char(1u<<random.bounded(8u));(void)EpubPsd::decode(bad);}
}
void EpubPsdTests::higherDepthLab_data()
{
	QTest::addColumn<int>("width");QTest::addColumn<bool>("prediction");QTest::addColumn<int>("profile");QTest::addColumn<int>("level");
	for(int width:{1,2,127,128,129,257})for(bool prediction:{false,true})for(int profile:{0,1,2})for(int level:{0,1,9})
		QTest::newRow(qPrintable(QString("width%1-pred%2-profile%3-level%4").arg(width).arg(prediction).arg(profile).arg(level)))<<width<<prediction<<profile<<level;
}
void EpubPsdTests::higherDepthLab()
{
	QFETCH(int,width);QFETCH(bool,prediction);QFETCH(int,profile);QFETCH(int,level);
	const auto icc=profile?EpubPsdFixture::labProfileScaffold(profile==2):QByteArray();
	const auto bytes=EpubPsdFixture::lab16Encode(width,11,prediction,icc,level),before=bytes;
	const auto result=EpubPsd::decode(bytes);QVERIFY2(result.ready(),qPrintable(result.detail));QCOMPARE(result.sourceDepth,16);QCOMPARE(result.pixelSize(),QSize(width,11));QCOMPARE(result.labIcc,icc);QVERIFY(result.image.isNull());QVERIFY(!result.grayscale);QVERIFY(result.cmykSamples.isEmpty());QVERIFY(result.grayIcc.isEmpty());QCOMPARE(result.labSamples.size(),qsizetype(width*11*6));
	for(int y=0;y<11;++y)for(int x=0;x<width;++x)for(int c=0;c<3;++c){quint16 actual;std::memcpy(&actual,result.labSamples.constData()+((y*width+x)*3+c)*2,2);QCOMPARE(actual,EpubPsdFixture::lab16Code(x,y,c,width));}
	QCOMPARE(bytes,before);
}
void EpubPsdTests::higherDepthLabGuards()
{
	const auto valid=EpubPsdFixture::lab16Encode(3,2,true);
	for(int n=0;n<valid.size();++n)QVERIFY(!EpubPsd::decode(valid.left(n)).ready());
	for(int fault=0;fault<15;++fault){auto bad=valid;
		if(fault==0)bad.chop(1);if(fault==1)bad[bad.size()-1]^=1;if(fault==2)bad+='x';if(fault==3)bad+=valid.mid(40);
		if(fault==4)EpubPsdFixture::put16(bad,12,4);if(fault==5)EpubPsdFixture::put16(bad,24,2);if(fault==6)EpubPsdFixture::put16(bad,38,0);
		if(fault==7){EpubPsdFixture::put32(bad,14,2000);EpubPsdFixture::put32(bad,18,2001);QVERIFY(EpubPsd::decode(bad).detail.contains("4 million"));}
		if(fault==8)bad=bad.left(40)+EpubPsdFixture::zlibBytes(QByteArray(35,0));if(fault==9)bad=bad.left(40)+EpubPsdFixture::zlibBytes(QByteArray(37,0));
		if(fault==10){EpubPsdFixture::put16(bad,22,32);QVERIFY(EpubPsd::decode(bad).detail.contains("32-bit Lab"));}
		if(fault==11)EpubPsdFixture::put16(bad,38,1);if(fault==12)EpubPsdFixture::put32(bad,34,8);if(fault==13)EpubPsdFixture::put32(bad,18,30001);if(fault==14)EpubPsdFixture::put16(bad,22,15);QVERIFY(!EpubPsd::decode(bad).ready());
	}
	QVERIFY(!EpubPsd::decode(EpubPsdFixture::lab16Encode(3,2,true,QColorSpace(QColorSpace::SRgb).iccProfile())).ready());
	auto result=EpubPsd::decode(valid);QVERIFY(result.ready());result.labSamples.chop(1);QVERIFY(!result.ready());result.labSamples.append(char(0));result.sourceDepth=32;QVERIFY(!result.ready());
	QRandomGenerator random(0x4c414231);for(int n=0;n<6000;++n){auto bad=valid;bad[40+int(random.bounded(quint32(bad.size()-40)))]^=char(1u<<random.bounded(8u));(void)EpubPsd::decode(bad);}
}
QTEST_GUILESS_MAIN(EpubPsdTests)
#include "epubpsdtests.moc"
