#include "serverwindow.h"

#include <QApplication>
#include <QFont>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ChatServer"));
    app.setOrganizationName(QStringLiteral("DGUT-Qt"));

    ServerWindow window;
    window.show();

    // 支持命令行 --listen 端口：便于用脚本拉起服务器做并发测试
    const QStringList args = app.arguments();
    const int index = args.indexOf(QStringLiteral("--listen"));
    if (index >= 0 && index + 1 < args.size()) {
        bool ok = false;
        const int port = args.at(index + 1).toInt(&ok);
        if (ok)
            window.startListening(static_cast<quint16>(port));
    }

    return app.exec();
}