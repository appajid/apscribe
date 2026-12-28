/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef EPUBEXPORTRESULTDIALOG_H
#define EPUBEXPORTRESULTDIALOG_H

#include <QDialog>
#include <QString>

// A modeless receipt for a completed export, independent of the source document.
class EpubExportResultDialog : public QDialog
{
public:
	explicit EpubExportResultDialog(const QString& outputPath, QWidget* parent = nullptr);
};

#endif
