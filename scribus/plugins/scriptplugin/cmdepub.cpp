/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#include "cmdepub.h"

#include "cmdutil.h"
#include "epubdocument.h"
#include "epubfont.h"
#include "pageitem.h"
#include "scribus.h"
#include "scribuscore.h"
#include "scribusdoc.h"

#include <QDir>
#include <QBuffer>
#include <QImageReader>
#include <QSet>
#include <QStringList>

#include <algorithm>
#include <cmath>
#include <limits>
#include <utility>

namespace
{
const char* statusName(EpubReadingOrder::Status status)
{
	switch (status)
	{
		case EpubReadingOrder::Status::Ready: return "ready";
		case EpubReadingOrder::Status::Empty: return "empty";
		case EpubReadingOrder::Status::Ambiguous: return "ambiguous";
		case EpubReadingOrder::Status::InvalidChain: return "invalid-chain";
		case EpubReadingOrder::Status::InvalidOrder: return "invalid-order";
		case EpubReadingOrder::Status::UnsupportedContent: return "unsupported-content";
	}
	return "unsupported-content";
}

PyObject* unicode(const QString& value)
{
	const QByteArray utf8 = value.toUtf8();
	return PyUnicode_DecodeUTF8(utf8.constData(), utf8.size(), "strict");
}

PyObject* unicodeList(const QStringList& values)
{
	PyObject* list = PyList_New(values.size());
	if (!list)
		return nullptr;
	for (Py_ssize_t index = 0; index < values.size(); ++index)
	{
		PyObject* value = unicode(values.at(index));
		if (!value)
		{
			Py_DECREF(list);
			return nullptr;
		}
		PyList_SET_ITEM(list, index, value);
	}
	return list;
}

const char* inlineKindName(EpubExport::InlineKind kind)
{
	switch (kind)
	{
		case EpubExport::InlineKind::Plain: return "plain";
		case EpubExport::InlineKind::Emphasis: return "emphasis";
		case EpubExport::InlineKind::Strong: return "strong";
	}
	return "plain";
}

const char* blockKindName(EpubExport::BlockKind kind)
{
	switch (kind)
	{
		case EpubExport::BlockKind::Paragraph: return "paragraph";
		case EpubExport::BlockKind::Heading: return "heading";
		case EpubExport::BlockKind::BulletItem: return "bullet-item";
		case EpubExport::BlockKind::OrderedItem: return "ordered-item";
		case EpubExport::BlockKind::Image: return "image";
		case EpubExport::BlockKind::Table: return "table";
	}
	return "paragraph";
}

const char* alignmentName(EpubExport::TextAlignment alignment)
{
	switch (alignment)
	{
		case EpubExport::TextAlignment::Left: return "left";
		case EpubExport::TextAlignment::Center: return "center";
		case EpubExport::TextAlignment::Right: return "right";
		case EpubExport::TextAlignment::Justify: return "justify";
	}
	return "left";
}

PyObject* inlineRuns(const EpubExport::Block& block)
{
	const Py_ssize_t count = block.runs.isEmpty() ? (block.text.isEmpty() ? 0 : 1) : block.runs.size();
	PyObject* list = PyList_New(count);
	if (!list)
		return nullptr;
	for (Py_ssize_t index = 0; index < count; ++index)
	{
		const EpubExport::InlineRun run = block.runs.isEmpty()
			? EpubExport::InlineRun { EpubExport::InlineKind::Plain, block.text } : block.runs.at(index);
		PyObject* kind = PyUnicode_FromString(inlineKindName(run.kind));
		PyObject* value = unicode(run.text);
		PyObject* pair = kind && value ? PyTuple_Pack(2, kind, value) : nullptr;
		Py_XDECREF(kind);
		Py_XDECREF(value);
		if (!pair)
		{
			Py_DECREF(list);
			return nullptr;
		}
		PyList_SET_ITEM(list, index, pair);
	}
	return list;
}

bool parseMappings(PyObject* styleMappings, PyObject* characterMappings,
	EpubReadingOrder::ParagraphStyleMap& styles,
	EpubReadingOrder::CharacterStyleMap& characterStyles, bool allowClear = false)
{
	if (styleMappings)
	{
		if (!PyDict_Check(styleMappings))
		{
			PyErr_SetString(PyExc_TypeError, "paragraphStyles must be a dict of style names to heading levels (0-6)");
			return false;
		}
		PyObject* key = nullptr;
		PyObject* value = nullptr;
		Py_ssize_t cursor = 0;
		while (PyDict_Next(styleMappings, &cursor, &key, &value))
		{
			if (!PyUnicode_Check(key) || ((!allowClear || value != Py_None) && (!PyLong_Check(value) || PyBool_Check(value))))
			{
				PyErr_SetString(PyExc_TypeError, "style mappings require string names and integer levels");
				return false;
			}
			Py_ssize_t byteCount = 0;
			const char* utf8 = PyUnicode_AsUTF8AndSize(key, &byteCount);
			const bool clear = allowClear && value == Py_None;
			const long level = clear ? -1 : PyLong_AsLong(value);
			if (!utf8 || PyErr_Occurred())
				return false;
			const QString name = QString::fromUtf8(utf8, byteCount);
			if (name.trimmed().isEmpty() || name.contains(QChar::Null) || (!clear && level < 0) || level > 6)
			{
				PyErr_SetString(PyExc_ValueError, "style names must be non-empty and levels must be 0-6");
				return false;
			}
			styles.insert(name, static_cast<int>(level));
		}
	}
	if (characterMappings)
	{
		if (!PyDict_Check(characterMappings))
		{
			PyErr_SetString(PyExc_TypeError, "characterStyles must be a dict of style names to 'plain', 'emphasis' or 'strong'");
			return false;
		}
		PyObject* key = nullptr;
		PyObject* value = nullptr;
		Py_ssize_t cursor = 0;
		while (PyDict_Next(characterMappings, &cursor, &key, &value))
		{
			if (!PyUnicode_Check(key) || ((!allowClear || value != Py_None) && !PyUnicode_Check(value)))
			{
				PyErr_SetString(PyExc_TypeError, "character style mappings require string names and semantics");
				return false;
			}
			Py_ssize_t nameBytes = 0;
			Py_ssize_t semanticBytes = 0;
			const char* nameUtf8 = PyUnicode_AsUTF8AndSize(key, &nameBytes);
			const bool clear = allowClear && value == Py_None;
			const char* semanticUtf8 = clear ? "" : PyUnicode_AsUTF8AndSize(value, &semanticBytes);
			if (!nameUtf8 || !semanticUtf8)
				return false;
			const QString name = QString::fromUtf8(nameUtf8, nameBytes);
			const QString semantic = QString::fromUtf8(semanticUtf8, semanticBytes);
			if (name.trimmed().isEmpty() || name.contains(QChar::Null) ||
				(!clear && semantic != QLatin1String("plain") && semantic != QLatin1String("emphasis") && semantic != QLatin1String("strong")))
			{
				PyErr_SetString(PyExc_ValueError, "character styles require non-empty names and 'plain', 'emphasis' or 'strong'");
				return false;
			}
			characterStyles.insert(name, clear ? static_cast<EpubExport::InlineKind>(-1) :
				semantic == QLatin1String("plain") ? EpubExport::InlineKind::Plain :
				semantic == QLatin1String("strong") ? EpubExport::InlineKind::Strong : EpubExport::InlineKind::Emphasis);
		}
	}
	return true;
}

QString pythonText(PyObject* value)
{
	Py_ssize_t length = 0;
	const char* utf8 = PyUnicode_AsUTF8AndSize(value, &length);
	return utf8 ? QString::fromUtf8(utf8, length) : QString();
}

bool parseChapterSplit(PyObject* object, EpubExport::Book& book)
{
	if (!object)
		return true;
	if (!PyLong_Check(object) || PyBool_Check(object))
	{
		PyErr_SetString(PyExc_TypeError, "chapterSplitLevel must be an integer (0-6), not a bool");
		return false;
	}
	const long value = PyLong_AsLong(object);
	if (PyErr_Occurred())
		return false;
	if (value < 0 || value > 6)
	{
		PyErr_SetString(PyExc_ValueError, "chapterSplitLevel must be 0 (single content file) or 1-6 (split through this heading level)");
		return false;
	}
	book.chapterSplitLevel = static_cast<int>(value);
	return true;
}

bool parseCover(PyObject* object, EpubExport::Book& book)
{
	if (!object || object == Py_None)
	{
		book.cover.reset();
		return true;
	}
	if (!PyDict_Check(object))
	{
		PyErr_SetString(PyExc_TypeError, "cover must be None or a dict with path and altText strings");
		return false;
	}
	PyObject* pathObject = PyDict_GetItemString(object, "path");
	PyObject* altObject = PyDict_GetItemString(object, "altText");
	if (PyDict_Size(object) != 2 || !pathObject || !altObject)
	{
		PyErr_SetString(PyExc_ValueError, "cover must contain exactly path and altText; no fields are inferred");
		return false;
	}
	if (!PyUnicode_Check(pathObject) || !PyUnicode_Check(altObject))
	{
		PyErr_SetString(PyExc_TypeError, "cover path and altText must be strings");
		return false;
	}
	const QString path = pythonText(pathObject), alt = pythonText(altObject);
	if (PyErr_Occurred())
		return false;
	const auto loaded = EpubExport::readCover(path, alt);
	if (!loaded.ready())
	{
		PyErr_SetString(PyExc_ValueError, loaded.detail.toUtf8().constData());
		return false;
	}
	book.cover = loaded.cover;
	return true;
}

// Validate all descriptions/consents before reading any font. No iterator,
// custom truth conversion, document mutation or remembered permission is used.
bool parseFonts(PyObject* object, EpubExport::Book& book)
{
	if (!object || object == Py_None)
		return true;
	if (!PyList_Check(object) && !PyTuple_Check(object))
	{
		PyErr_SetString(PyExc_TypeError, "fonts must be None or a list/tuple of font option dictionaries");
		return false;
	}
	const Py_ssize_t count = PyList_Check(object) ? PyList_GET_SIZE(object) : PyTuple_GET_SIZE(object);
	if (count > EpubFont::maxBookFonts)
	{
		PyErr_SetString(PyExc_ValueError, "fonts supports at most 32 explicit full-font assets");
		return false;
	}
	if (count && !book.preserveTextAppearance)
	{
		PyErr_SetString(PyExc_ValueError, "Nonempty fonts requires preserveTextAppearance=True");
		return false;
	}
	struct Request { QString path, family; bool bold, italic; };
	QVector<Request> requests;
	QSet<QString> bindings;
	for (Py_ssize_t index = 0; index < count; ++index)
	{
		PyObject* entry = PyList_Check(object) ? PyList_GET_ITEM(object, index) : PyTuple_GET_ITEM(object, index);
		if (!PyDict_Check(entry))
		{
			PyErr_SetString(PyExc_TypeError, "Each fonts entry must be a dictionary");
			return false;
		}
		if (PyDict_Size(entry) != 5)
		{
			PyErr_SetString(PyExc_ValueError, "Each font needs exactly path, family, bold, italic and licenceConfirmed; no values are inferred");
			return false;
		}
		PyObject *path = nullptr, *family = nullptr, *bold = nullptr, *italic = nullptr, *consent = nullptr;
		PyObject *field = nullptr, *value = nullptr;
		Py_ssize_t cursor = 0;
		while (PyDict_Next(entry, &cursor, &field, &value))
		{
			if (!PyUnicode_Check(field))
			{
				PyErr_SetString(PyExc_TypeError, "Font option keys must be strings");
				return false;
			}
			const auto name = pythonText(field);
			if (PyErr_Occurred())
				return false;
			if (name == QLatin1String("path")) path = value;
			else if (name == QLatin1String("family")) family = value;
			else if (name == QLatin1String("bold")) bold = value;
			else if (name == QLatin1String("italic")) italic = value;
			else if (name == QLatin1String("licenceConfirmed")) consent = value;
		}
		if (!path || !family || !bold || !italic || !consent)
		{
			PyErr_SetString(PyExc_ValueError, "Each font needs exactly path, family, bold, italic and licenceConfirmed; no values are inferred");
			return false;
		}
		if (!PyUnicode_Check(path) || !PyUnicode_Check(family) || !PyBool_Check(bold) || !PyBool_Check(italic) || !PyBool_Check(consent))
		{
			PyErr_SetString(PyExc_TypeError, "Font path/family must be strings and bold/italic/licenceConfirmed must be bools, not truthy values");
			return false;
		}
		if (consent != Py_True)
		{
			PyErr_SetString(PyExc_ValueError, "Each font requires licenceConfirmed=True for this EPUB distribution; technical flags do not grant a licence");
			return false;
		}
		Request request {pythonText(path), pythonText(family), bold == Py_True, italic == Py_True};
		if (PyErr_Occurred())
			return false;
		if (request.path.isEmpty() || request.path.contains(QChar::Null) || !QDir::isAbsolutePath(request.path) || !EpubFont::validFamily(request.family))
		{
			PyErr_SetString(PyExc_ValueError, "Fonts require absolute nonempty file paths without NUL and valid exact family names (up to 256 UTF-16 units)");
			return false;
		}
		const QString key = request.family + QChar::Null + QString::number(request.bold) + QString::number(request.italic);
		if (bindings.contains(key))
		{
			PyErr_SetString(PyExc_ValueError, "Duplicate font family/face bindings are not supported");
			return false;
		}
		bindings.insert(key);
		requests.append(request);
	}
	QVector<EpubExport::FontAsset> fonts;
	qsizetype total = 0;
	for (const auto& request : requests)
	{
		const auto loaded = EpubExport::readFont(request.path, request.family, request.bold, request.italic, true);
		if (!loaded.ready())
		{
			PyErr_SetString(PyExc_ValueError, loaded.detail.toUtf8().constData());
			return false;
		}
		if (loaded.font->data.size() > EpubFont::maxBookFontBytes - total)
		{
			PyErr_SetString(PyExc_ValueError, "Selected font snapshots exceed the 128 MiB publication bound");
			return false;
		}
		total += loaded.font->data.size();
		fonts.append(*loaded.font);
	}
	book.fonts = fonts;
	return true;
}

PyObject* fontFace(const QString& name, bool bold, bool italic)
{
	PyObject* family = unicode(name);
	if (!family)
		return nullptr;
	PyObject* result = Py_BuildValue("{s:O,s:O,s:O}", "family", family,
		"bold", bold ? Py_True : Py_False, "italic", italic ? Py_True : Py_False);
	Py_DECREF(family);
	return result;
}

bool addFontSummary(PyObject* result, const EpubExport::Book& book)
{
	PyObject* faces = PyList_New(0);
	PyObject* assets = PyList_New(0);
	if (!faces || !assets)
	{
		Py_XDECREF(faces);
		Py_XDECREF(assets);
		return false;
	}
	bool ok = true;
	if (book.preserveTextAppearance)
		for (const auto& face : EpubExport::usedFontFaces(book))
		{
			bool embedded = false;
			for (const auto& font : book.fonts)
				embedded |= font.family == face.family && font.bold == face.bold && font.italic == face.italic;
			PyObject* item = fontFace(face.family, face.bold, face.italic);
			ok = item && PyDict_SetItemString(item, "embedded", embedded ? Py_True : Py_False) == 0 && PyList_Append(faces, item) == 0;
			Py_XDECREF(item);
			if (!ok) break;
		}
	for (qsizetype index = 0; ok && index < book.fonts.size(); ++index)
	{
		const auto& font = book.fonts.at(index);
		PyObject* item = fontFace(font.family, font.bold, font.italic);
		const bool otf = font.data.startsWith("OTTO");
		PyObject* details = Py_BuildValue("{s:s,s:s,s:n}",
			"fileName", QStringLiteral("fonts/font-%1.%2").arg(index + 1).arg(otf ? "otf" : "ttf").toUtf8().constData(),
			"mediaType", otf ? "font/otf" : "font/ttf", "byteSize", static_cast<Py_ssize_t>(font.data.size()));
		ok = item && details && PyDict_Update(item, details) == 0 && PyList_Append(assets, item) == 0;
		Py_XDECREF(item);
		Py_XDECREF(details);
	}
	if (ok)
		ok = PyDict_SetItemString(result, "fontFaces", faces) == 0 && PyDict_SetItemString(result, "fontAssets", assets) == 0;
	Py_DECREF(faces);
	Py_DECREF(assets);
	return ok;
}

QString fontAppearanceWarning(const EpubExport::Book& book)
{
	QString detail = book.fonts.isEmpty()
		? QStringLiteral("Supported text appearance CSS was included; fonts are not embedded and readers may substitute or override them. Print colour and full typography are not reproduced.")
		: QStringLiteral("Selected full-font snapshots, including original font metadata, were included. Unselected faces or missing glyphs may use reader fallback; reader settings can override appearance. Glyph coverage and Indic/RTL rendering are not verified. Review font licence terms and required notices before sharing.");
	for (const auto& warning : EpubExport::fontCoverageWarnings(book))
		detail += QLatin1Char(' ') + warning.detail;
	return detail;
}

bool addCoverSummary(PyObject* result, const EpubExport::Book& book)
{
	if (!book.cover)
		return PyDict_SetItemString(result, "cover", Py_None) == 0;
	PyObject* alt = unicode(book.cover->altText);
	PyObject* info = alt ? Py_BuildValue("{s:s,s:s,s:n,s:O}", "fileName", "cover.xhtml",
		"mediaType", book.cover->image.mediaType.toUtf8().constData(),
		"byteSize", static_cast<Py_ssize_t>(book.cover->image.data.size()), "altText", alt) : nullptr;
	Py_XDECREF(alt);
	const bool ok = info && PyDict_SetItemString(result, "cover", info) == 0;
	Py_XDECREF(info);
	return ok;
}

bool addChapterOutline(PyObject* result, const EpubExport::Book& book)
{
	const auto outline = EpubExport::chapterOutline(book);
	PyObject* chapters = PyList_New(outline.size());
	if (!chapters)
		return false;
	for (qsizetype index = 0; index < outline.size(); ++index)
	{
		const auto& chapter = outline[index];
		PyObject* title = unicode(chapter.title);
		PyObject* entry = title ? Py_BuildValue("{s:s,s:O,s:n,s:n}",
			"fileName", chapter.fileName.toUtf8().constData(), "title", title,
			"firstBlock", static_cast<Py_ssize_t>(chapter.firstBlock),
			"blockCount", static_cast<Py_ssize_t>(chapter.blockCount)) : nullptr;
		Py_XDECREF(title);
		if (!entry)
		{
			Py_DECREF(chapters);
			return false;
		}
		PyList_SET_ITEM(chapters, index, entry);
	}
	PyObject* level = PyLong_FromLong(book.chapterSplitLevel);
	const bool ok = level && PyDict_SetItemString(result, "chapters", chapters) == 0 &&
		PyDict_SetItemString(result, "chapterSplitLevel", level) == 0;
	Py_XDECREF(level);
	Py_DECREF(chapters);
	return ok;
}

bool parsePublicationDetails(PyObject* object, const ScribusDoc& document, EpubExport::Book& book)
{
	if (!object)
		return true;
	if (!PyDict_Check(object))
	{
		PyErr_SetString(PyExc_TypeError, "publicationDetails must be a dict of string metadata fields");
		return false;
	}
	auto details = EpubDocument::publicationDetails(document);
	PyObject* key = nullptr;
	PyObject* value = nullptr;
	Py_ssize_t cursor = 0;
	while (PyDict_Next(object, &cursor, &key, &value))
	{
		if (!PyUnicode_Check(key) || !PyUnicode_Check(value))
		{
			PyErr_SetString(PyExc_TypeError, "publicationDetails keys and values must be strings");
			return false;
		}
		const auto name = pythonText(key), text = pythonText(value);
		if (PyErr_Occurred())
			return false;
		if (name == QLatin1String("publisher")) details.publisher = text;
		else if (name == QLatin1String("description")) details.description = text;
		else if (name == QLatin1String("rights")) details.rights = text;
		else if (name == QLatin1String("subject")) details.subject = text;
		else
		{
			PyErr_SetString(PyExc_ValueError, "publicationDetails supports only publisher, description, rights and subject");
			return false;
		}
	}
	if (!EpubExport::validPublicationDetails(details))
	{
		PyErr_SetString(PyExc_ValueError, "publicationDetails contains invalid text or exceeds the 4096-unit field / 16384-unit description bounds");
		return false;
	}
	book.details = details; // Omitted keys inherit; an explicit empty string clears a field.
	return true;
}

const char* exportStatusName(EpubExport::Status status)
{
	switch (status)
	{
		case EpubExport::Status::Exported: return "exported";
		case EpubExport::Status::InvalidInput: return "invalid-input";
		case EpubExport::Status::OutputExists: return "output-exists";
		case EpubExport::Status::IoError: return "io-error";
		case EpubExport::Status::ArchiveError: return "archive-error";
	}
	return "archive-error";
}

PyObject* statusResult(const char* status, const QString& detail)
{
	PyObject* result = PyDict_New();
	PyObject* pyStatus = PyUnicode_FromString(status);
	PyObject* pyDetail = unicode(detail);
	if (!result || !pyStatus || !pyDetail)
	{
		Py_XDECREF(result);
		Py_XDECREF(pyStatus);
		Py_XDECREF(pyDetail);
		return nullptr;
	}
	const bool ok = PyDict_SetItemString(result, "status", pyStatus) == 0 &&
		PyDict_SetItemString(result, "detail", pyDetail) == 0;
	Py_DECREF(pyStatus);
	Py_DECREF(pyDetail);
	if (!ok)
	{
		Py_DECREF(result);
		return nullptr;
	}
	return result;
}

PyObject* fontExportResult(EpubExport::Status status, const QString& detail, const EpubExport::Book& book)
{
	PyObject* result = statusResult(exportStatusName(status), detail);
	// Keep the legacy result shape for default/no-font and failed exports.
	if (result && status == EpubExport::Status::Exported && !book.fonts.isEmpty() && !addFontSummary(result, book))
	{
		Py_DECREF(result);
		return nullptr;
	}
	return result;
}

PyObject* imageFidelityWarnings(const ScribusDoc& document)
{
	PyObject* warnings = PyList_New(0);
	if (!warnings)
		return nullptr;
	for (const PageItem* item : EpubDocument::rankableItems(document))
	{
		if (!item->isImageFrame())
			continue;
		QStringList omitted { QStringLiteral("frame-geometry"), QStringLiteral("colour-management") };
		const bool cropped = EpubDocument::savedUseImageFrameCrop(item);
		if (!cropped && (std::abs(item->imageXOffset()) > 0.000001 || std::abs(item->imageYOffset()) > 0.000001))
			omitted.append(QStringLiteral("image-offset"));
		if (!cropped && (std::abs(item->imageXScale() - 1.0) > 0.000001 ||
			std::abs(item->imageYScale() - 1.0) > 0.000001))
			omitted.append(QStringLiteral("image-scale"));
		if ((!cropped && std::abs(item->imageRotation()) > 0.000001) || std::abs(item->rotation()) > 0.000001)
			omitted.append(QStringLiteral("rotation"));
		if (!cropped && (item->imageFlippedH() || item->imageFlippedV()))
			omitted.append(QStringLiteral("image-flip"));
		if (!item->effectsInUse.isEmpty())
			omitted.append(QStringLiteral("image-effects"));
		PyObject* frame = unicode(item->itemName());
		PyObject* categories = PyList_New(omitted.size());
		if (!frame || !categories)
		{
			Py_XDECREF(frame);
			Py_XDECREF(categories);
			Py_DECREF(warnings);
			return nullptr;
		}
		for (Py_ssize_t index = 0; index < omitted.size(); ++index)
		{
			PyObject* category = unicode(omitted.at(index));
			if (!category)
			{
				Py_DECREF(frame);
				Py_DECREF(categories);
				Py_DECREF(warnings);
				return nullptr;
			}
			PyList_SET_ITEM(categories, index, category);
		}
		PyObject* warning = PyDict_New();
		const bool ok = warning && PyDict_SetItemString(warning, "frameName", frame) == 0 &&
			PyDict_SetItemString(warning, "omitted", categories) == 0 &&
			PyList_Append(warnings, warning) == 0;
		Py_DECREF(frame);
		Py_DECREF(categories);
		Py_XDECREF(warning);
		if (!ok)
		{
			Py_DECREF(warnings);
			return nullptr;
		}
	}
	return warnings;
}

bool addLineSpacingWarnings(PyObject* result, const ScribusDoc& document)
{
	PyObject* warnings = PyList_New(0);
	if (!warnings)
		return false;
	for (const QString& warning : EpubDocument::lineSpacingWarnings(document))
	{
		PyObject* message = unicode(warning);
		const bool ok = message && PyList_Append(warnings, message) == 0;
		Py_XDECREF(message);
		if (!ok)
		{
			Py_DECREF(warnings);
			return false;
		}
	}
	const bool ok = PyDict_SetItemString(result, "lineSpacingWarnings", warnings) == 0;
	Py_DECREF(warnings);
	return ok;
}
}

