#include "chatclient.h"
#include "protocol.h"

#include <QAbstractSocket>
#include <QHostAddress>
#include <QTcpSocket>

ChatClient::ChatClient(QObject *parent)
    : QObject(parent)
    , m_socket(new QTcpSocket(this))
{
    connect(m_socket, &QTcpSocket::connected, this, &ChatClient::onConnected);
    connect(m_socket, &QTcpSocket::disconnected, this, &ChatClient::onDisconnected);
    connect(m_socket, &QTcpSocket::readyRead, this, &ChatClient::onReadyRead);
    connect(m_socket, QOverload<QAbstractSocket::SocketError>::of(&QAbstractSocket::error),
            this, &ChatClient::onSocketError);
}

ChatClient::~ChatClient() = default;

void ChatClient::connectToServer(const QString &host, quint16 port, const QString &name)
{
    if (m_state != Disconnected) {
        // 重连前先彻底断开，避免旧连接的信号干扰新连接
        m_socket->abort();
    }

    m_host = host;
    m_port = port;
    m_name = name;
    m_buffer.clear();

    setState(Connecting, QStringLiteral("正在连接 %1:%2 …").arg(host).arg(port));
    m_socket->connectToHost(host, port);
}

void ChatClient::disconnectFromServer()
{
    if (m_state == Disconnected)
        return;
    if (m_state == Online)
        sendPacket(Protocol::makeLogout());   // 通知服务器自己走了，让它立即更新用户列表
    m_socket->disconnectFromHost();           // 异步断开，界面不阻塞，状态由 disconnected 信号更新
}

void ChatClient::sendChat(const QString &text)
{
    if (m_state != Online || text.trimmed().isEmpty())
        return;
    sendPacket(Protocol::makeChat(text));
}

void ChatClient::sendPrivate(const QString &to, const QString &text)
{
    if (m_state != Online || to.trimmed().isEmpty() || text.trimmed().isEmpty())
        return;
    sendPacket(Protocol::makePrivate(to, text));
}

QString ChatClient::serverAddress() const
{
    return QStringLiteral("%1:%2").arg(m_host).arg(m_port);
}

void ChatClient::abortConnection()
{
    if (m_state == Disconnected)
        return;
    m_socket->abort();          // 直接关闭连接，不做正常四次挥手，模拟客户端异常掉线
    setState(Disconnected, QStringLiteral("连接异常中断"));
}

void ChatClient::onConnected()
{
    setState(LoggingIn, QStringLiteral("已连接，正在登录…"));
    sendPacket(Protocol::makeLogin(m_name));
}

void ChatClient::onDisconnected()
{
    if (m_state == Disconnected)
        return;
    const bool wasOnline = (m_state == Online);
    setState(Disconnected, wasOnline ? QStringLiteral("与服务器的连接已断开")
                                     : QStringLiteral("连接未建立或已被服务器关闭"));
}

void ChatClient::onSocketError()
{
    emit errorOccurred(m_socket->errorString());
    if (m_socket->state() == QAbstractSocket::UnconnectedState)
        setState(Disconnected, m_socket->errorString());
}

void ChatClient::onReadyRead()
{
    m_buffer.append(m_socket->readAll());
    if (m_buffer.size() > Protocol::kMaxLineBytes * 4) {
        m_socket->abort();
        return;
    }

    while (true) {
        const int index = m_buffer.indexOf('\n');
        if (index < 0)
            break;
        const QByteArray line = m_buffer.left(index).trimmed();
        m_buffer.remove(0, index + 1);
        if (line.isEmpty())
            continue;

        QJsonObject packet;
        if (!Protocol::decode(line, &packet))
            continue;

        const QString type = Protocol::typeOf(packet);
        if (type == QLatin1String("login_ok")) {
            setState(Online, QStringLiteral("已登录为 %1").arg(packet.value(QStringLiteral("name")).toString()));
        } else if (type == QLatin1String("login_fail")) {
            emit errorOccurred(packet.value(QStringLiteral("reason")).toString());
            setState(Disconnected, packet.value(QStringLiteral("reason")).toString());
            m_socket->abort();
        }

        emit packetReceived(packet);
    }
}

void ChatClient::setState(State state, const QString &detail)
{
    if (m_state == state && detail.isEmpty())
        return;
    m_state = state;
    emit stateChanged(state, detail);
}

void ChatClient::sendPacket(const QJsonObject &packet)
{
    if (m_socket->state() != QAbstractSocket::ConnectedState)
        return;
    m_socket->write(Protocol::encode(packet));
}