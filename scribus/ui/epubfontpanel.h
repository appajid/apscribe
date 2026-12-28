/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#ifndef EPUBFONTPANEL_H
#define EPUBFONTPANEL_H

#include "epubexport.h"

#include <QCheckBox>
#include <QComboBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMap>
#include <QPushButton>
#include <QSignalBlocker>
#include <QStyle>
#include <QStyleOptionButton>
#include <QTextLayout>
#include <QToolButton>
#include <QTextEdit>
#include <QTextDocument>
#include <QScopedPointer>
#include <QAbstractTextDocumentLayout>
#include <QtMath>
#include <QVBoxLayout>
#include <QWidget>
#include <functional>

// Export-only, explicit file snapshots. No installed font scanning, source
// document mutation, licence inference, preset or remembered-setup storage.
class EpubFontCheckDetails final : public QTextEdit
{
public:
	explicit EpubFontCheckDetails(QWidget* parent) : QTextEdit(parent)
	{
		setReadOnly(true);
		setAcceptRichText(false);
		setFrameShape(QFrame::NoFrame);
		setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
		setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
		document()->setDocumentMargin(0);
		auto policy = sizePolicy();
		policy.setHeightForWidth(true);
		setSizePolicy(policy);
		connect(document()->documentLayout(), &QAbstractTextDocumentLayout::documentSizeChanged,
			this, [this]() { fitDocument(); });
	}
	bool hasHeightForWidth() const override { return true; }
	int heightForWidth(int width) const override
	{
		QScopedPointer<QTextDocument> copy(document()->clone());
		copy->setTextWidth(qMax(1, width - (this->width() - viewport()->width())));
		return qCeil(copy->documentLayout()->documentSize().height()) + qMax(0, height() - viewport()->height());
	}
protected:
	void resizeEvent(QResizeEvent* event) override
	{
		QTextEdit::resizeEvent(event);
		fitDocument();
	}
private:
	void fitDocument()
	{
		const int required = qCeil(document()->documentLayout()->documentSize().height()) + qMax(0, height() - viewport()->height());
		if (minimumHeight() != required || maximumHeight() != required)
			setFixedHeight(required); // All text fits; the containing page owns scrolling.
	}
};

// QCheckBox never wraps, so large text or a long translation would force the
// whole panel to scroll sideways. text() keeps the unbroken label.
class EpubWrappingCheckBox final : public QCheckBox
{
public:
	explicit EpubWrappingCheckBox(const QString& text, QWidget* parent) : QCheckBox(text, parent)
	{
		auto policy = sizePolicy();
		policy.setHorizontalPolicy(QSizePolicy::Preferred);
		policy.setHeightForWidth(true);
		setSizePolicy(policy);
	}
	bool hasHeightForWidth() const override { return true; }
	int heightForWidth(int width) const override { return sizeFor(wrapped(width - indicatorWidth())).height(); }
	QSize minimumSizeHint() const override { return sizeFor(wrapped(1)); }
protected:
	void initStyleOption(QStyleOptionButton* option) const override
	{
		QCheckBox::initStyleOption(option);
		option->text = wrapped(width() - indicatorWidth());
	}
private:
	int indicatorWidth() const { return sizeFor(text()).width() - textSize(text()).width(); }
	QSize textSize(const QString& lines) const { return style()->itemTextRect(fontMetrics(), QRect(), Qt::TextShowMnemonic, false, lines).size(); }
	QSize sizeFor(const QString& lines) const
	{
		ensurePolished();
		// QCheckBox::sizeHint() would call back into the wrapped style option.
		QStyleOptionButton option;
		QCheckBox::initStyleOption(&option);
		option.text = lines;
		return style()->sizeFromContents(QStyle::CT_CheckBox, &option, textSize(lines), this);
	}
	QString wrapped(int width) const
	{
		QTextLayout layout(text(), font(), this);
		QTextOption option;
		option.setWrapMode(QTextOption::WordWrap);
		layout.setTextOption(option);
		QStringList lines;
		layout.beginLayout();
		for (auto line = layout.createLine(); line.isValid(); line = layout.createLine())
		{
			line.setLineWidth(qMax(1, width));
			lines.append(text().mid(line.textStart(), line.textLength()).trimmed());
		}
		layout.endLayout();
		return lines.join(QLatin1Char('\n'));
	}
};