PyObject* scribus_setepubstylemappings(PyObject* /*self*/, PyObject* args)
{
	PyObject* paragraphObject = nullptr;
	PyObject* characterObject = nullptr;
	if (!PyArg_ParseTuple(args, "OO", &paragraphObject, &characterObject) || !checkHaveDocument())
		return nullptr;
	EpubReadingOrder::ParagraphStyleMap paragraphs;
	EpubReadingOrder::CharacterStyleMap characters;
	if (!parseMappings(paragraphObject, characterObject, paragraphs, characters, true))
		return nullptr;
	QMap<QString, int> paragraphValues, characterValues;
	for (auto it = paragraphs.cbegin(); it != paragraphs.cend(); ++it)
		paragraphValues.insert(it.key(), it.value());
	for (auto it = characters.cbegin(); it != characters.cend(); ++it)
		characterValues.insert(it.key(), static_cast<int>(it.value()));
	if (!ScCore->primaryMainWindow()->doc->setEpubStyleMappings(paragraphValues, characterValues))
	{
		PyErr_SetString(PyExc_ValueError, "EPUB mappings require existing style names and supported semantics; no mappings were changed");
		return nullptr;
	}
	Py_RETURN_NONE;
}

PyObject* scribus_getepubstylemappings(PyObject* /*self*/, PyObject* args)
{
	if (!PyArg_ParseTuple(args, "") || !checkHaveDocument())
		return nullptr;
	const auto* doc = ScCore->primaryMainWindow()->doc;
	const auto paragraphs = EpubDocument::savedParagraphStyleMappings(*doc);
	const auto characters = EpubDocument::savedCharacterStyleMappings(*doc);
	PyObject* paragraphDict = PyDict_New();
	PyObject* characterDict = PyDict_New();
	if (!paragraphDict || !characterDict)
	{
		Py_XDECREF(paragraphDict);
		Py_XDECREF(characterDict);
		return nullptr;
	}
	auto insert = [](PyObject* dictionary, const QString& name, PyObject* value) {
		PyObject* key = unicode(name);
		const bool ok = key && value && PyDict_SetItem(dictionary, key, value) == 0;
		Py_XDECREF(key);
		Py_XDECREF(value);
		return ok;
	};
	for (auto it = paragraphs.cbegin(); it != paragraphs.cend(); ++it)
		if (!insert(paragraphDict, it.key(), PyLong_FromLong(it.value())))
		{
			Py_DECREF(paragraphDict);
			Py_DECREF(characterDict);
			return nullptr;
		}
	for (auto it = characters.cbegin(); it != characters.cend(); ++it)
		if (!insert(characterDict, it.key(), PyUnicode_FromString(inlineKindName(it.value()))))
		{
			Py_DECREF(paragraphDict);
			Py_DECREF(characterDict);
			return nullptr;
		}
	return Py_BuildValue("{s:N,s:N}", "paragraphStyles", paragraphDict, "characterStyles", characterDict);
}

