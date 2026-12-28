/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef EPUBFIXEDEXPORTPRESETS_H
#define EPUBFIXEDEXPORTPRESETS_H

#include "epubexportpresets.h"
#include <cmath>

// Reusable page preferences only. No publication identity, paths or permissions.
namespace EpubFixedExportPresets
{
constexpr int maximumJsonSize = 64 * 1024;
struct Preset { int progression {0}; int spread {0}; int orientation {0}; };
using Presets = QMap<QString, Preset>;

inline bool valid(const Preset& p)
{ return p.progression>=0 && p.progression<=1 && p.spread>=0 && p.spread<=3 && p.orientation>=0 && p.orientation<=2; }

inline QString encode(const Presets& presets)
{
	if(presets.size()>EpubExportPresets::maximumPresets) return {};
	QJsonObject entries;
	for(auto it=presets.cbegin();it!=presets.cend();++it)
	{
		if(!EpubExportPresets::validName(it.key()) || !valid(it.value())) return {};
		const auto& p=it.value();entries.insert(it.key(),QJsonObject{{"progression",p.progression},{"spread",p.spread},{"orientation",p.orientation}});
	}
	const auto bytes=QJsonDocument(QJsonObject{{"version",1},{"format","fixed-layout"},{"presets",entries}}).toJson(QJsonDocument::Compact);
	return bytes.size()<=maximumJsonSize?QString::fromUtf8(bytes):QString();
}

// Transactional, bounded and mode-specific. Unknown fields are not permission inputs.
inline bool decode(const QString& json,Presets& presets)
{
	if(json.isEmpty()){presets.clear();return true;}
	if(json.size()>maximumJsonSize || !json.isValidUtf16()) return false;
	const auto bytes=json.toUtf8();if(bytes.size()>maximumJsonSize) return false;
	QJsonParseError error;const auto document=QJsonDocument::fromJson(bytes,&error);
	if(error.error!=QJsonParseError::NoError || !document.isObject()) return false;
	const auto root=document.object();
	if(root.size()!=3 || !root.value("version").isDouble() || root.value("version").toDouble()!=1 || root.value("format").toString()!=QLatin1String("fixed-layout") || !root.value("presets").isObject()) return false;
	const auto entries=root.value("presets").toObject();if(entries.size()>EpubExportPresets::maximumPresets) return false;
	Presets result;
	for(auto it=entries.begin();it!=entries.end();++it)
	{
		if(!EpubExportPresets::validName(it.key()) || !it.value().isObject()) return false;
		const auto fields=it.value().toObject();if(fields.size()!=3) return false;
		const auto integer=[&](const char* name,int upper,int& output){
			const auto value=fields.value(QLatin1String(name));const auto number=value.toDouble(-1);
			if(!value.isDouble() || !std::isfinite(number) || number<0 || number>upper || std::floor(number)!=number) return false;
			output=static_cast<int>(number);return true;
		};
		Preset p;if(!integer("progression",1,p.progression) || !integer("spread",3,p.spread) || !integer("orientation",2,p.orientation)) return false;
		result.insert(it.key(),p);
	}
	presets=result;return true;
}
}
#endif
