/*
 * 实验演示脚本：
 *   在一个进程里同时创建 1 个服务器窗口和 3 个客户端窗口，全部走真实的
 *   TCP 回环连接，按既定剧本演出“三个客户端上线 -> 广播 -> 私聊 -> 正常退出
 *   -> 异常掉线 -> 服务器停止 -> 重新连接”的全过程，并在每个阶段抓图。
 *
 * 这样抓到的截图就是程序真实运行的结果，而不是画的示意图。
 */

#include "chatclient.h"
#include "clientwindow.h"
#include "serverwindow.h"

#include <QApplication>
#include <QDir>
#include <QElapsedTimer>
#include <QFont>
#include <QImage>
#include <QList>
#include <QPainter>
#include <QPixmap>
#include <QTextStream>
#include <QThread>

namespace {

QString g_outDir;

void wait(int ms)
{
    QElapsedTimer timer;
    timer.start();
    while (timer.elapsed() < ms) {
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
        QThread::msleep(5);
    }
}

void saveWidget(QWidget *widget, const QString &fileName)
{
    const QPixmap pixmap = widget->grab();
    const QString path = QDir(g_outDir).absoluteFilePath(fileName);
    pixmap.save(path, "PNG");
    QTextStream(stdout) << "saved: " << path << "\n";
}

// 把多张窗口截图横向拼成一张，并在上方标注说明文字
void saveComposite(const QList<QPair<QString, QPixmap>> &parts, const QString &fileName)
{
    if (parts.isEmpty())
        return;

    const int gap = 16;
    const int titleHeight = 34;
    int width = gap;
    int height = 0;
    for (const auto &part : parts) {
        width += part.second.width() + gap;
        height = qMax(height, part.second.height());
    }

    QImage canvas(width, height + titleHeight + gap, QImage::Format_ARGB32);
    canvas.fill(QColor(244, 246, 249));

    QPainter painter(&canvas);
    painter.setRenderHint(QPainter::Antialiasing, true);
    painter.setRenderHint(QPainter::TextAntialiasing, true);

    int x = gap;
    for (const auto &part : parts) {
        painter.setPen(QColor(31, 41, 55));
        QFont font = painter.font();
        font.setPointSize(11);
        font.setBold(true);
        painter.setFont(font);
        painter.drawText(QRect(x, 6, part.second.width(), titleHeight - 6),
                         Qt::AlignCenter, part.first);
        painter.drawPixmap(x, titleHeight + gap / 2, part.second);
        x += part.second.width() + gap;
    }
    painter.end();

    const QString path = QDir(g_outDir).absoluteFilePath(fileName);
    canvas.save(path, "PNG");
    QTextStream(stdout) << "saved: " << path << "\n";
}

QPixmap grab(ClientWindow *window)
{
    return window->grab();
}

} // namespace

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("ChatRoomShots"));

    g_outDir = QDir::currentPath() + QStringLiteral("/screenshots");
    const QStringList args = app.arguments();
    const int outIndex = args.indexOf(QStringLiteral("--out"));
    if (outIndex >= 0 && outIndex + 1 < args.size())
        g_outDir = args.at(outIndex + 1);
    QDir().mkpath(g_outDir);

    const quint16 port = 8899;

    ServerWindow server;
    server.setWindowTitle(QStringLiteral("多用户聊天室 · 服务器端"));
    server.move(40, 40);
    server.show();
    wait(200);

    server.startListening(port);
    wait(400);
    saveWidget(&server, QStringLiteral("01_server_started.png"));

    ClientWindow alice(QStringLiteral("Alice"));
    ClientWindow bob(QStringLiteral("Bob"));
    ClientWindow carol(QStringLiteral("Carol"));

    alice.move(80, 120);
    bob.move(140, 180);
    carol.move(200, 240);
    alice.show();
    bob.show();
    carol.show();
    wait(300);

    // ---- 场景一：三个客户端依次上线 ----
    alice.connectAs(QStringLiteral("127.0.0.1"), port, QStringLiteral("Alice"));
    wait(500);
    bob.connectAs(QStringLiteral("127.0.0.1"), port, QStringLiteral("Bob"));
    wait(500);
    carol.connectAs(QStringLiteral("127.0.0.1"), port, QStringLiteral("Carol"));
    wait(900);

    saveWidget(&server, QStringLiteral("02_server_three_users.png"));
    saveComposite({{QStringLiteral("客户端 Alice"), grab(&alice)},
                   {QStringLiteral("客户端 Bob"), grab(&bob)},
                   {QStringLiteral("客户端 Carol"), grab(&carol)}},
                  QStringLiteral("03_clients_online.png"));

    // ---- 场景二：广播消息 ----
    alice.sendText(QStringLiteral("大家晚上好，实验四的聊天室终于跑通了！"));
    wait(300);
    bob.sendText(QStringLiteral("收到，我这边在线用户列表也同步成 3 个人了。"));
    wait(300);
    carol.sendText(QStringLiteral("我也收到了，广播没有重复也没有遗漏。"));
    wait(500);

    saveWidget(&server, QStringLiteral("04_server_broadcast.png"));
    saveComposite({{QStringLiteral("Alice 发送广播"), grab(&alice)},
                   {QStringLiteral("Bob 收到广播"), grab(&bob)},
                   {QStringLiteral("Carol 收到广播"), grab(&carol)}},
                  QStringLiteral("05_clients_broadcast.png"));

    // ---- 场景三：私聊（经服务器中转） ----
    carol.choosePrivateTarget(QStringLiteral("Alice"));
    carol.sendText(QStringLiteral("私聊测试：报告里的线程模型我按“工作线程持有 socket”来写。"));
    wait(600);
    saveComposite({{QStringLiteral("Carol 发送私聊"), grab(&carol)},
                   {QStringLiteral("Alice 收到私聊"), grab(&alice)}},
                  QStringLiteral("06_private_message.png"));
    saveWidget(&bob, QStringLiteral("07_private_bob_unaffected.png"));

    // ---- 场景四：客户端主动退出，用户列表同步 ----
    carol.client()->disconnectFromServer();
    wait(700);
    saveWidget(&server, QStringLiteral("08_server_after_quit.png"));
    saveComposite({{QStringLiteral("Alice 看到的用户列表"), grab(&alice)},
                   {QStringLiteral("Bob 看到的用户列表"), grab(&bob)},
                   {QStringLiteral("Carol 已主动退出"), grab(&carol)}},
                  QStringLiteral("09_clients_after_quit.png"));

    // ---- 场景五：客户端异常掉线（abort，不发 FIN） ----
    bob.client()->abortConnection();
    wait(900);
    saveWidget(&server, QStringLiteral("10_server_abnormal_disconnect.png"));
    saveComposite({{QStringLiteral("Bob 异常掉线后的界面"), grab(&bob)},
                   {QStringLiteral("Alice 仍在线的界面"), grab(&alice)}},
                  QStringLiteral("11_client_abnormal.png"));

    // ---- 场景六：服务器停止，客户端收到断开提示 ----
    server.stopListening();
    wait(800);
    saveWidget(&server, QStringLiteral("12_server_stopped.png"));
    saveWidget(&alice, QStringLiteral("13_client_server_closed.png"));

    // ---- 场景七：服务器重启后客户端重新连接 ----
    server.startListening(port);
    wait(400);
    alice.connectAs(QStringLiteral("127.0.0.1"), port, QStringLiteral("Alice"));
    wait(900);
    saveComposite({{QStringLiteral("重启后的服务器"), server.grab()},
                   {QStringLiteral("Alice 重新连接成功"), grab(&alice)}},
                  QStringLiteral("14_reconnect_after_restart.png"));

    server.stopListening();
    wait(400);

    QTextStream(stdout) << "all screenshots done\n";
    return 0;
}