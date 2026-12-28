/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef EPUBSVG_H
#define EPUBSVG_H

#include <QColor>
#include <QColorSpace>
#include <QImage>
#include <QPainter>
#include <QRegularExpression>
#include <QSet>
#include <QSvgRenderer>
#include <QXmlStreamReader>
#include <algorithm>
#include <cmath>

namespace EpubSvg
{
// Deliberately static, non-text original-source artwork. Never hand unvetted
// XML to a reader or substitute an editor thumbnail/optional image codec.
inline QImage decode(const QByteArray& bytes, QString& problem, double cropLogicalExtent = 0, int* sampleScale = nullptr, double minimumScale = 1)
{
	const auto fail = [&](const QString& reason) -> QImage {
		problem = QStringLiteral("SVG source conversion: %1 Use a self-contained static path/shape/gradient SVG, or prepare a colour-managed PNG copy. Text, images, external references, stylesheets, filters, patterns, masks and animation are not flattened automatically.").arg(reason);
		return {};
	};
	if (bytes.isEmpty() || bytes.size() > 4 * 1024 * 1024) return fail(QStringLiteral("source must be at most 4 MiB."));
	const QSet<QString> tags {"svg","g","defs","path","rect","circle","ellipse","line","polyline","polygon","linearGradient","radialGradient","stop","title","desc"};
	const QSet<QString> paint {"fill","stroke","color","fill-opacity","stroke-opacity","opacity","fill-rule","stroke-width","stroke-linecap","stroke-linejoin","stroke-miterlimit","stroke-dasharray","stroke-dashoffset","display","visibility","stop-color","stop-opacity"};
	const QRegularExpression idPattern(QStringLiteral("^[A-Za-z_][A-Za-z0-9_.-]{0,127}$"));
	const QRegularExpression number(QStringLiteral("[-+]?(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+)(?:[eE][-+]?[0-9]+)?"));
	const QRegularExpression scalar(QStringLiteral("^([-+]?(?:[0-9]+(?:\\.[0-9]*)?|\\.[0-9]+)(?:[eE][-+]?[0-9]+)?)(px|pt|pc|mm|cm|in|%)?$"));
	const QRegularExpression reference(QStringLiteral("^url\\(\\s*#([A-Za-z_][A-Za-z0-9_.-]{0,127})\\s*\\)$"));
	QHash<QString,QString> ids;QSet<QString> references;QStringList stack;int elements=0,numbers=0;qsizetype geometry=0;
	const auto list = [&](const QString& value, int min, int max) {
		QString rest=value;auto matches=number.globalMatch(value);int count=0;
		while(matches.hasNext()){const auto match=matches.next();bool ok=false;const double n=match.captured().toDouble(&ok);if(!ok||!std::isfinite(n)||std::abs(n)>1000000||++numbers>32000)return false;++count;}
		rest.remove(number);rest.remove(QRegularExpression(QStringLiteral("[\\s,]")));return rest.isEmpty()&&count>=min&&count<=max;
	};
	const auto length = [&](const QString& value, double minimum, double maximum) {
		const auto match=scalar.match(value);if(!match.hasMatch())return false;bool ok=false;const auto n=match.captured(1).toDouble(&ok);return ok&&std::isfinite(n)&&n>=minimum&&n<=maximum;
	};
	const auto color = [&](const QString& value, bool allowReference) {
		const auto ref=reference.match(value);if(ref.hasMatch()){if(!allowReference)return false;references.insert(ref.captured(1));return true;}
		if(value==QLatin1String("none"))return allowReference;
		if(value==QLatin1String("currentColor"))return true;
		if(value.startsWith('#')&&value.size()!=4&&value.size()!=7)return false;
		return QColor(value).isValid();
	};
	const auto property = [&](const QString& name,const QString& value) {
		if(!paint.contains(name)||value.size()>1024)return false;
		if(name==QLatin1String("fill")||name==QLatin1String("stroke")||name==QLatin1String("color")||name==QLatin1String("stop-color"))return color(value,name==QLatin1String("fill")||name==QLatin1String("stroke"));
		if(name.endsWith(QLatin1String("opacity")))return length(value,0,1)&&!value.contains('%')&&!value.contains(QRegularExpression(QStringLiteral("[a-df-zA-DF-Z]")));
		if(name==QLatin1String("fill-rule"))return value==QLatin1String("nonzero")||value==QLatin1String("evenodd");
		if(name==QLatin1String("stroke-linecap"))return QStringList{"butt","round","square"}.contains(value);
		if(name==QLatin1String("stroke-linejoin"))return QStringList{"miter","round","bevel"}.contains(value);
		if(name==QLatin1String("display"))return value==QLatin1String("none")||value==QLatin1String("inline");
		if(name==QLatin1String("visibility"))return value==QLatin1String("visible")||value==QLatin1String("hidden");
		if(name==QLatin1String("stroke-dasharray")){if(value==QLatin1String("none"))return true;if(!list(value,1,64))return false;auto n=number.globalMatch(value);double total=0;while(n.hasNext()){const auto v=n.next().captured().toDouble();if(v<0)return false;total+=v;}return total>0&&total<=100000;}
		return length(value,name==QLatin1String("stroke-dashoffset")?-10000:0,10000);
	};
	const auto transform = [&](const QString& value) {
		const QRegularExpression call(QStringLiteral("(matrix|translate|scale|rotate|skewX|skewY)\\s*\\(([^()]*)\\)"));
		int end=0,count=0;auto matches=call.globalMatch(value);
		while(matches.hasNext()){const auto match=matches.next();if(!value.mid(end,match.capturedStart()-end).trimmed().isEmpty()||++count>32)return false;const auto name=match.captured(1),args=match.captured(2);int min=1,max=2;if(name==QLatin1String("matrix"))min=max=6;else if(name==QLatin1String("rotate")){if(!list(args,1,3))return false;auto n=number.globalMatch(args);int size=0;while(n.hasNext()){n.next();++size;}if(size!=1&&size!=3)return false;end=match.capturedEnd();continue;}else if(name.startsWith(QLatin1String("skew")))max=1;if(!list(args,min,max))return false;end=match.capturedEnd();}
		return count>0&&value.mid(end).trimmed().isEmpty();
	};
	const auto pathSyntax = [&](const QString& value) {
		const QRegularExpression token(QStringLiteral("[MmZzLlHhVvCcSsQqTtAa]|(?:")+number.pattern()+QStringLiteral(")"));
		QChar command;int arity=0,values=0,end=0,segments=0;bool previousCommand=false;
		const auto complete = [&]() { return !command.isNull() && (arity==0?values==0:values>=arity&&values%arity==0); };
		auto tokens=token.globalMatch(value);
		while(tokens.hasNext()){
			const auto match=tokens.next();const auto text=match.captured();const bool nextCommand=text.size()==1&&text[0].isLetter();const auto gap=value.mid(end,match.capturedStart()-end);
			if(!QRegularExpression(QStringLiteral("^\\s*,?\\s*$")).match(gap).hasMatch()||(gap.contains(',')&&(nextCommand||previousCommand)))return false;
			if(nextCommand){if(command.isNull()){if(text!=QLatin1String("M")&&text!=QLatin1String("m"))return false;}else if(!complete())return false;
				command=text[0].toUpper();values=0;arity=command==QLatin1Char('Z')?0:command==QLatin1Char('H')||command==QLatin1Char('V')?1:command==QLatin1Char('C')?6:command==QLatin1Char('S')||command==QLatin1Char('Q')?4:command==QLatin1Char('A')?7:2;
			}else{if(command.isNull()||arity==0)return false;const double n=text.toDouble();if(command==QLatin1Char('A')&&((values%7<2&&n<0)||((values%7==3||values%7==4)&&n!=0&&n!=1)))return false;
				if(values%arity==0){segments+=command==QLatin1Char('A')?8:1;if(segments>2048)return false;}++values;}
			previousCommand=nextCommand;end=match.capturedEnd();
		}
		return complete()&&segments>0&&value.mid(end).trimmed().isEmpty();
	};
	QXmlStreamReader xml(bytes);
	while(!xml.atEnd()){
		xml.readNext();
		if(xml.isDTD()||xml.isEntityReference()||xml.isProcessingInstruction())return fail(QStringLiteral("DTD/entities/processing instructions are not allowed."));
		if(xml.isStartElement()){
			const auto tag=xml.name().toString();if(xml.namespaceUri()!=QLatin1String("http://www.w3.org/2000/svg")||!tags.contains(tag)||++elements>4096||stack.size()>=64||(stack.isEmpty()?tag!=QLatin1String("svg"):tag==QLatin1String("svg")))return fail(QStringLiteral("unsupported element, namespace, nesting or element count."));
			if(!stack.isEmpty()){
				const auto parent=stack.last();const bool gradient=parent==QLatin1String("linearGradient")||parent==QLatin1String("radialGradient");
				if(parent==QLatin1String("title")||parent==QLatin1String("desc")||parent==QLatin1String("stop")||
					(tag==QLatin1String("stop")&&!gradient)||(gradient&&tag!=QLatin1String("stop")&&tag!=QLatin1String("title")&&tag!=QLatin1String("desc"))||
					(QStringList{"path","rect","circle","ellipse","line","polyline","polygon"}.contains(parent)&&tag!=QLatin1String("title")&&tag!=QLatin1String("desc")))return fail(QStringLiteral("unsupported child-element structure."));
			}
			stack.append(tag);
			for(const auto& attr:xml.attributes()){
				const auto name=attr.name().toString(),value=attr.value().toString().trimmed();if(!attr.namespaceUri().isEmpty()||value.size()>262144)return fail(QStringLiteral("unsupported namespaced or excessive attribute."));
				bool valid=false;
				if(name==QLatin1String("id")){valid=idPattern.match(value).hasMatch()&&!ids.contains(value);if(valid)ids.insert(value,tag);}
				else if(paint.contains(name))valid=property(name,value);
				else if(name==QLatin1String("style")){valid=true;for(const auto& part:value.split(';',Qt::SkipEmptyParts)){const auto entry=part.split(':');if(entry.size()!=2||!property(entry[0].trimmed(),entry[1].trimmed())){valid=false;break;}}}
				else if(name==QLatin1String("transform")||name==QLatin1String("gradientTransform"))valid=transform(value);
				else if(tag==QLatin1String("svg")&&name==QLatin1String("version"))valid=value==QLatin1String("1.0")||value==QLatin1String("1.1");
				else if(tag==QLatin1String("svg")&&name==QLatin1String("viewBox")){valid=list(value,4,4);if(valid){auto n=number.globalMatch(value);for(int i=0;i<4;++i){const double v=n.next().captured().toDouble();if(i>=2&&v<=0)valid=false;}}}
				else if(tag==QLatin1String("svg")&&name==QLatin1String("preserveAspectRatio"))valid=QRegularExpression(QStringLiteral("^(none|x(Min|Mid|Max)Y(Min|Mid|Max)( (meet|slice))?)$")).match(value).hasMatch();
				else if(name==QLatin1String("gradientUnits"))valid=value==QLatin1String("userSpaceOnUse")||value==QLatin1String("objectBoundingBox");
				else if(name==QLatin1String("spreadMethod"))valid=QStringList{"pad","reflect","repeat"}.contains(value);
				else if(name==QLatin1String("offset")&&tag==QLatin1String("stop"))valid=length(value,0,value.endsWith('%')?100:1)&&QRegularExpression(QStringLiteral("^")+number.pattern()+QStringLiteral("%?$")).match(value).hasMatch();
				else if(name==QLatin1String("d")&&tag==QLatin1String("path")){geometry+=value.size();valid=geometry<=524288&&list(QString(value).replace(QRegularExpression(QStringLiteral("[MmZzLlHhVvCcSsQqTtAa]")),QStringLiteral(" ")),2,32000)&&pathSyntax(value);}
				else if(name==QLatin1String("points")&&(tag==QLatin1String("polyline")||tag==QLatin1String("polygon"))){geometry+=value.size();valid=geometry<=524288&&list(value,4,16000);if(valid){auto n=number.globalMatch(value);int size=0;while(n.hasNext()){n.next();++size;}valid=size%2==0;}}
				else if(QStringList{"x","y","x1","x2","y1","y2","cx","cy","fx","fy"}.contains(name))valid=length(value,-1000000,1000000);
				else if(QStringList{"width","height","r","rx","ry"}.contains(name))valid=length(value,0,1000000)&&!(tag==QLatin1String("svg")&&value.contains('%'));
				if(!valid)return fail(QStringLiteral("unsupported or malformed '%1' attribute on %2.").arg(name,tag));
			}
		}else if(xml.isEndElement())stack.removeLast();
		else if(xml.isCharacters()&&!xml.isWhitespace()&&(stack.isEmpty()||(stack.last()!=QLatin1String("title")&&stack.last()!=QLatin1String("desc"))))return fail(QStringLiteral("visible text is not converted to artwork."));
	}
	if(xml.hasError()||elements<2||!stack.isEmpty())return fail(QStringLiteral("malformed or empty SVG."));
	for(const auto& id:references)if(!ids.contains(id)||(ids[id]!=QLatin1String("linearGradient")&&ids[id]!=QLatin1String("radialGradient")))return fail(QStringLiteral("paint reference is missing or is not a supported gradient."));
	QSvgRenderer renderer;
#if QT_VERSION >= QT_VERSION_CHECK(6, 7, 0)
	renderer.setOptions(QtSvg::NoOption); // Do not inherit AssumeTrustedSource from environment/global defaults.
#endif
	if(!renderer.load(bytes)||!renderer.isValid()||renderer.animated())return fail(QStringLiteral("static SVG cannot be rendered completely."));
	const auto size=renderer.defaultSize();const auto box=renderer.viewBoxF();
	if(size.width()<1||size.height()<1||size.width()>8192||size.height()>8192||qint64(size.width())*size.height()>16000000||!std::isfinite(box.x())||!std::isfinite(box.y())||!std::isfinite(box.width())||!std::isfinite(box.height())||box.width()<=0||box.height()<=0)return fail(QStringLiteral("intrinsic raster grid exceeds 8192 px per side or 16 million pixels, or viewBox is invalid."));
	int scale=1;
	if(sampleScale){
		if(!std::isfinite(cropLogicalExtent)||cropLogicalExtent<0||!std::isfinite(minimumScale)||minimumScale<0||minimumScale>8192)return fail(QStringLiteral("invalid or excessive vector sampling requirement."));
		const double longest=std::max({double(size.width()),double(size.height()),cropLogicalExtent});
		// Render original vectors sharply, not an enlarged intrinsic thumbnail.
		// Preserve their logical display width separately in the typed asset.
		scale=std::max(1,std::min(int(std::ceil(2048/longest)),std::max(1,int(std::floor(4000/longest)))));
		scale=std::max(scale,int(std::ceil(minimumScale)));
		*sampleScale=scale;
	}
	const QSize raster(size.width()*scale,size.height()*scale);
	if(raster.width()>8192||raster.height()>8192||qint64(raster.width())*raster.height()>16000000)return fail(QStringLiteral("sharp vector sampling exceeds the bounded output grid."));
	QImage image(raster,QImage::Format_ARGB32_Premultiplied);if(image.isNull())return fail(QStringLiteral("cannot allocate the bounded vector raster grid."));image.fill(Qt::transparent);image.setColorSpace(QColorSpace(QColorSpace::SRgb));
	QPainter painter(&image);painter.setRenderHint(QPainter::Antialiasing);renderer.render(&painter,QRectF(0,0,raster.width(),raster.height()));painter.end();problem.clear();return image;
}
}
#endif
