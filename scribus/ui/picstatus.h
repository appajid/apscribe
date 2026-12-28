/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program. Following this notice may exist
a copyright and/or license notice that predates the release of Scribus 1.3.2
for which a new license (GPL+exception) is in place.
*/
#ifndef PICSTATUS_H
#define PICSTATUS_H

#include "scribusapi.h"
#include "ui_picstatus.h"
#include <QListWidgetItem>
#include "epubdocument.h"

class QTableWidget;
class QLineEdit;
class QLabel;

// Metadata-only review, shared by the image manager and EPUB export. Drafts
// stay in the dialog until Save; cancelling never changes the document.
class SCRIBUS_API EpubImageAccessibilityDialog : public QDialog
{
public:
	explicit EpubImageAccessibilityDialog(ScribusDoc* document, QWidget* parent = nullptr);
	void accept() override;

private:
	void updateRows();
	QPointer<ScribusDoc> m_document;
	QVector<EpubDocument::ImageAccessibilityEdit> m_original;
	QTableWidget* m_table;
	QLineEdit* m_filter;
	QLabel* m_summary;
	QLabel* m_error;
};

class QFileInfo;

class ScribusDoc;
class PageItem;

class SCRIBUS_API PicItem : public QListWidgetItem
{
public:
	PicItem(QListWidget* parent, const QString& text, const QPixmap& pix, PageItem* pgItem);
	~PicItem() {};
	PageItem *PageItemObject {nullptr};
};


/*! \brief Constructs a Dialog, which list all Images in the current Document.
In this Dialog it is possible to search for missing Images. */
class SCRIBUS_API PicStatus : public QDialog, Ui::PicStatus
{ 
	Q_OBJECT

public:
	/*!
	\author Franz Schmid
	\brief Constructs a Dialog, which list all Images in the current Document. In this Dialog it is possible
		to search for missing Images.
	\param parent Pointer to parent window
	\param docu Pointer to the current Document
	 */
	PicStatus(QWidget* parent, ScribusDoc *docu);
	~PicStatus() {};

	QPixmap createImgIcon(PageItem* item);

	/*! \brief A slot called when there is a request to re-fill the table
	of images. It clears the table at first. Then it iterates through
	all items in MasterItems and Items too. */
	void fillTable();

private slots:
	void applyImageFilters();
	void sortByName();
	void sortByPage();
	void slotRightClick(const QPoint& position);
	void imageSelected(QListWidgetItem *ite);
	void newImageSelected();
	/*!
	\author Franz Schmid
	\brief Enables or disables printing of the selected Image.
	*/
	void PrintPic();
	/*!
	\author Franz Schmid
	\brief Enables or disables viewing of the selected Image.
	*/
	void visiblePic();
	/*!
	\author Franz Schmid
	\brief Moves to the Page containing the selected Image.
	 */
	void GotoPic();

	/*!
	\author Franz Schmid
	\brief Selects the object containing the selected Image.
	 */
	void SelectPic();
	/*!
	\author Franz Schmid
	\brief Searches for the given Picture. Displays a Dialog when more than one Picture is found.
	*/
	void SearchPic();
	void relinkMissingImages();
	void mapMissingImageFolder();
	void extractSelectedEmbeddedImage();
	void extractAllEmbeddedImages();
	void exportSelectedCMYKCopy();
	void batchExportCMYKCopies();
	void replaceSelectedImageEverywhere();
	void generateSelectedImageContour();
	void FileManager();
	void doImageEffects();
	void doImageExtProp();
	/*!
	\author Ale Rimoldi
	\brief Relink all images matching pattern.
	*/
	void relinkMatchingImages(const QFileInfo& source, const QFileInfo& target, bool brokenLink);
	void doEditImage();

signals:
	void selectPage(int);
	void selectMasterPage(QString);
	void selectElementByItem(PageItem *, bool, int);

protected:
	bool eventFilter(QObject* watched, QEvent* event) override;

	/*! \brief Enable widgets depending on currently selected item */
	void enableWidgets(bool enabled);

	/*! \brief Load the image specified into the PageItem
	\param newFilePath a file path */
	bool loadPict(PageItem* item, const QString & newFilePath, bool showMsg = true,
		bool useNewEmbeddedProfile = false);

private:
	void relinkMissingImagesFromFolder(bool mapFolder);
	QList<PageItem*> embeddedImageItems() const;

	ScribusDoc *m_Doc {nullptr};
	PageItem *currItem {nullptr};
	int sortOrder {0};
	QString m_lastExtractionDirectory;

};
#endif