PyObject* scribus_epubmixedreadingorderpreflight(PyObject* /*self*/, PyObject* args, PyObject* kw)
{
	PyObject* styleMappings = nullptr;
	PyObject* characterMappings = nullptr;
	PyObject* appearanceObject = nullptr;
	PyObject* detailsObject = nullptr;
	PyObject* chapterObject = nullptr;
	PyObject* coverObject = nullptr;
	PyObject* fontsObject = nullptr;
	const char* keywords[] = {"paragraphStyles", "characterStyles", "preserveTextAppearance", "publicationDetails", "chapterSplitLevel", "cover", "fonts", nullptr};
	if (!PyArg_ParseTupleAndKeywords(args, kw, "|OOOOOOO", const_cast<char**>(keywords),
		&styleMappings, &characterMappings, &appearanceObject, &detailsObject, &chapterObject, &coverObject, &fontsObject))
		return nullptr;
	if (appearanceObject && !PyBool_Check(appearanceObject))
	{
		PyErr_SetString(PyExc_TypeError, "preserveTextAppearance must be a bool");
		return nullptr;
	}
	if (!checkHaveDocument())
		return nullptr;
	EpubReadingOrder::ParagraphStyleMap styles;
	EpubReadingOrder::CharacterStyleMap characterStyles;
	if (!parseMappings(styleMappings, characterMappings, styles, characterStyles))
		return nullptr;
	const ScribusDoc* document = ScCore->primaryMainWindow()->doc;
	EpubExport::Book metadata;
	metadata.preserveTextAppearance = appearanceObject == Py_True;
	if (!parseChapterSplit(chapterObject, metadata))
		return nullptr;
	if (!parseCover(coverObject, metadata))
		return nullptr;
	if (!parsePublicationDetails(detailsObject, *document, metadata))
		return nullptr;
	if (!parseFonts(fontsObject, metadata))
		return nullptr;
	const EpubDocument::PreflightReport preflight = EpubDocument::preflightMixedSavedOrder(*document, metadata, {}, false, styles, characterStyles);
	const EpubDocument::Result& extracted = preflight.extraction;
	PyObject* result = statusResult(extracted.ready() && !preflight.ready() ? "invalid-input" : statusName(extracted.status),
		extracted.ready() && !preflight.ready() ? QStringLiteral("Resolve the EPUB preflight errors before export.") : extracted.detail);
	PyObject* kinds = PyList_New(0);
	PyObject* texts = PyList_New(0);
	PyObject* imageIndices = PyList_New(0);
	PyObject* mediaTypes = PyList_New(0);
	if (!result || !kinds || !texts || !imageIndices || !mediaTypes)
	{
		Py_XDECREF(result);
		Py_XDECREF(kinds);
		Py_XDECREF(texts);
		Py_XDECREF(imageIndices);
		Py_XDECREF(mediaTypes);
		return nullptr;
	}
	for (const EpubExport::Block& block : extracted.book.blocks)
	{
		PyObject* kind = PyUnicode_FromString(blockKindName(block.kind));
		PyObject* value = unicode(block.text);
		PyObject* imageIndex = PyLong_FromLong(block.imageIndex);
		const bool ok = kind && value && imageIndex &&
			PyList_Append(kinds, kind) == 0 && PyList_Append(texts, value) == 0 &&
			PyList_Append(imageIndices, imageIndex) == 0;
		Py_XDECREF(kind);
		Py_XDECREF(value);
		Py_XDECREF(imageIndex);
		if (!ok)
		{
			Py_DECREF(result);
			Py_DECREF(kinds);
			Py_DECREF(texts);
			Py_DECREF(imageIndices);
			Py_DECREF(mediaTypes);
			return nullptr;
		}
	}
	for (const EpubExport::ImageAsset& image : extracted.book.images)
	{
		PyObject* mediaType = unicode(image.mediaType);
		const bool ok = mediaType && PyList_Append(mediaTypes, mediaType) == 0;
		Py_XDECREF(mediaType);
		if (!ok)
		{
			Py_DECREF(result);
			Py_DECREF(kinds);
			Py_DECREF(texts);
			Py_DECREF(imageIndices);
			Py_DECREF(mediaTypes);
			return nullptr;
		}
	}
	const bool ok = PyDict_SetItemString(result, "blockKinds", kinds) == 0 &&
		PyDict_SetItemString(result, "texts", texts) == 0 &&
		PyDict_SetItemString(result, "imageIndices", imageIndices) == 0 &&
		PyDict_SetItemString(result, "imageMediaTypes", mediaTypes) == 0;
	Py_DECREF(kinds);
	Py_DECREF(texts);
	Py_DECREF(imageIndices);
	Py_DECREF(mediaTypes);
	if (!ok)
	{
		Py_DECREF(result);
		return nullptr;
	}
	PyObject* warnings = imageFidelityWarnings(*document);
	if (!warnings || PyDict_SetItemString(result, "imageFidelityWarnings", warnings) != 0)
	{
		Py_XDECREF(warnings);
		Py_DECREF(result);
		return nullptr;
	}
	Py_DECREF(warnings);
	if (!addLineSpacingWarnings(result, *document))
	{
		Py_DECREF(result);
		return nullptr;
	}
	PyObject* issues = PyList_New(0);
	if (!issues)
	{
		Py_DECREF(result);
		return nullptr;
	}
	for (const EpubDocument::PreflightIssue& issue : preflight.issues)
	{
		PyObject* entry = PyDict_New();
		PyObject* severity = PyUnicode_FromString(issue.severity == EpubDocument::PreflightSeverity::Error ? "error" : "warning");
		PyObject* code = unicode(issue.code);
		PyObject* detail = unicode(issue.detail);
		const bool ok = entry && severity && code && detail &&
			PyDict_SetItemString(entry, "severity", severity) == 0 &&
			PyDict_SetItemString(entry, "code", code) == 0 &&
			PyDict_SetItemString(entry, "detail", detail) == 0 &&
			PyList_Append(issues, entry) == 0;
		Py_XDECREF(entry);
		Py_XDECREF(severity);
		Py_XDECREF(code);
		Py_XDECREF(detail);
		if (!ok)
		{
			Py_DECREF(issues);
			Py_DECREF(result);
			return nullptr;
		}
	}
	const bool issuesAdded = PyDict_SetItemString(result, "issues", issues) == 0;
	Py_DECREF(issues);
	if (!issuesAdded)
	{
		Py_DECREF(result);
		return nullptr;
	}
	const EpubDocument::StyleNames usedStyles = EpubDocument::usedStyleNames(*document);
	PyObject* paragraphNames = unicodeList(usedStyles.paragraph);
	PyObject* characterNames = unicodeList(usedStyles.character);
	const bool namesAdded = paragraphNames && characterNames &&
		PyDict_SetItemString(result, "usedParagraphStyles", paragraphNames) == 0 &&
		PyDict_SetItemString(result, "usedCharacterStyles", characterNames) == 0;
	Py_XDECREF(paragraphNames);
	Py_XDECREF(characterNames);
	if (!namesAdded)
	{
		Py_DECREF(result);
		return nullptr;
	}
	if (!addChapterOutline(result, extracted.ready() ? extracted.book : metadata) || !addCoverSummary(result, metadata) ||
		!addFontSummary(result, extracted.ready() ? extracted.book : metadata))
	{
		Py_DECREF(result);
		return nullptr;
	}
	return result;
}

