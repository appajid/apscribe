/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#ifndef EPUBREADINGORDERDIALOG_H
#define EPUBREADINGORDERDIALOG_H

#include <QDialog>
#include <QString>
#include <QVector>

class QListWidget;
class QPushButton;
class QLabel;

struct EpubStoryEntry
{
	QString name;
	QString preview;
	int page { -1 };
	int savedRank { -1 };
	bool isImage { false };
	bool included { true };
	bool rankable { true };
	bool isArtwork { false };
	double x {0}, y {0};
	bool isTable {false};
};

class EpubReadingOrderDialog : public QDialog
{
public:
	explicit EpubReadingOrderDialog(const QVector<EpubStoryEntry>& stories, QWidget* parent = nullptr, bool groupMode = false);
	QVector<int> orderedIndices() const;
	QVector<int> excludedIndices() const;
	bool useNaturalGroupOrder() const { return m_useNaturalGroupOrder; }

private:
	void moveCurrent(int offset);
	void updateButtons();

	QVector<EpubStoryEntry> m_stories;
	QListWidget* m_list { nullptr };
	QPushButton* m_moveUp { nullptr };
	QPushButton* m_moveDown { nullptr };
	QLabel* m_summary { nullptr };
	bool m_useNaturalGroupOrder {false};
};

#endif
