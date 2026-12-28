/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef EPUBFIXEDORDERDIALOG_H
#define EPUBFIXEDORDERDIALOG_H
#include <QCoreApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

class EpubFixedOrderDialog final : public QDialog
{
	Q_DECLARE_TR_FUNCTIONS(EpubFixedOrderDialog)
public:
	EpubFixedOrderDialog(const QStringList& labels,const QString& detail,bool editable,bool custom,QWidget* parent=nullptr,bool group=false,bool stories=false) : QDialog(parent)
	{
		setObjectName(group?"epubFixedGroupOrderDialog":"epubFixedOrderDialog");setWindowTitle(group?tr("Fixed-Layout Group Reading Order"):tr("Fixed-Layout Page Reading Order"));resize(660,520);auto* layout=new QVBoxLayout(this);
		auto* hint=new QLabel(group?tr("Reorder immediate group members without moving or re-stacking them. Nested groups and tables stay whole; linked frames stay together in source flow. Choose a nested group in Group Contents to edit its own members. Master group order belongs only to the selected physical page; normal group order follows the source group. Save is an undoable document edit, independent of page and reflowable order. Cancelling export does not undo an explicit Save."):tr("Reorder whole page objects and page-local linked-story units for fixed-layout EPUB, without moving or re-stacking them. Linked frames stay together in source flow order. Master ranks belong only to this physical page, not every page using the master. Use Group Contents to edit a group's internal order; tables and anchors stay whole here. Save is an undoable document edit, independent of reflowable order. Cancelling export later does not undo this explicit Save."),this);hint->setWordWrap(true);layout->addWidget(hint);
		auto* status=new QLabel(detail,this);status->setObjectName("fxlOrderDetail");status->setTextFormat(Qt::PlainText);status->setWordWrap(true);layout->addWidget(status);
		if(stories){setObjectName("epubFixedStoryOrderDialog");setWindowTitle(tr("Fixed-Layout Cross-Group Story Order"));hint->setText(tr("Reorder connected story contexts on this physical page without changing their paint. Linked frames, their anchor hosts and table owners move together. Each story reads once in source flow at its first logical reference; before/after host text is preserved. This explicit order overrides page/structural-group order only, retaining saved metadata and anchored-group internals. Save is an undoable document edit and survives cancelling export. Cross-page anchors follow their laid-out host frame. Refresh layout if preflight reports a stale or ambiguous placement."));}
		m_list=new QListWidget(this);m_list->setObjectName("fxlOrderList");m_list->setAccessibleName(tr("Page objects in fixed-layout reading order"));
		for(int i=0;i<labels.size();++i){auto* row=new QListWidgetItem(labels[i],m_list);row->setData(Qt::UserRole,i);row->setFlags(row->flags()&~Qt::ItemIsUserCheckable);row->setToolTip(tr("This whole object stays included. Only its EPUB reading position changes."));}layout->addWidget(m_list);m_list->setEnabled(editable);
		auto* up=new QPushButton(tr("Move Up"),this);up->setObjectName("fxlOrderUp");up->setAutoDefault(false);auto* down=new QPushButton(tr("Move Down"),this);down->setObjectName("fxlOrderDown");down->setAutoDefault(false);layout->addWidget(up);layout->addWidget(down);
		const auto update=[this,up,down,editable](){up->setEnabled(editable&&m_list->currentRow()>0);down->setEnabled(editable&&m_list->currentRow()>=0&&m_list->currentRow()+1<m_list->count());};
		connect(up,&QPushButton::clicked,this,[this,update](){move(-1);update();});connect(down,&QPushButton::clicked,this,[this,update](){move(1);update();});connect(m_list,&QListWidget::currentRowChanged,this,[update](){update();});m_list->setCurrentRow(labels.isEmpty()?-1:0);update();
		auto* buttons=new QDialogButtonBox(QDialogButtonBox::Save|QDialogButtonBox::Cancel,this);auto* save=buttons->button(QDialogButtonBox::Save);save->setObjectName("fxlOrderSave");save->setText(tr("Save Page Order"));save->setEnabled(editable);
		if(group){m_list->setAccessibleName(tr("Group member units in fixed-layout reading order"));save->setText(tr("Save Group Order"));}
		if(stories){m_list->setAccessibleName(tr("Cross-group story units in fixed-layout reading order"));save->setText(tr("Save Story Order"));}
		auto* reset=buttons->addButton(tr("Use Default Order"),QDialogButtonBox::ResetRole);reset->setObjectName("fxlOrderDefault");reset->setEnabled(custom);reset->setToolTip(tr("Remove only fixed-layout ranks on this page. Existing reflowable EPUB ranks are unchanged. Complete existing EPUB ranks, or otherwise top-to-bottom/left-to-right page order, become the default again."));
		if(group)reset->setToolTip(tr("Clear only this group's fixed-layout order (only this physical page for a master). Native member order and linked-story flow become the default; member identities and other group/page/reflowable orders are preserved."));
		if(stories)reset->setToolTip(tr("Clear only this physical page's cross-group story override. Saved page/group/reflowable orders and source object identities are preserved; stale underlying orders may need review."));
		connect(reset,&QPushButton::clicked,this,[this](){done(2);});connect(buttons,&QDialogButtonBox::accepted,this,&QDialog::accept);connect(buttons,&QDialogButtonBox::rejected,this,&QDialog::reject);layout->addWidget(buttons);
	}
	QVector<int> orderedIndices() const {QVector<int> out;for(int i=0;i<m_list->count();++i)out.append(m_list->item(i)->data(Qt::UserRole).toInt());return out;}
private:
	void move(int offset){const int row=m_list->currentRow(),target=row+offset;if(row<0||target<0||target>=m_list->count())return;auto* item=m_list->takeItem(row);m_list->insertItem(target,item);m_list->setCurrentRow(target);}
	QListWidget* m_list;
};
#endif
