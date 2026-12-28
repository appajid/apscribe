/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/

#include "epubreadingorderdialog.h"

#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>
#include <algorithm>
#include <limits>
#include <tuple>

EpubReadingOrderDialog::EpubReadingOrderDialog(const QVector<EpubStoryEntry>& stories, QWidget* parent, bool groupMode) :
	QDialog(parent),
	m_stories(stories)
{
	setWindowTitle(groupMode ? tr("Anchored Group EPUB Order") : tr("EPUB Content and Reading Order"));
	resize(640, 520);
	auto* layout = new QVBoxLayout(this);
	auto* introduction = new QLabel(groupMode
		? tr("Arrange the members of this anchored group in EPUB reading order. All listed content stays included. This order is local to the group, at its text anchor; native grouping and print layout are unchanged.")
		: tr("Check content to include in EPUB and arrange it in reading order. Uncheck print-only artwork or whole stories to omit them from EPUB without changing print visibility."), this);
	introduction->setWordWrap(true);
	layout->addWidget(introduction);

	bool completeSavedOrder = !m_stories.isEmpty();
	int rankedCount = 0;
	for (const auto& story : m_stories)
		rankedCount += story.included && story.rankable;
	QVector<int> byRank(rankedCount, -1);
	const bool naturalDefault = std::all_of(m_stories.cbegin(), m_stories.cend(), [](const auto& item) { return item.savedRank == -1; });
	for (int index = 0; index < m_stories.size(); ++index)
	{
		if (!m_stories.at(index).included || !m_stories.at(index).rankable)
			continue;
		const int rank = m_stories.at(index).savedRank;
		if (rank < 1 || rank > rankedCount || byRank.at(rank - 1) != -1)
		{
			completeSavedOrder = false;
			break;
		}
		byRank[rank - 1] = index;
	}
	if (!completeSavedOrder)
	{
		auto* warning = new QLabel(naturalDefault
			? groupMode ? tr("Natural member order is top-to-bottom/left-to-right. Review columns and RTL content. Save a custom member order, or use natural order without saved ranks.")
				: tr("Natural page order is the default. Linked stories stay continuous and anchored content follows the text. Save only if you want to store a custom order.")
			: tr("Saved ranks are incomplete. This list starts in document item order, which may not be the reading order. Review it before assigning."), this);
		warning->setWordWrap(true);
		layout->addWidget(warning);
	}

	m_list = new QListWidget(this);
	m_list->setSelectionMode(QAbstractItemView::SingleSelection);
	QVector<int> displayOrder = byRank;
	if (!completeSavedOrder)
		displayOrder.clear();
	for (int index = 0; index < m_stories.size(); ++index)
		if (!completeSavedOrder || !m_stories.at(index).included || !m_stories.at(index).rankable)
			displayOrder.append(index);
	const auto naturalLess = [this, groupMode](int a, int b) {
		const auto& first = m_stories.at(a);
		const auto& second = m_stories.at(b);
		return std::make_tuple(groupMode ? 0 : first.page < 0 ? std::numeric_limits<int>::max() : first.page, first.y, first.x) <
			std::make_tuple(groupMode ? 0 : second.page < 0 ? std::numeric_limits<int>::max() : second.page, second.y, second.x);
	};
	if (naturalDefault)
		std::stable_sort(displayOrder.begin(), displayOrder.end(), naturalLess);
	for (int rowIndex = 0; rowIndex < m_stories.size(); ++rowIndex)
	{
		const int index = displayOrder.at(rowIndex);
		const EpubStoryEntry& story = m_stories.at(index);
		const QString location = groupMode ? tr("Group member") : story.page >= 0
			? tr("Page %1").arg(story.page + 1) : tr("Pasteboard");
		QString label = tr("%1 — %2 — %3").arg(location,
			story.isTable ? tr("Table") : story.isArtwork ? tr("Artwork") : !story.rankable ? tr("Other artwork") : story.isImage ? tr("Image") : tr("Text story"), story.name);
		if (!story.preview.isEmpty())
			label += tr(" — %1").arg(story.preview);
		auto* row = new QListWidgetItem(label, m_list);
		row->setData(Qt::UserRole, index);
		row->setFlags(groupMode ? row->flags() & ~Qt::ItemIsUserCheckable : row->flags() | Qt::ItemIsUserCheckable);
		row->setCheckState(story.included ? Qt::Checked : Qt::Unchecked);
		row->setToolTip(groupMode ? tr("This member remains included. Move it to change its group-local EPUB order, not its native page position.")
			: tr("Checked: include in EPUB. Unchecked: exclude from EPUB only. Text stories include all linked frames and anchored objects. Unsupported included artwork still blocks export."));
	}
	layout->addWidget(m_list);
	m_summary = new QLabel(this);
	m_summary->setObjectName(QStringLiteral("epubPublicationSummary"));
	m_summary->setWordWrap(true);
	layout->addWidget(m_summary);

	auto* moveLayout = new QHBoxLayout;
	m_moveUp = new QPushButton(tr("Move Up"), this);
	m_moveDown = new QPushButton(tr("Move Down"), this);
	m_moveUp->setObjectName(QStringLiteral("epubMoveUp"));
	m_moveDown->setObjectName(QStringLiteral("epubMoveDown"));
	m_list->setObjectName(QStringLiteral("epubStoryList"));
	moveLayout->addWidget(m_moveUp);
	moveLayout->addWidget(m_moveDown);
	auto* byPage = new QPushButton(groupMode ? tr("Propose Member Order") : tr("Propose Page Order"), this);
	byPage->setObjectName(QStringLiteral("epubOrderByPage"));
	byPage->setToolTip(groupMode ? tr("Arrange group members top-to-bottom and left-to-right, ignoring source page ownership. Review columns and reading direction before saving.")
		: tr("Arrange whole stories and independent objects by their first page, then top-to-bottom and left-to-right. Pasteboard objects come last. Review columns and reading direction before saving. Anchored content stays inside its story."));
	moveLayout->addWidget(byPage);
	moveLayout->addStretch();
	layout->addLayout(moveLayout);
	auto* undoHint = new QLabel(tr("Save stores inclusion and order together as one undoable document edit. Cancel changes nothing. Saving unchanged choices makes no document change."), this);
	undoHint->setWordWrap(true);
	layout->addWidget(undoHint);

	auto* limitation = new QLabel(groupMode
		? tr("The group needs its own body paragraph. Members become a content sequence, not a screenshot. Group overlap, coordinates and effects are not recreated; unsupported members block export. No caption role is inferred from nearby text.")
		: tr("Whole stories and independent page objects are listed, including grouped children. Anchored content follows its story, not a separate checkbox or rank. Group-level and partial-story exclusions are not supported. Included unsupported content still blocks export. Missing image descriptions use linked filenames when available."), this);
	limitation->setWordWrap(true);
	layout->addWidget(limitation);
	auto* buttons = new QDialogButtonBox(this);
	auto* assign = buttons->addButton(groupMode ? tr("Save Member Order") : tr("Save Content and Order"), QDialogButtonBox::AcceptRole);
	if (groupMode)
	{
		auto* natural = buttons->addButton(tr("Use Natural Order"), QDialogButtonBox::ResetRole);
		natural->setObjectName(QStringLiteral("epubGroupNaturalOrder"));
		connect(natural, &QPushButton::clicked, this, [this] { m_useNaturalGroupOrder = true; accept(); });
	}
	buttons->addButton(QDialogButtonBox::Cancel);
	assign->setEnabled(!m_stories.isEmpty());
	layout->addWidget(buttons);

	connect(m_moveUp, &QPushButton::clicked, this, [this]() { moveCurrent(-1); });
	connect(m_moveDown, &QPushButton::clicked, this, [this]() { moveCurrent(1); });
	connect(byPage, &QPushButton::clicked, this, [this, naturalLess]() {
		QVector<QListWidgetItem*> rows;
		while (m_list->count())
			rows.append(m_list->takeItem(0));
		std::stable_sort(rows.begin(), rows.end(), [naturalLess](const auto* a, const auto* b) {
			return naturalLess(a->data(Qt::UserRole).toInt(), b->data(Qt::UserRole).toInt());
		});
		for (auto* row : rows)
			m_list->addItem(row);
		m_list->setCurrentRow(rows.isEmpty() ? -1 : 0);
		updateButtons();
	});
	connect(m_list, &QListWidget::currentRowChanged, this, [this](int) { updateButtons(); });
	connect(m_list, &QListWidget::itemChanged, this, [this](QListWidgetItem*) { updateButtons(); });
	connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
	connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
	if (!m_stories.isEmpty())
		m_list->setCurrentRow(0);
	updateButtons();
}