class EpubFontPanel final : public QWidget
{
public:
	explicit EpubFontPanel(QWidget* parent = nullptr, bool fixedLayout = false) : QWidget(parent)
	{
		setObjectName(QStringLiteral("epubFontPanel"));
		auto* layout = new QVBoxLayout(this);
		layout->setContentsMargins(0, 0, 0, 0);
		auto* hint = new QLabel(fixedLayout
			? tr("Fixed-layout text needs licensed standalone static TTF/OTF snapshots from the exact files used for native layout, unless you explicitly permit font substitution on Pages & Metadata. Family/style names alone are not sufficient: export checks source bytes and the live shaping face. Select each regular/bold/italic face and confirm its embedding permission. Original font metadata is preserved; collections, variable fonts and other weights are not yet supported.")
			: tr("Optional: embed matching, standalone static TTF/OTF faces (regular, bold, italic or bold italic). Enable Preserve supported text appearance first. Full original files, including font metadata, are included; no subsetting or obfuscation. Collections, variable fonts and other weights are not supported in this first version."), this);
		hint->setWordWrap(true);
		layout->addWidget(hint);
		auto* lifetime = new QLabel(tr("Choices apply to this export dialog only. Cancel, Go to Source, closing or reopening export discards them; presets never store fonts or permissions. Add snapshots the file; later disk changes do not update that snapshot. Readers may substitute fonts or override styling. Glyph coverage and Indic/RTL rendering still need reader verification."), this);
		lifetime->setWordWrap(true);
		layout->addWidget(lifetime);
		m_summary = label("epubFontSummary", layout);
		auto* checks = new QGroupBox(tr("Font checks"), this);
		checks->setObjectName(QStringLiteral("epubFontChecks"));
		checks->setAccessibleName(tr("EPUB font checks"));
		auto* checksLayout = new QVBoxLayout(checks);
		m_checkSummary = label("epubFontCheckSummary", checksLayout);
		m_checkToggle = new QToolButton(checks);
		m_checkToggle->setObjectName(QStringLiteral("epubFontCheckToggle"));
		m_checkToggle->setCheckable(true);
		m_checkToggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
		m_checkToggle->setAutoRaise(true);
		checksLayout->addWidget(m_checkToggle, 0, Qt::AlignLeft);
		m_checkDetails = new EpubFontCheckDetails(checks);
		m_checkDetails->setObjectName(QStringLiteral("epubFontCheckDetails"));
		checksLayout->addWidget(m_checkDetails);
		m_checkDetails->setAccessibleName(tr("Font check details"));
		m_checkDetails->setTextInteractionFlags(Qt::TextSelectableByMouse | Qt::TextSelectableByKeyboard);
		m_checkDetails->setFocusPolicy(Qt::StrongFocus);
		layout->addWidget(checks);
		auto* form = new QFormLayout;
		form->setRowWrapPolicy(QFormLayout::WrapAllRows);
		form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
		m_face = new QComboBox(this);
		m_face->setObjectName(QStringLiteral("epubFontFace"));
		m_face->setAccessibleName(tr("Included EPUB text face"));
		m_face->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
		m_face->setMinimumContentsLength(8);
		m_face->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		form->addRow(tr("Included text face"), m_face);
		m_path = new QLineEdit(this);
		m_path->setObjectName(QStringLiteral("epubFontPath"));
		m_path->setAccessibleName(tr("Matching font file"));
		m_path->setPlaceholderText(tr("Choose a matching .ttf or .otf file"));
		form->addRow(tr("Font file"), m_path);
		layout->addLayout(form);
		m_browse = button(tr("Choose Font File…"), "epubFontBrowse", layout);
		auto* permission = new QLabel(tr("Review the font vendor's licence and any required notices before embedding. Check below only if it permits including this entire font file in the EPUB you intend to distribute. Technical embedding flags alone do not grant permission; incompatible flags are still rejected."), this);
		permission->setWordWrap(true);
		layout->addWidget(permission);
		m_confirm = new EpubWrappingCheckBox(tr("Licence permits this distribution"), this);
		m_confirm->setObjectName(QStringLiteral("epubFontLicence"));
		layout->addWidget(m_confirm);
		m_add = button(tr("Add Font Snapshot"), "epubFontAdd", layout);
		m_feedback = label("epubFontFeedback", layout);
		m_selected = new QListWidget(this);
		m_selected->setObjectName(QStringLiteral("epubSelectedFonts"));
		m_selected->setAccessibleName(tr("Selected font snapshots"));
		m_selected->setMinimumHeight(80);
		m_selected->setMaximumHeight(140);
		m_selected->setTextElideMode(Qt::ElideMiddle);
		layout->addWidget(m_selected);
		m_remove = button(tr("Remove Selected Font"), "epubFontRemove", layout);
		m_clear = button(tr("Remove All Font Snapshots"), "epubFontClear", layout);
		connect(m_browse, &QPushButton::clicked, this, [this]() {
			const QString path = QFileDialog::getOpenFileName(this, tr("Choose EPUB Font"), m_path->text(),
				tr("Standalone fonts (*.ttf *.otf);;All files (*)"));
			if (!path.isEmpty())
				m_path->setText(path);
		});
		connect(m_face, &QComboBox::currentIndexChanged, this, [this]() { m_confirm->setChecked(false); updateActions(); });
		connect(m_path, &QLineEdit::textChanged, this, [this]() { m_confirm->setChecked(false); updateActions(); });
		connect(m_confirm, &QCheckBox::toggled, this, [this]() { updateActions(); });
		connect(m_selected, &QListWidget::currentRowChanged, this, [this]() { updateActions(); });
		connect(m_add, &QPushButton::clicked, this, [this]() { addFont(); });
		connect(m_remove, &QPushButton::clicked, this, [this]() {
			const int row = m_selected->currentRow();
			if (row < 0 || row >= m_fonts.size())
				return;
			const auto& font = m_fonts.at(row);
			m_paths.remove(key(font.family, font.bold, font.italic));
			m_fonts.removeAt(row);
			rebuildSelected();
			if (fontsChanged) fontsChanged();
		});
		connect(m_clear, &QPushButton::clicked, this, [this]() { clearFonts(); });
		connect(m_checkToggle, &QToolButton::toggled, this, [this]() { updateFindingsDisplay(); });
		setPublication({}, false);
	}

