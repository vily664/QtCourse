#include "chatsession.h"
#include "protocol.h"

#include <QAbstractSocket>
#include <QEventLoop>
#include <QHostAddress>
#include <QThread>
#include <QTcpSocket>

namespace {

// 把“在池线程里跑一个 socket 会话”包装成 QRunnable
class SessionRunnable : public QRunnable
{
public:
    explicit SessionRunnable(ChatSession *session)
        : m_session(session) {}

    void run() override { m_session->runSocket(); }

private:
    ChatSession *m_session;
};

} // namespace

ChatSession::ChatSession(qintptr descriptor, const QString &tag, QThreadPool *pool, QObject *parent)
    : QObject(parent)
    , m_descriptor(descriptor)
    , m_tag(tag)
    , m_pool(pool)
    , m_finished(false)
{
}

ChatSession::~ChatSession() = default;

void ChatSession::start()
{
    m_pool->start(new SessionRunnable(this));
}

void ChatSession::sendLine(const QByteArray &line)
{
    if (line.isEmpty())
        return;
    // 只是发信号，真正的 write 在工作线程里执行；socket 已销毁时信号无人接收，不会崩
    emit outbound(line);
}

void ChatSession::closeSession(const QString &reason)
{
    emit closeRequested(reason);
}

void ChatSession::abortSession()
{
    emit abortRequested();
}

QString ChatSession::threadTag() const
{
    // 线程号用于日志中区分“哪个工作线程在处理这条连接”
    const quintptr id = reinterpret_cast<quintptr>(QThread::currentThreadId());
    return QStringLiteral("[T%1]").arg(id, 0, 16);
}

void ChatSession::runSocket()
{
    QTcpSocket *socket = new QTcpSocket;      // 在工作线程中创建 => 归属工作线程
    socket->setSocketOption(QAbstractSocket::KeepAliveOption, 1);

    // 主线程 -> 工作线程：排队连接，lambda 在工作线程的事件循环中执行
    QObject::connect(this, &ChatSession::outbound, socket,
                     [socket](const QByteArray &line) { socket->write(line); },
                     Qt::QueuedConnection);
    QObject::connect(this, &ChatSession::closeRequested, socket,
                     [socket](const QString &) { socket->disconnectFromHost(); },
                     Qt::QueuedConnection);
    QObject::connect(this, &ChatSession::abortRequested, socket,
                     [socket]() { socket->abort(); },
                     Qt::QueuedConnection);

    QEventLoop loop;
    auto finish = [this, &loop](const QString &reason) {
        if (m_finished.exchange(true))
            return;                            // 错误信号与断开信号可能先后到达，只上报一次
        emit finished(this, reason);
        loop.quit();
    };

    if (!socket->setSocketDescriptor(m_descriptor)) {
        delete socket;
        finish(QStringLiteral("套接字初始化失败"));
        return;
    }

    emit logMessage(QStringLiteral("%1 %2 上线，来自 %3:%4（会话已分配到线程池工作线程）")
                        .arg(threadTag(), m_tag,
                             socket->peerAddress().toString(),
                             QString::number(socket->peerPort())));

    QByteArray buffer;
    QObject::connect(socket, &QTcpSocket::readyRead, socket, [this, socket, &buffer]() {
        buffer.append(socket->readAll());
        if (buffer.size() > Protocol::kMaxLineBytes * 4) {
            emit logMessage(QStringLiteral("%1 %2 缓冲区超限，主动断开").arg(threadTag(), m_tag));
            socket->abort();                   // 半包攻击/异常客户端，直接断开
            return;
        }
        processBuffer(socket, buffer);
    });
    QObject::connect(socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
                     socket, [socket, &finish](QAbstractSocket::SocketError) {
        finish(QStringLiteral("网络异常：%1").arg(socket->errorString()));
    });
    QObject::connect(socket, &QAbstractSocket::disconnected, socket, [&finish]() {
        finish(QStringLiteral("连接已关闭"));
    });

    loop.exec();                               // 工作线程事件循环：该连接的生命周期都在此
    delete socket;
}

void ChatSession::processBuffer(QTcpSocket *socket, QByteArray &buffer)
{
    Q_UNUSED(socket)

    while (true) {
        const int index = buffer.indexOf('\n');
        if (index < 0)
            break;

        QByteArray line = buffer.left(index).trimmed();
        buffer.remove(0, index + 1);

        if (line.isEmpty())
            continue;
        if (line.size() > Protocol::kMaxLineBytes) {
            emit logMessage(QStringLiteral("%1 %2 收到超长报文，已丢弃").arg(threadTag(), m_tag));
            continue;
        }

        QJsonObject packet;
        if (!Protocol::decode(line, &packet)) {
            emit logMessage(QStringLiteral("%1 %2 收到非法报文：%3")
                                .arg(threadTag(), m_tag, QString::fromUtf8(line.left(60))));
            continue;
        }

        emit logMessage(QStringLiteral("%1 %2 收到 %3")
                            .arg(threadTag(), m_tag, Protocol::typeOf(packet)));
        emit packetReceived(this, packet);
    }
}