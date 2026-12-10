/**
 * ANORRLAuthModal.h
 * Copyright (c) 2026 kuro_remover. All Rights Reserved.
 */

#include "stdafx.h"
#include "ANORRLAuthModal.h"

#include <QGridLayout>
#include <QLabel>
#include <QDialog>
#include <QPushButton>
#include <QLineEdit>

#include "ANORRLSettings.h"
#include "AuthenticationHelper.h"
#include "UpdateUIManager.h"

#include "util/HttpAsync.h"
#include "v8xml/WebParser.h"

using namespace ARL;

void AuthLoginModal::runModal(QWidget* parent, bool* successful)
{
	this->successful = successful;
	*this->successful = false;
	dialog = new QDialog(parent);
	QGridLayout* layout = new QGridLayout();
	QGridLayout* inputLayout = new QGridLayout();

	// Name
	QLabel* nameLabel = new QLabel("Name:", dialog);
	inputLayout->addWidget(nameLabel, 0, 0, Qt::AlignRight);
	nameEdit = new QLineEdit(dialog);
	nameEdit->setMaxLength(20);
	nameEdit->setFixedWidth(250);
	inputLayout->addWidget(nameEdit, 0, 1, Qt::AlignLeft);
	
	// Password
	QLabel* passwordLabel = new QLabel("Password:", dialog);
	inputLayout->addWidget(passwordLabel, 3, 0, Qt::AlignRight);
	passwordEdit = new QLineEdit(dialog);
	passwordEdit->setFixedWidth(250);
	passwordEdit->setEchoMode(QLineEdit::Password);
	inputLayout->addWidget(passwordEdit, 3, 1, Qt::AlignLeft);

	layout->addLayout(inputLayout, 0, 0, 1, 2);

	// General error message
	generalErrorMessage = new QLabel(" ", dialog);
	generalErrorMessage->setStyleSheet("color: #d86868");
	layout->addWidget(generalErrorMessage, 1, 0, 1, 2, Qt::AlignCenter);

	QPushButton* loginButton = new QPushButton("Login", dialog);
	connect(loginButton, SIGNAL(clicked()), this, SLOT(loginButtonClicked()));
	layout->addWidget(loginButton, 2, 0);

	QPushButton* cancelButton = new QPushButton("Cancel", dialog);
	connect(cancelButton, SIGNAL(clicked()), dialog, SLOT(reject()));
	layout->addWidget(cancelButton, 2, 1);
	
	dialog->setMinimumSize(340, 122);
	dialog->setMaximumSize(340, 122);
	dialog->setFixedSize(340, 122);
	dialog->setLayout(layout);
	dialog->exec();
}

void AuthLoginModal::loginThread()
{
	*successful = false;
	QString errorMessage;
	QString name = nameEdit->text();
	QString password = passwordEdit->text();
	std::string loginUrl = ARL::format("%s/login/v1", GetBaseURL().c_str());
	std::string postData = ARL::format("{\"username\":\"%s\", \"password\":\"%s\"}", Http::urlEncode(name.toStdString()).c_str(), Http::urlEncode(password.toStdString()).c_str());
	
	boost::replace_all(loginUrl, "http:", "https:");
	
	Http http(loginUrl);
	std::istringstream propertiesStream(postData);
	std::string postResponse;
	try
	{
		http.post(propertiesStream, Http::kContentTypeApplicationJson, false, postResponse);
	}
	catch (const ARL::base_exception& e)
	{
		errorMessage = QString::fromStdString(format("Failed to request login: %s", e.what()));
		*successful = false;
	}

	bool success = false;
	shared_ptr<const ARL::Reflection::ValueTable> v(new ARL::Reflection::ValueTable);
	ARL::WebParser::parseJSONTable(postResponse, v);
	success = v->at("success").cast<bool>();
			
	if (!success) {
		std::string error = v->at("message").cast<std::string>();
		errorMessage = QString::fromStdString(ARL::format("Failed to login because: %s", error.c_str()));
	}
	else {
		std::string ticket = v->at("ticket").cast<std::string>();
		AuthenticationHelper::Instance().authenticateUserAsync(ANORRLSettings::getBaseURL() + "/Login/Negotiate.ashx", QString::fromStdString(ticket));
	}
	
	*successful = success;

	generalErrorMessage->setText(errorMessage);
}

void AuthLoginModal::loginButtonClicked()
{
	UpdateUIManager::Instance().waitForLongProcess("Attempting to login...", boost::bind(&AuthLoginModal::loginThread, this));

	if (*successful)
		dialog->accept();
}
