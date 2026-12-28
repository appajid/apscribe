/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef EPUBPSD_H
#define EPUBPSD_H

#include <QByteArray>
#include <QColorSpace>
#include <QImage>
#include <QString>
#include <QSet>
#include <QList>
#include <QtEndian>
#include <cmath>
#include <cstring>
#include <array>
#include <limits>
#include "psdzip.h"

// Export-local source pixels, never an editor thumbnail or a replacement for
// the application's layered PSD importer. See Adobe's PSD file specification.
namespace EpubPsd
{
constexpr qint64 maxInputBytes = 128 * 1024 * 1024;
constexpr qint64 maxPixels = 16000000;
constexpr quint32 maxIccBytes = 1024 * 1024; // RGB/indexed/Gray/Lab bound.
constexpr quint32 maxCmykIccBytes = 2 * 1024 * 1024; // Common press profiles exceed 1 MiB.
struct Result
{
	QImage image;
	QString detail;
	bool grayscale {false}; // Describes the inspected source, not an editor preview.
	QByteArray grayIcc; // Header/directory checked here; the application CMM validates and converts it.
	QByteArray cmykSamples; // Interleaved inks: 8-bit bytes or host-endian16-bit words, 0=no ink; NEVER RGB-labelled.
	QSize cmykSize;
	QByteArray cmykIcc;
	QByteArray labSamples; // Interleaved original 8-bit codes or host-endian full-range16-bit Lab words; never RGB-labelled.
	QSize labSize;
	QByteArray labIcc; // Matching bounded ICC storage; native CMM validates the transform.
	int sourceDepth {8};
	QSize pixelSize() const { return !labSamples.isEmpty() ? labSize : !cmykSamples.isEmpty() ? cmykSize : image.size(); }
	bool ready() const { return !image.isNull() || ((sourceDepth==8||sourceDepth==16) && cmykSize.isValid() && !cmykSamples.isEmpty() && cmykSamples.size()==qint64(cmykSize.width())*cmykSize.height()*4*(sourceDepth/8)) || ((sourceDepth==8||sourceDepth==16) && labSize.isValid() && !labSamples.isEmpty() && labSamples.size()==qint64(labSize.width())*labSize.height()*3*(sourceDepth/8)); }
};

// Narrow forward-LUT policy for Gray colour-space profiles without a kTRC.
// The native CMM still validates/interprets the transform; this bounds storage
// and prevents silently choosing an alternate intent or floating-point D2B tag.
inline QString grayLut16Problem(const QByteArray& profile)
{
	const auto fail=[](){return QStringLiteral("Gray LUT requires a bounded XYZ or Lab colour-space profile with an explicit relative-colorimetric A2B1 lut16 transform (one input, three outputs). Lab output curves must keep reachable L* in [0,100]. No curve, clipping or alternate intent is inferred.");};
	if(profile.size()<132 || profile.size()>maxIccBytes || profile.mid(12,4)!="spac" || profile.mid(16,4)!="GRAY" || (profile.mid(20,4)!="XYZ " && profile.mid(20,4)!="Lab ") || profile.mid(36,4)!="acsp" || (quint8(profile.at(8))!=2 && quint8(profile.at(8))!=4))return fail();
	const auto p32=[&](qsizetype at){return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(profile.constData()+at));};
	if(p32(0)!=quint32(profile.size()))return fail();
	const quint32 count=p32(128);if(!count || count>4096 || count>quint32((profile.size()-132)/12))return fail();
	QByteArray lut;QSet<quint32> tags;
	for(quint32 n=0;n<count;++n) {
		const quint32 tag=p32(132+n*12),at=p32(136+n*12),size=p32(140+n*12);
		if(tags.contains(tag) || at%4 || at<132+count*12 || size<8 || quint64(at)+size>quint64(profile.size()))return fail();
		tags.insert(tag);
		if((tag & 0xfffffffcU)==0x44324230U)return fail(); // D2B0..3 can override A2B intent.
		if(tag==0x41324231U)lut=profile.mid(at,size);
	}
	if(lut.size()<52 || lut.left(4)!="mft2" || lut.mid(4,4)!=QByteArray(4,0) || quint8(lut.at(8))!=1 || quint8(lut.at(9))!=3 || quint8(lut.at(10))<2 || lut.at(11)!=0)return fail();
	for(int n=0;n<9;++n)if(qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(lut.constData()+12+n*4))!=(n%4==0?65536U:0U))return fail();
	const int inputs=qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(lut.constData()+48));
	const int outputs=qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(lut.constData()+50));
	if(inputs<2 || inputs>4096 || outputs<2 || outputs>4096 || lut.size()!=52+2*inputs+6*quint8(lut.at(10))+6*outputs)return fail();
	if(profile.mid(20,4)=="Lab ") {
		// CLUT entries index the output tables; they are not final Lab codes.
		// Bound the piecewise-linear L* output over the whole CLUT interval,
		// including interior extrema and interpolated endpoints. In legacy
		// lut16 (v2 AND v4), final L*=100 is0xff00, not0xffff.
		const auto u16=[&](int at){return qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(lut.constData()+at));};
		const int grid=quint8(lut.at(10)),clut=52+2*inputs,out=clut+6*grid;
		int low=65535,high=0;for(int n=0;n<grid;++n){const int value=u16(clut+n*6);low=qMin(low,value);high=qMax(high,value);}
		const auto exceeds=[&](int coordinate){
			const qint64 position=qint64(coordinate)*(outputs-1);const int left=int(position/65535),fraction=int(position%65535),right=qMin(left+1,outputs-1);
			return qint64(u16(out+left*2))*(65535-fraction)+qint64(u16(out+right*2))*fraction>qint64(65280)*65535;
		};
		if(exceeds(low) || exceeds(high))return fail();
		for(int n=0;n<outputs;++n)if(qint64(n)*65535>=qint64(low)*(outputs-1) && qint64(n)*65535<=qint64(high)*(outputs-1) && u16(out+n*2)>65280)return fail();
	}
	return {};
}