	std::function<void()> fontsChanged;
	QVector<EpubExport::FontAsset> selectedFonts() const
	{
		return m_fonts; // Caller explicitly decides whether embedding is enabled.
	}

	void setPublication(const EpubExport::Book& book, bool extracted)
	{
		m_publication = book;
		m_extracted = extracted;
		m_publication.fonts.clear();
		invalidateFindings();
		const auto faces = extracted && book.preserveTextAppearance ? EpubExport::usedFontFaces(book) : QVector<EpubExport::TextAppearance>();
		if (faces != m_faces)
		{
			const auto previous = m_face->currentData();
			const QSignalBlocker blocker(m_face);
			m_faces = faces;
			m_face->clear();
			for (const auto& face : m_faces)
				m_face->addItem(faceLabel(face.family, face.bold, face.italic), key(face.family, face.bold, face.italic));
			const int index = m_face->findData(previous);
			m_face->setCurrentIndex(index >= 0 ? index : (m_faces.isEmpty() ? -1 : 0));
			m_confirm->setChecked(false);
		}
		for (int index = 0; index < m_faces.size(); ++index)
		{
			const auto& face = m_faces.at(index);
			bool selected = false;
			for (const auto& font : m_fonts)
				selected |= key(face.family, face.bold, face.italic) == key(font.family, font.bold, font.italic);
			m_face->setItemText(index, tr("%1 — %2").arg(faceLabel(face.family, face.bold, face.italic), selected ? tr("snapshot selected") : tr("reader fallback")));
			m_face->setItemData(index, QStringLiteral("<qt>%1</qt>").arg(m_face->itemText(index).toHtmlEscaped()), Qt::ToolTipRole);
		}
		if (!book.preserveTextAppearance)
			m_summary->setText(tr("Font embedding is off. Enable Preserve supported text appearance in Text & Styles. Stored snapshots, if any, are not exported while it is off."));
		else if (!extracted)
			m_summary->setText(tr("Resolve content and style-mapping errors in Preflight to list the included text faces. No fonts are added automatically."));
		else
		{
			int embedded = 0;
			for (const auto& face : m_faces)
				for (const auto& font : m_fonts)
					if (key(face.family, face.bold, face.italic) == key(font.family, font.bold, font.italic)) ++embedded;
			m_summary->setText(tr("%1 of %2 included text faces have selected snapshots; %3 have no embedded face. Missing faces use reader/installed-font fallback. This count does not verify glyph coverage or synthetic bold/italic.")
				.arg(embedded).arg(m_faces.size()).arg(m_faces.size() - embedded));
		}
		updateActions();
	}

