/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef RECOVERYFILES_H
#define RECOVERYFILES_H

#include <QDir>
#include <QDirIterator>
#include <QObject>
#include <QSet>
#include <QStringList>
#include <QThread>

#include <algorithm>
#include <atomic>
#include <functional>
#include <memory>
#include <utility>

namespace RecoveryFiles
{
using Cancellation = std::shared_ptr<std::atomic_bool>;

inline QStringList find(const QStringList& directories, const Cancellation& cancelled = {})
{
	const QStringList patterns { QStringLiteral("*_emergency_*.sla"), QStringLiteral("*_autosave_*.sla") };
	const QDir::Filters filters = QDir::Files | QDir::NoSymLinks | QDir::NoDotAndDotDot;
	QSet<QString> visitedDirectories;
	QSet<QString> foundFiles;
	for (const QString& directory : directories)
	{
		if (cancelled && cancelled->load())
			return {};
		if (directory.isEmpty())
			continue;
		const QString absoluteDirectory = QDir(directory).absolutePath();
		if (visitedDirectories.contains(absoluteDirectory))
			continue;
		visitedDirectories.insert(absoluteDirectory);

		// QDir::entryInfoList sorted the entire directory twice at startup.
		// Recovery only needs matching file paths, not a sorted directory list.
		QDirIterator it(absoluteDirectory, patterns, filters);
		while (it.hasNext())
		{
			if (cancelled && cancelled->load())
				return {};
			it.next();
			foundFiles.insert(it.fileInfo().absoluteFilePath());
		}
	}
	QStringList files = foundFiles.values();
	std::sort(files.begin(), files.end(), [](const QString& left, const QString& right) {
		const int comparison = QString::compare(left, right, Qt::CaseInsensitive);
		return comparison < 0 || (comparison == 0 && left < right);
	});
	return files;
}

inline Cancellation findAsync(QStringList directories, QObject* receiver,
                              std::function<void(QStringList)> onFinished)
{
	auto cancelled = std::make_shared<std::atomic_bool>(false);
	auto result = std::make_shared<QStringList>();
	auto* thread = QThread::create([directories = std::move(directories), result, cancelled]() {
		*result = find(directories, cancelled);
	});
	QObject::connect(thread, &QThread::finished, receiver,
	                 [result, cancelled, onFinished = std::move(onFinished)]() {
		onFinished(cancelled->load() ? QStringList() : *result);
	});
	QObject::connect(thread, &QThread::finished, thread, &QObject::deleteLater);
	thread->start();
	return cancelled;
}
}

#endif