PyObject* scribus_epubimageframepreflight(PyObject* /*self*/, PyObject* args)
{
	PyObject* frameNameObject = nullptr;
	PyObject* altTextObject = nullptr;
	if (!PyArg_ParseTuple(args, "O|O", &frameNameObject, &altTextObject))
		return nullptr;
	if (!PyUnicode_Check(frameNameObject) || (altTextObject && !PyUnicode_Check(altTextObject)))
	{
		PyErr_SetString(PyExc_TypeError, "frameName and optional altText must be strings");
		return nullptr;
	}
	if (!checkHaveDocument())
		return nullptr;
	const QString frameName = pythonText(frameNameObject);
	const QString altText = altTextObject ? pythonText(altTextObject) : QString();
	if (PyErr_Occurred())
		return nullptr;
	PageItem* item = GetUniqueImageItem(frameName);
	if (!item)
		return nullptr;
	const EpubDocument::ImageFrameResult inspected = altTextObject
		? EpubDocument::extractLinkedImageFrame(item, altText)
		: EpubDocument::extractLinkedImageFrame(item);
	PyObject* result = statusResult(statusName(inspected.status), inspected.detail);
	PyObject* mediaType = unicode(inspected.asset.mediaType);
	PyObject* byteSize = PyLong_FromSsize_t(inspected.asset.data.size());
	PyObject* readingOrder = PyLong_FromLong(EpubDocument::savedOrder(item));
	PyObject* caption = unicode(inspected.block.caption);
	const int savedCaptionAlignment = EpubDocument::savedImageCaptionAlignment(item);
	PyObject* captionAlignment = PyUnicode_FromString(savedCaptionAlignment < 0
		? "invalid" : alignmentName(static_cast<EpubExport::TextAlignment>(savedCaptionAlignment)));
	PyObject* captionSizePercent = PyLong_FromLong(EpubDocument::savedImageCaptionSizePercent(item));
	PyObject* decorative = PyBool_FromLong(EpubDocument::savedImageDecorative(item));
	PyObject* widthPercent = PyLong_FromLong(EpubDocument::savedImageWidthPercent(item));
	PyObject* frameCropApplied = PyBool_FromLong(inspected.cropped);
	if (!result || !mediaType || !byteSize || !readingOrder || !caption || !captionAlignment || !captionSizePercent ||
		!decorative || !widthPercent || !frameCropApplied)
	{
		Py_XDECREF(result);
		Py_XDECREF(mediaType);
		Py_XDECREF(byteSize);
		Py_XDECREF(readingOrder);
		Py_XDECREF(caption);
		Py_XDECREF(captionAlignment);
		Py_XDECREF(captionSizePercent);
		Py_XDECREF(decorative);
		Py_XDECREF(widthPercent);
		Py_XDECREF(frameCropApplied);
		return nullptr;
	}
	const bool ok = PyDict_SetItemString(result, "mediaType", mediaType) == 0 &&
		PyDict_SetItemString(result, "byteSize", byteSize) == 0 &&
		PyDict_SetItemString(result, "readingOrder", readingOrder) == 0 &&
		PyDict_SetItemString(result, "caption", caption) == 0 &&
		PyDict_SetItemString(result, "captionAlignment", captionAlignment) == 0 &&
		PyDict_SetItemString(result, "captionSizePercent", captionSizePercent) == 0 &&
		PyDict_SetItemString(result, "decorative", decorative) == 0 &&
		PyDict_SetItemString(result, "widthPercent", widthPercent) == 0 &&
		PyDict_SetItemString(result, "frameCropApplied", frameCropApplied) == 0;
	Py_DECREF(mediaType);
	Py_DECREF(byteSize);
	Py_DECREF(readingOrder);
	Py_DECREF(caption);
	Py_DECREF(captionAlignment);
	Py_DECREF(captionSizePercent);
	Py_DECREF(decorative);
	Py_DECREF(widthPercent);
	Py_DECREF(frameCropApplied);
	if (!ok)
	{
		Py_DECREF(result);
		return nullptr;
	}
	return result;
}

