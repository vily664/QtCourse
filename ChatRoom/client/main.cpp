#include "clientwindow.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ChatClient"));
    app.setOrganizationName(QStringLiteral("DGUT-Qt"));

    // 支持 --nick 昵称 快速指定昵称，方便同时开多个客户端窗口演示
    QString nick;
    const QStringList args = app.arguments();
    const int index = args.indexOf(QStringLiteral("--nick"));
    if (index >= 0 && index + 1 < args.size())
        nick = args.at(index + 1);

    ClientWindow window(nick);
    window.show();
    return app.exec();
}