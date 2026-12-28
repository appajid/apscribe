/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef EPUBPSDFIXTURE_H
#define EPUBPSDFIXTURE_H
#include <QByteArray>
#include <QDataStream>
#include <QIODevice>
#include <QImage>
#include <QtEndian>
#include <cmath>
#include <cstring>
#include <zlib.h>

// Authored synthetic raster/PSD fixtures, not third-party artwork or a PSD encoder API.
namespace EpubPsdFixture
{
inline void put16(QByteArray& b,qsizetype at,quint16 n) { qToBigEndian(n,reinterpret_cast<uchar*>(b.data()+at)); }
inline void put32(QByteArray& b,qsizetype at,quint32 n) { qToBigEndian(n,reinterpret_cast<uchar*>(b.data()+at)); }
inline QByteArray zlibBytes(const QByteArray& plain,int level=6)
{
	uLongf size=compressBound(static_cast<uLong>(plain.size()));QByteArray packed(size,Qt::Uninitialized);
	if(compress2(reinterpret_cast<Bytef*>(packed.data()),&size,reinterpret_cast<const Bytef*>(plain.constData()),static_cast<uLong>(plain.size()),level)!=Z_OK)return {};
	packed.resize(size);return packed;
}
inline QByteArray plainComposite(const QByteArray& headerSource,const QByteArray& planes,bool rle)
{
	// Trusted independent fixture packer. PackBits operates on byte rows,
	// including no-ops, 128-byte literals and repeated byte packets.
	qsizetype at=26;for(int section=0;section<3;++section){const auto size=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(headerSource.constData()+at));at+=4+size;}
	const int width=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(headerSource.constData()+18));
	const int height=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(headerSource.constData()+14));
	const int channels=qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(headerSource.constData()+12));
	const int depth=qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(headerSource.constData()+22));
	const int rowBytes=width*(depth/8),rows=height*channels;Q_ASSERT(planes.size()==rowBytes*rows);
	auto result=headerSource.left(at+2);put16(result,at,rle?1:0);if(!rle)return result+planes;
	QByteArray lengths(rows*2,Qt::Uninitialized),payload;
	for(int row=0;row<rows;++row){const auto data=planes.mid(row*rowBytes,rowBytes);QByteArray packed(1,char(128));int pos=0;
		while(pos<rowBytes){int repeat=1;while(repeat<128&&pos+repeat<rowBytes&&data[pos+repeat]==data[pos])++repeat;
			if(repeat>=3){packed+=char(257-repeat);packed+=data[pos];pos+=repeat;continue;}
			const int start=pos++;while(pos<rowBytes&&pos-start<128){if(pos+2<rowBytes&&data[pos]==data[pos+1]&&data[pos]==data[pos+2])break;++pos;}
			packed+=char(pos-start-1);packed+=data.mid(start,pos-start);
		}
		Q_ASSERT(packed.size()<=65535);put16(lengths,row*2,quint16(packed.size()));payload+=packed;
	}
	return result+lengths+payload;
}
inline QByteArray plainComposite(const QByteArray& zipSource,bool rle)
{
	qsizetype at=26;for(int section=0;section<3;++section){const auto size=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(zipSource.constData()+at));at+=4+size;}
	Q_ASSERT(qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(zipSource.constData()+at))==2);
	const auto word=[&](int offset){return qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(zipSource.constData()+offset));};
	const auto dword=[&](int offset){return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(zipSource.constData()+offset));};
	uLongf size=uLongf(dword(14))*dword(18)*word(12)*(word(22)/8);QByteArray planes(qsizetype(size),Qt::Uninitialized);
	const int code=uncompress(reinterpret_cast<Bytef*>(planes.data()),&size,reinterpret_cast<const Bytef*>(zipSource.constData()+at+2),uLong(zipSource.size()-at-2));
	Q_ASSERT(code==Z_OK&&qsizetype(size)==planes.size());Q_UNUSED(code);
	return plainComposite(zipSource,planes,rle);
}
inline QByteArray zipEncode(const QByteArray& raw,int level=6,bool prediction=false)
{
	// Trusted fixture sections only; compression 0 was authored by this fixture.
	qsizetype at=26;for(int section=0;section<3;++section){const auto size=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(raw.constData()+at));at+=4+size;}
	Q_ASSERT(qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(raw.constData()+at))==0);
	auto plain=raw.mid(at+2);
	if(prediction){
		const qsizetype width=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(raw.constData()+18));
		auto deltas=plain;
		for(qsizetype n=0;n<plain.size();++n)if(n%width)deltas[n]=char((unsigned(quint8(plain.at(n)))+256-quint8(plain.at(n-1)))%256);
		plain=deltas;
	}
	auto result=raw.left(at+2);put16(result,at,prediction?3:2);return result+zlibBytes(plain,level);
}
inline QImage pixels(int width=19,int height=11)
{
	QImage image(width,height,QImage::Format_RGB32);
	for(int y=0;y<height;++y) for(int x=0;x<width;++x)
		image.setPixelColor(x,y,QColor(x<width/2 ? 30 : (x*29+y*17)%256,(x*13+y*31)%256,y<height/2 ? 205 : 70));
	return image;
}
inline QByteArray deepRgbPlanes(int width,int height,int depth)
{
	QByteArray bytes(width*height*3*(depth/8),Qt::Uninitialized);
	for(int c=0;c<3;++c)for(int y=0;y<height;++y)for(int x=0;x<width;++x){const auto n=(c*height+y)*width+x;
		const quint16 value=quint16((x*3179+y*12347+c*19471)%65536);
		if(depth==16)put16(bytes,n*2,value);
		else{const float sample=float(value)/65535;quint32 bits;std::memcpy(&bits,&sample,4);put32(bytes,n*4,bits);}
	}
	return bytes;
}
inline QByteArray deepRgbEncode(int width,int height,int depth,bool prediction,const QByteArray& resources={},int level=6,const QByteArray& customPlanes={},bool grayscale=false)
{
	// Independent forward predictor: differences of original words/row bytes.
	const int channels=grayscale?1:3;
	const auto raw=customPlanes.isEmpty()?deepRgbPlanes(width,height,depth).left(width*height*channels*(depth/8)):customPlanes;auto encoded=raw;
	if(prediction&&depth==16)for(int row=0;row<height*channels;++row)for(int x=1;x<width;++x){const int at=(row*width+x)*2;put16(encoded,at,quint16(qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(raw.constData()+at))-qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(raw.constData()+at-2))));}
	if(prediction&&depth==32)for(int row=0;row<height*channels;++row){QByteArray shuffled(width*4,Qt::Uninitialized);for(int byte=0;byte<4;++byte)for(int x=0;x<width;++x)shuffled[byte*width+x]=raw.at(row*width*4+x*4+byte);
		for(int n=0;n<width*4;++n)encoded[row*width*4+n]=n?char(quint8(shuffled.at(n))-quint8(shuffled.at(n-1))):shuffled.at(0);}
	QByteArray header;QDataStream out(&header,QIODevice::WriteOnly);out.setByteOrder(QDataStream::BigEndian);out.writeRawData("8BPS",4);out<<quint16(1);out.writeRawData(QByteArray(6,0).constData(),6);
	out<<quint16(channels)<<quint32(height)<<quint32(width)<<quint16(depth)<<quint16(grayscale?1:3)<<quint32(0)<<quint32(resources.size());out.writeRawData(resources.constData(),resources.size());out<<quint32(0)<<quint16(prediction?3:2);
	return header+zlibBytes(encoded,level);
}
inline QByteArray resource(quint16 id,const QByteArray& data,const QByteArray& name={})
{
	QByteArray bytes; QDataStream out(&bytes,QIODevice::WriteOnly); out.setByteOrder(QDataStream::BigEndian);
	out.writeRawData("8BIM",4); out<<id<<quint8(name.size()); out.writeRawData(name.constData(),name.size());
	if((name.size()+1)%2)out<<quint8(0);
	out<<quint32(data.size()); out.writeRawData(data.constData(),data.size()); if(data.size()%2)out<<quint8(0);
	return bytes;
}
inline QImage grayscalePixels(int width=19,int height=11)
{
	QImage image(width,height,QImage::Format_RGB32);
	for(int y=0;y<height;++y) for(int x=0;x<width;++x) {
		const int value=x<width/2 ? (y%4==0 ? 0 : y%4==1 ? 1 : y%4==2 ? 128 : 255) : (x*29+y*53)%256;
		image.setPixelColor(x,y,QColor(value,value,value));
	}
	return image;
}
inline QByteArray grayProfile(quint16 gammaFixed=256,bool sampled=false,bool version4=false)
{
	// Authored ICC v2 display fixture with D50 white, kTRC, description and
	// copyright. The same description deliberately accompanies different curves.
	QByteArray white(20,0);white.replace(0,4,"XYZ ");put32(white,8,63190);put32(white,12,65536);put32(white,16,54061);
	QByteArray curve(sampled?46:14,0);curve.replace(0,4,"curv");put32(curve,8,sampled?17:1);
	if(sampled)for(int n=0;n<17;++n)put16(curve,12+n*2,quint16(std::lround(std::pow(n/16.0,gammaFixed/256.0)*65535)));
	else put16(curve,12,gammaFixed);
	const QByteArray name("Apscribe synthetic Gray");QByteArray desc(90+name.size()+1,0);desc.replace(0,4,"desc");put32(desc,8,name.size()+1);desc.replace(12,name.size(),name);
	const QByteArray credit("Authored Apscribe QA fixture");QByteArray copyright=QByteArray("text",4)+QByteArray(4,0)+credit+QByteArray(1,0);
	if(version4) {
		const auto mluc=[](const QByteArray& text){QByteArray bytes(28+text.size()*2,0);bytes.replace(0,4,"mluc");put32(bytes,8,1);put32(bytes,12,12);bytes.replace(16,4,"enUS");put32(bytes,20,text.size()*2);put32(bytes,24,28);for(int n=0;n<text.size();++n)put16(bytes,28+n*2,quint8(text.at(n)));return bytes;};
		desc=mluc(name);copyright=mluc(credit);
	}
	const QList<QByteArray> names{"wtpt","kTRC","desc","cprt"},values{white,curve,desc,copyright};
	QByteArray result(180,0);put32(result,8,version4?0x04400000:0x02100000);result.replace(12,4,"mntr");result.replace(16,4,"GRAY");result.replace(20,4,"XYZ ");
	put16(result,24,2026);put16(result,26,11);put16(result,28,30);result.replace(36,4,"acsp");put32(result,64,1);
	put32(result,68,63190);put32(result,72,65536);put32(result,76,54061);put32(result,128,4);
	for(int n=0;n<4;++n){result.replace(132+n*12,4,names[n]);put32(result,136+n*12,result.size());put32(result,140+n*12,values[n].size());result+=values[n];while(result.size()%4)result.append(char(0));}
	put32(result,0,result.size());return result;
}
inline QByteArray grayParametricProfile(int type=4,int variant=0)
{
	// Authored v4 parametric families; all coefficients are exact dyadic
	// values so analytic tests need no inference from serialized curve data.
	const double gamma=variant?3:2;
	QList<double> parameters;
	if(type==0)parameters={gamma};
	if(type==1)parameters={gamma,variant?1.125:1,-0.125};
	if(type==2)parameters={gamma,variant?1:0.875,-0.125,0.0625};
	if(type==3)parameters={gamma,1,0,variant?0.0625:0.25,0.25};
	if(type==4)parameters={gamma,1,0,variant?0.0625:0.25,0.25,variant?0.03125:0.0625,variant?0.03125:0.0625};
	QByteArray curve(12+parameters.size()*4,0);curve.replace(0,4,"para");put16(curve,8,type);
	for(int n=0;n<parameters.size();++n)put32(curve,12+n*4,quint32(qint32(std::lround(parameters[n]*65536))));
	const auto base=grayProfile(256,false,true);QByteArray result=base.left(180);
	for(int n=0;n<4;++n){const int at=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(base.constData()+136+n*12)),size=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(base.constData()+140+n*12));
		const auto value=n==1?curve:base.mid(at,size);put32(result,136+n*12,result.size());put32(result,140+n*12,value.size());result+=value;while(result.size()%4)result.append(char(0));}
	put32(result,0,result.size());return result;
}
inline QByteArray grayLutProfile(quint16 gammaFixed=256,bool version4=false,bool lab=false)
{
	// Authored forward-only QA colour-space profile, not a measured device
	// characterization or an ICC conformance certification. No kTRC fallback.
	const auto base=grayProfile(256,false,version4);
	const auto b32=[&](int at){return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(base.constData()+at));};
	QList<QByteArray> names,values;
	for(int n=0;n<4;++n)if(base.mid(132+n*12,4)!="kTRC"){names.append(base.mid(132+n*12,4));values.append(base.mid(b32(136+n*12),b32(140+n*12)));}
	QByteArray lut(52+512+12+12,0);lut.replace(0,4,"mft2");lut[8]=1;lut[9]=3;lut[10]=2;
	for(int n=0;n<9;++n)put32(lut,12+n*4,n%4==0?65536:0);put16(lut,48,256);put16(lut,50,2);
	for(int n=0;n<256;++n)put16(lut,52+n*2,quint16(std::lround(std::pow(n/255.0,gammaFixed/256.0)*65535)));
	// lut16 XYZ PCS is unsigned 1.15, not normalized XYZ=1 at65535.
	put16(lut,570,31595);put16(lut,572,32768);put16(lut,574,27030);
	if(lab) {
		// mft2 retains legacy16bit Lab in both v2/v4: black/white L*,
		// neutral a*/b*. Output curves below stay normalized identities.
		put16(lut,566,32768);put16(lut,568,32768);
		put16(lut,570,65280);put16(lut,572,32768);put16(lut,574,32768);
	}
	for(int c=0;c<3;++c)put16(lut,578+c*4,65535);
	// Deliberately different perceptual data detects accidental intent fallback.
	auto perceptual=lut;perceptual.replace(52,512,QByteArray(512,0));
	names<<"A2B0"<<"A2B1";values<<perceptual<<lut;
	QByteArray result=base.left(128);result.replace(12,4,"spac");result+=QByteArray(4+names.size()*12,0);put32(result,128,names.size());
	if(lab)result.replace(20,4,"Lab ");
	for(int n=0;n<names.size();++n){result.replace(132+n*12,4,names[n]);put32(result,136+n*12,result.size());put32(result,140+n*12,values[n].size());result+=values[n];while(result.size()%4)result.append(char(0));}
	put32(result,0,result.size());return result;
}
inline QByteArray grayLabOutputProfile(int mode=0,int entries=17,bool version4=false)
{
	// Authored diagnostic output curves: squared lightness, reversed
	// lightness, a triangular/non-monotone lightness, or a*=12,b*=-8 tint.
	auto profile=grayLutProfile(256,version4,true);
	const int entry=132+4*12,offset=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(profile.constData()+entry+4));
	QByteArray table(52+512+12+entries*6,0);table.replace(0,576,profile.mid(offset,576));put16(table,50,entries);
	put16(table,570,65535); // Internal index; the output curve sets final L*.
	for(int n=0;n<entries;++n) {
		const double x=n/double(entries-1),lightness=mode==1?1-x:mode==2?(x<0.5?2*x:2*(1-x)):x*x;
		put16(table,576+n*2,quint16(std::lround(lightness*65280)));
		put16(table,576+(entries+n)*2,mode==3?35840:quint16(std::lround(x*65535)));
		put16(table,576+(2*entries+n)*2,mode==3?30720:quint16(std::lround(x*65535)));
	}
	profile=profile.left(offset)+table;while(profile.size()%4)profile.append(char(0));
	put32(profile,entry+8,table.size());put32(profile,0,profile.size());return profile;
}
inline QByteArray encode(const QImage& image,bool rle,const QByteArray& resources={},const QByteArray& layers={},bool grayscale=false)
{
	QByteArray result; QDataStream out(&result,QIODevice::WriteOnly); out.setByteOrder(QDataStream::BigEndian);
	out.writeRawData("8BPS",4); out<<quint16(1); out.writeRawData(QByteArray(6,0).constData(),6);
	out<<quint16(grayscale ? 1 : 3)<<quint32(image.height())<<quint32(image.width())<<quint16(8)<<quint16(grayscale ? 1 : 3)<<quint32(0);
	out<<quint32(resources.size()); out.writeRawData(resources.constData(),resources.size());
	out<<quint32(layers.size()); out.writeRawData(layers.constData(),layers.size()); out<<quint16(rle ? 1 : 0);
	QByteArray payload;
	for(int c=0;c<(grayscale ? 1 : 3);++c) for(int y=0;y<image.height();++y) {
		QByteArray row;
		for(int x=0;x<image.width();++x) {
			const auto rgb=image.pixel(x,y); row.append(char(c==0 ? qRed(rgb) : c==1 ? qGreen(rgb) : qBlue(rgb)));
		}
		if(!rle){payload+=row;continue;}
		QByteArray packed;
		for(int x=0;x<row.size();) {
			int repeat=1; while(x+repeat<row.size() && repeat<128 && row[x+repeat]==row[x])++repeat;
			if(repeat>=3) {packed.append(char(257-repeat));packed.append(row[x]);x+=repeat;}
			else { const int count=qMin(128,int(row.size())-x); packed.append(char(count-1)); packed+=row.mid(x,count);x+=count; }
		}
		out<<quint16(packed.size()); payload+=packed;
	}
	out.writeRawData(payload.constData(),payload.size()); return result;
}
inline QByteArray labProfileScaffold(bool version4=false)
{
	// Structural storage fixture only, NOT a valid Lab colour transform.
	auto profile=grayProfile(256,false,version4);profile.replace(12,4,"spac");profile.replace(16,4,"Lab ");profile.replace(20,4,"Lab ");return profile;
}
inline void putFloat(QByteArray& bytes,int at,float value)
{
	quint32 bits;std::memcpy(&bits,&value,4);put32(bytes,at,bits);
}
inline QByteArray floatMatrix(float l,float a,float b,float dl,float da,float db)
{
	QByteArray element(60,0);element.replace(0,4,"matf");put16(element,8,3);put16(element,10,3);
	putFloat(element,12,l);putFloat(element,28,a);putFloat(element,44,b);
	putFloat(element,48,dl);putFloat(element,52,da);putFloat(element,56,db);return element;
}
inline QByteArray labFloatTag(int variant=1,int grid=3)
{
	QList<QByteArray> elements;
	if(variant==0)elements<<floatMatrix(.85f,.9f,.8f,6,3,-4);
	else if(variant==2)elements<<floatMatrix(1,1,1,-200,0,0)<<floatMatrix(.85f,.9f,.8f,176,3,-4);
	else {
		elements<<floatMatrix(.01f,1.f/255,1.f/255,variant==3?-.25f:0,128.f/255,128.f/255);
		QByteArray clut(28+grid*grid*grid*12,0);clut.replace(0,4,"clut");put16(clut,8,3);put16(clut,10,3);
		for(int c=0;c<3;++c)clut[12+c]=char(grid);
		for(int l=0;l<grid;++l)for(int a=0;a<grid;++a)for(int b=0;b<grid;++b){const int at=28+((l*grid+a)*grid+b)*12;
			putFloat(clut,at,5+80.f*l/(grid-1));putFloat(clut,at+4,-100+200.f*a/(grid-1));putFloat(clut,at+8,-90+180.f*b/(grid-1));}
		elements<<clut;
	}
	QByteArray tag(16+8*elements.size(),0);tag.replace(0,4,"mpet");put16(tag,8,3);put16(tag,10,3);put32(tag,12,elements.size());
	for(int n=0;n<elements.size();++n){put32(tag,16+n*8,tag.size());put32(tag,20+n*8,elements[n].size());tag+=elements[n];}return tag;
}
inline QByteArray appendIccTag(QByteArray profile,const QByteArray& signature,const QByteArray& data)
{
	const int count=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(profile.constData()+128));
	profile.insert(132+count*12,QByteArray(12,0));
	for(int n=0;n<count;++n){const int at=136+n*12;put32(profile,at,qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(profile.constData()+at))+12);}
	while(profile.size()%4)profile.append(char(0));const int entry=132+count*12;
	profile.replace(entry,4,signature);put32(profile,entry+4,profile.size());put32(profile,entry+8,data.size());profile+=data;
	put32(profile,128,count+1);put32(profile,0,profile.size());return profile;
}
inline QByteArray floatFormula(int type,std::initializer_list<float> parameters)
{
	QByteArray segment(12+parameters.size()*4,0);segment.replace(0,4,"parf");put16(segment,8,type);int at=12;
	for(float p:parameters){putFloat(segment,at,p);at+=4;}return segment;
}
inline QByteArray floatSamples(const QList<float>& values)
{
	QByteArray segment(12+values.size()*4,0);segment.replace(0,4,"samf");put32(segment,8,values.size());
	for(int n=0;n<values.size();++n)putFloat(segment,12+n*4,values[n]);return segment;
}
inline QByteArray floatCurve(const QList<float>& breaks,const QList<QByteArray>& segments)
{
	QByteArray curve(12+breaks.size()*4,0);curve.replace(0,4,"curf");put16(curve,8,segments.size());
	for(int n=0;n<breaks.size();++n)putFloat(curve,12+n*4,breaks[n]);for(const auto& segment:segments)curve+=segment;return curve;
}
inline QByteArray floatCurveSet(const QList<QByteArray>& curves,bool share=false)
{
	QByteArray element(36,0);element.replace(0,4,"cvst");put16(element,8,3);put16(element,10,3);
	for(int n=0;n<3;++n){put32(element,12+n*8,share?36:element.size());put32(element,16+n*8,curves[n].size());if(!share||!n)element+=curves[n];}return element;
}
inline QByteArray floatMpet(const QList<QByteArray>& elements)
{
	QByteArray tag(16+8*elements.size(),0);tag.replace(0,4,"mpet");put16(tag,8,3);put16(tag,10,3);put32(tag,12,elements.size());
	for(int n=0;n<elements.size();++n){put32(tag,16+n*8,tag.size());put32(tag,20+n*8,elements[n].size());tag+=elements[n];}return tag;
}
inline QByteArray labCurve(int kind,int samples=4)
{
	const float first=kind>=4?.2f:0,last=kind==4?.4f:kind==5?.8f:1;
	const auto before=floatFormula(0,{1,0,0,first}),after=floatFormula(0,{1,0,0,last});QByteArray middle;
	if(kind==1)middle=floatFormula(0,{2,1,0,0});
	if(kind==2)middle=floatFormula(1,{1,float(1/std::log10(2.)),1,1,0});
	if(kind==3)middle=floatFormula(2,{1,2,1,0,-1});
	if(kind>=4){QList<float> values;for(int n=1;n<=samples;++n)values<<float(kind==5?.2+.6*n/samples:n==samples?.4:n%3==1?.85:n%3==2?.1:.9);middle=floatSamples(values);}
	return floatCurve({0,1},{before,middle,after});
}
inline QByteArray labCurveTag(int variant=6,int samples=4)
{
	if(!variant)return floatMpet({floatCurveSet({floatCurve({},{floatFormula(0,{1,.85f,0,6})}),floatCurve({},{floatFormula(0,{1,.9f,0,3})}),floatCurve({},{floatFormula(0,{1,.8f,0,-4})})})});
	QList<QByteArray> curves;for(int c=0;c<3;++c)curves<<labCurve(variant==6?c+1:variant,samples);
	return floatMpet({floatMatrix(.01f,1.f/255,1.f/255,0,128.f/255,128.f/255),floatCurveSet(curves,variant!=6),floatMatrix(100,255,255,0,-128,-128)});
}
inline QByteArray repeatedLabCurve(int variant,int samples=2)
{
	const auto constant=[](float value){return floatFormula(0,{1,0,0,value});};
	const auto linear=floatFormula(0,{1,.6f,0,.2f});
	QList<float> dead;for(int n=0;n<samples;++n)dead<<float(n%2?-1.e19:1.e19); // Large but within the existing CMM's file-reader bound.
	if(variant==0)return floatCurve({0,.5f,.5f,1},{constant(.1f),floatFormula(0,{1,.8f,0,.1f}),constant(1.e9f),floatFormula(0,{1,.4f,0,.4f}),constant(.8f)});
	if(variant==1)return floatCurve({0,.5f,.5f,1},{constant(.2f),linear,constant(1.e9f),floatSamples({.8f}),constant(.8f)});
	if(variant==2)return floatCurve({0,.5f,.5f,1},{constant(.2f),linear,floatSamples(dead),floatSamples({.8f}),constant(.8f)});
	if(variant==3)return floatCurve({0,.5f,.5f,.5f,.5f,1},{constant(.2f),linear,floatFormula(1,{1,1,1,-10,0}),floatSamples(dead),floatFormula(2,{1,2,1.e9f,0,0}),floatSamples({.65f,.8f}),constant(.8f)});
	if(variant==4)return floatCurve({0,-0.f,.5f,.5f,1,1},{constant(.2f),floatSamples(dead),linear,constant(1.e9f),floatSamples({.8f}),floatSamples(dead),constant(.8f)});
	if(variant==5){QList<float> breaks;QList<QByteArray> segments;segments<<constant(.2f);for(int n=0;n<31;++n){breaks<<.5f;if(n<30)segments<<(n%2?floatSamples(dead):floatFormula(1,{1,1,1,-10,0}));}segments<<constant(.8f);return floatCurve(breaks,segments);}
	return floatCurve({0,.5f,.5f,1},{constant(.2f),floatSamples({.3f,.5f}),constant(1.e9f),floatSamples({.8f}),constant(.8f)});
}
inline QByteArray labRepeatedTag(int variant=7,int samples=2)
{
	QList<QByteArray> curves;for(int c=0;c<3;++c)curves<<repeatedLabCurve(variant==7?(c==0?0:c==1?2:4):variant,samples);
	return floatMpet({floatMatrix(.01f,1.f/255,1.f/255,0,128.f/255,128.f/255),floatCurveSet(curves,variant!=7),floatMatrix(100,255,255,0,-128,-128)});
}
inline QByteArray floatAcs(bool ending,quint32 signature)
{
	QByteArray element(16,0);element.replace(0,4,ending?"eACS":"bACS");put16(element,8,3);put16(element,10,3);put32(element,12,signature);return element;
}
inline QByteArray labAcsTag(int variant=6,quint32 signature=0x41505343)
{
	const auto b=floatAcs(false,signature),e=floatAcs(true,signature^0xffffffffU);QList<QByteArray> elements;
	if(variant==0)elements<<b;else if(variant==1)elements<<e;else if(variant==2)elements<<b<<e;else if(variant==3)elements<<e<<b<<e;
	else if(variant==7){for(int n=0;n<31;++n)elements<<(n%2?e:b);elements<<floatMatrix(.85f,.9f,.8f,6,3,-4);}
	else {
		// Trusted authored fixture, not an untrusted-file parsing API.
		const auto base=variant==4?labFloatTag(0):variant==5?labCurveTag(6):labRepeatedTag(7);
		const int count=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(base.constData()+12));elements<<e;
		for(int n=0;n<count;++n){const int at=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(base.constData()+16+n*8)),size=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(base.constData()+20+n*8));elements<<base.mid(at,size)<<(n%2?e:b);}
	}
	return floatMpet(elements);
}
inline QImage labPixels(int width=19,int height=11)
{
	// RGB channels are only byte containers in this test fixture, not colours.
	QImage samples(width,height,QImage::Format_RGB32);
	for(int y=0;y<height;++y)for(int x=0;x<width;++x){int l=(x*29+y*17)%256,a=(x*13+y*31)%256,b=(x*47+y*11)%256;
		if(x<width/2){l=y%4==0?0:y%4==1?1:y%4==2?128:255;a=b=128;}
		samples.setPixel(x,y,qRgb(l,a,b));}
	return samples;
}
inline QByteArray labEncode(const QImage& samples,bool rle,const QByteArray& resources={},const QByteArray& layers={})
{
	auto result=encode(samples,rle,resources,layers);put16(result,24,9);return result;
}
inline quint16 lab16Code(int x,int y,int channel,int width)
{
	// Neutral ramps, low-bit neighbours, and a chromatic full-range pattern.
	if(x<width/2){if(channel)return 32896;const quint16 ramp[]={0,1,256,257,16384,32768,50201,65534,65535,12771,17};return ramp[y%11];}
	return quint16((x*3179+y*12347+channel*19471)%65536);
}
inline QByteArray lab16Encode(int width,int height,bool prediction,const QByteArray& profile={},int level=6)
{
	QByteArray raw(width*height*6,Qt::Uninitialized);
	for(int c=0;c<3;++c)for(int y=0;y<height;++y)for(int x=0;x<width;++x)
		put16(raw,((c*height+y)*width+x)*2,lab16Code(x,y,c,width));
	// Independent forward16-bit differences, reset at every channel row.
	auto encoded=raw;
	if(prediction)for(int row=0;row<height*3;++row)for(int x=1;x<width;++x){const int at=(row*width+x)*2;
		put16(encoded,at,quint16(qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(raw.constData()+at))-qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(raw.constData()+at-2))));}
	const auto resources=profile.isEmpty()?QByteArray():resource(0x040f,profile);
	QByteArray bytes;QDataStream out(&bytes,QIODevice::WriteOnly);out.setByteOrder(QDataStream::BigEndian);
	out.writeRawData("8BPS",4);out<<quint16(1);out.writeRawData(QByteArray(6,0).constData(),6);
	out<<quint16(3)<<quint32(height)<<quint32(width)<<quint16(16)<<quint16(9)<<quint32(0)<<quint32(resources.size());
	out.writeRawData(resources.constData(),resources.size());out<<quint32(0)<<quint16(prediction?3:2);
	return bytes+zlibBytes(encoded,level);
}
inline QImage indexedPixels(int width=19,int height=11,int count=256,int transparent=-1)
{
	QImage image(width,height,QImage::Format_Indexed8); QList<QRgb> palette;
	for(int i=0;i<256;++i)palette.append(qRgba((i*37+19)%256,(i*73+41)%256,(i*13+167)%256,i==transparent?0:255));
	image.setColorTable(palette);
	for(int y=0;y<height;++y)for(int x=0;x<width;++x)
		image.setPixel(x,y,(x<width/2 ? (y%4==0 ? 0 : y%4==1 ? 1 : y%4==2 ? 128 : 255) : x*29+y*53)%count);
	return image;
}
inline QByteArray indexedEncode(const QImage& image,bool rle,const QByteArray& resources={},const QByteArray& layers={})
{
	// Reuse only the fixture's single-channel packet writer, not the decoder's
	// palette interpretation. The authored QImage is the independent pixel oracle.
	QImage indices(image.size(),QImage::Format_RGB32); QByteArray palette(768,0);
	for(int i=0;i<image.colorCount();++i) {
		const auto c=image.color(i);palette[i]=char(qRed(c));palette[256+i]=char(qGreen(c));palette[512+i]=char(qBlue(c));
	}
	for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x) {
		const int index=image.pixelIndex(x,y);indices.setPixel(x,y,qRgb(index,index,index));
	}
	auto bytes=encode(indices,rle,resources,layers,true);
	put16(bytes,24,2);put32(bytes,26,768);bytes.insert(30,palette);return bytes;
}
inline QByteArray indexedMetadata(int count,int transparent=-1)
{
	QByteArray countBytes(2,0);put16(countBytes,0,count);
	auto result=resource(0x0416,countBytes);
	if(transparent>=0){QByteArray index(2,0);put16(index,0,transparent);result+=resource(0x0417,index);}
	return result;
}
inline QByteArray cmykPixels(int width=19,int height=11)
{
	QByteArray samples(width*height*4,0);
	for(int y=0;y<height;++y)for(int x=0;x<width;++x) {
		int c=(x*29+y*17)%256,m=(x*13+y*31)%256,v=(x*47+y*11)%256,k=(x*7+y*53)%256;
		if(x<width/2){c=m=v=k=0;switch(y%7){case 1:c=255;break;case 2:m=255;break;case 3:v=255;break;case 4:k=255;break;case 5:c=m=v=k=128;break;case 6:c=32;m=127;v=220;k=64;break;}}
		const int at=(y*width+x)*4;samples[at]=char(c);samples[at+1]=char(m);samples[at+2]=char(v);samples[at+3]=char(k);
	}
	return samples;
}
inline QByteArray cmykProfileScaffold()
{
	// Structurally bounded ICC storage fixture, NOT a valid CMYK transform.
	// Only decoder fuzz/truncation tests use it; the native CMM must reject it.
	auto profile=grayProfile();profile.replace(12,4,"prtr");profile.replace(16,4,"CMYK");return profile;
}
inline quint16 cmyk16Ink(int x,int y,int channel,int width)
{
	if(x<width/2){
		switch(y%7){
		case 0:return 0;
		case 1:case 2:case 3:case 4:return channel==y%7-1?65535:0;
		case 5:return 32768;
		default:{const quint16 mixed[4]={17,12771,50201,16384};return mixed[channel];}
		}
	}
	return quint16((x*3179+y*12347+channel*19471)%65536);
}
inline QByteArray cmyk16Encode(int width,int height,bool prediction,const QByteArray& profile,int level=6)
{
	QByteArray raw(width*height*8,Qt::Uninitialized);
	for(int c=0;c<4;++c)for(int y=0;y<height;++y)for(int x=0;x<width;++x)
		put16(raw,((c*height+y)*width+x)*2,quint16(65535-cmyk16Ink(x,y,c,width)));
	// Independent forward differences of original BE words; not the decoder.
	auto encoded=raw;
	if(prediction)for(int row=0;row<height*4;++row)for(int x=1;x<width;++x){const int at=(row*width+x)*2;
		put16(encoded,at,quint16(qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(raw.constData()+at))-qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(raw.constData()+at-2))));}
	const auto resources=profile.isEmpty()?QByteArray():resource(0x040f,profile);
	QByteArray bytes;QDataStream out(&bytes,QIODevice::WriteOnly);out.setByteOrder(QDataStream::BigEndian);
	out.writeRawData("8BPS",4);out<<quint16(1);out.writeRawData(QByteArray(6,0).constData(),6);
	out<<quint16(4)<<quint32(height)<<quint32(width)<<quint16(16)<<quint16(4)<<quint32(0)<<quint32(resources.size());
	out.writeRawData(resources.constData(),resources.size());out<<quint32(0)<<quint16(prediction?3:2);
	return bytes+zlibBytes(encoded,level);
}
inline QByteArray cmykEncode(const QByteArray& samples,int width,int height,bool rle,const QByteArray& profile,const QByteArray& extraResources={},const QByteArray& layers={})
{
	const auto resources=(profile.isEmpty()?QByteArray():resource(0x040f,profile))+extraResources;
	QByteArray result;QDataStream out(&result,QIODevice::WriteOnly);out.setByteOrder(QDataStream::BigEndian);
	out.writeRawData("8BPS",4);out<<quint16(1);out.writeRawData(QByteArray(6,0).constData(),6);
	out<<quint16(4)<<quint32(height)<<quint32(width)<<quint16(8)<<quint16(4)<<quint32(0);
	out<<quint32(resources.size());out.writeRawData(resources.constData(),resources.size());
	out<<quint32(layers.size());out.writeRawData(layers.constData(),layers.size());out<<quint16(rle?1:0);
	QByteArray payload;
	for(int channel=0;channel<4;++channel)for(int y=0;y<height;++y) {
		QByteArray row;for(int x=0;x<width;++x)row.append(char(255-quint8(samples.at((y*width+x)*4+channel))));
		if(!rle){payload+=row;continue;}
		QByteArray packed;
		for(int x=0;x<row.size();) {
			int repeat=1;while(x+repeat<row.size()&&repeat<128&&row[x+repeat]==row[x])++repeat;
			if(repeat>=3){packed.append(char(257-repeat));packed.append(row[x]);x+=repeat;}
			else{const int count=qMin(128,int(row.size())-x);packed.append(char(count-1));packed+=row.mid(x,count);x+=count;}
		}
		out<<quint16(packed.size());payload+=packed;
	}
	out.writeRawData(payload.constData(),payload.size());return result;
}
}
#endif