// Validate only the standard parametric kTRC storage/domain. Ordinary curv
// and explicit LUT paths retain their existing policy. The CMM evaluates the
// curve, including ICC-defined output clipping; no guessed parameter defaults.
inline QString grayParametricProblem(const QByteArray& profile)
{
	const auto fail=[](){return QStringLiteral("Gray ICC parametric kTRC requires function0–4, exact signed16.16 parameters, zero reserved fields, positive gamma/a and a defined power branch. No missing parameters or undefined curve are substituted.");};
	if(profile.size()<132 || profile.size()>maxIccBytes)return fail();
	const auto p32=[&](qsizetype at){return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(profile.constData()+at));};
	if(p32(0)!=quint32(profile.size()))return fail();const quint32 count=p32(128);
	if(!count || count>4096 || count>quint32((profile.size()-132)/12))return fail();
	QByteArray curve;QSet<quint32> tags;
	for(quint32 n=0;n<count;++n){const quint32 tag=p32(132+n*12),at=p32(136+n*12),size=p32(140+n*12);
		if(tags.contains(tag)||at%4||at<132+count*12||size<8||quint64(at)+size>quint64(profile.size()))return fail();tags.insert(tag);
		if(tag==0x6b545243U)curve=profile.mid(at,size);
	}
	if(curve.left(4)!="para")return {};
	if(curve.size()<12 || curve.mid(4,4)!=QByteArray(4,0) || curve.mid(10,2)!=QByteArray(2,0))return fail();
	const int type=qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(curve.constData()+8));const int counts[5]={1,3,4,5,7};
	if(type>4 || curve.size()!=12+4*counts[type])return fail();
	const auto parameter=[&](int n){return qint64(qFromBigEndian<qint32>(reinterpret_cast<const uchar*>(curve.constData()+12+n*4)));};
	if(parameter(0)<=0 || (type && parameter(1)<=0))return fail();
	if(type>=3 && parameter(1)*parameter(4)+parameter(2)*65536<0)return fail();
	return {};
}

// Analytic bounds for the ICC segmented-curve formula families. This is a
// validation gate, not a replacement colour engine. Reject domains on which
// the CMM would clamp an undefined power/log or overflow, rather than guess.
inline bool labFloatFormulaBounds(int type,const std::array<double,5>& p,double lo,double hi,double& lower,double& upper)
{
	const auto power=[](double a,double b,double gamma,double& low,double& high) {
		if(std::abs(gamma)>32 || (a<0 && gamma!=std::trunc(gamma)) || (a<=0 && b>=0 && gamma<=0))return false;
		const double x=std::pow(a,gamma),y=std::pow(b,gamma);
		if(!std::isfinite(x)||!std::isfinite(y))return false;
		low=qMin(x,y);high=qMax(x,y);if(a<=0&&b>=0&&gamma>0)low=qMin(low,0.);return true;
	};
	if(type==0) {
		const double a=p[1]*lo+p[2],b=p[1]*hi+p[2];
		if(p[0]==1){lower=qMin(a,b)+p[3];upper=qMax(a,b)+p[3];}
		else {if(qMin(a,b)<0 || !power(qMin(a,b),qMax(a,b),p[0],lower,upper))return false;lower+=p[3];upper+=p[3];}
	}else if(type==1) {
		double a,b;if(!power(lo,hi,p[0],a,b))return false;
		const double x=p[2]*a+p[3],y=p[2]*b+p[3];if(qMin(x,y)<=0 || !std::isfinite(x)||!std::isfinite(y))return false;
		const double u=p[1]*std::log10(x)+p[4],v=p[1]*std::log10(y)+p[4];lower=qMin(u,v);upper=qMax(u,v);
	}else if(type==2) {
		if(p[1]<=0)return false;
		const double x=std::pow(p[1],p[2]*lo+p[3]),y=std::pow(p[1],p[2]*hi+p[3]);
		if(!std::isfinite(x)||!std::isfinite(y))return false;
		const double u=p[0]*x+p[4],v=p[0]*y+p[4];lower=qMin(u,v);upper=qMax(u,v);
	}else return false;
	return std::isfinite(lower)&&std::isfinite(upper)&&std::abs(lower)<=std::numeric_limits<float>::max()&&std::abs(upper)<=std::numeric_limits<float>::max();
}