namespace {
PageItem* epubArtworkItem(const QString& name)
{
	if (name.isEmpty()) return GetUniqueItem(name);
	const auto* doc = ScCore->primaryMainWindow()->doc;
	if (doc->DocItems.size() + doc->FrameItems.size() > 200000) {
		PyErr_SetString(PyExc_ValueError, "Artwork lookup exceeds 200000 objects"); return nullptr;
	}
	QVector<std::pair<PageItem*, int>> pending;
	for (auto* item : doc->DocItems) pending.append({item, 0});
	for (auto* item : doc->FrameItems) pending.append({item, 0});
	QSet<PageItem*> visited;
	PageItem* found = nullptr;
	while (!pending.isEmpty()) {
		const auto [item, depth] = pending.takeLast();
		if (!item || visited.contains(item)) continue;
		if (depth > 64 || visited.size() + pending.size() >= 200000) {
			PyErr_SetString(PyExc_ValueError, "Artwork lookup exceeds 64 group levels or 200000 objects"); return nullptr;
		}
		visited.insert(item);
		if (item->itemName() == name) {
			if (found && found != item) { PyErr_SetString(PyExc_ValueError, "Artwork object name is ambiguous"); return nullptr; }
			found = item;
		}
		if (item->isGroup()) for (auto* child : item->getChildren()) {
			if (visited.size() + pending.size() >= 200000) { PyErr_SetString(PyExc_ValueError, "Artwork lookup exceeds 200000 objects"); return nullptr; }
			pending.append({child, depth+1});
		}
	}
	if (!found) PyErr_SetString(NoValidObjectError, "Object not found");
	return found;
}
}

PyObject* scribus_setepubartworkoptions(PyObject* /*self*/, PyObject* args)
{
	PyObject *name = nullptr, *edits = nullptr;
	if (!PyArg_ParseTuple(args, "OO", &name, &edits)) return nullptr;
	if (!PyUnicode_Check(name) || !PyDict_Check(edits)) {
		PyErr_SetString(PyExc_TypeError, "itemName must be a string and options a dict"); return nullptr;
	}
	if (!checkHaveDocument()) return nullptr;
	const QString itemName = pythonText(name);
	if (PyErr_Occurred()) return nullptr;
	auto* item = epubArtworkItem(itemName); if (!item) return nullptr;
	auto options = EpubDocument::savedArtworkOptions(item).value_or(EpubDocument::ArtworkOptions());
	PyObject *key = nullptr, *value = nullptr; Py_ssize_t pos = 0;
	while (PyDict_Next(edits, &pos, &key, &value)) {
		if (!PyUnicode_Check(key)) { PyErr_SetString(PyExc_TypeError, "option keys must be strings"); return nullptr; }
		const QString field = pythonText(key); if (PyErr_Occurred()) return nullptr;
		if (field == QLatin1String("enabled") || field == QLatin1String("decorative")) {
			if (!PyBool_Check(value)) { PyErr_SetString(PyExc_TypeError, "enabled/decorative must be bools"); return nullptr; }
			(field == QLatin1String("enabled") ? options.enabled : options.decorative) = value == Py_True;
		} else if (field == QLatin1String("description") || field == QLatin1String("language")) {
			if (!PyUnicode_Check(value)) { PyErr_SetString(PyExc_TypeError, "description/language must be strings"); return nullptr; }
			(field == QLatin1String("description") ? options.description : options.language) = pythonText(value);
			if (PyErr_Occurred()) return nullptr;
		} else if (field == QLatin1String("resolution") || field == QLatin1String("widthPercent")) {
			if (!PyLong_Check(value) || PyBool_Check(value)) { PyErr_SetString(PyExc_TypeError, "resolution/widthPercent must be integers"); return nullptr; }
			const long number = PyLong_AsLong(value); if (PyErr_Occurred()) return nullptr;
			if (number < 0 || number > 600) { PyErr_SetString(PyExc_ValueError, "resolution/widthPercent is out of range"); return nullptr; }
			(field == QLatin1String("resolution") ? options.resolution : options.widthPercent) = int(number);
		} else { PyErr_SetString(PyExc_ValueError, "unknown EPUB artwork option"); return nullptr; }
	}
	if (!EpubDocument::setSavedArtworkOptions(item, options)) {
		PyErr_SetString(PyExc_ValueError, "Closed-shape artwork and valid options required: 72-600 DPI, width 0-100, valid description/language; decorative requires both empty. Text/tables/groups cannot be flattened."); return nullptr;
	}
	Py_RETURN_NONE;
}

PyObject* scribus_epubartworkpreflight(PyObject* /*self*/, PyObject* args)
{
	PyObject* name = nullptr; if (!PyArg_ParseTuple(args, "O", &name)) return nullptr;
	if (!PyUnicode_Check(name)) { PyErr_SetString(PyExc_TypeError, "itemName must be a string"); return nullptr; }
	if (!checkHaveDocument()) return nullptr;
	const auto itemName = pythonText(name); if (PyErr_Occurred()) return nullptr;
	auto* item = epubArtworkItem(itemName); if (!item) return nullptr;
	const auto inspected = EpubDocument::extractArtworkFrame(item);
	const auto options = EpubDocument::savedArtworkOptions(item);
	QBuffer buffer; buffer.setData(inspected.asset.data); buffer.open(QIODevice::ReadOnly);
	QImageReader reader(&buffer); const auto size = reader.size();
	PyObject* settings = options ? Py_BuildValue("{s:O,s:s,s:O,s:s,s:i,s:i}",
		"enabled", options->enabled ? Py_True : Py_False, "description", options->description.toUtf8().constData(),
		"decorative", options->decorative ? Py_True : Py_False, "language", options->language.toUtf8().constData(),
		"resolution", options->resolution, "widthPercent", options->widthPercent) : Py_BuildValue("");
	if (!settings) return nullptr;
	PyObject* result = Py_BuildValue("{s:s,s:s,s:O,s:s,s:n,s:i,s:i}",
		"status", statusName(inspected.status), "detail", inspected.detail.toUtf8().constData(), "settings", settings,
		"mediaType", inspected.asset.mediaType.toUtf8().constData(), "byteSize", Py_ssize_t(inspected.asset.data.size()),
		"pixelWidth", std::max(0, size.width()), "pixelHeight", std::max(0, size.height()));
	Py_DECREF(settings); return result;
}

PyObject* scribus_setepubimagealttext(PyObject* /*self*/, PyObject* args)
{
	PyObject* frameNameObject = nullptr;
	PyObject* altTextObject = nullptr;
	if (!PyArg_ParseTuple(args, "OO", &frameNameObject, &altTextObject))
		return nullptr;
	if (!PyUnicode_Check(frameNameObject) || !PyUnicode_Check(altTextObject))
	{
		PyErr_SetString(PyExc_TypeError, "frameName and altText must be strings");
		return nullptr;
	}
	if (!checkHaveDocument())
		return nullptr;
	const QString frameName = pythonText(frameNameObject);
	const QString altText = pythonText(altTextObject);
	if (PyErr_Occurred())
		return nullptr;
	PageItem* item = GetUniqueImageItem(frameName);
	if (!item)
		return nullptr;
	if (!EpubDocument::setSavedImageAltText(item, altText))
	{
		PyErr_SetString(PyExc_ValueError, "A normal-page image frame and valid alt text are required");
		return nullptr;
	}
	Py_RETURN_NONE;
}

PyObject* scribus_setepubimagealtlanguage(PyObject* /*self*/, PyObject* args)
{
	PyObject* name = nullptr;
	PyObject* language = nullptr;
	if (!PyArg_ParseTuple(args, "OO", &name, &language)) return nullptr;
	if (!PyUnicode_Check(name) || !PyUnicode_Check(language))
	{
		PyErr_SetString(PyExc_TypeError, "frameName and language must be strings");
		return nullptr;
	}
	if (!checkHaveDocument()) return nullptr;
	const QString frameName = pythonText(name);
	const QString tag = pythonText(language);
	if (PyErr_Occurred()) return nullptr;
	PageItem* item = GetUniqueImageItem(frameName);
	if (!item) return nullptr;
	if (!EpubDocument::setSavedImageAltLanguage(item, tag))
	{
		PyErr_SetString(PyExc_ValueError, "A normal-page non-decorative image and valid language tag (or empty to clear) are required");
		return nullptr;
	}
	Py_RETURN_NONE;
}

