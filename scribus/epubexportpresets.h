/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef EPUBEXPORTPRESETS_H
#define EPUBEXPORTPRESETS_H

#include <QJsonDocument>
#include <QJsonObject>
#include <QMap>
#include <QString>

// Value-only application preferences. Never store publication identity, paths,
// content, covers, reading-order object IDs or pointers in a reusable preset.
namespace EpubExportPresets
{
constexpr int maximumPresets = 32;
constexpr int maximumStyles = 256;
constexpr int maximumJsonSize = 1024 * 1024;

struct Preset
{
	int chapterSplit {1};
	bool appearance {false};
	QMap<QString, int> paragraphs;
	QMap<QString, int> characters;
};
using Presets = QMap<QString, Preset>;

inline bool validName(const QString& name, int maximum = 80)
{
	if (name.isEmpty() || name.size() > maximum || name.trimmed() != name || !name.isValidUtf16())
		return false;
	for (QChar character : name)
		if (character.category() == QChar::Other_Control ||
			character == QChar::ObjectReplacementCharacter || character.unicode() == 0xfffe ||
			character.unicode() == 0xffff || character.unicode() == 0x2028 || character.unicode() == 0x2029)
			return false;
	return true;
}

inline bool validMappings(const QMap<QString, int>& mappings, bool paragraph)
{
	if (mappings.size() > maximumStyles)
		return false;
	for (auto it = mappings.cbegin(); it != mappings.cend(); ++it)
		if (!validName(it.key(), 256) || it.value() < -1 || it.value() > (paragraph ? 6 : 2))
			return false;
	return true;
}

inline bool valid(const Preset& preset)
{
	return preset.chapterSplit >= 0 && preset.chapterSplit <= 6 &&
		validMappings(preset.paragraphs, true) && validMappings(preset.characters, false);
}

inline QString encode(const Presets& presets)
{
	if (presets.size() > maximumPresets)
		return {};
	QJsonObject entries;
	for (auto it = presets.cbegin(); it != presets.cend(); ++it)
	{
		if (!validName(it.key()) || !valid(it.value()))
			return {};
		auto mappings = [](const QMap<QString, int>& values) {
			QJsonObject result;
			for (auto item = values.cbegin(); item != values.cend(); ++item)
				result.insert(item.key(), item.value());
			return result;
		};
		const auto& value = it.value();
		entries.insert(it.key(), QJsonObject {{"chapterSplit", value.chapterSplit},
			{"appearance", value.appearance}, {"paragraphs", mappings(value.paragraphs)},
			{"characters", mappings(value.characters)}});
	}
	const auto bytes = QJsonDocument(QJsonObject {{"version", 1}, {"presets", entries}}).toJson(QJsonDocument::Compact);
	return bytes.size() <= maximumJsonSize ? QString::fromUtf8(bytes) : QString();
}

// Transactional: malformed preferences never partially replace the caller's data.
inline bool decode(const QString& json, Presets& presets)
{
	if (json.isEmpty())
	{
		presets.clear();
		return true;
	}
	if (json.size() > maximumJsonSize || !json.isValidUtf16())
		return false;
	const auto bytes = json.toUtf8();
	if (bytes.size() > maximumJsonSize)
		return false;
	QJsonParseError error;
	const auto document = QJsonDocument::fromJson(bytes, &error);
	if (error.error != QJsonParseError::NoError || !document.isObject())
		return false;
	const auto root = document.object();
	if (!root.value("version").isDouble() || root.value("version").toDouble() != 1.0 ||
		!root.value("presets").isObject())
		return false;
	const auto entries = root.value("presets").toObject();
	if (entries.size() > maximumPresets)
		return false;
	Presets result;
	auto mappings = [](const QJsonValue& value, QMap<QString, int>& output, bool paragraph) {
		if (!value.isObject() || value.toObject().size() > maximumStyles)
			return false;
		const auto object = value.toObject();
		for (auto it = object.constBegin(); it != object.constEnd(); ++it)
		{
			const double number = it.value().toDouble(-99);
			if (!it.value().isDouble() || number < -1 || number > (paragraph ? 6 : 2) ||
				number != static_cast<int>(number))
				return false;
			output.insert(it.key(), static_cast<int>(number));
		}
		return validMappings(output, paragraph);
	};
	for (auto it = entries.constBegin(); it != entries.constEnd(); ++it)
	{
		if (!validName(it.key()) || !it.value().isObject())
			return false;
		const auto value = it.value().toObject();
		const double split = value.value("chapterSplit").toDouble(-99);
		if (!value.value("chapterSplit").isDouble() || split < 0 || split > 6 ||
			split != static_cast<int>(split) || !value.value("appearance").isBool())
			return false;
		Preset preset;
		preset.chapterSplit = static_cast<int>(split);
		preset.appearance = value.value("appearance").toBool();
		if (!mappings(value.value("paragraphs"), preset.paragraphs, true) ||
			!mappings(value.value("characters"), preset.characters, false))
			return false;
		result.insert(it.key(), preset);
	}
	presets = result;
	return true;
}
}
#endif