inline bool labFloatCurveRange(const QByteArray& data,int start,int size,double inputLow,double inputHigh,double& lower,double& upper)
{
	if(start<0 || size<12 || qint64(start)+size>data.size())return false;
	const int end=start+size;
	const auto u32=[&](int at){return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(data.constData()+at));};
	const auto u16=[&](int at){return qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(data.constData()+at));};
	const auto number=[&](int at){const quint32 bits=u32(at);float value;std::memcpy(&value,&bits,4);return double(value);};
	if(data.mid(start,4)!="curf" || data.mid(start+4,4)!=QByteArray(4,0) || u16(start+10)!=0)return false;
	const int count=u16(start+8);if(count<1||count>32||size<8+count*4)return false;
	QList<double> points;points<<-double(std::numeric_limits<float>::max());
	for(int n=0;n<count-1;++n){const double value=number(start+12+n*4);if(!std::isfinite(value)||std::abs(value)>1e10||value<points.last())return false;points<<value;}
	points<<double(std::numeric_limits<float>::max());int cursor=start+8+count*4;double previousEnd=0;
	lower=std::numeric_limits<double>::infinity();upper=-lower;
	for(int n=0;n<count;++n) {
		if(end-cursor<12 || data.mid(cursor+4,4)!=QByteArray(4,0))return false;
		double wholeLow=0,wholeHigh=0;const auto signature=data.mid(cursor,4);
		const bool hasDomain=points[n]<points[n+1];
		const double reachLow=qMax(inputLow,points[n]),reachHigh=qMin(inputHigh,points[n+1]);
		// Interior segments are (left,right], not [left,right]. A repeated
		// breakpoint gives an empty domain: it cannot own the boundary value.
		const bool reaches=hasDomain&&reachLow<=reachHigh&&(n==0||reachHigh>points[n]);
		if(signature=="parf") {
			const int type=u16(cursor+8),parameters=type==0?4:5;
			if(type>2||u16(cursor+10)!=0||end-cursor<12+parameters*4)return false;
			std::array<double,5> p{};for(int k=0;k<parameters;++k){p[k]=number(cursor+12+k*4);if(!std::isfinite(p[k])||std::abs(p[k])>1e10)return false;}
			if(type<2&&std::abs(p[0])>32)return false;
			// Validate the ENTIRE non-empty finite segment, including unreachable
			// tails and the CMM's construction-time 0–1 sampling. No invalid
			// domain is hidden merely because current image pixels miss it.
			if(hasDomain) {
				if(!labFloatFormulaBounds(type,p,points[n],points[n+1],wholeLow,wholeHigh))return false;
				if(!labFloatFormulaBounds(type,p,points[n+1],points[n+1],previousEnd,wholeHigh))return false;
				if(reaches&&!labFloatFormulaBounds(type,p,reachLow,reachHigh,wholeLow,wholeHigh))return false;
			}
			cursor+=12+parameters*4;
		}else if(signature=="samf") {
			const quint32 samples=u32(cursor+8);
			if(n==0||n==count-1||!samples||samples>4096||quint64(samples)*4>quint64(end-cursor-12) || (hasDomain&&points[n+1]-points[n]<std::numeric_limits<float>::min()))return false;
			// A subnormal interpolation denominator can be flushed to zero on
			// another platform. Do not admit an engine-dependent divide by zero.
			// The left endpoint is implicit: its value belongs to the preceding
			// segment. Include it AND interior extrema, not just stored ends.
			wholeLow=wholeHigh=previousEnd;
			for(quint32 k=0;k<samples;++k){const double value=number(cursor+12+k*4);if(!std::isfinite(value))return false;wholeLow=qMin(wholeLow,value);wholeHigh=qMax(wholeHigh,value);if(hasDomain)previousEnd=value;}
			if(reaches&&reachLow==points[n+1])wholeLow=wholeHigh=previousEnd; // Isolated owning right endpoint.
			cursor+=12+samples*4;
		}else return false;
		// Keep the last NON-EMPTY segment's endpoint across any empty run.
		// The following sampled curve interpolates from that owning value.
		if(reaches){if(std::abs(wholeLow)>1e10||std::abs(wholeHigh)>1e10)return false;lower=qMin(lower,wholeLow);upper=qMax(upper,wholeHigh);}
	}
	return cursor==end&&std::isfinite(lower)&&std::isfinite(upper);
}