PyObject* scribus_setepubimagedecorative(PyObject* /*self*/, PyObject* args)
{
	PyObject* frameNameObject = nullptr;
	PyObject* decorativeObject = nullptr;
	if (!PyArg_ParseTuple(args, "OO", &frameNameObject, &decorativeObject))
		return nullptr;
	if (!PyUnicode_Check(frameNameObject) || !PyBool_Check(decorativeObject))
	{
		PyErr_SetString(PyExc_TypeError, "frameName must be a string and decorative a bool");
		return nullptr;
	}
	if (!checkHaveDocument())
		return nullptr;
	const QString frameName = pythonText(frameNameObject);
	if (PyErr_Occurred())
		return nullptr;
	PageItem* item = GetUniqueImageItem(frameName);
	if (!item)
		return nullptr;
	if (!EpubDocument::setSavedImageDecorative(item, decorativeObject == Py_True))
	{
		PyErr_SetString(PyExc_ValueError, "Clear the image description and caption before marking it decorative");
		return nullptr;
	}
	Py_RETURN_NONE;
}

PyObject* scribus_setepubimagecaption(PyObject* /*self*/, PyObject* args)
{
	PyObject* frameNameObject = nullptr;
	PyObject* captionObject = nullptr;
	if (!PyArg_ParseTuple(args, "UU", &frameNameObject, &captionObject))
		return nullptr;
	if (!checkHaveDocument())
		return nullptr;
	const QString frameName = pythonText(frameNameObject);
	const QString caption = pythonText(captionObject);
	if (PyErr_Occurred())
		return nullptr;
	PageItem* item = GetUniqueImageItem(frameName);
	if (!item)
		return nullptr;
	if (!EpubDocument::setSavedImageCaption(item, caption))
	{
		PyErr_SetString(PyExc_ValueError, "A normal-page image frame and valid caption text are required");
		return nullptr;
	}
	Py_RETURN_NONE;
}

PyObject* scribus_setepubimagecaptionalignment(PyObject* /*self*/, PyObject* args)
{
	PyObject* frameNameObject = nullptr;
	PyObject* alignmentObject = nullptr;
	if (!PyArg_ParseTuple(args, "UU", &frameNameObject, &alignmentObject))
		return nullptr;
	if (!checkHaveDocument())
		return nullptr;
	const QString frameName = pythonText(frameNameObject);
	const QString alignmentName = pythonText(alignmentObject);
	if (PyErr_Occurred())
		return nullptr;
	const QStringList choices { QStringLiteral("left"), QStringLiteral("center"),
		QStringLiteral("right"), QStringLiteral("justify") };
	const int alignment = choices.indexOf(alignmentName);
	if (alignment < 0)
	{
		PyErr_SetString(PyExc_ValueError, "alignment must be left, center, right, or justify");
		return nullptr;
	}
	PageItem* item = GetUniqueImageItem(frameName);
	if (!item)
		return nullptr;
	if (!EpubDocument::setSavedImageCaptionAlignment(item, alignment))
	{
		PyErr_SetString(PyExc_ValueError, "A normal-page image frame with a saved EPUB caption is required");
		return nullptr;
	}
	Py_RETURN_NONE;
}

PyObject* scribus_setepubimagecaptionsizepercent(PyObject* /*self*/, PyObject* args)
{
	PyObject* frameNameObject = nullptr;
	PyObject* sizeObject = nullptr;
	if (!PyArg_ParseTuple(args, "OO", &frameNameObject, &sizeObject))
		return nullptr;
	if (!PyUnicode_Check(frameNameObject) || !PyLong_Check(sizeObject) || PyBool_Check(sizeObject))
	{
		PyErr_SetString(PyExc_TypeError, "frameName must be a string and sizePercent an integer");
		return nullptr;
	}
	const long sizePercent = PyLong_AsLong(sizeObject);
	if (PyErr_Occurred())
		return nullptr;
	if (sizePercent != 0 && (sizePercent < 50 || sizePercent > 200))
	{
		PyErr_SetString(PyExc_ValueError, "sizePercent must be 0 (Auto) or between 50 and 200");
		return nullptr;
	}
	if (!checkHaveDocument())
		return nullptr;
	const QString frameName = pythonText(frameNameObject);
	if (PyErr_Occurred())
		return nullptr;
	PageItem* item = GetUniqueImageItem(frameName);
	if (!item)
		return nullptr;
	if (!EpubDocument::setSavedImageCaptionSizePercent(item, static_cast<int>(sizePercent)))
	{
		PyErr_SetString(PyExc_ValueError, "A normal-page image frame with a saved EPUB caption is required");
		return nullptr;
	}
	Py_RETURN_NONE;
}

PyObject* scribus_setepubimagewidthpercent(PyObject* /*self*/, PyObject* args)
{
	PyObject* frameNameObject = nullptr;
	PyObject* widthObject = nullptr;
	if (!PyArg_ParseTuple(args, "OO", &frameNameObject, &widthObject))
		return nullptr;
	if (!PyUnicode_Check(frameNameObject) || !PyLong_Check(widthObject) || PyBool_Check(widthObject))
	{
		PyErr_SetString(PyExc_TypeError, "frameName must be a string and widthPercent an integer");
		return nullptr;
	}
	const long widthPercent = PyLong_AsLong(widthObject);
	if (PyErr_Occurred())
		return nullptr;
	if (widthPercent < 0 || widthPercent > 100)
	{
		PyErr_SetString(PyExc_ValueError, "widthPercent must be 0 (Auto) or between 1 and 100");
		return nullptr;
	}
	if (!checkHaveDocument())
		return nullptr;
	const QString frameName = pythonText(frameNameObject);
	if (PyErr_Occurred())
		return nullptr;
	PageItem* item = GetUniqueImageItem(frameName);
	if (!item)
		return nullptr;
	if (!EpubDocument::setSavedImageWidthPercent(item, static_cast<int>(widthPercent)))
	{
		PyErr_SetString(PyExc_ValueError, "A normal-page image frame is required");
		return nullptr;
	}
	Py_RETURN_NONE;
}

PyObject* scribus_setepubuseimageframecrop(PyObject* /*self*/, PyObject* args)
{
	PyObject* frameNameObject = nullptr;
	PyObject* enabledObject = nullptr;
	if (!PyArg_ParseTuple(args, "OO", &frameNameObject, &enabledObject))
		return nullptr;
	if (!PyUnicode_Check(frameNameObject) || !PyBool_Check(enabledObject))
	{
		PyErr_SetString(PyExc_TypeError, "frameName must be a string and enabled a bool");
		return nullptr;
	}
	if (!checkHaveDocument())
		return nullptr;
	const QString frameName = pythonText(frameNameObject);
	if (PyErr_Occurred())
		return nullptr;
	PageItem* item = GetUniqueImageItem(frameName);
	if (!item)
		return nullptr;
	if (!EpubDocument::setSavedUseImageFrameCrop(item, enabledObject == Py_True))
	{
		PyErr_SetString(PyExc_ValueError, "A normal-page image frame is required");
		return nullptr;
	}
	Py_RETURN_NONE;
}

PyObject* scribus_setepubimagereadingorder(PyObject* /*self*/, PyObject* args)
{
	PyObject* frameNameObject = nullptr;
	PyObject* rankObject = nullptr;
	if (!PyArg_ParseTuple(args, "OO", &frameNameObject, &rankObject))
		return nullptr;
	if (!PyUnicode_Check(frameNameObject) || !PyLong_Check(rankObject) || PyBool_Check(rankObject))
	{
		PyErr_SetString(PyExc_TypeError, "frameName must be a string and rank an integer");
		return nullptr;
	}
	const long rank = PyLong_AsLong(rankObject);
	if (PyErr_Occurred())
		return nullptr;
	if (rank < 0 || rank > std::numeric_limits<int>::max())
	{
		PyErr_SetString(PyExc_ValueError, "rank must be zero or a positive integer");
		return nullptr;
	}
	if (!checkHaveDocument())
		return nullptr;
	const QString frameName = pythonText(frameNameObject);
	if (PyErr_Occurred())
		return nullptr;
	PageItem* item = GetUniqueImageItem(frameName);
	if (!item)
		return nullptr;
	if (!EpubDocument::canRankImageFrame(item) ||
		!EpubDocument::setSavedOrder(item, static_cast<int>(rank)))
	{
		PyErr_SetString(PyExc_ValueError, "A printable normal-page independent image frame is required");
		return nullptr;
	}
	Py_RETURN_NONE;
}

