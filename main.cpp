#include "MainWindow.h"
#include "AuthService.h"
#include "LoginDialog.h"
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <memory>

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);

    QDir appDir(QCoreApplication::applicationDirPath());
    auto authService = std::make_shared<AuthService>(
        appDir.filePath("sportsEq_users.txt").toStdString()
    );

    LoginDialog loginDlg(*authService);
    if (loginDlg.exec() != QDialog::Accepted || !authService->isAuthenticated()) {
        return 0;
    }
    //wererwerrwe
    MainWindow w(authService);
    w.show();
    return app.exec();
}