	// The export controller supplies its already computed preflight findings.
	// Display/expansion never reads files or runs another coverage scan.
	void setFindings(const QVector<EpubExport::FontCoverageWarning>& warnings, const QString& assetError = {})
	{
		m_warnings = warnings;
		m_assetError = assetError;
		m_findingsCurrent = true;
		updateFindingsDisplay();
	}

	void clearFonts(bool notify = true)
	{
		m_fonts.clear();
		m_paths.clear();
		m_path->clear();
		m_confirm->setChecked(false);
		m_feedback->clear();
		rebuildSelected();
		if (notify && fontsChanged) fontsChanged();
	}

private:
	void invalidateFindings()
	{
		m_findingsCurrent = false;
		m_warnings.clear();
		m_assetError.clear();
		if (!m_publication.preserveTextAppearance || !m_extracted || m_fonts.isEmpty())
		{
			const QSignalBlocker blocker(m_checkToggle);
			m_checkToggle->setChecked(false);
		}
		updateFindingsDisplay();
	}
	void updateFindingsDisplay()
	{
		QString message;
		QStringList lines;
		if (!m_publication.preserveTextAppearance)
			message = tr("Inactive: enable Preserve supported text appearance to use font snapshots and checks.");
		else if (!m_extracted)
			message = tr("Not checked: resolve source content and style mappings in Preflight, then refresh.");
		else if (m_fonts.isEmpty())
			message = tr("No font snapshots selected. Reader fallback and appearance are not verified.");
		else if (!m_findingsCurrent)
			message = tr("Font choices or content changed. Refresh Preflight for current findings.");
		else
		{
			if (!m_assetError.isEmpty()) lines.append(tr("Error [font-assets] %1").arg(m_assetError));
			for (const auto& warning : m_warnings)
				lines.append(tr("Warning [%1] %2").arg(warning.code, warning.detail));
			message = lines.isEmpty()
				? tr("No font-specific findings in this bounded preflight. Reader appearance, fallback and shaping are not verified.")
				: tr("Errors: %1 · Warnings: %2. Warnings do not block export; resolve errors in Preflight.")
					.arg(m_assetError.isEmpty() ? 0 : 1).arg(m_warnings.size());
		}
		m_checkSummary->setText(message);
		const bool expanded = !lines.isEmpty() && m_checkToggle->isChecked();
		m_checkToggle->setText(expanded ? tr("Hide font check details") : tr("Show font check details"));
		m_checkToggle->setAccessibleName(m_checkToggle->text());
		m_checkToggle->setArrowType(expanded ? Qt::DownArrow : Qt::RightArrow);
		m_checkToggle->setVisible(!lines.isEmpty());
		m_checkDetails->setPlainText(lines.join(QStringLiteral("\n\n")));
		m_checkDetails->setVisible(expanded);
	}
	static QString key(const QString& family, bool bold, bool italic)
	{
		return family + QChar::Null + QString::number(bold) + QString::number(italic);
	}
	QString faceLabel(const QString& family, bool bold, bool italic) const
	{
		return tr("%1 — %2").arg(family, bold ? (italic ? tr("Bold Italic") : tr("Bold")) : (italic ? tr("Italic") : tr("Regular")));
	}
	QLabel* label(const char* name, QVBoxLayout* layout)
	{
		auto* value = new QLabel(this);
		value->setObjectName(QString::fromLatin1(name));
		value->setTextFormat(Qt::PlainText);
		value->setWordWrap(true);
		layout->addWidget(value);
		return value;
	}
	QPushButton* button(const QString& text, const char* name, QVBoxLayout* layout)
	{
		auto* value = new QPushButton(text, this);
		value->setObjectName(QString::fromLatin1(name));
		value->setAutoDefault(false);
		layout->addWidget(value, 0, Qt::AlignLeft);
		return value;
	}
	void updateActions()
	{
		const bool eligible = m_publication.preserveTextAppearance && m_face->currentIndex() >= 0;
		for (auto* input : QList<QWidget*> {m_face, m_path, m_browse, m_confirm}) input->setEnabled(eligible);
		m_add->setEnabled(eligible && !m_path->text().isEmpty() && m_confirm->isChecked());
		m_remove->setEnabled(m_selected->currentRow() >= 0);
		m_clear->setEnabled(!m_fonts.isEmpty());
	}
	void rebuildSelected()
	{
		invalidateFindings();
		m_selected->clear();
		for (const auto& font : m_fonts)
		{
			auto* row = new QListWidgetItem(tr("%1 — %2 bytes").arg(faceLabel(font.family, font.bold, font.italic)).arg(font.data.size()), m_selected);
			row->setToolTip(QStringLiteral("<qt>%1</qt>").arg(m_paths.value(key(font.family, font.bold, font.italic)).toHtmlEscaped()));
		}
		if (!m_fonts.isEmpty()) m_selected->setCurrentRow(m_fonts.size() - 1);
		updateActions();
	}
	void addFont()
	{
		const int index = m_face->currentIndex();
		if (!m_publication.preserveTextAppearance || index < 0 || index >= m_faces.size() || !m_confirm->isChecked())
			return;
		const auto face = m_faces.at(index);
		const QString path = m_path->text();
		const auto loaded = EpubExport::readFont(path, face.family, face.bold, face.italic, true);
		m_confirm->setChecked(false); // Confirmation never carries to another Add.
		if (!loaded.ready())
		{
			m_feedback->setText(loaded.detail);
			return;
		}
		auto candidate = m_publication;
		candidate.fonts = m_fonts;
		candidate.fonts.append(*loaded.font);
		const auto error = EpubExport::fontAssetsValidationError(candidate);
		if (!error.isEmpty())
		{
			m_feedback->setText(error);
			return;
		}
		m_fonts = candidate.fonts;
		m_paths.insert(key(face.family, face.bold, face.italic), path);
		m_path->clear();
		m_feedback->setText(tr("Snapshot added. Original full font bytes will be included in this export; no font has been installed or changed."));
		rebuildSelected();
		if (fontsChanged) fontsChanged();
	}
	EpubExport::Book m_publication;
	QVector<EpubExport::TextAppearance> m_faces;
	QVector<EpubExport::FontAsset> m_fonts;
	QMap<QString, QString> m_paths;
	QVector<EpubExport::FontCoverageWarning> m_warnings;
	QString m_assetError;
	bool m_extracted {false}, m_findingsCurrent {false};
	QComboBox* m_face;
	QLineEdit* m_path;
	QCheckBox* m_confirm;
	QListWidget* m_selected;
	QPushButton *m_browse, *m_add, *m_remove, *m_clear;
	QLabel *m_summary, *m_feedback;
	QLabel* m_checkSummary;
	EpubFontCheckDetails* m_checkDetails;
	QToolButton* m_checkToggle;
};

#endif
