#pragma once

#include <boost/function.hpp>
#include <boost/optional.hpp>
#include <boost/thread/mutex.hpp>
#include <boost/thread/future.hpp>

class QDialog;
class QLabel;
class QLineEdit;

class AuthLoginModal : public QObject
{
	Q_OBJECT
public:
	void runModal(QWidget* parent, bool* created);

private:
	QDialog* dialog;
	QLineEdit* nameEdit;
	QLineEdit* passwordEdit;
	QLabel* generalErrorMessage;
	bool* successful;

	void loginThread();
private Q_SLOTS:
	void loginButtonClicked();
};