/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef EPUBFIXEDPRESETPANEL_H
#define EPUBFIXEDPRESETPANEL_H

#include "epubfixedexportpresets.h"
#include "prefscontext.h"
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <functional>

// Explicit application-preference actions, separate from document/session state.
class EpubFixedPresetPanel final : public QWidget
{
public:
	using Preset=EpubFixedExportPresets::Preset;
	EpubFixedPresetPanel(PrefsContext* preferences,std::function<bool()> usable,std::function<Preset()> capture,
		std::function<void(const Preset&)> apply,QWidget* parent=nullptr) : QWidget(parent),m_preferences(preferences),m_usable(std::move(usable))
	{
		auto* form=new QFormLayout(this);form->setRowWrapPolicy(QFormLayout::WrapLongRows);form->setFieldGrowthPolicy(QFormLayout::AllNonFixedFieldsGrow);
		auto* hint=new QLabel(tr("Presets reuse only page progression, spread and orientation. Select, then Apply; selection alone changes nothing. Publication details, output paths, fonts, licence consent and substitution permission are never stored. Save and Delete explicitly change application preferences, even if you later cancel export. They are retained when application preferences are saved normally."),this);
		hint->setWordWrap(true);form->addRow(hint);
		m_choice=new QComboBox(this);m_choice->setObjectName("fxlPresetChoice");m_choice->setAccessibleName(tr("Saved fixed-layout EPUB preset"));form->addRow(tr("Saved preset"),m_choice);
		m_name=new QLineEdit(this);m_name->setObjectName("fxlPresetName");m_name->setMaxLength(80);form->addRow(tr("Preset name (up to 80 characters)"),m_name);
		m_apply=button("fxlApplyPreset",tr("Apply Preset"),form);m_save=button("fxlSavePreset",tr("Save Current Page Settings"),form);m_delete=button("fxlDeletePreset",tr("Delete Preset…"),form);
		m_status=new QLabel(this);m_status->setObjectName("fxlPresetStatus");m_status->setTextFormat(Qt::PlainText);m_status->setWordWrap(true);form->addRow(m_status);
		m_original=preferences?preferences->get("namedPresets"):QString();
		m_readable=preferences && EpubFixedExportPresets::decode(m_original,m_presets);refresh();
		if(!m_readable)m_status->setText(tr("Saved fixed-layout presets could not be read. They have not been changed; preset actions are disabled. Export remains available."));
		connect(m_choice,&QComboBox::currentIndexChanged,this,[this](){
			refreshActions();if(m_choice->currentIndex()>0){m_name->setText(m_choice->currentData().toString());m_status->setText(tr("Selected, not applied. Click Apply Preset to change page settings for this export."));}
		});
		connect(m_apply,&QPushButton::clicked,this,[this,apply](){
			if(!current() || !m_presets.contains(m_choice->currentData().toString()))return;
			apply(m_presets.value(m_choice->currentData().toString()));m_status->setText(tr("Page settings applied to this export only. Publication fields and font permissions are unchanged. Review Preflight before exporting."));
		});
		connect(m_save,&QPushButton::clicked,this,[this,capture](){
			if(!current())return;const auto name=m_name->text();
			if(!EpubExportPresets::validName(name)){m_status->setText(tr("Enter a nonempty name up to 80 characters without leading/trailing whitespace or control characters. Nothing was saved."));return;}
			if(m_presets.contains(name) && QMessageBox::question(this,tr("Replace Fixed-Layout Preset"),tr("Replace the saved page settings with this name?"),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes)return;
			if(!current())return;auto updated=m_presets;updated.insert(name,capture());
			if(!store(updated)){if(m_readable)m_status->setText(tr("Preset not saved: at most 32 valid named page presets are supported. Existing presets are unchanged."));return;}
			refresh(name);m_status->setText(tr("Page preset saved in application preferences. Cancelling export does not remove it. Publication fields and font permissions were not stored."));
		});
		connect(m_delete,&QPushButton::clicked,this,[this](){
			if(!current())return;const auto name=m_choice->currentData().toString();if(!m_presets.contains(name))return;
			if(QMessageBox::question(this,tr("Delete Fixed-Layout Preset"),tr("Delete this saved page preset? Current export settings are unchanged."),QMessageBox::Yes|QMessageBox::No,QMessageBox::No)!=QMessageBox::Yes || !current())return;
			auto updated=m_presets;updated.remove(name);if(!store(updated))return;
			refresh();m_status->setText(tr("Preset deleted. Current export settings and source document are unchanged."));
		});
	}
private:
	QPushButton* button(const char* name,const QString& text,QFormLayout* form){auto* b=new QPushButton(text,this);b->setObjectName(name);b->setAutoDefault(false);form->addRow(b);return b;}
	void refreshActions(){m_choice->setEnabled(m_readable);m_apply->setEnabled(m_readable&&m_choice->currentIndex()>0);m_delete->setEnabled(m_apply->isEnabled());m_save->setEnabled(m_readable);m_name->setEnabled(m_readable);}
	void refresh(const QString& name=QString()){
		QSignalBlocker blocker(m_choice);m_choice->clear();m_choice->addItem(tr("Select a saved preset"),QString());
		for(auto it=m_presets.cbegin();it!=m_presets.cend();++it)m_choice->addItem(it.key(),it.key());
		m_choice->setCurrentIndex(qMax(0,m_choice->findData(name)));m_name->setText(name);refreshActions();
	}
	bool current(){
		if(!m_readable || !m_usable || !m_usable())return false;
		if(m_preferences->get("namedPresets")!=m_original){m_readable=false;refreshActions();m_status->setText(tr("Presets changed outside this dialog. Reopen export before changing presets. Nothing was overwritten."));return false;}
		return true;
	}
	bool store(const EpubFixedExportPresets::Presets& values){const auto json=EpubFixedExportPresets::encode(values);if(json.isEmpty())return false;m_preferences->set("namedPresets",json);m_original=json;m_presets=values;return true;}
	PrefsContext* m_preferences;std::function<bool()> m_usable;QString m_original;bool m_readable {false};
	EpubFixedExportPresets::Presets m_presets;QComboBox* m_choice;QLineEdit* m_name;QPushButton *m_apply,*m_save,*m_delete;QLabel* m_status;
};
#endif
