/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#include "epubexportresultdialog.h"

#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QDir>
#include <QFileInfo>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QScrollArea>
#include <QScrollBar>
#include <QTimer>
#include <QUrl>
#include <QVBoxLayout>

EpubExportResultDialog::EpubExportResultDialog(const QString& outputPath, QWidget* parent) : QDialog(parent)
{
	setObjectName(QStringLiteral("epubExportResultDialog"));
	setWindowTitle(tr("EPUB Exported"));
	setWindowModality(Qt::NonModal);
	resize(620, 280);
	const QString path = QFileInfo(outputPath).absoluteFilePath();
	const QString folder = QFileInfo(path).absolutePath();
	auto* outer = new QVBoxLayout(this);
	auto* scroll = new QScrollArea(this);
	scroll->setObjectName(QStringLiteral("epubExportResultScroll"));
	scroll->setWidgetResizable(true);
	scroll->setFrameShape(QFrame::NoFrame);
	outer->addWidget(scroll, 1);
	auto* content = new QWidget(scroll);
	auto* layout = new QVBoxLayout(content);
	layout->setContentsMargins(0, 0, 0, 0);
	layout->setSizeConstraint(QLayout::SetMinAndMaxSize);
	scroll->setWidget(content);
	auto* summary = new QLabel(tr("Your reflowable EPUB was saved."), content);
	summary->setWordWrap(true);
	layout->addWidget(summary);
	auto* pathLabel = new QLabel(tr("Saved file"), content);
	layout->addWidget(pathLabel);
	auto* location = new QLineEdit(QDir::toNativeSeparators(path), content);
	location->setObjectName(QStringLiteral("epubSavedPath"));
	location->setReadOnly(true);
	location->setAccessibleName(tr("Saved EPUB file"));
	location->setToolTip(location->text());
	location->setCursorPosition(location->text().size()); // Keep the filename visible on long paths.
	pathLabel->setBuddy(location);
	layout->addWidget(location);
	auto* validation = new QLabel(tr("Preflight warnings still apply. EPUBCheck, reader testing and accessibility certification have not been performed by this export."), content);
	validation->setObjectName(QStringLiteral("epubExportValidationNotice"));
	validation->setWordWrap(true);
	layout->addWidget(validation);
	auto* readerHint = new QLabel(tr("Open EPUB uses your default application, which may import or sync the book to its library. Nothing opens automatically."), content);
	readerHint->setWordWrap(true);
	layout->addWidget(readerHint);
	auto* readerHelp = new QPushButton(tr("Reader troubleshooting"), content);
	readerHelp->setObjectName(QStringLiteral("epubReaderHelp"));
	readerHelp->setCheckable(true);
	readerHelp->setAutoDefault(false);
	layout->addWidget(readerHelp);
	auto* readerInstructions = new QLabel(tr(
		"Apple Books on macOS: if a short book opens blank, try increasing the text size until the reader uses a single-page view. "
		"Single-column options, when available, are in Appearance > Customise. This is a reader workaround, not a repair to the EPUB. "
		"Record your original settings and restore them after testing.\n\n"
		"Notes: select the reference number to open a note. Use its return-arrow link, or close the popup with Escape, "
		"then check that you are back at the reference. Keyboard link focus depends on the reader and operating-system settings. "
		"Other links inside a note may open a website, email or another application.\n\n"
		"If a book is still unreadable, check it in another EPUB reader. Successful export and EPUBCheck validation alone "
		"do not verify reader appearance, navigation or accessibility."), content);
	readerInstructions->setObjectName(QStringLiteral("epubReaderInstructions"));
	readerInstructions->setTextFormat(Qt::PlainText);
	readerInstructions->setWordWrap(true);
	readerInstructions->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
	readerInstructions->hide();
	layout->addWidget(readerInstructions);
	connect(readerHelp, &QPushButton::toggled, this, [scroll, readerHelp, readerInstructions](bool checked) {
		readerInstructions->setVisible(checked);
		if (checked)
			QTimer::singleShot(0, scroll, [scroll, readerHelp]() {
				// Start at the help heading, not the middle of a tall label.
				// Keep the focused toggle visible as well as the first lines.
				scroll->verticalScrollBar()->setValue(readerHelp->y());
			});
	});
	auto* status = new QLabel(content);
	status->setObjectName(QStringLiteral("epubOpenStatus"));
	status->setWordWrap(true);
	layout->addWidget(status);
	layout->addStretch();
	for (auto* label : content->findChildren<QLabel*>())
	{
		auto policy = label->sizePolicy();
		policy.setVerticalPolicy(QSizePolicy::Minimum);
		label->setSizePolicy(policy);
	}
	auto showStatus = [this, scroll, status](const QString& message) {
		status->setText(message);
		// Let the wrapped label/layout resize before bringing feedback into view.
		QTimer::singleShot(0, this, [scroll, status]() { scroll->ensureWidgetVisible(status); });
	};
	auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
	auto* open = buttons->addButton(tr("Open EPUB"), QDialogButtonBox::ActionRole);
	open->setObjectName(QStringLiteral("epubOpenSavedFile"));
	open->setAutoDefault(false);
	auto* openFolder = buttons->addButton(tr("Open Folder"), QDialogButtonBox::ActionRole);
	openFolder->setObjectName(QStringLiteral("epubOpenSavedFolder"));
	openFolder->setAutoDefault(false);
	connect(open, &QPushButton::clicked, this, [path, showStatus]() {
		const QFileInfo file(path);
		if (!file.isFile() || file.size() == 0)
			showStatus(tr("The exported EPUB is no longer available at this location. It may have been moved or deleted."));
		else if (!QDesktopServices::openUrl(QUrl::fromLocalFile(path)))
			showStatus(tr("The system could not open the EPUB. Open Folder to choose a reader manually."));
		else
			showStatus(tr("The system was asked to open the EPUB. This does not verify its appearance in a reader."));
	});
	connect(openFolder, &QPushButton::clicked, this, [folder, showStatus]() {
		if (!QDir(folder).exists())
			showStatus(tr("The export folder is no longer available."));
		else if (!QDesktopServices::openUrl(QUrl::fromLocalFile(folder)))
			showStatus(tr("The system could not open the folder. You can copy the saved file path above."));
		else
			showStatus(tr("The system was asked to open the export folder."));
	});
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	buttons->button(QDialogButtonBox::Close)->setDefault(true);
	buttons->button(QDialogButtonBox::Close)->setFocus();
	outer->addWidget(buttons);
}
