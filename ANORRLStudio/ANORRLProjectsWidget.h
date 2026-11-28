#pragma once

#ifndef QT_NO_KEYWORDS
#define QT_NO_KEYWORDS
#endif

#include <QTreeWidget>
#include "ANORRLBasicDoc.h"
#include "ui_Projects.h"

class ANORRLProjectsWidget : public QWidget, public Ui::ProjectsWnd, public ANORRLBasicDoc
{
	Q_OBJECT
public:

	ANORRLProjectsWidget(QWidget* parent);

	bool open(ANORRLMainWindow* pMainWindow, const QString& fileName = "");

	IANORRLDoc::ARLCloseRequest requestClose() { return IANORRLDoc::NO_SAVE_NEEDED; }

	IANORRLDoc::ARLDocType docType() { return IANORRLDoc::PROJECTS; }

	QString fileName() const { return ""; }
	QString displayName() const { return m_displayName; }
	QString keyName() const { return "ANORRLProjects"; }


	bool save() { return false; }
	bool saveAs(const QString&) { return false; }

	QString saveFileFilters() { return ""; }

	QWidget* getViewer() { return this; }

	bool isModified() { return false; }

	void activate();
	void deActivate();

	bool actionState(const QString& actionID, bool& enableState, bool& checkedState);

	bool handlePluginAction(void*, void*) { return false; }

	void handleScriptCommand(const QString&) { return; }

	bool supportsZeroPlaneGrid() { return false; }

private:
	virtual bool doClose();
	QString m_displayName;
};