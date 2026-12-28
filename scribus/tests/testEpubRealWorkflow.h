/*
For general Scribus (>=1.3.2) copyright and licensing information please refer
to the COPYING file provided with the program.
*/
#ifndef TESTEPUBREALWORKFLOW_H
#define TESTEPUBREALWORKFLOW_H
#include <QObject>
class TestEpubRealWorkflow : public QObject
{
	Q_OBJECT
private slots:
	void fixedSmallCaps_data();
	void fixedSmallCaps();
	void fixedSmallCapGuards_data();
	void fixedSmallCapGuards();
	void fixedAllCaps_data();
	void fixedAllCaps();
	void fixedAllCapGuards_data();
	void fixedAllCapGuards();
	void workflow_data();
	void workflow();
	void fixedFontIdentity_data();
	void fixedFontIdentity();
	void fixedFontIdentityGuards_data();
	void fixedFontIdentityGuards();
	void fixedFontFeatures_data();
	void fixedFontFeatures();
	void fixedFontFeatureGuards_data();
	void fixedFontFeatureGuards();
	void fixedTabs_data();
	void fixedTabs();
	void fixedLineSpacing_data();
	void fixedLineSpacing();
	void fixedTabGuards_data();
	void fixedTabGuards();
	void fixedDropCaps_data();
	void fixedDropCaps();
	void fixedDropCapGuards_data();
	void fixedDropCapGuards();
private:
	void fixedCaps_data(bool small);
	void fixedCaps(bool small);
	void fixedCapGuards_data(bool small);
	void fixedCapGuards(bool small);
};
#endif