PyObject* scribus_setepubgroupreadingorder(PyObject* /*self*/, PyObject* args)
{
	PyObject* nameObject = nullptr;
	PyObject* orderObject = nullptr;
	if (!PyArg_ParseTuple(args, "OO", &nameObject, &orderObject)) return nullptr;
	if (!PyUnicode_Check(nameObject) || (!PyList_Check(orderObject) && !PyTuple_Check(orderObject)))
	{ PyErr_SetString(PyExc_TypeError, "groupName must be a string and memberNames a list or tuple of strings"); return nullptr; }
	if (!checkHaveDocument()) return nullptr;
	const QString name = pythonText(nameObject);
	if (PyErr_Occurred()) return nullptr;
	PageItem* group = nullptr;
	for (auto* item : ScCore->primaryMainWindow()->doc->FrameItems)
		if (item && item->isGroup() && item->itemName() == name)
		{
			if (group) { PyErr_SetString(PyExc_ValueError, "The anchored group name is ambiguous"); return nullptr; }
			group = item;
		}
	const auto members = EpubDocument::anchoredGroupItems(group);
	if (members.isEmpty()) { PyErr_SetString(PyExc_ValueError, "Choose an anchored group with supported, printable members"); return nullptr; }
	QHash<QString, PageItem*> byName;
	for (auto* member : members)
	{
		if (byName.contains(member->itemName())) { PyErr_SetString(PyExc_ValueError, "Group member names must be unique"); return nullptr; }
		byName.insert(member->itemName(), member);
	}
	QVector<PageItem*> ordered;
	const Py_ssize_t count = PySequence_Size(orderObject);
	if (count != 0 && count != members.size()) { PyErr_SetString(PyExc_ValueError, "Include every group member exactly once, or use an empty list"); return nullptr; }
	for (Py_ssize_t i = 0; i < count; ++i)
	{
		PyObject* value = PyList_Check(orderObject) ? PyList_GetItem(orderObject, i) : PyTuple_GetItem(orderObject, i);
		if (!PyUnicode_Check(value)) { PyErr_SetString(PyExc_TypeError, "Every group member name must be a string"); return nullptr; }
		const auto memberName = pythonText(value);
		if (PyErr_Occurred()) return nullptr;
		if (!byName.contains(memberName)) { PyErr_SetString(PyExc_ValueError, "A member name is missing, repeated or outside this group"); return nullptr; }
		ordered.append(byName.take(memberName));
	}
	if (!EpubDocument::assignAnchoredGroupOrder(group, ordered)) { PyErr_SetString(PyExc_ValueError, "The group membership changed before order could be saved"); return nullptr; }
	Py_RETURN_NONE;
}

PyObject* scribus_epubreadingorderpreflight(PyObject* /*self*/, PyObject* args)
{
	PyObject* styleMappings = nullptr;
	PyObject* characterMappings = nullptr;
	PyObject* chapterObject = nullptr;
	PyObject* coverObject = nullptr;
	if (!PyArg_ParseTuple(args, "|OOOO", &styleMappings, &characterMappings, &chapterObject, &coverObject))
		return nullptr;
	if (!checkHaveDocument())
		return nullptr;
	EpubReadingOrder::ParagraphStyleMap styles;
	EpubReadingOrder::CharacterStyleMap characterStyles;
	if (!parseMappings(styleMappings, characterMappings, styles, characterStyles))
		return nullptr;
	const ScribusDoc* document = ScCore->primaryMainWindow()->doc;
	EpubExport::Book metadata;
	if (!parseChapterSplit(chapterObject, metadata))
		return nullptr;
	if (!parseCover(coverObject, metadata))
		return nullptr;
	const EpubDocument::Result extracted = EpubDocument::extractSavedOrder(*document, metadata, styles, characterStyles);
	PyObject* result = PyDict_New();
	PyObject* status = PyUnicode_FromString(statusName(extracted.status));
	PyObject* detail = unicode(extracted.detail);
	PyObject* paragraphs = PyList_New(extracted.book.blocks.size());
	PyObject* headingLevels = PyList_New(extracted.book.blocks.size());
	PyObject* runs = PyList_New(extracted.book.blocks.size());
	PyObject* blockKinds = PyList_New(extracted.book.blocks.size());
	PyObject* listStarts = PyList_New(extracted.book.blocks.size());
	PyObject* listLevels = PyList_New(extracted.book.blocks.size());
	PyObject* listStartNumbers = PyList_New(extracted.book.blocks.size());
	PyObject* listTypes = PyList_New(extracted.book.blocks.size());
	PyObject* bulletSymbols = PyList_New(extracted.book.blocks.size());
	PyObject* directions = PyList_New(extracted.book.blocks.size());
	PyObject* alignments = PyList_New(extracted.book.blocks.size());
	if (!result || !status || !detail || !paragraphs || !headingLevels || !runs || !blockKinds || !listStarts || !listLevels || !listStartNumbers || !listTypes || !bulletSymbols || !directions || !alignments)
	{
		Py_XDECREF(result);
		Py_XDECREF(status);
		Py_XDECREF(detail);
		Py_XDECREF(paragraphs);
		Py_XDECREF(headingLevels);
		Py_XDECREF(runs);
		Py_XDECREF(blockKinds);
		Py_XDECREF(listStarts);
		Py_XDECREF(listLevels);
		Py_XDECREF(listStartNumbers);
		Py_XDECREF(listTypes);
		Py_XDECREF(bulletSymbols);
		Py_XDECREF(directions);
		Py_XDECREF(alignments);
		return nullptr;
	}
	for (Py_ssize_t index = 0; index < extracted.book.blocks.size(); ++index)
	{
		PyObject* value = unicode(extracted.book.blocks.at(index).text);
		PyObject* level = PyLong_FromLong(extracted.book.blocks.at(index).headingLevel);
		PyObject* blockRuns = inlineRuns(extracted.book.blocks.at(index));
		PyObject* kind = PyUnicode_FromString(blockKindName(extracted.book.blocks.at(index).kind));
		PyObject* starts = PyBool_FromLong(extracted.book.blocks.at(index).startsList);
		PyObject* listLevel = PyLong_FromLong(extracted.book.blocks.at(index).listLevel);
		PyObject* firstNumber = PyLong_FromLong(extracted.book.blocks.at(index).kind == EpubExport::BlockKind::OrderedItem &&
			extracted.book.blocks.at(index).startsList
			? extracted.book.blocks.at(index).listStart : 0);
		const auto& block = extracted.book.blocks.at(index);
		const char* listType = block.kind != EpubExport::BlockKind::OrderedItem || !block.startsList ? ""
			: block.orderedStyle == EpubExport::OrderedStyle::LowerRoman ? "i"
			: block.orderedStyle == EpubExport::OrderedStyle::UpperRoman ? "I"
			: block.orderedStyle == EpubExport::OrderedStyle::LowerAlpha ? "a"
			: block.orderedStyle == EpubExport::OrderedStyle::UpperAlpha ? "A" : "1";
		PyObject* type = PyUnicode_FromString(listType);
		PyObject* bulletSymbol = unicode(block.bulletLabel);
		PyObject* direction = PyUnicode_FromString(block.direction == EpubExport::TextDirection::Rtl ? "rtl" : "ltr");
		PyObject* alignment = PyUnicode_FromString(alignmentName(block.alignment));
		if (!value || !level || !blockRuns || !kind || !starts || !listLevel || !firstNumber || !type || !bulletSymbol || !direction || !alignment)
		{
			Py_XDECREF(value);
			Py_XDECREF(level);
			Py_XDECREF(blockRuns);
			Py_XDECREF(kind);
			Py_XDECREF(starts);
			Py_XDECREF(listLevel);
			Py_XDECREF(firstNumber);
			Py_XDECREF(type);
			Py_XDECREF(bulletSymbol);
			Py_XDECREF(direction);
			Py_XDECREF(alignment);
			Py_DECREF(result);
			Py_DECREF(status);
			Py_DECREF(detail);
			Py_DECREF(paragraphs);
			Py_DECREF(headingLevels);
			Py_DECREF(runs);
			Py_DECREF(blockKinds);
			Py_DECREF(listStarts);
			Py_DECREF(listLevels);
			Py_DECREF(listStartNumbers);
			Py_DECREF(listTypes);
			Py_DECREF(bulletSymbols);
			Py_DECREF(directions);
			Py_DECREF(alignments);
			return nullptr;
		}
		PyList_SET_ITEM(paragraphs, index, value);
		PyList_SET_ITEM(headingLevels, index, level);
		PyList_SET_ITEM(runs, index, blockRuns);
		PyList_SET_ITEM(blockKinds, index, kind);
		PyList_SET_ITEM(listStarts, index, starts);
		PyList_SET_ITEM(listLevels, index, listLevel);
		PyList_SET_ITEM(listStartNumbers, index, firstNumber);
		PyList_SET_ITEM(listTypes, index, type);
		PyList_SET_ITEM(bulletSymbols, index, bulletSymbol);
		PyList_SET_ITEM(directions, index, direction);
		PyList_SET_ITEM(alignments, index, alignment);
	}
	const bool ok = PyDict_SetItemString(result, "status", status) == 0 &&
		PyDict_SetItemString(result, "detail", detail) == 0 &&
		PyDict_SetItemString(result, "paragraphs", paragraphs) == 0 &&
		PyDict_SetItemString(result, "headingLevels", headingLevels) == 0 &&
		PyDict_SetItemString(result, "inlineRuns", runs) == 0 &&
		PyDict_SetItemString(result, "blockKinds", blockKinds) == 0 &&
		PyDict_SetItemString(result, "listStarts", listStarts) == 0 &&
		PyDict_SetItemString(result, "listLevels", listLevels) == 0 &&
		PyDict_SetItemString(result, "listStartNumbers", listStartNumbers) == 0 &&
		PyDict_SetItemString(result, "listTypes", listTypes) == 0 &&
		PyDict_SetItemString(result, "bulletSymbols", bulletSymbols) == 0 &&
		PyDict_SetItemString(result, "directions", directions) == 0 &&
		PyDict_SetItemString(result, "alignments", alignments) == 0;
	Py_DECREF(status);
	Py_DECREF(detail);
	Py_DECREF(paragraphs);
	Py_DECREF(headingLevels);
	Py_DECREF(runs);
	Py_DECREF(blockKinds);
	Py_DECREF(listStarts);
	Py_DECREF(listLevels);
	Py_DECREF(listStartNumbers);
	Py_DECREF(listTypes);
	Py_DECREF(bulletSymbols);
	Py_DECREF(directions);
	Py_DECREF(alignments);
	if (!ok)
	{
		Py_DECREF(result);
		return nullptr;
	}
	if (!addLineSpacingWarnings(result, *document))
	{
		Py_DECREF(result);
		return nullptr;
	}
	if (!addChapterOutline(result, extracted.ready() ? extracted.book : metadata) || !addCoverSummary(result, metadata))
	{
		Py_DECREF(result);
		return nullptr;
	}
	return result;
}

