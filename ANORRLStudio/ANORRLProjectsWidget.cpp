#include "stdafx.h"
#include "ANORRLProjectsWidget.h"
#include "UpdateUIManager.h"

ANORRLProjectsWidget::ANORRLProjectsWidget(QWidget* parent) : QWidget(parent) {
	
}

bool ANORRLProjectsWidget::doClose()
{
	deActivate();
	return true;
}

void ANORRLProjectsWidget::activate()
{
	if (m_bActive)
		return;

	//update toobars
	UpdateUIManager::Instance().updateToolBars();

	m_bActive = true;
}


void ANORRLProjectsWidget::deActivate()
{
	if (!m_bActive)
		return;

	m_bActive = false;
}

bool ANORRLProjectsWidget::actionState(const QString& actionID, bool& enableState, bool& checkedState)
{
	static QString webActiveActions("fileCloseAction");
	if (webActiveActions.contains(actionID))
	{
		enableState = true;
	}
	else if (UpdateUIManager::Instance().getDockActionNames().contains(actionID))
	{
		enableState = true;
		checkedState = UpdateUIManager::Instance().getAction(actionID)->isChecked();
		return true;
	}
	else
	{
		enableState = false;
		checkedState = false;
	}

	return true;
}

bool ANORRLProjectsWidget::open(ANORRLMainWindow* pMainWindow, const QString&)
{
	bool success = true;
	setupUi(this);

	return success;
}