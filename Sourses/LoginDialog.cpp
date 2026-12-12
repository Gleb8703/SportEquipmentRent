#include "LoginDialog.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFormLayout>
#include <QFrame>
#include <QStyle>
#include <QPalette>

LoginDialog::LoginDialog(AuthService& service, QWidget* parent)
    : QDialog(parent), authService(service) {
    setWindowTitle("Вход в систему — Прокат инвентаря");
    setModal(true);
    resize(430, 290);
    setMinimumWidth(400);

    setStyleSheet(R"(
        QDialog {
            background-color: #f4f6f9;
        }
        QFrame#loginCard {
            background-color: #ffffff;
            border: 1px solid #dbe2ea;
            border-radius: 8px;
        }
        QLabel {
            font-size: 13px;
            color: #1e293b;
        }
        QLineEdit {
            background-color: #ffffff;
            color: #0f172a;
            selection-background-color: #2563eb;
            selection-color: #ffffff;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 7px 10px;
            font-size: 13px;
        }
        QLineEdit:focus {
            border-color: #2563eb;
        }
        QLineEdit[invalid="true"] {
            border: 1px solid #dc2626;
            background-color: #fef2f2;
        }
        #errorLabel {
            color: #dc2626;
            font-size: 12px;
            font-weight: 600;
        }
        #hintLabel {
            color: #64748b;
            font-size: 12px;
        }
        QPushButton#primaryBtn {
            background-color: #2563eb;
            color: #ffffff;
            border: none;
            border-radius: 6px;
            padding: 8px 16px;
            font-weight: 600;
        }
        QPushButton#primaryBtn:hover {
            background-color: #1d4ed8;
        }
        QPushButton#secondaryBtn {
            background-color: #f8fafc;
            color: #1e293b;
            border: 1px solid #cbd5e1;
            border-radius: 6px;
            padding: 8px 14px;
            font-weight: 600;
        }
        QPushButton#secondaryBtn:hover {
            background-color: #e2e8f0;
        }
    )");

    QVBoxLayout* outer = new QVBoxLayout(this);
    outer->setContentsMargins(16, 16, 16, 16);

    QFrame* card = new QFrame(this);
    card->setObjectName("loginCard");
    QVBoxLayout* lay = new QVBoxLayout(card);
    lay->setContentsMargins(18, 18, 18, 18);
    lay->setSpacing(12);

    QLabel* title = new QLabel("Авторизация сотрудника", card);
    title->setStyleSheet("font-size: 16px; font-weight: 700; color: #0f172a;");
    lay->addWidget(title);

    QFormLayout* form = new QFormLayout();
    form->setSpacing(10);

    loginEdit = new QLineEdit(card);
    loginEdit->setPlaceholderText("Логин (admin, manager, employee)");

    passwordEdit = new QLineEdit(card);
    passwordEdit->setPlaceholderText("Пароль");
    passwordEdit->setEchoMode(QLineEdit::Password);

    form->addRow("Логин:", loginEdit);
    form->addRow("Пароль:", passwordEdit);
    lay->addLayout(form);

    errorLabel = new QLabel(card);
    errorLabel->setObjectName("errorLabel");
    errorLabel->setWordWrap(true);
    errorLabel->hide();
    lay->addWidget(errorLabel);

    QLabel* hint = new QLabel("Демо-аккаунты: admin / admin, manager / manager, employee / employee", card);
    hint->setObjectName("hintLabel");
    hint->setWordWrap(true);
    lay->addWidget(hint);

    QHBoxLayout* btnLay = new QHBoxLayout();
    btnLay->addStretch();

    QPushButton* cancelBtn = new QPushButton("Выход", card);
    cancelBtn->setObjectName("secondaryBtn");

    loginBtn = new QPushButton("Войти", card);
    loginBtn->setObjectName("primaryBtn");
    loginBtn->setDefault(true);

    btnLay->addWidget(cancelBtn);
    btnLay->addWidget(loginBtn);
    lay->addLayout(btnLay);

    outer->addWidget(card);

    auto clearErr = [this]() {
        errorLabel->hide();
        for (QLineEdit* ed : {loginEdit, passwordEdit}) {
            if (ed->property("invalid").toBool()) {
                ed->setProperty("invalid", false);
                ed->style()->unpolish(ed);
                ed->style()->polish(ed);
            }
        }
    };

    connect(loginEdit, &QLineEdit::textChanged, this, clearErr);
    connect(passwordEdit, &QLineEdit::textChanged, this, clearErr);
    connect(loginBtn, &QPushButton::clicked, this, &LoginDialog::onSubmit);
    connect(passwordEdit, &QLineEdit::returnPressed, this, &LoginDialog::onSubmit);
    connect(cancelBtn, &QPushButton::clicked, this, &QDialog::reject);
}

void LoginDialog::onSubmit() {
    QString u = loginEdit->text().trimmed();
    QString p = passwordEdit->text();

    if (u.isEmpty()) {
        loginEdit->setProperty("invalid", true);
        loginEdit->style()->unpolish(loginEdit);
        loginEdit->style()->polish(loginEdit);
        errorLabel->setText("Введите логин.");
        errorLabel->show();
        loginEdit->setFocus();
        return;
    }

    if (p.isEmpty()) {
        passwordEdit->setProperty("invalid", true);
        passwordEdit->style()->unpolish(passwordEdit);
        passwordEdit->style()->polish(passwordEdit);
        errorLabel->setText("Введите пароль.");
        errorLabel->show();
        passwordEdit->setFocus();
        return;
    }

    if (!authService.login(u.toStdString(), p.toStdString())) {
        errorLabel->setText("Неверный логин или пароль.");
        errorLabel->show();
        passwordEdit->clear();
        passwordEdit->setFocus();
        return;
    }

    accept();
}