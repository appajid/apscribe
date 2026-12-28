/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef PSDZIP_H
#define PSDZIP_H

#include <QByteArray>
#include <zlib.h>
#include <utility>
#include <QtEndian>
#include <cmath>
#include <cstring>
#include <limits>
#include <QSet>

// Bounded PSD compression 2/3 composite: one zlib-wrapped planar stream,
// not a ZIP archive, gzip or raw deflate. Depth-specific row prediction is
// bitwise only; callers decide supported colour/sample interpretation.
namespace PsdZip
{
// Shared bounded byte-plane expansion for flattened raw/PackBits composites.
// Colour interpretation and 16/32-bit precision policy belong to the caller.
inline bool plainComposite(const QByteArray& input, qsizetype rowBytes, qsizetype rows, bool rle, QByteArray& output)
{
	output.clear();
	if (input.isEmpty() || input.size() > 128 * 1024 * 1024 || rowBytes <= 0 || rowBytes > 120000 ||
		rows <= 0 || rows > 120000 || rows > 64000000 / rowBytes) return false;
	const qsizetype expected = rowBytes * rows;
	if (!rle) {
		if (input.size() != expected) return false;
		output = input;
		return true;
	}
	if (input.size() < rows * 2) return false;
	const auto length = [&](qsizetype row) { return qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(input.constData() + row * 2)); };
	qint64 total = 0;
	for (qsizetype row = 0; row < rows; ++row) {
		const auto size = length(row);
		if (!size || size > rowBytes * 2 + 2) return false;
		total += size;
	}
	if (total != input.size() - rows * 2) return false;
	QByteArray decoded(expected, Qt::Uninitialized);
	qsizetype offset = rows * 2;
	for (qsizetype row = 0; row < rows; ++row) {
		const qsizetype end = offset + length(row);
		qsizetype written = 0;
		while (offset < end) {
			const int command = quint8(input.at(offset++));
			if (command == 128) continue; // Work remains bounded by the row's stored length.
			const int count = command < 128 ? command + 1 : 257 - command;
			if (count > rowBytes - written || (command < 128 ? count : 1) > end - offset) return false;
			if (command < 128) {
				std::memcpy(decoded.data() + row * rowBytes + written, input.constData() + offset, count);
				offset += count;
			} else std::memset(decoded.data() + row * rowBytes + written, quint8(input.at(offset++)), count);
			written += count;
		}
		if (written != rowBytes) return false;
	}
	output = std::move(decoded);
	return true;
}
// Conservative transfer gate for floating Gray samples. This is not an ICC
// colour transform: the existing CMM still validates/interprets the profile.
// Only an explicit identity kTRC in an XYZ input/display/output Gray profile
// is accepted. Never guess whether a LUT or sampled curve is scene-linear.
inline bool linearGrayProfile(const QByteArray& profile)
{
	if(profile.size()<132 || profile.size()>1024*1024 || profile.mid(16,4)!="GRAY" ||
		profile.mid(20,4)!="XYZ " || profile.mid(36,4)!="acsp" ||
		(profile.mid(12,4)!="mntr" && profile.mid(12,4)!="scnr" && profile.mid(12,4)!="prtr") ||
		(quint8(profile.at(8))!=2 && quint8(profile.at(8))!=4))return false;
	const auto u32=[&](int at){return qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(profile.constData()+at));};
	if(u32(0)!=quint32(profile.size()))return false;
	const auto count=u32(128);if(!count || count>4096 || count>quint32((profile.size()-132)/12))return false;
	QSet<quint32> tags;QByteArray curve,white;
	for(quint32 n=0;n<count;++n){
		const auto tag=u32(132+n*12),at=u32(136+n*12),size=u32(140+n*12);
		if(tags.contains(tag)||at%4||at<132+count*12||size<8||quint64(at)+size>quint64(profile.size()))return false;
		tags.insert(tag);
		if((tag&0xfffffffcU)==0x41324230U || (tag&0xfffffffcU)==0x42324130U ||
			(tag&0xfffffffcU)==0x44324230U || (tag&0xfffffffcU)==0x42324430U)return false;
		if(tag==0x6b545243U)curve=profile.mid(at,size);
		if(tag==0x77747074U)white=profile.mid(at,size);
	}
	if(white.size()!=20||white.left(8)!=QByteArray("XYZ ",4)+QByteArray(4,0))return false;
	for(int n=0;n<3;++n){const auto value=qFromBigEndian<qint32>(reinterpret_cast<const uchar*>(white.constData()+8+n*4));if(value<0||(n==1&&value==0))return false;}
	if(curve.left(8)==QByteArray("curv",4)+QByteArray(4,0)){
		if(curve.size()==12 && curve.mid(8,4)==QByteArray(4,0))return true;
		return curve.size()==14 && curve.mid(8,6)==QByteArray::fromHex("000000010100");
	}
	return curve.size()==16 && curve.left(16)==QByteArray("para",4)+QByteArray(8,0)+QByteArray::fromHex("00010000");
}
inline bool inflateComposite(const QByteArray& input, qsizetype expected, QByteArray& output)
{
	output.clear();
	if (input.isEmpty() || input.size() > 128 * 1024 * 1024 || expected <= 0 || expected > 64000000)
		return false;
	QByteArray decoded(expected + 1, Qt::Uninitialized); // Sentinel room detects overlong output.
	z_stream stream {};
	stream.next_in = reinterpret_cast<Bytef*>(const_cast<char*>(input.constData()));
	stream.avail_in = static_cast<uInt>(input.size());
	stream.next_out = reinterpret_cast<Bytef*>(decoded.data());
	stream.avail_out = static_cast<uInt>(decoded.size());
	if (inflateInit(&stream) != Z_OK)
		return false;
	const int status = inflate(&stream, Z_FINISH);
	const bool complete = status == Z_STREAM_END && stream.avail_in == 0 && stream.total_out == static_cast<uLong>(expected);
	const int ended = inflateEnd(&stream);
	if (!complete || ended != Z_OK)
		return false;
	decoded.resize(expected);
	output = std::move(decoded);
	return true;
}
inline bool undoPrediction8(QByteArray& planes, qsizetype width, qsizetype rows)
{
	// Each channel scan line has its own first sample; never carry into the
	// next row/plane. Unsigned modulo-256 addition restores horizontal deltas.
	if (width <= 0 || width > 30000 || rows <= 0 || rows > 64000000 / width || planes.size() != width * rows)
		return false;
	auto* bytes = reinterpret_cast<unsigned char*>(planes.data());
	for (qsizetype row = 0; row < rows; ++row)
		for (qsizetype x = 1; x < width; ++x)
			bytes[row * width + x] = static_cast<unsigned char>(unsigned(bytes[row * width + x]) + bytes[row * width + x - 1]);
	return true;
}
inline bool undoPrediction(QByteArray& planes, qsizetype width, qsizetype rows, int depth)
{
	if(depth==8)return undoPrediction8(planes,width,rows);
	if((depth!=16&&depth!=32)||width<=0||width>30000||rows<=0||rows>64000000/(width*(depth/8))||planes.size()!=width*rows*(depth/8))return false;
	const qsizetype stride=depth/8,rowBytes=width*stride;
	if(depth==16){
		auto* p=reinterpret_cast<uchar*>(planes.data());
		for(qsizetype row=0;row<rows;++row)for(qsizetype x=1;x<width;++x){auto* at=p+row*rowBytes+x*2;const auto value=quint16(quint32(qFromBigEndian<quint16>(at))+qFromBigEndian<quint16>(at-2));qToBigEndian(value,at);}
	}else{
		// 32-bit prediction accumulates BYTES across the four byte planes of
		// each row, then unshuffles those planes into big-endian float samples.
		auto* p=reinterpret_cast<uchar*>(planes.data());QByteArray scratch(rowBytes,Qt::Uninitialized);
		for(qsizetype row=0;row<rows;++row){auto* at=p+row*rowBytes;for(qsizetype n=1;n<rowBytes;++n)at[n]=uchar(unsigned(at[n])+at[n-1]);
			for(qsizetype x=0;x<width;++x)for(qsizetype byte=0;byte<4;++byte)scratch[x*4+byte]=char(at[byte*width+x]);std::memcpy(at,scratch.constData(),rowBytes);}
	}
	return true;
}
inline bool rgbPreview8(QByteArray& planes,int depth,bool encodeLinear)
{
	if((depth!=16&&depth!=32)||planes.size()>64000000||planes.size()%(depth/8))return false;
	static_assert(sizeof(float)==4&&std::numeric_limits<float>::is_iec559);
	const qsizetype count=planes.size()/(depth/8);QByteArray preview(count,Qt::Uninitialized);
	for(qsizetype n=0;n<count;++n){double value;
		if(depth==16)value=qFromBigEndian<quint16>(reinterpret_cast<const uchar*>(planes.constData()+n*2))/65535.0;
		else{const auto bits=qFromBigEndian<quint32>(reinterpret_cast<const uchar*>(planes.constData()+n*4));float sample;std::memcpy(&sample,&bits,4);value=sample;if(!std::isfinite(value)||value<0||value>1)return false;}
		if(encodeLinear)value=value<=.0031308?12.92*value:1.055*std::pow(value,1.0/2.4)-.055;
		preview[n]=char(std::lround(value*255));
	}
	planes=std::move(preview);return true;
}
}
#endif
