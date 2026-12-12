#ifndef LOGINDIALOG_H
#define LOGINDIALOG_H

#include <QDialog>
#include <QLineEdit>
#include <QLabel>
#include <QPushButton>
#include "AuthService.h"

class LoginDialog : public QDialog {
    Q_OBJECT

public:
    explicit LoginDialog(AuthService& authService, QWidget* parent = nullptr);

private slots:
    void onSubmit();

private:
    AuthService& authService;
    QLineEdit* loginEdit;
    QLineEdit* passwordEdit;
    QLabel* errorLabel;
    QPushButton* loginBtn;
};

#endif // LOGINDIALOG_H