QVector<int> EpubReadingOrderDialog::orderedIndices() const
{
	QVector<int> indices;
	for (int row = 0; row < m_list->count(); ++row)
		if (m_list->item(row)->checkState() == Qt::Checked)
			indices.append(m_list->item(row)->data(Qt::UserRole).toInt());
	return indices;
}

QVector<int> EpubReadingOrderDialog::excludedIndices() const
{
	QVector<int> indices;
	for (int row = 0; row < m_list->count(); ++row)
		if (m_list->item(row)->checkState() != Qt::Checked)
			indices.append(m_list->item(row)->data(Qt::UserRole).toInt());
	return indices;
}

void EpubReadingOrderDialog::moveCurrent(int offset)
{
	const int from = m_list->currentRow();
	const int to = from + offset;
	if (from < 0 || to < 0 || to >= m_list->count())
		return;
	QListWidgetItem* item = m_list->takeItem(from);
	m_list->insertItem(to, item);
	m_list->setCurrentRow(to);
	updateButtons();
}

void EpubReadingOrderDialog::updateButtons()
{
	const int row = m_list->currentRow();
	m_moveUp->setEnabled(row > 0);
	m_moveDown->setEnabled(row >= 0 && row < m_list->count() - 1);
	const int included = orderedIndices().size();
	m_summary->setText(included == 0
		? tr("All %1 objects excluded. EPUB export will remain blocked until content is included.").arg(m_list->count())
		: tr("%1 included, %2 excluded from EPUB. Review exclusion warnings in preflight before exporting.").arg(included).arg(m_list->count() - included));
}