// Selected v4 relative-intent float transform. No fallback from an invalid
// selected DToB1, no output clipping or guessed processing elements here.
inline QString labFloatProblem(const QByteArray& profile)
{
	static_assert(sizeof(float)==4 && std::numeric_limits<float>::is_iec559);
	const auto fail=[](){return QStringLiteral("Lab DToB1 requires bounded v4 mpet with 1–32 three-channel matrix/CLUT/curve-set or exact16-byte bACS/eACS pass-through elements, aligned exact storage, zero reserved fields and finite defined arithmetic. Curve sets allow 1–32 segments with non-decreasing finite breakpoints, formula types0–2 (absolute gamma <=32, parameter magnitude <=1e10) and 1–4096 stored samples per interior segment; first/last segments are formulas. Zero-width segments retain storage checks but own no input or interpolation endpoint. Conservative reachable bounds are +/-1e10; positive sampled widths must be at least float32 minimum normal; CLUT grids are 2–33 per axis. Unsupported elements/domains require a prepared RGB/PNG copy; no integer-transform substitution.");};
	if(profile.size()<132 || profile.size()>maxIccBytes)return fail();
	const auto p32=[&](qsizetype at){return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(profile.constData()+at));};
	if(p32(0)!=quint32(profile.size()))return fail();const quint32 count=p32(128);
	if(!count || count>4096 || count>quint32((profile.size()-132)/12))return fail();
	QByteArray data;QSet<quint32> tags;
	for(quint32 n=0;n<count;++n){const auto tag=p32(132+n*12),at=p32(136+n*12),size=p32(140+n*12);
		if(tags.contains(tag)||at%4||at<132+count*12||size<8||quint64(at)+size>quint64(profile.size()))return fail();tags.insert(tag);
		if(tag==0x44324231U)data=profile.mid(at,size);
	}
	if(data.isEmpty())return {}; // Other intents do not override relative intent.
	if(quint8(profile.at(8))!=4 || profile.mid(16,4)!="Lab " || (profile.mid(20,4)!="Lab "&&profile.mid(20,4)!="XYZ "))return fail();
	if(data.size()<24 || data.left(4)!="mpet" || data.mid(4,4)!=QByteArray(4,0))return fail();
	const auto d32=[&](int at){return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(data.constData()+at));};
	const auto d16=[&](int at){return qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(data.constData()+at));};
	const auto number=[&](int at){const quint32 bits=d32(at);float value;std::memcpy(&value,&bits,sizeof(value));return double(value);};
	const auto elements=d32(12);if(d16(8)!=3||d16(10)!=3||!elements||elements>32||16+8*elements>quint32(data.size()))return fail();
	std::array<double,3> low{0,-128,-128},high{100,127,127};
	QList<QPair<int,int>> regions;
	for(quint32 n=0;n<elements;++n){const quint32 at=d32(16+n*8),size=d32(20+n*8);
		if(at%4||at<16+8*elements||size<12||quint64(at)+size>quint64(data.size()))return fail();
		for(const auto& region:regions)if(at<quint32(region.second)&&at+size>quint32(region.first)&&!(at==quint32(region.first)&&at+size==quint32(region.second)))return fail();
		regions.append({int(at),int(at+size)});
		if(data.mid(at+4,4)!=QByteArray(4,0)||d16(at+8)!=3||d16(at+10)!=3)return fail();
		std::array<double,3> nextLow{},nextHigh{};
		if(data.mid(at,4)=="matf"){
			if(size!=60)return fail();
			for(int row=0;row<3;++row){const double offset=number(at+48+row*4);if(!std::isfinite(offset))return fail();double lower=offset,upper=offset,work=std::abs(offset);
				for(int col=0;col<3;++col){const double value=number(at+12+(row*3+col)*4);if(!std::isfinite(value))return fail();const double a=value*low[col],b=value*high[col];lower+=qMin(a,b);upper+=qMax(a,b);work+=qMax(std::abs(a),std::abs(b));}
				if(!std::isfinite(work)||work>1e10)return fail();nextLow[row]=lower;nextHigh[row]=upper;}
		}else if(data.mid(at,4)=="clut"){
			if(size<28||data.mid(at+15,13)!=QByteArray(13,0))return fail();quint32 points=1;
			for(int c=0;c<3;++c){const int grid=quint8(data.at(at+12+c));if(grid<2||grid>33)return fail();points*=grid;}
			if(size!=28+points*12)return fail();nextLow.fill(1e10);nextHigh.fill(-1e10);
			for(quint32 p=0;p<points;++p)for(int c=0;c<3;++c){const double value=number(at+28+(p*3+c)*4);if(!std::isfinite(value)||std::abs(value)>1e10)return fail();nextLow[c]=qMin(nextLow[c],value);nextHigh[c]=qMax(nextHigh[c],value);}
		}else if(data.mid(at,4)=="cvst") {
			if(size<36)return fail();QList<QPair<int,int>> curves;
			for(int c=0;c<3;++c){const quint32 offset=d32(at+12+c*8),length=d32(at+16+c*8);
				if(offset%4||offset<36||length<12||quint64(offset)+length>size)return fail();
				for(const auto& curve:curves)if(offset<quint32(curve.second)&&offset+length>quint32(curve.first)&&!(offset==quint32(curve.first)&&offset+length==quint32(curve.second)))return fail();
				curves.append({int(offset),int(offset+length)});
				if(!labFloatCurveRange(data,at+offset,length,low[c],high[c],nextLow[c],nextHigh[c]))return fail();
			}
		}else if(data.mid(at,4)=="bACS"||data.mid(at,4)=="eACS") {
			// ICC 10.16.2.5 requires pass-through, irrespective of the opaque
			// four-byte signature payload. Do not infer pairing or a CAM model.
			if(size!=16)return fail();nextLow=low;nextHigh=high;
		}else return fail();
		low=nextLow;high=nextHigh;
	}
	return {};
}

