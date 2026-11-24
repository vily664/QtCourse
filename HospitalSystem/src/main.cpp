#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QStringList>

#include "common.h"
#include "databasemanager.h"
#include "logindialog.h"
#include "mainwindow.h"
#include "uihelpers.h"

int main(int argc, char *argv[])
{
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
#endif
    QApplication app(argc, argv);
    QApplication::setApplicationName(AppInfo::appTitle());
    QApplication::setOrganizationName(QStringLiteral("DGUT"));
    UiHelpers::applyApplicationStyle(app);

    // 数据库默认放在可执行文件同级目录，可用 --db <路径> 指定其它位置
    QString dbPath = QDir(QCoreApplication::applicationDirPath())
                         .filePath(QStringLiteral("hospital.db"));
    const QStringList arguments = app.arguments();
    for (int i = 1; i < arguments.size(); ++i) {
        const QString arg = arguments.at(i);
        if (arg == QStringLiteral("--db") && i + 1 < arguments.size()) {
            dbPath = arguments.at(++i);
        } else if (arg.startsWith(QStringLiteral("--db="))) {
            dbPath = arg.mid(5);
        }
    }

    if (!DatabaseManager::instance().open(dbPath)) {
        UiHelpers::showDatabaseError(nullptr, dbPath, DatabaseManager::instance().lastError());
        return 1;
    }

    LoginDialog login;
    if (login.exec() != QDialog::Accepted) {
        DatabaseManager::instance().close();
        return 0;
    }

    MainWindow window(login.userId(), login.fullName(), login.userName());
    window.show();

    const int result = app.exec();
    DatabaseManager::instance().logOperation(login.userId(), QStringLiteral("退出系统"));
    DatabaseManager::instance().close();
    return result;
}