PyObject* scribus_exportepubtextonly(PyObject* /*self*/, PyObject* args, PyObject* kw)
{
	PyObject* pathObject = nullptr;
	PyObject* identifierObject = nullptr;
	PyObject* titleObject = nullptr;
	PyObject* languageObject = nullptr;
	PyObject* styleMappings = nullptr;
	PyObject* characterMappings = nullptr;
	PyObject* authorObject = nullptr;
	PyObject* appearanceObject = nullptr;
	PyObject* detailsObject = nullptr;
	PyObject* chapterObject = nullptr;
	PyObject* coverObject = nullptr;
	PyObject* fontsObject = nullptr;
	const char* keywords[] = {"outputPath", "identifier", "title", "language", "paragraphStyles", "characterStyles", "author", "preserveTextAppearance", "publicationDetails", "chapterSplitLevel", "cover", "fonts", nullptr};
	if (!PyArg_ParseTupleAndKeywords(args, kw, "UUUU|OOOOOOOO", const_cast<char**>(keywords), &pathObject, &identifierObject, &titleObject,
		&languageObject, &styleMappings, &characterMappings, &authorObject, &appearanceObject, &detailsObject, &chapterObject, &coverObject, &fontsObject))
		return nullptr;
	if (appearanceObject && !PyBool_Check(appearanceObject))
	{
		PyErr_SetString(PyExc_TypeError, "preserveTextAppearance must be a bool");
		return nullptr;
	}
	if (!checkHaveDocument())
		return nullptr;
	if (authorObject && !PyUnicode_Check(authorObject))
	{
		PyErr_SetString(PyExc_TypeError, "author must be a string");
		return nullptr;
	}
	EpubReadingOrder::ParagraphStyleMap styles;
	EpubReadingOrder::CharacterStyleMap characterStyles;
	if (!parseMappings(styleMappings, characterMappings, styles, characterStyles))
		return nullptr;
	const QString path = pythonText(pathObject);
	EpubExport::Book metadata {
		pythonText(identifierObject), pythonText(titleObject), pythonText(languageObject),
		authorObject ? pythonText(authorObject) : QString(), {}
	};
	metadata.preserveTextAppearance = appearanceObject == Py_True;
	if (!parseChapterSplit(chapterObject, metadata))
		return nullptr;
	if (!parseCover(coverObject, metadata))
		return nullptr;
	if (PyErr_Occurred())
		return nullptr;
	if (path.isEmpty() || path.contains(QChar::Null) || !QDir::isAbsolutePath(path))
		return statusResult("invalid-input", QStringLiteral("EPUB output must be an absolute, non-empty path."));
	const ScribusDoc* document = ScCore->primaryMainWindow()->doc;
	if (!parsePublicationDetails(detailsObject, *document, metadata))
		return nullptr;
	if (!parseFonts(fontsObject, metadata))
		return nullptr;
	const EpubDocument::Result extracted = EpubDocument::extractSavedOrder(*document, metadata, styles, characterStyles);
	if (!extracted.ready())
		return statusResult(statusName(extracted.status), extracted.detail);
	const auto fontError = EpubExport::fontAssetsValidationError(extracted.book);
	if (!fontError.isEmpty())
		return statusResult("invalid-input", fontError);
	const EpubExport::Result written = EpubExport::writeBook(extracted.book, path);
	QStringList leadingWarnings = written.exported() ? EpubDocument::lineSpacingWarnings(*document) : QStringList {};
	if (written.exported())
		for (const auto& block : extracted.book.blocks)
			if (block.text.contains(QLatin1Char('\t')))
			{
				leadingWarnings.append(QStringLiteral("Tabs are retained as EPUB whitespace; print tab stops, leaders and alignment are not reproduced. Reader spacing may differ."));
				break;
			}
	if (written.exported() && metadata.cover)
		leadingWarnings.append(QStringLiteral("The selected cover is included as original PNG/JPEG bytes, including embedded metadata. Colour and orientation are not normalized; existing document artwork is not removed. Review in a reader."));
	if (written.exported() && metadata.preserveTextAppearance)
		leadingWarnings.append(fontAppearanceWarning(extracted.book));
	if (!leadingWarnings.isEmpty())
		return fontExportResult(written.status, leadingWarnings.join(QLatin1Char(' ')), extracted.book);
	return fontExportResult(written.status, written.detail, extracted.book);
}

PyObject* scribus_exportepubtextandimages(PyObject* /*self*/, PyObject* args, PyObject* kw)
{
	PyObject* pathObject = nullptr;
	PyObject* identifierObject = nullptr;
	PyObject* titleObject = nullptr;
	PyObject* languageObject = nullptr;
	PyObject* styleMappings = nullptr;
	PyObject* characterMappings = nullptr;
	PyObject* authorObject = nullptr;
	PyObject* appearanceObject = nullptr;
	PyObject* detailsObject = nullptr;
	PyObject* chapterObject = nullptr;
	PyObject* coverObject = nullptr;
	PyObject* fontsObject = nullptr;
	const char* keywords[] = {"outputPath", "identifier", "title", "language", "paragraphStyles", "characterStyles", "author", "preserveTextAppearance", "publicationDetails", "chapterSplitLevel", "cover", "fonts", nullptr};
	if (!PyArg_ParseTupleAndKeywords(args, kw, "UUUU|OOOOOOOO", const_cast<char**>(keywords), &pathObject, &identifierObject, &titleObject,
		&languageObject, &styleMappings, &characterMappings, &authorObject, &appearanceObject, &detailsObject, &chapterObject, &coverObject, &fontsObject))
		return nullptr;
	if (appearanceObject && !PyBool_Check(appearanceObject))
	{
		PyErr_SetString(PyExc_TypeError, "preserveTextAppearance must be a bool");
		return nullptr;
	}
	if (!checkHaveDocument())
		return nullptr;
	if (authorObject && !PyUnicode_Check(authorObject))
	{
		PyErr_SetString(PyExc_TypeError, "author must be a string");
		return nullptr;
	}
	EpubReadingOrder::ParagraphStyleMap styles;
	EpubReadingOrder::CharacterStyleMap characterStyles;
	if (!parseMappings(styleMappings, characterMappings, styles, characterStyles))
		return nullptr;
	const QString path = pythonText(pathObject);
	EpubExport::Book metadata {
		pythonText(identifierObject), pythonText(titleObject), pythonText(languageObject),
		authorObject ? pythonText(authorObject) : QString(), {}
	};
	metadata.preserveTextAppearance = appearanceObject == Py_True;
	if (!parseChapterSplit(chapterObject, metadata))
		return nullptr;
	if (!parseCover(coverObject, metadata))
		return nullptr;
	if (PyErr_Occurred())
		return nullptr;
	if (path.isEmpty() || path.contains(QChar::Null) || !QDir::isAbsolutePath(path))
		return statusResult("invalid-input", QStringLiteral("EPUB output must be an absolute, non-empty path."));
	const ScribusDoc* document = ScCore->primaryMainWindow()->doc;
	if (!parsePublicationDetails(detailsObject, *document, metadata))
		return nullptr;
	if (!parseFonts(fontsObject, metadata))
		return nullptr;
	const EpubDocument::Result extracted = EpubDocument::extractMixedSavedOrder(*document, metadata, styles, characterStyles);
	if (!extracted.ready())
		return statusResult(statusName(extracted.status), extracted.detail);
	const auto fontError = EpubExport::fontAssetsValidationError(extracted.book);
	if (!fontError.isEmpty())
		return statusResult("invalid-input", fontError);
	const EpubExport::Result written = EpubExport::writeBook(extracted.book, path);
	QStringList leadingWarnings = written.exported() ? EpubDocument::lineSpacingWarnings(*document) : QStringList {};
	if (written.exported())
		for (const auto& block : extracted.book.blocks)
			if (block.text.contains(QLatin1Char('\t')))
			{
				leadingWarnings.append(QStringLiteral("Tabs are retained as EPUB whitespace; print tab stops, leaders and alignment are not reproduced. Reader spacing may differ."));
				break;
			}
	if (written.exported() && metadata.cover)
		leadingWarnings.append(QStringLiteral("The selected cover is included as original PNG/JPEG bytes, including embedded metadata. Colour and orientation are not normalized; existing document artwork is not removed. Review in a reader."));
	if (written.exported() && metadata.preserveTextAppearance)
		leadingWarnings.append(fontAppearanceWarning(extracted.book));
	if (written.status == EpubExport::Status::Exported && !extracted.book.images.isEmpty())
	{
		QString detail = QStringLiteral("Linked images use original file pixels unless a pixel-aligned PNG/JPEG frame crop was explicitly selected. Cropped pixels are encoded as PNG. Page placement, print size, offsets, effects, and colour adjustments are not preserved.");
		if (!leadingWarnings.isEmpty())
			detail += QLatin1Char(' ') + leadingWarnings.join(QLatin1Char(' '));
		return fontExportResult(written.status, detail, extracted.book);
	}
	if (!leadingWarnings.isEmpty())
		return fontExportResult(written.status, leadingWarnings.join(QLatin1Char(' ')), extracted.book);
	return fontExportResult(written.status, written.detail, extracted.book);
}