inline Result decode(const QByteArray& bytes)
{
	const auto fail = [](const QString& why) -> Result {
		return {{}, QStringLiteral("PSD EPUB conversion: ") + why +
			QStringLiteral(" Use flattened 8-bit RGB/indexed/grayscale/Lab/profile-tagged CMYK, or bounded 16/32-bit RGB/grayscale and 16-bit Lab/profile-tagged CMYK with raw/RLE/ZIP (with or without prediction). Higher depths are limited to 4 million pixels; 32-bit requires finite SDR samples and an explicit linear RGB/Gray profile or untagged linear sRGB. Otherwise prepare a colour-managed PNG copy. The source is unchanged.")};
	};
	if (bytes.size() < 40 || bytes.size() > maxInputBytes || !bytes.startsWith("8BPS"))
		return fail(QStringLiteral("Invalid/truncated header or input exceeds 128 MiB."));
	const auto u16 = [&](qsizetype at) { return qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(bytes.constData()+at)); };
	const auto u32 = [&](qsizetype at) { return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(bytes.constData()+at)); };
	const bool grayscale = u16(24) == 1;
	const bool indexed = u16(24) == 2;
	const bool cmyk = u16(24) == 4;
	const bool lab = u16(24) == 9;
	const int channels = cmyk ? 4 : grayscale || indexed ? 1 : 3;
	const int depth=u16(22);const bool highDepth=depth==16||depth==32;
	if(lab&&depth==32)return fail(QStringLiteral("32-bit Lab is not a supported Photoshop mode/depth combination. Adobe documents Lab at 8/16 bits per channel; no float Lab encoding is guessed."));
	if(cmyk&&depth==32)return fail(QStringLiteral("32-bit CMYK is not a supported Photoshop mode/depth combination. Prepare an 8/16-bit profile-tagged export copy; no floating CMYK encoding is inferred."));
	if (u16(4) != 1 || bytes.mid(6,6) != QByteArray(6,0) || u16(12) != channels || (depth!=8&&(!highDepth||(!grayscale&&!cmyk&&!lab&&u16(24)!=3))) || (!lab && !grayscale && !indexed && !cmyk && u16(24) != 3))
		return fail(QStringLiteral("PSD version 1 supports 8-bit RGB/Lab (three channels), CMYK (four channels), indexed/grayscale (one channel), and 16/32-bit RGB/grayscale (three/one channels), plus 16-bit Lab/CMYK (three/four channels), with raw/RLE/ZIP compression. PSB, extra/alpha channels, 32-bit Lab/CMYK and other unsupported modes require separate conversion."));
	const quint32 height = u32(14), width = u32(18);
	if (!width || !height || width > 30000 || height > 30000 || qint64(width)*height > maxPixels)
		return fail(QStringLiteral("Dimensions exceed 30000 pixels per side or 16 million source pixels."));
	if(highDepth&&qint64(width)*height>4000000)return fail(QStringLiteral("Higher-depth RGB/grayscale/CMYK/Lab is limited to 4 million pixels to bound precision-preserving buffers."));
	qsizetype offset = 26;
	const auto takeSection = [&](qsizetype& start, qsizetype& end) {
		if (bytes.size()-offset < 4) return false;
		const quint32 length = u32(offset); offset += 4;
		if (quint64(length) > quint64(bytes.size()-offset)) return false;
		start = offset; end = offset+length; offset = end; return true;
	};
	qsizetype start=0, end=0;
	if (!takeSection(start,end) || (indexed ? end-start != 768 : start != end))
		return fail(QStringLiteral("Indexed colour requires exactly 768 planar RGB palette bytes; RGB/grayscale/Lab/CMYK colour-mode data must be empty. The section must be complete."));
	const QByteArray palette = indexed ? bytes.mid(start,768) : QByteArray();
	if (!takeSection(start,end) || end-start > 4*1024*1024)
		return fail(QStringLiteral("Image resources are truncated or exceed 4 MiB."));
	QByteArray profile; bool profileSeen=false, untaggedSeen=false, intentionallyUntagged=false;
	int paletteCount=256, transparentIndex=-1; bool paletteCountSeen=false, transparencySeen=false;
	int resourceCount=0;
	while (start < end) {
		if (++resourceCount > 4096 || end-start < 7 || bytes.mid(start,4) != "8BIM")
			return fail(QStringLiteral("Invalid or excessive image resource records."));
		const quint16 id=u16(start+4); start += 6;
		const qsizetype nameBytes=1+quint8(bytes.at(start));
		const qsizetype paddedName=nameBytes+(nameBytes%2);
		if (paddedName > end-start || end-start-paddedName < 4)
			return fail(QStringLiteral("Truncated resource name or size."));
		start += paddedName; const quint32 size=u32(start); start += 4;
		const quint64 paddedSize=quint64(size)+(size%2);
		if (paddedSize > quint64(end-start)) return fail(QStringLiteral("Truncated resource payload."));
		if (id == 0x040f) {
			const quint32 limit=cmyk ? maxCmykIccBytes : maxIccBytes;
			if (profileSeen || size < 128 || size > limit)
				return fail(QStringLiteral("Duplicate, truncated or oversized ICC profile (maximum %1 MiB for this source mode).").arg(cmyk ? 2 : 1));
			profileSeen=true; profile=bytes.mid(start,size);
		} else if (id == 0x0411) {
			if (untaggedSeen || size != 1 || quint8(bytes.at(start)) > 1)
				return fail(QStringLiteral("Invalid/duplicate untagged-profile policy."));
			untaggedSeen=true; intentionallyUntagged=bytes.at(start)!=0;
		} else if (indexed && id == 0x0416) {
			if (paletteCountSeen || size != 2 || !u16(start) || u16(start) > 256)
				return fail(QStringLiteral("Invalid/duplicate indexed palette count; require 1 to 256 defined colours."));
			paletteCountSeen=true; paletteCount=u16(start);
		} else if (indexed && id == 0x0417) {
			if (transparencySeen || size != 2 || u16(start) > 255)
				return fail(QStringLiteral("Invalid/duplicate palette transparency; require a single index from 0 to 255, or omit the resource."));
			transparencySeen=true; transparentIndex=u16(start);
		}
		start += qsizetype(paddedSize);
	}
	if (transparentIndex >= paletteCount)
		return fail(QStringLiteral("The transparent index refers to an undefined palette entry."));
	QColorSpace colorSpace;
	QByteArray grayIcc,cmykIcc,labIcc;
	if(cmyk && !profileSeen)
		return fail(QStringLiteral("CMYK needs an embedded CMYK ICC profile. No default print profile or arithmetic ink-to-RGB approximation is assumed."));
	if (profileSeen) {
		if (intentionallyUntagged || profile.mid(16,4) != (lab ? "Lab " : cmyk ? "CMYK" : grayscale ? "GRAY" : "RGB ") || profile.mid(36,4) != "acsp" ||
			qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(profile.constData())) != quint32(profile.size()))
			return fail(QStringLiteral("Conflicting, mismatched or incomplete ICC profile."));
		if (grayscale || cmyk || lab) {
			const QString model=lab ? QStringLiteral("Lab") : cmyk ? QStringLiteral("CMYK") : QStringLiteral("Gray");
			// Keep non-RGB source profiles/data separate for Qt 6.5 and the
			// application's existing LittleCMS dependency. Never attach a
			// Gray/CMYK/Lab ICC profile to RGB sample pixels.
			if (profile.size()<132 || (quint8(profile.at(8))!=2 && quint8(profile.at(8))!=4))
				return fail(QStringLiteral("%1 ICC requires a complete v2/v4 header and tag directory.").arg(model));
			const auto p32=[&](qsizetype at){return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(profile.constData()+at));};
			const quint32 count=p32(128);
			if (!count || count>4096 || count>quint32((profile.size()-132)/12))
				return fail(QStringLiteral("%1 ICC has an invalid or excessive tag directory.").arg(model));
			QSet<quint32> tags;
			for(quint32 n=0;n<count;++n) {
				const quint32 tag=p32(132+n*12);
				if(tags.contains(tag))return fail(QStringLiteral("%1 ICC has duplicate tag signatures.").arg(model));
				tags.insert(tag);
				const quint32 at=p32(136+n*12),size=p32(140+n*12);
				if(at%4 || at<132+count*12 || size<8 || quint64(at)+size>quint64(profile.size()))
					return fail(QStringLiteral("%1 ICC tag payload is unaligned, overlapping the directory or truncated.").arg(model));
			}
			if(lab){const auto problem=labFloatProblem(profile);if(!problem.isEmpty())return fail(problem);labIcc=profile;}
			else if(cmyk)cmykIcc=profile;else grayIcc=profile; // CMM validates actual colour transforms.
		} else {
			colorSpace=QColorSpace::fromIccProfile(profile);
			if (!colorSpace.isValid()) return fail(QStringLiteral("ICC profile cannot be interpreted; no silent sRGB relabelling."));
		}
	}
	if (!takeSection(start,end) || (start != end && (end-start != 8 || bytes.mid(start,8) != QByteArray(8,0))))
		return fail(QStringLiteral("Layer/mask data is not empty. Layer visibility, masks and stored merged composites are not guessed."));
	if (bytes.size()-offset < 2) return fail(QStringLiteral("Missing composite compression field."));
	const quint16 compression=u16(offset); offset += 2;
	if (compression > 3) return fail(QStringLiteral("Unknown composite compression method."));
	if(depth==32&&grayscale&&!grayIcc.isEmpty()&&!PsdZip::linearGrayProfile(grayIcc))
		return fail(QStringLiteral("32-bit grayscale requires an explicit identity kTRC in a Gray XYZ input/display/output profile, or untagged linear sRGB. Nonlinear, LUT or ambiguous profiles need a prepared export copy."));
	if(depth==32&&colorSpace.isValid()&&colorSpace.transferFunction()!=QColorSpace::TransferFunction::Linear)
		return fail(QStringLiteral("32-bit RGB requires an explicit linear RGB profile or untagged linear sRGB. Nonlinear/ambiguous profiles need a prepared export copy; no guessed transfer function."));
	const qsizetype rows=qsizetype(height)*channels;
	QByteArray inflated;
	const QByteArray* rawBytes=&bytes;
	qsizetype rawOffset=offset;
	if (highDepth && compression < 2 && !PsdZip::plainComposite(bytes.mid(offset), qsizetype(width)*(depth/8), rows, compression == 1, inflated))
		return fail(QStringLiteral("Raw/PackBits higher-depth composite must contain exactly the declared byte planes, with complete bounded row tables and packets; truncated, crossing or trailing data is rejected."));
	if (compression >= 2) {
		if (!PsdZip::inflateComposite(bytes.mid(offset),qsizetype(width)*rows*(depth/8),inflated))
			return fail(QStringLiteral("ZIP composite must be one complete checksum-valid zlib stream with exactly the declared plane bytes; truncated, trailing, dictionary or oversized data is rejected."));
		if (compression == 3 && !PsdZip::undoPrediction(inflated,width,rows,depth))
			return fail(QStringLiteral("ZIP prediction requires complete bounded channel scan lines at the declared 8/16/32-bit depth."));
		rawBytes=&inflated;rawOffset=0;
	}
	if(highDepth){
		if(lab){
			QByteArray samples(qsizetype(width)*height*6,Qt::Uninitialized);
			// PSD full-range unsigned Lab16 codes, not ICC v2 PCS0xff00
			// storage or signed chroma. Keep all bits until CMM conversion.
			for(int c=0;c<3;++c)for(quint32 y=0;y<height;++y)for(quint32 x=0;x<width;++x){
				const auto word=qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(inflated.constData()+((qsizetype(c)*height+y)*width+x)*2));
				std::memcpy(samples.data()+((qsizetype(y)*width+x)*3+c)*2,&word,2);
			}
			Result result;result.labSamples=std::move(samples);result.labSize=QSize(int(width),int(height));result.labIcc=labIcc;result.sourceDepth=16;return result;
		}
		if(cmyk){
			QByteArray inks(qsizetype(width)*height*8,Qt::Uninitialized);
			// PSD stores the complement of each ink word. Normalize once at
			// full precision, then use native-endian words for LittleCMS.
			for(int c=0;c<4;++c)for(quint32 y=0;y<height;++y)for(quint32 x=0;x<width;++x){
				const quint16 ink=65535-qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(inflated.constData()+((qsizetype(c)*height+y)*width+x)*2));
				std::memcpy(inks.data()+((qsizetype(y)*width+x)*4+c)*2,&ink,2);
			}
			Result result;result.cmykSamples=std::move(inks);result.cmykSize=QSize(int(width),int(height));result.cmykIcc=cmykIcc;result.sourceDepth=16;return result;
		}
		QImage precise(int(width),int(height),depth==16?QImage::Format_RGBX64:QImage::Format_RGBX32FPx4);if(precise.isNull())return fail(QStringLiteral("Cannot allocate bounded higher-depth pixels."));
		for(quint32 y=0;y<height;++y)for(quint32 x=0;x<width;++x){
			if(depth==16){quint16 value[3];for(int c=0;c<3;++c)value[c]=qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(inflated.constData()+((qsizetype(grayscale?0:c)*height+y)*width+x)*2));reinterpret_cast<QRgba64*>(precise.scanLine(y))[x]=QRgba64::fromRgba64(value[0],value[1],value[2],65535);}
			else{auto* pixel=reinterpret_cast<float*>(precise.scanLine(y))+x*4;for(int c=0;c<3;++c){const auto bits=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(inflated.constData()+((qsizetype(grayscale?0:c)*height+y)*width+x)*4));float value;std::memcpy(&value,&bits,4);if(!std::isfinite(value)||value<0||value>1)return fail(QStringLiteral("32-bit RGB/grayscale samples must be finite SDR values in [0,1]. HDR/negative data needs explicit tone mapping, never silent clipping."));pixel[c]=value;}pixel[3]=1;}
		}
		if(depth==32&&!colorSpace.isValid()&&grayIcc.isEmpty())colorSpace=QColorSpace(QColorSpace::SRgbLinear);
		if(colorSpace.isValid())precise.setColorSpace(colorSpace);Result result;result.image=precise;result.sourceDepth=depth;result.grayscale=grayscale;result.grayIcc=grayIcc;return result;
	}
	if (compression == 0 && bytes.size()-offset != qsizetype(width)*rows)
		return fail(QStringLiteral("Raw composite length does not match its planes."));
	qsizetype rowTable=offset;
	if (compression == 1) {
		if (bytes.size()-offset < rows*2) return fail(QStringLiteral("Truncated RLE row-length table."));
		offset += rows*2; qint64 total=0;
		for (qsizetype row=0; row<rows; ++row) {
			const auto size=u16(rowTable+row*2);
			if (!size || size > width*2+2) return fail(QStringLiteral("RLE row exceeds bounded packet work."));
			total += size;
		}
		if (total != bytes.size()-offset) return fail(QStringLiteral("RLE row lengths do not match the composite payload."));
	}
	QImage image;QByteArray cmykSamples,labSamples;
	if(cmyk)cmykSamples.resize(qsizetype(width)*height*4);
	else if(lab)labSamples.resize(qsizetype(width)*height*3);
	else image=QImage(int(width),int(height),transparentIndex >= 0 ? QImage::Format_ARGB32 : QImage::Format_RGB32);
	if (cmyk ? cmykSamples.size()!=qsizetype(width)*height*4 : lab ? labSamples.size()!=qsizetype(width)*height*3 : image.isNull()) return fail(QStringLiteral("Cannot allocate bounded source pixels."));
	if(!image.isNull())image.fill(Qt::black);
	for (int channel=0; channel<channels; ++channel) for (quint32 y=0; y<height; ++y) {
		auto* pixels=(cmyk||lab) ? nullptr : reinterpret_cast<QRgb*>(image.scanLine(int(y)));
		quint32 x=0;
		bool undefinedIndex=false;
		const auto put = [&](quint8 value) {
			if(cmyk) {
				// PSD composite CMYK planes are inverted; LCMS integer CMYK
				// expects zero for no ink. This is not a colour conversion.
				cmykSamples[(qsizetype(y)*width+x)*4+channel]=char(255-value);
			} else if(lab)labSamples[(qsizetype(y)*width+x)*3+channel]=char(value);
			else if (indexed) {
				if (value >= paletteCount) undefinedIndex=true;
				pixels[x]=qRgba(quint8(palette.at(value)),quint8(palette.at(256+value)),quint8(palette.at(512+value)),value == transparentIndex ? 0 : 255);
			} else if (grayscale) pixels[x]=qRgb(value,value,value);
			else { const int shift=(2-channel)*8; pixels[x]=(pixels[x] & ~(quint32(255)<<shift)) | (quint32(value)<<shift); }
			++x;
		};
		if (compression != 1) {
			while (x<width) put(quint8(rawBytes->at(rawOffset++)));
			if (undefinedIndex) return fail(QStringLiteral("A source pixel refers to an undefined palette entry."));
			continue;
		}
		const qsizetype rowEnd=offset+u16(rowTable+(qsizetype(channel)*height+y)*2);
		while (offset<rowEnd) {
			const int command=quint8(bytes.at(offset++));
			if (command == 128) continue; // PackBits no-op, still within row/work bounds.
			const quint32 count=command<128 ? command+1 : 257-command;
			if (count > width-x || (command<128 ? qsizetype(count) : 1) > rowEnd-offset)
				return fail(QStringLiteral("RLE packet crosses a row or is truncated."));
			if (command<128) for (quint32 n=0; n<count; ++n) put(quint8(bytes.at(offset++)));
			else { const quint8 value=quint8(bytes.at(offset++)); for (quint32 n=0; n<count; ++n) put(value); }
		}
		if (x != width) return fail(QStringLiteral("RLE row does not produce the declared width."));
		if (undefinedIndex) return fail(QStringLiteral("A source pixel refers to an undefined palette entry."));
	}
	if (colorSpace.isValid()) image.setColorSpace(colorSpace);
	return {image,{},grayscale,grayIcc,cmykSamples,cmyk ? QSize(int(width),int(height)) : QSize(),cmykIcc,labSamples,lab ? QSize(int(width),int(height)) : QSize(),labIcc};
}
}
#endif
