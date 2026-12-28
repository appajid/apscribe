/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef WORKSPACEPARTITION_H
#define WORKSPACEPARTITION_H

#include <QMetaMethod>
#include <QStringList>

namespace WorkspacePartition
{
inline bool isEpub(const QString& name)
{
	return name.startsWith(QLatin1String("epub")) || name == QLatin1String("bodyParagraphDefault") ||
		name == QLatin1String("liveDocumentPreflight") || name == QLatin1String("liveEpubPreflight") ||
		name == QLatin1String("preflightNavigation");
}

inline bool validPart(const QString& part)
{
	return part == QLatin1String("all") || part == QLatin1String("core") || part == QLatin1String("epub") ||
		part == QLatin1String("core-a") || part == QLatin1String("core-b") ||
		(part.size()==6&&part.startsWith(QLatin1String("epub-"))&&part[5]>=QLatin1Char('a')&&part[5]<=QLatin1Char('g'));
}

// Discover actual QtTest case slots, not a manually maintained allowlist.
// QtTest invokes each selected case's _data slot and all lifecycle slots itself.
inline QStringList functions(const QMetaObject& object, const QString& part)
{
	if (!validPart(part))
		return {};
	QStringList result;
	int coreIndex = 0, epubIndex = 0;
	for (int index = object.methodOffset(); index < object.methodCount(); ++index)
	{
		const auto method = object.method(index);
		const auto name = QString::fromLatin1(method.name());
		if (method.methodType() != QMetaMethod::Slot || method.parameterCount() != 0 || method.returnType() != QMetaType::Void ||
			name.endsWith(QLatin1String("_data")) || name == QLatin1String("init") || name == QLatin1String("cleanup") ||
			name == QLatin1String("initTestCase") || name == QLatin1String("cleanupTestCase"))
			continue;
		const bool epub = isEpub(name);
		const int corePosition = epub ? -1 : coreIndex++;
		const int epubPosition = epub ? epubIndex++ : -1;
		if (part.startsWith(QLatin1String("epub-")))
		{
			// Seven discovery-based shards, retaining all data/lifecycle slots.
			// Keep large image matrices within the existing per-process timeout.
			const int shard=part[5].unicode()-QLatin1Char('a').unicode();
			if(epub && epubPosition % 7 == shard) result.append(name);
		}
		else if (part == QLatin1String("core-a") || part == QLatin1String("core-b"))
		{
			// Two deterministic, disjoint halves. Future core functions enter one
			// half automatically; QtTest still supplies all rows and lifecycle.
			if (!epub && corePosition % 2 == (part == QLatin1String("core-a") ? 0 : 1)) result.append(name);
		}
		else if (part == QLatin1String("all") || epub == (part == QLatin1String("epub")))
			result.append(name);
	}
	return result;
}
}
#endif
